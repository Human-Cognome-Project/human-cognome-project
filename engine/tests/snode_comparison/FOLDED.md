# Folded and same-level constituents on the ordinary CPU owner

[Assignment on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation)
· [Driver](check-folded.sh) · [Assertions](../../../tools/viewport/tests/check-folded.mjs)
· [Original operator control](OPERATOR.md)

Base [#651 at 1ecab707](https://github.com/Human-Cognome-Project/human-cognome-project/commit/1ecab7071c964c9304c736ece720dc145125cf07).
The CPU operator opened and advanced the existing 2,133-entry study.
The reported owner was `composed_snode` on open, in-session V5 load
and fresh V5 startup. Both ordinary and guarded runs used `native_cpu`,
two workers, retained FP32 and direct targets. No prepared generation
was present. The [guards](operator-common.sh) relink the same objects
with six prepared boundaries trapped. The prepared positive control
exited 97 in each replay.

## What changed

[Assembly](../../src/assembly/composed_snode.cpp) allocates one slot per
declared occurrence and indexes the shared, ordered construction edges.
A missing path has a sentinel address. The definition still resolves
its ordinal and target. Warm [validates](../../../kernels/database/warm/values.cpp)
ordered contributions against target masses, totals and acyclicity.
Assembly sizes a reusable depth stack and a conservative link allocation
from those pins. The upload carries no participant list.

For each publication the [native kernels](../../src/field/composed_kernels.cpp)
walk from every root to terminal shares twice. The first walk opens
the fields. The second credits each field once per terminal share,
including contributions from earlier folded branches. An exposed
definition credits the deepest exposed representative at its level.
An implicit definition or membership follows the finest exposed body.
The containing body keeps the remainder. Distinct ordinal rows survive
coalescing. Local fields use the nearest live organizer.
The catalogue binding pass visited 14,144 edges per publication,
including 8,300 without an occurrence row. Only 7,977 paths have slots.

An incoming ancestor can recover a centre from the outgoing same-level
cover. Surviving claims stay fixed during an edit. A proposed centre
inside a surviving sphere must clear that span. The single-level
[cover test](../../../tools/viewport/tests/check-composed-corrections.mjs)
exercises this collision, full replacement of a root, return of that
root, a no-op and refusal of an incomplete opening and edit.

## Differential results

The [comparison](../../../tools/viewport/tests/snode-ledger.mjs) sorts
field keys and masses, source paths with ordinals and exact counts,
and receiver paths with roles and exact fractions. It compares native
rows with the baseline's native rows or prepared response trace.
Only the fresh study prefix and local record numbers are normalized.
Definition revisions, selections, node bindings, units, parent shares
and represented masses are checked against the corresponding baseline.

| Exposure | Owner on #651 | Bodies | Fields | Sources | Reads |
|---|---|---:|---:|---:|---:|
| Original, expand 0 | SNode | 5 | 9 | 20 | 23 |
| Same level for 99/1, expand 0 | Prepared | 5 | 9 | 20 | 23 |
| Omit row 99/1, expand 0 | Prepared | 5 | 9 | 20 | 23 |
| Same level, additionally expose 99/1 | Prepared | 6 | 10 | 23 | 27 |
| Catalogue folded or refolded | Prepared | 2,133 | 2,176 | 6,656 | 6,656 |
| French í with C3 exposed | Prepared | 2,135 | 2,183 | 13,292 | 13,296 |
| French í with C3 and AD exposed | Prepared | 2,136 | 2,185 | 13,363 | 13,369 |

All rows matched on the new SNode route. Each folded bracket
contributed 5 of the hub's 10, retaining ordinal 1. Removing its
hub path reduced the slot count from seven to six. Both roller
ordinals 0 and 2 contributed 3 each. With the same-level hub
exposed the bracket retained 2 and its hub carried 5. The line
membership total stayed 18.

Entry 465 retained its body at level 1 with units 64. Its represented
mass changed from 4 to 0 as the character received 4 at that level.
The two byte bodies each carried 2 at level 0 with units 1.
The French membership total stayed 408. All 2,132 other entries
kept their claims and poses across each edit. The refused path
`0/2` left the previous observation, generation, traversal count
and native rows intact. The saved tick was 3. Both loads started
at local tick 0 and reproduced the saved poses and fields, then
agreed again after advancing. The fresh receiver had only V5 and
the shared manifest in its directory.

With one byte exposed, C3 and its character each supplied 2 to
that membership. With both bytes exposed, each supplied 2.
The minimum pairwise surface gap was zero across all 18 catalogue
frames in each run. Maximum absolute component difference from
an independent weighted mean was 0.000137589 (rounded up).
Mechanical maximum was below 0.000000205. The checker allows
0.001 for FP32 offset accumulation. No private context or save is
needed to interpret the counts.

The reference row hashes and insert, update and delete counters
matched across both stores. The folded replay acquired and released
11 mechanical and 5 catalogue leases. The original operator replay
balanced 6 more mechanical leases. None remained.

## Reproduce

Use the [original build prerequisites](OPERATOR.md#reproduce) and
[isolated multilingual publication](CATALOGUE.md#source-and-publication).
The inputs and Taichi tree there are unchanged. This run used Clang
and LLVM 15 Release with the matched CPU fork archives and bitcode,
PostgreSQL 16, Bash, Node 24 and the locked viewport dependencies.
The mechanical input [rollers.json](rollers.json) has SHA-256
`c4e25a086c441c519889d560310dc8f2cc685e21dbd57080b45845e1d12adaa5`.

Build and retain separate operator binaries at #651 and #649 with the
same CMake options before running this checkout. The local prepared
control reused the identical engine and viewport trees on #650.
The #651 binary SHA-256 was
`625b465bd31536b571764b8d7044fde40786359b6e4a9c98dcb01fb0f76b36a7`.
The tested operator was
`264c600a241e6c8b0f0027a763692aa2483a0a48f127ad1df69a5c27b7c12594`.
Use absolute paths for both binaries and an idle isolated catalogue.
The producer writes the original and two variant contexts in the
private directory. Only the new mechanical database receives fixtures.

```bash
set -euo pipefail
umask 077
: "${prior:?operator binary at 1ecab707}" "${prepared:?prepared binary at 9de34fb3}"
: "${HCP_WARM_TEST_CONNINFO:?isolated catalogue}" "${HCP_RETAINED_WARM_CONTEXT:?v3 probe context}"
export HCP_WARM_TEST_CONNINFO HCP_RETAINED_WARM_CONTEXT
build="$PWD/engine/build"
private="$PWD/../folded-$$"
cmake -S engine -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++-15 -DENGINE_LLVM_CONFIG="$(command -v llvm-config-15)" \
  -DENGINE_TAICHI_CUDA=OFF -DHCP_WITH_WARM_INTEGRATION=ON -DHCP_WITH_VIEWPORT=ON
cmake --build "$build" -j4 --target viewport_live_study viewport_prepared_retained_profile_test viewport_options_test
ctest --test-dir "$build" -R '^viewport_(options_test|composed_|point_targets)' -j2 --output-on-failure
(cd tools/viewport && npm ci --ignore-scripts --no-audit --no-fund && npm test && npm run build)
git diff --exit-code -- tools/viewport/vendor
mkdir "$private"
db="mechanical_$$"
createdb "$db"
warm=kernels/database/warm
psql -Xq -v ON_ERROR_STOP=1 -d "$db" -f "$warm/schema.sql" \
  -f "$warm/migrations/002-structural-recipes.sql" -f "$warm/migrations/003-composed-recipes.sql"
mechanical="dbname=$db"
here=engine/tests/snode_comparison
clang++-15 -std=c++17 -O2 -Wall -Wextra -Werror -Ikernels/database -I"$warm" \
  -Itools/viewport/vendor -I"$(pg_config --includedir)" "$here/selection_fixture.cpp" \
  "$build/libwarm_toolbox.a" "$build/libwarm_values.a" -lpq -o "$private/producer"
HCP_WARM_TEST_CONNINFO="$mechanical" "$private/producer" "$here/rollers.json" "$(sha256sum "$here/rollers.json" | cut -d' ' -f1)" "$private" > "$private/whole.context"
HCP_WARM_TEST_CONNINFO="$mechanical" HCP_RETAINED_WARM_CONTEXT="$(cat "$private/whole.context")" \
  bash "$here/check-operator.sh" "$build" "$prepared" "$private/control"
bash "$here/check-folded.sh" "$build" "$prior" "$private/replay" "$mechanical" "$private"
```

## Limits

This covers ordinary composed Warm v3 CPU publications with one
centred sphere per declared definition. Explicit surfaces, contact
and focal recipes and entirely flat inputs retain their previous
routes. CUDA, additional copies, removal, prepared profiles and
geometry overrides remain outside this owner. Positive exact masses,
the existing conservative summed path limit of 2²⁴, exact FP32
radii, index range and complete owning-level cover still apply.
V5 still requires the exact disclosed poses and manifest, a zero
frame anchor and a clear fit. It carries no prior motion or random
stream. This evidence covers the observed restart sequence.
The separate Cold endpoint question on #138 remains open.
