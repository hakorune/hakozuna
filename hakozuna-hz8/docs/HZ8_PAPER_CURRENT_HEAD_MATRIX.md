# HZ8 Current-HEAD Paper Matrix

Status: QUALIFYING; Windows and native Ubuntu build, safety, and
transition-liveness contracts pass. The native Ubuntu current-head allocator
matrix is complete; cross-platform performance claims remain pending audit.

## Frozen Inputs

```text
allocator candidate:
  hz8-paper-candidate-1

allocator behavior base SHA:
  69ebb31333a84a2aeef33c5c9cd16c8acc2e6608

benchmark SHA:
  bd908c008945fc209950fb4304baab156b0fb23a

current measured Hakozuna HEAD:
  2cecc55f8653252520aff4aedfeed6ffc54420a3

current measured compiler:
  GCC; -O3 -Wall -Wextra -Werror -std=c11 -D_GNU_SOURCE -pthread

freeze contract:
  HZ8_PAPER_FREEZE_L0.md
```

## Qualification State

| Gate | Windows | Native Ubuntu | Evidence |
|---|---|---|---|
| Counter-free release build | QUALIFIED PASS | QUALIFIED PASS: GCC speed binary has no H8_ENABLE_DEBUG_STATS/H8_BENCH_ATTRIBUTION marker | `private/raw-results/linux/hz8-paper-candidate-1-matrix/20260824T230037+0900/effective-flags.txt` |
| API and alignment smoke | QUALIFIED PASS | QUALIFIED PASS: native Ubuntu GCC/Clang | same native qualification result |
| Safety stress | QUALIFIED PASS | QUALIFIED PASS: native Ubuntu GCC/Clang | same native qualification result |
| Owner-exit transition liveness | QUALIFIED PASS: 30/30 focused, 33/33 scaling, 15/15 carryover, timeout 0 | QUALIFIED PASS: GCC 15/15 and Clang 15/15 carryover, transition 3/3, timeout/crash/stderr 0 | `private/raw-results/windows/hz8-paper-candidate-1-liveness/20260824_160031_279/`; `private/raw-results/linux/hz8-paper-candidate-1-carryover/20260824T215810+0900/` |
| Fresh allocator matrix | PENDING | COMPLETE PASS: GCC 600/600, 5 allocators x 6 workloads x 10 runs x 2 batches; timeout/crash/stderr/switching 0 | `private/raw-results/linux/hz8-paper-candidate-1-matrix/20260824T230037+0900/summary.md` |
| Touched RSS plateau | PENDING | PARTIAL measurement only: first/last byte touch; full-payload plateau remains PENDING | same raw result; `measurement-policy.md` |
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

## Native Ubuntu Current-Head Matrix

This is a fresh GCC measurement at Hakozuna HEAD
`2cecc55f8653252520aff4aedfeed6ffc54420a3`, with behavior base
`69ebb31333a84a2aeef33c5c9cd16c8acc2e6608`. Primary allocators are `hz8`,
`mimalloc`, `tcmalloc`, `jemalloc`, and `system`. The six existing
paper-facing rows are measured with `RUNS=10` in each of two fresh batches;
the pooled table below therefore has 20 isolated process samples per row.
Allocator DSO switching was preflight-verified 5/5. p95/p99 latency was not
measured because the existing harness has no operation-latency histogram.

Exact commands, manifest, hashes, per-run JSONL, stdout/stderr, and build logs:

`private/raw-results/linux/hz8-paper-candidate-1-matrix/20260824T230037+0900/`

