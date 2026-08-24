# HZ8 Paper Candidate 1 Windows Qualification

Date: 2026-08-24

Status: preliminary contract PASS; final clean-tree rerun required.

## Identity

```text
allocator behavior base SHA:
  69ebb31333a84a2aeef33c5c9cd16c8acc2e6608

benchmark SHA:
  bc66b7cdfe7b2bd58306c56e2b5367e5f10cc5f9

candidate:
  hz8-paper-candidate-1 / QUALIFYING
```

This run includes documentation and test-harness work in the allocator
worktree. No file under `hakozuna-hz8/src/` or `hakozuna-hz8/include/` changed.
Re-run from the clean qualification commit before changing the candidate to
`FROZEN`.

## Environment

```text
OS:
  Microsoft Windows 11 Pro 10.0.26200

CPU:
  AMD Ryzen 9 9950X 16-Core Processor
  32 logical processors

RAM:
  66156654592 bytes visible

compiler:
  clang-cl 18.1.8
  target x86_64-pc-windows-msvc
```

## Commands

```powershell
& .\win\build_win_allocator_suite.ps1 -OnlyHz8

1..10 | ForEach-Object {
    & .\out_win_suite\h8_smoke_hz8.exe
}

1..5 | ForEach-Object {
    & .\out_win_suite\h8_safety_stress_hz8.exe
}
```

`-OnlyHz8` now builds all three candidate artifacts:

```text
bench_mixed_ws_hz8.exe
h8_smoke_hz8.exe
h8_safety_stress_hz8.exe
```

The safety executable is diagnostic and must not be speed-ranked.

## Results

| Gate | Repeats | Result |
|---|---:|---|
| counter-free default build | 1 | PASS |
| owner-exit/default smoke | 10 | 10/10 PASS |
| boundary/owner-exit/duplicate safety stress | 5 | 5/5 PASS |

Stable smoke output:

```text
arena=68719476736 committed=393216 owners=20 local=0 remote=0
```

Stable safety output:

```text
safety_stress owners=9 owner_exit=8 handoff=68 remote=8192
collect=0 duplicate_claim=1 invalid=7
```

The nonzero duplicate and invalid counts are expected exercised guard paths.
`debug_hard_gates_clean()` passed on every run.

## Artifact SHA-256

| Artifact | SHA-256 |
|---|---|
| `bench_mixed_ws_hz8.exe` | `787D0B5C0CEACC36859648D2271FADC5A009DC6F3A03B01C6E1AC7AC2EEEFAE0` |
| `h8_smoke_hz8.exe` | `D11E9FACD214548EF4E71FADBF769F2F9FC7DFED7084CC9F64AAE81C931CF47A` |
| `h8_safety_stress_hz8.exe` | `9650DA4B34EE35BC78C6200C7867DD10C5ADEFBC1C8C5A3B7C7FE61A26ABCCD5` |

Raw logs are private under:

```text
private/raw-results/windows/hz8-paper-candidate-1-qualification/20260824/
```

## Cross-Platform Contract Check

WSL2 forced rebuilds with GCC and Clang both passed `h8_smoke` and
`h8_safety_stress`. This validates source portability only. It is not native
Ubuntu performance or paper-ranking evidence.

Raw WSL logs are private under:

```text
private/raw-results/wsl/hz8-paper-candidate-1-qualification/20260824/
```

## Remaining Before Freeze

- commit the documentation and portable safety-test harness
- repeat this qualification from a clean worktree
- run native Ubuntu GCC/Clang qualification
- run Windows owner-exit focused/scaling/carryover BenchLab gates
- produce fresh Windows and native Ubuntu allocator matrices
- run touched RSS and real-application lanes
- complete the claim-evidence map

