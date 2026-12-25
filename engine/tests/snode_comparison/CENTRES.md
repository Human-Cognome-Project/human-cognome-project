# Shared centres and one additional membership

**Keep the FP32 calculation for this fixture.** In the 9-first
control the strict observer stops after a committed tick. Using the
published values preserves the tested relationships through 38 ticks
in the separate study. Adding one field breaks the initial cancellation in 7/0's
request. The entry order still affects relative motion.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8070024159)
from [#629](https://github.com/Human-Cognome-Project/human-cognome-project/commit/ca20e6c108fc695a058fc073a41eed5305e8594c)
under the [revised review criteria](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f4a1de705980035ac80956d73f25db1b7464500/docs/snode-realignment-plan.md#shared-centres-and-one-additional-field).
[Selected native traces](centre-trace.txt) include both strict stops,
the measured sources and the claims around them.

## What failed on tick 5

First, the unmodified parent ran the upper neighbour with 9 first,
default placement, local publication and selective bulk CPU with one
worker. It committed five ticks and exited 1 at the weighted centre
check for definition 3004 (`mS`). The exit occurred during observation.
The strict control on this branch reproduced that result.

The [observer](coherence.h) accumulates the accepted positions in
double for each axis. It uses the same mass check and the same bound
of (source count + 4) × FP32 epsilon × largest absolute source
coordinate in both runs. Only `HCP_CENTRE_STUDY=observe` on the two
[replay starts](REPLAY.md#six-fresh-starts) records finite shared X
residuals beyond the bound on advancing ticks. Admission, organizer
centres and the other axes stay strict. The reference never enters
a native packet or motion calculation. Each study process starts
fresh and accepts only ticks, observations and quit.

The two unit sources in order are 7/0/1 and 9, ordinal 0 each.
Their first centre residual occurs on tick 1. The FP32 displacement of 9
from 7.5 to 0.75000011920928955 rounds to −6.75. Half the lost
difference appears as a centre error of −5.96 × 10⁻⁸. The first
bound crossing comes four ticks later.

| Tick | X of 7/0/1 | X of 9 | Published X | Independent mean | Signed error | Bound |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | −5.76250076 | 0.750000119 | −2.50625038 | −2.50625032 | −5.96e−8 | 4.12e−6 |
| 4 | −1.30750942 | 1.10634637 | −0.100582123 | −0.100581527 | −5.96e−7 | 9.35e−7 |
| 5 | 0.00582480431 | 0.908807755 | 0.457315445 | 0.457316279 | −8.34e−7 | 6.50e−7 |
| 6 | 0.250000119 | 1.00614381 | 0.628072739 | 0.628071964 | +7.75e−7 | 7.20e−7 |
| 9 | 1.05906582 | 1.30906582 | 1.18406487 | 1.18406582 | −9.54e−7 | 9.36e−7 |

On tick 5 the [shared displacement and finish](cover_frontier.inc)
can be reconstructed from the recorded FP32 words.

1. The two weighted displacements +1.3133342266082764 and
   −0.19753861427307129 sum to 1.1157956123352051 with zero
   addition remainder.
2. Adding this to the previous high 46.548835754394531 yields
   47.664630889892578 and an addition remainder of 4.76837158203125e−7.
   The previous low 1.0728836059570312e−6 brings the correction to
   1.5497207641601562e−6. Renormalization retains the same high and
   stores that correction in the low word.
3. The field publishes `anchor + high / mass` with anchor −23.375
   and mass 2. The low word survives for subsequent updates. The
   accepted positions sum to 0.91463255882263184, so the independent
   mean is 0.45731627941131592.

A detached C++ replay of the two compensated additions and
renormalization reproduced both stored words and the publication for
all 38 updates of this field in this run. No FP64 motion or alternate
publication enters this comparison.

On tick 5, 7 fit against 9 and 11 against 7. The signed gaps
X(7) − X(9) and X(11) − X(7) were both +0.25. On tick 6,
7/0/1 fit at 0.250000119 against 13. The carry to 7/0 was
+0.0973360538. Only 7/0's fitted displacement of +0.042478323
passed to 7/0/1. Both history updates and all three queued lanes
were accounted for. The observer also flagged tick 9. No required
relationship failed at those flags or later in the window.

## One more field

A separate seed adds membership 3007 (`mV`, group mass 2) to
leaf definitions 3003 and 3004. The declared shares of 7/0,
7/0/1, 9 and 11 are 1, 1, 2 and 1, total 5. The initial sum
is −37.625 and the native X is −7.524999619. The [fixture](live_pin.inc)
keeps 3006, exposures, geometry and poses. Removing only the new
field and its response rows from the initial logs recovered the
original ordered sources and roles in all 360 paired starts.

The additional source row has offset −8.39999962 for 7/0.
The original local response −9/9
becomes approximately −17.4/10. With the parent's +1 fitted carry,
the child requests 0.875 + (−1.74 + 1) ≈ 0.135. This frees its
old position.

With 7 first at 0.5 the first two ticks each took a single pass.
The strict observer stopped after tick 3 at `mS`, with error
+4.77e−7 against 4.32e−7. The separate study continued using
−0.479110718, the published centre. The parent fit at 0.25
against 13 on that tick. The minimum surface gap was zero.

## Attempts and completed ticks

[Per-start results](centre-results.csv) group equal measurements
across the five backends and two layouts by policy. A count of ten
covers each combination once. Each layout, policy and backend ran 18
cases per fixture. Results below count each fresh process once.

| Field set | Mode | Initial refusal and retry | Centre stop | Completed 38 |
|---|---|---:|---:|---:|
| Original | Strict | 260 | 60 | 40 |
| Original | Observe | 260 | 0 | 100 |
| With 3007 | Strict | 0 | 300 | 60 |
| With 3007 | Observe | 0 | 0 | 360 |

On the original fixture the [replay rules](REPLAY.md) still apply.
For each mode, 400 attempts reached 48 passes and 120 stopped at the
changed-fit guard on pass three. The audit compared committed state
after refusal, observation and retry, 780 times per mode. At 0.5
with 9 first its blocker stayed 7/0 while its fit changed from
1.125 to 1. No refused attempt consumed a tick. At the upper start,
7 or 11 first advanced only with replacement, in three passes.
With 9 first all three rules advanced in two passes. Each later
original-field tick took one pass.

With 3007 all starts advanced on both of the first two ticks in one
pass. No replacement was needed. On tick 2 with 7 first, 7/0/1
claimed −1.39724827, placing 11 at −1.64724827. With 11 first,
11 claimed −1.41670871, placing 7/0/1 at −1.66670871. The signed
separation X(11) − X(7/0/1) reversed from −0.25 to +0.25.
Both respected the earlier claim.

All flags were on `mS`. The original 9-first advancing cases
flagged three ticks each, 180 flags in all. With 3007 the 7-first
lower start flagged once and the upper start never flagged.
Both 9-first starts flagged ticks 6 and 7. With 11 first the lower
start flagged 19 times and the upper 22. That makes 2,760 flags
with 3007. The largest absolute error relative to its bound was
3.68 times the bound, in a 9-first extra-field case on tick 6.
Source, dependency, placement, carry, history, wake and queue
checks passed throughout.

### Motion across ticks

For every pair compute X(j) − X(i). The maximum absolute change of
these signed separations between successive frames measures relative
motion. The full set includes isolated body 13. The linked set uses
only the other five bodies, so common translation of those five
cancels. Surface gap is absolute separation minus 0.25. A contact
has exactly zero surface gap. All advancing cases reached a minimum
of zero. The separate observation runs covered 17,480 committed ticks
and 262,200 pair gaps with no overlap.

| Fields | First | Start | Max change on tick 2 | Max change on tick 38 | Linked max on tick 38 | Final contacts | Pending |
|---|---:|---|---:|---:|---:|---:|---:|
| Original | 7 | Upper | 7.68773 | 0.156566 | 0 | 4 | 5 |
| Original | 11 | Upper | 7.75343 | 0.204546 | 0 | 4 | 5 |
| Original | 9 | Upper | 7.94458 | 0.128066 | 0 | 4 | 5 |
| With 3007 | 7 | Both | 6.97191 | 0.238432 | 5.72e−6 | 3 | 5 |
| With 3007 | 11 | Both | 6.70245 | 1.56–1.57e−5 | 1.56–1.57e−5 | 3 | 5 |
| With 3007 | 9 | 0.5 | 6.97191 | 0 | 0 | 5 | 0 |
| With 3007 | 9 | Upper | 6.97191 | 0 | 0 | 4 | 0 |

The original five linked bodies translated together on the final
step. With the extra field and 7 first they were still translating
and changing separation slightly. With 11 first the relative change
was small even against 13. With 9 first the last change was on tick 8.
One history update left a single body pending on tick 9. Selective
evaluation took **two passes within tick 10**, evaluating just 7/0.
All-loaded evaluation took one pass. Both had zero pending work
from tick 10 through 38. These are observations over a finite window.
They establish neither a general settling time nor a general reduction
in motion.

## Cost and regression scope

Times are milliseconds in observation mode. For each process take
the median of `phase tick` over ticks 2–38, excluding observation
and audit, or the median `fit` time of the two refused attempts.
Each table entry is the median of those process medians. Per backend
there are 20 advancing original starts, 72 advancing extra starts,
40 pass-limit refusals and 12 changed-fit refusals with their retries.

| Backend | Original tick | With 3007 tick | 48-pass solve | Changed-fit solve |
|---|---:|---:|---:|---:|
| CPU bulk 1 | 0.474 | 0.295 | 0.141 | 0.137 |
| CPU bulk 2 | 0.454 | 0.254 | 0.137 | 0.126 |
| CPU direct 1 | 0.372 | 0.263 | 0.103 | 0.089 |
| CPU direct 2 | 0.415 | 0.252 | 0.089 | 0.079 |
| CUDA 2 | 0.678 | 0.474 | 1.396 | 0.309 |

Independent readers and regressions overlapped on the host and GPU.
The extra-field sample includes ticks with an empty queue. These
timings describe the measured workload and cannot establish a speed
advantage for either fixture.

The observer adds three FP32 X words per field slot to audit only,
384 bytes per audit with 32 slots. For local bulk this raised the
audit readback from 8,616 to 9,000 bytes. The ordinary observation
remained 1,088 bytes. Direct uses external arrays. There are no new
device cells or tick launches. The read-only study uses the original
motion, search, full-fit replay and one-level feedback.

The unchanged [replay and earlier suites](REPLAY.md#reproduce)
checked 360 replay, 300 blocker and 335 other saved comparisons
against #629. All 140 scheduling and layout comparisons, 40 ordinary
restart boundaries and eight operator boundaries passed. The five
215-hit searches remained reachable. The study rejected a different
fixture, an invalid mode and a checkpoint command. These local runs
cover the requested six bodies and horizon. They do not qualify
larger rosters, longer runs or production use. There is no change
to placement priority, arithmetic, defaults, Warm or ordinary V5.

The assignment changed during an earlier exploratory precision run.
That run was stopped and excluded from the tables. Five interrupted
readers left leases in the original synthetic store. Their fixture,
transaction times and lack of active readers were verified before
release through Warm. Both test stores had zero leases at shutdown.

## Reproduce

Use [the span build](SPAN.md#reproduce) with the pinned #629 parent
and this comparison, prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, LLVM/Clang 15
Release and contraction off. The GPU here was an RTX 3060, driver
617.14. Set absolute paths for `CPU`, `GPU`, `comparison` and a new
private results directory `private`. Provide two separate empty
[Warm fixtures](RESUME.md#operator-entry-point) with schema and
migrations 002 and 003. Supply their connections privately in
`base_connection` and `extra_connection`. Seed each once. Existing
#629 pins can be reused for the base alone. Use fresh output paths.

```bash
set -euo pipefail
umask 077
cd "$private"
unset HCP_SEED_MV HCP_CONTINUITY HCP_REVERSE_SOURCES HCP_CENTRE_STUDY
for fixture in base extra; do
  mkdir "$fixture"
  export HCP_COVER_PINS="$private/$fixture/public"
  export HCP_ROSTER_WRITER="$private/$fixture/writer"
  if [[ $fixture == base ]]; then
    export HCP_WARM_TEST_CONNINFO="$base_connection"
    "$comparison/study.sh" "$CPU" seed
  else
    export HCP_WARM_TEST_CONNINFO="$extra_connection"
    HCP_SEED_MV=1 "$comparison/study.sh" "$CPU" seed
  fi
  for spec in bulk1 bulk2 direct1 direct2 cuda2; do
    build=$CPU
    if [[ $spec == cuda2 ]]; then build=$GPU; fi
    "$comparison/span-centre.sh" "$build" "${spec: -1}" "${spec%?}" "$fixture/$spec" "$fixture"
  done
done
gawk -f "$comparison/span-centre.awk" {base,extra}/*/*.observe > runs.csv
test "$(wc -l < runs.csv)" -eq 721
```

The [driver](span-centre.sh) runs a strict process and a separate
observation process per case. It keeps each strict exit 1 for a
weighted centre in the log and rejects unrelated errors. The
[reader](span-centre.awk) reports strict stops as field@tick and
lists all study flags. The driver sends `tick`, `observe`, then `tick`.
For advancing starts the driver supplies another 36 ticks.
For the exact stop, use the original pins and the following command.
Repeat in a new process with `HCP_CENTRE_STUDY=observe` and 38 ticks
for the longer trace.

```bash
source "$CPU/engine-env.sh"
unset HCP_CONTINUITY HCP_STUDY HCP_SPAN_RETAIN HCP_SPAN_REPLACE HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_CENTRE_STUDY
export HCP_WARM_TEST_CONNINFO="$base_connection" HCP_COVER_PINS="$private/base/public"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
export HCP_PUBLICATION=local HCP_SPAN=1 HCP_SPAN_FIRST=9 HCP_SPAN_CHILD=adjacent
printf '%s\n' tick observe tick tick tick tick | "$CPU/snode_cost" 1 exchange bulk selective save unused full
```

To regenerate the grouped table, run the following in the results
directory. Columns 2 and 3 of `runs.csv` identify backend and layout.
Its last two columns are the per-process solve and tick medians.

```bash
{ head -1 runs.csv | cut -d, -f1,4-25 | sed 's/^/runs,/'
  tail -n +2 runs.csv | cut -d, -f1,4-25 | LC_ALL=C sort | uniq -c | awk '{print $1 "," $2}'
} > centre-results.csv
```
