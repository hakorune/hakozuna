# HZ8Exact4KEntryDirect-L1

Date: 2026-11-20. Status: **mechanism GO on Linux GCC (native layer harness)**;
flag is opt-in research, shared default unchanged, promotion HOLD. Windows
(clang-cl build, Windows harness before/after, native contracts 30/3/3) is
pending review on the Windows side.

Plan, gates and full tables: BenchLab
`docs/hz8-exact4k-entry-direct-l1.md` on branch
`codex/linux-hz8-entry-direct` (https://github.com/hakorune/allocator-bench-lab.git).

## Box

```text
flag:      H8_EXACT4K_ENTRY_DIRECT_L1 (requires H8_EXACT4K_ALIGNED_SMALL_L1,
           #error otherwise)
boundary:  h8_malloc_aligned, after the unchanged pow2 / align<=16 / exact
           shape checks -> tail call h8_exact4k_aligned_entry(alignment)
entry:     h8_small_local.c, hidden visibility on ELF (no export, no PLT)
hit path:  TLS ctx -> active_spans[class of 4096] -> h8_small_alloc_from_span
           (same hit as h8_malloc_inner(4096), incl. debug hint check/counters)
miss path: unchanged generic h8_malloc_inner(4096)
check:     fail-closed (ptr & (alignment - 1)) == 0, else h8_free_inner + NULL
rollback:  flag off = previous code (bit-identical .so with the same stamp)
```

Why this shape: the old aligned path made a non-tail call into the generic
`h8_malloc_inner`, whose prologue saves five callee-saved registers and
re-tests `size == 0`, `> MAX_SMALL` and the class lookup before the hit. The
entry keeps the hit helper shared and skips only that generic prologue. The
ordinary `h8_malloc` / `h8_malloc_inner` / `h8_free` code is unchanged
(address-normalized disassembly identical).

Debug-stats note: an exact-4K call that misses the active span counts the hint
check / active-hit counters once in the entry and again in the generic path.

## Linux evidence (GCC 11.4, Ryzen 7 5825U, powersave/EPP power)

Interleaved base (`cf630f6a`, flag off) vs cand (`d2d38895`, flag on), 280/280
rows, 10 runs x 2 batches, 20M pairs, CPU 2:

| | batch 1 | batch 2 |
| --- | ---: | ---: |
| cand public-aligned / public | 110.58% | 111.22% |
| base public-aligned / public | 90.22% | 90.64% |
| cand / base throughput: inner, public, adapter | 104.2%, 100.4%, 100.5% | 103.5%, 101.0%, 100.3% |
| cand adapter-aligned / adapter | 101.93% | 102.60% |

public-aligned: 10.52 -> 8.55 ns per pair. Primary GO, non-regression PASS,
verdict `mechanism_go`. `inner` codegen is identical, so its +3.5--4.2% is a
code-layout effect, not a change of the ordinary path.

Safety (flag on, debug-stats recipes): GCC and Clang exact-4K aligned contract,
medium natural alignment and safety stress PASS (same counters as the
2026-09-05 gate); fork-isolated carryover pilot 4/4 and full 16 launches /
24 repeats / 120 cases PASS, zero stderr.

## Not done here

Windows build and measurement; BenchLab hotpath or full matrix; default
promotion; any visibility change of existing symbols.
