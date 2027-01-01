# Sparse placement and backtracking

[Assignment #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Trace and pins](sparse-placement-trace.txt) · [#666 baseline](https://github.com/Human-Cognome-Project/human-cognome-project/blob/d28dc981b76216503e8f716218fee9cf717010e2/tools/linguistics/SPARSE-WALK.md)

These measurements describe [#667 at 532251a1](https://github.com/Human-Cognome-Project/human-cognome-project/tree/532251a13b3a0e36f74ba8dc680d33af3e58b135).
See [group placement](GROUP-PLACEMENT.md) for the upper level and current replay.

The 276 searches read **16,097 mask words**, down from 195,032.
All 961 span tests and 184 blocked attempts matched the previous run.
On 41 attempts, every blocker was in a branch with no published cells.

| Search source | Parent words before → after | Leaf words before → after | Skipped leaf reads | Direct probes |
| --- | ---: | ---: | ---: | ---: |
| Published | 0 → 6,820 | 97,516 → 2,007 | 95,509 | 0 |
| Provisional | 0 → 6,820 | 97,516 → 450 | 97,066 | 0 |

Of 97,516 intersecting segments including retries, 95,133 were empty
in both masks. In 74 segments both sources contributed a leaf word.
The English `7` request and retries at tick 2 read 61, 63 and 54 words
respectively, including parents, and tested 3, 2 and 1 spans.

## Native search and maintenance

The [kernel](../../engine/src/field/composed_kernels.cpp) keeps the fixed
64³ occurrence frame. Both masks use Taichi's nested bitmasked nodes.
Each parent word covers 16 y rows at fixed x. Even and odd bits select
the two halves of z. The kernel clips the parent union to the box,
reads each selected source's leaf, clips the combined leaf to z and
visits cells in ascending address order. Published slots still resolve
to held replacements. Vacated slots with no replacement have no span.

| Source | Maintenance leaf reads before → after | Parent changes before → after | Leaf changes both | Other direct probes both |
| --- | ---: | --- | --- | ---: |
| Published | 118 → 118 | +58/−35 → +58/−35 | +71/−47 | 1,340 |
| Provisional | 0 → 142 | 0 → +70/−70 | +71/−71 | 303 |

Other probes exclude searches, motion and observation. Both hierarchies
read the leaf before entry and after departure. Only the first arrival
and last departure change a parent bit. The provisional parent adds
1,024 bytes of mask storage. The operator builds no list of candidates.
Motion and observation still use only the published tree, with 68 motion
visits, 232 observation visits and 68 separate prior-address checks.

## Verification and replay

The [checker](check-mask-placement.mjs) enumerates intersecting segments
from the box, compares each recorded read with the previous publication
and staged cells, and checks staged cells against stationary and earlier
accepted claims in the independent ray replay. The ordered `fit` records
matched #666 byte for byte. The ordinary and traced CPU runs reproduced
positions, claims, field centres, ordered shares and relationships in all
19 frames. Warm reference hashes and counters stayed fixed. Both leases closed.

In the [child-focus control](../../engine/tests/composed_primary_test.cpp),
two provisional cells shared a parent. The mixed refusal then placed a
provisional blocker at z index 29 in a branch with vacated published
cells at 31 and 26. It alone blocked index 28. Discard cleared the
provisional leaf and parent while preserving the published particles.
Exchange, the provisional-only refusal and the extent refusal also passed.

Use the [private replay setup](MASK-PLACEMENT.md#replay) with Release
CPU, LLVM 15, Node 24 and two threads. The before counts use the pinned
#666 capture. Use each revision's own checker and keep the raw logs local.

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/composed_primary_test" > control.log
node "$t/check-mask-placement.mjs" control.log
```
