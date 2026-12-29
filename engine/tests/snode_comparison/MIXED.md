# Phase 4 · Two live parent definitions

[Handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7928968918)
on [#597](REUSE.md) at `1064ccc83ec2ba6b4d191367fdaafecebda99c09`.
These measurements describe [#598](https://github.com/Human-Cognome-Project/human-cognome-project/commit/af103aaa598b658604957d98a97b591574734be5).
For the current gather see [visiting field participants](VISITS.md).

This [native comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/af103aaa598b658604957d98a97b591574734be5/engine/tests/snode_comparison/reuse.cpp) uses one owner per pin family. The
prepared owner remains in production. Phase 5 is on hold.

## Admission

The old loader packed the selected list in presentation order. It could
exchange two poses while preserving the width and every pin. The new
loader resolves each structural occurrence by entry and full ordinal path,
checks the declared tool and revision, and packs root then unit ordinals.
It verifies the complete selected set before compiling or admitting.
Tool table position has no role in the lookup.

The first A of eight starts with XYZ (1, 0, −1), (0, 1, −2) and
(3, −2, 1). The candidate separately reverses the two selected children
and rotates the root to the end. Both permutations pass Warm validation
and match canonical admission and the first advance, including ordered
shares. Two more checks reverse the tool table in the mixed cases.
With the first claim live, replacing the next selected unit with the
residual passes Warm validation but fails admission. So does a different
revision for an already bound parent. The same claim, serial and readable
state survive, followed by the valid admission and matching tick.
The independent live comparison retains the refused 7 then valid 9 case.

## Shared motion

A has two exposed units, B one. Both retain one residual. Entry i has ID
2⁴⁰ + 7 + 3i. Its root starts at (4i + 1, i, −4i − 1). Unit j adds
(d, −d, d) with d = 3j − 1. The first two entries give the following
checks before either advances.

| Packet | Ordered X contributions | Mass | Centre X |
|---|---|---:|---:|
| Unit | 0, 3, 4 | 3 | 7/3 |
| A | 1, 0, 3 | 3 | 4/3 |
| B | 5, 4 | 2 | 9/2 |
| Local A | 0, 3 | 2 | 3/2 |
| Local B | 4 | 1 | 4 |

Each parent pin gets a native rank column. Admission also appends to one
global rank vector. Both walks read the same published fields, history
and poses, staging trials and local changes in disjoint lanes. A single
gather launch runs one ordered loop per packet, using the first eligible
contributor as the FP32 anchor. Parent packets filter by the lane's
bound definition. Common packets take unit children or their folded
weight. One publication commits the tick. Cover edits mark the changed
parent packet and notify common readers even when the mean holds.
Untouched pending work survives an edit.

* In A B A B A B A the last A folds at X = 13.7407417 after two
  advances, moves to 14.578537 and reopens with first child X = 6.0922842.
  Two further advances check restored geometry and history.
* In A B A, start every position at zero except the outer roots at
  X = −12 and 12. After two ticks B sleeps. Folding the last A replaces
  two unit shares at −3.25 with weight two at 6.75. The common centre
  moves from 0 to 4. Only B's unit gets a pending bit in B. Its next
  published X is 1.33333349 with zero carry. Selective mode skips B's
  root. All-loaded evaluates it at the same pose.
* A second validated family uses distinct revisions for the unit and both
  parents. The unit declares membership in F. A B A B A A supplies ten
  units at X = 0, 2 and eight copies of 6. The separate F packet opens
  with mass 10, moment 50 and centre 5. It participates alongside the
  definition and local packets through the edits. At fold the last A
  reads the unit packet at 2/3, its parent definition at 3/3 and F at
  2/3. F still has mass 10 and its centre has moved to 5.16458321.
  The original #592 open, partial, missing and closed controls remain
  in `snode_fields`.

## Compiled identity

The first CPU run grows the same roster through these stages. A and B
retain their compiled-data addresses (checked in process) and registered
launch IDs. Each row compares the construction count with the compiler's
pending plus loaded objects. Issued SNode IDs stay at 47.

| Event | Coordinates in global order | A / B live | Builds / objects | A / B launch IDs | List bytes |
|---|---|---:|---:|---:|---:|
| Common kernels | empty | 0 / 0 | 6 / 6 | — | 4,194,304 |
| A | 1 | 1 / 0 | 7 / 7 | 1 / — | 12,976,128 |
| Add B | 1,6 | 1 / 1 | 8 / 8 | 1 / 5 | 12,976,128 |
| Grow | 1,6,11,4 | 2 / 2 | 8 / 8 | 1 / 5 | 12,976,128 |
| Advance, fold, move, reopen, advance | 1,6,11,4,9,2,7 | 4 / 3 | 8 / 8 | 1 / 5 | 12,976,128 |
| Retire tail | 1,6,11,4,9,2 | 3 / 3 | 8 / 8 | 1 / 5 | 13,107,200 |
| Reacquire and advance | 1,6,11,4,9,2,7 | 4 / 3 | 8 / 8 | 1 / 5 | 13,107,200 |

### Emitted code

Selected emitted Taichi IR from the one-worker CPU run follows. The
arguments are initialization, all-loaded, definition column and live
count. Both walks have one runtime range. Body slots are constant
ordinals within the chosen lane.

```text
reuse_walk_A.tir
  <i32> $7429 = const 0
  <i32> $7430 = argload[3]
  $7431 : for in range($7429, $7430) block_dim=adaptive {
    $7432 = loop $7431 index 0
    <i32> $7433 = argload[2]
    <i32> $7434 = global ptr [S10place<i32>], index [$7432, $7433] activate=true
    $7435 = global load $7434
    <f32> $7470 = global ptr [S17place<f32>], index [$7435, $7447] activate=true
      <f32> $7632 = global ptr [S17place<f32>], index [$7435, $7609] activate=true
      <f32> $7772 = global ptr [S17place<f32>], index [$7435, $7749] activate=true
reuse_walk_B.tir
  <i32> $12678 = const 0
  <i32> $12679 = argload[3]
  $12680 : for in range($12678, $12679) block_dim=adaptive {
    $12681 = loop $12680 index 0
    <i32> $12682 = argload[2]
    <i32> $12683 = global ptr [S10place<i32>], index [$12681, $12682] activate=true
    $12684 = global load $12683
    <f32> $12719 = global ptr [S17place<f32>], index [$12684, $12696] activate=true
      <f32> $12881 = global ptr [S17place<f32>], index [$12684, $12858] activate=true
```

Optimized CPU modules 0006 and 0007 each have one serial setup and one
range task. In A, the column offset is four times argument 2 and the
rank stride is 12 bytes (two route indices and one global rank). The
loaded coordinate indexes the pointer table. Selected LLVM follows.

```llvm
  %15 = getelementptr { i32, i32, i32, i32 }, ptr %14, i64 0, i32 2
  %16 = load i32, ptr %15, align 4
  %17 = sext i32 %16 to i64
  %18 = shl nsw i64 %17, 2
  %getch.i101 = getelementptr %S0_ch, ptr %23, i64 0, i32 1
  %24 = mul nsw i64 %indvars.iv, 12
  %25 = getelementptr i8, ptr %getch.i101, i64 %18
  %26 = getelementptr i8, ptr %25, i64 %24
  %27 = load i32, ptr %26, align 4
  %28 = shl i32 %27, 3
  %29 = sext i32 %28 to i64
  %30 = getelementptr i8, ptr %23, i64 %29
  %31 = getelementptr inbounds i8, ptr %30, i64 96
```

The capacity appears in layout offsets. No occurrence, reserved coordinate
or exposure combination gets its own code path. Exposure is a per-lane
load. Both serialized walks compared byte for byte before first launch
and after all edits and growth. Build-specific SHA-256 values follow.

```text
A  25c317b835edffd75305872267438d9cd10314b6ee557bb419c994c8d9a87d84
B  f01bfcd69cd9beca0ae37c526ae0692cd056e740ee382687f4a47d9a3f6ca45b
```

## Scope of agreement

Each CPU worker setting (one or two workers) runs selective and all-loaded.
The ordinary suite pairs admission and two advances on seven inputs,
42 states per worker setting. The #586 geometry build pairs the longer
histories too. Per mode that gives eight states each for the seven-entry
mixture, the sleeping mixture, the six-entry F case and eight A copies,
plus three each for A B, two B copies and one resting A. This totals
82 paired states per worker setting. Both settings matched without a
divergence.

The CUDA-enabled #586 comparison also matched all 82 states on an
NVIDIA GeForce RTX 3060 (12 GiB, driver 617.14) with two host workers.
Both runtimes require the requested backend. CUDA uses bulk transfers.
CPU uses direct candidate arrays and prepared bulk transfers. Local
Taichi runs reported offline-cache lock warnings at shutdown. This is
bounded comparison evidence. Full engine GPU qualification remains open.

The reference starts with the corresponding roster installed. It uses
the prepared projection, restart, native tick and exchange. The candidate
finishes before the reference starts. Checks compare exact ordered shares,
response order, fractions, FP32 centres, XYZ, local self history and pending
bits. At each advance, the prior prepared responses and parent displacement
check evaluation, carry and the raw target before one-bit publication.
The diagnostic decoder reconstructs the shares from native rank, width,
exposure and packet binding. The execution kernels store no per-share trace.
The prepared observer checks its surviving body and field handles. Candidate
claims cover entry lanes, including the per-lane local state.

The candidate alone checks permutations against canonical histories,
refusal before insertion, stale tickets, retirement and coordinate reuse.
The retired ticket fails before and after reacquiring the same coordinate
and ID. Survivors retain their claims, poses, local centres and self changes.
Additional A-only and mixed ramps advance at 1, 2, 4 and 8 entries, retaining
the previous tick across additions.

The first unsupported cover is partial exposure of a parent's repeated
units, including substituting the residual for a unit. This witness assumes
one scale, a common unit ordered before both parent keys, one residual per
parent and at most one direct membership on the unit. It exercises an open
unit field throughout. Closing its last contributor, changing pins in place,
arbitrary insertions and interior retirement are outside this test. The
paired edits fold and reopen the last entry. The test reserves two programs,
12 coordinates and two child slots per lane. The gather scans ranks for
each packet and recomputes means even for sleeping entries.

## Costs kept separate

Serialized CPU bytes below include generated code and artifact metadata.
They exclude live compiler and JIT overhead. Each row has one construction
in the first Program. The F family has its own Program with new pins and
the same construction counts.

| Kernel | Bytes | Use |
|---|---:|---|
| reuse_walk_A | 61,711 | A ranks, trials, carry and local state |
| reuse_walk_B | 54,899 | B ranks, trials, carry and local state |
| reuse_shared | 24,758 | All shared packet reductions |
| reuse_publish | 41,772 | Single commit and pending work |
| reuse_init | 62,525 | Seed and append both ranks |
| reuse_release | 55,627 | Retire a pointer lane |
| reuse_expose | 61,340 | Fold or reopen by saved offset |
| reuse_diagnostic | 66,809 | Readback only |

* Native logical payload per active lane is 68 bytes for entry, exposure,
  width, parent index and staged local history, plus three 68-byte body
  slots. The 272 bytes include 36 bytes of diagnostic targets. B reserves
  an unused slot. Global and per-program ranks reserve 12 × 12 bytes,
  shared packets 4 × 24 including change and edit flags. These counts
  exclude padding and allocator backing. List bytes above are measured
  separately.
* Host inline sizes are 384 bytes for the owner (including six 48-byte
  kernel wrappers) and 368 for the layout. Reserved vector payload is
  12 × 24 bytes of ordered claims and 2 × 624 bytes of definition records.
  Each definition includes its wrapper, compiled identity, launch ID,
  count and 560-byte binding. A detached copy of the binding requested
  another 267 bytes for the three pins, or 356 with F.
* Admission uploads 36 pose bytes for A or 24 for B. The reader uses
  16 floats plus 52 per live lane and twelve 64-bit tags, 2,656 bytes at
  capacity. CUDA uses temporary device arrays of matching widths.
* The Linux [allocation probe](COST.md#measured-work-and-storage) measures
  detached copies, excluding spare capacity. The first seven-entry fixture
  requested 12,977 bytes plus 624 inline. Its eight-frame trace requested
  114,800 plus 24 inline. The whole first-family replay vector requested
  819,168 plus 24 inline, including those copies. The F replay vector
  requested 272,910 plus 24 inline. These diagnostic maps live across
  candidate shutdown for the independent replay. No readback seeds a tick.

## Reproduce

Use the [ordinary build](README.md#reproduction) and the separate
[geometry builds](COST.md#reproduce) with Clang/LLVM 15, Release and FP
contraction off. Use #586 at `b689eb9f7526761b42d061f950d49244d478551f`
for the latter two builds, with the comparison sources from this branch.
All use Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`.
Set absolute build paths. No database is required.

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
    sha256sum reuse_walk_*.tic && wc -c *.tic
)
# Separate CUDA-enabled geometry build with the driver on the library path
cmake --build "$GPU_BUILD" --target snode_cost
source "$GPU_BUILD/engine-env.sh"
"$GPU_BUILD/snode_cost" 2 reuse-cuda
```
