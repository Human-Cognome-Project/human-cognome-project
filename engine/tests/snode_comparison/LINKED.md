# Phase 4 · Reusing constituent trees in live compositions

This is the #604 baseline. [Compiled accesses](COMPILED.md) describes
the current driver and its smaller per-definition ID requirement.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7957764223) ·
[#603 control](COMPOSITION.md) · [native code at #604](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad85b83f1caea6d35ce9ad6c6bd166297eb7ffba/engine/tests/snode_comparison/composition.inc) ·
[trace](linked-trace.txt) · [builds](linked-builds.csv) · [stages](linked-stages.csv)

**The 65-child parent reads 320 of its 452 responses from earlier
trees.** It installs 132 new ones. Its nine copies of E account for
189 of the inherited reads. Each copy has its own body addresses, pose,
parent displacement, local centre and history. With all seven definitions
active, immutable tree payload fell from 18,768 to 11,104 bytes. The
tradeoffs are more SNode IDs, more expensive compilation and additional
per-body and per-response indexing.

This is the fully exposed, all-loaded Warm v3 comparison on one coordinate
frame. It retains [#603's supply and edit protocol](COMPOSITION.md#what-changed-in-flight).
No production path, default budget or restart policy changes here.

## Which tree supplied the operand?

The [native trace](linked-trace.txt) is identical on CPU 1, CPU 2 and
RTX 3060. In `reads`, a pair means tree/count. In `tokens`, it means
tree/physical row, in logical response order. Trees 1–4 hold A–D, tree 5
holds E = [A, B, A, C], tree 6 has 17 children and tree 7 has 65.
Tree 0 holds the common arena.

| Tree | Reads from A | B | C | E itself | New in this parent | Total |
|---|---:|---:|---:|---:|---:|---:|
| E | 4 | 3 | 2 | 12 | — | 21 |
| 17 children | 26 | 24 | 16 | 48 | 50 | 164 |
| 65 children | 74 | 84 | 54 | 108 | 132 | 452 |

An audited advance writes the owning tree and actual index at the same
load site that takes the role, field and share. One occurrence per active
definition writes into its own sentinel-filled array. The host checks
every token, then walks each direct ordinal's subsequence with its own
cursor, skipping only new parent reads. Each sequence must match that
constituent's earlier **measured** standalone sequence to the end.
The log prints the first successful trace per tree. Both checked ticks
repeat the test at each edit, including when all three compositions run
together. All occurrences undergo the independent numerical checks.

* In tree 7 the `use` records at ordinals 0, 8, 16, 24, 32, 40, 48,
  56 and 64 each matched all 21 of E's tokens. Together they read
  108 from tree 5, 36 from tree 1, 27 from tree 2 and 18 from tree 3.
  Each E acquired one local response to its new parent, weight 8.
* In tree 6 ordinals 0, 3, 7 and 16 each matched 21 and added the
  same parent response plus two weight-2 sources for G (field 3).
  For example the first E occupies body 1 and its A positions are
  bodies 18 and 20. B and C already credit G. These insertions stay
  in tree 6. The two A positions in standalone E start at X = 6 and
  12 on lane 7. Their shared immutable description permits independent
  motion even when targets coincide.

| Live mix after edit | F visits | F mass | G visits | G mass |
|---|---:|---:|---:|---:|
| Original seven | 4 | 10 | 4 | 8 |
| Add two E | 12 | 26 | 8 | 16 |
| Add four 17-child objects | 112 | 242 | 124 | 248 |
| Add 120 65-child objects | 8,992 | 20,282 | 6,724 | 13,568 |
| Replace one standalone E with B | 9,880 | 22,059 | 6,723 | 13,567 |
| Restore E | 9,883 | 22,064 | 6,724 | 13,568 |

The last two edits follow a fill with 891 A. G gains 29 visits and 58
mass per 17-child object and 55 visits and 111 mass per 65-child object.
E still contributes two visits and mass 4 to G on its own. The overlap
at F credits one parcel once. The observer recomputes every field's
count, mass and moment and every body's raw motion, parent carry, final
one-bit publication, centre and change with [the existing checks](COMPOSITION.md#definition-occurrence-and-execution).

## What is shared and what still grows

1. The host constructs the exposed selection, validates Warm and resolves
   the same Shape roles as #603. Within each direct ordinal, breadth-first
   order preserves the child's original body order. For each body the
   installer matches the prior ordered (role, field, exact share) sequence
   as a subsequence. It rejects lost or reordered operands. Each unmatched
   operand becomes an insertion at its final rank. A new root owns all its
   responses. The child trees stay untouched.
2. Each exposed position binds to its immediate constituent tree and body.
   Parent, child offset and logical response range allow one forward pass
   over independent occurrence state. Adjacent child offsets give the
   width, with the last body always a leaf. The first root response gives
   that definition's whole mass for the local means. Bindings also delimit
   insertions and source indices for that body. This array still expands
   with every path to locate distinct poses, carry and layer-specific
   additions in the flat occurrence span.
3. Taichi global pointers address fixed SNode leaves. The new compiled
   walk emits a case per distinct reachable tree, newest first. Each
   matched link leads to an older tree. To resolve one response the walk
   checks insertion ranks at each visited position, subtracting preceding
   insertions before descending. A matching addition or the original root
   supplies the operand. More distinct dependencies mean more generated
   cases and comparisons. Deeper nesting adds link reads and rank scans.
   Copies repeat the arithmetic but share that walk. A new parent compiles
   its own access code and directly reads existing data. It neither calls
   nor recompiles the child's standalone walk.
4. One worker traverses an occurrence. It finishes ordered motion and
   local means before committing poses. During commit it follows each
   body's links, traversing only the native source ranges at each layer.
   Empty ranges still cost a bounds check. Only contributing edges read
   trial XYZ and enter field atomics. There is no per-field body scan,
   receiver filtering or successor list. Native accumulation order can
   change FP32 centres. The finish publishes after every occupied walk.

## Storage and admission costs

For B exposed positions, O new responses and S new contributors, the
measured root takes **40B + 24O + 4S bytes**, rounded up to eight.
The ten 32-bit binding columns cost 16 bytes for topology and logical
ranges, 8 for the constituent address and 16 for the two local ranges.
A response stores rank, role, packet coordinate and an unsigned 64-bit
share, including alignment. A source stores one response index.

| Composition | B | Logical responses / sources | O / S | Binding bytes | #603 root | Linked root | Mutable body bytes per copy |
|---|---:|---:|---:|---:|---:|---:|---:|
| E | 5 | 21 / 15 | 12 / 6 | 200 | 616 | 512 | 360 |
| 17 children | 34 | 164 / 121 | 50 / 31 | 1,360 | 4,680 | 2,688 | 2,448 |
| 65 children | 102 | 452 / 332 | 132 / 66 | 4,080 | 13,152 | 7,512 | 7,344 |
| Deeper mixture | 76 | 366 / 268 | 12 / 6 | 3,040 | — | 3,352 | 5,472 |

The separate deeper input supplied [17-child, E, B, 17-child, A].
Both 17-child references matched 164 tokens and the direct E matched
21. Five distinct earlier trees entered this walk. Even with just 12
additions, body bindings account for 3,040 bytes. The four leaves
together grew from 320 to 392 bytes. Reuse helps most when inherited
relationships outweigh routing.

* The [shared arena and edit staging](COMPOSITION.md#storage-and-wall-time)
  are unchanged. The arena reserves 24 bytes per lane, 72 per body
  (18 FP32 quantities) and 40 per shared field. Both million-body runs
  used 73,978,880 arena bytes. Immutable savings are small against this
  reservation. Root sizes exclude allocator pools, compiled code,
  snapshots and driver memory.
* The test retains an expanded host recipe for further comparisons and
  verification. On this ABI that is 32 bytes per body and 16 per logical
  response plus two 8-byte provenance tokens per response and 4 bytes
  per direct pin. The supply catalog, schemas, Warm binding temporaries,
  construction vectors and container overhead are additional. The walk
  receives only the new tree's columns during installation. Staging takes
  8(10B + 4O + S) bytes, uploaded twice and read back once. For tree 7
  in `mix` that is 12,912 bytes each way per transfer against 21,056
  in #603.
* Each audited walk additionally transfers 8 bytes per logical response
  in each direction and synchronizes for readback. Timed ticks disable
  tracing and counters. They perform no host transfers, compilation or
  registrations, with one synchronization after the common finish.

## Separate startup limits and live reuse

`compose` enables the fork's existing instance environment reader before
Program creation. The driver prints both effective limits. The arena uses
36 IDs. Each definition uses 19 (one root, three dense nodes, 15 leaves),
up from 15. A tree slot is a separate resource.

| Run | ID budget | Tree budget | Definitions installed | IDs used | Trees used | First refused definition (one-based) |
|---|---:|---:|---:|---:|---:|---:|
| #603 default | 1,024 | 512 | 65 | 1,011 | 66 | 66 |
| ids | 1,024 | 512 | 52 | 1,024 | 53 | 53 |
| high | 8,192 | 128 | 67 | 1,309 | 68 | All supplied definitions accepted |
| limited | 160 | 32 | 6 | 150 | 7 | 7 |
| trees | 8,192 | 6 | 5 | 131 | 6 | 6 |

All three configurations matched. The two long runs received the same
67-definition input. Pins are zero-based. In `high`, pin 52 took the
total to 1,043 IDs. Pins 65 and 66 reached 1,290 and 1,309. At pin 66
the 75 live objects used 537 bodies. There were 71 compiler calls and
registrations including four shared helpers. The initial handles 0–3
had each launched 1,154 times and the new handle 70 had launched 20
times. After filling, recycling and reversing, those counts reached
1,208 and 74. Each tick still launched 67 walks and one finish.

Refusals preceded tree installation and compilation. Native snapshots
and identities survived. In `ids`, the 60 live objects advanced after
refusal with 68 more A occupying the free addresses. The first four
handles went from 884 to 938 launches each through the three final
edits. Each run tested full-lane refusal, E → B → E reuse at lane and
body base 7 and rejection of the stale ticket. In `mix`, 891 more
65-child objects also failed the separate body budget. Occurrence
retirement never refunds a definition ID. Installed trees remain alive
for the study. The [original input bounds](COMPOSITION.md#live-identity-and-exhaustion)
still apply, including signed local indices and exact diagnostic counts.

## Local timing

Wall milliseconds for the 65-child installation in `mix`. Binding includes
host expansion. Routing covers differencing and dependency collection.
Build includes compiler time. Install includes registration and readback.
Edit, index and initialization are separate in the stage CSV.

| Backend | Bind | Route | Tree | #603 build | Linked build | Linked install |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 0.935 | 0.224 | 2.089 | 332.10 | 887.56 | 71.18 |
| CPU 2 | 0.918 | 0.036 | 1.955 | 332.00 | 890.45 | 75.19 |
| RTX 3060 | 0.860 | 0.016 | 1.783 | 223.75 | 801.31 | 314.37 |

The deeper walk built in 1,148 / 1,118 / 987 ms. Fixed-leaf dispatch
adds compilation work even when there are few new rows. The table below
gives milliseconds per tick as the median of three five-tick means.
Each paired cell shows **[#603](composition-stages.csv) → linked**.
The 65-definition row compares the same active workload under different
startup capacities. The runs overlapped other local checks, including
CUDA controls during the capacity study. These observations do not
establish a speedup or isolate the cost of indirection.

| Workload | Bodies | Responses | Shared XYZ reads | Launches | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|---:|---:|---:|---:|
| mix pin6 | 12,393 | 54,953 | 40,369 | 8 | 1.64 → 1.54 | 1.70 → 1.43 | 1.34 → 1.51 |
| mix full | 13,284 | 56,735 | 42,151 | 8 | 1.70 → 1.54 | 1.78 → 1.56 | 1.47 → 1.50 |
| large full | 1,000,180 | 4,431,167 | 3,254,983 | 8 | 110.14 → 103.77 | 145.30 → 123.68 | 11.53 → 10.79 |
| 65 definitions | 530 | 2,231 | 1,634 | 66 | 4.70 → 2.45 | 3.97 → 1.64 | 3.65 → 4.62 |
| high pin66 | 537 | 2,257 | 1,653 | 68 | 2.55 | 1.96 | 7.93 |
| deep pin6 | 381 | 1,811 | 1,333 | 8 | 0.32 | 0.27 | 1.04 |

## Reproduce

Start with this comparison source over #603
`fba09fd86f3f19fcd8876fd191d6b45fcb93f7b7`. Use the [separate geometry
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
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  workers=${config: -1}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    run_comparison() { "$dir/snode_cost" "$workers" traversal "$backend" "$@"; }
    run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-mix"
    run_comparison compose 10240 1024000 128 < "$out/large"
    run_comparison compose 128 2048 256 < "$out/ids"
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=128 \
      run_comparison compose 128 2048 256 < "$out/ids"
    TI_LLVM_SNODE_CAPACITY=160 TI_LLVM_SNODE_TREE_CAPACITY=32 \
      run_comparison compose 1024 65536 128 < "$out/mix"
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=6 \
      run_comparison compose 1024 65536 128 < "$out/mix"
    run_comparison compose 128 4096 128 < "$out/deep"
    run_comparison pool
    if [[ $backend == cuda ]]; then "$dir/snode_cost" 2 reuse-cuda; fi
  )
  grep -E '^(trace|use|extra) ' "$out/$config-mix" > "$out/$config-trace"
  cmp engine/tests/snode_comparison/linked-trace.txt "$out/$config-trace"
done
```

All 21 composition runs passed locally. The CSVs select 39 builds and
75 stages from 453 builds and 453 stages. `handles` lists handle/launch
count in pin order. `xyz` counts contributing XYZ reads. Values use
driver print precision. The program checks full values before printing.
The shared pool controls passed on all three configurations. The
separate RTX 3060 paired control matched 65 frames per mode. Local
Taichi offline cache lock warnings occurred.
