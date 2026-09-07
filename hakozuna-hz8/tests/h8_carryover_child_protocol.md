# Carryover Child Protocol v1

Test-only entry in `h8_carryover_gate.c`. Allocator `src/` and `include/`, the
five workloads, predecessor rule, allocation API, counter predicates and
internal repeat result encoding are unchanged. A supervisor must start one
fresh process per repeat. All five cases share that process and allocator state.

## CLI

```text
h8_carryover_gate --repeat-child --repeat-id 1 --run-token a012bc34
```

`--repeat-child` must be first. The two following option/value pairs may appear
in either order, exactly once each. Repeat IDs are canonical decimal `1..100`
(no signs, spaces or leading zeros). Tokens are `1..64` ASCII hex characters,
case preserved; no `0x` prefix. Missing, duplicate, unknown, extra, non-hex and
out-of-range/overflow arguments produce stderr usage, exit **64**, no envelopes
and no `h8_init`. There are no runtime identity, lane or case-filter options.

Linux no-argument invocation retains the original fork-before-init, three-repeat
path and child exit encoding. Windows no-argument invocation retains exit **1**
and explains the explicit supervised child invocation; it does not run a repeat.

## Build Identity

After committing the test change, obtain both stamps from the nested repo:

```sh
git rev-list -1 HEAD -- hakozuna-hz8/src hakozuna-hz8/include
git rev-parse HEAD
```

Compile their respective outputs as C string literals in
`BENCHLAB_HZ8_SOURCE_COMMIT` and `BENCHLAB_HZ8_TEST_COMMIT`. Do not stamp the
pre-commit test HEAD or read identities from runtime environment variables.
Only 40- or 64-character ASCII hex stamps are accepted in child mode. Missing
or malformed stamps produce stderr and exit **2** before BEGIN or `h8_init`;
unstamped legacy no-argument builds remain usable.

Set `BENCHLAB_HZ8_EXACT4K_ALIGNED=0` for `lane="default"`, or `=1` for
`lane="candidate"`. Omission defaults the marker to 0; other numeric values are
a compile error. Candidate also requires `H8_EXACT4K_ALIGNED_SMALL_L1` to be
defined, and default requires it absent. A mismatch produces stderr and exit 2
before BEGIN/init. The allocator flag itself is presence-based, even at `=0`.
The marker does not enable or change allocator behavior.

Use the existing HZ8 default behavior recipe unchanged, adding the candidate
flag only for that lane. Compile **all** allocator and test translation units
with the same diagnostic/behavior flags; the test cannot attest to separately
built objects with mismatched flags. The supervisor must independently record
actual input hashes, executable SHA256, compiler and full flags, and verify the
allocator trees against the frozen source. Stamps are not cryptographic proof.

## Wire Format

Each event is one stdout line: the exact prefix, one ASCII space, a JSON object,
then newline. Native Windows text-mode CRLF is permitted. The completed sequence
is BEGIN, the original five ordered `CARRYOVER_CASE` lines, the original
`CARRYOVER_REPEAT` line, END. No `CARRYOVER_SUMMARY` is added in child mode.
BEGIN, every emitted CASE, REPEAT and END are immediately `fflush(stdout)`'d.

BEGIN has exactly these fields (object-key order is not semantically significant):

```json
{
  "schema": "benchlab.hz8.carryover-child.v1",
  "run_token": "a012bc34",
  "repeat_id": 1,
  "pid": 1234,
  "allocator_name": "hakozuna_hz8",
  "lane": "default",
  "source_commit": "0274591d46093d6e1152c76be2b9dcd4720c3be1",
  "test_commit": "0123456789abcdef0123456789abcdef01234567",
  "contract_id": "hz8-native-carryover-v1",
  "diagnostic_enabled": true,
  "enabled_debug_capabilities": {"H8_ENABLE_DEBUG_STATS": true},
  "cases_expected": 5
}
```

The PID and test stamp above are illustrative, not qualification evidence.
The literal prefix is `CARRYOVER_BEGIN `, not a field inside the JSON.
IDs, PID and case counts are JSON integers; diagnostic fields are JSON booleans.
All variable strings are validated bounded hex or fixed compiled literals.

END has exactly these seven fields, with the literal prefix `CARRYOVER_END `:

```json
{"run_token":"a012bc34","repeat_id":1,"internal_result":105,"status":"PASS","cases_passed":5,"cases_failed":0,"transition_gate":true}
```

The wrapper calls `h8_carryover_run_repeat` once, then decodes its existing
`100 + passed + (transition_gate ? 0 : 16)` result. It does not replicate the
counter predicates or reset allocator state between cases.

| Native result | END status | Cases passed/failed | Transition | Exit |
| --- | --- | --- | --- | --- |
| 105 | PASS | 5 / 0 | true | 0 |
| 100..104 | FAIL | result-100 / 5-passed | true | 2 |
| 116..121 | FAIL | result-116 / 5-passed | false | 2 |

