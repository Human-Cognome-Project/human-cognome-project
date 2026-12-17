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

## Ordered 0–1 geometry

The follow-up starts all 256 bytes at the same `−1` and `+1` slot
coordinates. Native admission matches each exact unit-mass leaf against
the pinned parent at its ordinal. The two adjacent slots source one
organizer field for their byte. `DD` and `D0` both receive one exact unit
share per slot. The byte centre receives its preferred point with exact
share 2. The definitions stay bound to their respective slots. The native
ledger had 768 occurrences, 256 organizer fields, 512 source rows and
768 receiving rows. [Experiment assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7813084041)

At tick zero the inclusive centre is at 0 with source mass 2. Each
self-excluded peer centre is the other slot's coordinate with remaining
mass 1. At the two-unit start these give cohesion of `2⁻¹⁹` and opposition
of `2⁻²²` along each slot's inward axis. The net displacement moves slot 0
in by `0.0000016689300537109375` at tick 1. Slot 1 moves by the same
amount in the opposite direction. [Native calculation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/e9114b85b5821f06b543c18c70b1e0be7e145370/engine/src/field/live_hierarchy.cpp#L604-L665)

Both modes run the retained FP32 direct-target path with directional
publication and both centroid streams at `dt = 1e-6`. For occupied pairs
the projection places the two centres at `−0.5` and `+0.5` when the
rounded proposal would put the facing surfaces through one another.
The point control advances directly with its rounded positions. The
consecutive trace records the proposal and the published result before
the next tick. Sparse completed-state captures verify the positions,
pinned ordinals, exact receiving shares and organizer fields. [Measured source tree](https://github.com/Human-Cognome-Project/human-cognome-project/commit/e9114b85b5821f06b543c18c70b1e0be7e145370) · [Reproduction and local checks](https://github.com/Human-Cognome-Project/human-cognome-project/pull/565)

### Approach and first contact

On native CPU and RTX 3060 all 256 pairs reached contact at tick 170,639.
The facing surfaces met at the slot plane at 0, with one radius between
each centre and the plane. Each pair held centre separation 1 and surface
gap 0 for 1,362 consecutive completed ticks through tick 172,000, when
the command file issued `quit`. The two backends matched the occupied
trace bit for bit. All 256 assignments and all 120 reversed-value pairs
shared the same signed geometry throughout the occupied run.

The movement below is signed for slot 0. Slot 1's proposal and accepted
movement had the opposite sign at each step. Positions and movement use
nibble units.

| Tick | Occupied slot 0 | Occupied slot 1 | Surface gap | Proposed slot 0 movement | Published slot 0 movement |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 170,636 | −0.5000147819519043 | 0.5000147819519043 | 0.00002956390380859375 | 0.00000667572021484375 | 0.00000667572021484375 |
| 170,637 | −0.5000081062316895 | 0.5000081062316895 | 0.00001621246337890625 | 0.00000667572021484375 | 0.00000667572021484375 |
| 170,638 | −0.5000014305114746 | 0.5000014305114746 | 0.00000286102294921875 | 0.00000667572021484375 | 0.00000667572021484375 |
| 170,639 | −0.5 | 0.5 | 0 | 0.00000667572021484375 | 0.000001430511474609375 |
| 170,640 | −0.5 | 0.5 | 0 | 0.00000667572021484375 | 0 |
| 170,641 | −0.5 | 0.5 | 0 | 0.00000667572021484375 | 0 |
| 172,000 | −0.5 | 0.5 | 0 | 0.00000667572021484375 | 0 |

At first contact the unconstrained proposal was `−0.49999475479125977`
and `+0.49999475479125977`, which would overlap by
`0.00001049041748046875`. After contact the same inward proposal continued
through the final tick. It would overlap by `0.0000133514404296875` per tick.
The published overlap depth was zero throughout.

### Paired point and occupied measurements

Each position pair is listed in slot order. The point distance is the
absolute centre separation. All measurements use nibble units.

| Tick | Point slots 0, 1 | Point distance | Occupied slots 0, 1 | Occupied gap |
| ---: | --- | ---: | --- | ---: |
| 0 | −1, 1 | 2 | −1, 1 | 1 |
| 64 | −0.9998856782913208, 0.9998856782913208 | 1.9997713565826416 | −0.9998856782913208, 0.9998856782913208 | 0.9997713565826416 |
| 1,024 | −0.9981690645217896, 0.9981690645217896 | 1.996338129043579 | −0.9981690645217896, 0.9981690645217896 | 0.9963381290435791 |
| 32,768 | −0.939760684967041, 0.939760684967041 | 1.879521369934082 | −0.939760684967041, 0.939760684967041 | 0.879521369934082 |
| 65,536 | −0.871063232421875, 0.871063232421875 | 1.74212646484375 | −0.871063232421875, 0.871063232421875 | 0.74212646484375 |
| 131,072 | −0.68799889087677, 0.68799889087677 | 1.37599778175354 | −0.68799889087677, 0.68799889087677 | 0.37599778175354004 |
| 165,000 | −0.5354245901107788, 0.5354245901107788 | 1.0708491802215576 | −0.5354245901107788, 0.5354245901107788 | 0.07084918022155762 |
| 170,000 | −0.5042605400085449, 0.5042605400085449 | 1.0085210800170898 | −0.5042605400085449, 0.5042605400085449 | 0.008521080017089844 |
| 170,638 | −0.5000014305114746, 0.5000014305114746 | 1.0000028610229492 | −0.5000014305114746, 0.5000014305114746 | 0.00000286102294921875 |
| 170,639 | −0.49999475479125977, 0.49999475479125977 | 0.9999895095825195 | −0.5, 0.5 | 0 |
| 170,640 | −0.49998801946640015, 0.49998801946640015 | 0.9999760389328003 | −0.5, 0.5 | 0 |
| 172,000 | −0.49069541692733765, 0.49069541692733765 | 0.9813908338546753 | −0.5, 0.5 | 0 |

### Point control through tick 200,000

The point control reached its minimum separation of `0.004195127636194229`
at tick 195,552. The slots crossed at ticks 195,543, 195,544 and 195,553.
The proposal was published directly. The movement column gives its signed
value for slot 0, and slot 1 moved by the opposite amount.

| Tick | Point slots 0, 1 | Point distance | Proposed and published slot 0 movement |
| ---: | --- | ---: | ---: |
| 195,541 | −0.016305115073919296, 0.016305115073919296 | 0.03261023014783859 | 0.00403425469994545 |
| 195,542 | −0.010027561336755753, 0.010027561336755753 | 0.020055122673511505 | 0.006277553737163544 |
| 195,543 | 0.006570123136043549, −0.006570123136043549 | 0.013140246272087097 | 0.0165976844727993 |
| 195,544 | −0.03209248185157776, 0.03209248185157776 | 0.06418496370315552 | −0.03866260498762131 |
| 195,545 | −0.0304720439016819, 0.0304720439016819 | 0.0609440878033638 | 0.0016204379498958588 |
| 195,550 | −0.017844736576080322, 0.017844736576080322 | 0.035689473152160645 | 0.0036217384040355682 |
| 195,551 | −0.012603690847754478, 0.012603690847754478 | 0.025207381695508957 | 0.005241045728325844 |
| 195,552 | −0.0020975638180971146, 0.0020975638180971146 | 0.004195127636194229 | 0.010506127029657364 |
| 195,553 | 0.3772242069244385, −0.3772242069244385 | 0.754448413848877 | 0.3793217707425356 |
| 195,554 | 0.3772124648094177, −0.3772124648094177 | 0.7544249296188354 | −0.000011742115020751953 |
| 195,555 | 0.377200722694397, −0.377200722694397 | 0.754401445388794 | −0.000011742115020751953 |
| 199,999 | 0.3153854012489319, −0.3153854012489319 | 0.6307708024978638 | −0.000016808509826660156 |
| 200,000 | 0.3153685927391052, −0.3153685927391052 | 0.6307371854782104 | −0.000016808509826660156 |

The point command file issued `quit` at tick 200,000 while the separation
was still decreasing. The last 16 ticks measured `0.6307371854782104` to
`0.6312414407730103` nibble units. At the final tick the proposal and
publication each moved the slots inward by `0.000016808509826660156`.
Native CPU and RTX 3060 matched bit for bit through all 200,000 point ticks.
Every assignment shared the same signed slot positions on every tick,
including all three crossings and all 120 reversed-value pairs.
