# Direct-placement trace

The executable runs one ordinary retained FP32 direct tick for each
pair or adjacent triple through the prepared Harness. It reads the
native field packets and weights before ticking, reconstructs the
requested and rounded positions, and checks the rounded values against
the published records. Radii are 1 base unit. The controls use
independent fields, all-loaded ticking, two CPU workers and
`dt = 1e-6`. [Report and limits](../../../engine/docs/ORDERED-CODE-GEOMETRY.md#direct-placement-from-binary-contact-targets)

The FP64 binary reference measures the supplied pair equations and
positional average independently of native motion. The output includes
the two raw contact targets, self and parent-level contributions, request,
fit check, and measured surface gaps. The reference accepts a request in
these controls when all candidate spheres fit. It leaves resolution of
contested addresses open.

Pass the earlier bent and straight JSONL to replay ticks 1 and 177
for the bent thread and ticks 1 and 2 for the straight control. The replay
uses the previous published geometry and shows the archived group and
side operands, rounded proposal, occupancy offset and accepted pose next
to ordinary and binary-reference calculations. The native controls stop
after one tick per pose. The isolated traces stop at their scripted tick
12,000.
[Archived fixture at 58085054](https://github.com/Human-Cognome-Project/human-cognome-project/tree/580850543cba3f034ef00342ae61d5e732e39511/research/field/ordered-code-geometry)

```bash
cmake --build "$BUILD" --target viewport_direct_placement
source "$BUILD/engine-env.sh"
ctest --test-dir "$BUILD" -R '^viewport_direct_placement_cpu$' --output-on-failure
for backend in cpu cuda; do
  "$BUILD/viewport/viewport_direct_placement" "$backend" \
    "$ARCHIVE/$backend-bent-split.jsonl" "$ARCHIVE/$backend-straight.jsonl" \
    > "$EVIDENCE/direct-placement-$backend.json"
done
compare='del(.backend,.device) | walk(if type=="object" then del(.native_records) else . end)'
diff -u <(jq -S "$compare" "$EVIDENCE/direct-placement-cpu.json") \
        <(jq -S "$compare" "$EVIDENCE/direct-placement-cuda.json")
```

The local comparison used a CUDA-enabled Release build and Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. The replay across native
CPU and RTX 3060 identifies bodies by their declared slot. Physical
record allocation can differ by backend.
The sorted JSON from the comparison command had the same SHA-256 on
both backends, `6119ff3ea0ce42446e32ce88b84da5f22bdf56babbedba1d77ae3da50ad624cb`.

## Native physical pair

`--native-pair` runs equal, 3:1 and already touching 3:1 controls.
The target kernel reads both physical positions, masses and radii.
The two radius-zero point carriers supply the resulting preferred
packets. Each receiver's separate singleton packet supplies the
self contribution. Both ticks use the same installed prepared study.
The second native calculation uses the actual first publication and
checks that the already bound preferred packets still have the
calculated contact targets. The trace records the raw targets, the
native receiving rows, the reconstructed requests and the published
poses. Only the two physical bodies enter its shape measurements.

```bash
cmake --build "$BUILD" --target viewport_direct_placement
source "$BUILD/engine-env.sh"
ctest --test-dir "$BUILD" -R '^viewport_(direct_placement|native_pair_placement)_cpu$' --output-on-failure
for backend in cpu cuda; do
  "$BUILD/viewport/viewport_direct_placement" "$backend" --native-pair \
    > "$EVIDENCE/native-pair-$backend.json"
done
diff -u <(jq -S 'del(.backend,.device)' "$EVIDENCE/native-pair-cpu.json") \
        <(jq -S 'del(.backend,.device)' "$EVIDENCE/native-pair-cuda.json")
```

The local CPU and RTX 3060 comparison used the same retained Release
configuration and Taichi revision as the earlier probe. The sorted
JSON with the backend header removed had SHA-256
`b5aa3ffc59542f91c9994e0143758ab05f9136ccc726f72ec34d13bc926010f6` on both backends.
## Centroid self at the enclosing frame

`--centroid-self` runs the measured member transition, a shifted
transition with 2× composition scale, and a balanced control with a
nonzero member centre. The JSON records both member snapshots, the
native selected centres, the frame scale, the self and whole-particle
rows, the reconstructed request, and the accepted enclosing position.
The local frame origin is checked at both snapshots. The two enclosing
coordinate sets derive from the replayed local members and the measured
centroid poses. Each enclosing fixture stops at tick 1.
[Measurement](../../../engine/docs/ORDERED-CODE-GEOMETRY.md#centroid-self-contribution-across-one-enclosing-boundary)

```bash
cmake --build "$BUILD" --target viewport_direct_placement
source "$BUILD/engine-env.sh"
ctest --test-dir "$BUILD" -R '^viewport_(direct_placement|native_pair_placement|centroid_self)_cpu$' --output-on-failure
for backend in cpu cuda; do
  "$BUILD/viewport/viewport_direct_placement" "$backend" --centroid-self \
    > "$EVIDENCE/centroid-self-$backend.json"
done
diff -u <(jq -S 'del(.backend,.device)' "$EVIDENCE/centroid-self-cpu.json") \
        <(jq -S 'del(.backend,.device)' "$EVIDENCE/centroid-self-cuda.json")
```

An optional final argument accepts the JSON from `--native-neighbours`
at the [pinned source](https://github.com/Human-Cognome-Project/human-cognome-project/tree/091d901c8005d801aa77fd1e15a3ec0d2eb2ba26/research/field/direct-placement).
The replay checks the first tick's three member masses and both poses
against its fixture. The CPU and RTX 3060 runs used their respective
archives in the CUDA-enabled Release build with Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. The sorted JSON after removing
the backend and device labels had SHA-256
`54c8fffee07feca82bea983d10be8ca38d8f50a601657fd489649147d5cb6d08`
on both backends. All three local placement CTests passed.
