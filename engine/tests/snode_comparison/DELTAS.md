# Phase 4 · Selecting composition work from deltas

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7962655050) ·
[CUDA watch](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7962573358) ·
[#607 baseline](MOMENTS.md) · [Walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/33a1eadeeaeb68c0222ef0a0caac9411e4c2b221/engine/tests/snode_comparison/delta_walk.inc) ·
[Comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/33a1eadeeaeb68c0222ef0a0caac9411e4c2b221/engine/tests/snode_comparison/delta_study.inc) · [Work](delta-work.csv) ·
[Traces](delta-trace.txt) · [Timing windows](delta-times.csv) ·
[Costs](delta-costs.csv)

See the [retained-moment comparison](RETAINED.md) for the follow-up.

**The number of bodies evaluated does not predict the cost of the
following gather.** In the large quiet study a single local history
change required five evaluations. Nine shared fields then needed
3,156,962 source vectors. One tick later 1,000,179 bodies needed
evaluation. The isolated D remained asleep.

## Which change warrants which operation?

The `delta` test creates separate Programs in sequence. The first
uses the fully loaded [#607 walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/33a1eadeeaeb68c0222ef0a0caac9411e4c2b221/engine/tests/snode_comparison/composition.inc) with its original
one-pass body updates and local sums. The second uses the same Warm
binding and compiled operand arithmetic with three phases in **one
compiled walk per definition**. Edits still compact the actual live
lanes once in native order. Each phase launches over that same
interval. The host dispatches the occupied definitions without reading
a work flag or constructing a tick schedule.

1. **Motion.** A bitmasked Taichi cell under the lane records whether
   any body is pending. This selects the whole path to a nested change
   even if the enclosing organizer sleeps. Inside a selected occurrence,
   visit body groups in increasing depth. Evaluate a body if pending
   or if its parent's completed trial differs from its old pose. Use
   every ordered response, the original uint64 SNode shares and the
   compiled divisor. Add the parent's displacement once and apply
   the retained FP32 publication rule once. An unevaluated body's
   trial already equals its retained position.
2. **Local reductions and history.** A move marks the body's own
   organizer calculation, if any, and its immediate parent's.
   Recompute only these local packets, with all direct ordinals.
   An absolute mean change wakes the direct children. A change in
   relative self history wakes the organizer. If the inputs held,
   an old nonzero history expires to zero without a reduction and
   warrants another evaluation. A fresh admission initializes its
   own local packets. A membership edit preserves surviving history.
3. **Shared dependencies.** A moving body marks its *source* fields,
   coalescing each destination to at most one atomic OR per occurrence.
   Context alone supplies no share. Each worker commits its own poses
   after the local reductions. No motion launch can change a shared
   centre. Only after all definitions have moved can the dirty set
   include the last definition's changes.
4. **Gather and finish.** Revisit the same intervals, including
   sleeping entries. Test the definition's credited fields, then the
   relevant groups and individual source rows. Sum every dirty-field
   contribution exactly once from current trials and publish one
   unnormalized XYZ triple per participating occurrence and dirty
   field. The shared helper tests each defined packet, divides only
   dirty moments by the persistent mass, compares each centre with
   its previous value and clears just those scratch sums. A clean
   centre persists. No contribution cache needs drift correction.
5. **Next wakes.** Each definition tests the changed flags for the
   distinct source and contextual inputs of its body groups. Only
   groups with a changed input mark their members and activate the
   lane. This pass follows finish so a late change reaches an earlier
   receiver before the next motion. It never feeds the current motion.

The pending word in the [trace](delta-trace.txt) combines admission
(1), own displacement (2), nonzero incoming carry to recheck (4),
changed self history or a supplied history input (8), parent mean
change (16) and shared centre change (32). There is no distance or
speed threshold. The external perturbation replaces one organizer's
X history with a specified value at a tick boundary. It does not
set a target, move a body or assign downstream work.

### Membership edits

The owner retains #606's exact ledger. Every touched destination
becomes dirty, including one whose total is unchanged. An edit word
with a negative sentinel marks that case without a mass write.
Only a changed total publishes new mass. New claims reset trial and
pending state before their first gather. Retirement clears lane
activity. A stale ticket cannot retire a new occupant.

The small E → B → E reuse changed F mass 42 → 37 → 42. A subsequent
E → E at the same address replaced a moving contribution with the
fresh pose at unchanged mass. The new ID and prior write counts
were checked. The final D exit finished one empty field with zero
source reads and no publications. Re-entry finished it with one
source and one publication. The full-lane refusal preserved the
observed state.

## Last walk, first sleeper

The small input has two A, two B, two C, one unrelated D, two
E = [A, B, A, C] and two unary parents of E. All start at X = 2
in the single-pulse case. After settling, supply +5 self history to
the E inside the last lane. The unary parent sleeps. E's divisor
is 40 and its self share is 8, so E moves from 2 to 3. Its four
children receive +1 carry. These are the five evaluated bodies.
The parent stays at 2, but its local mean changes to 3 and its
self input to +1.

The first A was asleep at X = 2. It still supplies 2 × 2 = 4
to F. The last E's four F shares total 8 and its contextual
reading supplies nothing. F gathers all 20 rows, changing the
moment from 84 to 92 with mass 42. Lane 0 gets reason 32 and
moves to 2.19524 on the following tick. D receives no wake.
The entire gather includes 59 source rows belonging to unevaluated
bodies. Repeating with opposite impulses on both E at a zero start
gives equal and opposite changes. F still takes 20 rows and mass 42,
publishes centre zero and sends no field wake. Both affected local
branches still have work.

### Cancellation, expiry and retry

* Two unary A parents start at −6 and +6 with children at +6 and −6.
  In the first branch the parent moves to −2. The child's −4 correction
  cancels its +4 carry. It holds at 6 with **only** reason 4. A
  zero-duration hold and refused advance leave the observed state
  intact. On retry the parent holds, carry is zero and the child
  reaches 2. On the third tick the parent sleeps while the child
  evaluates. The new self term wakes the parent.
* At X = 2 a supplied self history of 2⁻²² on the nested E yields
  a correction of 2⁻²² × 8/40. Publication holds. Self expiry alone
  requires one recheck, then a fully quiet tick. No local reduction
  or shared publication is needed on any of these three ticks.

The refusal is a pre-dispatch test with zero available body slots
for the attempt. The successful retry takes the ordinary path.
It does not exercise recovery after a partially committed launch.

## How to read the evidence

All 37 local pairs passed at 616 matched checkpoints, including
the two extra CUDA replays. The largest absolute component
difference recorded was 3.815 × 10⁻⁶ (rounded up).

Each pair uses identical supplied definitions, placements, impulses
and edits. The loaded side stores pose, local mean, local self history,
field centre and mass at each checkpoint. The selective side compares
the same quantities in lane and ordinal order. This cross-run diagnostic
allows a component error of 0.0005 × (1 + absolute reference component)
for reordered shared FP32 sums. This bound never selects work.

There are stronger within-run checks. The detached observer reconstructs
the full ordered weighted response on **every** body, including those
that slept, from the previous actual inputs. It checks the published
pose exactly, plus carry and the raw target on evaluated bodies. It
checks every local mean and relative history, and sums all original
sources into double-precision field references. The #607 per-field
roundoff bound, exact shares, native source counters and audited
occurrence vectors still apply. Initialization checks source counts
and global sums. Checked moving ticks also verify every expected
publication and the absence of records for clean fields. The loaded
trace retains #607's physical address and share assertions. Selective
motion shares the same generator. Its checks use observed effects,
work flags and source counts without tracing each motion operand.

The independent dependency check derives dirty fields from actual
motion and the edit ledger. It checks mean and centre changes, local
history, incoming carry, the native selection bit and the complete
next pending mask. It reads the diagnostic evaluation and reduction
bits only for selected lanes. Timing disables these body diagnostics
and source and pair tracing. Timed ticks have no readback. Timing
assertions check launch and synchronization counts, zero transfers
and unchanged registrations and compilation counts.

### Discovery and arithmetic

[Work rows](delta-work.csv) describe observed checkpoints. The following
are logical operations or loop entries, not device instruction counts.

* `occurrence_entries` counts the compact range *before* its predicates.
  One full live interval per occupied definition is entered per pass.
  The selective path therefore enters 30,720 lanes on every large
  tick. `selected` counts the occurrences entering motion. `body_tests`
  counts their exposed bodies. Selected lanes also run a final loop
  of that length to retain positions and set activity. `local_tests`
  counts their organizers before testing local dependencies.
* `eval`, `terms`, `reductions` and `local_reads` count body calculations,
  their full response sequences, organizer reductions and direct
  child rows in those reductions. These use verified native activity
  and known recipe widths. `packet_tests` counts credited destination
  checks per live entry at the outer gather gate. `group_tests`
  counts distinct source flags per body group after that gate.
  `source_tests` is the number of source rows entering the final field
  filter. `sources` is the checked number read. `sleepers` counts rows
  from unevaluated bodies on moving ticks. `vectors` counts combined
  publications. There is also one publication predicate per credit
  in an occurrence passing the gather gate.
* `fields` is the range checked at finish. `finished` counts packets
  actually reduced. Clean packets retain centre and mass, with flag
  bookkeeping only. `wake_tests` counts distinct receiver field
  checks per group before selecting groups. `wake_rows` counts rows
  in selected groups. `wakes` counts bodies with a changed centre,
  local mean or self input, including those already pending.
  `pending` is the union of all next reasons. Empty loaded columns
  mean the dependency filter is absent.
* Each active definition keeps one compiled handle. The phase choice,
  activity changes and reuse need no recompilation. The host still
  tests each installed definition for occupancy for every pass. Three
  native passes plus finish cost 22 launches for seven occupied pins
  versus eight fully loaded. Both have one explicit synchronization
  per ordinary tick. No tick rebuilds the directory. The extra passes
  exchange late-source correctness for more scans and launches.

### Retained and diagnostic storage

The seven large mixed definition trees still use 3,232 bytes. The
arena grows from 73,978,880 to 86,350,336 bytes at capacities 10,240
lanes, 1,024,000 bodies and 128 fields.

| Addition | Bytes | Lifetime and use |
|---|---:|---|
| Bitmasked lane cell and leaf | 81,920 | Native activity for the whole path |
| Two i32 words per body | 8,192,000 | Pending reasons and local invalidation |
| One i32 per body | 4,096,000 | Diagnostic evaluation and reduction bits |
| Three i32 words per field | 1,536 | Dirty, changed and finish witness |

A selected occurrence uses one local integer per credited field
to coalesce dirty marks. The gather retains #607's three local
FP32 scalars per destination. The selective observer adds 8,233,984
bytes to the preallocated snapshot buffer at these capacities.
The base full readback with all 128 field slots and tags would
use 73,853,952 bytes. The observer copies only the defined field
portion. The detached loaded reference uses 36,006,688 bytes per
full 1,000,180-body checkpoint with 13 fields, plus container
overhead. It releases each row after comparison. Audit buffers
and compiled artifacts are separate from arena storage. These
are layout and payload counts, not process peaks.

## Measured cost

All table entries are local milliseconds, fully loaded → selective.
CPU 1 and CPU 2 indicate worker counts. The full mixed shape has seven
definitions, 10,240 occurrences, 1,000,180 bodies and 13 fields.
The [raw windows](delta-times.csv) retain each sample in order.

| Population | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|
| Quiet | 18.470 → 0.781 | 12.533 → 0.597 | 17.333 → 0.702 |
| Single impulse | 18.958 → 15.366 | 12.494 → 12.827 | 3.219 → 6.350 |
| Active | 18.384 → 32.866 | 12.412 → 23.335 | 3.146 → 8.765 |

The quiet study uses all-zero positions. The sparse study supplies
one +5 self input to the first E in the first 65-child occurrence
after the same quiet start. The active study uses the ordinary #607
placement sequence. All except D need evaluation on the second
checked advance after the final fill. The fully loaded side always
evaluates D as well.

* Quiet and active costs are medians of three five-tick means.
  The sparse cost is **one tick** per side. A second tick would
  measure a different workload. The `zero` run verifies that same
  pulse outside timing. The `sparse` run times the pulse without
  counters and checks the following step. The large studies ran
  serially, loaded first for each input. Small timings can vary
  substantially. These observations describe the tested exposures.
* At rest the selective path performs no motion calculations, local
  reductions, gathers, field normalizations or publications. It
  still tests 10,240 activity cells, 108,731 credited destinations,
  13 field slots and 246,007 group receiver flags.
* The sparse tick enters motion in one 102-body occurrence. It
  evaluates five bodies and 22 terms, and reduces two organizers
  with 69 direct child rows. The gate on source groups passes
  3,254,982 rows to the per-field filter. Dirty fields take
  3,156,962 actual source reads, including 3,156,947 from sleepers,
  and 89,122 publications. The shared membership explains the
  near-full cost of a local change.
* In the active case the second checked tick still needs 98,022
  local reductions, 3,254,982 contributions and 108,730 publications.
  The launch and filtering cost buys very little omitted work.

### Increase only unrelated sleepers

| Additional D copies | CPU 1 | CPU 2 | RTX 3060 |
|---|---:|---:|---:|
| 0 | 0.230 → 0.610 | 0.209 → 0.492 | 0.156 → 1.090 |
| 1,013 | 0.257 → 0.637 | 0.187 → 0.445 | 0.237 → 1.122 |
| 10,229 | 0.476 → 0.697 | 1.031 → 0.627 | 0.400 → 1.061 |

Here one unary parent's E receives exactly the same change with
11, 1,024 and 10,240 total entries. These short controls ran
concurrently across backends with other local checks. The single
samples illustrate scale and should not be ranked by small timing
differences. The smallest and largest audited pulses both select one
six-body occurrence, evaluate five bodies and 22 responses, take 74
source reads and publish 50 vectors. The added D copies contribute
none of those reads. Entry visits still rise from 33 to 30,720,
outer gather tests from 55 to 10,284 and receiver flag tests from
71 to 10,300. A native active bit skips arithmetic but the iteration
domain is still the compact live interval.

### Setup and the 9,800-copy edit

| Backend | Build | Install | Add | Mass | Compact | Initialize |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 11035 → 12707 | 369 → 422 | 7.346 → 8.999 | 0.129 → 0.120 | 0.099 → 0.109 | 22.495 → 43.616 |
| CPU 2 | 11008 → 12592 | 364 → 418 | 6.223 → 6.548 | 0.126 → 0.164 | 0.265 → 0.255 | 29.061 → 61.473 |
| RTX 3060 | 10364 → 11727 | 802 → 977 | 19.944 → 28.769 | 0.924 → 0.263 | 0.255 → 0.280 | 14.636 → 77.642 |

Build and install sum all seven definition walks. The last four
columns refer only to adding 9,800 copies before the final fill.
The initialization pass includes source diagnostics. Snapshot
readback and independent checks are outside that time. [Cost rows](delta-costs.csv)
separate arena setup, shared helpers, Warm binding, routing, tree
creation, compilation, serialized walk bytes, install and individual
edits. Build columns are cumulative through the indicated stage,
edit columns belong to that stage. `scan` is the high lane extent
visited by native compaction. Edit upload and compact traffic are
separate from steady ticks.

### CUDA windows after admission

The separate 65-E input added 120 parents at pin 6, reaching 133
occurrences and 39,321 bodies. All entries below are consecutive
five-tick means on the RTX 3060. Tick 1 is the first advance after
the edit and initialization.

| Mode | 3–7 | 8–12 | 13–17 |
|---|---:|---:|---:|
| Loaded | 1.565 | 1.576 | 1.590 |
| Selective | 22.707 | 2.513 | 2.511 |

Selective timing recovered **before the next edit**.
[Device samples](delta-clocks.csv) use host timestamps relative to
the line reporting tick 2 in each mode. The timing line arrived
24 ms later for loaded and 139 ms later for selective. Polling
`nvidia-smi` approximately every 160 ms bracketed the loaded interval
at 1,807/7,301 MHz graphics/memory. A query started 18 ms into
the selective interval reported 210/405 MHz (P8, 36% GPU use).
The next at +176 ms reported 1,807/7,301 MHz (P2, 91%).
These are coarse device-wide samples. They cannot identify concurrent
work, locate a clock transition within a tick or establish cause.

The separate untimed `watch` replay checked both paths on ticks 1–18.
Through this interval the loaded path read 125,545 sources and
published 1,397 vectors per tick. The selective path read 125,544
and published 1,396. D's unchanged field accounts for both differences.
F retained mass 62,714. The maximum component difference was
3.815 × 10⁻⁶ or less.

Two timing changes also occurred in **different, larger inputs**.

* After adding 9,800 mixed parents (9,813 entries, 999,753 bodies),
  loaded ticks 3–17 took 20.678, 18.836 and 17.519 ms against
  8.946, 8.886 and 8.918 selective. The next loaded measurement
  was 3.289 ms **after** adding 427 more A. The measurements do
  not locate a recovery before this edit.
* After that fill in the all-zero case, tick 3 was the checked
  quiet tick. Loaded ticks 4–18 took 19.392, 17.333 and 6.522 ms
  with unchanged membership. The equivalent pre-impulse windows
  in the separate sparse run took 3.364, 3.358 and 3.262 ms.
  Selective windows ranged from 0.619 to 0.882 ms across the two.
  The quiet median in the main table includes the slower start.

These two inputs had no matching clock trace. Separate checked
replays covered the mixed admission through tick 18 and all 15
stationary advances before the impulse. All audits passed. Replays
check the same sequence of inputs separately from timing. They cannot
verify individual intermediate states in a timed execution.

## Reproduction

The parent is [#607 at 35318c75](https://github.com/Human-Cognome-Project/human-cognome-project/commit/35318c75bb8e66948826ea5a0b692af5bdb18e38).
Use its [build and input procedure](INVARIANTS.md#reproduce) on the
new comparison source. Use the #586 geometry checkout at
`b689eb9f7526761b42d061f950d49244d478551f` and Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release
with FP contraction off. Build `snode_cost` in both the CPU and CUDA
geometry builds. The GPU requires an actual device. A fallback fails
the backend assertion. Use the `$out/large`, `$out/repeat` and
`$out/mix` inputs generated by the linked procedure.

```bash
set -e
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    comparison() { "$dir/snode_cost" "${config: -1}" traversal "$backend" "$@"; }
    for test in pulse opposed carry expiry; do
      comparison delta "$test" 11 128 32 > "$out/$config-$test.txt"
    done
    comparison delta pulse 10240 10368 32 > "$out/$config-extra.txt"
    for spec in 'small 11 128' 'medium 1024 1152' 'many 10240 10368'; do
      read -r name lanes bodies <<< "$spec"
      comparison delta sparse "$lanes" "$bodies" 32 < /dev/null > "$out/$config-$name.txt"
    done
    comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-baseline.txt"
    for spec in 'zero zero' 'sparse sparse' 'large active'; do
      read -r name test <<< "$spec"
      comparison delta "$test" 10240 1024000 128 < "$out/large" > "$out/$config-$name.txt"
    done
    if [[ $backend == cuda ]]; then
      comparison delta active 1024 65536 128 < "$out/repeat" > "$out/cuda2-repeat.txt"
      comparison delta watch 1024 65536 128 < "$out/repeat" > "$out/cuda2-watch.txt"
      comparison delta watch 10240 1024000 128 < "$out/large" > "$out/cuda2-bigaudit.txt"
    fi
  )
done
```

For the additional `quietaudit` replay only, use a detached copy
of the comparison. Replace `s.time("sleep");` in `delta_study.inc`
with the following loop, rebuild the CUDA target and repeat the
`zero` command. This substitutes diagnostic advances only in that
copy. The published timings use the ordinary test source.

```cpp
for (int j=1;j<=15;++j) s.checked(replay,"quiet_window"+std::to_string(j));
```

To collect the optional clock samples, use line-buffered stdout
on the timed `repeat` run. Timestamp the `check pin6_two` and
`timing pin6` lines on receipt. In a separate loop timestamp each
query start with the same millisecond clock, run
`nvidia-smi --query-gpu=clocks.current.graphics,clocks.current.memory,utilization.gpu,pstate --format=csv,noheader,nounits`
and sleep 120 ms after each query. The CSV retains the interval
and up to 450 ms on each side relative to each mode's first stamp.

Use a separate file for each paired run. Its first `delta` line starts
the loaded Program and the second starts the selective Program.
`paired steps` confirms both sides finished all checkpoints. Read
`timing` lines in output order. The tests expect these particular
synthetic supplies and ordinal positions. They do not define a general
external edit API.

The ordinary `compose` command reproduced the #607 mixed read,
source, divisor and mass traces byte for byte on all three settings.
The ten repository smoke programs and targeted CPU engine checks
for startup, capacity, strict math, placement math and live hierarchy
placement capacity passed. Taichi issued offline cache lock warnings.
Hosted CI remains authoritative for its scope. This is an experimental
comparison only. Production, persistence, restart and Phase 5 are unchanged.
