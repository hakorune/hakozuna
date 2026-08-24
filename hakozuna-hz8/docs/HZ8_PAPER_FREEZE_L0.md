# HZ8 Paper Freeze L0

Status: active candidate qualification.

This document is the single source of truth for freezing the current HZ8
public default for paper-facing evaluation. It freezes evidence, not research:
new behavior remains possible on separate research lanes, but no result may be
attributed to the paper candidate unless it was produced from the exact frozen
source and benchmark revisions recorded here.

## Candidate Identity

```text
allocator repository:
  https://github.com/hakorune/hakozuna.git

allocator behavior base SHA:
  69ebb31333a84a2aeef33c5c9cd16c8acc2e6608

candidate behavior:
  HZ8 public default
  SmallTransitionInventory-L1
  KeepRefill
  GeneralMediumPage + EntryBoundary-L1A
  MediumTransitionInventory-L1
  MediumTransitionResolve-L1

benchmark repository SHA:
  bd908c008945fc209950fb4304baab156b0fb23a

candidate label:
  hz8-paper-candidate-1

candidate state:
  QUALIFYING
```

The final qualification commit is intentionally not self-recorded as a hash in
this file. The annotated freeze tag will identify that repository commit; the
base SHA above identifies the allocator behavior before documentation and
test-harness qualification changes.

Do not create the final Git tag while the state is `QUALIFYING`. Tag only after
all freeze gates below pass and the result record names the exact allocator and
benchmark SHAs.

## Freeze Boundary

The candidate permits only:

```text
documentation corrections
benchmark-harness corrections that do not change workload semantics
critical correctness or liveness fixes followed by a new candidate number
```

The candidate does not permit:

```text
new allocator mechanisms
new default flags
retention or capacity tuning
hot-path code-shape experiments
diagnostic counters in speed-ranked binaries
mixing results from another allocator or benchmark SHA
```

If allocator behavior changes, keep candidate 1 reproducible and open
`hz8-paper-candidate-2`. Never silently move a paper table to a newer commit.

## Required Gates

### 1. Source and build identity

- allocator and benchmark worktrees are clean
- source SHAs are recorded in every summary
- compiler version and effective flags are recorded
- speed binaries contain no diagnostic counters or attribution atomics
- allocator DLL/DSO hashes are recorded with the result set

### 2. Correctness and boundary safety

- malloc, calloc, realloc, free, and usable-size smoke pass
- alignment coverage includes default, 4 KiB, and 8 KiB alignment
- foreign pointer, stale pointer, interior pointer, and double-free guards pass
- `MISS / VALID / INVALID` remains fail-closed
- small and medium safety stress pass on Windows and native Linux

### 3. Ownership and liveness

- local free, remote free, and owner collect pass
- producer exit concurrent with consumer remote free completes repeatedly
- `MediumTransitionResolve-L1` reports no unbounded transition retry
- timeout, abort, invalid transition, and exit residue are zero

### 4. Paper-facing performance

Use the rules in `HZ8_BENCH_GATE.md`:

```text
RUNS=10
fresh batches=2
allocator order alternated or mixed
same machine and runner within each table
p25 >= median * 0.85
min >= median * 0.60
timeout=0
abort=0
```

Required allocator rows:

```text
hz8
mimalloc
tcmalloc
jemalloc
system allocator
```

Required workload families:

```text
small local and warmed pair
small remote R50 / R90 / R99
medium 4097..8192 and fixed 8/16/32/64 KiB
mixed and churn
owner-exit transition stress
RSS plateau with touched payload
one real application lane
```

Report throughput, latency percentiles, peak/steady/final RSS, and VA as
separate quantities. Do not combine VA with RSS or use final RSS as peak RSS.

### 5. Ablation and claim boundary

Use existing rollback lanes instead of adding paper-only behavior:

```text
hz8-v2-rollback
hz8-pre-transition-rollback
hz8-small-transition-inventory
hz8
```

Every paper claim must map to a named result, raw data directory, command,
source SHA, and figure/table. The paper must retain the current limitations:

```text
do not claim universal tcmalloc replacement
Windows fixed8K can regress by about 2%..5%
direct 128 KiB..4 MiB remains weak
Redis-like mutation remains weak
long mixed traces can have high peak RSS
```

## Evidence Layout

```text
public summary:
  docs/benchmarks/<paper-freeze-result>/

raw output:
  private/raw-results/<platform>/<paper-freeze-result>/

paper matrix:
  hakozuna-hz8/docs/HZ8_PAPER_CURRENT_HEAD_MATRIX.md

claim map:
  hakozuna-hz8/docs/HZ8_PAPER_CLAIM_EVIDENCE_MAP.md

manuscript workspace:
  Y:\hakozuna_paper\paper_hz8

pre-update manuscript snapshot:
  Y:\hakozuna_paper\archives\paper_hz8_v0.2_working_snapshot_20260824
```

The allocator repository owns candidate identity, gate definitions, and result
provenance. The Y-drive paper workspace owns manuscript prose and generated
publication artifacts. Do not copy measured values into the manuscript until
the repository-side claim map marks the corresponding claim `QUALIFIED`.

The current `HZ8_PAPER_PUBLIC_MATRIX_UBUNTU_X86_64.md` is a historical
2026-06-30 snapshot at allocator SHA `e6307d8...`. It must not be presented as
evidence for candidate 1.

## Qualification Sequence

1. Run Windows counter-free build and API/safety smoke.
2. Run Windows owner-exit and BenchLab focused carryover gates.
3. Run native Ubuntu GCC and Clang smoke/safety gates.
4. Produce fresh Windows and native Ubuntu allocator matrices.
5. Run the existing rollback lanes as paper ablations.
6. Complete the claim-evidence map and limitation table.
7. Audit raw data, summaries, commands, hashes, and result completeness.
8. Change candidate state to `FROZEN` and create the annotated Git tag.

The Windows candidate contract starts with the repository-owned route below.
The safety binary enables diagnostics and is never used for speed ranking.

```powershell
& .\win\build_win_allocator_suite.ps1 -OnlyHz8
& .\out_win_suite\h8_smoke_hz8.exe
& .\out_win_suite\h8_safety_stress_hz8.exe
```

The separate BenchLab owner-transition gate is repository-owned and records
the candidate base, allocator source tip, BenchLab SHA, adapter hash, timeout,
and all raw run roots:

```powershell
Set-Location Z:\TextureVoice_local\git\allocator-bench-lab
.\win\run_hz8_paper_candidate_liveness_gate.ps1
```

On Linux, force a rebuild when validating a checked-out candidate so stale
objects cannot satisfy the gate:

```bash
make -B CC=gcc smoke safety-stress
./h8_smoke
./h8_safety_stress

make -B CC=clang smoke safety-stress
./h8_smoke
./h8_safety_stress
```

WSL runs are portability checks only. Native Ubuntu results are required for
paper-facing Linux performance tables.

## Submission Sequence

The first communication target is an IPSJ SIGOS research presentation in
Japanese. After incorporating feedback, prepare an extended English journal
submission. Do not submit the same manuscript concurrently.

AI assistance must be disclosed. Keep a human verification record covering
the ownership model, state transitions, safety invariants, benchmark contracts,
and every quantitative claim used in the manuscript.
