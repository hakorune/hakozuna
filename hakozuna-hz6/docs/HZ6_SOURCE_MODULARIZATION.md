# HZ6 Source Modularization

HZ6 should keep algorithmic contracts common while letting each OS backing and
benchmark profile specialize only where needed. This file tracks the source
cleanup direction before the next optimization pass.

## Current Module Boundaries

| Area | Current files | Contract |
| --- | --- | --- |
| Public API / allocator state | `api/`, `include/` | Owns allocator lifecycle, descriptors, source blocks, stats snapshots. |
| Route | `route/` | `MISS / VALID / INVALID`; exact routes must outrank invalid ranges. |
| Front cache | `frontcache/`, `fronts/` | Owns hot cached objects and class routing. |
| Transfer | `transfer/` | Bounded cross-owner transfer and reuse. |
| Source | `source/`, source-block helpers in `api/` | Reserve/commit/release backing and source-block lifetime. |
| Owner | `owner/` | Owner token/liveness contract. |
| Slot owner side metadata | `api/hz6_allocator_slot_owner_sparse.*` | Diagnostic sparse per-slot owner table and future logical-owner fast-path helper boundary. |
| Policy/profile | `policy/`, capacity flags | Profile semantics and capacity shape. |

## Current Pressure Points

### 2026-06-13 Ubuntu/API Modularization Audit

Worker review confirms the high-level HZ6 layering is still sound:

```text
include/:
  public allocator ABI is intentionally narrow

route/:
  mostly independent route backend/table contract
  stores descriptors as opaque pointers

source/:
  OS memory ops and registry are cleanly separated from fronts

fronts/:
  expected bridge between policy, frontcache, descriptors, route registration,
  and source blocks

preload/:
  libc interposition remains isolated from allocator core; real libc symbol
  resolution lives in a separate preload real-wrapper module. The exported
  malloc/free/realloc hook flow is now split from the preload stats/registry
  implementation.
```

Current cleanup targets:

