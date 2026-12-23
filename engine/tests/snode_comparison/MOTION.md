# Phase 4 · Fixed membership and batched release

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7969741493) ·
[Parent #610 at ffec76d2](https://github.com/Human-Cognome-Project/human-cognome-project/commit/ffec76d2cfe531542604cbab2c5c6f99dca177e2) ·
[Membership baseline](EDITS.md) · [Fixtures](motion_study.inc)

**All 2,048 particles reached the right X on the first tick.**
With one CPU worker and grouped inputs the field nevertheless moved.
It then kept the entire population moving for another 1,000 ticks.
Recovering rounding error at the shared addition made the recheck
on tick 2 the last evaluation in every corrected run.

## No input after admission

Each D weighs 5. Put 1,023 at X = 0 and 1,025 at X = 2.5, Y = Z = 0.
Reverse the blocks or alternate them with the two excess high values at
the end. The mass is 10,240 and the initial X moment is 12,812.5.
The fresh centre is 1.251220703125. Each low particle contributes
+6.256103515625 on tick 1 and each high particle contributes
−6.243896484375. These terms cancel exactly in real arithmetic.

The first two native passes used #610 arithmetic with the new fixture
and observer. Both passes gave the same outcomes below. Every advance
passed the existing per-frame tolerance, even during sustained drift.

| Native setting | Layout | Raw X delta on tick 1 | Published X on tick 1 | Common X on tick 1,001 | Still pending |
|---|---|---:|---:|---:|---:|
| CPU 1 | grouped | −0.179443359375 | 1.251203179359436 | 1.2335777282714844 | 2,048 |
| CPU 1 | reversed | −0.179931640625 | 1.251203179359436 | 1.2335777282714844 | 2,048 |
| CPU 1 | interleaved | 0 | 1.251220703125 | 1.251220703125 | 0 |
| CPU 2 | all three | 0 | 1.251220703125 | 1.251220703125 | 0 |
| RTX 3060 | all three | 0 | 1.251220703125 | 1.251220703125 | 0 |

Native compaction and scheduling were left alone. For example, grouped
CPU 2 had 1,137 and 1 transitions between the two starting X values
in compact order in the two runs. Grouped CUDA had 753 and 824.
Compact order does not determine atomic order on parallel workers.
Neither parallel setting reproduced the drift here.

The [108 observations](motion-balance.csv) cover admission and ticks
1, 2 and 1,001 for every run. `min` and `max` are actual X coordinates,
`sum` and `fresh` come from an independent double accumulation over
those coordinates. `buffer` and `correction` are pre-finish FP32 words
for the fresh reduction at admission or the net change on ticks.
`high` and `low` are committed words. `reasons` combines admission
(1), displacement (2) and a changed shared centre (32). The test
checks each particle's mask independently. `later_moves` counts
advances with moving sources after tick 1.

With `correct`, grouped and reversed CPU 1 each made 737 nonzero
correction adds. Their totals were +0.179443359375 and +0.179931640625.
The other seven runs needed none. All nine held high = 12,812.5 and
low = 0 throughout. Admission queued 2,048 with mask 33. Tick 1
evaluated all 2,048, read and deposited 2,048 vectors and queued
only displacement (2). Tick 2 evaluated all of them with zero deposits
and cleared the queue. Ticks 3 through 1,001 had no evaluation, motion
or deposit. The fixture also checks zero consumed scratch every time.

## Where the recovered error goes

[The shared add](delta_walk.inc) takes the actual FP32 predecessor
returned by each atomic addition. TwoSum recovers the rounding error
of that addition and deposits it only when nonzero. Motion still sends
one combined nonzero XYZ vector per occurrence and field. The same
compiled walk handles edits, motion and wakes for each definition.
There is no ordinary gather.

[Finish](composition.inc) forms the high sum and its error. On motion
it adds the shared correction to that error, adds the previous low word
and renormalizes the pair. On edits the previous high and low inputs
are both zero, so the new reduction replaces the moment. Finish clears
both scratch words per axis. Last exit clears both committed words.
The published centre still uses the high word divided by mass.

The existing three FP32 edit-error words per field serve both phases.
The large selective arena stays at 86,602,752 bytes in both modes
(73,978,880 loaded). These are arena sizes, excluding runtime, compiled
code, staging and diagnostic arrays. A checked motion pass reuses the
edit vector counter for nonzero correction atomics, measured by phase
difference. Timed ticks disable this counting and pair tracing.
Each deposited vector now has three predecessor calculations and zero
to three secondary FP32 atomics. Local reductions, products, the sum of
corrections and retained FP32 arithmetic can still round.

## Ordinary tick costs and work

All cases below have 10,240 live occurrences and 1,000,180 bodies.
Columns give #610 followed by the correction in milliseconds per tick.
Quiet and active values are medians of three consecutive five-tick
means. Sparse is one timed impulse per setting. The [ordered windows](motion-timing.csv)
include the fully loaded side. Every selective tick has 15 launches,
one synchronization, no host transfers and no compilation.

| Setting | Quiet | Sparse impulse | Broad activity |
|---|---:|---:|---:|
| CPU 1 | 0.472 → 0.652 | 6.140 → 7.273 | 34.389 → 43.696 |
| CPU 2 | 0.339 → 0.446 | 5.780 → 6.209 | 29.154 → 30.338 |
| RTX 3060 | 0.300 → 0.394 | 1.283 → 1.215 | 8.348 → 8.271 |

The largest active timing increase was on CPU 1. These samples include
different scheduling conditions. Quiet ticks performed no deposits or
correction adds, yet their timings also changed.

[Checked passes](motion-work.csv) measure work outside timed windows.
The active check immediately after timing read 3,254,982 sources and
sent 108,730 vectors. Of 326,190 component adds, 320,479 on CPU 1,
319,050 on CPU 2 and 320,471 on CUDA needed a correction. On CUDA
the maximum absolute moment error against the fresh sum at that check
fell from 3.77735 to 0.24832. The largest centre discrepancy fell
from 5.35 × 10⁻⁶ to 3.71 × 10⁻⁷.

A single impulse at rest selected one occurrence, evaluated five bodies,
read 15 source rows and sent nine vectors with zero correction adds.
The wake still reached 10,239 occurrences. The next tick evaluated
1,000,179 bodies, leaving the isolated D asleep. Field F retained exact
mass 1,637,696. The impulse moved its moment from 0 to 8 at the origin
and from 3,275,392 to 3,275,400 at X = 2.

[Small controls](motion-controls.csv) summarize maxima for errors and
loaded differences, and totals for correction adds, changed moments
with held centres and unchanged net moments on finished fields.
Opposing inputs still sent 18 vectors for 30 reads and nine unchanged
net moments. Twelve local bodies remained pending. Context replacement
woke four contextual-only bodies. Parent carry and expiry rechecks
passed. In the 288-tick reversal study, F first held high = 84 with
low = 2⁻¹⁸ while the centre stayed at 2. All three runs recorded
379 held changes and 372 correction additions. Direct D, one removal
of 2,047 and two boundaries of 1,024 then 1,023 all kept the survivor
at 2.00006103515625 for five advances.

## One native release for 9,799 slots

[Release checks](motion_study.inc) submit four noncontiguous addresses
(0, 3, 6, 8) across A, B, D and E while work is pending. An empty
request, a repeated address, a stale last ID and a wrong last definition
all fail before any upload, launch, sync or download. Each refusal
compares IDs and the full observed frame, including pending reasons,
plus host counts, free extents and mass ledger. The valid retry empties
D. Repeating it fails. Readmission reuses the same addresses and body
bases under new IDs. A live ticket followed by a delayed old ticket
also fails, then a checked advance succeeds.

The [batch path](delta_study.inc) validates the complete request
against current occupations, using one temporary bit per slot to
reject duplicates. It stages five u64 words per row in host memory.
Every valid batch fits the existing native edit array because the
number of distinct live slots cannot exceed capacity. One upload,
one edit launch and one synchronization release the slots. The host
then debits exact credits, marks membership changes and coalesces
free spans. This assumes the single owner and a successful native
dispatch. Recovery after a partial device failure is untested.

For the [mixed case](edit_study.inc) the last full-population check
is `after_timing`. The study preserves the parent in slot 13,
removes 9,812 down to 14 and checks every remaining occupation.
The 441 survivors occupy 682 bodies, including the final 427 A.
The returned body range is [255, 999753), giving 1,023,318 free body
addresses including existing headroom. The batch transfers 391,960
bytes up and zero down. This excludes the later mass and directory
work, which transfers 116 up and 28 down across two launches and
two synchronizations. One compaction scans 10,240 slots.

Before further motion, both modes check [all 13 fields](motion-fields.csv)
against current sources. All six runs have the same masses and wake
counts. The single reconstruction visits 440 participating entries,
tests 1,714 rows, reads 1,710 sources and forms 937 vectors for 11
fields. Both words stay bitwise unchanged for fields 5 and 10.
There are 681 pending bodies in 440 queued occurrences. Each reason
is checked against the actual local and shared changes. The largest
absolute corrected moment discrepancy after the edit is 0.00005239
on untouched field 10. The prior active motion can differ by run, so
the comparison uses each run's own positions for the fresh reference.

### Edit costs in milliseconds

| Setting | #610 per-slot loop | Validate | Stage | Upload + launch + sync | Host commit | Batch total |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 1,015.41 | 0.018 | 0.068 | 0.251 | 1.665 | 2.002 |
| CPU 2 | 1,069.79 | 0.017 | 0.061 | 0.361 | 1.710 | 2.148 |
| RTX 3060 | 737.75 | 0.019 | 0.067 | 0.416 | 1.953 | 2.455 |

The loop used 9,799 launches and synchronizations. The batch total
sums the four measured phases from supplied tickets. It excludes
fixture construction, logging and the subsequent costs below.

| Setting | Mass | Compact | Roster | Reconstruct | Finish | Wake | Two diagnostic captures |
|---|---:|---:|---:|---:|---:|---:|---:|
| CPU 1 | 0.119 | 0.085 | 0.325 | 0.282 | 0.030 | 0.252 | 91.61 |
| CPU 2 | 0.147 | 0.070 | 0.312 | 0.318 | 0.037 | 0.307 | 91.42 |
| RTX 3060 | 0.174 | 0.232 | 0.386 | 0.316 | 0.040 | 0.166 | 71.83 |

[Phase counters and times](motion-trim.csv) include both runs.
Empty cells indicate phases or bytes that the first control did
not log separately. The edit passes include audit counters. Snapshot
cost covers two full captures with readback and roster checks. Host
reference calculations and compilation are outside these timers.

## CUDA timing watch

The separate RTX 3060 run admitted 120 more parents of 65 E, reaching
133 live entries and 39,321 bodies. The first corrected window was
slow again. It recovered before the next edit. The loaded run stayed
near 6 ms throughout this interval.

| Side | Ticks 3–7 | 8–12 | 13–17 | After the next edit, three five-tick means |
|---|---:|---:|---:|---|
| Loaded | 5.992 | 5.967 | 5.958 | 5.737, 2.346, 2.286 ms |
| Corrected | 16.409 | 2.226 | 2.168 | 2.159, 2.137, 2.142 ms |

[Device samples](motion-clocks.csv) use host time relative to receipt
of the second checked tick, with `end_ms` marking receipt of the
timing line. Query `nvidia-smi` for graphics and memory clocks (MHz),
aggregate GPU utilization (%) and power state, sleeping 120 ms between
queries. No concurrent comparison ran. At +94 ms the corrected run
sample showed 210/405 MHz, 86% use and P2. The timing line arrived at
+104 ms. The loaded interval ended at +90 ms, between samples.
These sparse observations cannot establish a cause.

An [independent untimed replay](motion-watch.csv) checked contributions,
mass, centres and motion through tick 18. The largest absolute centre
error was 1.02 × 10⁻⁶. The replay cannot attest to individual states
in the timed interval.

## Reproduction and scope

Follow the [comparison build](DELTAS.md#reproduction) and generate
[large and repeat](INVARIANTS.md#reproduce). Use this revision's
comparison files, geometry reference
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648` and Clang/LLVM 15
Release with contraction disabled. A fallback from CUDA fails the
backend assertion. The retained `rebuild` option repeats the #610
control. The new `correct` option enables the motion correction and
batches the D and mixed removals. The `release` fixture also exercises
the same batch interface on its separate loaded side.

```bash
set -e
for cfg in cpu1 cpu2 cuda2; do
  backend=${cfg%?}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    run_study() { "$dir/snode_cost" "${cfg: -1}" traversal "$backend" "$@"; }
    for mode in rebuild rebuild correct; do
      for shape in grouped reversed interleaved; do
        run_study "$mode" "$shape" 2048 2048 16
      done
    done
    for shape in direct batch split; do
      run_study correct "$shape" 2048 2048 16
    done
    for shape in release pulse context opposed carry expiry cycle; do
      run_study correct "$shape" 11 128 32
    done
    for mode in rebuild correct; do
      for shape in trim zero sparse; do
        run_study "$mode" "$shape" 10240 1024000 128 < "$out/large"
      done
    done
    run_study correct translated 10240 1024000 128 < "$out/large"
    if [[ $backend == cuda ]]; then
      run_study correct active 1024 65536 128 < "$out/repeat"
      run_study correct watch 1024 65536 128 < "$out/repeat"
    fi
  ) > "$out/motion-$cfg.txt"
done
```

Use `balance` for the isolated traces and `survivor` for D edits.
Read `check` separately from `timing`. Combine `release`, `space`,
`edit`, `boundary` and `trim field` for the mixed boundary.
The commands group runs by setting. The reported runs overlapped
CPU 1, CPU 2 and CUDA across settings except for the separate timing
watch. Device scheduling, CPU contention, warmup and reduction order
can vary. Timings are observations on this host.

All 44 paired runs passed at 1,598 matched checkpoints, including
the #610 controls and both timing-watch studies. The separate D runs
cover 18 original and nine corrected fixed-membership trials plus
nine direct and retirement controls.

The ten repository smoke programs, repository boundary checks and
targeted CPU checks for startup, capacity, strict math, placement math
and live hierarchy placement capacity passed locally. Taichi emitted
offline cache lock warnings. Hosted CI is authoritative for its scope.
This experiment leaves production unchanged. Phase 5 remains on hold.
