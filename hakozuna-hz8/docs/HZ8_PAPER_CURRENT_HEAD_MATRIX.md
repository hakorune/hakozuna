# HZ8 Current-HEAD Paper Matrix

Status: QUALIFYING; Windows and native Ubuntu build, safety, and
transition-liveness contracts pass. No current-head ranking is published here
yet.

## Frozen Inputs

```text
allocator candidate:
  hz8-paper-candidate-1

allocator behavior base SHA:
  69ebb31333a84a2aeef33c5c9cd16c8acc2e6608

benchmark SHA:
  bd908c008945fc209950fb4304baab156b0fb23a

freeze contract:
  HZ8_PAPER_FREEZE_L0.md
```

## Qualification State

| Gate | Windows | Native Ubuntu | Evidence |
|---|---|---|---|
| Counter-free release build | QUALIFIED PASS | WSL contract PASS; native PENDING | `docs/benchmarks/windows/hz8_paper_candidate_1_qualification_20260824/SUMMARY.md` |
| API and alignment smoke | QUALIFIED PASS | QUALIFIED PASS: native Ubuntu GCC/Clang | same native qualification result |
| Safety stress | QUALIFIED PASS | QUALIFIED PASS: native Ubuntu GCC/Clang | same native qualification result |
| Owner-exit transition liveness | QUALIFIED PASS: 30/30 focused, 33/33 scaling, 15/15 carryover, timeout 0 | QUALIFIED PASS: GCC 15/15 and Clang 15/15 carryover, transition 3/3, timeout/crash/stderr 0 | `private/raw-results/windows/hz8-paper-candidate-1-liveness/20260824_160031_279/`; `private/raw-results/linux/hz8-paper-candidate-1-carryover/20260824T215810+0900/` |
| Fresh allocator matrix | PENDING | PENDING | PENDING |
| Touched RSS plateau | PENDING | PENDING | PENDING |
| Real application | PENDING | PENDING | PENDING |
| Existing-lane ablation | PENDING | PENDING | PENDING |

## Publication Rule

No performance number may be added until the row records:

```text
machine and OS
compiler and effective flags
allocator binary hash
workload manifest or exact command
raw result directory
RUNS and batch count
median, p25, minimum, and failure count
peak, steady, and final RSS where applicable
```

The historical 2026-06-30 matrix in
`HZ8_PAPER_PUBLIC_MATRIX_UBUNTU_X86_64.md` is context only and must not be
copied into this document.
