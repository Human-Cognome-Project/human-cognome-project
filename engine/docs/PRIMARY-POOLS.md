# Independent primary subtrees on CPU

This is the historical [#672](https://github.com/Human-Cognome-Project/human-cognome-project/pull/672)
comparison. Use that revision for its 64-entry and 512-entry controls.
The [follow-up](PRIMARY-RECYCLING.md) starts directories at 512 and
tests direct index recovery at fixed chunk sizes.

[Investigation #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Counts, sizes, trials and pins](../../tools/linguistics/primary-pools-trace.txt) · [Compiled control](../tests/primary_allocator_test.cpp)

**For one fixed focus I recommend B, the per-pointer allocator hint.**
It cut first-touch and replay pointer data by 96.3% while keeping the
existing addressing and one probe per release. For independent compatible
parents, a shared dense declaration (A) is the simplest way to reuse
capacity with today's fork. These changes can be combined. This branch
is an experiment for review. No live multi-parent path was added.

## What changes

A [pointer activation](../taichi/taichi/runtime/llvm/runtime_module/node_pointer.h)
selects a NodeManager by SNode ID within the runtime. Repeating the same
declaration under an outer parent shares these pools. Each parent still
has its own pointer slots, masks, candidates, published slots and claims.
A separate declaration gets a separate set of eight pools.

- **A** keeps [#671](https://github.com/Human-Cognome-Project/human-cognome-project/tree/7089cbc37035e225ca3f09a92dd8fdabb15d1fcf)
  unchanged. The control adds Axis(2) to each sparse operation and payload
  access, after the active local axes. The local key stays 22 bits of xy
  and 10 of z. Dense parents need no extra lifecycle operations. A sparse
  pointer parent needs explicit activation before its children and retirement
  after the last child of both trees. An actual multi-parent owner would
  also need stable scope IDs and per-scope roster and traversal bookkeeping.
- **B** [passes an existing SNode hint](../taichi/taichi/runtime/llvm/llvm_runtime_executor.cpp)
  to [NodeManager](../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp).
  The [owner](../src/field/composed_kernels.cpp) chooses power-of-two
  chunk lengths. Data, free and recycled lists use the same count within
  a pool. Default pointers and dynamic nodes keep 16,384 subject to the
  original 128 MiB clamp. B needs matching executor and bitcode rebuilds
  and fork maintenance. It needs no new live indices or solver changes.
  With sparse nesting the test also requests one outer block per chunk.

**Simplicity depends on scope.** A dense selector avoids a fork change
and is the simplest multi-parent arrangement. B alone is simpler for the
current live owner since it leaves every kernel's indexing intact. I would
keep 64-entry directories for this sparse study and evaluate 512 for a
churn-heavy owner. The latter costs 1,397,760 more bytes at first touch
and reduced median retirement time by 8.62 ms in the two-parent test.
The 512 control ran only on that allocation workload.

## Address reach and headroom

Every parent can select any of 2³² cells. One linked container covers
each occupied prefix of the indicated length. Each row applies separately
to published and provisional trees. Capacity is per declaration across
all its parents. Counts here are container slots.

| Prefix | Groups per scope | B elements/chunk | B slots with 2¹⁷ chunks | B slots after one full scope |
| ---: | ---: | ---: | ---: | ---: |
| 12 | 4,096 | 64 | 8,388,608 | 8,384,512 |
| 17 | 131,072 | 64 | 8,388,608 | 8,257,536 |
| 22 | 4,194,304 | 64 | 8,388,608 | 4,194,304 |
| 27 | 134,217,728 | 2,048 | 268,435,456 | 134,217,728 |

The [directory limit](../taichi/taichi/program/reservation_request.h)
is 256 pages × 512 chunks. A has 2³¹ nominal slots per level, with
signed 32-bit list sizes limiting it to at most 2³¹−1. Its headroom at
each level is that limit minus linked and unreclaimed slots. For B,
512-entry directories give 2²⁶ slots at each of the first three levels.
A uniform 64 would leave only 2²³ leaf slots. At 1,024 a full scope
would leave zero spare leaf slots. B's floor allows two complete waves
for one scope. Two full scopes would consume all 22- and 27-bit slots
at the floor. A hundred sparse parents can coexist without implying
a hundred full populations. The optional B outer pool has 2¹⁷ slots,
more than the 100 selectors tested.

Recycling is deferred until task GC. The single-focus publisher adds
before removing. Fit can discard and rebuild provisional branches on
up to N passes and reindex once at final focus. With G possible groups
and N roster positions excluding the sentinel, the owner budgets
`max(2G, min(N,G) × (N+1))` provisional slots, doubling the chunk size
as needed up to the old 16,384. The old signed limit still applies above
that bound. For example N=16,384 takes 4,096 per provisional leaf chunk.
The direct allocator test has no fit passes and uses the floor. A future
shared fit would have to budget simultaneous arrivals and outstanding
releases across scopes. Physical memory and signed bank sizes further
limit live populations. No full-space allocation or admission rule was used.

## First touch and sparse replay

Requested bytes on CPU. Each pair links 2,588 published and 1,692
provisional bytes for its first particle. In the control both are live at
once. In the owner their peaks can occur at different times.

| Layout | Fixed root | Pools | Data after first | Data after two | Data after 100 |
| --- | ---: | ---: | ---: | ---: | ---: |
| A separate ×2 | 264,288 | 16 | 70,123,520 | 140,247,040 | — |
| A dense ×100 | 13,214,400 | 8 | 70,123,520 | 70,123,520 | 70,123,520 |
| A sparse ×100 | 1,600 | 9 | 137,781,248 | 137,781,248 | 137,781,248 |
| B separate ×2 | 264,288 | 16 | 2,575,360 | 5,150,720 | — |
| B dense ×100 | 13,214,400 | 8 | 2,575,360 | 2,575,360 | 2,775,040 |
| B sparse ×100 | 1,600 | 9 | 2,707,504 | 2,839,648 | 15,989,440 |

One declaration without a parent takes 132,144 fixed bytes in the
control. Two dense parents take 264,288. Two sparse parents take 32.
The two fixed tops are 2 × 66,048 = 129 KiB per scope, plus a 48-byte
sentinel bank. The live owner also has roster rows. Sparse nesting
moves those 132,144 bytes into an outer block per live scope. The
outer pool costs one extra ambient block even when empty. A allocates
512 outer blocks (67,657,728 bytes) on first use after the 128 MiB
clamp. B grows one block at a time. Only two active out of 100 save
12,948,512 root-plus-data bytes with B sparse versus B dense, before
metadata. At full occupancy the extra pointer table remains.

Each initially touched pool gets one 4,096-byte data directory page.
Free and recycled lists first acquire chunks and pages on retirement.
All runs also requested one separate 4,194,304-byte traversal chunk
and its 4,096-byte page. Roots are logical layout sizes before 4 KiB
rounding. Tables exclude ambient elements (4,280 bytes per inner pair),
manager objects, other banks, pool backing, JIT and process overhead.
This CPU ABI uses 56 bytes per NodeManager and 2,088 per ListManager,
three lists per pointer plus traversal lists for non-place nodes.
Requested bytes do not measure RSS. Releasing a branch retains its
chunks for reuse.

| Actual single-focus runs | Pointer data | Free | Recycled | Pointer pages | Peak linked P / T |
| --- | ---: | ---: | ---: | ---: | ---: |
| #671 replay | 70,123,520 | 524,288 | 524,288 | 98,304 | 63,068 / 18,620 |
| B replay | 2,575,360 | 17,920 | 17,920 | 98,304 | 63,068 / 18,620 |
| #671 child | 70,123,520 | 524,288 | 524,288 | 98,304 | 12,940 / 5,076 |
| B child | 2,575,360 | 17,920 | 17,920 | 98,304 | 12,940 / 5,076 |

Six 520-byte directory pools and leaves of 1,028 and 132 bytes
give B's `6 × 520 × 64 + (1028 + 132) × 2048` first request total.
Both builds needed eight data chunks and one probe per release
(318 replay, 136 child). The [sparse replay](../../tools/linguistics/FULL-PRIMARY.md#replay)
matched across 19 frames, 68 motion visits, 232 observation visits,
961 full-span tests and 184 blocked attempts including 41 blocked
only provisionally. Ordered shares, claims, relationships and positions
matched. The 18-frame child control retained its reference digest.
Warm snapshots stayed equal and all leases returned. Median whole
untraced operator time including startup, compilation and output was
5.04 s on #671 and 4.91 s on B (three runs each). The spread precludes
a speed claim. The live replay used a single selected frame throughout.

## Churn and isolation

The compiled control writes identical local cells in both parents with
different slot, claim and candidate values. The four boundaries are
`0`, `0x7fffffff`, `0x80000000` and `0xffffffff`. It checks every mask
word and payload including occupied zero and absent zero in separate
read kernels. The first parent holds 16,384 distinct leaf groups per
tree while the second keeps a live value at zero. After the first retires,
the second adds 16,384 groups. Native data-list lengths increased by
16,384 per leaf pool for separate declarations and **zero** for shared
ones. This proves capacity reuse even when a partially filled chunk
already exists. After final release every tested address read empty.

At the two-parent peak, per tree the linked counts were
4,097 / 16,385 / 16,385 / 16,385, or **57,348,280 bytes** across both
trees excluding fixed tops. The single control retired and refilled
16,385 groups in its own pools, peaking at 57,345,160 bytes.
The 100-parent run linked 428,000 inner bytes. A sparse outer block
adds 132,144 linked bytes per active parent.

| Two parents after both releases | Data (chunks) | Free | Recycled | Pointer pages | Search probes / max |
| --- | ---: | ---: | ---: | ---: | ---: |
| A separate | 159,252,480 (18) | 1,179,648 | 1,179,648 | 196,608 | 212,996 / 2 |
| A dense | 123,207,680 (14) | 917,504 | 655,360 | 98,304 | 213,006 / 2 |
| A sparse | 190,865,408 (15) | 919,552 | 657,408 | 110,592 | 213,008 / 2 |
| B separate | 117,063,680 (2,338) | 868,352 | 868,352 | 196,608 | 17,670,162 / 256 |
| B dense | 59,919,360 (1,176) | 443,904 | 442,368 | 98,304 | 17,672,482 / 257 |
| B sparse | 60,183,648 (1,178) | 443,912 | 442,372 | 110,592 | 17,672,485 / 257 |
| 512 dense | 61,317,120 (168) | 454,656 | 442,368 | 98,304 | 2,531,650 / 33 |

`ptr2index` scans from chunk zero. The diagnostic logs the matched
chunk index and counts index + 1 probes for each of 212,994 releases
(plus two outer releases with sparse nesting). The theoretical last
chunk takes 131,072 probes. B's additional chunks also increase
directory traffic. At 100 active parents with one particle each, B
dense took 1,016 probes for 800 releases. B sparse took 6,066 for 900,
including 5,050 for the outer pool alone.

Untraced medians for three fresh processes per case. Each timed region
covers a kernel launch and synchronization after empty launches, excluding
compilation, reservation queries and verification. The first column
measures a single cell in both trees. The later columns measure batches.
The single case grows by 16,384 and refills all 16,385. Two-parent cases
grow by 16,383, retire 16,384, refill 16,384 and release 16,385.

| Layout | First µs | Grow ms | Retire ms | Refill ms | Release ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| A single | 132 | 19.03 | 11.32 | 5.41 | 9.11 |
| A separate | 125 | 21.12 | 9.07 | 19.63 | 8.86 |
| A dense | 136 | 20.16 | 9.77 | 4.97 | 10.68 |
| A sparse | 124 | 20.58 | 10.61 | 5.49 | 10.80 |
| B single | 113 | 20.26 | 20.13 | 5.06 | 16.87 |
| B separate | 160 | 20.63 | 21.70 | 20.38 | 19.61 |
| B dense | 147 | 22.69 | 20.95 | 5.45 | 16.63 |
| B sparse | 152 | 22.94 | 20.65 | 5.37 | 18.30 |
| 512 dense | 136 | 19.45 | 12.33 | 4.64 | 11.68 |

## Reproduction

Use two matched Release CPU builds with Clang and LLVM 15.0.7.
For A, apply just the test source and its CMake target to #671.
For B, rebuild the fork and restage matching bitcode before linking.
The measurement used the same control object with #671's field library,
executor built from the pinned source and original bitcode for A.
The [source and result ledger](../../tools/linguistics/primary-pools-trace.txt)
includes both fork trees and runtime digests.

```bash
set -eu
ninja -C "$fork" taichi_core_static
cmake -S engine -B "$build"
ninja -C "$build" primary_allocator_test composed_primary_test viewport_live_study
source "$build/engine-env.sh"
ctest --test-dir "$build" -R '^(primary_allocator_.*|composed_primary_test)$' --output-on-failure
t="$PWD/tools/linguistics"  # use this comparison's diagnostic tools on both builds
out=$(mktemp -d)
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" "$out/audit" 1
probe() {
  for trial in 1 2 3; do "$build/primary_allocator_test" "$@"; done
  TI_LIB_DIR="$out/audit" "$build/primary_allocator_test" "$@" > "$out/control.log"
  node "$t/check-primary-lists.mjs" "$out/control.log"
}
probe separate 1
probe separate 2
for layout in dense sparse; do
  probe "$layout" 2
  probe "$layout" 100
done
# B only
probe dense 2 512
```

For the isolated covered seed, use the [operator setup](../../tools/linguistics/MASK-PLACEMENT.md#replay)
and [full-space checks](../../tools/linguistics/FULL-PRIMARY.md#replay)
in fresh private run directories. Use the same checker revision for both.
Time the ordinary command separately from the LLVM diagnostic copy.

```bash
export HCP_COMPOSED_PRIMARY=0
unset HCP_COMPOSED_TRACE_MASK
/usr/bin/time -f '%e %U %S' "$build/$binary" --retained --paused --threads 2 \
  --direct --dt 0.000001 --commands live >live.jsonl
```

The trace identifies lists by element width for this layout and distinguishes
free from recycled requests by serial CPU GC. It checks the control's
independent request totals and matches search counts to unlinks. Keep
raw traces and operator data private. No GPU, focus switching, complex
objects or simultaneous live solves were tested.
