# Early geometry of isolated ordered bytes

All 256 ordered bytes moved inward through tick 64. The 16 equal-nibble
cases followed one trajectory, and the 240 unequal cases followed another.
The equal-nibble cases closed faster. All sampled gaps stayed positive.
Native CPU and RTX 3060 agreed on every captured position and separation.
[Experiment assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7810816452)

## Fixture and isolation

The fixture constructed `00` through `FF` using
`letter_fixture::Fixture::byte` on #561 at `0f23431e`. It used 16 shared
nibble definitions and fixed fixture revision pins for the batch and
singleton runs. Each case declared its own pair of primary comparison
levels with physical units of 2 for the byte and 1 for the nibbles. The
parts selection exposed the byte of exact mass 2 and two distinct nibble
occurrences of exact mass 1 at ordinals 0 and 1.
[Encoding-floor fixture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/0f23431e0b42a30919ce211f4e5e649e572cb804/engine/tests/letter_projection_fixture.h)

The prepared admission input placed every byte centre at the origin,
the high nibble at `(-1,0,0)`, and the low nibble at `(1,0,0)`, in base
units. The fixture used `retained_population_submission` with composed
organizers and then `run_live_study`. It ran the ordinary retained FP32
direct-target tick with bulk transfers, both centroid streams, directional
rounding, two CPU workers and a configured `dt` of `1e-6`.
Clang 15 Release linked Taichi `a94a9eb3`.
[Admission and tick driver](https://github.com/Human-Cognome-Project/human-cognome-project/blob/0f23431e0b42a30919ce211f4e5e649e572cb804/tools/viewport/native/live_study_runner.cpp)

The native captures contained 768 distinct live particles, 1,504 fields,
1,792 exact participation rows and 512 frame links. All 256 outer anchors
occupied the same outer cell. Each field's contributors belonged to one
byte and every organizer owned precisely its two nibble paths. The two
nibbles in each equal case shared their local value field. The unequal
cases had two local value fields. The separately admitted `DD` and `D0`
singletons matched their batch trajectories exactly at all nine samples on
both backends.
[Native field selection and frame binding](https://github.com/Human-Cognome-Project/human-cognome-project/blob/0f23431e0b42a30919ce211f4e5e649e572cb804/engine/src/assembly/structural_admission_plan.cpp)

## Completed observations

All byte centres stayed at `(0,0,0)`. In the table the high nibble's X
offset is the negative of the displayed low-nibble offset. Both Y and Z
offsets were exactly zero. For each class, the minimum and maximum
separations both equal the listed raw distance in base units.

| Completed tick | Equal low X | Equal distance | Unequal low X | Unequal distance |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 1 | 2 | 1 | 2 |
| 1 | 0.9999983310699463 | 1.9999966621398926 | 0.9999991655349731 | 1.9999983310699463 |
| 2 | 0.999996542930603 | 1.999993085861206 | 0.9999982118606567 | 1.9999964237213135 |
| 3 | 0.9999947547912598 | 1.9999895095825195 | 0.9999972581863403 | 1.9999945163726807 |
| 4 | 0.9999929666519165 | 1.999985933303833 | 0.9999963045120239 | 1.9999926090240479 |
| 8 | 0.9999858140945435 | 1.999971628189087 | 0.9999924898147583 | 1.9999849796295166 |
| 16 | 0.9999715089797974 | 1.9999430179595947 | 0.999984860420227 | 1.999969720840454 |
| 32 | 0.9999428987503052 | 1.9998857975006104 | 0.9999696016311646 | 1.999939203262329 |
| 64 | 0.9998856782913208 | 1.9997713565826416 | 0.9999390840530396 | 1.999878168106079 |

All 120 reversed pairs had exactly zero difference in signed offsets by
ordinal and in separation at every sample. There were no exceptions to the
class trajectories. The earliest-to-latest observations contained zero
exact within-byte coincidences. The equal-nibble trajectory applies to
`00`, `11`, `22`, `33`, `44`, `55`, `66`, `77`, `88`, `99`, `AA`,
`BB`, `CC`, `DD`, `EE` and `FF`. The unequal-nibble trajectory applies to
every other byte. This table preserves all 4,608 backend, byte and tick
measurements in their two observed classes.

## First tick

At the high nibble in `DD`, the native response inspection recorded two
unit receiving shares with inclusive source mass 2 and X displacement
`+1` in each. In `D0` the byte field supplied the same input and the
singleton value field supplied a unit receiving share with source mass 1
and zero displacement. Applying the current inverse-square inclusive and
peer terms to these centered starts gives an inward X increment of
`7 × 2^-22` before averaging in each of the paired fields. The equal case
therefore moved `7 × 2^-22` inward on tick 1, and the unequal case moved
`7 × 2^-23` inward. Both increments agree exactly with the published
first-tick positions.
[Native centroid response](https://github.com/Human-Cognome-Project/human-cognome-project/blob/0f23431e0b42a30919ce211f4e5e649e572cb804/engine/src/field/live_hierarchy.cpp#L604-L665)

The sample ends at tick 64 for the symmetric two-base-unit start. The proposed
occupancy rule would give each occurrence a span of one unit at its own scale
and prevent full overlap. That rule calls for a separate experiment.
[Updated experiment assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7810816452)