```text
P0 docs/build hygiene:
  linux/hz6_preload_flags.sh is now the authoritative Ubuntu preload selected
  flag bundle for build_hz6_preload.sh and A/B runners.
  A/B scripts should use key-based hz6_preload_replace_define overrides, not
  positional array indexes.
  build_hz6_preload.sh must honor HZ6_PRELOAD_PRESERVE_PHASE_COUNTERS even
  when a profile builder supplies HZ6_PRELOAD_DEFAULT_CFLAGS, so stats/profile
  DSOs do not silently compile out attribution counters.
  Boundary-off preload smoke must stay warning-clean; MidPage trusted-class
  reuse helpers are guarded to their actual skip-transfer use site.
  thin profile builders should use linux/hz6_preload_profile_builder.sh and
  only describe macro deltas from selected/default.
  workload capacity/hybrid/proxy scripts should use
  linux/hz6_workload_profile_ladder_common.sh for desc/source/route profile
  parsing, shared proxy row expansion, and shared workload gap-diagnostic row
  expansion instead of carrying local copies.
  profile aliases should be registered in HZ6_UBUNTU_PROFILE_REGISTRY.md and
  checked with linux/check_hz6_preload_profile_registry.sh before profile-lane
  commits.
  high-risk no-go/control flags should be explicitly default-off in preload

P1 source split:
  linux/hz6_sources.sh is now the shared source/include manifest for preload,
  benchmark, and R1 smoke builds. Keep new Linux build scripts on this manifest
  unless they deliberately need a smaller proof-only source set.
  Slot-owner sparse metadata is included in this manifest even though selected
  default compiles it mostly inert; elastic/diagnostic lanes must not fail only
  because the split module was omitted from Linux builds.

P2 preload facade:
  hide direct Hz6RouteResult / Hz6ObjectDescriptor use from preload behind
  allocator-owned helpers:
    hz6_preload_alloc()
    hz6_preload_free_if_owned()
    hz6_preload_usable_size_if_owned()
    hz6_preload_realloc_owned_or_copy()

P2 preload module split:
  preload/hz6_preload_hooks.c now owns the libc hook flow, TLS allocator,
  route helper, and the malloc/calloc entry path. The free/realloc/alignment
  tail now lives in preload/hz6_preload_hooks_tail.inc so the top-level file
  stays below the 800-line cleanup threshold without changing hook behavior.
  preload/hz6_preload_midpage.c owns MidPage preload-boundary malloc helper
  code and matching MidPage hint TLS state. Keep it behavior-neutral: do not
  move the main free-order ladder or inline-off malloc body here as cleanup.
  preload/hz6_preload_stats.h exposes only phase counters and allocator
  registration needed by the hook module.
  hakozuna-hz6/preload/hz6_preload.c is now a thin translation unit.
  hakozuna-hz6/preload/hz6_preload_stats.c owns stats aggregation, allocator
  registry state, and the top-level unload hook. The diagnostic print body is
  now split into preload/hz6_preload_stats_print_head.inc,
  preload/hz6_preload_stats_print_mid.inc, and
  preload/hz6_preload_stats_print_tail.inc so the dense report stays isolated
  from hook control flow.
  win/bench_app_like_allocator_build_hz6_capacity_flags_core.ps1 now keeps the
  early capacity helpers, and the dense mixed-clean tail lives in
  win/bench_app_like_allocator_build_hz6_capacity_flags_core_tail.ps1 via a
  dot-sourced split so the core stays below the cleanup threshold.
  win/run_win_hz6_capacity_matrix.ps1 now keeps parameter parsing and
  execution prep, while the family/case/report loop lives in
  win/run_win_hz6_capacity_matrix_tail.ps1 so the launcher stays small enough
  to keep scanning manageable.
  Do not mix future stats/report splits with behavior changes.

P2 linux runner split:
  linux/run_hz6_midpage_payload_trim_ab.sh now keeps only the orchestration,
  argument parsing, and run loop. The large variant matrix lives in
  linux/run_hz6_midpage_payload_trim_ab_variant_flags.inc through the helper
  apply_midpage_payload_trim_variant_flags(). Keep future runner variants in
  that helper rather than growing the top-level script back above the cleanup
  threshold.

P2 route split:
  api/hz6_allocator_route_lookup.c now owns visibility registration,
  visible route lookup, descriptor-storage owner lookup, negative-filter
  helpers, and rehome logic. Keep api/hz6_allocator_route.c focused on exact
  route lookup/register/unregister and tombstone management.

P2 source run split:
  api/hz6_allocator_source_run.c now owns source-run inline meta, reusable
  run selection, slot bookkeeping, elastic depot run metadata, and dry-run
  accounting. Keep api/hz6_allocator_source_block_create.c focused on source
  block creation and failure-state diagnostics. The shared declarations live
  in api/hz6_allocator_source_run.h.

P2 config split:
  include/hz6_config.h is now a thin aggregate over hz6_config_core.h and
  hz6_config_late.h so the large macro table stays module-sized without
  changing the config surface.

P3 internal type split:
  split api/hz6_allocator_types.h into narrower descriptor/source-block/core
  internal type headers once the current preload lane is stable
```

Largest current coupling hubs:

