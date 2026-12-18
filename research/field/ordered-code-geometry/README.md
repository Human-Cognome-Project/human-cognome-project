# Ordered three- and four-byte code geometry

The sample uses U+10AA and U+1000 in `Three-Byte Codes`, and U+1F642 and
U+10000 in `Four-Byte Codes`. `cold-sample.tsv` holds the required rows of
the retained Cold export. It retains the ordered parent IDs, both directions
of the width memberships, and the leaf definitions needed to verify the folded
byte masses. The snapshot has addresses and masses. Its checked SHA-256 pins
these source definitions. [Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7818075660) · [Cold export](../../../data/postgres/snapshots/2026-10-03-encoding-tables/MANIFEST.md)

One byte unit is two base units. The reference offsets are the origin for
one byte and `(-0.5,0,0)`, `(0.5,0,0)` for the extrapolated two-byte contact
pair in byte units. The measured starts have separated, noncollinear triples
and noncoplanar quadruples. The two code centres in each width start eight
base units apart. Poses A and B use different internal angles.

The fixture admits one native field per adjacent pair in each code. It also
admits the ordinary code-width participants and one comparison per slot
within that width. The code bodies contribute their masses of 6 or 8 to
the width field. For adjacency and same-ordinal comparisons each byte
contributes its full mass of 2. The readback checks the native record,
ordinal, receiving fraction and inclusive field mass. The width labels
identify the cohorts and have no source rows in the study.

The retained FP32 direct-target tick reads both centroid streams and uses
directional rounding. The small sample uses all-loaded refresh. Between the
native target and field-refresh phases, a fixture-only pass applies the width
translation to the byte proposals. It projects intraconstruct sphere
contacts along the proposed centre-to-centre directions, dividing the
correction equally between the two bytes. It then publishes the code's
equal-mass centroid in time for the width-field refresh. The projection's
geometry check uses FP64 on the executing backend and validates the final
FP32 positions before publication. A correction uses a `2^-19`-base-unit
allowance for coordinate rounding. The trace distinguishes projection from
the measured surface gap. The analysis counts held contact within twice
that allowance in the same units.

## Reproduction

Use the retained CUDA-enabled viewport build and run the CUDA poses in
succession on a device with room for one runtime context. The two starts
use the same 48,000-tick schedule. The trace records every proposed and
published pose and the pairs projected in each tick.

```bash
bash extract-sample.sh "$COLD_EXPORT" > "$EVIDENCE/cold-sample.tsv"
cmp cold-sample.tsv "$EVIDENCE/cold-sample.tsv"
cmake --build "$BUILD" --target viewport_ordered_code_geometry
source "$BUILD/engine-env.sh"
for backend in cpu cuda; do
  for pose in A B; do
    "$BUILD/viewport/viewport_ordered_code_geometry" cold-sample.tsv "$backend" "$pose" 48000 \
      > "$EVIDENCE/$backend-$pose.jsonl"
  done
done
node analyze.mjs "$EVIDENCE" 48000
ctest --test-dir "$BUILD" -R '^viewport_ordered_code_contact$' --output-on-failure
```

## Isolated before and after opposition

The bend study uses the ordered bytes of U+10AA (`E1.82.AA`) and one native
group with inclusive mass 6. Each byte contributes its exact mass of 2 and
receives the group response at full share. The bent seed has a rise of
0.1875 base units between the middle and endpoint centres. Each adjacent
distance starts within one FP32 coordinate step of the 2-base-unit span.
All three bytes are free to move. [Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#before-and-after-opposition-in-an-ordered-group)

`bent-combined` uses the ordinary combined-peer response. `bent-split` reads
the same native inclusive centre. Its fixture kernel computes separate
mass-weighted sides from the previously published slot positions, passes
each populated side through the native FP32 inverse-square rule and
subtracts those vectors from the group pull. The kernel applies directional
rounding to the completed target. The same native contact projector runs in
each pose before group refresh.

`bent-load` adds a +Z displacement of `2^-15` base units to slot 0's target
on ticks 1 through 4,096. Tick 4,097 begins release. `straight` starts with
collinear centres at `(-2,0,0)`, `(0,0,0)`, and `(2,0,0)` and uses split
opposition with zero external displacement.

```bash
for backend in cpu cuda; do
  for pose in bent-combined bent-split bent-load straight; do
    "$BUILD/viewport/viewport_ordered_code_geometry" cold-sample.tsv "$backend" "$pose" 12000 \
      > "$EVIDENCE/$backend-$pose.jsonl"
  done
done
node analyze-bend.mjs "$EVIDENCE" 12000
ctest --test-dir "$BUILD" -R '^viewport_ordered_code_(contact|opposition)$' --output-on-failure
```

The JSONL records each proposed and published pose, projected pairs, and all
split group and side readings. The analysis checks the exact side masses,
barycentres, inverse-square vectors, and completed FP32 displacements against
the previous pose. It measures the angle at slot 1 and both adjacent gaps in
base units, checks for overlap and compares the CPU and CUDA tick records.
