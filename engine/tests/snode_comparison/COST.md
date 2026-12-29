# Phase 4 paired costs

This is a bounded [comparison](../../../docs/snode-realignment-plan.md#4-measure-the-complete-replacement)
on #594 at `ecaf2a15ec5c3272359ad7ef1396b114f9e0bb6c`. Both paths in the
measurement binary use the engine at #586
`b689eb9f7526761b42d061f950d49244d478551f`. Only the comparison sources
come from this PR. The ordinary tests still use their own checkout, including
#590 carry. [Contacts](README.md#reproduction) use #584 at
`26324d3c0c0388222ec004747df1008d6c2f1dbc`. All use Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`.

**Decision for review.** The tree removes the prepared projection and frame
rows from this rooted traversal. Its steady dispatch is small. It still
specializes code and retains inputs for whole selections. In the deep case
it pays more for compilation and native lists than the prepared owner.
There is no evidence here for switching the ordinary path or retiring the
independent transport API.

## Agreement and boundaries

* The hidden connector passes last close, reopening B at 21 with F at
  25.5, then C at 18 without moving B or changing its claim. The folded
  and low starts initially need `[]` and `[1,1]`. Both reserve `[1,2]`
  before the first saved-offset audit. All listed paths contribute widths.
  All valid menu alternatives contribute organizer depths and shared keys.
  At first disclosure B inherits 14 through hidden C. Showing C gives 14.
  Folding saves two valid zeros. Reopening after P moves to 16 gives B at 16.
  There is no tree migration. A menu lookup outside the prebound set is
  unsupported. The incomplete Warm cover is rejected before publication.
* Opening 9 and then closing 7 exposed a source ordering error on four
  and eight lanes. At the second edit sorting all outside rows by ID lost
  the order left by the first edit. The fix carries outside rows in their
  prior order, appends the edited entry and checks the whole permutation.
  New packets start in occurrence order. The menu now keys all entries.
* `check` gives separate runtimes the same validated bundle, pins, positions,
  actions and observation points. It requires ordered source IDs, ordinals,
  exact shares, response order and fractions, self changes, XYZ, mass,
  pending work, advancing evaluations, generation and tick to agree.
  The owners use different claim representations. The prepared observer
  checks continuity of surviving native handles and the live controls check
  incarnations, stale reads, refusal and retry. [The two sibling traces](LIVE.md#what-to-look-for)
  retain the injected discrepancy at generation 5, tick 0. That overwrite
  bypasses #586 invalidation. It is excluded from every timing.
* The independent link control reaches `CascadeLinks` on the first request
  for two links with no link capacity. The installed generation survives.
  The prepared path grows and removes the links. The direct tree has no
  admission operation for an independently selected subset of frame links.
  It uses zero such rows for rooted carry. No general index was allocated.
* The local store had no published recipe to acquire. The measured publication
  was a new seven-tool, one-entry Warm v3 cover from a private PostgreSQL
  fixture, selection `14f2e6a3-1e78-44c6-8cd2-82aca5f1ebef`,
  revision `08734028-2773-4132-80c2-bdd7b2e13486`. The manager acquires
  the bundle before timing. Fresh #586 placement agrees with the candidate's
  nine pinned FP32 components. After the [edits](LIVE.md#what-to-look-for),
  generation 5 at tick 2 gives (0.545961618, 0.468386769, −0.459486067).
  The production CPU direct operator saved a 682-byte V5 file plus template
  and recovery files (708 and 962 bytes). A fresh receiver reported saved
  tick 2 at generation 1, tick 0 and retained that pose at tick 1.
  `restore` independently acquires the recipe, uses the existing V5 reader
  and binding verification, and starts both owners with that single decoded
  pose for 12 ticks. This covers a folded restart only. The candidate lacks
  a V5 writer. The production format carries no live menu or dormant offsets.
  No historical multilingual study or occupancy claim is included.

## Measured work and storage

[Inventory](inventory.csv) and [reader bindings](selections.csv) use one-worker
CPU bulk selective checks. Reader rows count constructions in chronological
order, including reconstruction after order changes. A menu keeps one input,
shape, seed pose, source/response vectors and rank map for each distinct
valid selection, plus keys for invalid selections. They support future edits,
IR generation and decoding. The host has no per-tick binding upload.
A surviving owner also retains claim maps and its last detached publication
for guarded reads. During an edit a proposed claim copy overlaps them.
The scoped heap columns count requested scalar C++ allocations in linked
objects on the calling thread, from scope entry to exit. They exclude
allocator overhead, previously live objects, other threads, and allocations
internal to shared libraries. Observation peaks include first-use reader
construction. Trace peaks include vector growth and copying the detached
state, with a separate last-copy figure. These scopes overlap process RSS.

| Copies | Valid selections | Menu live / peak B | Peak extra claims B | Logical tree B | Compile requests | Total compiler s |
|---:|---:|---:|---:|---:|---:|---:|
| 2 | 4 | 44,796 / 48,648 | 964 | 1,120 | 11 | 1.319 |
| 4 | 4 | 58,060 / 63,024 | 1,140 | 1,984 | 11 | 2.399 |
| 8 | 4 | 84,588 / 91,776 | 1,492 | 3,712 | 11 | 5.684 |

The construction has five pinned tools throughout. Each additional lane
costs 432 logical bytes here and adds 6,632 live scoped menu bytes across
four alternatives. The eight-lane mixed input replaces three folded entries
with a different shape. It retains 78,372 menu bytes. Keeping the eight
identical lanes with just the initial selection (`sleep`) takes 23,201.
In `copies8` opening entry 9 changes 10 bodies, 6 fields, 36 sources and
38 readings to 11, 7, 39 and 42. Closing 7 then 9 leaves 8, 1, 8 and 8.
The layout count stays one. There is no separately compiled shared
definition body. The two walks per selection and unrolled code still scale
with occurrences. A shared immutable definition and per-entry retained
order are candidates for further study.

Logical capacity uses 16 bytes per lane, 72 per dense coordinate including
16 for the valid bit word and saved XYZ, and 64 per packet. Packet capacity
includes every coordinate of each organizing depth and the shared reserve.
These are payload calculations from [the leaves](direct.cpp), excluding
padding, masks and allocators. The folded/low cases each reserve eight
coordinates and 128 offset bytes. They need eight/nine packet slots
respectively. The reader buffer adds the width in `selections.csv` and a
four-byte status per cached bulk runner. Direct CPU passes host memory for
both. Each edit also uses a four-byte validation result. A changed order
discards that selection's old runner. Diagnostic decoding reads every listed
non-root offset and emits the ordered trace even when all bodies sleep.

## Timings and backing

[Process results](costs.csv) cover 52 matched schedules (811 compared states),
then 112 timed processes including repeat pairs. The figures below are
exploratory. CPU checks, CUDA compilation and other tests shared a machine.
The load changed between runs. In particular, the faster second and third
all-loaded trials do not establish a speedup from waking more bodies.

| Hidden connector | Tree | Prepared |
|---|---:|---:|
| CPU bulk 1 selective, admission after runtime, ms | 102.28 | 4,380.48 |
| Four edits incl. generation and compile, ms | 404.93 | 1.62 |
| First tick incl. compile, ms | 1,248.18 | 3.41 |
| Compiler calls across all phases, s | 2.445 | 3.412 |
| Steady tick min / median / max, µs | 31.49 / 34.76 / 78.47 | 3,400.61 / 3,713.75 / 4,416.13 |
| Steady observation median, µs | 10.77 | 412.81 |
| Per tick launches / explicit sync / download B | 3 / 2 / 4 | 12 / 2 / 288 |
| Observation launches / explicit sync / download B | 1 / 1 / 592 | 3 / 6 / 6,492 |
| Layouts / registered SNodes / CPU root extent B | 1 / 111 / 4,096 | 5 / 32 / 20,480 |
| List backing after ticks, B | 19,791,872 | 61,374,464 |
| Peak RSS through last sample, KiB | 115,896 | 123,656 |
| CUDA bulk 2 selective, steady median, µs | 1,164.64 | 8,153.90 |
| CUDA device-wide start / sampled max, MiB | 4,073 / 5,270 | 4,073 / 5,296 |

This CPU tree builds one initializer, four edits, five readers and three
motion kernels. Each steady tick reuses the motion trio and one observer.
The compiler has 13 pending objects and zero disk loads versus 40 and zero
on the prepared path. In every paired timing the number of wrapped compile
requests equals the pending count. No compile lookup hits were seen. The
sparse growth control below has one reuse across 81 requests. Taichi
reported offline-cache lock warnings including at shutdown. No cache was
cleared. The process measurements exclude shutdown.

CPU direct independently selects external arrays for the tree and
`HostPath::CpuDirect` for the prepared owner. For example, hidden direct
two-worker all-loaded still reads the tree's validity word and 592-byte
output in host memory. Explicit tree downloads are zero. The prepared
tick and test observation still download 288 and 6,012 bytes respectively.
On CUDA the hidden prepared tick downloads 364 bytes. The tick readbacks
belong to execution. The separate observation includes the viewport report,
response trace and pending/evaluation checks or the native tree reader.

| CPU bulk 1, eight lanes / ten bodies | Median µs, trials 1 / 2 / 3 | Evaluated / responses / dirty fields / source rows per steady tick |
|---|---|---|
| Tree selective | 43.22 / 38.59 / 56.63 | 0 / 0 / 0 / 0 |
| Tree all-loaded | 75.40 / 35.35 / 36.11 | 10 / 38 / 6 / 36 |
| Prepared selective | 3,408.03 / 2,996.30 / 3,073.71 | 0 evaluated |
| Prepared all-loaded | 6,232.43 / 3,171.62 / 2,966.56 | 10 evaluated |

The sleep input uses equal poses. After the first selective tick all
eight lanes sleep. Selection, validation and observation still visit the
study. The all-loaded run forces evaluation and reduction. Hidden supplies
a moving control with four evaluations, 14 responses and 12 source rows.
The wide case has one lane with eight children. The first tick evaluates
nine bodies, 25 responses and three dirty fields with 24 source rows. Its
CUDA all-loaded median was 302 µs against 2,939 µs prepared. These are
whole ticks. They do not isolate traversal as a bottleneck.

The deep fixture has six child levels, declared scales and aliases, entry
`UINT64_MAX` and base share 9,007,199,254,740,993. `packed` drops only the
three singleton ordinal axes. Distinct leaves remain at each level.
Both versions evaluate 10 bodies with 54 readings and 46 source rows.
Packing changes 251 registered nodes to 248 but both still reserve 54
coordinates, 47 packets and 64,749,568 bytes of lists, above the prepared
61,374,464. CPU bulk selective total compiler times were 21.17 and 35.67 s.
CUDA all-loaded gave 71.68 and 15.38 s. The spread and different host loads
preclude attributing that difference to axis packing. The fork allows
12 index dimensions including the lane. The comparison refuses a further
non-unary axis before native indexing. This is a code boundary. No
maximum-size search was performed.

### Sparse growth at fixed capacity 2,263

The [separate #586 fixture](sparse.cpp) samples refresh with the old
owner still installed. The host/native frame and child payload goes from
8/8 to 72/40 bytes, a 96-byte increase. Both copies together use 80/48.
The proposed 81,468-byte general index is hypothetical.

| At refresh | Installed, request refused | Expanded, both alive |
|---|---:|---:|
| Layouts / SNodes | 4 / 30 | 8 / 60 |
| Runtime requested B, both backends | 61,548,418 | 123,096,836 |
| Active list backing B, both backends | 61,374,464 | 122,748,928 |
| CPU root extent B | 147,456 | 294,912 |
| CPU pool reserved B | 1,074,138,040 | 1,074,534,352 |
| CPU process RSS peak KiB | 121,120 | 141,280 |
| CUDA pool reserved B | 1,093,194,805 | 1,093,200,010 |
| CUDA process RSS peak KiB | 333,304 | 381,388 |

Expansion through refresh added 42 compile calls, 48 launches and 33
explicit synchronizations, uploading 92,284 bytes and downloading 36,640
on CPU or 36,648 on CUDA. Device-wide usage started at 4,078 MiB and
sampled up to 5,281 MiB. Refolding removed transport without shrinking
the two owners' backing. Both backends passed the movement, refusal,
installed-state and subsequent removal assertions.

### Reading the data

* All times in the CSV are microseconds. Admission sums binding (menu
  or projection), declared layout and initialization, excluding runtime
  creation. Phase times include compiler time. `compile_us` counts time
  inside the two Program compilation entry points. IR construction stays
  with its caller. Edits are totals for applied tree changes and all
  prepared requests. The two Warm no-op/refusal checks on the tree are
  part of trace validation. Prepared test pose injection is in control,
  candidate pose staging in edit. Every run observes admission and every
  action, then retires its runtime.
* Steady figures use the last ten of 12 appended ticks. Tick times give
  min, median and max. Tick counters and native visit witnesses give means.
  Observation, trace-copy and publication logging columns give medians
  unless marked total or first. Edit summaries and selection/visit lines
  remain in edit or observation. The observation heap figures come from
  the untimed check. Blank cells indicate an inapplicable or unavailable
  counter. Only the candidate exposes the reported traversal witnesses.
* [Linux link probes](cost.cpp) count linked Program calls and explicit
  engine uploads/readbacks. They cannot see library-internal transfers,
  internal fences or individual CUDA task launches. Pool reservation,
  cumulative pool requests, runtime requests, SNode root extents and
  list backing overlap. Never add these counters. Pool peaks are maxima
  at synchronized samples after observation at start, edits and end.
  CPU root extent comes from the fork. CUDA reports zero for this query.
  RSS is the process high-water mark through each sample, including JIT
  and test storage. Device values are 250 ms **whole-device** samples.
  Other allocations contribute and short peaks can be missed. No
  process-specific GPU peak is claimed.

## Reproduce

Local Linux under WSL, i7-12700F, GeForce RTX 3060 12 GiB, driver 617.14,
Clang and LLVM 15, Release with FP contraction off for the comparison.
Use the [ordinary and contact controls](README.md#reproduction) and
[live and geometry controls](LIVE.md#reproduce) first. Use separate CPU
and CUDA build directories and corresponding Taichi builds. The optional
Linux cost target uses the Itanium C++ ABI and linker wrapping. It is
excluded from the default build. Use absolute paths in the following
Bash commands.

```bash
comparison="$PWD/engine/tests/snode_comparison"
cmake -S "$GEOMETRY_SOURCE/engine" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/lib/llvm-15/bin/clang++ \
  -DENGINE_LLVM_CONFIG=/usr/lib/llvm-15/bin/llvm-config \
  -DENGINE_TAICHI_ROOT="$TAICHI" -DENGINE_TAICHI_BUILD="$TAICHI_BUILD" \
  -DENGINE_TAICHI_RUNTIME_SOURCE="$TAICHI/taichi/runtime/llvm/runtime_module" \
  -DENGINE_TAICHI_CUDA="$CUDA" -DHCP_WITH_CUDA_QUALIFICATION=OFF \
  -DHCP_WITH_WARM_INTEGRATION=ON -DHCP_WITH_VIEWPORT=ON \
  -DCMAKE_PROJECT_INCLUDE="$comparison/geometry-reference.cmake"
cmake --build "$BUILD" --target snode_cost retained_centroid_targets_test
source "$BUILD/engine-env.sh"

# CUDA=OFF and the CPU build
"$BUILD/retained_centroid_targets_test"
"$BUILD/snode_cost" 2 sparse bulk selective prepared 0
# CUDA=ON and the CUDA build, with the driver on the library path
"$BUILD/retained_centroid_targets_test" --cuda
"$BUILD/snode_cost" 2 sparse cuda selective prepared 0
```

For `warm` and `restore` use a dedicated Warm test database with the schema
and structural and composed migrations applied. Keep its connection and
seed context local. In a private working directory with the CPU build,
run the following once. Reuse that context and checkpoint on both builds.

```bash
cmake --build "$BUILD" --target warm_active_integration viewport_live_study
fixture=$("$BUILD/warm_active_integration" --seed-composed-cover)
export HCP_RETAINED_WARM_CONTEXT="${fixture%%$'\n'*}"
operator=("$BUILD/viewport/viewport_live_study" --retained --paused --threads 2 --direct --dt 0.000001)
printf '%s\n' open 'tick 1' 'expand 7 0 1' 'expand 7 . 0' 'expand 7 0 1' \
  'refold 7' 'tick 1' 'save cover.v5' quit | "${operator[@]}" > events
printf '%s\n' 'tick 1' quit | "${operator[@]}" --load cover.v5 > restored
export HCP_COMPARISON_V5="$PWD/cover.v5"
```

Use one row per `name,path,workers,mode,trial` from the results. For
example, set `path=bulk` or `direct` on CPU and `path=cuda` for CUDA bulk.
The executable requires the requested device. The CPU worker setting on
CUDA describes the host runtime. No CPU fallback ran. The GPU rows cover
each workload with the recorded mode and workers, including both sleep
modes. They do not cover the entire CPU cross product.

```bash
set -e
name=hidden
workers=1
path=bulk
mode=selective
for side in check tree prepared
do
  "$BUILD/snode_cost" "$workers" "$name" "$path" "$mode" "$side" 12 \
    > "$name-$path-$workers-$mode-$side.txt"
done
```

Require `matched frames=` before timing. Repeat the two timed invocations
twice more for `sleep bulk 1` in each mode. For each CUDA timing sample
`nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits --loop-ms=250`
for the life of the process. [Inputs](live.cpp) use FP32 poses, exact shares
and dt 0.000001. Within a check the two owners share the exact pins.
Separate timing processes rebuild synthetic fixtures, so generated
fixture UUIDs can differ. The acquired publication stays pinned across
processes. The runs were collected incrementally as the optional packed,
sparse and restore controls were added. The CPU and CUDA series include
earlier builds of the same unpacked workload. No timing is a CI threshold.