```text
api/hz6_allocator_types.h:
  central internal coupling hub for allocator, descriptors, source blocks,
  route cache, active maps, backend state, and stats-owned internals

api/hz6_allocator_route.c:
  exact route lookup/register/unregister and tombstone compact

api/hz6_allocator_route_lookup.c:
  visibility registry, visible lookup, descriptor-storage owner lookup,
  negative-filter helpers, and rehome logic

api/hz6_allocator_source_run.c:
  source-run inline meta, reusable run selection, slot bookkeeping, elastic
  depot run metadata, and dry-run accounting

api/hz6_allocator_source_run.h:
  internal declarations shared between source_run and source_block_create

include/hz6_config.h:
  thin aggregate over hz6_config_core.h and hz6_config_late.h

preload/hz6_preload_hooks_tail.inc:
  free/realloc/alignment/usable-size tail for the preload hooks TU

api/hz6_allocator_route_last_hit.c:
  per-allocator exact-pointer last-hit route cache validation, fill, and clear

api/hz6_allocator_route_owner_locality.c:
  owner-locality index register/unregister, memory accounting, and locality
  hint lookup

api/hz6_allocator_route_shared_directory.c:
  shared exact-route directory, elastic overflow invalid ranges, shared-dir
  dry-run diagnostics, and shared-dir first lookup helpers

api/hz6_allocator_source_block_create.c:
  source-block allocation, source-run bitmap, descriptor map ownership,
  elastic depot, dry-run stats, and creation flow

api/hz6_allocator_source_block_range_index.c:
  source-block page-range side index registration, unregistration, lookup,
  diagnostics counters, and small-run armed count ownership

fronts/hz6_front_reuse_transfer.c:
  transfer reuse core plus elastic depot diagnostics, source-run locality,
  slot-owner metadata, descriptor rehome, and route replacement dry-runs

fronts/hz6_front_source_block.c:
  source-run reuse, descriptor acquisition, invalid-range registration, exact
  route registration, source-block lifetime, and prefill orchestration

source/linux_source_mmap_memory.c:
  Linux mmap backing plus retained mapping cache, 64K retain stack, TLS
  retained no-go lane, and stats

preload/hz6_preload.c:
  thin preload translation unit.

preload/hz6_preload_stats.c:
  preload stats aggregation/printing and allocator registry. The unload report
  body is split into head/mid/tail inc fragments and intentionally isolated
  from hook control flow.

preload/hz6_preload_stats_print_head.inc:
  first half of the unload report body, including registry aggregation setup
  and the main summary counters.

preload/hz6_preload_stats_print_mid.inc:
  middle of the unload report body, including runmeta detail output.

preload/hz6_preload_stats_print_tail.inc:
  diagnostic memory-attribute block plus phase/wrapper detail output.

preload/hz6_preload_hooks.c:
  libc hook entry points, TLS allocator creation, route ownership checks,
  realloc/calloc behavior, and MidPage malloc-boundary dispatch.

linux/run_hz6_midpage_payload_trim_ab.sh:
  workload runner orchestration and run loops for the midpage payload trim A/B
  lane.

linux/run_hz6_midpage_payload_trim_ab_variant_flags.inc:
  variant-to-flag matrix for the midpage payload trim A/B lane.
```

Header-inline risk rule:

```text
Keep tiny proven hot accessors inline.
Do not move broad diagnostic or policy logic into headers by default.
Header helpers that mutate stats or inspect descriptor/source internals make
preload and unrelated translation units sensitive to code layout and macro
drift. The route header-inline and active-map code-shape attempts are no-go
evidence for this risk.
```

### Slot Owner Side Metadata Is Now Split From Front Reuse

`hz6_front_reuse_transfer.c` should stay focused on transfer reuse and front
activation.  The sparse slot-owner table used by SlotOwnerSparseMeta-L1 and
SlotOwnerConsumerDryRun-L1 now lives in:

```text
api/hz6_allocator_slot_owner_sparse.h
api/hz6_allocator_slot_owner_sparse.c
```

Contract:

```text
producer note:
  records SourceBlock pointer, block ptr, slot index, generation, owner16

consumer dry-run:
  runs only after the existing descriptor owner path computes the real answer
  may report would_skip_l2 only when generation and owner match the real answer
  must report false_positive if sparse metadata would have lied

future behavior:
  SlotOwnerLogicalOwnerFastPath-L1 may answer logical owner equality only for a
  generation-checked sparse owner match.
  miss / stale / mismatch must fall back to the existing descriptor-owner path.
  The broad owner_equal() entry-point version is safety-clean but speed no-go;
  do not retry it without a narrower admission gate.
```

Do not move this table back into a front helper.  It is not a frontcache policy;
it is owner-path side metadata shared by producer and consumer observations.

### SourceBlock Is Too Heavy

`Hz6SourceBlock` currently stores both source lifetime fields and source-run
slot metadata:

```text
source lifetime:
  ptr / bytes / source kind / release callback / route backend / ref_count

source-run slot policy:
  slot bytes / class id / slot count / used count / hint / bitmap
```

This is clean logically, but expensive for high-capacity Larson lanes because
the run bitmap is present in every static source-block entry.

Current selected Larson lowest-RSS lane:

```text
ownerlocalityfast-rsscap-2-desc160k-front4k-thindesc-nobackptr-noroutebackptr-dir192k-routepacked-routebytes16-storageowner16-ownersourcel2-source16k-route192k-run512
```

Route capacity is now at the clean lower bound for the selected run512 shape.
The run512 route re-check found that route160k-run512 and route128k-run512
saturate during full-10k warmup: `route_active_current` reaches table capacity,
with `route_register_fail=3` and `alloc_fail=1`. RoutePackedMeta-L1 then reduced
the hot route entry to 24 bytes plus a side bytes array. RoutePackedMeta-L2
stores route bytes as `uint16_t(bytes - 1)` and moves the selected lowest-RSS
row to `48.367M / 449144 KB` in same-run repeat-3. Further RSS work should
target descriptor table/lifecycle or a broader route/descriptor ownership
representation, not another static route cut.

