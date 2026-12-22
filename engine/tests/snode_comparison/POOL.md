# Phase 4 · A shared occurrence budget

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7955164101)
on [#601 at `425d8ca5`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/425d8ca52d12a1b98b9653075ecc837b264ff91c).
[Measurements](pool.csv) cover 19 stages each for CPU with one and two
workers and a physical RTX 3060 with two host workers. Experimental
comparison only. Production and the Taichi fork are unchanged.

**One address budget worked for these definitions.** At 400,000 live
occurrences either A or B could occupy 383,616 slots in the same tree.
Both reversals reused the same 25 data chunks. The cost is a shared
address list, ownership state and an edit pass over the highest address
ever issued. A lightly occupied surface with frequent edits after a large
peak is the case to watch.

[Live composition](COMPOSITION.md) tests adding previously unknown
definitions after ticks begin and measures the separate SNode ID limit.

## From a claim to a field contribution

* [Layout and Emit](reuse.cpp) give the object definitions a common
  SNode layout. One root pointer domain contains the mutable occurrences.
  Each has a definition index, a 64-bit ID, local state and dense ordinal
  slots for parent and up to two children. Each definition has its own
  packet coordinate and one compiled traversal specialized for its
  children and shared fields. Unit and F each have one shared coordinate.
  The paired owner binds actual pins and exact shares. The
  [scale driver](surface.inc) supplies known compatible recipes directly.
* The paired tests place an entry at its supplied lane. The scale owner
  checks the entire request against remaining capacity and ID space,
  pops vacant addresses before extending the prefix, and uploads addresses
  in batches. The native admission kernel activates each cell and sets
  the ID, definition, cover and initial XYZ. Retirement checks ID, pin
  and address. Native deactivation and GC complete before reuse. The
  host free chain recovers **addresses**. Taichi manages physical data
  records independently. A survivor keeps its address.
* After a changed batch, `Directory::refresh` prefixes the live counts.
  `Emit::compact` checks native activity once per address below the high
  water mark H. Each active cell atomically takes a position within its
  definition's interval and writes its own address there. The host sends
  and verifies one cursor per definition. It supplies no reduction order.
  Exposure changes alone leave these intervals valid.
* Motion, gather and publication each cover the live intervals once.
  A traversal loads the address at the loop index and goes directly to
  its cell. The same program takes runtime bounds for all occupancies.
  Empty intervals skip dispatch. One finish between gather and publication
  completes the packets. Host dispatch checks D definitions per phase and
  synchronizes each launch. There is no list generation, capacity scan,
  membership upload or readback on an unchanged tick. The diagnostic
  observer separately visits capacity C and verifies uniqueness, coverage,
  pin and identity from native state.

The one-worker A IR starts with `argload[9]`, `argload[10]`, a range
between them and an indexed load of `S47place<i32>`. The activity test
is in the compact kernel. Optimized CPU walks use `atomicrmw fadd`.
An address list costs one extra indirect read per iteration per phase.
It replaces #601's fixed definition extents and repeated checks for holes.

## Refusal and redistribution

In `pool`, A has two children and B one. The other 14 pins each keep
one unrelated occurrence. Every edit is followed by field initialization
and one loaded advance. Each snapshot checks the complete cell including
trial pose, carry, offsets, targets, flags and the unused ordinal. Across
edits all 65 observed values of each survivor must match exactly. New
cells must have their own seed poses and zero history. Packet masses and
means are checked against the resulting poses, allowing FP32 reduction
order differences for the moving case.

| A | B | Live / examined | Bodies | Packet visits | XYZ reads | F visits / reads |
|---:|---:|---:|---:|---:|---:|---:|
| 64 | 64 | 142 | 334 | 398 | 718 | 128 / 192 |
| 65 | 64 | 143 | 337 | 401 | 725 | 129 / 194 |
| 946 | 64 | 1,024 | 2,980 | 3,044 | 6,892 | 1,010 / 1,956 |
| 945 | 65 | 1,024 | 2,979 | 3,044 | 6,889 | 1,010 / 1,955 |
| 64 | 946 | 1,024 | 2,098 | 3,044 | 4,246 | 1,010 / 1,074 |
| 946 | 64 | 1,024 | 2,980 | 3,044 | 6,892 | 1,010 / 1,956 |

At full occupancy one more B failed before issuance. The serial, occupancy,
free head and observed IDs, membership, packets and cells stayed intact.
Address 1023 held A 1099511628800 with local X change −0.088479 on CPU
and −0.0884809 on CUDA. After retirement B 1099511628801 took 1023.
The stale A ticket failed. B's history and unused second child were zero.

In each fresh process the driver checked the same tree pointer, tree ID
0, one tree, 51 issued SNode IDs, and the same compiled objects and
launch IDs throughout. At 16 definitions, 21 compiler objects included
walk handles 3 through 18. At two, seven included handles 3 and 4.
Five common programs admit, release, compact, finish and observe.
These identities are local to the run. In the separate paired test
the six common programs include exposure. A and B brought that total
to eight, adding C to nine. CPU walk artifacts compared byte for byte
before and after reuse, 119,180 bytes for A and 103,488 for B.

## What gets counted

On an instrumented gather, native atomics count interval entries **before**
the dirty test, packet visits inside it and each XYZ source read. Clean
uniform controls still enter every live slot and each packet counter
delta must be zero. Loaded shared packet counts exclude the local mean.
For N open occurrences with K children and P parents with children,
there are N + K bodies, N + 2P packet visits and N + 3K XYZ reads.
Unit and F each get P visits and K reads. The CSV also gives logical
response connections derived from the recipes, N + P + 4K. Each body
reads its definition, each open parent has one local self row and each
child also has unit, F and local rows. No connection array is materialized.

At 200,000 of each definition this gives 1,000,000 bodies, 3,200,000
responses and 2,200,000 XYZ reads. Shifting 367,232 slots from A to B
takes bodies from 1,183,616 to 816,384 and reads from 2,750,848 to
1,649,152. Both still examine 400,000 slots and visit 1,200,000 packets.
After shrinking the 49,154-slot case to one of each, compaction examined
49,154 addresses once. Each subsequent gather examined two, visited six
packets and read 11 XYZ vectors. Refill consumed all 49,152 vacancies.

The paired checks retain ordinal permutations, refusal, fold and reopen,
selective wakes, exact credit, stale guards and [vector coherence](NATIVE.md).
Seven occurrences now give seven gather iterations and unit/A/B visits
of 7/4/3 with 11/12/6 XYZ reads. In the F fixture, zero, two or four
unrelated C entries leave F at six visits, ten reads and X = 5.

## Retained memory

Stock allocation throughout. Bytes in the table sum root list, branch
lists, data, free and recycled chunks as in [#601](RANGES.md).
The 4,194,304-byte root list remains. Branch lists take zero. A 272-byte
data stride still fits the definition index. Each chunk holds 16,384
records. A free or recycled index chunk takes 65,536 bytes.

| Occupancy | #601 direct backing | Shared backing | Shared data chunks |
|---|---:|---:|---:|
| Two definitions, one each | 13,107,200 | 8,650,752 | 1 |
| 16 definitions, 40 of 1,024 | 75,497,472 | 8,650,752 | 1 |
| Same 16, 1,024 occupied before retirement | — | 8,650,752 | 1 |
| 32,769 A and 16,385 B | 26,476,544 | 22,020,096 | 4 |
| After shrink to two and refill | 26,869,760 | 22,282,240 | 4 |
| 200,000 each | 120,061,952 | 115,605,504 | 25 |
| 383,616 / 16,384 in either direction | outside extents | 115,736,576 | 25 |

Swapping the large populations in batches retained one free and one
recycled chunk. The 49,152 simultaneous vacancies in the smaller test
needed three free chunks and one recycled chunk. Backing followed the
combined peak, including index storage. It did not shrink with occupancy.
Separate branches large enough for both 383,616 peaks would need 767,232
addresses and, after both peaks, 48 data chunks at this granularity.
That last comparison is arithmetic.

Other costs have different lifetimes and accounting.

* Root payload in the measured driver is 20C + 52(D + 2) bytes. This
  includes 16C for pointer and lock, 4C for interval members and 12
  counter bytes per packet. At 400,000 slots this is 8,000,208 bytes
  versus 6,400,160 in #601. The paired layout omits the counters.
* The scale owner reserves 16C host bytes for guard, pin and free link
  (6,400,000 at scale). Counts and prefix offsets use 4(2D + 1) bytes,
  plus 4D native cursor bytes and 4D temporary host bytes to check ends.
  Widths, handles and compiled programs scale with D. Address staging
  takes 4,096 native bytes and a same-sized host batch. The fixture can
  hold 1,024 victim tickets. These sizes exclude container and compiler
  overhead. The paired owner instead keeps up to 12 guarded 32-byte claims.
* Test observation is deliberately expensive. Each native readback buffer
  set and each detached snapshot uses 272C + 52(D + 2) bytes, including
  a dense copy of all slots even when empty. At scale that is 108,800,208
  bytes per set. The fixture can retain three host snapshots at once.
  It also checks a seen bitmap. These copies are outside normal ticks.
* CSV `high` counts data records and `available` counts unused free
  indices. `requested` is the runtime request counter including manager
  overhead. `pool_reserved` includes the wider runtime reservation
  (1,093,189,632 bytes throughout CUDA). These overlap other measures.
  The chunk totals exclude directories, root payload, ambient cells,
  runtime pools, compiler and observation. They are not process RSS.

The dense million-body case saves one data chunk (4,456,448 bytes)
against #601. The extra member array and 6.4 MB host slot
table together exceed that saving before accounting for differences in
host ownership. The advantage here is being able to change the mix.
At low occupancy across many pins, avoiding one chunk per pin dominates.

## Setup, edits and ticks

All times are local milliseconds. Each mode starts a new process.
`tree_ms` measures tree installation and synchronization, `build_ms`
construction of the kernel set. Host allocation, runtime startup and
observer setup are outside those windows. `first_ms` is the first
initializing pass after each edit. First use can include lazy compilation.
For the 400,000-slot tree, install / build / first pass at two live
entries took 3.66 / 1,057 / 82.93 on CPU 1, 3.91 / 1,021 / 79.65 on
CPU 2 and 33.17 / 786 / 733.40 on CUDA. The 16-pin mixed build took
5,820 / 5,753 / 4,467 ms respectively.

The table separates edit / compaction. Edit includes host claims, victim
selection, address upload, activation or removal, GC and synchronization.
Selection scans downward through up to C slots per move for this fixture.
A caller supplying tickets avoids that search. Compaction includes the
host prefix, cursor transfers, one native scan and synchronization. It
costs O(H + D) per changed batch even after a large shrink. A tick has
three passes over N live occurrences and one field finish, plus the
work inside each occurrence. No observation is timed.

| Change | CPU 1 | CPU 2 | CUDA |
|---|---:|---:|---:|
| Two to 400,000 | 56.94 / 6.16 | 59.96 / 6.16 | 29.22 / 0.39 |
| Move 183,616 B to A, first release | 52.13 / 6.63 | 56.29 / 11.93 | 326.35 / 0.65 |
| Move 367,232 A to B | 66.10 / 5.95 | 75.49 / 12.43 | 55.05 / 0.37 |
| Move 367,232 back | 68.33 / 5.88 | 78.36 / 12.18 | 59.51 / 0.36 |

For comparison, #601's 1,024-at-a-time growth took 53.16, 54.32 and
25.80 ms without compaction. It generated contiguous addresses inside
each branch. Its larger CUDA admission batch took 3.36 ms. The present
driver streams 1,024 addresses per launch. First retirement includes
first use of the release program. No isolated GC time is inferred.

Loaded / clean tick times are medians of three five-tick means after
initialization and an instrumented advance. Uniform poses of one
isolate the schedule. Timed launches include synchronization and handle
checks with diagnostic increments disabled. Runtime requested bytes
stayed constant across each timing window. A separate clean tick checks
the cleared evaluation flags and counters. The moving witness has no
steady timing window. Some runs overlapped local checks.

| Case | CPU 1 | CPU 2 | CUDA |
|---|---:|---:|---:|
| #601 direct, 40 of 1,024 | 1.62 / 1.74 | 1.25 / 1.11 | 5.84 / 4.21 |
| Shared, 40 of 1,024 | 1.72 / 1.90 | 1.26 / 1.37 | 6.52 / 4.75 |
| Shared, 1,024 of 1,024 mixed | 1.88 / 1.73 | 1.55 / 1.17 | 5.43 / 5.70 |
| #601 direct, 49,154 full | 8.88 / 1.84 | 19.95 / 1.57 | 3.38 / 1.20 |
| Shared, same mix | 9.17 / 2.04 | 21.00 / 1.12 | 3.19 / 1.09 |
| #601 direct, shrink to two | 0.29 / 0.29 | 0.30 / 0.31 | 0.55 / 0.40 |
| Shared, shrink to two | 0.24 / 0.26 | 0.20 / 0.22 | 0.36 / 0.49 |
| #601 direct, million bodies | 67.78 / 20.03 | 167.16 / 22.82 | 20.98 / 6.76 |
| Shared, million bodies | 71.86 / 21.65 | 152.37 / 17.59 | 19.87 / 6.49 |
| Shared, 383,616 A | 87.72 / 22.06 | 197.99 / 19.24 | 23.86 / 8.23 |
| Shared, 383,616 B | 59.30 / 21.78 | 114.80 / 18.46 | 15.91 / 7.18 |

These samples support sharing capacity. They establish no general tick
speedup. Shared atomic destinations remain a possible source of the
two-worker slowdown. At larger scales measure edit frequency and the
cost of idle space below H before choosing between this rebuild and
incremental membership maintenance. Keep chunk policy separate.

## Bounds and reproduction

* C sizes the pointer domain and dense member list. The scale driver
  rejects over-budget requests and 64-bit serial overflow before mutation.
  Bad pins and stale tickets fail. A batch of 1,024 limits temporary
  storage only. Neither backend failure recovery mid-edit nor simultaneous
  edits are tested.
* D sizes the packet array, program set and cursors. The scale recipes fix
  D at 16 or two. The paired fixture has three definition positions,
  12 lanes and two child slots. Invalid lanes, unsupported covers,
  incompatible pins and excess definitions are refused. The common
  ordinal layout requires a compatible maximum width. Other widths or
  additional packet types would require a different fixture.
* These native coordinate, cursor and counter paths use signed 32-bit
  values. The observer copies membership indices and counters through
  FP32 and uses a flattened array with 32-bit offsets. All measured
  values fit exactly. Larger cases must check those bounds or widen the
  observer before use. The scale driver accepts only the four listed
  shapes. It does not implement general overflow handling for new shapes.

Use the [build configurations](VISITS.md#reproduce) with these comparison
sources on the #601 stack at `425d8ca52d12a1b98b9653075ecc837b264ff91c`,
independent #586 `b689eb9f7526761b42d061f950d49244d478551f`
for both geometry builds and Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. Use Release, Clang/LLVM 15,
contraction off, absolute paths and stock runtime bitcode.

```bash
set -e
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" --no-tests=error -V -R '^snode_.*_[12]$'
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference snode_cost
ctest --test-dir "$GEOMETRY_BUILD" --no-tests=error -V \
  -R '^snode_(geometry|reuse)_reference_[12]$'
cmake --build "$GPU_BUILD" --target snode_cost
(
  source "$GEOMETRY_BUILD/engine-env.sh"
  cd "$(mktemp -d)"
  "$GEOMETRY_BUILD/snode_geometry_reference" 1 reuse-ir
  cmp reuse_walk_A.tic reuse_walk_A_after.tic
  cmp reuse_walk_B.tic reuse_walk_B_after.tic
)
(
  source "$GPU_BUILD/engine-env.sh"
  "$GPU_BUILD/snode_cost" 2 reuse-cuda
)
for mode in pool pool-mixed pool-wide pool-million; do
  for workers in 1 2; do
    TI_LIB_DIR="$GEOMETRY_BUILD/taichi-runtime" \
      "$GEOMETRY_BUILD/snode_cost" "$workers" traversal cpu "$mode"
  done
  TI_LIB_DIR="$GPU_BUILD/taichi-runtime" \
    "$GPU_BUILD/snode_cost" 2 traversal cuda "$mode"
done
```

Local ordinary comparison passed 18/18 and #586 passed 4/4. Each CPU
worker configuration paired 30 ordinary and 65 geometry frames per
mode. CUDA paired 65 geometry frames per mode on RTX 3060. All four
scale runs passed on each configuration. The wide runs were repeated
to include shrink and refill. Taichi emitted local offline cache lock
warnings. The CSV joins the setup, stage and allocator lines by run and
stage. A and B are the first two counts when D is 16. In `pool-mixed`
the light counts repeat 1, 2, 3, 4 and the dense counts are all 64.
