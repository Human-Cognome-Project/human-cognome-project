# Phase 4 · Retained field moments

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7965245817) · [#608 comparison](DELTAS.md) ·
[Field storage and finish](https://github.com/Human-Cognome-Project/human-cognome-project/blob/d11b0cae661564c37d6819d604154cb612d3f74d/engine/tests/snode_comparison/composition.inc) · [Native walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/d11b0cae661564c37d6819d604154cb612d3f74d/engine/tests/snode_comparison/delta_walk.inc) ·
[Checker](https://github.com/Human-Cognome-Project/human-cognome-project/blob/d11b0cae661564c37d6819d604154cb612d3f74d/engine/tests/snode_comparison/delta_study.inc) · [Work](retain-work.csv) · [Traces](retain-trace.txt) ·
[Drift](retain-drift.csv) · [Setup](retain-costs.csv) · [Windows](retain-times.csv)

See the [edit-boundary follow-up](EDITS.md) for the retirement
failure, selective reconstruction and the exact F ledger.

**One motion entry, 15 source reads and nine publications** replaced
the million-body impulse's 3,156,962 reads and 89,122 publications
in #608. This eliminates the gather. The change still reaches
1,000,179 bodies. Delivering their wakes and processing their next
tick are real work.

## What crosses a tick

The `retain` test runs the full #607 walk first and the candidate
second, in independent Programs. The `delta` command still selects
#608. Warm supplies, direct SNode operands, ordinal order, compiled
response totals, local arithmetic and one-bit publication are shared.
All motion, accumulation and field publication use native FP32.
The detached reference uses wider sums.

1. Initial admission adds each new source's **weighted accepted
   position**. The owner maintains the exact credit ledger and only
   writes a changed mass. A surviving occurrence contributes nothing
   at initialization, even when an edit changes one of its fields.
2. During motion a pending body receives every response against the
   previous completed centres. Parent carry uses the parent's rounded
   trial minus its accepted position, once. When the child's own
   rounded trial differs, the same worker reads its source rows and
   sums `w × (trial − position)` by destination. This includes any
   inherited displacement. A hold, a sleeping source and a contextual
   read have no deposit. The worker publishes one triple only when
   at least one component of the combined delta is nonzero.
3. Each contributing occurrence atomically marks the destination and
   adds its vector to a **change** buffer. All definitions finish
   motion before any shared centre changes. Finish applies the net
   buffer once and clears just the scratch. An unchanged field keeps
   its mass, moment and centre. Changed centres alone create shared
   wakes. An edit can also require finish when every added position
   is zero.
4. Each component retains a high and a low word. A TwoSum addition
   recovers the rounding error of adding the buffer to the old high
   word. Combine that error with the old low word and renormalize
   with a second TwoSum. Publish the high word divided by the
   FP32 mass. The low word survives even when publication holds.
   This costs two six-operation sums and one addition per axis
   per finished field. It cannot recover rounding within an
   occurrence or the unordered shared additions. There is no
   periodic rebase or full-source correction pass.

On retirement the owner validates the ticket, runs the same compiled
walk on the **one outgoing address** and synchronizes before freeing
it. It subtracts the weighted accepted positions, skipping a fresh
claim that never entered the moment. The incoming occupant supplies
its own shares on initialization. Removal and addition use the same
scratch until finish. This costs one extra walk and synchronization
per successful retirement, with no outgoing position download.
At zero mass finish clears both retained words. A positive mass
with zero moment remains a valid field.

The [small trace](retain-trace.txt) takes F mass 42 → 37 → 42
on E → B → E replacement. Reusing E for E leaves 42 unchanged
but changes the moment. D exits to an empty field and re-enters.
The checks compare the mass write count on each edit, reject stale
tickets and full-lane admission, and verify held and pre-dispatch
refused advances against committed snapshots before retry. They do
not simulate partial-launch recovery. Edit rows in the work CSV count
incoming reads and vectors during initialization. The separate
outgoing E, B, A and D calls respectively visit 15, 3, 2 and 1
source rows in these controls.

## Which passes remain

| Operation | Native range before body filtering | Why it runs |
|---|---|---|
| Motion | Pending compact indices for this definition | Resolve the completed parent before its descendants and deposit actual motion. |
| Field finish | All defined fields | A late occurrence can change a destination used in the first walk. Close all contributions before testing its centre. |
| Receiver wake | Every copy of a definition if any of its source or contextual fields changed, otherwise zero | Deliver the completed field changes for the following tick, including earlier definitions. |

**Motion discovery.** A bitmasked lane records whether any body needs
work. A sparse struct-for over that mask would still require Taichi
to generate and filter the range lists (see the [native control](NATIVE.md)).
This experiment uses two dense SNode pages of compact member indices
with native atomic append and device-computed range bounds. The
current page enumerates only pending occurrences. Inside one such
occurrence motion tests every body, including sleeping ancestors.
The selected local reductions and the final pose and activity loop
follow #608. If any pending reason survives, append the index to the
other page once. A changed external history input can append a
previously inactive lane directly using its inverse compact rank.

**Finish and wake.** Each pin has its own counters and page bit
indexed within the field allocation. Each definition owns a distinct
field. Finish clears the consumed lengths and flips pages, including
empty pins. A second invocation of the same compiled walk tests the
distinct receiver keys once per definition before entering the
range. Every copy has the same receiver layout. Within that range
test the groups, then mark only the bodies that receive a changed
field. Append an index only if motion left its activity bit off.
No duplicate list entry is needed for two changed fields or a local
wake plus a shared one. The receiver pass cannot be folded into
this motion using the current inputs. Deferring it into next motion
would require preserving and combining pending centre changes
through intervening membership edits. That alternative was not tested.

**Edits and recurring overhead.** A membership edit still compacts
the high lane extent, writes each live member's inverse rank and
rebuilds the pending page while initializing across the full live
interval. No tick compacts the directory. Each ordinary tick the host
tests occupancy twice per definition, launches both phases even
for empty activity, and dispatches finish once. It reads no active
counts, constructs no tick list and issues one explicit synchronization.
The independent observer scans the population outside timing.

### Work and storage

In the large mixed case seven occupied definitions require 8 loaded,
22 #608 or 15 retained Taichi launches. A separate driver trace on
the seven-definition mixed input (1,024 entries, 13,284 bodies)
counted 120, 330 and 225 serial tasks respectively, and the same
numbers of range tasks over 15 quiet ticks. That is 16, 44 and
30 CUDA driver calls per tick. Even an empty range has dispatch
cost. No struct-for list generation or per-tick queue readback
is used. A native append is one atomic index reservation and
one member store. It costs one slot per pending occurrence,
including those already going to run because of local work.

The [work rows](retain-work.csv) retain the #608 arithmetic columns
and describe the candidate only. `motion_entries` and `receiver_entries`
are checked by differencing native counters **before** in-lane
filtering. `occurrence_entries` sums them. `selected` is the subset
entering motion. Each selected entry visits its bodies twice
(evaluation tests and pose commit), with a separate test for each
organizer. `packet_tests` counts destination triples tested for
nonzero publication. `source_tests` counts source rows for each
moved body after the displacement test, or fresh rows at admission.
`key_tests` counts distinct definition-level receiver predicates.
`wake_tests` counts group predicates inside the selected intervals.
`wake_rows` counts group members receiving marks, including those
already active. `contextual` counts bodies with a changed contextual
input and no changed source input. `queued` counts unique next
entries by the independently checked next activity bits.
`finished` counts reductions, including zero net and edited packets.
These are logical counts. Observer and trace work is excluded.

| Large arena change from #608 | Payload |
|---|---:|
| Two index pages and one inverse rank per slot | 122,880 B |
| Two motion and wake witness counters per slot | 81,920 B |
| Two lengths and one page bit in an i32 per field slot | 1,536 B |
| High and low XYZ moments per field slot | 3,072 B |
| Initialization vector witness per field slot | 512 B |

At capacities 10,240 / 1,024,000 / 128 the actual arena layout
grows by **168,960 bytes**, from 86,350,336 to 86,519,296.
The payload increase is 209,920 bytes. The per-lane layout absorbs
four bytes in existing alignment space. The loaded arena uses
73,978,880 bytes. Definition tree payload stays at 3,232 bytes.
The preallocated observer suffix grows by 85,504 bytes for the
two lane counters and seven field words. The exact mass ledger
and directory are unchanged. The worker uses three local FP32
accumulators per credited field. The old per-field motion flag
locals are gone. These are layout figures, separate from compiler,
process and test snapshot memory.

## What the checks show

* **Late source.** At X = 2, +5 history on the last nested E moves
  E and four children by +1 while its enclosing organizer sleeps.
  The four F sources add 8. The small F moment changes from 84 to
  92 at mass 42. The earlier sleeping A still accounts for 4,
  without a source read. It wakes with reason 32 and reaches
  2.19524 next tick. At zero with opposing inputs, 30 reads and
  18 occurrence publications give nine zero net changes, zero
  receiver entries and two locally pending occurrences. F has a
  zero moment and positive mass.
* **Context.** Replace one A at 2 with A at 6. Only A and F change.
  E's organizer in lane 7 supplies no F share. It nevertheless wakes
  with reason 32 through contextual F, then reaches 2.04762.
  The replacement reaches four contextual-only bodies. D sleeps.
* **Carry and recheck.** Cancellation holds the child at 6 with only
  reason 4. After a hold and refusal, retry reaches 2 without
  repeating carry. The independent self-expiry case holds at 2,
  expires a history of 2⁻²² and rechecks once before sleeping.
* **Million-body translations.** The zero and X = 2 starts give
  exactly the same five evaluations, 22 terms, two reductions,
  15 source rows and nine nonzero publications. All nine moment
  updates match the reference with zero observed error on this tick.
  F gains 8 at mass 1,637,696. The next tick evaluates 1,000,179
  bodies on both inputs, with one unrelated D asleep.
* **Unrelated sleepers.** Increasing D from 1 to 10,230 copies
  leaves the small pulse at one motion entry, ten receiver entries,
  28 definition key tests, 70 group tests and 26 shared wake rows.
  The same 11 total entries compare with 33 and 30,720 in #608
  at the two ends. Quiet retained ticks enter zero occurrences.
  The large quiet case still checks seven pending lengths, 39
  receiver keys and 13 finish slots.

### Drift under repeated changes

Each checked advance rebuilds the full weighted sum in double precision
from the **actual accepted positions** and original expanded shares.
The native high plus low words are compared with that sum. Separately,
the published centre is compared with the full sum divided by exact
mass. The moment test allows absolute error per unit mass up to
0.0005 × (1 + absolute reference centre). This diagnostic never
selects motion. The loaded Program checks poses, means, histories,
centres and mass at matched checkpoints using the
[#608 tolerance](DELTAS.md#how-to-read-the-evidence). Within each
run the observer reconstructs all response terms even for sleepers,
checks publication, selection, pending masks, source counts and
each nonzero combined motion vector. A missing vector must be
consistent with zero within the local FP32 sum bound.

The [288-tick series](retain-drift.csv) changes history sign every
eight ticks. Ticks 1–128 use magnitude 5 × 2⁻²¹ and 129–256 use 5.
A moving E is replaced after ticks 160, 192, 224 and 256. The final
32 ticks advance freely. The first small movement adds 2⁻¹⁸ to
F's moment. Its high word remains 84 and its centre remains 2.
The low word retains the entire change.

Across each run 379 field updates changed a moment without changing
the centre. Each backend's maximum absolute component errors were
1.097 × 10⁻⁵ in the moment and 4.769 × 10⁻⁷ in the centre, rounded
up. The final moment error was 1.0252 × 10⁻⁵. The tests bound these
particular sequences. They establish no long-run drift bound.

### Large mixed case

The following maxima use the checked stages from the admission of
9,800 parents (`pin6`) through the final check following the timing
windows (`after_timing`). Initial and last errors compare unnormalized
components at those two checkpoints. The last column includes the
cross-run position, centre and history differences. An aggregate
moment error is in weighted position units.

| Backend | Initial moment error | Last moment error | Max centre error | Max cross-run difference |
|---|---:|---:|---:|---:|
| CPU 1 | 0.000188828 | 0.501701 | 4.76837e-7 | 0.0000247955 |
| CPU 2 | 0.000188828 | 0.338258 | 4.76837e-7 | 0.0000247955 |
| RTX 3060 | 0.000188828 | 1.26027 | 0.00000152341 | 0.0000247955 |

The largest absolute moment error in the study was 1.55266 at
CUDA `large` / `pin6_two`. The largest cross-run difference across
all shapes was 5.55813 × 10⁻⁵ at CUDA `repeat` / `after_timing`.
The original logs use six significant digits. The [exact replay](EDITS.md)
corrects the mass and endpoints previously inferred from that output.
At mass 1,637,696 the translated F moment increases from 3,275,392
to 3,275,400. Both print as 3.2754e+06. The historical CSV preserves
the original display precision.

## Cost

Each triple is **loaded / #608 selective / retained** in local
milliseconds. The loaded and retained sides were run in that order
in separate Programs in one process. The middle number comes from
the [pinned #608 windows](delta-times.csv) and [setup rows](delta-costs.csv).
The primary large comparisons ran serially. Small checks, auxiliary
replays and a driver diagnostic overlapped some CPU measurements.
The earlier data came from a different session. Use these as
observations with the [individual windows](retain-times.csv), especially
where there are large changes in GPU speed.

| ms/tick | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|
| Quiet | 20.884 / 0.781 / 0.512 | 13.704 / 0.597 / 0.492 | 3.522 / 0.702 / 0.440 |
| Impulse | 26.513 / 15.366 / 6.874 | 13.204 / 12.827 / 7.172 | 3.413 / 6.350 / 2.231 |
| Active | 20.789 / 32.866 / 34.665 | 13.720 / 23.335 / 26.269 | 3.455 / 8.765 / 8.217 |

The seven-definition mixed case has 10,240 live entries, 1,000,180
bodies and 13 fields. Quiet and active values are medians of three
consecutive five-tick means after admission. Each impulse is one
tick, since the next tick is already broadly active. The `zero`
run audits the impulse. The `sparse` run times it and audits the
following advance. Timing disables the observer and pair tracing.
Assertions check the API launches, synchronization, zero transfers
and unchanged compiler and registration counts.

The work avoided is largest during quiet and the first change.
In broad motion almost every body still needs its complete response.
There is also a displacement test, an append per pending occurrence,
two native range decisions per occupied pin and a receiver pass.
A fully loaded tick can be cheaper.

With the same local perturbation and only unrelated D copies added,
these are single impulse samples. Initialization, edit-time compaction
and retained space still depend on population. Timing noise remains
even with constant arithmetic and entry counts.

| Added D | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|
| 0 | 0.237 / 0.610 / 0.473 | 0.227 / 0.492 / 0.315 | 0.250 / 1.090 / 0.924 |
| 1,013 | 0.293 / 0.637 / 0.476 | 0.298 / 0.445 / 0.533 | 0.161 / 1.122 / 0.857 |
| 10,229 | 0.494 / 0.697 / 0.677 | 0.955 / 0.627 / 0.343 | 0.203 / 1.061 / 0.888 |

Build and install sum seven definition walks. The remaining columns
cover the 9,800-copy edit before final fill. Initialization includes
diagnostic source and vector counters. Observer transfers are outside
these columns. The [cost rows](retain-costs.csv) include helper and
arena setup, serialized code size, definition tree bytes, binding,
routing, high lane scan and edit transfers. The retained walk emits
source access for admission, removal and motion in one handle.
Compilation and install cost more in these runs.

| Backend | Build | Install | Add | Mass | Compact | Initialize |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 12150 / 12707 / 21584 | 416 / 422 / 920 | 10.097 / 8.999 / 10.188 | 0.131 / 0.120 / 0.202 | 0.119 / 0.109 / 0.118 | 24.538 / 43.616 / 38.420 |
| CPU 2 | 11910 / 12592 / 20314 | 390 / 418 / 903 | 6.954 / 6.548 / 7.581 | 0.191 / 0.164 / 0.164 | 0.271 / 0.255 / 0.248 | 30.562 / 61.473 / 37.725 |
| RTX 3060 | 11073 / 11727 / 18372 | 839 / 977 / 1287 | 25.840 / 28.769 / 12.769 | 0.283 / 0.263 / 0.594 | 0.199 / 0.280 / 0.302 | 47.112 / 77.642 / 44.545 |

### CUDA watch

The separate 65-E run admitted 120 parents, reaching 133 entries
and 39,321 bodies on the RTX 3060. Ticks 3–7, 8–12 and 13–17
averaged 6.821, 7.702 and 7.540 ms loaded versus 2.604, 2.436 and
2.623 ms retained. The first faster loaded window (1.614 ms) came
**after** adding another 891 A. No recovery was observed before
that edit. The [previous loaded run](DELTAS.md#cuda-windows-after-admission)
was already at 1.565 ms on ticks 3–7.

[Device queries](retain-clocks.csv) started at +26 ms in the
110 ms loaded interval and +30 ms in the 38 ms retained interval
reported 585/810 MHz graphics/memory (P5, 18% device use) and
1,807/7,301 MHz (P2, 6%) respectively. The CPU comparison was
running concurrently. Sampling spans the entire GPU and cannot
establish a cause. In a separate untimed replay through tick 18,
F mass stayed 62,714 and each retained advance read 125,544
sources and published 1,396 vectors. The largest observed centre
error was 9.061 × 10⁻⁷ or less. The replay cannot establish the
exact intermediate states of timed ticks.

## Reproduction and limits

Parent [#608 at 33a1eade](https://github.com/Human-Cognome-Project/human-cognome-project/commit/33a1eadeeaeb68c0222ef0a0caac9411e4c2b221).
Follow its [build procedure](DELTAS.md#reproduction) and
[input generation](INVARIANTS.md#reproduce) with this revision's
comparison files, geometry reference `b689eb9f7526761b42d061f950d49244d478551f`
and Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`.
Use the Clang/LLVM 15 Release builds with FP contraction disabled.
A CUDA fallback fails the test. Keep the two SNode capacity
environment overrides unset. Each command writes a separate log.

```bash
set -e
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    study() { "$dir/snode_cost" "${config: -1}" traversal "$backend" retain "$@"; }
    for shape in pulse opposed carry expiry context cycle; do
      study "$shape" 11 128 32 > "$out/$config-$shape.txt"
    done
    study pulse 10240 10368 32 > "$out/$config-extra.txt"
    for spec in 'small 11 128' 'medium 1024 1152' 'many 10240 10368'; do
      read -r name lanes bodies <<< "$spec"
      study sparse "$lanes" "$bodies" 32 </dev/null > "$out/$config-$name.txt"
    done
    for spec in 'translated translated' 'zero zero' 'sparse sparse' 'large active'; do
      read -r name shape <<< "$spec"
      study "$shape" 10240 1024000 128 < "$out/large" > "$out/$config-$name.txt"
    done
    if [[ $backend == cuda ]]; then
      study active 1024 65536 128 < "$out/repeat" > "$out/cuda2-repeat.txt"
      study watch 1024 65536 128 < "$out/repeat" > "$out/cuda2-watch.txt"
    fi
  )
done
```

Use the [clock procedure](DELTAS.md#reproduction) on the `repeat`
invocation. For the separate launch observation use the
[CUDA driver wrapper](MOMENTS.md#ir-and-driver-checks), replacing
the block from `static std::set` through the end of the `if` with

```cpp
  if (name.find("compose_")!=std::string::npos)
    std::cout<<"driver "<<name<<" "<<grid<<" "<<block<<'\n';
```

Link that wrapper as a separate object or append it to the detached
comparison as in #607. Run both `traversal cuda retain zero 1024
65536 128` and `traversal cuda delta zero 1024 65536 128` with two
workers and `$out/mix` on stdin. Count serial and range lines
between each `check sleep` and its following `timing sleep`.
Exclude this diagnostic binary from all timings.

The 44 paired studies passed at 1,553 matched checkpoints. The two
additional launch traces passed. Ten local smoke programs and
targeted CPU engine checks for startup, capacity, strict math,
placement math and live hierarchy placement capacity passed.
Taichi issued offline cache lock warnings. Hosted CI remains
authoritative for its scope.

This is a synthetic, fully exposed Phase 4 comparison. It changes
no production path or persistence format. Phase 5 remains held.
