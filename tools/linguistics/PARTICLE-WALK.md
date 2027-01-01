# Occupied cells in motion and observation

[Assignment #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Counts and source pins](particle-walk-trace.txt) · [Placement and retries](OCCUPIED-WORDS.md)

These measurements describe [#665 at b92c5a2a](https://github.com/Human-Cognome-Project/human-cognome-project/tree/b92c5a2a62dbeee0939734060ef801fc35d582a2).
See [sparse traversal](SPARSE-WALK.md) for the current hierarchy and replay.

The [native operator](../../engine/src/field/composed_kernels.cpp) found
all 68 motion visits and 232 observation visits without individual
discovery probes. It read all 8,192 published words per pass. The loop skipped
words with no set bits. The window stayed at 64³ with one fixed
occurrence as focus and a 2× step between adjacent simple levels.

| Pass | Traversal | Words read | Discovery probes | Occupied visits | Prior address probes |
| --- | --- | ---: | ---: | ---: | ---: |
| Motion × 5 | #664 struct-for | 0 | 1,310,720 | 68 | 0 |
| Motion × 5 | Published words | 40,960 | 0 | 68 | 0 |
| Observation × 19 | #664 struct-for | 0 | 4,980,736 | 232 | 68 |
| Observation × 19 | Published words | 155,648 | 0 | 232 | 68 |

The original 6,293,167 probes outside placement comprised 6,291,456
discovery probes, 68 targeted checks and 1,643 probes outside both walks.
The latter two counts stayed fixed. These are runtime operations.
No timing or GPU qualification is inferred.

## Two views

Taichi's [LLVM struct-for](../../engine/taichi/taichi/codegen/llvm/codegen_llvm.cpp#L2265)
calls `is_active` for each cell. The new Taichi range-for assigns one
32-bit word to each iteration. It calls #664's `active_word` on the
published mask and shares the unsigned set-bit loop with placement.
There is no additional roster, occupancy index or fork change.

Motion consumes the publication at tick entry. Observation reads the
current publication and writes each sample to its stable slot regardless
of worker order. Each recorded motion address gets a separate occupancy
check. On tick 2 the French `7` moved from 121187 to 116961. Observation
reported 121187 empty. Tick 3 visited 116961 and skipped 121187.

The [checker](check-particle-walk.mjs) compares the complete multiset of
cell and slot pairs with each corresponding publication. It verifies the
mask identity, word offsets and values, and the actual single-cell reads
against prior addresses. Eight word reads contained multiple particles
and five included bit 31. Private mutations to a word or prior address,
an extra probe, a missing visit and a duplicate visit all failed.

The ordinary and traced CPU runs matched the [#661 baseline](PRIMARY-SPACE.md)
for positions, claims, field centres, ordered shares and relationships.
All 276 placement searches and published mask changes matched #664.
The [child-focus control](../../engine/tests/composed_primary_test.cpp)
retained exchange and refusal checks and verified prior occupancy after
each tick. Warm reference hashes and tuple counters stayed fixed. All
three study runs released their leases.

## Replay

Use the [private replay commands](MASK-PLACEMENT.md#replay) in separate
directories for [the instrumented #664 traversal](https://github.com/Human-Cognome-Project/human-cognome-project/tree/947d987064fee822812d1cf014461d960b01a276)
and this revision. Build each operator with its own checker and the
[same CPU fork](OCCUPIED-WORDS.md#checks-and-replay). The first commit
adds trace markers and checks to #664 without changing its traversal.
Use Node 24, LLVM 15 and two CPU threads. Keep raw captures local.

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/composed_primary_test" > control.log
node "$t/check-mask-placement.mjs" control.log
```
