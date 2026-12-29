# Phase 4 · Compiling the structural addresses

This page records the #605 baseline. See [invariant work](INVARIANTS.md)
for compile-time divisors, edit-time field mass and periodic addresses.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7958730692) ·
[#604 control](LINKED.md) · [Experiment at #605](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c75794d919f888de47e1c56d0be2ebbcc5d44b7d/engine/tests/snode_comparison/composition.inc) ·
[Builds](compiled-builds.csv) · [Stages](compiled-stages.csv) ·
[Source loads](compiled-sources.txt)

**The 65-child walk now has 34 fixed motion sites and 24 contributor
sites.** They execute 452 responses and 332 contributions per copy.
The 320 inherited responses still read the same 19 physical rows in four
older trees. The parent owns 132 rows. No timed step searches for an
owner, scans insertion ranks or follows body links. Each live occurrence
still does its own arithmetic.

## What is resolved when

1. The comparison keeps [#604's live supply](COMPOSITION.md#what-changed-in-flight)
   and Warm binding. During the one-time difference a definition records
   its inserted ranks and how its body paths correspond to prior pins.
   `resolve_site` follows these **host** links during construction.
   It returns the original schema and physical index. The resulting
   vector lives only through generation. It is never uploaded. The
   separate expected sequence is built by inheriting the earlier
   ordinal subsequences during the difference.
2. `Plan::schedule` groups independent bodies at the same depth by
   width and ordered (tree, role, field) sequence. The walk emits one
   loop per group. `Walk::offset` turns the positions, parent offsets,
   child starts and physical rows into constants or affine expressions
   of the loop counter. Irregular offsets use selects between literal
   expressions. These selects never choose an owner, role or field.
   `pieces` counts extra affine pieces at emission, including diagnostic
   addressing. The backend can simplify them.
3. `Walk::edges` emits a direct load of a particular tree's unsigned
   64-bit weight leaf. Consecutive rows with the same role, tree and
   field across a group share one site. The role selects code during
   generation. Packet coordinates are literals. Only source sites emit
   field atomics, immediately after the body's trial position becomes
   available. The previous centres stay readable until the finish.
   Grouping can change the order of independent additions. Per-body
   response order, child order within means and parent-before-child
   motion are preserved.
4. For local means the organizer's own row zero supplies total mass.
   Each child's local response to that organizer carries its full mass
   under this exposure. The generator verifies the share and common
   owner, then emits fixed ranges of those rows in child order. An
   intervening insertion splits the range. All nine anchored sums use
   the same share. Only after computing the means and relative changes
   does the worker commit poses.
5. The host selects live intervals. Each worker reads the current lane
   and base once from the native membership and address arrays. Edits
   can change either between launches. The trial, accepted and previous
   motion state, shared centres and accumulation stay dynamic. The only
   immutable relationship data used in timed arithmetic are the exact
   shares loaded from the defining trees. Their stored role and field
   columns are verified on installation. Each new definition compiles
   its own access code. It reuses original leaves and never invokes
   another definition's traversal.

## Evidence from the native reads

On CPU 1, CPU 2 and RTX 3060 the complete motion, extra and use lines
matched [#604's trace](linked-trace.txt) byte for byte. Trace order is
logical body/response order, independent of group scheduling. The new
[source trace](compiled-sources.txt) gives logical index / tree / row /
exact share at the contributor load. Examples use zero-based indices.

* In tree 7, logical 67 loads tree 5 row 0 with share 8. The first
  E's response to its new parent at logical 72 reads tree 7 row 67.
  It is local and absent from the source trace. Logical 99 reads tree
  5 row 0 again for the next E. The nine ordinals 0, 8, 16, 24, 32,
  40, 48, 56 and 64 each matched the earlier 21 native tokens. Those
  189 responses include 108 E, 36 A, 27 B and 18 C reads. Of 332
  contributor loads for the complete parent, 266 are inherited.
* In tree 6 all four E uses still matched 21. In addition to the
  parent link, each acquired two G contributions from its A positions.
  The first two appear at logical 103 and 111 as tree 6 rows 42 and
  43, each of weight 2. The other three pairs occupy rows 44–49.
  The original E still credited G twice with mass 4. Across the four
  successive populations the G visit/mass pairs were 4/8, 8/16,
  124/248 and 6,724/13,568. F finished at 8,992/20,282. The deeper
  mixture also matched 164, 21 and 164 for its three nested uses.
* During two checked advances after each edit, one copy per active
  definition writes the actual row token and raw loaded share at both
  types of load site. The checker requires sentinel pairs in every
  nonparticipant's contribution slot. It compares each inherited
  subsequence against that child's measured standalone trace.
  The [expanded numerical observer](COMPOSITION.md#definition-occurrence-and-execution)
  checks **every** copy, including independent ordinal state, carry,
  single publication, means, history, packet counts, mass and moments.
  It shares the Warm binder. It does not consume the generated schedule.

An early test incorrectly enabled contribution tracing at initialization
when the kernel argument held edit staging. The extended CPU control
exposed an out-of-bounds write with a membership failure and a crash.
Those results are excluded. A dedicated checked-advance mode now owns
trace writes. Initialization only enables source counters. All reported
runs used the corrected mode, including the smaller 256-lane buffer
that exposed the failure.

## Retained storage and live limits

Each immutable tree now has one dense domain with role, packet and
unsigned share, **16 bytes per new relationship**. There are no native
per-position bindings, source indices or inherited execution copies.
The [common arena](COMPOSITION.md#storage-and-wall-time) still reserves
24 bytes per lane, 72 per body and 40 per field. At one million bodies
the 73,978,880-byte arena dominates either layout.

| Definition | Joined trees excluding self | Logical rows / contributors | New rows | #604 bytes | Compiled variant bytes |
|---|---:|---:|---:|---:|---:|
| E | 3 | 21 / 15 | 12 | 512 | 192 |
| 17 children | 4 | 164 / 121 | 50 | 2,688 | 800 |
| 65 children | 4 | 452 / 332 | 132 | 7,512 | 2,112 |
| Deeper mixture | 5 | 366 / 268 | 12 | 3,352 | 192 |
| Entire seven-tree mix | — | 645 / 476 | 202 | 11,104 | 3,232 |

The installer transfers 24 bytes per new row twice up and once down,
including full readback. For the mixed 65-child parent each transfer
fell from 12,912 to 3,168 bytes. The detached trace costs 32 bytes per
logical response each way during a checked walk. There are no uploads,
readbacks or registrations during the 15 measured advances per stage.

The host keeps 16 binding bytes per exposed position, four rank bytes
per new row and four bytes per direct child to resolve later additions.
The expanded checking recipe adds 32 bytes per body and 16 per logical
response, plus two 8-byte provenance tokens per response. Binding and
emission also use transient path, site and group vectors. Counts exclude
capacity slack, catalog and container overhead, compiler allocations,
temporary serialization and runtime pools. Serialized walks below are
a separate size measure. Tree savings alone cannot establish a reduction
in total resident memory.

The arena costs 36 SNode IDs and each definition five (root, dense node
and three leaves). The original input ends at 67 definitions, using
371 IDs here. Another 133 unary definitions extend it through the
default budget. All inputs are consumed one record at a time **after**
earlier objects have advanced.

| Case | ID / tree budgets | Definitions accepted | IDs / trees used | First refused pin (zero-based) |
|---|---:|---:|---:|---:|
| Default | 1,024 / 512 | 197 | 1,021 / 198 | 197 |
| Raised | 8,192 / 256 | 200 | 1,036 / 201 | None |
| ID limit | 66 / 32 | 6 | 66 / 7 | 6 |
| Tree limit | 8,192 / 6 | 5 | 61 / 6 | 5 |

In the raised run, pin 197 took the count to 1,026 IDs. At pin 199
the same Program advanced 208 occurrences (803 bodies) through 200
walks and one finish. The 204 compilations and registrations include
four common helpers. Original handles 0–3 had launched 3,548 times
each, the newest handle 203 had launched 20 times. After fill, E → B
→ E reuse and stale-ticket refusal these counts reached 3,602 and 74.
Each run verified unchanged native snapshots and no late tree or
compilation on refusal, then advanced the retained roster. Reuse
changes neither cumulative budget. The [#603 bounds](COMPOSITION.md#live-identity-and-exhaustion)
still apply. Trees remain installed for the study.

## Code size and preparation

Numbers below are serialized bytes from Taichi's `CompiledKernelData::dump`
before first registration, including LLVM and metadata. They are not
resident instruction sizes. Sites count emitted direct loads or loops
before backend optimization. The [build CSV](compiled-builds.csv)
also gives measurements on two CPU workers.

| Composition | Body groups | Motion / source sites | Mean ranges | CPU 1 bytes, #604 → current | CUDA bytes, #604 → current |
|---|---:|---:|---:|---:|---:|
| E | 4 | 17 / 12 | 1 | 156,098 → 99,549 | 243,969 → 224,271 |
| 17 children | 8 | 37 / 26 | 7 | 197,027 → 256,904 | 277,176 → 466,779 |
| 65 children | 8 | 34 / 24 | 2 | 182,041 → 218,351 | 277,206 → 426,786 |
| Deeper mixture | 15 | 69 / 48 | 9 | 205,892 → 414,249 | 310,359 → 797,765 |
| Nine E only | 5 | 21 / 14 | 2 | 180,201 → 163,635 | 277,176 → 282,457 |
| 65 E only | 5 | 21 / 14 | 2 | 180,183 → 135,926 | 277,206 → 297,980 |

Nine and 65 E uses grow logical work from 209 to 1,497 responses and
145 to 1,041 contributors. They share the same site counts. Extra
affine pieces grow from 16 to 128. Serialized size depends on backend
optimization. The deeper mixture reads two 17-child constituents, E,
B and A, and needs more distinct patterns despite its smaller arity.

**Sharing control.** Emitting each of the 34 bodies separately in the
17-child case required 147 motion and 104 source sites. CPU 1 used
642,924 serialized bytes and built in 68.85 s. CUDA used 1,526,270
bytes and built in 72.86 s. Grouping the same bodies reduced these to
256,904 / 466,779 bytes and 5.78 / 5.85 s. Both retained the same
800-byte root. This bounded control still coalesces adjacent operands
within a body.

Wall milliseconds for adding the mixed 65-child definition. Bind covers
the host recipe. Resolve includes differencing, site resolution and
grouping. Build includes generating IR and invoking the compiler.
Serialization for measurement is separate. Install includes first-use
registration and verification. Occurrence edits, compaction and
initialization are separate in the [stage CSV](compiled-stages.csv).

| Backend | Bind | Resolve | Tree | #604 build | Build | Install |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 1.017 | 0.045 | 1.140 | 887.56 | 4,774.37 | 138.79 |
| CPU 2 | 1.077 | 0.053 | 1.359 | 890.45 | 4,753.89 | 135.13 |
| RTX 3060 | 1.505 | 0.085 | 2.302 | 801.31 | 4,633.85 | 685.27 |

## Recurring work

The primary matrix overlapped other local checks. To compare tick
costs, I then ran the [large pairs](compiled-paired.csv) serially,
#604 then this change for each backend. Both sides include the same
size measurement. Each timing is the median of three five-tick means
with one synchronization per tick. The full population used 10,240
occurrences, 1,000,180 bodies, 4,431,167 responses, 3,254,983 shared
XYZ reads and eight launches per tick. Build and install are one-time
sums for the seven walks excluding the common helpers.

| Backend | Build ms, #604 → current | Install ms, #604 → current | Full ms/tick, #604 → current |
|---|---:|---:|---:|
| CPU 1 | 3,176 → 10,152 | 316 → 333 | 97.21 → 76.91 |
| CPU 2 | 3,166 → 9,922 | 317 → 316 | 120.01 → 113.62 |
| RTX 3060 | 2,704 → 9,876 | 781 → 772 | 11.11 → 11.90 |

CPU ticks were shorter here. At these rates the added build and
install time would take about 345 full ticks to recover on CPU 1
and 1,056 on CPU 2, ignoring other preparation. **CUDA showed no
amortization benefit** in this sample. After reversal, CUDA measured
10.71 → 12.10 ms at the same counts. The CUDA walks grew from
1,312,510 to 1,403,312 serialized bytes in mix. The work still
includes one worker per entire occurrence and atomic field
accumulation. These samples cannot attribute the difference to one
instruction, occupancy or contention.

Selected primary measurements give the cost of the live population
after each edit, in ms/tick. Composition and copy count vary together.

| Stage | Bodies | Responses | Launches | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|---:|---:|---:|
| repeat, four copies of nine E | 201 | 893 | 7 | 0.23 | 0.21 | 0.36 |
| repeat, add 120 copies of 65 E | 39,321 | 180,533 | 8 | 3.97 | 3.94 | 3.08 |
| deep, add three mixed copies | 381 | 1,811 | 8 | 0.33 | 0.27 | 0.68 |
| high, 67 definitions | 537 | 2,257 | 68 | 2.77 | 2.05 | 5.02 |
| high, 200 definitions | 803 | 3,055 | 201 | 7.99 | 5.00 | 5.27 |

## Reproduce

Start with this comparison source over #604
`ad85b83f1caea6d35ce9ad6c6bd166297eb7ffba`. Use the [separate geometry
builds](VISITS.md#reproduce) at #586
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Release, Clang/LLVM 15,
FP contraction off, absolute build paths and the CUDA driver on the
library path. See [record format](COMPOSITION.md#reproduce).

```bash
set -e
cmake --build "$GEOMETRY_BUILD" --target snode_cost
cmake --build "$GPU_BUILD" --target snode_cost
out=$(mktemp -d)
supply_compositions() {
  echo '2 0 4 0 1 0 2'
  echo '4 1 17 4 1 2 4 0 1 2 4 1 0 2 0 2 0 1 0 4'
  printf '%s -1 65' "$1"
  for ((j=0;j<65;j++)); do printf ' %d' "$((j%8 == 0 ? 4 : j%3))"; done
  printf '\n'
}
supply_compositions 120 > "$out/mix"
supply_compositions 9800 > "$out/large"
supply_compositions 2 > "$out/ids"
for ((j=0;j<20;j++)); do
  printf '1 -1 1 0\n1 -1 2 1 2\n1 -1 3 2 0 1\n' >> "$out/ids"
done
head -2 "$out/mix" > "$out/deep"
echo '3 -1 5 5 4 1 5 0' >> "$out/deep"
cp "$out/ids" "$out/long"
for ((j=0;j<133;j++)); do echo '1 -1 1 0' >> "$out/long"; done
head -1 "$out/mix" > "$out/repeat"
for spec in '4 -1 9' '120 -1 65'; do
  printf '%s' "$spec"
  for ((j=0;j<${spec##* };j++)); do printf ' 4'; done
  printf '\n'
done >> "$out/repeat"
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  workers=${config: -1}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    run_comparison() { "$dir/snode_cost" "$workers" traversal "$backend" "$@"; }
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=256 \
      run_comparison compose 256 2048 256 < "$out/long" > "$out/$config-high.txt"
    run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-mix.txt"
    run_comparison compose 10240 1024000 128 < "$out/large" > "$out/$config-large.txt"
    run_comparison compose 1024 65536 128 < "$out/repeat" > "$out/$config-repeat.txt"
    run_comparison compose 128 4096 128 < "$out/deep" > "$out/$config-deep.txt"
    TI_LLVM_SNODE_CAPACITY=66 TI_LLVM_SNODE_TREE_CAPACITY=32 \
      run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-limited.txt"
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=6 \
      run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-trees.txt"
    run_comparison compose 256 2048 256 < "$out/long" > "$out/$config-ids.txt"
    run_comparison pool
    if [[ $backend == cuda ]]; then "$dir/snode_cost" 2 reuse-cuda; fi
  )
  grep -E '^(trace|use|extra) ' "$out/$config-mix.txt" > "$out/trace"
  grep '^loads ' "$out/$config-mix.txt" > "$out/loads"
  cmp engine/tests/snode_comparison/linked-trace.txt "$out/trace"
  cmp engine/tests/snode_comparison/compiled-sources.txt "$out/loads"
done
```

For the #604 size control, use a detached copy of the comparison at
`ad85b83f`. Immediately before `bool loaded=d->data->get_handle().has_value();`
in `StudyOwner::define` add the following and rebuild the same target.

```cpp
    std::ostringstream encoded;
    require(d->data->dump(encoded)==CompiledKernelData::Err::kNoError && encoded.good(),
            "compiled traversal size");
    std::cout<<"size pin="<<n<<" code_bytes="<<encoded.tellp()<<'\n';
```

Run the mix, repeat and deep commands above, then the large command
for each matched timing. For the separate sharing control, in a copy
of this revision replace the last statement in `Plan::schedule` with
`for (auto &entry:groups) for (int j:entry.second) runs.push_back({{j}});`.
Rebuild and supply only the first two lines of mix using the same mix
budgets on CPU 1 and CUDA. Both comparison variants used the same
generated Ninja compile and link commands with the alternative source,
object and executable paths isolated.

All 24 primary runs passed locally. The CSVs select 42 builds and 84
stages from 1,308 builds and 1,308 stages. `walk_bytes` sums serialized
definition walks, excluding the four helpers. `handles` lists handle
and cumulative launch count by pin. `xyz` counts shared XYZ sources.
Output uses driver precision. Native checks run before printing. Pool
reversal passed on all configurations. The separate CUDA comparison
matched 65 frames in each mode. Taichi offline cache lock warnings
occurred. This is a fully exposed experimental profile only.
