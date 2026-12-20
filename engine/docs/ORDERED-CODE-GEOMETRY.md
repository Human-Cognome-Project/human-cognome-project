# Ordered UTF-8 code geometry

The study measures folded byte occurrences in two three-byte codes and
two four-byte codes. The one-byte reference is the origin. The extrapolated
two-byte reference has centres at `(-0.5,0,0)` and `(0.5,0,0)` in byte units.
[Geometry assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7818075660) · [Mass-one nibble contact](ISOLATED-NIBBLE-BYTE-OCCUPANCY.md#approach-and-first-contact)

| Width field | Code | Cold address | Ordered bytes | Exact mass |
| --- | --- | --- | --- | ---: |
| `00.00.01.00.04` | U+10AA | `00.00.00.03.Zm` | `E1.82.AA` | 6 |
| `00.00.01.00.04` | U+1000 | `00.00.00.03.X2` | `E1.80.80` | 6 |
| `00.00.01.00.05` | U+1F642 | `00.00.00.1G.Oo` | `F0.9F.99.82` | 8 |
| `00.00.01.00.05` | U+10000 | `00.00.00.10.00` | `F0.90.80.80` | 8 |

The fixture read the ordered parents, unit-mass nibble definitions and
reciprocal width memberships from the retained Cold export. Its definition
pins are the above addresses at snapshot SHA-256
`4408fd55e8884efa6a1b575b7e317aea17bdea922b09fab193cf9f7f65456dc8`.
Repeated bytes have distinct slot occurrences. The width labels identify
their cohorts and carry the stored placeholder naming mass 10. The native
width source rows come from the two folded code bodies. [Retained Cold snapshot](../../data/postgres/snapshots/2026-10-03-encoding-tables/MANIFEST.md#contents) · [Source extraction](https://github.com/Human-Cognome-Project/human-cognome-project/tree/fe2f6bcebceabe909ead67d945ba1d076db9ce6b/research/field/ordered-code-geometry)

## Bound native fields and contact rule

The native readback showed 19 fields and 38 receiving rows. Ten fields
join adjacent slots within a code. Seven fields join corresponding
ordinals within a width. Each of these fields has two mass-2 source rows
and a receiving fraction of 2/2 on each slot. The two width fields act on
the code bodies at 6/6 and 8/8, respectively, with inclusive masses 12
and 16. Every folded byte retains its Cold definition pin.

Poses A and B each start with separated byte centres, a noncollinear triple
and a noncoplanar quadruple. The two code centres in a width start eight
base units apart. The byte span is two base units, and the code-level
scale is four base units. Reported slots use one byte unit and the
mass-weighted centre of the published bytes as their local origin.

The fixture uses directional FP32 direct targets with both centroid
responses at `dt = 1e-6`. The code body's native width response translates
its proposed byte positions. A native pass then checks all intraconstruct
pairs and projects overlaps along the proposed centre-to-centre directions.
Each correction divides the displacement equally and allows `2^-19` base
units for rounding into FP32. The projector checks the represented centres
in FP64 and publishes the resulting code centres before field refresh.
The measurement calls a pair at contact within `2^-19` **byte units** of
zero gap. The recorded surface gaps retain their measured values.
[Measured native source](https://github.com/Human-Cognome-Project/human-cognome-project/commit/fe2f6bcebceabe909ead67d945ba1d076db9ce6b)

## Measurements through tick 48,000

Native CPU and RTX 3060 agreed bit for bit on the proposals, published
positions and projection masks for both starts. All 20 adjacent pairs
entered the contact band and held there through the scripted tick limit.
All 16 nonadjacent pairs stayed clear. Every code still had local motion
at the stop.

The three-byte samples remained bent. Start A ended near 123° at the
middle slot and start B near 101°. The four-byte samples remained
noncoplanar. Their end-to-end distances were about 2.11–2.12 byte units
from A and 1.68–1.69 from B. The runs establish the same contact pattern
from both starts and give two measured shape ranges for the Cold record.

| Start | Code | Final included angle or angles | Final area or volume | Largest final local step |
| --- | --- | ---: | ---: | ---: |
| A | U+10AA | 122.811574° | 0.420229173 units² | 3.725290e-8 |
| A | U+1000 | 123.012247° | 0.419277689 units² | 2.110998e-8 |
| A | U+1F642 | 110.227860°, 109.593565° | 0.147084563 units³ | 3.393288e-7 |
| A | U+10000 | 110.138714°, 108.300706° | 0.148409651 units³ | 4.303960e-7 |
| B | U+10AA | 100.773148° | 0.491188370 units² | 1.866615e-7 |
| B | U+1000 | 100.846405° | 0.491068345 units² | 2.673110e-7 |
| B | U+1F642 | 93.918584°, 102.589145° | 0.149281084 units³ | 2.683797e-7 |
| B | U+10000 | 93.357779°, 102.928392° | 0.148573004 units³ | 2.546329e-7 |

### Completed local coordinates

The axes follow the native frame, with the code centre subtracted.
Coordinates are in byte units and shown to nine decimal places.

| Start | Code | Slot 0 | Slot 1 | Slot 2 | Slot 3 |
| --- | --- | --- | --- | --- | --- |
| A | U+10AA | (-0.877177358, -0.159006914, -0.040839550) | (0.002550125, 0.316472212, -0.040544656) | (0.874627233, -0.157465299, 0.081384207) | — |
| A | U+1000 | (-0.877624273, -0.158864975, -0.047281526) | (0.001780868, 0.316814423, -0.027876377) | (0.875843406, -0.157949448, 0.075157903) | — |
| A | U+1F642 | (-0.939034820, -0.551851869, -0.236840896) | (0.060965896, -0.551848292, -0.236761950) | (0.406717062, 0.386474490, -0.233950071) | (0.471351862, 0.717225671, 0.707552917) |
| A | U+10000 | (-0.934910595, -0.552036166, -0.241411835) | (0.064932048, -0.552039266, -0.223633632) | (0.409550369, 0.386584878, -0.238623410) | (0.460428178, 0.717490554, 0.703668877) |
| B | U+10AA | (-0.759421388, -0.235557874, 0.080151277) | (-0.018173377, 0.373072783, -0.202906360) | (0.777594765, -0.137514909, 0.122755083) | — |
| B | U+1000 | (-0.758377234, -0.241532167, 0.075609669) | (-0.020680825, 0.378270785, -0.192064956) | (0.779058059, -0.136738618, 0.116455287) | — |
| B | U+1F642 | (-0.907768816, -0.024509907, -0.136010970) | (-0.186967224, 0.650233746, 0.022633659) | (0.435677320, -0.011737585, 0.439898391) | (0.659058720, -0.613986254, -0.326521080) |
| B | U+10000 | (-0.901919484, -0.020132661, -0.140349044) | (-0.184344649, 0.654468417, 0.032861540) | (0.432468653, -0.019295573, 0.439782860) | (0.653795481, -0.615040183, -0.332295356) |

### Final pair distances and gaps

The contact column gives the first tick within the reported band. Every
listed contact continued through tick 48,000. An em dash marks a pair
that stayed clear. Distances and signed surface gaps are in byte units.

| Code | Slots | A distance | A gap | A contact tick | B distance | B gap | B contact tick |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| U+10AA | 0–1 | 1.000000465 | 0.000000465 | 22,547 | 1.000000759 | 0.000000759 | 26,413 |
| U+10AA | 0–2 | 1.756063879 | 0.756063879 | — | 1.540729101 | 0.540729101 | — |
| U+10AA | 1–2 | 1.000000947 | 0.000000947 | 26,333 | 1.000001051 | 0.000001051 | 31,633 |
| U+1000 | 0–1 | 1.000000425 | 0.000000425 | 22,678 | 1.000000698 | 0.000000698 | 20,208 |
| U+1000 | 0–2 | 1.757737510 | 0.757737510 | — | 1.541543815 | 0.541543815 | — |
| U+1000 | 1–2 | 1.000001058 | 0.000001058 | 25,379 | 1.000000854 | 0.000000854 | 33,323 |
| U+1F642 | 0–1 | 1.000000718 | 0.000000718 | 17,500 | 1.000001025 | 0.000001025 | 9,975 |
| U+1F642 | 0–2 | 1.640583079 | 0.640583079 | — | 1.461739458 | 0.461739458 | — |
| U+1F642 | 0–3 | 2.119346142 | 1.119346142 | — | 1.684851623 | 0.684851623 | — |
| U+1F642 | 1–2 | 1.000000710 | 0.000000710 | 19,268 | 1.000001063 | 0.000001063 | 21,465 |
| U+1F642 | 1–3 | 1.634226402 | 0.634226402 | — | 1.560743776 | 0.560743776 | — |
| U+1F642 | 2–3 | 1.000000939 | 0.000000939 | 20,995 | 1.000000757 | 0.000000757 | 28,356 |
| U+10000 | 0–1 | 1.000000688 | 0.000000688 | 17,620 | 1.000001082 | 0.000001082 | 13,316 |
| U+10000 | 0–2 | 1.639692814 | 0.639692814 | — | 1.455041383 | 0.455041383 | — |
| U+10000 | 0–3 | 2.109939795 | 1.109939795 | — | 1.676605916 | 0.676605916 | — |
| U+10000 | 1–2 | 1.000000882 | 0.000000882 | 18,382 | 1.000000762 | 0.000000762 | 13,582 |
| U+10000 | 1–3 | 1.621114769 | 0.621114769 | — | 1.564439364 | 0.564439364 | — |
| U+10000 | 2–3 | 1.000000937 | 0.000000937 | 20,578 | 1.000000988 | 0.000000988 | 27,135 |

### Consecutive ticks around first projection

These two windows show the first projection for representative triples
and quadruples. Movement is the maximum over the code’s centroid-relative
slots. Negative proposed gaps are overlap depths with their sign
retained, before native occupancy projection.

| Start and pair | Tick | Proposed gap | Published gap | Proposed motion | Published motion |
| --- | ---: | ---: | ---: | ---: | ---: |
| A U+10AA 0–1 | 22,546 | 2.638383e-6 | 2.638383e-6 | 1.070409e-6 | 1.070409e-6 |
| A U+10AA 0–1 | 22,547 | 1.117243e-6 | 1.117243e-6 | 1.070409e-6 | 1.070409e-6 |
| A U+10AA 0–1 | 22,548 | -4.038960e-7 | 9.758862e-7 | 1.070409e-6 | 1.035163e-6 |
| A U+10AA 0–1 | 22,549 | -6.499774e-7 | 1.062336e-6 | 1.208661e-6 | 1.122961e-6 |
| A U+10AA 0–1 | 22,550 | -5.635268e-7 | 1.148787e-6 | 1.138011e-6 | 1.105959e-6 |
| B U+1F642 0–1 | 9,974 | 4.170956e-6 | 4.170956e-6 | 1.285772e-6 | 1.285772e-6 |
| B U+1F642 0–1 | 9,975 | 1.847090e-6 | 1.847090e-6 | 1.285772e-6 | 1.285772e-6 |
| B U+1F642 0–1 | 9,976 | -4.767760e-7 | 8.884125e-7 | 1.285772e-6 | 8.038259e-7 |
| B U+1F642 0–1 | 9,977 | -1.432856e-6 | 9.627075e-7 | 1.286056e-6 | 8.008681e-7 |
| B U+1F642 0–1 | 9,978 | -1.360869e-6 | 6.925416e-7 | 1.397080e-6 | 8.460686e-7 |

The reproduction records the FP32 starting poses and every consecutive
proposal and publication. [Fixture and reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/pull/569) · [Cold geometry tracking](https://github.com/Human-Cognome-Project/human-cognome-project/issues/568)

## Isolated three-byte thread with before and after opposition

The follow-up used just the three U+10AA bytes and one native field with
inclusive mass 6. Each slot had exact source mass 2 and receiving fraction
2/2. The bent seed had middle angle 169.241242° and adjacent gaps of
`8.4960e-8` base units. All slots advanced from the same previously
published pose each tick. The split fixture used the native inclusive
centre and evaluated each side at its own separation with the retained
FP32 inverse-square response. Both response modes used the sphere projector
described above. One byte span is 2 base units.
[Handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#before-and-after-opposition-in-an-ordered-group)
· [Measured fixture and reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/tree/580850543cba3f034ef00342ae61d5e732e39511/research/field/ordered-code-geometry)

### Side readback

The first tick gave these opposition weights and centres in base units.
Each receiver read the same inclusive group packet. The analysis checked
the exact side masses, their centres, the separate response vectors, and
the combined FP32 displacement at every split tick.

| Receiver | Before mass and centre | After mass and centre |
| --- | --- | --- |
| 0 | — | 4 at (0.995595813, 0.03125, 0) |
| 1 | 2 at (−1.991191626, −0.0625, 0) | 2 at (1.991191626, −0.0625, 0) |
| 2 | 4 at (−0.995595813, 0.03125, 0) | — |

### Bend, loss of contact, and release

Split opposition initially straightened the bent start faster than the
combined-peer control. Both runs lost adjacent contacts after a large
middle-slot step close to straight. On split tick 177 the middle slot
started `0.001107119` base units from the inclusive centre. Its group
pull had magnitude `4.668341` base units and the two side requests were
about `4.77e-7` apiece. The tick published the proposed pose with zero
contact corrections.

| Run | Tick | Middle angle | Gap 0–1 | Gap 1–2 |
| --- | ---: | ---: | ---: | ---: |
| All bent starts | 0 | 169.241242° | 8.4960e-8 | 8.4960e-8 |
| Combined peers | 64 | 170.258158° | 6.7215e-7 | 1.8645e-6 |
| Combined peers | 623 | 179.924472° | 1.8624e-6 | 5.5621e-7 |
| Combined peers | 624 | 41.983590° | 3.581930 | 3.583944 |
| Combined peers | 12,000 | 41.991298° | 3.565814 | 3.567824 |
| Split, free | 64 | 170.757839° | 8.3706e-8 | 1.8611e-6 |
| Split, free | 176 | 179.904850° | 1.1045e-7 | 1.9837e-6 |
| Split, free | 177 | 46.397037° | 3.078551 | 3.075836 |
| Split, free | 12,000 | 46.362882° | 3.060620 | 3.057870 |
| Split, sideways load | 176 | 179.845666° | 1.7133e-7 | 1.9558e-6 |
| Split, sideways load | 177 | 96.927016° | 0.672351 | 0.671426 |
| Split, last loaded tick | 4,096 | 97.387699° | 0.659536 | 0.657965 |
| Split, first released tick | 4,097 | 97.387812° | 0.659533 | 0.657962 |
| Split, after release | 12,000 | 98.288548° | 0.631393 | 0.629848 |

The load added `+2^-15` base units per tick in Z to slot 0's target
through tick 4,096. The load changed the size of the middle-slot jump.
The loaded thread had already lost both contacts before release. Its
angle opened another 0.901° and both gaps narrowed by about 0.028 base
units during the 7,904 released ticks. Both contacts remained open.

### Straight contact control

The straight split start used X coordinates `(-2, 0, 2)`. On tick 1 the
proposals were approximately `(-1.999998808, 0, 1.999998808)`. The pairwise
projector restored both adjacent separations and moved the middle slot to
`x = 3.27825546e-7`. With the native group centre at zero, tick 2 read an
inclusive pull of `-53,243,396` along X and published the middle at
`x = -53,243,400`. The two side vectors were about `4.77e-7` each.
The straight start shows how the sequential contact correction can seed
a displacement that the near-centre inverse-square pull then amplifies.
The measured run establishes a transient straightening tendency and
leaves the stability of straight contact under a symmetry-preserving
contact rule open.

### Backend agreement

Native CPU and RTX 3060 completed 12,000 ticks for each run and produced
identical tick records after the backend header. Every published pair
cleared the overlap check. SHA-256 covers the LF-delimited tick records
from the initial pose through the scripted stop.

| Run | Shared CPU and CUDA SHA-256 |
| --- | --- |
| Combined peers | `7822a94b6aa1270813be032883615de560dbf13575c09386384020e14fd02f01` |
| Split, free | `95126c610cab73162cb31d7f1921dfac5aa5c10eb92b985d9b315251e7230f03` |
| Split, sideways load and release | `4262a0d53c6be182caa7f5ca4ff7d8f09d45b1fedf539be331ba90d5daf1f2a6` |
| Straight split | `ac2bf75b3804494b99b5e5d203bcfccbe713a9c67dd9c75cfa9febc9a9c3d013` |

## Direct placement from binary contact targets

The investigation replayed one native tick from each selected starting pose
on main `3c12e973`. The only triple relationships admitted there were
`0–1` and `1–2`. The comparison uses the published starting poses and
the before/after readings archived from the isolated branch `58085054`.
An independent FP64 reference applies the handoff's binary placement
and positional average to the physical neighbours. Each test sphere
has radius 1, so the target centre separation is 2 base units.
[Handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7843673500)
· [Replay and reproduction](../../research/field/direct-placement/README.md)

### Where each calculation starts

**Ordinary retained tick.** Each receiving row contributes its selected
packet centre. The native numerator sums each row's exact receiving share,
converted to FP32, times the offset from the current position. The divisor
sums the receiving shares. The position contributes the offset origin,
with zero implicit self weight. The row loop has zero parent-level
reductions. An installed moving frame can add its parent's accepted
displacement after the division. The independent-field witness has no
moving frame. Its two triple fields each supply inclusive mass 4 and
weight 2 per receiver. The endpoint divisors are 2 and the middle divisor
is 4. The spans supply the geometric measurement and the binary calibration.
The current centre-target calculation reads only the centres and weights.
[Row loop and frame adjustment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3c12e9739b162435f2dc2704bf1f1a2e3e399534/engine/src/field/live_hierarchy.cpp#L279-L349)

The direct path refreshes its fields from the staged target and commits
rounded XYZ to the existing body record, including coincident XYZ on
distinct records. Both isolated pair controls received
the same centre on their sole row, published two distinct records at
`x = 0`, and completed the tick with a surface gap of `−2`.
[Direct tick phases](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3c12e9739b162435f2dc2704bf1f1a2e3e399534/engine/src/field/tick_execution.cpp#L1048-L1075)
· [XYZ publication](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3c12e9739b162435f2dc2704bf1f1a2e3e399534/engine/src/field/tick_execution.cpp#L680-L723)

**Isolated split fixture.** This branch binds one group with inclusive
mass 6. Slot 0 reads slots 1 and 2 at their mass-4 midpoint. Slot 2
reads slots 0 and 1 at the reciprocal mass-4 midpoint. Slot 1 reads
each neighbour at mass 2. The inverse-square response uses each
centre separation and mass in base units. The fixture forms a proposal from the beginning
of tick position plus the inclusive pull minus the populated side
responses. Its group centre is refreshed from the three members. The
fixture sends the completed proposal through directional rounding and
the sequential overlap projector, which uses the two-base-unit span to
offset overlapping pairs and check separation.
[Field selection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/580850543cba3f034ef00342ae61d5e732e39511/research/field/ordered-code-geometry/study.cpp#L357-L374)
· [Side and proposal calculation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/580850543cba3f034ef00342ae61d5e732e39511/research/field/ordered-code-geometry/opposition.cpp#L23-L99)
· [Projector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/580850543cba3f034ef00342ae61d5e732e39511/research/field/ordered-code-geometry/projection.cpp#L83-L117)

### Binary and positional reference

Two pairs start centred on the fixed study origin. The raw targets close
their full gap and preserve the mass-weighted centre at zero. Averaging
one raw target with one full-mass self position halves the gap from 6
to 3, then to 1.5 on the next tick. Using the raw target pair as a
touching seed produces zero displacement.

| Masses A, B | Starting X | Raw contact targets X | With self, tick 1 X | With self, tick 2 X |
| --- | --- | --- | --- | --- |
| 1, 1 | (−4, 4) | (−1, 1) | (−2.5, 2.5) | (−1.75, 1.75) |
| 3, 1 | (−2, 6) | (−0.5, 1.5) | (−1.25, 3.75) | (−0.875, 2.625) |

A separate fixed whole-point check moves the member from X 4 to 2
and then 1. The origin receives proposals of 2 and 1 and accepts
zero both times. The parent calculation uses +3 and −1 at one level.
Their sum gives level target +2 from X 0. The level and the self
position each contribute one full mass and give request +1.

For the triple's binary reference, the middle averages its mass-2
self and two mass-2 whole-neighbour targets. The endpoint divisor is
4 and the middle divisor is 6. Every reference request in these
controls cleared the continuous sphere fit check with zero occupancy
offset. The fallback count was zero for these reference cases.

### Matched triple poses

The first difference is already present on tick 1. For the initial
bent middle slot, the ordinary adjacency targets were
`(±0.995595813, 0.03125, 0)`. Binary placement gave the two middle
targets `(±4.22929e-8, 0.1249999960, 0)`. Its full self plus those
two whole contributions requested `(0, 0.1249999973, 0)`. The split
fixture requested Y `0.1246338785` and the projector added
`6.7055e-6` to the middle's rounded Y. At straight tick 1 the
binary targets left all slots at contact. The isolated projector
added `3.2783e-7` along X to the middle of its symmetric proposal.

| Archived start and following tick | Calculation | Middle angle | Gaps 0–1 and 1–2 |
| --- | --- | ---: | --- |
| Bent, tick 1 | Ordinary native | 180.000000° | −1.004404, −1.004404 |
| Bent, tick 1 | Binary reference | 169.241243° | 6.3471e-8, 6.3471e-8 |
| Bent, tick 1 | Isolated split | 169.261741° | 3.5088e-7, 1.9511e-6 |
| Bent, tick 177 | Ordinary native | 180.000000° | −1.000000, −1.000000 |
| Bent, tick 177 | Binary reference | 179.904850° | 3.9505e-7, 1.1756e-6 |
| Bent, tick 177 | Isolated split | 46.397037° | 3.078551, 3.075836 |
| Straight, tick 1 | Ordinary native | 180.000000° | −1, −1 |
| Straight, tick 1 | Binary reference | 180.000000° | 0, 0 |
| Straight, tick 1 | Isolated split | 180.000000° | 1.9968e-6, 8.6427e-7 |
| Straight, tick 2 | Ordinary native | 180.000000° | −0.999999, −0.999999 |
| Straight, tick 2 | Binary reference | 180.000000° | 1.3088e-6, 8.3695e-7 |
| Straight, tick 2 | Isolated split | 0.000000° | 53,243,396, 53,243,400 |

At bent tick 177 the two binary middle targets were approximately
`(−6.342e-7, −0.0613959954, 0)` and
`(4.129e-7, −0.0613959961, 0)`. With the previous position
`(−5.789e-7, −0.0613959953, 0)`, their average requested
`(−2.667e-7, −0.0613959956, 0)`. The archived split reading
placed the middle's inclusive centre `0.001107119` away and requested
Y `−4.72973537`. At straight tick 2 the binary request for the middle
was X `1.3908e-7` while the split published X `−53,243,400`.
The archived projector made zero occupancy offsets at both of
these large steps. Those steps entered in target formation.

### Smallest change indicated

The next native witness can form the two mass-biased contact targets for
one real adjacent pair from the same beginning-of-tick positions and
occupied spans. Feed those targets and one explicit self contribution
to the retained positional average. This tests a touching pair and the
unequal pair before generalizing the field. A binary span and reaction
rule for a fixed group or virtual side barycentre still need definition.
The address grid, contested-placement order, coincidence direction and
continued-contact fine-bit rule remain open. The reference's fit check
covers only its independently clear requests.

### Native physical pair and self contribution

The follow-up on main `d21ea864` formed both contact targets in one
native FP32 kernel. Both targets used the same beginning-of-tick
positions, exact source masses and occupied radii. Each occupied
radius was 1, so the required separation was 2 base units. From a
defined axis A to B, the kernel computed the gap and moved each
raw target by its share of that gap, using the other slot's fraction
of the total mass. This is the barycentre-preserving binary
calculation from the handoff.
[Native target generator](../../research/field/direct-placement/pair_targets.cpp)
· [Focused handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation)

Two radius-zero point carriers supplied the raw targets through
preferred-point packets in the prepared fixture. Each physical slot
also read its own singleton packet. The retained row loop received
exactly one self and one target at the full mass of the receiver.
The denominators were `(2, 2)` for equal masses and `(6, 2)` for 3:1
masses. The point carriers were excluded from the physical barycentre
and gap measurements. Each control advanced two ticks in the same
installed study. The native target generator recomputed the targets
from tick 1's published coordinates and confirmed that the existing
point packets supplied the same targets for tick 2.
[Prepared fixture and readback](../../research/field/direct-placement/trace.cpp)

| Control | Start X | Raw targets X | Request and publication, tick 1 X | Request and publication, tick 2 X | Surface gaps, start → tick 1 → tick 2 |
| --- | --- | --- | --- | --- | --- |
| Equal masses | (−4, 4) | (−1, 1) | (−2.5, 2.5) | (−1.75, 1.75) | 6 → 3 → 1.5 |
| 3:1 masses | (−2, 6) | (−0.5, 1.5) | (−1.25, 3.75) | (−0.875, 2.625) | 6 → 3 → 1.5 |
| Touching 3:1 masses | (−0.5, 1.5) | (−0.5, 1.5) | (−0.5, 1.5) | (−0.5, 1.5) | 0 → 0 → 0 |

The input, raw-target and published physical barycentres were
`(0, 0, 0)` throughout. The raw targets had zero surface gap on
each tick. All requested positions reconstructed from the native
receiving rows matched the actual publications exactly. The
published poses fit at each step with zero occupancy offset.
The earlier centre-target pair controls published coincident
centres on the first tick. [Current-path baseline](#where-each-calculation-starts)

Native CPU and RTX 3060 matched on all six tick records. Every
control stopped at its scripted tick limit of 2. This witness covers
the physical pair with a defined axis and clear targets. Contested
occupancy and the span and matching reaction of aggregate fields
remain open. [Reproduction and trace digest](../../research/field/direct-placement/README.md#native-physical-pair)

### Changing targets on physical neighbour links

The follow-up on the reviewed #574 head `c428c0c8` prepared three
mass-2 byte slots and two physical links, `0–1` and `1–2`. Each slot
had an occupied radius of 1 base unit. Each link declared the
resulting span of 2. The retained physical-neighbour motion mode
reads both full-mass sources directly from the accepted XYZ array.
The same native binary calculation forms the targets for both
receivers. The prepared row loop accumulates one full-mass target
per link and adds the self mass once to each slot's divisor. Only
the three physical particles participate in this fixture.
[Native pair calculation](../src/field/physical_pair_target.h)
· [Retained target and publication](../src/field/live_hierarchy.cpp)
· [Reproduction](../../research/field/direct-placement/README.md#changing-physical-neighbour-targets)

The first link starts touching. The middle slot reads its current X
from that link and from self, both with full mass. It also reads the
other link's target at X `0.5`. The divisor is 6, so the middle
requests X `−0.5`. The outer slots each have divisor 4. At tick 2
the middle reads X `−0.75` and `0.375` from the two links, plus
self at `−0.5`. The native FP32 request and the publication both
give X `−0.291666687`.

| Tick | Starting X by slot | Raw X targets 0–1 | Raw X targets 1–2 | Requested and published X by slot | Published gaps 0–1, 1–2 |
| --- | --- | --- | --- | --- | --- |
| 1 | (−3, −1, 4) | (−3, −1) | (0.5, 2.5) | (−3, −0.5, 3.25) | (0.5, 1.75) |
| 2 | (−3, −0.5, 3.25) | (−2.75, −0.75) | (0.375, 2.375) | (−2.875, −0.291666687, 2.8125) | (0.583333313, 1.104166687) |

Both target pairs on tick 2 came from tick 1's published geometry.
Each binary target pair preserves its own barycentre. The middle
slot averages two links while each outer slot averages one. The
physical chain barycentre moved from zero to X `−0.083333333`
and then `−0.118055562` in the fixed study frame. The initially
touching link opened as the other link moved the middle slot.

Native CPU and RTX 3060 produced identical measurements, and
selective and all-loaded ticking agreed. Dirty physical links
schedule both receivers because a pair can change its targets
while preserving its published centroid. The represented
positions fit both links without any occupancy offset. All runs
stopped at the scripted tick limit of 2. Contested occupancy and
virtual group spans and reactions remain open.

### Centroid self contribution across one enclosing boundary

The three-byte neighbour trace at `091d901c` supplies the direct-member
transition on tick 1. Three members of mass 2 move from X
`(-3, -1, 4)` to `(-3, -0.5, 3.25)`. Their exact barycentre
displacement is `-1/12` base unit along X. The replay admits each
snapshot in its own fixed local frame and reads the selected native
field packet. Both packets have mass 6. A strict FP32 kernel converts
their centre difference to the enclosing frame in matching axes and
adds it to the centroid's enclosing start position.
[Pinned member trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/091d901c8005d801aa77fd1e15a3ec0d2eb2ba26/engine/docs/ORDERED-CODE-GEOMETRY.md#changing-targets-on-physical-neighbour-links)
[Composition rule](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#composition-scale-and-the-construct-origin)

The enclosing prepared tick reads two preferred point packets for its
mass-6 receiver. One carries the centroid's computed self target and
one carries a supplied whole-particle target. Each row has exact
receiving weight 6, giving denominator 12. The table reports X in
the respective frame, with displayed decimals rounded. The readbacks
have zero Y and Z components.

| Case | Local member centre before → after | Scale | Enclosing displacement | Enclosing start | Self target | Whole target | Enclosing request → publication |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Measured transition | 0 → −0.083333254 | 1 | −0.083333254 | 4 | 3.916666746 | 6 | 4.958333492 → 4.958333969 |
| Shifted snapshots, scaled | 1 → 0.916666746 | 2 | −0.166666508 | 8 | 7.833333492 | 12 | 9.916666985 → 9.916667938 |
| Balanced snapshots | 1 → 1 | 1 | 0 | 4 | 4 | 6 | 5 → 5 |

Shifting both snapshots exposes the difference between a biased centre and
its change. The balanced control retains the starting self target with
a nonzero member centre, while the whole-particle target still moves the
centroid. Each member snapshot verifies its local origin at `(0, 0, 0)`.
The trace maps the member coordinates into the enclosing frame using the
start and published centroid positions. Every enclosing case stops after
one scripted tick.

Native CPU and RTX 3060 agreed on every reported value, including the
difference between the request reconstructed from native rows and the
actual publication. This is a snapshot replay of one boundary with
prescribed whole-particle targets. The native live hierarchy's scheduling
of successive boundaries remains open.
[Handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#the-centroids-self-contribution-one-level-up)
[Reproduction and trace digest](../../research/field/direct-placement/README.md#centroid-self-at-the-enclosing-frame)

### Centroid self across live child publications

A retained child frame runs the same two physical neighbour links
as the three-byte trace. The three direct members have mass 2 each.
The driver advances the child, reads its accepted local coordinates,
and reduces the previous and completed poses in native FP32. At
unit scale in matching axes the centre difference is the change in
enclosing units. The child local origin remains `(0, 0, 0)`.
[Native neighbour source](https://github.com/Human-Cognome-Project/human-cognome-project/blob/091d901c8005d801aa77fd1e15a3ec0d2eb2ba26/engine/docs/ORDERED-CODE-GEOMETRY.md#changing-targets-on-physical-neighbour-links)
[One-boundary readback](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c33cc16fd2a21bb0aa80112ef216d5e2cf83f3c8/engine/docs/ORDERED-CODE-GEOMETRY.md#centroid-self-contribution-across-one-enclosing-boundary)

The enclosing fixture retains the same centroid claim throughout.
A prepared source replacement refreshes the radius-zero carrier
for `x + Δmembers` before each tick. The other carrier supplies
the whole target at X = 6. The native response ledger contains one
row of weight 6 from each carrier, with divisor 12. The request is
reconstructed from those rows and checked against the published pose
after applying the retained position rounding rule. All coordinates
below are X and displayed decimals are rounded.

| Enclosing tick | Child publications read | Local centres before → after | Member shift | Enclosing start | Self target | Request → publication |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 1 | 0 → 1 | 0 → −0.083333254 | −0.083333254 | 4 | 3.916666746 | 4.958333492 → 4.958333969 |
| 2 | 1 → 2 | −0.083333254 → −0.118055582 | −0.034722328 | 4.958333969 | 4.923611641 | 5.461805820 → 5.461805344 |
| 3 | 2 → 2 | −0.118055582 → −0.118055582 | 0 | 5.461805344 | 5.461805344 | 5.730902672 → 5.730902672 |

Enclosing tick 2 starts at the first publication and uses the
second child displacement, about `−5/144` base unit. The driver
holds the child at its second publication for tick 3. The enclosing
centroid has already translated, but the two local member snapshots
are identical and the self target equals the enclosing start.
Only the supplied whole target moves it during that tick.

Native CPU and RTX 3060 agreed on all three records. Both child
transitions reproduced the physical-neighbour run. Enclosing tick 1
reproduced the earlier replay's self target, request and publication.
Both prepared fixtures stayed installed through their scripted
stops at child tick 2 and enclosing tick 3. The experimental driver
sequences one boundary with two Harness instances. Successive
boundaries in the live composed hierarchy remain open.
[Handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation)
[Reproduction and trace digest](../../research/field/direct-placement/README.md#live-centroid-self)
