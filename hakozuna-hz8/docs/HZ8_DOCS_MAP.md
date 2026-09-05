# HZ8 Document Map

This map keeps the HZ8 documentation readable while preserving detailed
research history. A document should have one primary job and one canonical
location.

## Restart and public position

| Document | Responsibility |
|---|---|
| `../current_task.md` | Current branch, active decision, and next executable gates |
| `../README.md` | Public allocator position, supported contract, and user-facing status |
| `docs/README.md` | Human entry point to this directory |
| `src/README.md` | Source responsibility map and cleanup rules |

## Lane and release status

| Document | Responsibility |
|---|---|
| `HZ8_WINDOWS_LANE_STATUS_L1.md` | Windows public, candidate, diagnostic, and closed lanes |
| `HZ8_LINUX_LANE_STATUS_L1.md` | Linux public, opt-in, and closed lanes |
| `HZ8_PUBLIC_RELEASE_PREP.md` | Release checklist and compatibility notes |
| `HZ8_V1_1_RELEASE.md` | Historical v1.1 release record |
| `HZ8_BENCH_GATE.md` | Build and benchmark gate contract |
| `HZ8_PAPER_FREEZE_L0.md` | Paper-candidate identity and freeze rules |

## Contracts and architecture

| Document | Responsibility |
|---|---|
| `HZ8_ARCHITECTURE.md` | High-level allocator architecture |
| `HZ8_OWNERSHIP_CONTRACT.md` | MISS/VALID/INVALID and ownership rules |
| `HZ8_OWNER_LIFECYCLE.md` | Attach, transition, exit, and drain lifecycle |
| `HZ8_PRELOAD_SHIM_SURFACE_F1.md` | Preload ABI and compatibility surface |
| `HZ8_ALIGNED_ALLOCATION_ROADMAP_L0.md` | Exact-4K and future natural-medium alignment plan |
| `HZ8_RESEARCH_INTEGRATION_ROADMAP_L0.md` | Relationship to HZ10-HZ12 evidence |

## Active research records

Current research records include the medium/page, small transition, direct
large, retention, and pressure boxes. Their lane status must also be reflected
in the Windows/Linux registry files:

- `HZ8_GENERAL_MEDIUM_DEFAULT_INTEGRATION_L1.md`
- `HZ8_MEDIUM_TRANSITION_RESOLVE_L1.md`
- `HZ8_PAGE8K_R3_INTEGRATED_GATE.md`
- `HZ8_PAGE8K_RANGE4097_L1.md`
- `HZ8_SMALL_TRANSITION_INVENTORY_L1.md`
- `HZ8_SMALL_PARTIAL_TRANSITION_DEPOT_L1.md`
- `HZ8_LARGE_DIRECT_OWNED_L1.md`
- `HZ8_LARGE_DIRECT_DEFAULT_PROBE_L1.md`
- `HZ8_REUSABLE_SPAN_MAGAZINE_L1.md`
- `HZ8_REUSABLE_SPAN_MAG32_L1.md`

An active record explains the hypothesis, measurement, decision, and rollback
box. It should not silently change the public default.

## Paper evidence and benchmark records

- `HZ8_PAPER_CLAIM_EVIDENCE_MAP.md`: claim-to-evidence audit
- `HZ8_PAPER_CURRENT_HEAD_MATRIX.md`: current candidate matrix destination
- `HZ8_PAPER_PUBLIC_MATRIX_UBUNTU_X86_64.md`: historical public snapshot
- `HZ8_LINUX_WORKING_SET_PARITY_L0.md`: Linux working-set parity evidence
- `HZ8_MT_LANE_REMOTE_PERCENT_SNAPSHOT.md`: remote-free workload snapshot
- `ALLOCATOR_MATRIX.md`: allocator matrix conventions

Raw and long-form run output belongs in the benchmark result directories, not
in `current_task.md` or the lane registries.

## Closed and archived history

- `HZ8_NO_GO_LEDGER.md`: short decision ledger for closed or rejected ideas
- `archive/`: superseded current-task snapshots and historical design records
- `../../docs/benchmarks/`: public benchmark summaries outside the HZ8 source tree

When a current document becomes obsolete, preserve it under `archive/` with a
date and a reason. Do not delete evidence merely to shorten the index.
