# HZ8 Current Task

Updated: 2026-11-20

This file is the short restart surface. Detailed experiment history is kept in
`docs/archive/` and the dated benchmark records outside this source tree.

## Current Source

```text
branch: codex/hz8-exact4k-aligned-small
working tree: clean before this organization pass
public default: HZ8 / KeepRefill / SmallTransitionInventory
                + GeneralMediumPage / EntryBoundary-L1A
                + MediumTransitionInventory-L1
```

The public default is the balanced cross-platform line. It keeps fail-closed
ownership, owner-stable remote free, bounded medium retention, and the normal
preload surface. Research flags and diagnostic counters are not part of the
speed default.

## Active Candidate: Exact 4 KiB Aligned Small

The research branch contains the core-owned `h8_malloc_aligned(size,
alignment)` capability. Its current contract is deliberately narrow:

```text
alignment <= 16:
  existing h8_malloc(size) path

size == 4096 and 32 <= alignment <= 4096:
  existing exact 4 KiB small slot identity

other over-aligned shapes:
  unsupported by this candidate; preserve the safe fallback
```

Windows BenchLab same-DLL-path repeat-5 passed the focused candidate gate. The
4 KiB remote-free rows improved by about 2.5x, `phase-churn-4k` by about 37x,
the align-16 control showed no measurable regression, and the candidate's
phase-churn steady RSS was about 15 MiB versus about 88 MiB for the default.
The shared default remains unchanged until the Ubuntu contract, owner-exit,
and paper-candidate matrix gates agree.

## Research Box: Exact-4K Entry Direct (2026-11-20)

`H8_EXACT4K_ENTRY_DIRECT_L1` (opt-in, requires the exact-4K candidate flag)
makes `h8_malloc_aligned` tail-call a hidden exact-4K entry that reuses the
small active-span hit and keeps the fail-closed alignment check. Linux GCC
layer harness: public-aligned / public 90% -> 111%, non-regression PASS,
GCC/Clang contracts and carryover PASS. Windows review/measurement pending.
Record: `docs/HZ8_EXACT4K_ENTRY_DIRECT_L1.md`. Default unchanged.

## Next Order

1. Run Ubuntu GCC/Clang contract, owner-exit, and carryover gates for the
   exact-4K candidate.
2. Run the Ubuntu counter-free paper-candidate comparison with the same
   candidate/default scope and record raw evidence.
3. If both platforms pass, make a small default-promotion patch and retain the
   candidate build as a rollback/ablation lane.
4. Add the proof-only medium natural-alignment contract.
5. Study `4097..65536` with `align <= 4096` as a separate medium research box.

Do not begin large-path or HZ10 work in this branch until the exact-4K
promotion decision is recorded. A new performance change requires a named
box, a before/after measurement, and a matching safety gate.

## Evidence And Decisions

- `docs/HZ8_DOCS_MAP.md`: where to find each kind of document
- `docs/HZ8_ALIGNED_ALLOCATION_ROADMAP_L0.md`: aligned API and promotion gate
- `docs/HZ8_WINDOWS_LANE_STATUS_L1.md`: Windows lane registry
- `docs/HZ8_LINUX_LANE_STATUS_L1.md`: Linux lane registry
- `docs/HZ8_PAPER_FREEZE_L0.md`: paper-candidate identity and freeze rules
- `docs/HZ8_NO_GO_LEDGER.md`: closed directions and promotion boundaries
- `src/README.md`: source ownership map

The previous long-form restart file is preserved at
`docs/archive/current_task_20260905_pre_organization.md`.