In particular 121 means five cases passed but transition coverage was missed:
END is FAIL and exit is 2. The supervisor may classify this as COVERAGE_MISS/HOLD;
the native status is only PASS/FAIL. Abnormal termination may have no END.
The child does not establish timeout/crash/deadlock/cleanup facts, notwithstanding
the legacy REPEAT text. Zero stderr, complete ordered case evidence, matching
identities, native predicates and external process/cleanup success are all
required for qualification. No sum-of-case-counter equality gate is added here.

## Instrumentation Audit

Required diagnostic macro set for the unchanged native hard gates:

```text
H8_ENABLE_DEBUG_STATS=1
```

This is the **only key** in the v1 `enabled_debug_capabilities` object.
`diagnostic_enabled` and that key both mean `defined(H8_ENABLE_DEBUG_STATS)`;
even `-DH8_ENABLE_DEBUG_STATS=0` enables the source instrumentation. When absent,
both are false. A parser must reject false or missing capabilities, regardless
of zero counters or successful-looking text. No separate slot/owner/medium
diagnostic capability flags are invented.

Source audit at allocator stamp `0274591d46093d6e1152c76be2b9dcd4720c3be1`:

| Existing zero gates | Counter writers / guards |
| --- | --- |
| 7 small remote-stage, quiescent-pending, local-pending, owner-live gates | `src/h8_remote_inbox.c`, `src/h8_small_local.c`, `src/h8_internal.h`; `H8_DEBUG_INC` and debug-only caller checks |
| 11 `slot_shadow_*` gates | `src/h8_slot_state.c`; helpers inside `#if defined(H8_ENABLE_DEBUG_STATS)`; slot metadata allocated by `src/h8_arena_gate.c` |
| 11 medium invalid-owned, ownership, route-authority, writer, transition-invalid, owner-exit and rollback gates | `src/h8_medium_alloc.inc`, `src/h8_medium_query.inc`, `src/h8_medium_remote_impl_part1.inc`; `H8_DEBUG_INC`, with writer/route helpers also guarded by debug-stats |
| 2 shared duplicate-publish and invalid gates | `src/h8_remote_inbox.c`, `src/h8_medium_remote_impl_part1.inc` and other baseline writers; `H8_DEBUG_INC` |

`src/h8_internal.h` defines `H8_DEBUG_INC/ADD` as no-ops without debug-stats.
`src/h8_stats_impl.inc` then zero-fills debug snapshots. The retry/detached
coverage writers in `src/h8_medium_query.inc` also use `H8_DEBUG_INC`. Merely
listing fields from `H8DebugStats` would therefore falsely certify release zeros.
Compilation capability is not proof every path was exercised: the native total
retry > 0 AND detached > 0 coverage predicate still applies to each repeat.

The parent's existing `H8_SMALL_TRANSITION_INVENTORY_DIAG=1` can remain, but
does not activate an additional predicate in `h8_carryover_zero_gate` and is not
claimed by this focused inventory. Full build flags belong in the external
manifest. `remote_mismatch` and `medium_lease_*` remain diagnostics, not new gates.

## Validation And Preserved Limitations

No compiler, allocator test, benchmark or parity run was invoked while the
parent's measurements were active. Static review checks the exact pre-existing
repeat/workload/zero-gate bodies and Linux fork block, allowing only the two
stdout flush additions. Native validation remains required after measurements:

1. Build with GCC and Clang on native Linux using the same frozen behavior and
   diagnostic flags. Compare legacy fork repeat3 with three fresh explicit-child
   processes: case order, geometry, predicates and coverage, not equal race-driven
   counter values. Preserve every run, including coverage misses.
2. Test IDs 1 and 100, both option-pair orders, and tokens of length 1 and 64.
   Reject IDs 0, 101, empty, signed, padded, whitespace, suffixes and huge decimal
   values; reject empty/65-character/non-hex tokens, option duplicates, missing
   values, unknown options, `--option=value`, extra arguments and misplaced mode.
   Rejected CLI must have exit 64, stderr usage, empty stdout and no initialization.
3. Verify unstamped/malformed-stamp and lane-mismatch child builds fail before
   BEGIN/init, while legacy no-argument Linux builds still run. Check release
   inventory is false and is externally rejected; `-D...DEBUG_STATS=0` is true
   because that mirrors the source's presence-based compilation semantics.
4. Verify Windows no-argument exit 1, child-mode JSON and flushes through captured
   pipes, and timeout retention of completed cases only under the parent's proven
   supervisor. Do not run native qualification until containment tests pass.

Pre-existing limitations intentionally not repaired in this entry-only change:

- `h8_carryover_stop_consumers` logs join failures but returns void, so the native
  result can miss that failure. Other failure-cleanup joins also ignore results.
  The external no-stderr gate must close qualification; safe cleanup remains a
  separate concern, not something the wrapper exit certifies.
- Early workload failures return before printing CASE. No placeholder PASS/FAIL
  case is fabricated; END failed cases may include attempts with no case line.
  A partial report cannot qualify.
- `h8_carryover_delta` clamps decreasing counters to zero, potentially concealing
  a reset/wrap regression. This existing predicate behavior is preserved.
- The predecessor flag records case 3 success, not success of cases 1 and 2.
  All five cases must still pass. The fixed eight-object pre-exit prefix assumes
  the frozen queue sizes; do not generalize this test geometry here.
