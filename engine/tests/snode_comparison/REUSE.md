# Phase 4 · Reuse one compiled traversal

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7923121618)
on #596 at `c8e7aaa0ff5a1d52da61cc0a25b6356f84525fe2`.
These measurements describe [#597 at `1064ccc8`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/1064ccc83ec2ba6b4d191367fdaafecebda99c09).
For current code and reproduction see [two live parent definitions](MIXED.md).

[The original witness](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1064ccc83ec2ba6b4d191367fdaafecebda99c09/engine/tests/snode_comparison/reuse.cpp) extends [#350's indexed storage check](../../docs/NATIVE-INSTANCE-INSPECTION.md#focused-executable-witness)
to motion, carry, organizer history and a shared reduction. It lives
alongside [the whole-selection comparison](COST.md). Production still uses
the prepared owner. Phase 5 remains on hold.

## What ran

One candidate Program, one layout and 12 reserved pointer coordinates
per invocation. Each coordinate has a root and two child slots. The first
definition A has two ordered repetitions of a unit and one undisclosed
residual unit. The root retains the residual. B has one exposed unit and
one residual. The validated Warm v3 recipes use different parent pins.
Entry IDs start at 2⁴⁰ + 7, with stride three. Seed root i is
(4i + 1, i, −4i − 1). Children add (d, −d, d), with d equal to −1 and 2
in A. The one-copy sleeping control uses zero offsets.

An activation writes an entry ID, width, exposure, pose and a source rank
to the tree. The traversal walks active pointer coordinates. An open
parent reads the shared parent field and its last local change. Each child
reads the shared unit and parent fields and its local centre, then consumes
the parent's completed displacement. Each publication uses the existing
FP32 one-bit helper. Ordered means use the first source as anchor. Local
change differences the two means relative to their respective parent.
The shared kernel walks source ranks in order within each field,
independently of native lane order. A folded root supplies the combined
unit weight and its full mass. Sources and responses use whole counts.

| Event | Coordinates in contribution order | Builds / compiler objects | Active list bytes |
|---|---|---:|---:|
| Common kernels including one reader | empty | 6 / 6 | 4,194,304 |
| Compile A | empty | 7 / 7 | 4,194,304 |
| Admit 1 | 1 | 7 / 7 | 12,845,056 |
| Admit 2 | 1, 6 | 7 / 7 | 12,845,056 |
| Admit 4 | 1, 6, 11, 4 | 7 / 7 | 12,845,056 |
| Admit 8, tick, fold, tick, reopen, tick twice | 1, 6, 11, 4, 9, 2, 7, 0 | 7 / 7 | 12,845,056 |
| Retire last, then reuse | 7 survivors, then append 0 | 7 / 7 | 12,976,128 |
| Compile B after clearing the roster | empty | 8 / 8 | 12,976,128 |
| Run B, then A again through 1, 2, 4 and 8 | same rank rule | 8 / 8 | 12,976,128 |

All rows had 43 issued SNode IDs. The first activation and retirement
grew allocator/list backing. No layout growth occurred. Live compiler
objects are pending plus loaded objects from the fork's ownership counter.
The comparison checks that count against the explicit constructions,
checks the identity of the compiled object before each traversal and
checks its registered launch ID after each launch. A kept ID 1. B got 7.
The first new compilation after admitting A was the explicit specialization
of B for a different ordered child count.

### Direct evidence

The CPU one-worker `reuse-ir` run printed a single struct-for in
`reuse_walk_A.tir`. These noncontiguous lines show the same native loop
index reaching three bodies and one local result.

```text
$6760 : struct for in S1pointer noneblock_dim=adaptive {
  $6761 = loop $6760 index 0
  <i32> $6771 = const 0
  <f32> $6794 = global ptr [S13place<f32>], index [$6761, $6771] activate=true
  <i32> $6936 = const 1
  <f32> $6959 = global ptr [S13place<f32>], index [$6761, $6936] activate=true
  <i32> $7079 = const 2
  <f32> $7102 = global ptr [S13place<f32>], index [$6761, $7079] activate=true
  <f32> $7295 = global ptr [S34place<f32>], index [$6761] activate=true
```

Optimized LLVM module 0006 has one `reuse_walk_A_kernel_3_struct_for`.
The runtime block and iteration produce the pointer coordinate. Selected
instructions from `function_body` follow.

```llvm
%12 = udiv i32 %lsr.iv, 12
%13 = mul nuw i32 %12, 12
%14 = sub nuw i32 %lsr.iv, %13
%19 = load i32, ptr %5, align 4
%20 = mul i32 %19, 12
%21 = add i32 %20, %14
%26 = shl i32 %21, 3
%27 = sext i32 %26 to i64
%28 = getelementptr i8, ptr %25, i64 %27
%29 = getelementptr inbounds i8, ptr %28, i64 96
%30 = load ptr, ptr %29, align 8
```

The constant 12 is layout capacity. There is no dispatch chain on entries
or slots. The two control arguments are initialization and all-loaded.
A's compiled serialization before its first launch and after the final
growth sequence compared byte for byte. Both files had SHA-256
`46582536a61a6561ce13a3847e7bd4f2c9393ef3e71dac3a996a46ec17fff995`.
IR identifiers and artifact hashes are build-specific.

## Agreement and limits

* CPU workers 1 and 2 each passed selective and all-loaded. The ordinary
  suite compares the initial state and first two ticks. The independent
  #586 owner also covers both edits and the next three advancing ticks.
  Per worker and mode that is eight states for A with eight copies, three
  for B with two copies, and three for sleeping A with one copy. The same
  28 states passed on an actual NVIDIA GeForce RTX 3060, 12 GiB, driver
  617.14, with two host workers. Both runtimes require the requested
  backend. CUDA uses bulk arrays. CPU uses direct arrays in the witness
  and the prepared bulk path. The IR excerpt and serialized sizes are CPU.
* Ordered shares, roles and fractions, centres, XYZ, pending bits and
  self history agree. For each advance the reference's prior ordered
  responses and published parent displacement independently check the
  candidate's carry, raw target and evaluation flag. No ordinary difference
  was found. For the last entry in A, the first root X goes from 29 to
  25.5833359. The first child receives −3.41666412. After tick 2 the folded
  root moves from 15.9907417 to 16.4033966 on tick 3. Reopening restores
  the first child at 6.6873455. Outside poses, local changes and claims
  survive each edit. A retired ticket fails both before and after inserting
  the same ID into the same slot. The replacement starts at its seed pose.
* The prepared comparison starts with the roster installed. Retirement,
  reuse and the additional live ramp with an advancing tick at **each**
  population are candidate invariants. The ramp checks surviving claims,
  poses and local history at each addition. No prepared state feeds it.
* The first unsupported transitions are mixing parent programs in a
  simultaneous roster, changing the fixed relation roles, closing the last
  unit field or exceeding the reserved width/capacity. This fixture only
  edits and removes the last contributor, keeping reinsertions last.
  It supports complete direct children or a folded root, with at least
  one contributor still open. It recomputes both shared means on every
  step and wakes all participants on a roster/cover change. Timing,
  arbitrary edit rollback and general layout migration remain open.
* Separately, the original #596 menu failed with `map::at` when the
  missing-parent request for 7 preceded opening 9. The scripted prebinding
  now leaves the baseline unchanged for refusals, including valid shapes
  scripted for numeric rejection. The live lookup uses the installed
  selection. The regression compares the clean and refused histories
  through the next tick, including saved offsets, claims, generation
  and pending work. It also passes against #586. The new traversal uses
  no menu.

## What remains in memory

| Kernel | Builds | Serialized CPU bytes | Consumer |
|---|---:|---:|---|
| reuse_init | 1 | 60,503 | Admission, including rank and pose |
| reuse_release | 1 | 54,234 | Pointer deactivation |
| reuse_expose | 1 | 60,847 | Save or restore offsets at a supplied coordinate |
| reuse_shared | 1 | 24,078 | Two ordered field reductions |
| reuse_publish | 1 | 40,688 | Commit positions, history and wakes |
| reuse_diagnostic | 1 | 64,460 | Test readback only |
| reuse_walk_A | 1 | 56,985 | Root and two active child ordinals |
| reuse_walk_B | 1 | 50,377 | Root and one active child ordinal |

These are serialized artifact sizes. In-memory compiler and JIT backing
is outside that measurement. The following counts separate native leaf
payload, host objects and diagnostic copies. They exclude allocator
overhead and padding in native cells. List backing above is measured
independently. Taichi reported offline-cache lock warnings at shutdown.

* Each host definition is 344 inline bytes including the 48-byte kernel
  wrapper. Its two pins take another 89 requested bytes each in the
  scoped copy probe. They identify the code and diagnostic roles.
  The shared owner is 368 inline bytes including six wrappers. The layout's
  336 host bytes hold node references for lowering and measurement.
* A lane has 64 logical bytes for ID, exposure, width, local centre and
  self change with staged versions. Its three body slots each have 68
  bytes for XYZ, trial, saved offset, carry, raw target and two flags.
  This gives 268 bytes per active pointer lane, including 36 bytes for
  diagnostic raw targets. Unused body slots still cost capacity. The
  host claim and rank order reserve 12 × 24 bytes. Claim versions
  distinguish reincarnations. The native order vector reserves 12 × 4
  bytes and the two shared field packets use 40 bytes.
* For this family the changing relations are encoded by the width,
  exposure and one ordered lane index. There is no stored row per source.
  Eight open copies have 56 ordered sources (16 unit, 24 parent,
  16 local) and 64 responses including eight self inputs. Folding one
  leaves 51 sources and 58 responses. More general roles or arbitrary
  source permutations need additional binding work.
* The per-admission pose buffer holds 36 bytes for A or 24 for B.
  The test transfers eight shared floats, 51 floats per live lane and
  12 64-bit tags per observation. This is 1,760 bytes at eight lanes
  or 2,576 at capacity. CUDA uses additional temporary device buffers of
  the same widths. No observation supplies a later tick.
* The independent reference consumes the retained fixture and decoded
  maps after the candidate Runtime has gone away. The Linux cost target
  uses [the scoped allocation probe](COST.md#measured-work-and-storage)
  on detached copies. A copy of the eight-entry study requested 14,206
  bytes plus 624 inline. Its eight-frame trace requested 153,552 plus 24
  inline. Copying the full six-comparison vector requested 396,650 plus
  24 inline, including those two objects. These are diagnostic copy costs
  and exclude unused vector capacity in the originals.

## Reproduce

Use the [ordinary and contact builds](README.md#reproduction) and the
[separate geometry configuration](COST.md#reproduce) with Clang/LLVM 15,
Release, FP contraction off, viewport and Warm integration on. The engine
for the geometry build is #586 at `b689eb9f7526761b42d061f950d49244d478551f`.
The contact check uses #584 at `26324d3c0c0388222ec004747df1008d6c2f1dbc`.
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648` is common.
Use absolute paths and a fresh output directory for IR. No database
connection is needed.

```bash
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" --no-tests=error -V -R '^snode_.*_[12]$'
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference snode_cost
ctest --test-dir "$GEOMETRY_BUILD" --no-tests=error -V \
  -R '^snode_(geometry|reuse)_reference_[12]$'
source "$GEOMETRY_BUILD/engine-env.sh"
"$GEOMETRY_BUILD/snode_cost" 1 reuse
(
  cd "$(mktemp -d)" || exit 1
  pwd
  "$GEOMETRY_BUILD/snode_geometry_reference" 1 reuse-ir &&
    cmp reuse_walk_A.tic reuse_walk_A_after.tic &&
    sha256sum reuse_walk_A*.tic
)

# Separate #586 build with ENGINE_TAICHI_CUDA=ON and driver on library path
cmake --build "$GPU_BUILD" --target snode_cost
source "$GPU_BUILD/engine-env.sh"
"$GPU_BUILD/snode_cost" 2 reuse-cuda
```
