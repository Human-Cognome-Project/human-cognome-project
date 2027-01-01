# Simple particles in a fixed primary frame

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) · [Numerical baseline](PRIMARY-SPACE.md) · [Native addresses and revision pins](primary-cells-trace.txt)

**The ordinary CPU operator reproduced all 19 frames from #661.**
The two AS occurrences of `7` share definition `02.ZZ.ZZ.00.iB`, slot 21.
They occupied distinct active cells and moved independently. The separation
fell from 4.416707 to 4.158040 on tick 2.

| AS path | Stable slot | Motion cell | Published cell | Displacement in #661 coordinates |
| --- | ---: | ---: | ---: | --- |
| English 0/0 | 4 | 149536 | 149536 | −0.136878, +0.517542, +0.920263 |
| French 1/0 | 5 | 121187 | 116961 | −0.680776, −0.388471, +0.100123 |

The English presentation supplied the moving origin. The English AS moved
with it closely enough to stay in the same cell. A native `is_active`
query after publication returned false for the old French cell 121187.
The four subsequent disclosures left that cell empty. Tick 3 visited
116961 and skipped 121187. The trace lists the loop indices by stable
slot. Parallel iteration order can vary.

## What the mask owns

The [operator](../viewport/native/composed_study.cpp) accepts a fixed
`HCP_COMPOSED_PRIMARY=ENTRY[/ORDINAL/...]` for this experiment. The
[selected occurrence](../../engine/src/assembly/composed_snode.cpp)
must be exposed throughout. Its completed position supplies the origin
and its declared scale supplies the unit. The same calculation applies
to any exposed path. A [native test](../../engine/tests/composed_primary_test.cpp)
uses a child as focus, exercises a cell exchange and two consecutive ticks,
and checks that a rejected placement preserves the prior publication.

The [kernels](../../engine/src/field/composed_kernels.cpp) allocate one
`root.bitmasked(i, 64³)` with eight `place` fields per cell. Two i32 fields
hold path slot and claim. Six FP32 fields hold position and displacement.
Motion and observation in #662 each used a native `struct-for`. See the
[updated traversal](PARTICLE-WALK.md) for current reads. The path bank omits
its dense active, claim, position and displacement columns in this mode.
The path index locates a cell for ordered reads. Native activation supplies
occupancy. Shared pins, edges, links, field sums and temporary fit proposals
remain in dense storage. The serial full-span test still checks all held
claims before publication. After validation, the owner stages the surviving
claims and deactivates the old cells before placing the completed set.

This trace uses a **bounded window** of the 32-bit address space. Each
axis has 64 cells, centred on local zero. The pitch is the smallest
declared sphere radius expressed in focus units. Here the focus unit is
8 and the pitch is 0.5 / 8 = 1/16. For each axis compute

```text
local = (completed_position - completed_focus_position) / focus_unit
index = 32 + floor(local / pitch)
cell  = (ix * 64 + iy) * 64 + iz
```

The index uses 18 bits in an i32. The window spans [−16, 16) per axis
relative to the focus in #661 coordinates. A cell diagonal is shorter
than two minimum radii. An out-of-window or aliased result refuses the
fit before publication. This experiment reserves 8 MiB of particle values
plus the mask and runtime overhead. It does not establish full-range
allocation or a scaling result. Quantization affects the address only.
FP32 poses, the 1 → 2 → 4 → 8 → 16 simple levels, field arithmetic
and the single rounding of each completed request follow #661.

## Verification and replay

The local run reused the isolated #661 Warm selection and revision in
the trace. One operator lease was acquired and released on the recorded
run. Reference hashes and tuple counters stayed unchanged. An initial
replay preceded the occupancy probe. A separate refused exposure omitted
a required parent. The final replay added the native occupancy read and
a control with the option unset reproduced the numerical report. The old
1 and 64 profile and saves were untouched.

The [existing checks](check-primary.mjs) verified all 68 fitted moves,
surviving claims, exact ordered shares, local and folded contributions,
reads and FP32 centres. Minimum clearance was zero. Definition 63 took
two mass units once from each AS. The [cell checks](check-primary-cells.mjs)
reconstructed every address, matched each motion visit to the previous
publication and checked occupancy after each move. Positions, claims,
fields and relationship rows matched the private #661 capture exactly.
Changing one address, visit or occupancy result separately failed the checks.

For a fresh isolated run, use the [#661 prerequisites](PRIMARY-SPACE.md#replay)
and an absolute new private directory in `run`. The driver publishes a
fresh disposable reference. The ordinary operator only reads it under lease.

```bash
repo=$PWD
ninja -C "$build" viewport_live_study composed_primary_test
ctest --test-dir "$build" -R '^composed_primary_test$' --output-on-failure
HCP_COMPOSED_PRIMARY=0 bash tools/linguistics/check-primary.sh "$build" "$a/covered" "$run"
(cd "$run" && node "$repo/tools/linguistics/check-primary-cells.mjs")
```

For the optional exact comparison, append the absolute path of the private
#661 `live.jsonl` to the last Node command. It compares paths across
processes. Keep all raw captures and connection data private. The trace
uses native CPU, two threads, Clang/LLVM 15 and the pinned Taichi fork.
Complex expansion, pointer-linked subtrees, changing focus and saved
studies remain outside this experiment.
