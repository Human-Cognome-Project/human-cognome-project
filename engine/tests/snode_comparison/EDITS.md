# Phase 4 · Rebuild the affected moments at a membership edit

[Request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7967190480) ·
[#609 baseline](RETAINED.md) · [Fixture](edit_study.inc) ·
[Traversal](delta_walk.inc) · [Finish](composition.inc) · [Checks](delta_study.inc)

**Removing mass exposed error already present in the shared additions.**
All three native backends reproduced the scalar result. At the final
split retirement #609's guard stopped the study. In a separate trace,
a lone D with no external input moved from 2.00006103515625 to
1.693115234375 in five ticks. Reconstructing from current participants
and accounting for the shared rounding error kept the survivor at its
exact starting X on every check. Ordinary motion retains the
[#609 displacement updates](RETAINED.md#what-crosses-a-tick).

## Isolated reproduction

The test places 2,048 identical D of mass 5 at X = 2 + 2⁻¹⁴ with
Y = Z = 0. It keeps the first logical ID and retires descending
addresses. There is no motion between admission, the first edit and
the last edit. The direct case admits only that first ID.

| Run | #609 centre at final membership | #609 X after tick 5 | Rebuilt centre and X |
|---|---:|---:|---:|
| Direct | 2.00006103515625 | 2.00006103515625 | 2.00006103515625 |
| Remove 2,047 | 2 | 1.999755859375 | 2.00006103515625 |
| Remove 1,024 then 1,023 | 1.9386718273162842 | 1.693115234375 | 2.00006103515625 |

[All 126 observations](edit-survivor.csv) include admission, every edit
and all five advances on CPU 1, CPU 2 and the RTX 3060. The three
settings agreed on the isolated values. In the split control the
normal command failed with `retained moment drift` at `final` on all
three settings. Only the separate old-path `diagnostic` replay catches
that exact exception and records `guard_failed` for each failing step.
The guard is unchanged. The single-batch error **passed** its tolerance
despite producing motion. The new test also requires exact coincidence,
exact moment, no displacement and no pending work after the first tick.

### Error before finish

The observer samples the actual native buffer after all contributing
walks and before the compensated finish. These rows are the original
arithmetic. Every single input is exactly representable.

| Boundary | Exact sum of inputs to buffer | Shared FP32 buffer | Committed high + low | Full sum at current poses |
|---|---:|---:|---:|---:|
| Admit 2,048 | 20480.625 | 20480.306640625 | 20480.306640625 | 20480.625 |
| One removal batch | −20470.62469482421875 | −20470.306640625 | 10 | 10.00030517578125 |
| First split | −10240.3125 | −10240.306640625 | 10240 | 10240.3125 |
| Second split | −10230.31219482421875 | −10230.306640625 | 9.693359375 | 10.00030517578125 |

A separate C++ replay of the identical terms locates the first
rounding at add 103. The previous 1020.0311279296875 plus
10.00030517578125 rounds to 1030.031494140625, an excess of
2⁻¹⁴. By add 1,024 the increment rounds to 10. The replay matches
the observed buffer magnitudes at 1,023, 1,024, 2,047 and 2,048.
It uses this recurrence, without inferring the identity of the
worker that deposited any particular term.

```cpp
float term=5*(2.f+0x1p-14f),sum=0;
bool first=true;
for (int n=1;n<=2048;++n) {
  sum+=term;
  double error=double(sum)-n*double(term);
  if ((first && error!=0) || n==1023 || n==1024 || n>=2047) {
    first=false;
    std::printf("%d %.17g %.17g\n",n,double(sum),error);
  }
}
```

Initial error −0.318359375 was divided by 10,240. After the split,
−0.30694580078125 was divided by just 5. Finish received an already
rounded buffer. Its own compensation could preserve the remaining
error without recovering the missing terms. For each isolated row,
the previous moment error plus `input_error` equals the new error.
For a rebuild `input_error` is relative to the full replacement sum.

The first tick still has admission and shared wake reasons (33).
In the original split case the displacement is −0.06138920783996582
on that tick. Own movement and the new centre keep reason 34 pending.
On the corrected path the first evaluation holds with no deposit.
The next four ticks have no evaluation. Direct admission agrees.

## What the accepted edit changes

1. Record the union of **source** credits from the outgoing and
   incoming definitions. A replacement with equal total mass keeps
   the key. A contextual read adds no key. The existing exact mass
   ledger publishes only changed totals. Validate tickets before
   changing the roster. Release the outgoing address without any
   negative moment deposit.
2. Compact once after the batch. Initialize fresh local packets and
   reconstruct the pending index page, retaining surviving local
   history and reasons. Skip all positive admission deposits.
3. Invoke the existing compiled walk in its edit gather mode. A
   device range bound checks the distinct credited destinations
   once per definition. Enter its compact SNode member interval
   only on a match. Test group destinations before entering body
   groups, then filter individual source rows. Read the current
   accepted pose and original integer share for every warranted
   ordinal, including sleeping survivors. Combine locally per
   occurrence and affected destination. Publish the triple even
   when its value is zero. No host receiver or contributor schedule
   is constructed.
4. **Recover shared rounding during reconstruction.** The return
   value of each FP32 atomic add gives its actual predecessor.
   TwoSum on that value and the incoming term recovers the error
   of this add. Accumulate each nonzero error in a separate FP32
   scratch component. For 2,048 D this restores 0.318359375 at
   admission. For the remaining 1,024 D it restores 0.005859375.
   This step costs six FP32 operations per deposited component
   plus a conditional atomic add. It cannot recover all local
   multiplication, occurrence grouping or error-buffer rounding.
5. Finish each dirty field once with zero old high word and the
   **new** error sum in place of the old residual. Clear temporary
   buffers, preserve a valid zero at positive mass and clear both
   words at zero mass. Compare centres to the last published values
   before issuing shared wakes. Every untouched moment and residual
   is checked bit for bit. The ordinary tick never calls this gather.

The candidate retains one compiled walk per definition per backend.
The large arena is 86,602,752 bytes against 86,519,296 in #609.
The new XYZ scratch uses 1,536 bytes for 128 field slots. The
participant witness uses 40,960 payload bytes at 10,240 lanes.
Alignment accounts for the remaining 40,960 bytes. The snapshot
adds one word per lane, plus two scratch words for the isolated
diagnostic only.

## Selectivity at the edit boundary

[Edit costs and work](edit-boundaries.csv) · [Per-field mixed comparison](edit-fields.csv) ·
[Advances and controls](edit-work.csv)

| Edit | Rebuilt fields | Live entries | Entered gather | Source rows tested | Read | Vectors |
|---|---:|---:|---:|---:|---:|---:|
| E → B | 9 | 11 | 10 | 62 | 62 | 44 |
| B → E | 9 | 11 | 10 | 74 | 74 | 50 |
| E → E | 9 | 11 | 10 | 74 | 74 | 50 |
| E → E with 10,229 more D | 9 | 10,240 | 10 | 74 | 74 | 50 |
| Replace A at 2 with A at 6 | 2 | 11 | 8 | 50 | 30 | 14 |
| Last D exit | 1 | 10 | 0 | 0 | 0 | 0 |
| D re-entry | 1 | 11 | 1 | 1 | 1 | 1 |
| Retire 9,799 mixed parents | 11 | 441 | 440 | 1,714 | 1,710 | 937 |

The shared F mass changes from 42 to 37 and back on E → B → E.
E → E replaces a moving occurrence with a fresh one at unchanged
mass. The A replacement reconstructs only A and F. E's organizer
reads F contextually and wakes for the next advance. Four bodies
receive a shared wake solely through context. No D contribution
is read in those replacements. Adding D still grows directory
compaction and roster work.

### Mixed retirement

The large study runs through `after_timing` with 10,240 occurrences
and 1,000,180 bodies. In one edit retire pins at addresses 9,812
through 14, keeping the first mixed parent at 13 and all later A
copies. Compare the 441 survivors (682 bodies) **before** advancing.
The per-field report precedes the unchanged drift guard, so it also
covers the failing original case. That guard rejected the old
arithmetic on every backend. Both versions use the same edit and
input sequence. Each comparison uses its own observed positions.

| Backend | Max centre error before | Max centre error rebuilt | Max rebuilt moment error |
|---|---:|---:|---:|
| CPU 1 | 0.00162189 | 1.058 × 10⁻¹⁰ | 4.320 × 10⁻⁸ |
| CPU 2 | 0.00156875 | 9.702 × 10⁻¹¹ | 3.330 × 10⁻⁸ |
| RTX 3060 | 0.00687665 | 1.008 × 10⁻¹⁰ | 2.713 × 10⁻⁸ |

These maxima cover only the 11 touched fields. **Zero unrelated
fields were rebuilt.** Key 5 is the isolated D. Key 10 retains
four sources and its existing error (up to 3.312 × 10⁻⁷ in the
centre). This is why the all-field error in the work rows exceeds
the rebuilt-only maximum. Rebuilding at edits does not repair
ordinary tick drift in unrelated fields.

### Where the time goes

Local milliseconds for the mixed retirement, one sample per
configuration. The two removal columns cover the old and new
arithmetic. Remaining columns describe the new path.

| Backend | #609 removals | Removals | Mass | Compact | Roster | Form | Finish | Wake | Snapshots |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| CPU 1 | 2047.80 | 1295.42 | 0.244 | 0.109 | 0.413 | 0.378 | 0.036 | 0.323 | 124.178 |
| CPU 2 | 2115.00 | 1527.14 | 0.173 | 0.107 | 0.537 | 0.689 | 0.055 | 0.390 | 101.047 |
| RTX 3060 | 2629.72 | 916.48 | 0.058 | 0.098 | 1.519 | 1.241 | 0.199 | 1.055 | 115.668 |

* The owner still releases slots individually. Removals cost 9,799
  launches and explicit synchronizations versus 19,598 on #609.
  The old outgoing walks also read 9,799 × 332 source rows. The
  CSV derives `old_removal_reads` from the released recipes. The
  new outgoing path reads none. Each accepted removal still uploads
  a five-word release. `add` covers successful incoming claims.
* `scan` counts slots considered during native directory compaction.
  `mass_ms` and `compact_ms` cover publication and directory refresh.
  Their combined `launches`, `sync`, `up` and `down` count those two
  operations only. Here they cost two launches, two synchronizations,
  116 bytes uploaded and 28 downloaded.
* `roster` counts entries before activity filtering during local
  initialization and page reconstruction. In the old control this
  phase also deposits fresh positions. `form` covers only the new
  gather. The host checks occupancy for all seven definitions per
  pass. The gather tests 39 distinct credits across them. Native
  entry witnesses count 440 participants before 1,020 group tests.
  `tested` counts source rows entering the last predicate. `reads`
  counts source loads checked against native counters. `vectors`
  counts combined deposits. In the D control these include the
  fresh input at admission. Separate fixture X writes are setup.
* Roster, formation, finish and wake cost 7 + 7 + 1 + 7 Taichi
  launches here. The test synchronizes once per phase for timing.
  `snapshot` measures the two full diagnostic captures separately
  (three for D, including the pre-finish trace). Host verification
  and CSV generation are outside these timers. The small control
  and backend runs overlapped. These costs are indicative, especially
  for small launches and the first invocation of each helper.

## Ordinary motion

The million-body zero and translated controls had no quiet motion
or receiver entries. An impulse selected one entry, evaluated five
bodies and read 15 changed sources. It published nine nonzero
displacements. The next advance evaluated 1,000,179 bodies.
The separate exact check reads the ledger and both moment words
**before decimal formatting**. F mass is **1,637,696**. F goes
from 0 to 8 or from **3,275,392 to 3,275,400**. This corrects the
earlier text derived from six-digit output. The work CSV substitutes
the asserted values in the pulse rows and includes the starting
moment. Other printed values retain the driver precision.

The paired runs also check opposing impulses at positive mass,
carry cancellation and recheck, self expiry, pre-dispatch hold,
refusal, retry, stale tickets, address reuse and the 288-tick
reversal series. The observer checks next reasons independently
and compares local history, positions and published fields against
the loaded control. No arbitrary refresh interval was added.

### 65-E timing watch

On the RTX 3060, 120 more parents of 65 E brought the separate
repeat case to 133 live entries and 39,321 bodies. The three
five-tick means over ticks 3–7, 8–12 and 13–17 were 1.886,
1.547 and 1.892 ms loaded, and 13.469, 11.144 and 2.600 ms with
the edit correction enabled. Recovery preceded the next edit.
The [device sample](edit-clocks.csv) at +88 ms relative to the
second checked tick in the latter run reported 495/810 MHz
graphics/memory with 91% aggregate GPU use. The timing line
arrived at +137 ms. The next sample at +251 ms reported
1,807/7,301 MHz. No other comparison was scheduled concurrently.
This observation cannot establish the cause. The separate
untimed replay through tick 18 checked moments, mass, centres and
subsequent motion. It cannot verify each state in the timed run.

## Reproduction

Start with the [#609 build, inputs and clock procedure](RETAINED.md#reproduction-and-limits).
Parent [d11b0cae](https://github.com/Human-Cognome-Project/human-cognome-project/commit/d11b0cae661564c37d6819d604154cb612d3f74d).
Use this revision's comparison source, including `edit_study.inc`,
geometry reference `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648` and Clang/LLVM
15 Release with FP contraction disabled. The first D reproduction
used #609 with the fixture and observer only. The following commands
repeat it using `retain` on this revision, with edit phase timers.
`rebuild` enables the correction. The GPU requires an actual CUDA
device. The old split and mixed failures below are expected on the
tested settings. Inspect any differing reduction order or result.

```bash
set -e
for cfg in cpu1 cpu2 cuda2; do
  backend=${cfg%?}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    compare() { "$dir/snode_cost" "${cfg: -1}" traversal "$backend" "$@"; }
    for shape in direct batch split; do
      log="$out/before-$cfg-$shape"
      if ! compare retain "$shape" 2048 2048 16 > "$log.txt" 2> "$log.err"; then
        test "$shape" = split
        grep '^guard final retained moment drift' "$log.txt"
        compare retain split 2048 2048 16 diagnostic > "$log-replay.txt"
      fi
      compare rebuild "$shape" 2048 2048 16 > "$out/after-$cfg-$shape.txt"
    done
    for shape in pulse context opposed expiry carry cycle; do
      compare rebuild "$shape" 11 128 32 > "$out/$cfg-$shape.txt"
    done
    compare rebuild pulse 10240 10368 32 > "$out/$cfg-extra.txt"
    if ! compare retain trim 10240 1024000 128 < "$out/large" \
        > "$out/$cfg-original.txt" 2> "$out/$cfg-original.err"; then
      grep '^snode comparison: retained moment drift' "$out/$cfg-original.err"
      test "$(grep -c '^trim field ' "$out/$cfg-original.txt")" -eq 13
    fi
    for shape in trim zero translated; do
      compare rebuild "$shape" 10240 1024000 128 < "$out/large" > "$out/$cfg-$shape.txt"
    done
    if [[ $backend == cuda ]]; then
      compare rebuild active 1024 65536 128 < "$out/repeat" > "$out/cuda2-repeat.txt"
      compare rebuild watch 1024 65536 128 < "$out/repeat" > "$out/cuda2-watch.txt"
    fi
  )
done
```

Use `survivor` lines for positions, wake reasons and the pre-finish
trace. Use `edit` and `boundary` together for costs, `trim field` for
all 13 fresh references, `exact F` for integer endpoints and
`check` for the motion and selection evidence. The tables keep
the final instrumented measurements, including the failing control
and the separate split replay. Timers exclude compilation and
independent host reference calculation. Build and registration
checks still enforce one resident walk per definition.

All 32 paired studies passed at 1,406 matched checkpoints on one
and two CPU workers and CUDA. All nine corrected D runs passed.
The original split and mixed guard failures are reported above.
The ten repository smoke programs and targeted CPU engine checks
for startup, capacity, strict math, placement math and live hierarchy
placement capacity passed. Taichi issued offline cache lock warnings.
Hosted CI remains authoritative for its scope.

The experiment leaves production, persistence and Phase 5 unchanged.
Results cover the supplied exposures and edits. They do not establish
a general drift bound or recovery from failures after commitment.
