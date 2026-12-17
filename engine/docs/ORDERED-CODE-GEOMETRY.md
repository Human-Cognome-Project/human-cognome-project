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
