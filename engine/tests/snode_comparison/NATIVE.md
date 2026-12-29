# Phase 4 · Native field participation

[Assignment on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7953218966)
on [#599 at `9bd16cec`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/9bd16cec29834079522d86d732989995ea7a387a).
The [#600 native test](https://github.com/Human-Cognome-Project/human-cognome-project/blob/fa295f09e759c308cb5d55a47e4586c96ec11173/engine/tests/snode_comparison/reuse.cpp) can drop both successor chains. A shared
field receives contributions from each participating definition's own
sparse walk. This makes parallel occurrence work possible. This layout uses
more native list backing and three launches per live definition per
step. Production is unchanged. Phase 5 remains on hold.

## How a point gets to F

A pointer branch owns the actual occurrences of one pinned construction.
Each active cell contains its 64-bit entry, exposure, local history and
three body slots. The test reserves the peak simultaneous populations
of these fixtures, eight A, three B and four C. These are separate
payload domains. There is no second table mapping a definition to
coordinates, no stored group or width per occurrence and no per-field
copy of a pose. Admission binds each definition once. The test owner
checks occupancy and versions and can retire a tail and reuse its cell.
It keeps the original lane labels for those checks. Editing the first
A changes its exposure in place. Asking for the same cover again leaves
the state alone, including after motion with nonzero history.

1. All nonempty branches run motion against the last published fields.
   One iteration owns a parent and its children in declared ordinal order.
   It computes parent carry from the published trial position and updates
   local relative history. Movement marks affected fields with atomic OR.
2. The same walks run a contribution pass. The bound recipe emits the
   definition packet for every pin, the common unit for A and B, and F
   only in the membership family. C has no unit or F operation. Each
   operation tests the field work flag unless all-loaded. A dirty field
   takes every contributor, including sleepers. An exposed A sends slots
   1 and 2 once each to the unit and F. Its definition also takes slot 0.
   Folded A sends slot 0 once with weights 2, 2 and 3 respectively.
   B supplies one unit share. Exact integer shares convert to FP32 for
   atomic mass and XYZ moment adds. These small masses are exact in FP32.
3. Once all definitions finish, a single range over packet slots divides
   the moments by mass, determines wakes and clears scratch. The last
   launch of each walk publishes trial poses, local history and pending
   work. The owner synchronizes between launches. No tick reads the trace.

This construction needs no additional membership index for these covers.
The limitation is that membership follows the pinned unit for all copies
of a definition. The binder refuses an unsupported residual selection,
a changed pin or hidden overlap with active membership. Arbitrary subsets
within a pin, general edits and capacity growth beyond these fixtures are
outside the result. The separate [role and context tests](cases.cpp)
exercise declared neighbours and receivers that supply no share.

## Observed work

The first counter increments at the top of the contribution phase, before
any field test. It counts active coordinates once each. A second counter
records a visit for each executing packet before reading exposure. Each
XYZ load records a separate coordinate, body slot and integer share.
The reader joins the coordinates to the native entry tags and checks both
multisets against the cover. Atomic reservations can interleave. The
printed paths describe visits, without prescribing the FP32 add order.

| Seven-entry admission | Example diagnostic coordinates | Visits | XYZ reads |
|---|---|---:|---:|
| Common unit | 0, 1, 2, 3, 8, 9, 10 | 7 | 11 |
| A | 0, 1, 2, 3 | 4 | 12 |
| B | 8, 9, 10 | 3 | 6 |

The diagnostic coordinates concatenate the three native domains. In
this example A's cells correspond to #599 labels 1, 11, 9, 7 and B's
to 6, 4, 2. The gather enters **seven** active iterations and executes
14 packet visits and 29 XYZ reads. Folding the last A gives 7/10, 4/10,
0/0 visits/reads selectively. The next moving tick includes all three B
entries again. In the sleep case the second selective tick still reads
five unit sources while B's clean packet gets zero visits. Folding A
wakes B's child through the unit. Its next X is 1.33333349.

| Extra C entries | Active iterations A + B + C | F visits | F XYZ reads | F mass | X moment | X centre |
|---:|---|---:|---:|---:|---:|---:|
| 0 | 4 + 2 + 0 | 6 | 10 | 10 | 50 | 5 |
| 2 | 4 + 2 + 2 | 6 | 10 | 10 | 50 | 5 |
| 4 | 4 + 2 + 4 | 6 | 10 | 10 | 50 | 5 |

C interleaves in the input and runs its own branch. Its clean packet
takes zero selective reads on advances and one per C in all-loaded
mode. G stays dormant. This design still pays for active iterations on
clean branches. It avoids scanning the whole population for each field.

## Scheduling and emitted code

Each launch clears and generates a Taichi list for its root pointer
branch. [Root list generation](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1476)
describes a range. [The lowered loop](../../taichi/taichi/codegen/llvm/codegen_llvm.cpp#L2261)
tests pointer activity before the instrumented body. For seven entries
each phase therefore covers 8 + 3 pointer positions, four inactive,
and enters seven bodies. Three phases cost six list generations, 33
positions and 21 active iterations, plus one finish over three packets.
With four C entries and six A/B entries this becomes nine lists, 45
positions, 30 iterations and five packets. A separate observation adds
three lists and covers all 15 positions. Mutation, observer decoding and
the independent prepared replay are outside the tick.

Example lines from the one-worker `reuse_walk_A.tir` follow. The first
atomic counts the branch. S101 contains work flags. The unit gate reads
slot zero of S101, records the visit, then reads S4 exposure. The inner
loop records a source, adds mass and reads trial X from S10. S108 holds
the common-frame X moment.

```text
$13584 : struct for in S1pointer noneblock_dim=1 {
  $13585 = loop $13584 index 0
  ...
  $14571 = atomic add($14569, $14570)
  <i32> $14574 = internal call linear_thread_idx()
  ...
  <i32> $14671 = const 0
  <i32> $14673 = global ptr [S101place<i32>], index [$14671] activate=true
  ...
  $14678 : if $14677 {
    $14683 = atomic add($14681, $14682)
    $14688 : global store [$14687 <- $14573]
    <i32> $14689 = global ptr [S4place<i32>], index [$13585] activate=true
    ...
    $14702 : for in range($14695, $14698) block_dim=adaptive {
      $14703 = loop $14702 index 0
      $14708 = atomic add($14706, $14707)
      ...
      $14728 = atomic add($14727, $14726)
      <f32> $14729 = global ptr [S10place<f32>], index [$13585, $14703] activate=true
      $14730 = global load $14729
      ...
      $14739 = atomic add($14737, $14738)
```

B uses `$22647` over S34. Optimized LLVM contains serial clear,
`listgen_S1pointer` and `struct_for` tasks and `atomicrmw fadd`.
**Correction from the [same-tree scheduling check](RANGES.md#cpu-scheduling-correction).**
The default and explicit size one both give the CPU helper eight splits
for A and three for B. One observed worker can take several tasks.
The current candidate uses [direct bounds](RANGES.md).
In a two-worker eight-A advance, coordinates 0 through 7 recorded
workers **1, 0, 1, 1, 1, 0, 1, 1**. The unit visited 0, 2, 3, 1, 4, 6,
5, 7. A visited 0, 2, 3, 1, 4, 5, 6, 7. Some other launches ran on one
worker. CUDA used adaptive blocks and recorded threads 0 through 7 for
the same eight coordinates. These observations establish scheduling
within a definition. The test makes no throughput claim.

Five common builds plus A and B gave seven compiled objects. In the
separate F program C raised that count to eight. Handles were 1, 4
and 7. Each invocation checks the same compiled data and handle. The
ordinary CPU artifacts compared byte-for-byte across growth, edits,
retirement and reuse. Build-specific SHA-256 values were

```text
A  d16a726dc7a99b139d413b39d80b953df6c343b425bd0f0d1698168d9bc50f89
B  4118a7e6bebea4960e1fa7d7fb8a1b4a3bf88022f3dda71cc414724ce25d1a40
```

## Arithmetic and frames

[The checker](coherence.h) compares source multisets by logical entry,
path, ordinal and integer weight. Response roles, denominators, divisors
and constituent ordering still have to match. Each history uses its own
poses for the double-precision weighted mean. The per-axis error bound
is `(source count + 4) × FP32 epsilon × largest absolute input`, allowing
for the prepared anchor subtraction and restoration as well as direct
sums. On the first advancing seven-entry tick the old bitwise check
stopped at unit X 13.1111116 versus 13.1111107. Both satisfy the weighted
calculation. The first A fold and reopen without motion restores all
poses and checks both centres against 160/12 within 0.000001.

For advances the checker reconstructs evaluation from pending work and
parent carry, computes the request from the prior response rows and
applies the one-bit ties-to-even rule once to the completed target. It
checks published poses, relative history, displacements and next wakes
on each side, and also the candidate's actual carry, target and dirty
packet decisions. The existing bitwise comparator still checks unchanged
state on refusal and redundant requests. No replay seeds another tick.

The frame control uses two folded shares at X = 1 and one exposed share
at X = 4. Their centre is 2. Under `p′ = (8, −6, 10) + 2p`, centre X
becomes 12. All three axes check `(c′ − p′)/2 = c − p` to FP32 precision.
Next, A stores local coordinates with origin (8, −6, 10) and scale 2,
B with origin (−4, 4, 0) and scale 4. The native contribution pass maps
both into common units and recovers X = 2. Motion divides common
displacements by each instance's own scale. Local means, offsets, carry
and publication remain in local units. The test checks one native
advance from each cover. Moving B's contributing point by three common
units changes X to 3. These integral scales are fixture parameters.
No general frame interface is added.

## Retained storage

| Logical payload | Bytes |
|---|---:|
| Per active cell, ID, exposure and four local XYZ vectors | 60 |
| Three body slots, five XYZ vectors and two flags each | 204 |
| Per packet, published centre/mass, reason and wake | 24 |
| Per packet, reusable XYZ moment and weight | 16 |

With five reserved packets this is 264N + 200 bytes, **2,048** at seven
entries versus [2,100 on #599](VISITS.md#storage). This includes 36
diagnostic target bytes per entry. The cost of separate branches is
visible in the measured allocator backing. There are 111 issued SNode
IDs. The [metrics sampler](../prepared_metrics.h) counts element lists
and allocator data, free and recycled lists. These are chunk capacities,
separate from logical payload and process or device memory totals.

| One-worker CPU sample | List backing in bytes | Runtime requested bytes |
|---|---:|---:|
| Before activation | 4,194,304 | 4,234,880 |
| First A | 21,233,664 | 21,290,624 |
| First complete seven | 25,690,112 | 25,751,168 |
| First retirement | 25,821,184 | 25,890,432 |
| F with four C after reuse | 30,539,776 | 30,629,504 |

#599 measured 13,107,200 list bytes at activation. The additional
12,582,912 at seven entries outweigh the 52 logical bytes saved.
The diagnostic reader also enumerates the reserved C branch before
its first activation. The additional backing matters even for these tiny populations.

The host owner occupies 360 inline bytes and layout 904. Vector
reservations are 12 × 32 bytes for guarded claims and 3 × 640 bytes for
definitions. A definition includes a 560-byte binding whose detached
copy requested another 267 bytes, or 356 with F. The diagnostic trace
uses 2,520 bytes, including five branch counters and 15 worker tags.
Readback takes another 3,200 bytes with 64-bit tags. CUDA allocates
temporary arrays of these widths. Detached comparison histories requested
1,076,034 and 876,574 bytes respectively plus 24 inline each. Those
diagnostic copies and compiler storage are separate from the tick state.

Serialized CPU artifacts used 97,825 bytes for A, 81,594 for B, 14,065
for finish, 87,271 for admission, 82,536 for exposure, 145,281 for
release and 127,057 for diagnostics.

## Reproduction and coverage

Use the [same ordinary and separate geometry configurations and commands](VISITS.md#reproduce)
with this branch's comparison sources. Main was `7b9d6941aced408097ab76305d6070cf1e879ded`.
The separate #586 checkout was `b689eb9f7526761b42d061f950d49244d478551f`.
Both used engine Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Clang/LLVM 15, Release and FP contraction off in the comparison.

The ordinary build pairs 60 states per worker setting, through two
advances. The separate geometry build pairs 130 per setting, including
live folds, moving parents and reopening. Both cover selective and
all-loaded execution. After inspecting the default CPU split, the
changed cases were rebuilt and exercised directly with the worker
trace enabled. The one-worker geometry case also emits the IR above.

```bash
source "$BUILD/engine-env.sh"
"$BUILD/viewport/snode_comparison" 1 reuse
"$BUILD/viewport/snode_comparison" 2 reuse
source "$GEOMETRY_BUILD/engine-env.sh"
"$GEOMETRY_BUILD/snode_geometry_reference" 2 reuse
"$GEOMETRY_BUILD/snode_cost" 1 reuse
# In an empty output directory, with absolute build paths
"$GEOMETRY_BUILD/snode_geometry_reference" 1 reuse-ir
cmp reuse_walk_A.tic reuse_walk_A_after.tic
cmp reuse_walk_B.tic reuse_walk_B_after.tic
sha256sum reuse_walk*.tic
wc -c *.tic
source "$GPU_BUILD/engine-env.sh"
"$GPU_BUILD/snode_cost" 2 reuse-cuda
```

Both CPU settings passed 30 ordinary states per mode and 65 geometry
states per mode. The separate physical GeForce RTX 3060 run passed
65 selective and 65 all-loaded states. Both the candidate and prepared
#586 reference required CUDA with two host workers. The ordinary local
CTest sweep passed 18/18 and the separate #586 sweep passed 4/4.
Local sandbox runs emitted Taichi offline cache lock warnings. The
compiled-object checks above concern live program ownership and the
explicitly dumped artifacts.
