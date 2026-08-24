# HZ8 Paper Claim-Evidence Map

Status: active skeleton; quantitative claims are not approved yet. C2
transition-liveness evidence is qualified.

This table prevents prose from outrunning evidence. A claim becomes
paper-eligible only when every required field points to candidate-qualified
data produced under `HZ8_PAPER_FREEZE_L0.md`.

| Claim ID | Candidate claim | Required evidence | Result | Raw data | Command | Status |
|---|---|---|---|---|---|---|
| C1 | Owner-stable remote free preserves ownership while allowing concurrent reclamation | Small R50/R90/R99, owner collect, owner-exit stress, zero safety gates | PENDING | PENDING | PENDING | OPEN |
| C2 | Medium transition resolution remains live when owner exit races remote free | Windows and native Ubuntu transition diagnostics, focused repeat, scaling, carryover guards | Windows 30/30 focused, 33/33 scaling, and 15/15 carryover PASS; native Ubuntu GCC 15/15 and Clang 15/15 carryover PASS, transition 3/3 for each compiler, timeout/crash/stderr 0 | `private/raw-results/windows/hz8-paper-candidate-1-liveness/20260824_160031_279/`, `private/raw-results/linux/hz8-paper-candidate-1-qualification/20260824T193918+0900/`, and `private/raw-results/linux/hz8-paper-candidate-1-carryover/20260824T215810+0900/` | `win/run_hz8_paper_candidate_liveness_gate.ps1`; `make -B CC=gcc carryover-gate`; `timeout --foreground --signal=TERM --kill-after=10s 300s ./h8_carryover_gate`; same with `CC=clang` | QUALIFIED |
| C3 | The balanced default provides practical throughput with bounded retained physical memory | Windows and native Ubuntu allocator matrices, touched RSS plateau, real application | Native Ubuntu GCC matrix complete: 600/600 isolated cases across hz8/mimalloc/tcmalloc/jemalloc/system; timeout/crash/stderr/switching 0. This result uses first/last-byte touch only; full-payload plateau, Windows matrix, and real application remain open. | `private/raw-results/linux/hz8-paper-candidate-1-matrix/20260824T230037+0900/` | `commands.txt`; per-case commands in `pilot_1ms/per-run.jsonl` and `full/batch{1,2}/per-run.jsonl` | OPEN |
| C4 | Transition inventories remove specific owner/class search costs without diagnostic work in speed binaries | Current default versus existing rollback lanes, separate diagnostic attribution | PENDING | PENDING | PENDING | OPEN |
| C5 | HZ8 has explicit non-universal boundaries | fixed8K, direct 128 KiB..4 MiB, Redis-like mutation, long mixed peak RSS | PENDING | PENDING | PENDING | OPEN |

## Approval Rules

```text
OPEN:
  evidence is incomplete or has not been audited

QUALIFIED:
  exact SHAs, commands, raw data, summary, and stability gates are present

REJECTED:
  evidence contradicts the claim or fails a required gate
```

Do not turn `OPEN` into prose that implies a measured result. Do not average
away a failed size class, platform, latency tail, RSS row, or safety gate.

## Human Verification Record

Before submission, the author must be able to explain and check:

- the data authority for each small and medium state transition
- why remote free is an owner message rather than ownership transfer
- the `MISS / VALID / INVALID` fail-closed boundary
- owner exit, generation changes, and transition resolution
- the distinction between RSS, VA, peak, steady, and final memory
- the exact limitation represented by every negative result

AI assistance, including implementation, analysis, editing, and translation,
must be recorded separately from human verification and disclosed according to
the target venue's policy.