| Workload | Allocator | Median ops/s | p25 | p75 | Min | Peak RSS MiB | Steady RSS MiB | Final RSS MiB | Peak VA MiB | Steady VA MiB | Final VA MiB | n | Warnings |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `small_interleaved_remote90` | `hz8` | 14.285M | 13.985M | 14.413M | 11.648M | 27.12 | 11.25 | 6.56 | 66700.21 | 66700.09 | 66700.15 | 20/20 | none |
| `small_interleaved_remote90` | `mimalloc` | 13.819M | 13.252M | 14.420M | 12.283M | 49.25 | 37.15 | 48.68 | 1155.04 | 1155.04 | 1155.04 | 20/20 | none |
| `small_interleaved_remote90` | `tcmalloc` | 25.075M | 24.662M | 25.130M | 24.009M | 32.50 | 25.00 | 31.62 | 169.71 | 163.71 | 169.71 | 20/20 | none |
| `small_interleaved_remote90` | `jemalloc` | 18.877M | 18.592M | 19.130M | 15.455M | 30.12 | 22.38 | 12.25 | 219.22 | 208.72 | 200.21 | 20/20 | none |
| `small_interleaved_remote90` | `system` | 6.213M | 6.138M | 6.363M | 5.620M | 15.75 | 6.50 | 9.14 | 1154.91 | 1154.91 | 1154.91 | 20/20 | none |
| `main_interleaved_r90` | `hz8` | 6.299M | 6.036M | 6.455M | 5.288M | 66.25 | 52.38 | 5.67 | 67003.03 | 66997.03 | 66935.34 | 20/20 | none |
| `main_interleaved_r90` | `mimalloc` | 7.043M | 6.113M | 7.358M | 4.968M | 159.96 | 147.69 | 159.25 | 1155.04 | 1155.04 | 1155.04 | 20/20 | none |
| `main_interleaved_r90` | `tcmalloc` | 13.235M | 12.823M | 13.345M | 12.027M | 85.88 | 68.44 | 85.75 | 302.71 | 255.71 | 302.71 | 20/20 | none |
| `main_interleaved_r90` | `jemalloc` | 10.574M | 10.404M | 10.699M | 10.124M | 101.62 | 82.62 | 25.48 | 353.72 | 296.72 | 338.72 | 20/20 | none |
| `main_interleaved_r90` | `system` | 2.882M | 2.827M | 2.970M | 2.675M | 94.12 | 60.56 | 5.28 | 1218.91 | 1154.91 | 1122.89 | 20/20 | none |
| `medium_interleaved_r50` | `hz8` | 8.711M | 8.405M | 9.078M | 7.995M | 63.00 | 45.45 | 6.14 | 67145.84 | 67145.84 | 67088.70 | 20/20 | none |
| `medium_interleaved_r50` | `mimalloc` | 6.175M | 4.488M | 7.090M | 2.726M | 191.38 | 181.04 | 178.59 | 1155.04 | 1155.04 | 1155.04 | 20/20 | p25 < median * 0.85; minimum < median * 0.60 |
| `medium_interleaved_r50` | `tcmalloc` | 16.492M | 16.164M | 17.200M | 15.631M | 76.50 | 63.81 | 76.75 | 317.71 | 259.21 | 294.71 | 20/20 | none |
| `medium_interleaved_r50` | `jemalloc` | 6.571M | 6.517M | 6.629M | 5.976M | 95.25 | 74.00 | 19.41 | 362.22 | 287.72 | 345.22 | 20/20 | none |
| `medium_interleaved_r50` | `system` | 2.098M | 2.088M | 2.110M | 2.048M | 40.88 | 9.43 | 7.89 | 1154.91 | 1154.91 | 1154.91 | 20/20 | none |
| `guard_local0` | `hz8` | 211.337M | 203.447M | 227.214M | 183.977M | 2.00 | 1.88 | 1.88 | 66700.09 | 66700.09 | 66700.09 | 20/20 | none |
| `guard_local0` | `mimalloc` | 111.461M | 98.474M | 131.775M | 83.456M | 4.12 | 4.00 | 4.00 | 1155.04 | 1155.04 | 1155.04 | 20/20 | none |
| `guard_local0` | `tcmalloc` | 350.479M | 320.369M | 362.445M | 262.585M | 7.12 | 6.88 | 6.88 | 144.71 | 144.71 | 144.71 | 20/20 | none |
| `guard_local0` | `jemalloc` | 269.441M | 255.923M | 290.380M | 234.321M | 5.88 | 5.75 | 5.75 | 208.72 | 208.72 | 208.72 | 20/20 | none |
| `guard_local0` | `system` | 191.932M | 184.918M | 203.325M | 133.817M | 1.62 | 1.50 | 1.50 | 1154.91 | 1154.91 | 1154.91 | 20/20 | none |
| `main_local0` | `hz8` | 89.745M | 85.908M | 99.525M | 74.421M | 3.75 | 3.62 | 3.62 | 66710.40 | 66710.34 | 66710.34 | 20/20 | none |
| `main_local0` | `mimalloc` | 35.791M | 32.900M | 37.639M | 23.401M | 65.25 | 64.62 | 65.00 | 1155.04 | 1155.04 | 1155.04 | 20/20 | none |
| `main_local0` | `tcmalloc` | 413.790M | 354.662M | 449.578M | 180.349M | 9.12 | 9.00 | 9.00 | 148.71 | 148.71 | 148.71 | 20/20 | minimum < median * 0.60 |
| `main_local0` | `jemalloc` | 176.117M | 164.996M | 193.796M | 146.883M | 8.00 | 7.88 | 7.88 | 208.72 | 208.72 | 208.72 | 20/20 | none |
| `main_local0` | `system` | 161.324M | 148.545M | 167.943M | 124.131M | 1.75 | 1.50 | 1.50 | 1154.91 | 1154.91 | 1154.91 | 20/20 | none |
| `medium_local0` | `hz8` | 81.960M | 79.839M | 87.165M | 65.407M | 3.38 | 3.25 | 3.25 | 66717.59 | 66717.56 | 66717.59 | 20/20 | none |
| `medium_local0` | `mimalloc` | 35.679M | 31.403M | 39.197M | 24.776M | 51.62 | 50.75 | 51.38 | 1155.04 | 1155.04 | 1155.04 | 20/20 | none |
| `medium_local0` | `tcmalloc` | 350.405M | 323.170M | 371.954M | 284.170M | 9.12 | 8.88 | 8.88 | 151.71 | 151.71 | 151.71 | 20/20 | none |
| `medium_local0` | `jemalloc` | 27.140M | 25.247M | 28.038M | 23.321M | 9.12 | 9.12 | 9.00 | 208.72 | 208.72 | 208.72 | 20/20 | none |
| `medium_local0` | `system` | 150.302M | 141.926M | 152.222M | 124.580M | 1.75 | 1.50 | 1.50 | 1154.91 | 1154.91 | 1154.91 | 20/20 | none |
