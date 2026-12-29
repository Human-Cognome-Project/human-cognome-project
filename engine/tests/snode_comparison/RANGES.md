# Phase 4 · Flat ranges, scheduling and allocator cost

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7954305231)
on [#600 at `fa295f09`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/fa295f09e759c308cb5d55a47e4586c96ec11173).
This is a native comparison experiment. Production and the Taichi fork
are unchanged. [Measurements](ranges.csv) cover the same calculation
on CPU and a physical RTX 3060. Phase 5 remains on hold.

* **Use direct bounds for these flat branches.** A traversal list
  describes the same capacity, including the holes. Both paths test
  native activity. Keep discovery available for deeper sparse layouts.
* **Keep the larger cell chunks for dense, rapidly growing GPU branches.**
  The 1,024-cell alternative helps many lightly used definitions. Its
  growth cost on CUDA depends strongly on the admission batch. Choose
  growth policy separately from traversal.
* **Leave CPU struct-for blocking adaptive here.** The parent cap already
  gives one slot per split. CUDA has different scheduling. Explicit
  size one there severely reduced the number of participating threads.

[Shared occurrence addresses](POOL.md) revisits these measurements.
The paired owner now uses one pointer domain. The partitioned scale
cases below remain available as controls.

## What the lists buy

The [flat candidate](reuse.cpp) stores occurrence payload under one root
pointer per pin. A pointer slot costs 16 root bytes for lock and pointer.
The packet array adds 40 bytes per field. The measured root cells were
786,624 bytes for 49,154 slots and four packets, 17,104 for 1,024 slots
and 18 packets, and 6,400,160 for 400,000 slots and four packets.
There is a separate ambient cell per branch.

[Root list generation](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1476)
makes consecutive ranges of at most 1,024 slots. For capacity C it
produces ceil(C/1024) records whether one or all cells are active.
A struct-for launch clears the count and rebuilds those records.
Backing is retained across phases and ticks. It carries no pose, share,
connection, eligibility or exposure information. The root's own
one-record list is seeded at sparse tree creation even with direct
walks. The experiment leaves this automatic runtime cost in place.

`Emit::each` instead emits a native range and an activity test before
payload access. The one-worker CPU A walk begins as follows.

```text
<i32> $13737 = const 0
<i32> $13738 = const 8
$13739 : for in range($13737, $13738) block_dim=adaptive {
  $13740 = loop $13739 index 0
  <gen> $13741 = global ptr [S1pointer], index [$13740] activate=true
  <i32> $13742 = is_active [S1pointer] ptr = $13741
```

The optimized walk contains `reuse_walk_A_kernel_0_range_for` and
`atomicrmw fadd`. There are no clear or listgen tasks. Test readback
verifies zero allocated traversal chunks for each branch after
observation. Native activation and GC still run on edits. The host
still dispatches three phases per live definition and one finish,
with synchronization after each. It supplies no roster or ranks.
Inactive checks cost three times the nonempty branches' combined
capacity per step, **including** checks that find a live cell.
A very sparse oversized branch can therefore waste substantial work.
[Nonroot generation](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1525)
can discover children of active sparse parents and avoid entire absent
subtrees. The flat result does not justify removing that machinery.

For #600's seven entries both paths check 11 slots per phase and
enter seven active bodies. Unit, A and B still record 7/11, 4/12 and
3/6 visits/XYZ reads. F still gets 6/10, mass 10, moment 50 and X = 5
with 0, 2 and 4 unrelated C entries. C has no F operation. The separate
observer checks all 15 slots including empty C. It previously caused
a 4 MiB C list even before C admission. The new stock seven-entry
list backing is 13,107,200 bytes versus 25,690,112 on #600. Three
4 MiB branch chunks disappeared, including the observer-only one.
First A alone takes 8,650,752 bytes and the first A retirement brings
the seven-entry run to 13,238,272. The test layout now holds 112 inline
bytes and 816 bytes in its three descriptors. The owner stays at 360
inline bytes. Trace and reader remain 2,520 and 3,200 bytes.

| Branch set | Ranges per listed contribution pass | Active / capacity | Loaded packet visits | Loaded XYZ reads |
|---|---:|---:|---:|---:|
| A and B in #600 | 1 + 1 | 7 / 11 | 14 | 29 |
| Six plus four C | 1 + 1 + 1 | 10 / 15 | 22 | 40 |
| Two wide, first | 33 + 17 | 2 / 49,154 | 6 | 11 |
| Two wide, full | 33 + 17 | 49,154 / 49,154 | 147,462 | 294,923 |
| Sixteen light | 16 × 1 | 40 / 1,024 | 120 | 208 |
| Million bodies | 196 + 196 | 400,000 / 400,000 | 1,200,000 | 2,200,000 |

The upper two rows use the paired trace. Scale rows derive counts from
fully open recipes and check packet masses and centres after each
stage. These are shared packets only. For A/B copies the unit and F
each take the children, and the definition takes root plus children.
An all-loaded tick still computes each occurrence's local mean.
At a million bodies, 600,000 children participate in each of the two
common fields. Slot capacity alone cannot predict these counts.

## CPU scheduling correction

The [CPU code generator](../../taichi/taichi/codegen/cpu/codegen_cpu.cpp#L182)
caps the block by the root parent's single element before
[forming splits](../../taichi/taichi/codegen/llvm/codegen_llvm.cpp#L2299).
The #600 inference from one worker was wrong. In both one- and
two-worker LLVM dumps the final helper stores the **same** element
size and split count for adaptive and explicit one. The runtime passes
list length × splits to the [CPU pool](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1616).

| Capacity | Active | Final size, splits | Records | Scheduled CPU tasks | Nonempty coordinate ranges |
|---:|---:|---|---:|---:|---:|
| 8 | 7 | 8, 8 | 1 | 8 | 8 |
| 3 | 2 | 3, 3 | 1 | 3 | 3 |
| 2,051 | 2,050 | 1,024, 1,024 | 3 | 3,072 | 2,051 |

Each probe leaves the penultimate slot inactive. The final record
covers [2048, 2051). The helper rejects 1,021 empty splits. Slots 2048
and 2050 wrote tags, 2049 and the guard at 2051 stayed zero. Across
three passes on the same tree the one-worker run always used worker
zero. With two workers, both settings used just one worker on the
eight-slot branch. On the large branch both workers participated.
Worker zero took 1,164, 1,237 and 1,584 active cells under adaptive
and 1,166, 1,990 and 419 under explicit one. Worker counts are
observations, never test requirements.

[CPU range lowering](../../taichi/taichi/transforms/make_cpu_multithreaded_range_for.cpp#L96)
instead scheduled one or two tasks with inner blocks of at least 512.
Two workers give blocks of 1,026 and 1,025 for 2,051 slots. One worker
took both tasks in each observed direct scheduling pass. At small
capacities the second range is empty. This loses potential parallelism
on tiny branches. The independent CUDA probe recorded 2,050 distinct
threads with direct bounds, 258 with adaptive struct-for and three
with explicit one. On eight slots the counts were 7, 7 and 1.

## What the allocator retains

[The runtime](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1176)
sets up independent traversal and node managers. Stock traversal
chunks hold 65,536 records × 64 bytes. Their theoretical span of
67,108,864 flat coordinate slots is unrelated to live bodies or
connections. The million-body branches each use 196 records (12,544
bytes) of 4 MiB. Even there each list uses only 0.30% of a chunk.
A single complete contiguous range could be represented by the
capacity already on the node.

The [test-only alternative](small-chunks.sh) builds separate LLVM
bitcode with 64 records per traversal chunk and 1,024 cells per
allocator chunk. All managers still grow. At the tested sizes the
former gives one 4 KiB page per short traversal and four pages per
200,000-slot branch. For a retained fixed flat traversal the exact
record count is known. Rounding that count to the next power of two
with a one-page floor would give the same 16 KiB in one request here.
That last single-request policy is a projection. Deeper discovery may
need to grow with the actual active parent set.

The [pointer allocator](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L694)
receives 16,384 elements explicitly. The constructor's fallback of
131,072 is unused. It halves counts if necessary to keep data chunks
within 128 MiB. The observed aligned cell stride is **272 bytes**
for 264 logical bytes, including the three diagnostic target vectors.
It matches the compiled cell size and runtime data-list stride on both
backends. A stock data chunk costs 4,456,448 bytes. The alternative
costs 278,528. Each free and recycled chunk holds the same number of
32-bit indices, costing 65,536 or 4,096 bytes independently.
[First touch](../../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1858)
allocates a directory page per 512 chunk pointers and the requested
chunk, aligned to 4 KiB. The backing column sums traversal, data, free
and recycled chunks. It excludes directories, manager objects, ambient
storage, root payload, compiler and observation buffers.

| Direct walk stage | Stock data chunks | Smaller data chunks | Stock backing B | Smaller backing B |
|---|---:|---:|---:|---:|
| Tree before activation | 0 | 0 | 4,194,304 | 4,096 |
| One copy each of two definitions | 2 | 2 | 13,107,200 | 561,152 |
| 1,024 each | 2 | 2 | 13,107,200 | 561,152 |
| 1,025 each | 2 | 4 | 13,107,200 | 1,118,208 |
| 16,384 each | 2 | 32 | 13,107,200 | 8,916,992 |
| 16,385 each | 4 | 34 | 22,020,096 | 9,474,048 |
| 32,769 A and 16,385 B | 5 | 50 | 26,476,544 | 13,930,496 |
| Retire to one each, then reuse | 5 | 50 | 26,869,760 | 14,323,712 |
| Separate 16-pin tree, 40 copies | 16 | 16 | 75,497,472 | 4,460,544 |
| Separate 200,000 each | 26 | 392 | 120,061,952 | 109,187,072 |

The first two-branch ramp crosses both thresholds. Two-worker CPU
pool calls changed from 34 to 36 across the relevant boundary under
each policy. At full width the counts were 37 and 82. Each extra data
chunk here has its own request. The GPU serves requests from a reserved
pool. The measured pool reservation stayed at 1,093,189,632 bytes
even when the requested bytes changed. CPU reservations likewise
include a large baseline. These are distinct accounting layers.

Deactivation locates each cell by searching chunk pointers, appends
its index to recycled storage and runs GC. GC clears cells, moves
indices to free storage and empties the recycled count. At 49,154
copies, retiring 49,152 leaves 49,154 data records and 49,152 available
indices. Each index list retains 196,608 bytes across both branches
under either policy. Re-admission consumes those indices with no new
data chunks. One GPU stock run took 5,404 ms for this first retirement
including lazy kernel work and 0.28 ms to reuse the cells. Smaller
chunks took 4,983 ms and 0.35 ms. One sample cannot isolate GC from
first-use compilation. No recurring chunk growth or pool call delta
was observed during the timed ticks.

## Work at scale

[Scale probe](traversal.inc) sizes are experimental, including a
[million-body working set](../../../docs/field-physics-and-tick-notes.md#this-host-is-the-floor-not-the-target).
They are synthetic, fully exposed definitions, alternating width two
and one. Each has its own packet and shares the unit and F. No Warm
assembly or per-occurrence host replay is timed. Batch mutations supply
constant unit XYZ and distinct 64-bit IDs. This isolates occupancy and
makes every mass and centre exact. The paired controls separately test
motion and every source identity. Scale walks omit diagnostic atomics.
The loaded pass evaluates every body and source. On the clean selective
pass the branches still traverse but no packet recalculates.

Each row in [ranges.csv](ranges.csv) records a stage. `tree_ms` covers
tree installation, `build_ms` constructs the kernels and `edit_ms`
measures activation or removal. `first_ms` includes the initializing
step. First launches can add lazy compilation. For example the stock
two-worker mixed direct run spent 8.18 ms installing the tree, 8,385 ms
building programs, 215 ms activating the first 16 cells and 606 ms on
initialization. At 40 copies loaded ticks took 1.25 ms. Compilation
and dispatch scale with pins. Data chunks scale with each branch's
high water mark. The 16 light branches use only 40 of 262,144 stock
cell slots, or 40 of 16,384 smaller ones. Each branch can address only
64 positions. The stock listed version used 142,606,336 backing bytes
for that case versus 4,526,080 with both smaller policies.

After initialization and a warm tick, each timing is the median of
three five-tick batch means, including synchronization. Observation
and allocation queries are separate. Runs were local, some alongside
other checks. Treat differences as observations, especially small
ones. Columns below are loaded / clean milliseconds on stock chunks.

| Backend | 1M bodies, direct | 1M bodies, listed |
|---|---:|---:|
| CPU, one worker | 67.78 / 20.03 | 88.56 / 33.85 |
| CPU, two workers | 167.16 / 22.82 | 216.89 / 83.82 |
| CUDA, two host workers | 20.98 / 6.76 | 19.99 / 6.30 |

Two CPU workers took longer on loaded ticks in this run. The shared
atomic destinations are a possible contention point. We did not isolate
the cause. At 16,384 and 16,385 copies per pin the two-worker direct
stock timings were 9.22 and 8.46 ms loaded, 1.45 and 1.27 ms clean.
Adding two chunks produced no clear recurring step up. At two live
cells in 49,154 slots after retirement, the same direct walk still
took 0.31 ms clean. Compacting or discovering sparse subsets could
be worthwhile if occupancy stays low.

| Million-body direct growth | Data slots reserved | GPU growth ms, 16,384 per launch | GPU growth ms, 1,024 per launch | Loaded GPU tick ms, larger batch |
|---|---:|---:|---:|---:|
| Stock | 425,984 | 3.36 | 25.80 | 20.98 |
| Smaller | 401,408 | 13,752 | 22.39 | 20.17 |

Starting with one live cell per pin, the ramp adds 199,999 each in
26 or 392 synchronized launches overall. The listed path independently
took 13,673 ms under smaller chunks and larger batches. The small
chunks save 6,684,672 data bytes here at the cost of 392 data chunks
versus 26. The 16,384 batch can cross 16 small boundaries in one
branch launch. The 1,024 batch crosses at most one. First touch
serializes publication under the list lock. This experiment isolates
a batch-size effect, without attributing the full delay to that lock.
Prefer larger chunks for dense CUDA ramps unless admission batches
are coordinated with the chunk policy. For many sparse pins prefer
smaller first allocations. For flat GPU branches the listed tick was
competitive at high occupancy. Retaining a right-sized list is a
reasonable backend choice if that small timing advantage repeats.

## Reproduce

Use [the existing build instructions](VISITS.md#reproduce) with these
test sources, #586 `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15,
Release and contraction off. Use absolute build paths. Run from the
repository root with the CUDA driver available to the GPU build.
The shell helper only writes under the new output directory.
Keep the modified bitcode isolated from normal runs.

```bash
set -e
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" -V --no-tests=error -R '^snode_.*_[12]$'
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference snode_cost
ctest --test-dir "$GEOMETRY_BUILD" -V --no-tests=error -R '^snode_(geometry|reuse)_reference_[12]$'
cmake --build "$GPU_BUILD" --target snode_cost
out=$(mktemp -d)
bash engine/tests/snode_comparison/small-chunks.sh "$out/small" "$GPU_BUILD/taichi-runtime"
(
  source "$GEOMETRY_BUILD/engine-env.sh"
  cd "$out"
  "$GEOMETRY_BUILD/snode_geometry_reference" 1 reuse-ir
  cmp reuse_walk_A.tic reuse_walk_A_after.tic
  cmp reuse_walk_B.tic reuse_walk_B_after.tic
  "$GEOMETRY_BUILD/snode_geometry_reference" 2 reuse
)
(
  source "$GPU_BUILD/engine-env.sh"
  "$GPU_BUILD/snode_cost" 2 reuse-cuda
)
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  workers=${config: -1}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  mkdir "$out/$config"
  (
    cd "$out/$config"
    TI_LIB_DIR="$dir/taichi-runtime" "$dir/snode_cost" "$workers" traversal "$backend" schedule
  )
  for mode in wide wide-list mixed mixed-list million million-list million-batched; do
    for lib in "$dir/taichi-runtime" "$out/small"; do
      TI_LIB_DIR="$lib" "$dir/snode_cost" "$workers" traversal "$backend" "$mode"
    done
  done
done
```

Each mode starts a fresh process. `-list` selects adaptive struct-for
and `million-batched` uses direct bounds and the shorter growth batch.
In the CSV, `per_list` and `per_node` identify the runtime policy,
`walks` counts definitions, `high` counts data list records and
`available` discounts consumed free indices. `records` sums traversal
records across branches. `root` counts the root list, `root_cell` the
separate payload. Sizes are bytes. `pool_delta` measures additional
pool allocation calls over the timed steps. Setup values repeat across
stages of the same run. The helper also ran the CPU two-worker scheduling
case against small chunks, confirming 4,096 bytes for three records.

The ordinary sweep passed 18/18 and the #586 sweep 4/4. The affected
ordinary pair and both geometry worker settings passed again after
factoring out the optional scale diagnostics. Per CPU worker setting,
the reference paired 30 ordinary and 65 geometry states per mode.
The separate RTX 3060 run paired 65 per mode on CUDA with two host
workers. A/B artifacts were byte-identical before and after reuse.
The permutation control checks entry and ordinal pose before advancing
and rejects a diagnostic swap of repeated children. Later FP32
histories stay independent. Local runs emitted Taichi offline cache
lock warnings. No generated bitcode or machine paths are needed in Git.
