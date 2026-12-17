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