SourceBlockPackedFlags-L1 is the closed small source-block layout candidate:

```text
flag:
  HZ6_SOURCE_BLOCK_PACKED_FLAGS_L1

change:
  pack source_kind / active / route_registered / run_active into one flag word
  keep source_release inline
  keep OwnerSourceSideMeta-L2 storage-owner pointer inline

diagnostic sizeof check:
  selected routepacked/routebytes16/L2 shape:
    source_block_entry_bytes 144 -> 128

Larson T16 main 10k repeat-3:
  sourceblockpacked alone:
    41.070M ops/s
    435304 KB
  combined with FrontCachePackedMeta-L1:
    40.837M ops/s
    426084 KB
```

Read:

```text
This is a low-risk RSS component before a larger source-run side-table split.
It does not change source-run slot semantics, route invalid-range ordering, or
source release ownership. The isolated repeat-3 closeout is clean, and the
combined FrontCachePackedMeta-L1 + SourceBlockPackedFlags-L1 lane is now the
current clean minimum-RSS candidate/sibling.
```

Static descriptor-capacity trimming is also effectively at the lower bound for
the current representation:

```text
desc160k route192k run512:
  40.578M ops/s
  499804 KB
  clean repeat-3 control

desc158k route192k run512:
  40.400M ops/s
  498080 KB
  clean tiny-RSS sibling/control

desc156k and below:
  warmup no-go
  descriptor_exhausted=3
  alloc_fail=1
```

Read:

```text
Static descriptor cuts can save only about 1.7MB more before warmup failure.
Descriptor layout slimming is now the better RSS path. The no-backptr L1
removes the allocator back-pointer from `Hz6ObjectDescriptor` and passes
allocator explicitly to descriptor lifecycle helpers:

```text
baseline run512:
  descriptor_entry_bytes = 48
  descriptor_table_bytes = 127926272
  repeat-3 = 40.498M / 499812 KB

no-backptr run512:
  descriptor_entry_bytes = 40
  descriptor_table_bytes = 106954752
  repeat-3 = 40.710M / 476784 KB

descriptor layout L2 dry-run:
  ownerless_hot_entry_bytes = 32
  ownerless_hot_table_bytes = 85983232
  ownerless_hot_savings_bytes = 20971520
  owner16_hot_entry_bytes = 40
  owner16_hot_savings_bytes = 0

side-owner16 L1 behavior:
  descriptor_entry_bytes = 32
  descriptor_table_bytes = 96468992
  one-run = 46.490M / 475672 KB
  no-go:
    route_invalid = 11739
    remote_free_transfer_fail = 11739
    lifecycle_foreign_free_invalid = 11739

descriptor-source diagnostic:
  no-backptr run512:
    descriptor_source_route_allocator_mismatch ~= 447.5M
    safety clean
  side-owner16 run512:
    descriptor_source_route_allocator_mismatch ~= 393.3M
    safety no-go

storage-owner16 L1 behavior:
  descriptor_entry_bytes = 32
  repeat-3 = 42.024M / 444520 KB
  safety clean
```

Read:

```text
Static descriptor cuts are exhausted, but descriptor layout still has useful
RSS headroom. No-backptr is a strong comparison control, routebytes16 is the
clean route-entry comparison control, and the current selected lowest-RSS
balance sibling is OwnerSourceSideMeta-L2 over the routebytes16/routepacked/
no-routebackptr/dir192k lane.
Packing owner slot/generation into 16-bit fields is not useful by itself
because alignment keeps the entry at 40 bytes. The first side-owner16 behavior
lane confirms that a 32-byte hot descriptor is mechanically possible, but
allocator-local side-owner metadata is not a safe cross-owner representation.
The descriptor-source diagnostic confirms that route rehome intentionally makes
route owner and descriptor-storage owner diverge at very high frequency. Side
owner metadata therefore needs a descriptor-storage owner source, not merely
the current allocator or `route.route_allocator`. StorageOwner16-L1 validates
that storage-owner keyed side metadata can be safety-clean, but it is RSS-first
evidence/control rather than selected because it saves RSS versus routepacked
while losing about 12% throughput.
```
```

