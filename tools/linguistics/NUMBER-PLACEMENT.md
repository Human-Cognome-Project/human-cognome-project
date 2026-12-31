# What the Number correction changed in placement

[Follow the same relationships over 1,000 folded ticks](FOLDED-WINDOWS.md) with two starts and three claim orders.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/126ff21941bedcc05fa4894f113f98e1755bf22d/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Offline comparison](compare-placement.mjs) · [Measurements and Warm references](placement-trace.txt)

**For the PoC, show the shared Number read alongside the decimal read
on #658.** Start with English and Persian sevens, then open them. Their
forms and systems differ, yet each devotes one eighth of its folded
response to Number. French ² reads Number without reading decimal digit.
French A reads neither. Show the requested position and the resulting
placement separately. The additional read was visible in every affected
request. The mean distance after placement changed little for the 220
new contributors, and the direction of that change varied across ticks.

## Extended catalogue, 3,165 presentations

All pairs below run from [#657](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3ffc46546f595eed796d94cc900604440746c6db)
to [#658](https://github.com/Human-Cognome-Project/human-cognome-project/commit/ad88e6e173dbf24eb348e4f8f955419d7733eed0).
Only Number gained rows. Starting poses, masses, spans, keys, paths and
exposures matched. No simulation was restarted for this analysis.

**Distance** is the arithmetic mean of individual Euclidean distances
to the mass-weighted centre of the same 235 contributors in each frame,
including their own shares. We use #658's contributor paths and weights
in both arms. For the request column we compute that centre from all
requested poses before occupancy. For placement we use the captured
poses. The centre moves with each set of points. The last column instead
measures the distance between each presentation's two achieved positions
in the matched frame. Units are the study's endpoint units.

| Number read | Count | Start | Requested distance | Placed distance, tick 1 | After restart, advance and refold tick | Mean tick 1 position difference |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Gained | 220 | 32.993 | 5.266 → 4.601 | 25.113 → 25.157 | 25.746 → 25.940 | 0.842 |
| Already present | 15 | 38.739 | 10.604 → 10.171 | 38.948 → 40.094 | 38.999 → 39.072 | 2.081 |
| Absent | 2,930 | 33.562 | 6.983 → 6.986 | 27.765 → 27.775 | 27.672 → 27.777 | 0.016 |

### First folded request

The [native publication and motion calculation](../../engine/src/field/composed_kernels.cpp#L450-L513)
accumulates centre offsets from the first contributing position in FP32.
Reconstructing each centre in source order matched every recorded
component exactly. For a folded body at **x** the displacement is the sum
of **w(c − x)** across its captured reads divided by the sum of **w**.
Here **c** is the field centre and **w** the exact read numerator. All
folded reads were source reads. The check follows the native reverse link
order, adds the FP32 displacement to the starting pose, then applies
[one-bit rounding](../../engine/src/field/numeric_ir.h#L35-L43) once.
Requests are reconstructed. Achieved positions are observations.

Number changed from 15 sources of weight 60 centred at
(1.0582, 6.0317, 6.6660) to 235 of weight 540 centred at
(−1.2062, 0.4168, 0.1915). Decimal stayed at 233 of weight 532 centred
at (−1.0449, 0.4837, 0.3175). The new read shifts the previous ideal
target one eighth toward the new Number centre for 200 Latin digits
(2/16) and 20 extended Arabic-Indic digits (4/32). The prior members
respond to the change in centre at 4/32 for 13 digits and 4/24 for two
superscripts. This linear estimate using the previous rounded target was
within 0.00000476 units of the reconstructed request. Mean requested
step length for the 220 rose from 27.938 to 28.566. Mean achieved step
length fell from 12.132 to 12.003.

| Example | Total read weight | Request difference | Tick 1 position difference | Tick 1 distance to the matched centre | Restart branch refold position difference |
| --- | ---: | ---: | ---: | ---: | ---: |
| English 7 | 14 → 16 | 0.548 | 0.035 | 14.745 → 14.805 | 0.043 |
| French 7 | 14 → 16 | 0.317 | 0.048 | 32.175 → 32.107 | 2.346 |
| Persian ۷ | 28 → 32 | 0.766 | 0.044 | 38.754 → 38.438 | 1.286 |
| Arabic ٧ | 32 → 32 | 1.108 | 0.385 | 46.514 → 46.276 | 0.385 |
| French ² | 24 → 24 | 1.477 | 0.147 | 44.706 → 44.784 | 2.079 |
| French A | 14 → 14 | 0 | 0 | 28.497 → 28.174 | 0.003 |

### Occupancy and exposure

In each arm 3,116 requests intersected a held full span, including all
235 Number participants. All 49 clear requests landed as requested.
Of the 220 new readers, 116 ended closer to the matched centre, with a
median paired position difference of 0.064. The larger mean reflects
a few much larger movements. French A had an identical first request
and placement. Its distance changed because the reference centre moved.

All 2,930 nonreaders had identical first requests. Fourteen landed
differently. For 13, a pose achieved in one arm would intersect an earlier
claim in the other. The first was Arabic U+003B at entry 2911. Its old
pose would hit Greek 8 at 2755 in #658. Its two placements differed by
35.062 units. The remaining case was English U+007E at 2972, differing
by 0.000003815 units. A different exit past Greek 6 at 2753 led to a
different last rounding step at 2438. The [contact check](compare-placement.mjs)
reproduced both positions exactly for all fourteen from their requests
and the captured held spans, following the [native ray test](../../engine/src/field/composed_kernels.cpp#L135-L220).
No first-tick discrepancy remains unexplained in these checks.

The captures opened English and French A then English, French and
Persian sevens, ticking after each. Each opened symbol has one endpoint
in this profile. We follow that endpoint's path and count its share once.
In #658 Number kept 235 sources and gained three contextual parent reads,
reaching 238 reads. #657 kept 15 sources and reads. Decimal reached 236
reads on 233 sources in both. All five openings were saved at tick 6.
Fresh processes recovered 3,170 poses and 4,299 fields per study against
their own Warm pins. After one advance the new readers' mean distance
was 24.911 → 24.873. Both processes refolded all five, then ticked. The
original live branch refolded without that extra advance and gave
25.817 → 25.753. These are distinct histories. Later differences include
moving centres, exposure and occupancy. A single correction cannot be
assigned a constant clustering effect from these traces.

## Separate #655 reference, 2,907 presentations

[Three original publications](https://github.com/Human-Cognome-Project/human-cognome-project/commit/385c5adce5ccd0f75588129dd71fe4eafbdb2d96)
share their own starting poses. The same measure now uses the 200 common
decimal contributors of total weight 420 for every column. The system
centres use 190 Latin digits of weight 380 and ten extended Arabic-Indic
digits of weight 40. Their weighted combination gives the shared centre
within FP32 precision. The numerical values in this section apply only
to this roster.

| Mean distance | Uses | Add systems | Also add shared decimal |
| --- | ---: | ---: | ---: |
| Digits at start | 32.489 | 32.489 | 32.489 |
| Digits at request | 13.070 | 10.913 | 9.354 |
| Digits placed at tick 1 | 26.168 | 25.300 | 24.975 |
| Digits after three openings and restore | 25.356 | 25.047 | 25.351 |
| Digits after advance and refold tick | 25.665 | 25.034 | 25.158 |
| Other 2,707 at tick 1 | 27.266 | 27.301 | 27.304 |

The system read supplied one sixth and the common read one seventh.
Both additions changed all 200 digit requests. None of the other 2,707
changed its own request or placement on the first tick. English and
French 7 went from read weight 10 to 12 to 14. Persian ۷ went from 20
to 24 to 28. French A stayed at 14. At tick 1 the Latin digits' mean
distance to their own system centre fell from 25.597 to 24.595 to 24.247,
while the ten extended Arabic-Indic digits went from 35.874 to 37.438
to 37.510. For a visible aggregate comparison, the first systems
addition showed the largest reduction here. The smaller group cautions
against interpreting that mean as a rule. The [trace](placement-trace.txt)
includes the examples, contextual reads, tick 4 saves and both refold
branches. No settling or device comparison was attempted.

## Repeat from the private captures

Use Node 24 and the locked viewport dependencies. Set absolute paths
`prior` and `a` to the [#657 replay](SHARED-AS.md#reproduce) and
[#658 correction](SHARED-AS.md#repeat-the-correction) output directories.
Set `d` to the [#655 directory](DECIMAL-FUNCTIONS.md#replay). Each must
retain its own study, declarations, context, ordinary logs, V5 and fresh
restart. The trace records the selection and revision UUIDs of the
isolated studies. Keep raw files and connection details private.

```bash
set -euo pipefail
repo=$PWD
t=tools/linguistics
verify_capture() {
  (cd "$2/ordinary-run" && cmp expanded.v5 fresh/expanded.v5 && node "$repo/tools/viewport/tests/check-selected-symbols.mjs" "$1/study.json" "$2/profile.json")
}
for stage in uses systems shared; do
  echo "$stage"
  verify_capture "$d/$stage" "$d/$stage-run"
done
for root in "$prior" "$a"; do
  echo "covered"
  verify_capture "$root/covered" "$root/covered-catalogue"
done
node "$t/compare-placement.mjs" "$prior" "$a" "$d"
```

The [frame verifier](../viewport/tests/check-selected-symbols.mjs)
checked 32 frames in each extended study and 22 per #655 publication,
including field inventories, revisions, edit survivors, span clearance
and fresh restore. Smallest gaps were nonnegative. The comparison checks
folded declaration hashes against the published traces, matches by key
and occurrence path with identical entry order, and compares all declared
states. The paired starts matched exactly. A different starting frame
fails this matched comparison and would require a separately labelled
common-frame estimate. No seed, geometry, solver or retained data changed.
