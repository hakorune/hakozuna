# HZ8 Source Map

This is a behavior-neutral ownership map for `src/`. The Makefile currently
builds every `src/*.c` file into each selected lane, so these are logical
responsibility boundaries rather than independent libraries.

## Entry, platform, and shared state

- `h8_core.c`: public allocation/free entry and top-level dispatch
- `h8_system.c`: process-level initialization and system-facing helpers
- `h8_platform.c`, `h8_platform.h`: OS backing and synchronization boundary
- `h8_arena_gate.c`: arena admission and address validation boundary
- `h8_preload_boundary.c`: preload ABI boundary
- `h8_internal.h`, `h8_runtime_types.h`, `h8_runtime_types_global.inc`: shared
  declarations and runtime state
- `h8_handoff.c`: cross-module handoff helpers
- `h8_class_map.h`, `h8_used_count.h`: class and accounting utilities

## Small objects and slot identity

- `h8_small_local.c`, `h8_small_local_query_realloc.inc`: local small alloc,
  free, query, and realloc paths
- `h8_slot_geometry_inline.h`, `h8_slot_state_inline.h`, `h8_slot_state.c`:
  slot geometry and validity state
- `h8_small_available_index.c`, `h8_small_available_index.h`: opt-in available
  class/index research box
- `h8_small_transition_inventory.c`, `h8_small_transition_inventory.h`:
  promoted transition inventory
- `h8_small_partial_transition_depot.c`,
  `h8_small_partial_transition_depot.h`: research-only recovery box
- `h8_small_reuse_visibility_shadow.c`,
  `h8_small_reuse_visibility_shadow.h`: diagnostic shadow evidence

## Ownership and remote free

- `h8_remote_inbox.c`: remote publication and owner-side collection
- `h8_owner_control.c`: owner state and ownership decisions
- `h8_owner_lists.c`: owner list management
- `h8_owner_exit.c`: detach and exit draining

The ownership contract is documented in `docs/HZ8_OWNERSHIP_CONTRACT.md` and
the lifecycle details are in `docs/HZ8_OWNER_LIFECYCLE.md`.

## Medium objects

- `h8_medium.c`, `h8_medium.h`: medium entry and public medium types
- `h8_medium_alloc.inc`, `h8_medium_common.inc`, `h8_medium_query.inc`:
  medium allocation, shared helpers, and query paths
- `h8_medium_arena.c`, `h8_medium_registry.c`, `h8_medium_lease.c`:
  run storage, registry, and lease/lifetime boundaries
- `h8_medium_slots.c`, `h8_medium_residency.c`,
  `h8_medium_retention_shadow.c`: slot state, residency, and retention
- `h8_medium_remote.c`, `h8_medium_remote_impl.inc`,
  `h8_medium_remote_impl_part1.inc`, `h8_medium_remote_impl_part2.inc`:
  remote publish, resolve, and implementation bodies
- `h8_medium_page_backend.c`, `h8_medium_page_backend.h`,
  `h8_medium_page_shadow.c`, `h8_medium_page_shadow.h`: page backend and
  diagnostic page shadow
- `h8_medium_page8k_remote.c`, `h8_medium_page8k_remote.h`,
  `h8_medium_page8k_remote_disabled.c`, `h8_medium_page8k_dispatch.inc`,
  `h8_medium_page8k_residency.inc`: Page8K research and compatibility paths
- `h8_medium_domain_shadow.c`, `h8_medium_domain_shadow.h`,
  `h8_medium_domain_shadow_disabled.inc`: diagnostic domain/shadow paths

Keep diagnostic shadow accounting out of the production speed path. The
medium promotion and rollback boundaries are recorded in the lane documents.

## Direct-large, pressure, and diagnostics

- `h8_direct_large.c`, `h8_direct_large_hotcold.inc`: direct-large allocation
  and opt-in hot/cold profiles
- `h8_orphan_adoption.c`: opt-in orphan adoption evidence
- `h8_pressure_controller.c`: pressure and retention policy hooks
- `h8_reclaim_shadow.c`, `h8_reclaim_shadow.h`: reclaim diagnostic shadow
- `h8_adaptive_shadow.c`, `h8_adaptive_shadow.h`: adaptive diagnostic shadow
- `h8_magazine_tail_shadow.c`, `h8_magazine_tail_shadow.h`: magazine-tail
  diagnostic shadow
- `h8_hz9_local_mag_shadow.c`: HZ9 lineage experiment; never a HZ8 default

These files are research or diagnostic surfaces unless a lane document says
otherwise. Build-target existence does not promote a lane.

## Statistics

- `h8_stats.c`, `h8_stats_public.c`: public stats entry and snapshot
- `h8_stats_impl.inc`, `h8_stats_impl_part1.inc`,
  `h8_stats_impl_part1_body.inc`, `h8_stats_impl_part2.inc`,
  `h8_stats_impl_part2_body.inc`, `h8_stats_query.inc`: stats implementation
  bodies and query helpers

Production speed builds must not gain diagnostic atomics merely because a
stats implementation exists. Use the named diagnostic build when measuring
attribution counters.

## Cleanup rules

1. Preserve `MISS` / `VALID` / `INVALID` and generation checks.
2. Keep production hot paths free of diagnostic atomics.
3. Put new behavior behind one named compile-time box with an immediate
   rollback flag or target.
4. Split a module only when ownership is clear and both sides have a test or
   contract; do not refactor only to reduce line count.
5. Update the Windows/Linux lane registries and `docs/HZ8_NO_GO_LEDGER.md`
   when a box is promoted, held, or closed.