### Route Table Is Already Capacity-Bounded

The route capacity ladder found:

```text
route224k:
  clean control

route192k:
  clean route-capacity control

route160k / route128k:
  warmup no-go from route saturation
```

Do not trim route capacity again under the current representation.
SourceBlockMetaSlim-L1 moved the previous selected lowest-RSS sibling to
route192k-run512. RoutePackedMeta-L1 superseded DescriptorNoBackptr and
SourceBlock no-route-backptr controls, and RoutePackedMeta-L2 routebytes16 is
the clean route-entry comparison control. OwnerSourceSideMeta-L2 is the current
selected lowest-RSS balance sibling. FrontCachePackedMeta-L1 and
SourceBlockPackedFlags-L1 are component lower-RSS controls/candidates, and the
combined packed lane is the current clean minimum-RSS candidate/sibling.
StorageOwner16 is RSS-first descriptor side metadata evidence/control, not
selected.
Route160k-run512 and route128k-run512 remain no-go controls.

## Next Refactor Candidate

### SourceBlockMetaSlim-L1

Goal:

```text
reduce static SourceBlock metadata RSS without changing route/source lifetime
semantics.
```

Safe first experiments:

```text
1. compile-time run-slot ladder:
   HZ6_SOURCE_RUN_MAX_SLOTS = 2048 / 1024 / 512
   paired with the selected route192k Larson lane

2. source-run metadata split:
   keep Hz6SourceBlock lifetime fields compact
   move run bitmap / run policy fields to a side metadata table

3. lazy run metadata:
   allocate or attach run metadata only when a block becomes a source-run block
```

Implemented experiment lanes:

```text
ownerlocalityfast-rsscap-2-desc160k-front4k-thindesc-source16k-route192k-run2048
ownerlocalityfast-rsscap-2-desc160k-front4k-thindesc-source16k-route192k-run1024
ownerlocalityfast-rsscap-2-desc160k-front4k-thindesc-source16k-route192k-run512
```

Runner:

```powershell
.\win\run_win_hz6_selected_family.ps1 -LarsonSourceRunMetaSlim
```

Initial repeat-3 result:

```text
route192k:
  44.610M ops/s
  628844 KB

route192k-run1024:
  44.396M ops/s
  518256 KB

route192k-run512:
  48.512M ops/s
  499820 KB
  clean previous selected lowest-RSS sibling/control

route192k-run512-no-backptr:
  40.710M ops/s
  476784 KB
  clean descriptor-layout control

routepacked/no-routebackptr/dir192k:
  47.616M ops/s
  456048 KB
  clean RoutePackedMeta-L1 control

routebytes16/routepacked/no-routebackptr/dir192k:
  48.367M ops/s
  449144 KB
  clean route-entry comparison control

storageowner16/routepacked/no-routebackptr/dir192k:
  42.024M ops/s
  444520 KB
  clean RSS-first descriptor side metadata evidence/control

storageowner16/ownersourcel2/routebytes16/routepacked/no-routebackptr/dir192k:
  40.754M ops/s
  439912 KB
  clean selected lowest-RSS balance sibling

frontcachepacked over OwnerSourceSideMeta-L2:
  41.131M ops/s
  430692 KB
  clean lower-RSS component candidate/control in the SourceBlockPacked
  closeout matrix

sourceblockpacked over OwnerSourceSideMeta-L2:
  41.070M ops/s
  435304 KB
  clean lower-RSS SourceBlock metadata component candidate/control

frontcachepacked + sourceblockpacked over OwnerSourceSideMeta-L2:
  40.837M ops/s
  426084 KB
  clean current minimum-RSS candidate/sibling
```

Run512 attribution check:

```text
descriptor_table_bytes       = 127926272
route_table_bytes            = 100663296
source_block_table_bytes     = 37748736
frontcache_table_bytes       = 33560576
ownerlocality_index_bytes    = 18874368
source_block_payload_bytes   = 24969216
```

Read:

