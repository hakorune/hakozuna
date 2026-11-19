# HZ8 Exact-4K Linux Native Gate — 2026-09-05

## Result

This record covers the Linux native exact-4K aligned-small candidate at
Hakozuna commit `0274591d` on branch
`codex/hz8-exact4k-aligned-small`.

```text
native gate: PASS
official BenchLab CLI qualification: HOLD
default promotion: HOLD
```

The official external BenchLab CLI was not available in this workspace. The
matrix below is the recorded direct-link Linux native equivalent; it is not an
official BenchLab qualification. The shared default and its flags were left
unchanged.

## Contract, Safety, And Lifecycle

GCC and Clang both completed the requested diagnostic build and all four
executables with exit 0:

| Check | GCC | Clang |
|---|---|---|
| exact-4K aligned contract | PASS (`arena_base_mod4096=0`) | PASS (`arena_base_mod4096=0`) |
| medium natural alignment | PASS (`classes=6`, `slots=20`, `probes=12`) | PASS (`classes=6`, `slots=20`, `probes=12`) |
| safety stress | PASS (`owners=41`, `owner_exit=32`, `handoff=68`, `remote=8192`) | PASS (`owners=41`, `owner_exit=32`, `handoff=68`, `remote=8192`) |
| carryover | PASS (`15/15`, transition repeats `3/3`) | PASS (`15/15`, transition repeats `3/3`) |

The carryover gate reported `failed=0`, `crash=0`, `deadlock=0`, and external
timeout count `0`. The safety hard gates remained clean. The exercised
`duplicate_claim=1` and `invalid=7` counters are expected by the negative/
duplicate-free stress cases and did not fail the test.

## Counter-Free Native Matrix

Ranking used GCC `-O3` counter-free release builds: no
`H8_ENABLE_DEBUG_STATS` and no `H8_BENCH_ATTRIBUTION`. GCC/Clang diagnostic
builds were used for safety evidence only. The matrix used `RUNS=10`,
`fresh batch=2`, alternating candidate/default process order, and an external
1 ms RSS sampler. Values below are medians over 20 fresh processes per
allocator/workload. Latency is in ns; RSS is in MiB; RSS columns are
`peak/steady/final`.

The candidate used `h8_malloc_aligned(4096, 4096)` and `h8_free`. The native
shared-default fallback control used `posix_memalign(4096, 4096)` and `free`.

| Workload | Candidate throughput ops/s | Shared default throughput ops/s | Delta | Candidate p95/p99 | Default p95/p99 | Candidate peak/steady/final RSS | Default peak/steady/final RSS |
|---|---:|---:|---:|---:|---:|---:|---:|
| `exact4k_local_r0_t16` | 53,133,920 | 45,279,725 | +17.35% | 541/581 | 381/471 | 12.61/2.12/2.38 | 12.61/2.00/2.41 |
| `exact4k_remote_r50_t16` | 30,222,023 | 4,812,404 | +528.00% | 371/4548 | 7199/29771 | 66.06/3.67/3.30 | 118.55/37.68/4.14 |
| `exact4k_remote_r90_t16` | 26,412,375 | 2,843,570 | +828.85% | 1162/4618 | 10199/31934 | 66.25/3.68/3.43 | 124.48/52.58/4.14 |
| `exact4k_phase_r50_t16` | 9,948,331 | 801,255 | +1141.59% | 15955/103164 | 32852/38974 | 260.38/103.73/5.36 | 527.98/254.95/4.32 |
| `exact4k_phase_r90_t16` | 10,005,660 | 801,223 | +1148.80% | 16155/100400 | 32130/38622 | 260.38/88.30/5.34 | 528.12/234.81/4.32 |
| `align16_control_phase_r90_t16` | 9,915,170 | 9,794,262 | +1.23% | 16461/101731 | 16386/103098 | 260.38/102.29/5.23 | 260.25/98.85/5.23 |
| `align16_control_local_t16` | 54,163,061 | 53,220,665 | +1.77% | 511/561 | 521/551 | 12.61/2.06/2.38 | 12.61/2.06/2.38 |

Matrix completion and failure summary:

```text
matrix: 280/280 exit 0
failed: 0
timeout: 0
crash: 0
stderr: 0
alignment failures: 0
NULL results: 0
postcondition failures: 0
route mismatches: 0
queue failures: 0
thread errors: 0
```

The native gate comparisons were:

```text
exact local vs align16 control: -1.90%
phase-90 vs align16 control:    +0.91%
phase-90 vs shared fallback:   12.49x
```

The exact local result is within the `-3%` control bound, phase-90 is above
the 85% align-16 control threshold, and phase-90 exceeds the shared fallback
by more than 10x.

## Raw Evidence

Raw results are retained privately and were not committed:

```text
private/raw-results/linux/hz8-exact4k-paper-candidate/20260905T105041+0900/
```

The final ranking records are `per-run.jsonl`, `summary.json`, `summary.md`,
`manifest.json`, and `matrix_complete.json` in that directory. Generated
binaries and raw logs remain private.

## Promotion Boundary

```text
native Linux exact-4K gate: PASS
official BenchLab CLI qualification: HOLD
public/default promotion: HOLD
```

The public HZ8 default remains unchanged until the official BenchLab
paper-candidate qualification is run with the same source and conditions.
