# HZ8 Current Task

Updated: 2026-08-25

## Exact-4K Aligned Research Sibling

The exact-4K aligned small path is committed on the research branch
`codex/hz8-exact4k-aligned-small` at `28537a0e`. It adds a core-owned
`h8_malloc_aligned(size, alignment)` capability and reuses the existing 4 KiB
small slot identity. The public default and paper-candidate behavior base are
unchanged.

Next order:

```text
1. Windows release promotion gate
2. Ubuntu GCC/Clang contract and owner-exit gate
3. exact-4K default decision
4. medium natural-alignment proof
5. 4097..65536 / align<=4096 research sibling
```

The canonical core/API design is
[`docs/HZ8_ALIGNED_ALLOCATION_ROADMAP_L0.md`](docs/HZ8_ALIGNED_ALLOCATION_ROADMAP_L0.md).
BenchLab commit `9cdcf01` owns the adapter and measurement contract.

## Paper Freeze Candidate

`69ebb31333a84a2aeef33c5c9cd16c8acc2e6608` is now
`hz8-paper-candidate-1` in `QUALIFYING` state. New allocator behavior is paused
for this candidate. Correctness, liveness, Windows/native-Linux release gates,
fresh allocator matrices, and the claim-evidence audit must pass before an
annotated freeze tag is created.

The 2026-06-30 Ubuntu paper matrix is historical and must not be cited as the
current candidate result. The freeze contract and exact benchmark SHA are in
[`docs/HZ8_PAPER_FREEZE_L0.md`](docs/HZ8_PAPER_FREEZE_L0.md).

## Medium Remote-Free Transition Liveness

BenchLab isolated Windows runs found a nondeterministic liveness failure when
a producer owner exits while a consumer still frees 4K-backed, over-aligned
blocks. A dump resolves the active thread to:

```text
h8_medium_free_inner
  -> h8_medium_remote_publish
  -> H8_PUBLISH_OWNER_TRANSITION
  -> yield/sleep
  -> retry the same run forever
```

The repair is `MediumTransitionResolve-L1`:

```text
normal remote free:
  keep the existing one-shot lockless publish

OWNER_TRANSITION:
  acquire medium registry lock
  re-resolve ptr to the currently registered run
  if detached (owner_word == 0): lock run and direct-free safely
  if locally adopted: lock run and owner-local free
  if another active owner: release registry lock and republish
  back off between repeated transitions without retaining stale authority
```

Required gates:

```text
no unbounded same-run transition loop
registry -> run lock order remains unchanged
foreign attached run is never direct-freed
owner-exit remote-free stress completes repeatedly on Windows
existing smoke, safety, alignment, and BenchLab scaling rows pass
```

Implementation result:

```text
Windows diagnostic: retry=74 republish=58 detached=16 invalid=0
Linux diagnostic:   retry=90 republish=74 detached=16 invalid=0
Linux safety stress: PASS
BenchLab q64 focused repeat: 30/30 PASS
BenchLab scaling: 33/33 PASS, timeout 0
original carryover guards: 15/15 PASS, timeout 0
4K/a8192/R90/T4 median: about 6.99M ops/s
```

Current-candidate Windows requalification on 2026-08-24:

```text
Hakozuna HEAD:       05f9abbef5f89adadf6b7bcf0c1d3d76fa7c0cee
behavior base:       69ebb31333a84a2aeef33c5c9cd16c8acc2e6608
source tip:          2aa562016231b204528ebe189a0bb72d013e371a
BenchLab HEAD:       bd908c008945fc209950fb4304baab156b0fb23a
focused q64:         30/30 PASS
scaling matrix:      33/33 PASS
carryover guards:    15/15 PASS
timeout/stderr:      0/0
raw qualification:  private/raw-results/windows/
                    hz8-paper-candidate-1-liveness/20260824_160031_279/
```

## Restart Surface

```text
public default:
  HZ8 / SmallTransitionInventory / KeepRefill
  / GeneralMediumPage + EntryBoundary / MediumTransitionInventory

rollback:
  hz8-small-transition-inventory  # immediate pre-medium default
  hz8-pre-transition-rollback
  hz8-v2-rollback

active behavior box:
  MediumTransitionInventory-L1
  promoted shared default
  transition-only owner/class inventory replaces deep owner scans
  no production counters or hot-path atomics

active diagnostic box:
  MediumBoundary-L0 complete
  SmallTransitionInventory exonerated
  4097..8192 baseline owner scan averaged 127 steps
  L1 reduces owner scan steps 96.6%; inventory 29,464/29,464 hits
  inventory safety/mismatch counters and exit residue are zero

latest diagnostic closeout:
  SmallHotPathAudit-L0 = complete
  64/128B warmed pairs are about 17% cheaper than tcmalloc
  HZ11 fine128 is about 45% cheaper but has a weaker contract
  SmallEntryTrim-L1 = NO-GO
  SmallMixedTransitionAttribution-L0 = complete
  LCG weakness = class-local empty inventory -> span commit (existing P1 evidence)
  xorshift weakness = 15-21% Mag pop/hit churn, not source commit

latest promotion:
  MediumTransitionInventory-L1
  cross-platform safety/RSS and Redis-like controls pass
  large medium gains outweigh the documented Windows fixed8K tradeoff
  previous SmallTransitionInventory default remains the immediate rollback

latest broad check:
  Windows RUNS=1 full matrix + MT remote + Redis-like complete
  balanced/wide/heavy_mixed beat tcmalloc in this run
  fixed 512B..4KiB is strong; 4KiB..64KiB transition and direct-large are weak
  MT remote uses about 1/41 tcmalloc peak RSS at 53.7% throughput

latest medium candidate:
  MediumTransitionInventory-L1 is now the shared default
  Windows WorkScale=10 paired R10 retains large medium gains and RSS gates
  type-stable owner metadata removes the non-medium Redis-like layout tax
  Windows fixed8K repeats disagree: -1.98% then -5.07%
  Windows fixed8K -2%..-5% is an accepted, documented tradeoff

latest Linux medium gate:
  GCC/Clang preload, smoke, safety PASS
  native AB/BA R10: 4097..8192 +157.49%, fixed64K +38.35%
  fixed8/16/32 -1.57%/+1.05%/+2.10%; balanced +0.64%, wide -2.19%
  post/peak RSS and all inventory zero-invariants PASS
  Windows fixed8K does not block the explicit balanced-default decision

latest closeout:
  SmallPartialTransitionDepot P1 is research GO / default HOLD
  SmallTierMembership is mechanism GO / default NO-GO
  P2/P3/P4 and further capacity/policy ladders are closed
  require a newly measured public-default weakness before reopening behavior
```