```text
SourceBlockMetaSlim-L1 and SourceBlockPackedFlags-L1 succeeded as bounded
SourceBlock layout cuts.
The next static layout target is no longer another SourceBlock flag pack or
static route-capacity cut.
Route192k is the clean lower bound under run512; desc158k is the clean static
descriptor-capacity boundary and desc156k/below fail. Descriptor no-backptr L1
succeeded as the next layout target by reducing descriptor entry size from 48
to 40 bytes. RoutePackedMeta-L2 routebytes16 is now the clean route-entry
comparison control, OwnerSourceSideMeta-L2 supersedes it as the selected
low-RSS route/descriptor metadata shape, and combined packed is the current
minimum-RSS sibling/candidate. Descriptor layout L2 dry-run shows owner16 packing is a dead end without
another field move, while ownerless hot descriptor metadata projects a 32-byte
entry. Side-owner16 L1 reached the 32-byte entry but failed safety because the
side owner table is allocator-local and does not reliably read foreign
descriptor ownership. StorageOwner16-L1 makes that side metadata safety-clean
by using descriptor storage ownership, but the throughput loss keeps it as
RSS-first evidence/control instead of selected.
```

Before the metadata-layout experiment, keep small shared helpers out of the
platform files:

```text
source/hz6_source_util.h:
  common reserve-size rounding for Linux mmap and Windows VirtualAlloc backing

api/hz6_allocator_scavenge_internal.h:
  shared descriptor scavenge cost calculation
```

Acceptance:

```text
Larson full-10k:
  throughput within -5% of route192k
  RSS lower than route192k
  safety counters stay zero

Other selected family rows:
  unchanged unless explicitly run with the new source-block lane
```

No-go:

```text
route_register_fail > 0
source_block_exhausted > 0
alloc_fail > 0
source block release leaves exact routes or invalid ranges behind
mixed/larger/random selected rows are affected by a Larson-only experiment
```

## Refactor Rules

Keep these stable:

```text
Route:
  exact VALID outranks invalid range INVALID
  owned-looking invalid must not become MISS

Descriptor:
  descriptor generation changes on reuse
  thin descriptor lanes must not starve normal descriptor allocation

SourceBlock:
  invalid range stays while any materialized or detached slot is retained
  source release only after routes and retained slots are gone

Transfer:
  bounded; no unbounded cross-owner backlog
```

Do not mix these changes in one experiment:

```text
SourceBlock metadata slimming
remote handoff policy
frontcache spill/borrow/cap
descriptorless governor
```

The next implementation should be a narrow metadata layout experiment, not a
new allocator policy.

## 2026-08-25 Cleanup Wave: Source Size Boundary

The remaining large HZ6 and Windows comparison modules were split without
changing allocator behavior or benchmark flags. The root translation units
remain the stable entry points; the extracted files are included or dot-sourced
in the same scope as before.

```text
api/hz6_allocator_malloc.c:
  public hz6_malloc entry -> api/hz6_allocator_malloc_entry.inc

api/hz6_allocator_remote_pending_inbox.c:
  external ticket publish/resolve path ->
  api/hz6_allocator_remote_pending_inbox_external.inc

bench/hz6_allocator_bench.c:
  remote/reuse/phase-reuse modes and CLI main ->
  bench/hz6_allocator_bench_modes.inc

preload/hz6_preload_stats_print_mid.inc:
  report tail -> preload/hz6_preload_stats_print_mid_tail.inc

include/hz6_stats_snapshot_fields.inc:
  snapshot field tail -> include/hz6_stats_snapshot_fields_tail.inc

include/hz6_config_late.h:
  late configuration tail -> include/hz6_config_late_tail.h

win/bench_allocator_compare.c:
  HZ8 diagnostic report tail -> win/bench_allocator_compare_hz8_stats.inc

win/build_win_allocator_suite.ps1:
  HZ11 matrix function and final artifact copy ->
  win/build_win_allocator_suite_hz11.ps1 and
  win/build_win_allocator_suite_finalize.ps1
```

The source-size audit currently reports no tracked HZ6/HZ8/Windows C, H, INC,
or PowerShell source at 1000 lines or more. The extracted `.inc` and dot-sourced
PowerShell files are intentionally fragments, not standalone entry points.

Validation for this cleanup:

```text
PowerShell parser: modified build scripts, 0 errors
HZ6 Windows benchmark build: PASS
Windows allocator suite HZ8-only build: PASS
git diff --check: PASS
```

Keep this cleanup separate from allocator policy work. The next research box
should target HZ8 paper-freeze evidence and exact-4K promotion decisions, not
reopen HZ6 behavior. HZ6 remains reference/control evidence unless a focused
experiment explicitly names a HZ6 lane.
