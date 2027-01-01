# Skipping empty branches in motion and observation

[Study #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Trace and source pins](sparse-walk-trace.txt) · [#665 baseline](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b92c5a2a62dbeee0939734060ef801fc35d582a2/tools/linguistics/PARTICLE-WALK.md)

These measurements describe [#666 at d28dc981](https://github.com/Human-Cognome-Project/human-cognome-project/tree/d28dc981b76216503e8f716218fee9cf717010e2).
See [sparse placement](SPARSE-PLACEMENT.md) for the provisional hierarchy
and current replay.

Motion and observation read **292 occupied leaf words** across 24 passes.
Each pass checked 8,192 branch flags in 256 parent words. The
[native operator](../../engine/src/field/composed_kernels.cpp) visited every
published particle once per pass in the same 64³ occurrence frame.

| Pass | Parent words before → after | Leaf words before → after | Discovery probes both | Visits both | Prior checks both |
| --- | ---: | ---: | ---: | ---: | ---: |
| Motion × 5 | 0 → 1,280 | 40,960 → 65 | 0 | 68 | 0 |
| Observation × 19 | 0 → 4,864 | 155,648 → 227 | 0 | 232 | 68 |

The published tree is `root.bitmasked(i, 8192).bitmasked(i, 32)`.
Each outer bit covers one 32-cell segment along z. The low five address
bits select the cell. A parallel Taichi range-for reads the parent words.
Each set bit leads to one leaf word. Both levels use #665's set-bit loop.
The 1,024-byte parent mask belongs to the SNode. No list generation, host
roster or separate occupancy index is needed. Bitmasked storage still
reserves the leaf payload. These are traversal counts only.

## Maintaining the branches

The serial publisher reads the leaf word before adding each new cell
and after clearing each departed cell. An empty word at either point
triggers the corresponding parent activation or deactivation. Incoming
bits precede departures so a branch that changes all its occupants can
remain active. Prior claims are read before any particle slot is reused.
Over 19 frames, +71/−47 leaf changes cost **118 maintenance reads and
+58/−35 parent writes**. Provisional bits remain in their own mask.

In the [child-focus control](../../engine/tests/composed_primary_test.cpp),
cells 165919 and 165914 entered branch 5184 together. One particle crossed
into branch 5185 while the other moved to 165916. Branch 5184 stayed active
until its last occupant moved to 165927. Same-cell movement, exchange and
refusals made no published leaf or parent writes.

## Verification and replay

The [private runtime trace](trace-primary-runtime.sh) records the local
index and container offset relative to the operator's single tree.
The [checker](check-mask-placement.mjs) reconstructs global cell addresses
and verifies every maintenance read and write. The [walk check](check-particle-walk.mjs)
derives both mask levels independently from the tick-entry or current
publication. It checks all skipped branches, visits and prior-address
probes irrespective of thread order. Observation retains stable slot order.
Injected reads of an empty branch, missing leaf reads, a changed parent
word, duplicate visits, a wrong prior address and altered maintenance
events each failed verification.

The traced and ordinary runs matched #665 and the numerical baseline
across all 19 frames for positions, claims, field centres, ordered shares
and relationships. All 276 placement searches retained the same counts.
Warm reference hashes and tuple counters stayed fixed. Both leases closed.

Follow the [private replay instructions](MASK-PLACEMENT.md#replay) with
Node 24, Release CPU, LLVM 15 and two threads. Use this revision's checker
and runtime script together. The before counts come from the pinned #665
capture. Replay each revision in its own private directory.

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/composed_primary_test" > control.log
node "$t/check-mask-placement.mjs" control.log
```
