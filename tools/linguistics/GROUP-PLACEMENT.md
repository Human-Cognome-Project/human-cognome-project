# Skipping empty groups in placement and retries

[Assignment #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Trace and source pins](group-placement-trace.txt) · [#667 baseline](https://github.com/Human-Cognome-Project/human-cognome-project/blob/532251a13b3a0e36f74ba8dc680d33af3e58b135/tools/linguistics/SPARSE-PLACEMENT.md)

The native CPU replay measured **6,153 search reads**, exactly the
estimate for 276 attempts. The additional level saved 9,944 search reads
and required 233 more maintenance reads and 125 upper-bit writes.
These are counts of mask operations. Elapsed performance remains unmeasured.

| Search source | Upper words | Parent words | Leaf words | Skipped groups | Direct probes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Published | 738 | 1,697 | 2,007 | 5,123 | 0 |
| Provisional | 738 | 523 | 450 | 6,297 | 0 |
| Total | 1,476 | 2,220 | 2,457 | 11,420 | 0 |

Of 6,820 intersecting groups across the searches, 4,865 were empty in
both sources. The English `7` request and retries on tick 2 took 20, 19
and 11 reads respectively, down from 61, 63 and 54.

## Hierarchy and cost

Each [native bitmasked tree](../../engine/src/field/composed_kernels.cpp)
has 256 groups of 32 branches of 32 cells. In the fixed 64³ occurrence
frame each x slice has four groups, each covering 16 y rows. The kernel
clips the upper words by x and y, then the parent and leaf words by y
and z. At every level it enumerates the union in ascending address order
and reads each child only if its own source has the corresponding bit.
The existing first-claimed and full-span rules still decide placement.

| Maintenance | Leaf reads | Parent reads | Leaf +/− | Parent +/− | Upper +/− | Added mask |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Published | 118 | 93 | 71/47 | 58/35 | 23/10 | 32 B |
| Provisional | 142 | 140 | 71/71 | 70/70 | 46/46 | 32 B |

The parent reads and upper writes are new. The publisher reads a parent
word only on a branch's first arrival or last departure. The existing
parent mask is distributed across the groups. Each new upper mask has
256 bits. Storage figures cover SNode data and masks, excluding runtime
metadata and allocator overhead. Other direct probes outside searches
and walks stayed at 1,340 published and 303 provisional.

Motion and observation also descend from the upper level of the
published tree alone. Together they read 192 upper, 173 parent and 292
leaf words. They preserved 68 tick-entry visits, 232 current visits in
stable slot order and 68 targeted checks of previous addresses.

## Checks and replay

The [checker](check-mask-placement.mjs) reconstructs intersecting groups
from box coordinates, compares actual runtime reads to published and
staged cells, and checks each mask transition. The [child-focus control](../../engine/tests/composed_primary_test.cpp)
replaced all occupied branches within group 162 without touching its
upper bit. Crossing into group 159 set bit 31 of the preceding word
and cleared group 162. A discarded provisional blocker set and cleared
its own group bit while leaving publication intact.

The ordered fit records matched #667 byte for byte. All 961 span tests
and 184 blocked attempts matched, including 41 where every blocker was
in a provisional-only branch. Ordinary and traced runs matched positions,
claims, centres, ordered shares and relationships over 19 frames and five
ticks. Both leases closed and Warm reference hashes and counters stayed
fixed.

Use the [private replay setup](MASK-PLACEMENT.md#replay) with Release
CPU, LLVM 15, Node 24 and two threads. The comparison uses the pinned
#667 capture. Use the corresponding checker at each revision and keep
raw captures local.

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/composed_primary_test" > control.log
node "$t/check-mask-placement.mjs" control.log
```
