# HZ8 Aligned Allocation Roadmap L0

Date: 2026-08-25

Status: exact-4K research implementation committed; public-default promotion
and medium-alignment work are pending.

## Scope

This document owns the HZ8 core/API boundary for aligned allocation. BenchLab
commit `9cdcf01` owns the Windows adapter, manifests, and measurement contract.

Current source identity:

```text
branch: codex/hz8-exact4k-aligned-small
commit: 28537a0e
```

The paper candidate and public default are unchanged. This branch is a research
sibling and must not update the behavior-base SHA until its release gates pass.

## Current Exact-4K Contract

`h8_malloc_aligned(size, alignment)` is the single core-owned capability API.
In the research build:

```text
alignment <= 16:
  existing h8_malloc_inner(size)

size == 4096 and 32 <= alignment <= 4096:
  existing exact 4 KiB small class

all other over-aligned shapes:
  NULL
```

The returned pointer is the ordinary HZ8 slot identity. There is no interior
pointer, side map, aligned-specific free function, or alternate owner state.

The contract test proves ordinary 4 KiB allocation, exact aligned allocation,
reuse, route/usable-size identity, interior/stale rejection, owner exit, remote
free, and unsupported-shape rejection. The final alignment check in
`h8_aligned.c` is a fail-closed guard; the span/slot geometry is the authority.

## Next Decision: Exact-4K Promotion

Promote the exact route only after all of these pass:

- MSVC/clang-cl contract;
- Ubuntu GCC and Clang contract;
- owner-exit/carryover qualification with no timeout or residue;
- release counter-free repeat-3 screening;
- two fresh release repeat-5 batches;
- phase-churn throughput at least 85% of the align-16 control and at least 10x
  the old size-only fallback;
- exact local throughput within 3% of ordinary `h8_malloc(4096)`;
- bounded steady/final RSS and separate VA reporting;
- zero native NULL, postcondition failure, route mismatch, or hard safety gate.

On GO, retain `H8_EXACT4K_ALIGNED_SMALL_L1` as an ablation flag but include it
in `HZ8_DEFAULT_CFLAGS`. Keep the research target for one release as rollback
evidence.

## Medium Natural Alignment Evidence

The default medium class geometry is:

| class | run | slots | natural alignment |
|---:|---:|---:|---:|
| 8 KiB | 64 KiB | 8 | 8 KiB |
| 16 KiB | 64 KiB | 4 | 16 KiB |
| 24 KiB | 64 KiB | 2 | 8 KiB |
| 32 KiB | 64 KiB | 2 | 32 KiB |
| 48 KiB | 128 KiB | 2 | 16 KiB |
| 64 KiB | 128 KiB | 2 | 64 KiB |

Direct medium payloads are aligned to `run_size`. Chunk-carve payloads begin
in a 16 MiB-aligned chunk and each carve offset is rounded to `run_size`.
Every slot size is a multiple of 4096. Therefore every current medium slot is
naturally 4096-aligned if these invariants remain true.

This is not yet a public contract. Add a proof-only test before changing
`h8_malloc_aligned`:

```text
tests/h8_medium_natural_alignment_contract.c
```

It must cover every slot in every class, fresh/reused runs, direct reserve,
global/sharded chunk carve, local free, R90/R99 remote free, owner exit,
adoption, route validation, usable size, interior/stale rejection, and final
residue.

## Medium Research Extension

After the proof passes, add a separate flag:

```text
H8_MEDIUM_ALIGNED_4K_L1
```

The first eligibility rule stays conservative:

```c
h8_medium_size_supported(size) &&
alignment <= 4096 &&
spec->run_size % alignment == 0 &&
spec->slot_size % alignment == 0
```

Eligible requests use `h8_malloc_inner(size)` and the existing medium
owner/free/reclaim machinery. No new run type or aligned metadata is allowed.

Boundary sizes:

```text
4097, 8192, 8193, 16384, 16385, 24576,
24577, 32768, 32769, 49152, 49153, 65536
```

After the 4096-alignment lane passes, the same divisibility rule may expose the
full natural alignment of each class. Do not encode the class table in an
adapter.

## Non-Natural And Direct-Large Boundary

An arbitrary slot cannot satisfy alignment larger than its natural alignment.
For example, an arbitrary 8 KiB slot cannot guarantee 16 KiB alignment.

The current direct-large path also places `user_ptr` after
`H8_DIRECT_LARGE_HEADER_BYTES`, so raw page alignment does not prove user
alignment.

These shapes require a separate design:

- aligned-slot selection with fragmentation accounting;
- dedicated aligned runs when selection wastes too much capacity;
- aligned direct-large pointer/header metadata;
- explicit fallback for unsupported shapes.

Do not add an interior pointer to small or ordinary medium allocation merely
to unify this boundary.

## Preload Boundary

The Linux preload surface currently delegates `posix_memalign`,
`aligned_alloc`, and `memalign` to `RTLD_NEXT` when available. This remains the
compatibility fallback until the core exact/medium API is promoted.

A later preload bridge must try the core API first for supported shapes, retain
each API's argument rules, fall back explicitly, and prove `free`, `realloc`,
and `malloc_usable_size` for both HZ8-owned and fallback-owned pointers.

## Source Work Order

```text
1. qualify exact 4K without source changes
2. promote exact 4K only on GO
3. add medium natural-alignment proof only
4. add H8_MEDIUM_ALIGNED_4K_L1 research behavior
5. qualify medium alignment on Windows and Ubuntu
6. bridge preload aligned entrypoints
7. design non-natural/direct-large alignment from measured demand
```

## Rule

```text
If existing HZ8 geometry already guarantees the requested alignment, expose
that fact through the core API and keep the existing object identity. If it
does not, fail explicitly until a separate ownership-safe design is proven.
```
