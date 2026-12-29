# Choose several live copies from a declaration

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8192109139)
from [#646 at 43159274](https://github.com/Human-Cognome-Project/human-cognome-project/commit/43159274cf35cec32dd13fe533bc02292244aa12)
· [CPU observations](selection-trace.txt) · [Commands and comparisons](check-selection.sh)

Moving inspection from a carriage to its two rollers changed the first
tick's inspection mass from **33 to 18**. All eight contributions to the
line stayed identical. One CPU executable ran both revisions and the
[public catalogue](CATALOGUE.md#source-and-publication).

## Try it

Use the [operator environment](INSPECT.md#try-it) and a private working
directory. Start `HCP_RETAINED_RESERVE=prompt "$comparison/inspect-study.sh" "$CPU"`.
After loading the mechanical publication below, enter the following
lines. The first sizes the layout. Each subsequent command runs at
`ready`. For the public catalogue use the IDs and paths in the driver.

```text
0 99 0
select 0 . 0 1 2
duplicate 0 18446744073709551615
duplicate 99 5001
duplicate 0 5002
select 5001 . 0 1
watch membership/00.00.00.00.Z7 0 18446744073709551615
tick
audit full
duplicate 99 5003
select 5002 . 0 1 2
drop 0
tick
drop 5001
tick
duplicate 99 5003
select 5003 . 0 1
select 5002
select 18446744073709551615 . 0 1 2
tick
audit survivor
quit
```

The [owner](retained.inc) counts the paths in the requested source
trees before constructing the native layout. Here 4 + 3 + 4 spare
paths bring the total to 18. A space-separated list in the variable
also works. Unset retains the largest declared tree's worth of spare
paths for existing scripts. An empty list requests none. The budget
stays fixed during the session. To enlarge it, start a new study.

The list reserves space only. At any prompt the Analyst can choose any
live reference source that fits. The smallest declaration bounds the
number of root slots needed. The ticket supplies shared keys. Current
exposure supplies the actual organizer, send and response rows.
`projected` counts fragments rebuilt at the last edit. Removals rebuilt
zero, admissions and exposure changes one. Each writer kept one layout
and five compiled kernels. Edits still stage host data and assemble the
ledger. The trace's byte count covers the tree and ledger only.

Existing IDs accept whole unsigned decimal tokens, including 0.
A fresh Hot ID must be positive, outside the ticket and never issued
in this session. The first request for 5003 failed with no free paths.
Dropping 0 kept its reference slots reserved. Dropping 5001 released
exactly its three paths. The operator refused to reissue 5001, then
accepted 5003 in those slots. The surviving copies kept their pins,
poses and claims through both removals. Their poses can change on ticks.

For a separate test of holes, enter `99 0 99` at the sizing prompt.
Watch the line with `watch membership/00.00.00.00.Z6 0 99`, then use
`duplicate 99 10`, `duplicate 0 11`, `duplicate 99 12`, `drop 10`,
`drop 12`, `duplicate 0 13`, `select 13 . 0 1 2`, `tick` and
`audit result`. Path slots for 13 were 7, 8, 9 and 14. Root 11
remained in slot 10.

## Prediction and observations

[The input](rollers.json) sets both parent units to 4 and part units
to 1. The carriage uses one roller definition at ordinals 0 and 2,
separated by a hub. The bracket uses a bolt and the same hub.
At tick 1 the original carriage and bracket copy are expanded.
Both carriage copies and the original bracket are folded.

| Field | Predicted sends | Observed sends / mass |
|---|---|---:|
| Inspection on carriage | 3 + 5 + 3, then 11 per folded carriage | 5 / 33 |
| Inspection on roller | 3 + 3, then 6 per folded carriage | 4 / 18 |
| Line in both revisions | Three carriages of 11 and two brackets of 7 | 8 / 47 |
| Roller ordinal in both | Two distinct uses of 3 per carriage | 6 / 18 |

The [independent check](check-rollers.awk) counts each source and
receiving role with multiplicity. Moving inspection removes the hub
send and read and the expanded root's contextual read. The full
inventory went from 47 sends and 52 reads to 46 and 50. Each folded
copy still has body mass 11. After removal of 0, inspection mass was
22 or 12. With all remaining carriages folded, only the roller
revision closed inspection. Opening the maximum ID restored it.

The catalogue used 7,977 reference paths and 12 spare paths. At tick 1
its 2,142 bodies had 2,187 shared and four local fields. The watched
mass went from 348 to 344 on dropping 937 and to 340 on dropping 5001.
Each audit checks the native ledger against the host and independently
reprojects the unfiltered relationships. The driver compares ordered
sends in every surviving field. Every tick checked raw targets and
full-span clearance. No settling threshold was used.

Each run checked ten refusals, including exhaustion and version 1's
refusal to save Hot IDs. The prior save and manifest survived. After
the extras left and the original returned, the supported roster
reopened with identical poses, relationships and order. Restart found
zero overlaps across 2,280,180 catalogue pairs and ten pairs per
mechanical revision. Warm reference hashes, counts and write counters
matched. Each writer and reader acquired and released one lease.

## Reproduce

Use the [pinned CPU build](LIVE-CATALOGUE.md#reproduce) with this
checkout, Bash, GNU awk, jq, Clang 15 and PostgreSQL 16 with statistics
enabled. Use absolute paths and a private, fresh output directory.
Export the trusted catalogue context and dedicated idle Warm test
connection as in the build instructions. From the checkout run

```bash
set -euo pipefail
umask 077
comparison="$PWD/engine/tests/snode_comparison"
cmake --build "$CPU" -j2 --target snode_cost
unset HCP_RETAINED_RESERVE
"$comparison/check-selection.sh" "$CPU" "$private/catalogue" catalogue
"$comparison/check-duplicate.sh" "$CPU" "$private/identity" 190 18446744073709551615 original-first
```

The last command checks 34 malformed inputs separately. For the
mechanical runs supply two **empty isolated v3 test stores** via
`HCP_WHOLE_TEST_CONNINFO` and `HCP_PART_TEST_CONNINFO`. This run used
new databases with the existing test schema and only its version row.
Never use a retained store for fixture setup. The [producer](selection_fixture.cpp)
configures fresh test bindings and publishes once per store before
measurement. The [driver](check-rollers.sh) moves one membership with
jq and writes private contexts for interactive replay. Keep credentials,
contexts, manifests and raw audits private.

```bash
"$comparison/check-rollers.sh" "$CPU" "$private/rollers"
cmp "$private/catalogue/executable" "$private/rollers/whole/executable"
export HCP_WARM_TEST_CONNINFO="$HCP_WHOLE_TEST_CONNINFO"
export HCP_RETAINED_WARM_CONTEXT="$(cat "$private/rollers/whole.context")"
mkdir "$private/manual"
cd "$private/manual"
HCP_RETAINED_RESERVE=prompt "$comparison/inspect-study.sh" "$CPU"
```
