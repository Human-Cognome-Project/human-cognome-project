# Surface gaps for the isolated byte study

The occupied run reproduced the archived centre positions through tick
64. At that tick the 16 equal-nibble cases had a surface gap of
`0.9997713565826416` nibble units and the 240 unequal-nibble cases had a
gap of `0.9998781681060791`. The unequal-minus-equal difference was
`0.0001068115234375` in both measurements. Both classes had zero spread.
[Experiment assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7811945401)

## Native occupancy

The experiment used the #561 source at `0f23431e` and the same 256 byte
owners, 512 ordered nibble occurrences, exact masses, bound fields and
starting centres as the point run. Each nibble had a one-unit occupied
span in its own scale. Its two facing surfaces were therefore a combined
one nibble unit from the centres. The experiment measured the new run's
completed positions and used `max(0, distance - 1)` for free gap and
`max(0, 1 - distance)` for overlap depth. Both were measured in nibble
units. [Archived point baseline](ISOLATED-NIBBLE-BYTE-GEOMETRY.md#completed-observations)

The opt-in native pass read the two records of each installed byte frame.
It ran after direct-target calculation and before rebuilt addresses,
field reductions and position publication. For the centred collinear
fixture, a penetrating proposal placed the centres at `-0.5` and
`+0.5` in their accepted order. The CPU or CUDA device that advanced
the study also ran this pass. Each backend checked all 256 pairs at
every tick, for 16,384 checks and zero corrections. [Experiment source and reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/tree/9286f91fd38ed23f0043344391cf6a90cf8959a1/research/field/isolated-nibble-occupancy)

Separate close-start fixtures verified the projection. They started
`1.0000019073486328` units apart and reached exactly 1 at tick 1 with
occupancy on both backends. The high-nibble singleton field in `D0`
published the corrected position at the same tick. The table keeps the
proposed overlap separate from the published geometry.

| Case | Point control distance at tick 1 | Proposed overlap depth | Occupied distance at tick 1 | Published free gap |
| --- | ---: | ---: | ---: | ---: |
| DD | 0.9999885559082031 | 0.000011444091796875 | 1 | 0 |
| D0 | 0.999995231628418 | 0.00000476837158203125 | 1 | 0 |

## Paired measurements

Each class's minimum and maximum equal its listed value at every sample.
All gaps are measured from the occupied run and the point columns use the
archived comparison for the same byte and tick.

| Tick | Equal point distance | Unequal point distance | Point difference | Equal occupied gap | Unequal occupied gap | Gap difference |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 2 | 2 | 0 | 1 | 1 | 0 |
| 1 | 1.9999966621398926 | 1.9999983310699463 | 0.0000016689300537109375 | 0.9999966621398926 | 0.9999983310699463 | 0.0000016689300537109375 |
| 2 | 1.999993085861206 | 1.9999964237213135 | 0.000003337860107421875 | 0.999993085861206 | 0.9999964237213135 | 0.000003337860107421875 |
| 3 | 1.9999895095825195 | 1.9999945163726807 | 0.0000050067901611328125 | 0.9999895095825195 | 0.9999945163726807 | 0.0000050067901611328125 |
| 4 | 1.999985933303833 | 1.9999926090240479 | 0.00000667572021484375 | 0.999985933303833 | 0.9999926090240479 | 0.00000667572021484375 |
| 8 | 1.999971628189087 | 1.9999849796295166 | 0.0000133514404296875 | 0.9999716281890869 | 0.9999849796295166 | 0.0000133514404296875 |
| 16 | 1.9999430179595947 | 1.999969720840454 | 0.000026702880859375 | 0.9999430179595947 | 0.9999697208404541 | 0.000026702880859375 |
| 32 | 1.9998857975006104 | 1.999939203262329 | 0.00005340576171875 | 0.9998857975006104 | 0.9999392032623291 | 0.00005340576171875 |
| 64 | 1.9997713565826416 | 1.999878168106079 | 0.0001068115234375 | 0.9997713565826416 | 0.9998781681060791 | 0.0001068115234375 |

The native CPU and RTX 3060 matched all 256 pairs at all nine sample
ticks, including every signed centre-relative offset. The standalone
`DD` and `D0` trajectories matched their batched copies. There were zero
reversed-pair exceptions across 120 pairs, zero surface contacts, and zero
proposed and published overlap in the main batch. Its point and occupied
class contrasts therefore agree exactly at every sample. The comparison
uses the symmetric two-unit starting separation through tick 64.
