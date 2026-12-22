# Phase 4 · Adding definitions to a running study

This page records the #603 baseline. See [linked compositions](LINKED.md)
for the current driver, capacity settings and comparisons.

[Assignment and restart clarification](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7956754538)
on [#602 at `e22b5b7f`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/e22b5b7f2ed658c57d98ea74a53b8a8d8e57aef4).
[Experiment at #603](https://github.com/Human-Cognome-Project/human-cognome-project/blob/fba09fd86f3f19fcd8876fd191d6b45fcb93f7b7/engine/tests/snode_comparison/composition.inc) · [build events](composition-builds.csv) ·
[stage measurements and launch identities](composition-stages.csv).

**New definitions joined the live calculation on CPU and CUDA.** Each
addition installed one native tree and compiled one new traversal. The
initial four programs were still advancing their original objects after
61 more definitions and refusal of a 66th. No existing traversal was
rebuilt. The limit reached here was the Program's cumulative SNode ID
budget. There were still 55 free occurrence addresses.

This is a fully exposed, all-loaded comparison in one analytical frame.
The cache manager's reconciled supply is represented by synthetic,
revision-pinned Warm v3 tools. Changing analytical frames can still
justify a fresh assembly even with unused capacity. Restart policy,
Analyst choices, peer reconciliation, persistence and production execution
are outside this test.

## What changed in flight

Each run starts with four definitions. A has mass 2 and membership F,
B has mass 3 and memberships F and G, C has mass 1 and membership G.
Two copies of each move alongside a single independent D of mass 5.
After field initialization, two checked advances and 15 timed advances,
the driver reads **one** new construction from standard input. It repeats
that sequence before reading another. Its first input in these runs was
two copies of E = [A, B, A, C] with membership F. The next two had 17
and 65 direct constituents, including four and nine copies of E
respectively. Every constituent is exposed. No residual is required.

The following observations are from `mix` on CPU 1. X is measured at
the edit boundary and again after the first advance. Each backend checks
its own actual FP32 history.

| Stage | Occurrences | Bodies | F source XYZ reads | F mass | F centre X | Original A, X before → after |
|---|---:|---:|---:|---:|---:|---:|
| Start | 7 | 7 | 4 | 10 | −3.100000 | −15 → −7.3 |
| Add two E | 9 | 17 | 12 | 26 | 0.448038 | −1.43885 → 1.56754 |
| Add four 17-part objects | 13 | 153 | 112 | 242 | −0.833399 | −8.36793 → −0.967231 |
| Add 120 65-part objects | 133 | 12,393 | 8,992 | 20,282 | 0.088403 | 7.72216 → 0.098643 |

Each E credits F with 2 + 3 + 2 + 1. The parent reads F contextually.
Overlapping paths credit the same parcel once. G still receives B and C.
At lane 7 the A children at ordinals 0 and 2 occupied separate rows with
X = 6 and 12. Both reached X ≈ 5.40704 on the first advance. Distinct
addresses, seeds and contributions establish their identity even when
positions coincide. D stayed at (−4, 3, 10).

## Definition, occurrence and execution

1. The test supplier resolves earlier revisions, builds ordered parent
   rows and a complete structural selection, and calls `warm::validate`.
   A primary level per depth uses common units. The existing
   [Shape binder](bindings.h) handles definition, ordinal, membership,
   organizer and contextual roles. Binding expands a nested pin once per
   structural path in this recipe. A repeated child retains its ordinal.
   The catalog retains the pin dependencies. New recipes never modify
   an existing definition.
2. The definition tree has three exact-sized dense domains. Breadth-first
   rows hold parent, child range, ordered response range and unsigned
   64-bit mass. A child ordinal is its position in the parent's range.
   Responses hold role, packet coordinate and exact 64-bit share. Finally
   each shared contribution names its body and response row. This last
   index lets the reducer walk only participants, skipping contextual and
   local responses without a filter or successor chain. All copies share
   these immutable rows. The first two launches install and independently
   read back every word using the same compiled traversal.
3. The common tree has independent total budgets for guarded occurrence
   addresses, body rows and shared packets. It stores a dense lane header
   and the [#602](POOL.md) membership intervals. Each live copy takes one
   lane and a contiguous span of exactly its own expanded size. First fit
   plans a whole batch on a copy of the free ranges. Release coalesces
   adjacent holes. The next activation writes its own ID, ordinal poses
   and zero history. Vacant dense cells can retain inaccessible values
   until overwritten. No definition reserves an address partition.
4. After membership edits the host prefixes counts and the native compact
   helper checks each issued lane once, atomically placing live addresses
   into their intervals. On a tick the host dispatches each live definition
   once. One worker traverses an occurrence in parent-before-child order.
   It computes the ordered weighted response, adds the immediate parent's
   published displacement and rounds the completed target once. Ordered
   child means and relative changes are computed before committing any
   pose. Next the worker accumulates its shared contributions and commits
   its own bodies. All walks read the previous centres until the common
   finish publishes the new ones. The only explicit tick synchronization
   follows that finish.

The observer checks every ID and interval, all 18 state values of every
surviving body across each edit, fresh poses and zero scratch. It verifies
each body's raw target, carry, rounded XYZ, local mean and history against
host arithmetic on observed frames. Shared packet checks use native
source counters, exact mass totals and double weighted means with a
bound of (source count + 4) × FP32 epsilon × largest absolute coordinate.
The checks use the host recipe independently of native readback. They
share the Warm binder. There is no second prepared execution of the
new compositions. The previous paired controls still cover selective
wakes, exposure, stale handles, shares and geometry separately.

## Live identity and exhaustion

The [link probes](cost.cpp) count both Program compilation entry points,
tree additions, launches, new launch registrations and transfers. On every
walk the wrapper reports the actual Program and compiled-data object it
launched. The owner compares them in process against the originals and
checks the registered handle. It checks all existing roots through the
Program, compiler inventory and tree count after each installation and
stage. Pointer values stay local. The timed window also requires unchanged
Program compilation time, runtime requested bytes and registration count,
with no engine upload or readback.

| Stage | Trees including arena | SNode IDs | Compile calls / registrations after use | Walk handles and cumulative launches |
|---|---:|---:|---:|---|
| Start | 5 | 96 | 8 / 8 | 0–3 × 20 |
| E | 6 | 111 | 9 / 9 | 0–3 × 38, 8 × 20 |
| 17 children | 7 | 126 | 10 / 10 | 0–3 × 56, 8 × 38, 9 × 20 |
| 65 children | 8 | 141 | 11 / 11 | 0–3 × 74, 8 × 56, 9 × 38, 10 × 20 |
| 65 definitions | 66 | 1,011 | 69 / 69 | 0–3 × 1,118 through 68 × 20 |
| After refused addition, fill and reuse both ways | 66 | 1,011 | 69 / 69 | 0–3 × 1,172 through 68 × 74 |

The four common helpers are edit, compact, observe and finish. All new
walks were unregistered at the end of compilation and acquired their
handles on first use. The build log records each installation and its
two launch transfers. Each active stage then adds 18 launches per walk.
The stage CSV gives every handle/count pair in definition order. The
last two rows above belong to the separate `ids` process. Each process
keeps one Program from first use to shutdown.

* The common tree consumes 36 IDs and each new definition 15 regardless
  of arity. With the stock 1,024-ID and 512-tree budgets, definition 66
  would need 1,026 IDs. The driver refused it before creating a tree or
  compiling. Complete native snapshots matched across refusal, then the
  same study advanced. A separate CPU 1 check with ten packets similarly
  refused the 17-child addition. Freeing occurrences never refunds IDs.
* In `mix`, 891 more copies of the 102-body recipe exceeded the body
  budget even with 891 vacant lanes. After filling those lanes with A,
  one more B failed at the shared limit. Neither refusal issued an ID
  or launched a mutation. At lane and body base 7, E → B → E used IDs
  1099511627784 → 1099511628801 → 1099511628802. The first E ticket
  failed against both replacements. All other copies stayed in place.
* A fragmented free map can refuse a span even with enough total free
  rows. The admission check also rejects serial overflow. The test uses
  prior pins, positive whole contributions, valid Warm totals and one
  common coordinate frame. Local indices and flattened transfers are
  signed 32-bit. Diagnostic indices and counts transported through FP32
  must stay exactly representable. No general large-index qualification
  or backend failure recovery is claimed.

## Storage and wall time

For B expanded bodies, R ordered responses and S shared source rows,
one definition tree takes **32B + 16R + 8S bytes**. These measured
root sizes include alignment. The shared source index saves filtering
receiver-only rows and costs eight bytes per contributing edge once per
definition. The detached host recipe is retained to check the calculation.
The supply catalog retains pins, memberships and ordered parent edges
to resolve further definitions. Expansion can grow quickly with nesting.

| Direct children | B | R | S | Tree bytes | Body state per live copy |
|---:|---:|---:|---:|---:|---:|
| 4 | 5 | 21 | 15 | 616 | 360 |
| 17 | 34 | 164 | 121 | 4,680 | 2,448 |
| 65 | 102 | 452 | 332 | 13,152 | 7,344 |

The common tree takes 24 bytes per budgeted lane, 72 per budgeted body
and 40 per budgeted shared field. The body rows hold accepted and trial
poses, raw target, carry, local mean and change. All types draw from
the same dense body budget. This is a reservation even at light occupancy.
For `large` the measured common payload was 73,978,880 bytes plus 18,768
bytes in the seven definitions. These dense trees have no sparse data
chunks. The runtime list allocation counter (`requested`) read zero.
The wider allocator statistic (`reserved`) does not measure all device
memory. Neither is a substitute for the measured root payload.

* The host holds one 16-byte guard per lane and one range per free span.
  Planning copies that map, scans up to the lane budget once per request
  and searches the ranges for each claim. Edit staging reserves 40 bytes
  per lane natively and sends 40 per changed slot. Prefix and count
  vectors use 4(2D + 1) logical bytes for D definitions. The cursor buffer
  uses 4 × tree capacity bytes. Compaction uploads and downloads 4D
  bytes each way and scans to the highest lane issued.
* Installation uses 8(6B + 3R + 2S) staging bytes. Verification adds a
  second upload of zeros and one readback of the same size. Test snapshots
  reserve 12 bytes per lane, 72 per body and 20 per field natively and
  read all lanes and body rows plus the issued packet prefix. The host
  compares two frames. Container overhead, compiler storage, binding
  temporaries and driver allocations are outside the payload counts.
* For each live copy a tick visits B bodies, R responses, S shared XYZ
  sources and the immediate-child runs for local means. The host checks
  D intervals. There is one walk launch per occupied definition plus
  one finish over the issued packet prefix. No per-occurrence transfer,
  successor walk or scan of capacity per field is needed.

Times below are local milliseconds. For E in `mix`, separate setup
costs were as follows. The build includes the wrapped compiler call.
Installation includes first registration, both transfers to the tree
and verification. Activation, compaction and the initializing pass are
separate from those costs.

| Backend | Bind | Tree | Build | Install and verify | Admit two | Compact | Initialize |
|---|---:|---:|---:|---:|---:|---:|---:|
| CPU 1 | 0.145 | 2.19 | 329.13 | 83.82 | 0.051 | 0.045 | 0.341 |
| CPU 2 | 0.169 | 2.28 | 324.68 | 90.00 | 0.033 | 0.091 | 0.247 |
| RTX 3060 | 0.154 | 2.12 | 232.43 | 267.02 | 0.103 | 0.089 | 0.226 |

Building the four common helpers once took 166.65, 197.44 and 205.13 ms
respectively. Adding 9,800 copies of the 65-child object in `large` took
10.03 / 8.64 / 2.29 ms, plus 0.26 / 0.33 / 0.21 ms for compaction.
Each timing window below is the median of three five-tick means including
one synchronization per tick. Counters are enabled only in the separate
checked advances. Observations stay outside timing. Some measurements
overlapped local checks.

| Run and stage | Definitions | Live copies | Bodies | Responses | Shared XYZ reads | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| mix, E | 5 | 9 | 17 | 57 | 45 | 0.23 | 0.33 | 0.18 |
| mix, 17 children | 6 | 13 | 153 | 713 | 529 | 0.28 | 0.38 | 0.38 |
| mix, 65 children | 7 | 133 | 12,393 | 54,953 | 40,369 | 1.64 | 1.70 | 1.34 |
| mix, full | 7 | 1,024 | 13,284 | 56,735 | 42,151 | 1.70 | 1.78 | 1.47 |
| large, full | 7 | 10,240 | 1,000,180 | 4,431,167 | 3,254,983 | 110.14 | 145.30 | 11.53 |
| ids, last addition | 65 | 73 | 530 | 2,231 | 1,634 | 4.70 | 3.97 | 3.65 |

The [#602 million-body timing](POOL.md#setup-edits-and-ticks) was
71.86 / 152.37 / 19.87 ms with 400,000 copies, 3.2 million responses
and 2.2 million shared XYZ reads. The new run changes the number of
independent workers, composition, pose distribution, layout and launch
schedule together. These samples cannot attribute a speed difference
to complexity or infer GPU saturation. The 65-definition case shows
substantial dispatch cost even for a few hundred bodies. A useful next
comparison would vary copies at fixed composition and then vary depth
at fixed body count. No utilization or frame-rate target is assumed.

## Reproduce

Use the [existing build configuration](VISITS.md#reproduce) with this
comparison source on #602 `e22b5b7f2ed658c57d98ea74a53b8a8d8e57aef4`,
separate #586 `b689eb9f7526761b42d061f950d49244d478551f` geometry
builds, Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Release, Clang/LLVM 15 and contraction off. Use absolute build paths.

Supply whitespace-separated records of copy count, optional membership
tool index (−1 for none, 0 for F, 1 for G), direct length and that many
earlier definition indices. A through D are 0 through 3. Each accepted
record appends one definition. Standard input can remain open between
records. The harness expects a successful addition and room for a final
fill and reversal. Invalid dependencies, malformed input or an unexpected
admission failure fail the test. New definition capacity refusal ends
supply and exercises continued operation on the committed roster.

```bash
set -e
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" --no-tests=error -V -R '^snode_.*_[12]$'
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference snode_cost
ctest --test-dir "$GEOMETRY_BUILD" --no-tests=error -V \
  -R '^snode_(geometry|reuse)_reference_[12]$'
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
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  workers=${config: -1}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    run_comparison() { "$dir/snode_cost" "$workers" traversal "$backend" "$@"; }
    run_comparison pool
    run_comparison compose 1024 65536 128 < "$out/mix"
    run_comparison compose 10240 1024000 128 < "$out/large"
    run_comparison compose 128 2048 256 < "$out/ids"
    if [[ $config == cpu1 ]]; then run_comparison compose 1024 65536 10 < "$out/mix"; fi
    if [[ $backend == cuda ]]; then "$dir/snode_cost" 2 reuse-cuda; fi
  )
done
```

Local checks passed 18/18 ordinary and 4/4 reference comparisons.
The physical RTX 3060 paired 65 frames per mode with two host workers.
The earlier 1,024-lane reversal passed on all three configurations.
The CSVs preserve 237 successful definition builds and 237 stages from
the nine primary runs. `lazy` is first-use registration per definition
in builds and cumulative registrations in stages. `xyz` counts shared
source rows, one XYZ vector per visit. Reported floating values use the
driver's display precision. Exact comparisons run before printing.
Local Taichi offline cache lock warnings were observed.
