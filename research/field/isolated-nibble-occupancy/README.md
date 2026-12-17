# Isolated nibble occupancy trial

This fixture exercises the one-unit span in an opt-in native experiment on
the #561 tick path. The case geometry is collinear and centred. Each byte's
two nibble records come from the installed native frame ledger.
[Experiment direction](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7811945401)

Build the regular retained viewport operator with Clang 15 and the pinned
Taichi fork. The following commands assume an absolute engine build path
in `BUILD` and a fresh absolute evidence directory in `EVIDENCE`. Run
them from this directory. Use the CUDA-enabled build for both backends.

```bash
mkdir -p "$EVIDENCE"/{point,occupied}
cmake --build "$BUILD" --target viewport_nibble_occupancy_probe
source "$BUILD/engine-env.sh"
probe="$BUILD/viewport/viewport_nibble_occupancy_probe"
for backend in cpu cuda; do
  for selection in all DD D0; do
    HCP_NIBBLE_OCCUPANCY_EXPERIMENT=0 "$probe" "$selection" "$backend" early.commands \
      > "$EVIDENCE/point/$backend-$selection.jsonl"
    HCP_NIBBLE_OCCUPANCY_EXPERIMENT=1 "$probe" "$selection" "$backend" early.commands \
      > "$EVIDENCE/occupied/$backend-$selection.jsonl" 2> "$EVIDENCE/occupied/$backend-$selection.log"
  done
  for selection in DD D0; do
    HCP_NIBBLE_OCCUPANCY_EXPERIMENT=0 "$probe" "$selection" "$backend" near.commands --near \
      > "$EVIDENCE/occupied/near-$backend-point-$selection.jsonl" 2> "$EVIDENCE/occupied/near-$backend-point-$selection.log"
    HCP_NIBBLE_OCCUPANCY_EXPERIMENT=1 "$probe" "$selection" "$backend" near.commands --near \
      > "$EVIDENCE/occupied/near-$backend-occupied-$selection.jsonl" 2> "$EVIDENCE/occupied/near-$backend-occupied-$selection.log"
  done
done
node check-nibble-bytes.mjs "$EVIDENCE/point"
node check-nibble-bytes.mjs "$EVIDENCE/occupied"
node compare-occupancy.mjs "$EVIDENCE/occupied" "$EVIDENCE/point"
```

For the reported comparison, the point CSV came from the archived #562
run. The script checks native scope isolation and singleton parity, then
uses the occupied run's actual completed positions to measure its surface
gaps. The close-start fixtures also verify a native projection and check
the corrected D0 position against its published singleton field centre.

## Ordered slot study

The `--ordered` fixture validates each unit-mass leaf against its owning
byte's pinned parent at ordinal 0 or 1. It installs those two exact
participation rows in the byte's organizer field. Each leaf has one receiving
share of 1. The byte centre receives its field's preferred point with share 2.
The native tick calculates the inclusive centre and self-excluded peer centre
from the two oriented slots. Both leaf definitions remain bound to their source
pins. The field construction uses only the checked 0–1 pair as its source.
[Ordered study assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7813084041)

From this directory, use the same build as above. Run the two CUDA commands
in succession if the device has room for one runtime context. On WSL the
installed NVIDIA driver library may need `/usr/lib/wsl/lib` on `LD_LIBRARY_PATH`.

```bash
for backend in cpu cuda; do
  for mode in occupied point; do
    bash run-ordered-bytes.sh "$BUILD" "$EVIDENCE" "$backend" "$mode"
  done
done
node check-ordered-bytes.mjs "$EVIDENCE"
```

The start has signed slot coordinates `−1` and `+1`. The runner takes sparse
native snapshots through tick 172,000 for the occupied run and tick 200,000
for the point control, then issues `quit`. Its per-tick trace records minima
and maxima across all 256 cases using FP32 words. A trace row lists the
completed tick, pair count, projected count, and slot extrema for the
pre-tick positions, rounded direct-target proposals, and accepted positions.
The checker verifies each snapshot's ordered native receivers and reports
consecutive measurements around contact, the smallest point distance and
the end of the run. The raw traces and snapshots are local evidence.

## Two-unit nibble mass

Pass `2` as the last argument to give each leaf exact mass 2 and its slot
a full contribution of 2. Its byte has mass 4. The native trace checks the
installed receiving and peer weights. The byte's scale, one-unit nibble
span, starting coordinates and FP32 tick settings are the same as the
mass-one control. The fixture uses a distinct revision for each mass
setting. [Mass trial assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7815114770)

Use a new output directory for the mass-two traces. `MASS_ONE_EVIDENCE`
points to the archived evidence from the previous commands. The mass-two
command files issue `quit` at tick 88,000 in both modes. The checker uses
the matched native receiving weights and start positions to reconstruct
the first cohesion and opposition terms, then checks the recorded native
proposal and publication. It compares the archive and new trace at shared
ticks and reports the first-contact interval and final movement.

```bash
for backend in cpu cuda; do
  for mode in occupied point; do
    bash run-ordered-bytes.sh "$BUILD" "$MASS_TWO_EVIDENCE" "$backend" "$mode" 2
  done
done
node check-ordered-bytes.mjs "$MASS_TWO_EVIDENCE" "$MASS_ONE_EVIDENCE"
```