## Current Lane Map

| Bucket | Lane | Disposition |
|---|---|---|
| selected | `hz8` | shared default with SmallTransitionInventory-L1 and MediumTransitionInventory-L1 |
| rollback | `hz8-small-transition-inventory` | immediate pre-medium default |
| rollback | `hz8-pre-transition-rollback` | deeper pre-small-transition control |
| rollback | `hz8-v2-rollback` | explicit comparison and emergency rollback |
| research | `hz8-v2-mag32` | larger/local opt-in; global default HOLD |
| compatibility | `hz8-medium-transition-inventory` | alias of the promoted default |
| research | `hz8-small-partial-transition-only` | P1 recovery evidence; default HOLD |
| research | `LargeDirectOwned` | cross128 profile evidence; not default |
| diagnostic | Page8K/domain/stats shadows | counter-bearing evidence; never speed rows |
| archive | P2/P3/P4, tier membership, owner witness, old cache ladders | NO-GO reproduction only |

Normal Windows runners list only `hz8`. Research rows require
`-IncludeHz8Research`; counter-bearing MT rows additionally require
`-IncludeDiagnostics`. Linux research artifacts use explicit Make targets.

## Fixed Decisions

```text
GeneralMediumPage + EntryBoundary:
  promoted on Linux and Windows
  previous isolated HOLD results are superseded precursor gates

Mag16:
  promoted shared default

Mag32:
  Windows/larger-local opt-in
  small and remote controls block a shared default

SmallPartialTransitionDepot:
  original depot: Windows positive, Linux control negative
  P1 TransitionOnly: cross-platform research GO
  xorshift controls block default promotion
  Redis-like Windows R5 is neutral-to-positive

SmallTierMembership:
  O(1) mechanism works
  xorshift controls fail
  default NO-GO; focused reproduction only

reclaim integration:
  HZ12 retirement contract remains separate evidence
  HZ8 reclaim-adapter behavior is closed
```

## Measured Frontier

```text
strength:
  balanced low post-RSS allocator
  remote-small can reach tcmalloc-class throughput with much lower RSS
  exact 8K/16K/32K improved materially after GeneralMediumPage promotion

remaining measured weakness:
  Windows fixed8K can regress by about 2%..5% under the promoted balanced default
  direct 128KiB..4MiB throughput
  Redis-like mutation throughput
  long mixed traces can still produce high peak RSS

next gate:
  MediumTransitionInventory-L1 is frozen as default with explicit rollback
  open a new behavior box only from a newly reproduced public weakness

claim boundary:
  do not claim universal tcmalloc replacement
  do not reopen a closed lane from a microbenchmark-only signal
```

## Reopen Conditions

Open a new HZ8 behavior box only when all are present:

1. A fresh public-default weakness reproduces in paired/fresh-process runs.
2. The weakness has path or counter attribution outside the speed binary.
3. The proposal has one narrow mechanism and explicit safety/RSS gates.
4. Linux and Windows implications are stated before implementation.
5. Existing research or archive lanes do not already answer the question.

## Read First

- [Public position](README.md)
- [Documentation index](docs/README.md)
- [Windows lane registry](docs/HZ8_WINDOWS_LANE_STATUS_L1.md)
- [Linux lane registry](docs/HZ8_LINUX_LANE_STATUS_L1.md)
- [Default integration record](docs/HZ8_GENERAL_MEDIUM_DEFAULT_INTEGRATION_L1.md)
- [P1 recovery closeout](docs/HZ8_SMALL_PARTIAL_TRANSITION_DEPOT_L1.md)
- [Small hot-path audit](docs/HZ8_SMALL_HOT_PATH_AUDIT_L0.md)
- [Small mixed transition attribution](docs/HZ8_SMALL_MIXED_TRANSITION_ATTRIBUTION_L0.md)
- [Small transition inventory design](docs/HZ8_SMALL_TRANSITION_INVENTORY_L1.md)
- [Source module map](src/README.md)
- [Benchmark gate](docs/HZ8_BENCH_GATE.md)

## Maintenance Rules

```text
Keep this file restart-sized; chronology belongs in dedicated decision docs.
Build-target existence is not a support or promotion claim.
Keep diagnostic atomics out of speed/default binaries.
Preserve MISS / VALID / INVALID and generation fail-closed behavior.
```
