# Two live occurrences of one pinned object

[Remove the original first](IDENTITY.md) to check command refusals and
follow the surviving copy through expansion and a tick.

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8128302342)
from [#644 at a01d38d8](https://github.com/Human-Cognome-Project/human-cognome-project/commit/a01d38d881cdde68cd0e65beec9fd8fe0dadc566)
· [Test driver](check-duplicate.sh) · [Native observations](duplicate-trace.txt)

**Entry 937 and Hot ID 4294967297 both represented ц.** They used
the same pinned definition, with separate positions, claims, exposure
and local fields. Version 1 refused a save with both present. Once the
new occurrence left, the expanded original advanced and reopened in a
fresh process.

## Try it

Use the [full multilingual study setup](INSPECT.md#try-it) with the
trusted Warm publication and connection exported. Use absolute paths
for the CPU build and private directory. Start from this checkout.

```bash
set -e
umask 077
comparison="$PWD/engine/tests/snode_comparison"
cmake --build "$CPU" -j2 --target snode_cost
mkdir "$private/two"
cd "$private/two"
"$comparison/inspect-study.sh" "$CPU"
```

Save the folded frame with `checkpoint good.study`, then enter
`pair 2000`. On this publication the first suggested selection has
two children of path 0. Use the first selection and the suggested
field. Supply a fresh positive 64-bit ID to `duplicate SOURCE HOT`.
Here are the remaining commands, one per prompt.

```text
select 937 . 0 0/0 0/1
duplicate 937 4294967297
watch membership/02.02.00.00.01 4294967297 937
tick
select 4294967297 . 0 0/0 0/1
tick
checkpoint both.study
drop 4294967297
tick
checkpoint final.study
quit
```

Expect `refused unknown or empty study membership` at `both.study`.
Reopen with the original neighbour 938 in the watch. The receiver
gets just the final save and its standard manifest. Inspect 937 before
input and keep the unfiltered first audit private.

```bash
mkdir receiver
cp final.study hcp-template-*.json receiver/
cd receiver
HCP_RETAINED_FIRST=resume HCP_RETAINED_WATCH='membership/02.02.00.00.01 938 937' \
  "$comparison/inspect-study.sh" "$CPU" final.study </dev/null
```

## What changed

The [retained comparison](retained.inc) prepared 7,977 reference paths
and room for one extra tree of up to eight paths, the largest declared
tree in this ticket. The reserve has no initial identity, claim or mass.
No field capacity was added. A second occurrence uses existing shared
keys and its own organizer addresses. The CPU tree and kernels remain
live across admission, edits and removal.

`duplicate` requires a live reference source. It stages a copy of the
host address map, re-keys the source's declared paths under the requested
ID and remaps parents. The new root enters folded through ordinary
full-span placement. Its positions, claim generations and hidden offsets
are independent. The spare becomes available again on removal. The
session remembers issued IDs. `add` continues to re-admit reference
entries only. This run used one additional tree.
[Live selection](SELECTION.md) extends the same operator to multiple copies.

| Event | Watched sources / mass | Local fields in full study | Bodies |
|---|---:|---:|---:|
| 937 expanded, new root folded | 77 / 340 | 2 | 2,137 |
| Both expanded | 78 / 340 | 4 | 2,140 |
| Drop new occurrence | 76 / 336 | 2 | 2,136 |
| Next tick and restart | 76 / 336 | 2 | 2,136 |

The folded root sent and read weight 4. Each expanded root read weight
4 as context. Each pair of leaves read and sent weight 2 apiece. In
the native field order the two shares from 937 came first among the
watched paths, followed by the two from 4294967297. All four had
ordinal 0 in this membership field. The intermediate paths participated
in other relationships. Every exposed field remained active in the solve.

| Relative path | 937 slot / first claim generation | 4294967297 slot / first claim generation | Radius |
|---|---:|---:|---:|
| Root | 3034 / 1 | 7977 / 3 | 8 |
| 0 | 3035 / 2 | 7978 / 4 | 8 |
| 0/0 | 3036 / 2 | 7979 / 4 | 0.125 |
| 0/1 | 3037 / 2 | 7980 / 4 | 0.125 |

The expanded roots landed at (−9.953, 3.023, 220.428) and
(−609.888, −0.004, 0.030) on tick 2. The edit preserved every survivor's
pose and claim. On tick 3 the original moved to (−9.949, 3.024, 220.481).
The receiver matched that saved frame before input, with zero overlaps
across 2,280,180 pairs. Claim generations and the clock are process-local.

## Check the evidence

Run these sequentially with Bash, GNU awk and an idle dedicated
PostgreSQL 16 fixture with statistics enabled. Both runs used one CPU
worker and the [Release build and source pins](LIVE-CATALOGUE.md#reproduce)
with this comparison. The last two arguments select the pair suggestion
and Hot ID. The driver also tries an existing reference ID and a
negative ID. These account for the first two refusals in each trace.

```bash
"$comparison/check-duplicate.sh" "$CPU" "$private/first" 2000 4294967297
"$comparison/check-duplicate.sh" "$CPU" "$private/second" 190 18446744073709551615
```

The second run chose Ê at entry 63 and used the maximum unsigned 64-bit
ID. The field had 130 sources and mass 412 with mixed exposure, then
131 and 412. Removal and restart left 129 and 408. Both runs passed the
[full audit comparison](check-inspect.awk) and [binding and claim
checks](check-duplicate.awk). The audit's A records give path, native
slot and FP32 radius word. The independent rewalk includes local fields,
ordered shares and all receiving roles. Each run acquired and released
two Warm reader leases. Reference row counts, digests and write counters
matched with no outstanding leases.

A separate reuse check reopened `good.study` and compared it with
the initial audit. It admitted `duplicate 937 5000` and expanded 5000.
An occupied-slot request, a V5 save and a diagnostic Hot save all
refused with the live audit unchanged. After `drop 5000`, both
`duplicate 63 5000` and `add 5000` refused. `duplicate 63 5001` used
slot 7977 for Ê. Expanding and dropping 5001 restored the initial
folded inventory, ordered bindings and pose words.

## Save boundary and recommendation

The [version 1 bitmap](study_checkpoint.inc) has one bit per reference
entry. It rejected the new ID before writing a file. The first run's
60,928-byte good save and manifest stayed byte-identical. The live
bindings, inventory, claims, poses, centres and tick requests matched
across refusal. After removal the normal 61,116-byte final save succeeded.

For a future version, retain the trusted reference binding and add a
mapping from each extra Hot ID to its source entry in that exact immutable
publication. This identifies the pinned revision, declared paths and
scale nodes even if the original occurrence has left. Key exposure and
active poses by the new ID and relative path. Validate uniqueness, source
authority and complete coverage before placement. Native slots and claims
can be rebuilt. The checkpoint format and legacy V5 are unchanged.
