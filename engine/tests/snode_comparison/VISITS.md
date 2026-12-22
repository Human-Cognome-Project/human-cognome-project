# Phase 4 · Visiting field participants

> Historical [#599 implementation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9bd16cec29834079522d86d732989995ea7a387a/engine/tests/snode_comparison/reuse.cpp).
> The [next comparison](NATIVE.md) drops the source ordering requirement
> and replaces both chains with native pointer branches.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7951788382)
on [#598](MIXED.md) at `af103aaa598b658604957d98a97b591574734be5`.
The [native test](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9bd16cec29834079522d86d732989995ea7a387a/engine/tests/snode_comparison/reuse.cpp) removes both dense routing tables. **Live order
still needs storage.** The candidate puts one successor per distinct
participant sequence on the occurrence itself. The owner also retains the
order of its claims for mutation and diagnostics. Production is unchanged.

## What the tree can tell us

* From a lane, the pinned construction gives the width, ordinals and
  integer shares. The exposure bit determines the current cover. No per-body
  source rows are needed here.
* From a definition, the flat active pointer set alone gives no way to
  visit just its copies. The negative control in `Emit::observe` checks
  presence over 12 coordinates and compares the group on seven live lanes.
  It finds A at 1, 7, 9, 11 in physical order. The first discrepancy is
  the **second** contributor, where the live order requires 11.
* Sorting by entry ID recovers initial order only. Fold and reopen the
  **first** A without advancing. Pins, physical coordinates, IDs, exposure
  and XYZ are the same. The native coordinate probe still finds 1, 7, 9, 11.
  [Continuing packets](live_tree.inc) retain outside rows ahead of
  reinsertions. A must now visit 11, 9, 7, 1 and the unit packet must
  visit 6, 11, 4, 9, 2, 7, 1. Even a stable native enumeration of active
  coordinates cannot distinguish these histories.
* A and B's individual orders also leave their interleaving unspecified.
  Concatenating them would put the second A ahead of the first B. F, on
  the other hand, has the very same contributors and order as the unit
  packet in this family. It needs its own reduction and no additional link.

## What replaced the lookups

[Earlier admission](https://github.com/Human-Cognome-Project/human-cognome-project/blob/af103aaa598b658604957d98a97b591574734be5/engine/tests/snode_comparison/reuse.cpp#L252-L260)
wrote a global rank vector and one column of a rectangular definition
index. The walk indexed its column. Every shared packet scanned the global
ranks and filtered on group. The reader also used the global ranks.

Now a packet has a head, and a lane has a successor within its definition
and one across the common unit participants. Links encode coordinate + 1
with zero terminating traversal. The definition walk starts on the same
head and follows the same links as its reduction. No rank vector, dispatch
column, sort or list generation precedes a walk. The shared gather launches
once over packet slots. The unit and F use head zero and the common link.
A, B and the unrelated aggregate C each use their own head and the peer
link. The lane's group still directs publication and edit invalidation.

The owner appends on admission, splices a continuing packet's edited lane
to the end, and unlinks before retiring a tail. The host keeps the same
order in the claim vector, rotating on an interior edit. This **duplicates
order**. The vector validates versions and occupancy, locates predecessors
on mutations and checks diagnostics. It supplies no per-lane tick input.
Each edit searches up to four times backwards through the claims and
changes a constant number of native links. In the first selective ramp,
predecessor probes were 0, 2, 6 and 9 for batches ending at 1, 2, 4 and 7.
The last-lane fold and reopening took five each, retirement three and
readmission three. An advancing tick took zero. These counts exclude the
linear claim checks, recipe validation and identity searches. Admission
scans the validated recipe for each requested path. C also checks for
overlap with active memberships before accepting its hidden unit.

Unlike the [prepared source ranges](../../src/field/live_hierarchy.cpp#L1251-L1278),
these links point to occurrences. Within an occurrence the kernel derives
a contiguous body range and exact weight. For example, at admission the
common packet starts with encoded head 2. Lane 1 is open with width two.
Slot 1 reads trial XYZ (0, 1, −2) at ordinal zero with weight one. Slot 2
reads (3, −2, 1) with weight one. The common successor is 7, pointing to
lane 6. When lane 1 folds, its two shares move to slot zero with weight
two at the end of the chain. A's own packet uses weight three there,
including the residual. Reopening restores the two distinct ordinal reads.

## Measured work

The gather records the coordinate immediately after decoding each nonzero
link, before reading exposure or width. The body loop records the coordinate,
slot and exact integer share at each source read. A read here is one XYZ
triple. The observer verifies both streams against the cover and checks the
prepared order separately. No trace or observed value enters a calculation.

| Initial packet | Kernel entry visits in order | Entries | XYZ reads |
|---|---|---:|---:|
| Common unit | 1, 6, 11, 4, 9, 2, 7 | 7 | 11 |
| A | 1, 11, 9, 7 | 4 | 12 |
| B | 6, 4, 2 | 3 | 6 |
| Total | | 14 | 29 |

The #598 gather checked 21 entries. The first advancing tick here repeats
the 14 visits. Folding the last A gives 7/10, 4/10 and 0/0 visits/reads in
selective mode. On the next moving tick B contributes 3/6 again. In the
sleep control the second selective tick reads all five unit sources,
including B's sleeping child. The clean B packet has zero visits and reads.
Folding A shifts the unit centre from 0 to 4, waking B's child. Its next
published X is 1.33333349. Its root stays asleep in selective mode.

The F control holds the six A and B occurrences at 1, 6, 11, 4, 9, 2.
Interleave two and then four unrelated C occurrences at 3, 5, 8 and 10.
F records the same six visits and ten reads in all three initial covers,
mass 10, moment 50 and X = 5. C's hidden unit belongs to G, which stays
closed. Clean C takes zero visits in selective mode. All-loaded reads
each C in its own packet. The separate [#592 controls](cases.cpp) cover
3, 6 and 10 sources, last closure, omitted ordinals and the contextual
organizer which receives F and supplies no share.

The work outside the reduction matters. The owner checks each compiled
definition and launches once per nonempty one. Each walk still traverses
its whole chain and checks body work and carry. It marks packets from
published trial movement. Clean local means are retained on selective
advances. Initialization and edits recompute open local means. Gather
tests each packet's work bit and skips clean chains in selective mode.
The publish and diagnostic struct-for loops still enumerate active lanes
through Taichi's list machinery. Walks are now **serial within a definition**,
including on CUDA. Packet chains are independent but serial within each
packet. The visit reduction alone establishes no speedup.

## Emitted IR and compiler identity

Selected lines of `reuse_shared.tir` from the one-worker CPU run follow.
The outer bound is the packet count. S11 holds the reason to calculate.
S7 supplies the head. After the zero-link test, `$2585` is the coordinate.
`$2593` records it and `$2596` updates the visit counter. S9 and S8 are
successor leaves on that same occurrence. The IR reads both before
selecting one. It does not test the lane's group for eligibility. The
inner loop covers body slots. `$2647` records the integer weight and `$2650`
updates the source counter before conversion and the S19 trial X load.

```text
  <i32> $2517 = argload[1]
  $2518 : for in range($2516, $2517) block_dim=adaptive {
    $2519 = loop $2518 index 0
    <i32> $2520 = argload[2]
    $2521 = cmp_lt $2519 $2520
    <i32> $2536 = global ptr [S11place<i32>], index [$2519] activate=true
    $2537 = global load $2536
    <i32> $2541 = argload[0]
    $2542 = logical_or $2541 $2537
    $2543 : if $2542 {
      $2551 = select($2521, $2550, $2519)
      <i32> $2552 = global ptr [S7place<i32>], index [$2551] activate=true
      $2553 = global load $2552
      $2555 : local store [$2554 <- $2553]
      $2577 : while true {
        $2578 = local load [$2554]
        $2585 = sub $2578 $2584
        $2593 : global store [$2592 <- $2585]
        $2596 : local store [$2545 <- $2595]
        <i32> $2597 = global ptr [S9place<i32>], index [$2585] activate=true
        <i32> $2599 = global ptr [S8place<i32>], index [$2585] activate=true
        $2601 = select($2521, $2598, $2600)
        $2602 : local store [$2554 <- $2601]
        $2617 : for in range($2616, $2612) block_dim=adaptive {
          $2618 = loop $2617 index 0
          $2623 = select($2606, $2622, $2621)
          $2647 : global store [$2646 <- $2623]
          $2650 : local store [$2548 <- $2649]
          $2651 = cast_value<f32> $2623
          <f32> $2658 = global ptr [S19place<f32>], index [$2585, $2618] activate=true
          $2659 = global load $2658
```

A's `reuse_walk_A.tir` reads the S7 head at `$8942`, follows S8 at `$8954`
and reads exposure at `$8958`. B uses `$15064`, `$15076` and `$15080` respectively.
There is no per-copy dispatch. The original family has six common builds,
then seven compiler objects with A and eight with B. The F family uses
separate pins and a fresh Program. Introducing C adds exactly one build
there. The test checks the compiled-data pointer on each launch, unchanged
launch ID and compiler counts (pending plus loaded). A kept ID 1 and B
kept 5. C received 8. No exposure or count change added a specialization.
The ordinary family serialized identically before first use and after the
last ramp. These CPU hashes and instruction numbers are build-specific.

```text
A  00ec9b6d31fbb64e524b52b5d2cac91af8cde25fd685ebe62a01b3510dc88072
B  844a24ff3ad11eed5b109ce9b0e46668d6495770bb7deca3f656eb8740387e68
```

## Storage

| Native logical payload | Bytes | Lifetime |
|---|---:|---|
| Lane plus three body slots as in #598 | 272 | Per active occurrence, including 36 diagnostic target bytes |
| Peer and common successors | 8 | Per active occurrence, four per link. C leaves its common link unused |
| Centre, mass, wake and work reason | 24 | Per reserved packet |
| Chain head | 4 | Per reserved packet, including an unused head when F shares the unit chain |

The native order payload is 8N + 20 bytes for N active lanes and five
reserved packets. The #598 global and column indices used 144 bytes
regardless of population. At seven lanes the new total is 2,100 bytes
including packet values and bodies, versus 2,144 in #598. At 12 lanes
the totals are 3,500 and 3,504. The new layout reserves a third definition.
Neither total includes native padding or pools. The 46 issued SNode IDs
stay constant. Measured list backing starts at 4,194,304 bytes, reaches
13,107,200 on activation and 13,238,272 on retirement.

The host owner is 416 inline bytes including six 48-byte wrappers and the
trace vector header. The layout is 360 bytes. Vector reservations include
12 × 24 bytes for claims and 3 × 624 bytes for definitions. A definition
includes one wrapper, launch identity, count and a 560-byte binding.
Detached binding copies requested 267 more bytes for three pins or
356 with F. No separate copy of a source's pose or share is retained
for execution.

Diagnostics reserve 122 integers per packet (two counts, 12 coordinates
and 36 triples), 2,440 bytes in total. The reader now addresses the full
coordinate space, 2,672 bytes including 64-bit tags, plus 48 bytes only
for the physical-order probe. On CUDA the test allocates temporary arrays
of those widths and uploads and reads them back. Each admission supplies
36, 24 or 12 bytes of pose for A, B or C. The detached first-family replay
vector requested 1,076,034 bytes plus 24 inline. The F-family vector
requested 876,574 plus 24 inline. These include observation maps for the
independent replay. They exclude spare vector capacity and compiler memory.

Serialized CPU artifacts in bytes are 55,197 for A, 47,960 for B, 23,764
for the gather and 41,745 for publication. Admission uses 101,986, exposure
181,730, release 96,337 and diagnostics 64,674. Splicing moves work and
generated code into the mutation paths.

## Comparison boundary

The ordinary CPU build pairs the first three states on ten inputs in
both modes, 60 states per worker setting. The #586 build pairs 130 per
setting. Each mode includes seven eight-state histories (tail and interior
edits on seven entries, the sleep case, eight A copies and F with 0, 2 or
4 unrelated entries) and three three-state histories (A B, B B and one
resting A). Each long history covers admission, two advances, fold, motion,
reopening and two more advances. The independent prepared owner checks
exact ordered shares, input roles, FP32 centres and poses, history, work
and publication. Its ordered operands and published parent shift check
the candidate's raw target and carry. CPU uses direct candidate arrays
and prepared bulk transfers. The one- and two-worker CPU runs each
matched all 130 states. The separate CUDA build matched the same 130
states on an NVIDIA GeForce RTX 3060 (12 GiB, driver 617.14) with two
host workers and bulk arrays. Both runtimes check the requested backend.
Taichi reported offline-cache lock warnings at shutdown.

An early test asserted clean work against a fixed packet number, which
selected B instead of C. The check now resolves C from its live claim.
The final runs above use that correction.

The physical-order and no-motion controls are candidate only, as are the
permutation comparisons with canonical input, unsupported cover and stale
revision refusals, ramp, tail retirement and guarded coordinate reuse. The
prepared histories start with installed rosters. The separate live tests
retain the refused 7 then valid 9 regression.

The first unsupported cover remains substituting a residual for a repeated
child. The links exploit one level of repeated units and one common order
shared by F. A second membership with different contributors or order
would need its own access path. The test does not establish minimal storage
for arbitrary graphs. It assumes increasing entry IDs at admission and
an open unit contributor throughout. General insertion, interior retirement,
closure of the final unit field, and throughput qualification remain open.
Phase 5 stays on hold.

## Reproduce

Use the [ordinary configuration](README.md#reproduction) and separate
[geometry configurations](COST.md#reproduce) with the comparison source
from this branch. Both geometry builds use #586 at
`b689eb9f7526761b42d061f950d49244d478551f`. All use Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15, Release and
FP contraction off in the comparison. Set absolute build paths.

```bash
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" -V --no-tests=error -R '^snode_.*_[12]$'
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference snode_cost
ctest --test-dir "$GEOMETRY_BUILD" -V --no-tests=error \
  -R '^snode_(geometry|reuse)_reference_[12]$'
source "$GEOMETRY_BUILD/engine-env.sh"
"$GEOMETRY_BUILD/snode_cost" 1 reuse
(
  cd "$(mktemp -d)" || exit 1
  pwd
  "$GEOMETRY_BUILD/snode_geometry_reference" 1 reuse-ir &&
    cmp reuse_walk_A.tic reuse_walk_A_after.tic &&
    cmp reuse_walk_B.tic reuse_walk_B_after.tic &&
    sha256sum reuse_walk*.tic && wc -c *.tic
)
# CUDA-enabled geometry build with the driver on the library path
cmake --build "$GPU_BUILD" --target snode_cost
source "$GPU_BUILD/engine-env.sh"
"$GPU_BUILD/snode_cost" 2 reuse-cuda
```
