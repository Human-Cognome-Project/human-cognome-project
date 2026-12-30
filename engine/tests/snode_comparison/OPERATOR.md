# Ordinary composed CPU operator

This records the initial cross-scale scope at #651. See the
[folded and same-level extension](FOLDED.md) for the current domain,
catalogue comparison and additional replay. The later
[CPU and CUDA round trip](COMPOSED-CUDA.md) covers device selection
and expanded V5 restore for the shared digit catalogue.

[Assignment on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation)
· [Replay](check-operator.sh) · [Frame assertions](../../../tools/viewport/tests/check-snode-operator.mjs)
· [Local results](operator-trace.txt)

This review branch starts at #649, `9de34fb335c433f6614a6c81dd701c6cc756322a`.
The [existing mechanical declaration](rollers.json) has SHA-256
`c4e25a086c441c519889d560310dc8f2cc685e21dbd57080b45845e1d12adaa5`.
Each fixture publication has fresh revision pins. The checker compares
the selection, revision, study and occurrence identities within the run.
Only the isolated test store receives a fixture. The ordinary operator
takes one guarded reader lease per process.

## Route and supported domain

The [operator](../../../tools/viewport/native/letter_capture.cpp) chooses
the [engine owner](../../src/assembly/composed_snode.cpp) after guarded
acquisition and logical assembly, before building either prepared
submission. Both bare `open` and fresh `--load` use that decision.
The publication instance authorizes the reader. The local study owner
is separate. Exposure views share the exact acquired reference and
must match that owner and study. Refused fits leave the committed
positions, claims, field links and tick available. No retry on another
owner occurs.

The first domain is ordinary Warm v3 composition with a complete
declared tree, at least one construction edge, every edge descending
one primary scale step, whole constituent contributions, and a single
centred sphere per structural definition. All roots and the ancestors
of every disclosed path stay active. Units scale the supplied radius.
The owner checks exact FP32 radii, positive masses, a conservative
exact FP32 integer bound on summed path mass (2^24), and native index
range. Paths retain the full Warm entry and ordinal identity. The
dense array indices are local.

Other profiles, including same-level residuals, unlisted detail,
explicit surfaces, focal and contact recipes, retain the prior route.
A converted publication requires CPU and the complete, zero-anchor
FP32 V5 roster including organizers. An overlapping point save fails
full-span admission. V5 continues to store positions and disclosure.
The saved tick is reported separately and the local clock starts at
zero on restore. A prior preferred-point displacement, hidden offsets
and random stream state are outside V5. The two tested restarts both
advanced to the same positions.

The [client](../../../tools/viewport/native/composed_study.cpp) supports
stepping, pacing, observation, per-entry expand/refold, watch snapshots
and save/load. It exposes exact source and receiver records. The existing
snapshot schema describes flat native body records with no prepared
generation. The source identifies `composed_snode`. Prepared response
packets are unavailable. Extra copies, roster removal, geometry work
overrides, CUDA and prepared profiling still need separate work.
The test exercises neither the multilingual same-level catalogue nor
the deferred #650 seed.

## What executes

* Once per acquisition, assembly indexes public paths in parent-first
  order, resolves membership closure and sizes possible links. It
  uploads root pin indices, ordered child targets, per-pin group ranges,
  path addresses, upward links and radii. Temporary upload vectors
  expire. Warm and its immutable logical view remain available for
  authorization and the existing V5 manifest.
* At edits the host validates disclosure through `select_composed`,
  sends proposed modes and new seeds or decoded poses, and retains
  the selected IDs for survival checks. Fitting takes place in scratch
  before publication. The host keeps ID-to-slot and reverse maps for
  edits, observations and save. It has no source or receiver schedule.
* On each publication the [compiled traversal](../../src/field/composed_kernels.cpp)
  visits each occurrence, takes its ordered children from the shared
  definition range, propagates their pin indices and resolves the
  nearest disclosed cover. Every exposed definition and membership
  opens its fields. An exposed child opens its ordinal and organizer
  fields. Hidden shares can still contribute to an open field.
  The leaf walk credits a membership once per parcel. Local child
  shares, organizer responses and contextual reads stay distinct.
* The next motion kernel follows the native per-body link chain.
  It averages weighted offsets in FP32. The parent contributes its
  fitted displacement. The completed request uses the retained
  one-bit publication rule. The centred-sphere solver adapts the
  [retained ray and stationary-claim checks](span_native.inc). Its
  clearance tests use double precision. The native publication
  rebuilds centres and preferred changes. Only fit status crosses
  back during a tick. Command observations read completed values.
  Traversal and fit use ordered loops and the layout reserves a link
  upper bound. Throughput and large-study memory remain unqualified.

## Evidence

The two roller occurrences `0/0` and `0/2` occupy distinct slots
and resolve the same definition Z3. Their ordinal inputs at the
carriage are (0,3) and (2,3). Its local centre takes (0,3), (1,5),
(2,3). The shared Z4 definition takes 5 from the exposed hub and
5 from the folded bracket. The line receives 18 and inspection 11.
The expanded ledger has nine fields, 20 sources and 23 reads.
The prepared point control agrees on identities, ordinals, roles
and weights. Each SNode centre is checked against its own positions.

The ordinary run and a second link of the same objects each check
15 frames across two processes. The guarded link exits 97 on either
prepared submission builder, session submission, session or harness
tick, or session restore. The prepared fixture trips the guard. Both
SNode runs check five native child visits per traversal, the native
traversal counter through edits and restart, and unchanged observations
around a rejected path. The counter advances on publication, stays
fixed on observation and refusal, and restarts in the fresh process.
The comparison uses no second simulation inside the studied process.

## Reproduce

Use Linux, Bash, Ninja, Clang and LLVM 15, PostgreSQL 16, Node 24 and
the locked viewport dependencies. Build the [matched CPU fork](../../../.github/workflows/native-engine-cpu.yml)
first, Taichi subtree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`.
Run from this checkout with a fresh private directory path and an
existing prepared binary in `control`. The control is needed only
for the differential regression. It can be saved from this same
build command at #649 before switching branches. The local run reused
the matching #650 build whose engine and viewport trees are identical
to #649. The integrated build used this checkout's headers and the
matching previously built fork archives and runtime bitcode.

```bash
set -euo pipefail
umask 077
build="$PWD/engine/build"
private="$PWD/../operator-$$"
: "${control:?path to the prepared viewport_live_study binary}"
cmake -S engine -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++-15 -DENGINE_LLVM_CONFIG="$(command -v llvm-config-15)" \
  -DENGINE_TAICHI_CUDA=OFF -DHCP_WITH_WARM_INTEGRATION=ON -DHCP_WITH_VIEWPORT=ON
cmake --build "$build" -j4 --target viewport_live_study viewport_prepared_retained_profile_test viewport_options_test
ctest --test-dir "$build" -R '^viewport_(options_test|composed_|point_targets)' -j2 --output-on-failure
(cd tools/viewport && npm ci --ignore-scripts --no-audit --no-fund && npm test && npm run build)
git diff --exit-code -- tools/viewport/vendor
mkdir "$private"
db="operator_$"
createdb "$db"
warm=kernels/database/warm
psql -Xq -v ON_ERROR_STOP=1 -d "$db" -f "$warm/schema.sql" \
  -f "$warm/migrations/002-structural-recipes.sql" -f "$warm/migrations/003-composed-recipes.sql"
export HCP_WARM_TEST_CONNINFO="dbname=$db"
here=engine/tests/snode_comparison
clang++-15 -std=c++17 -O2 -Wall -Wextra -Werror -Ikernels/database -I"$warm" \
  -Itools/viewport/vendor -I"$(pg_config --includedir)" "$here/selection_fixture.cpp" \
  "$build/libwarm_toolbox.a" "$build/libwarm_values.a" -lpq -o "$private/producer"
"$private/producer" "$here/rollers.json" "$(sha256sum "$here/rollers.json" | cut -d' ' -f1)" > "$private/context"
HCP_RETAINED_WARM_CONTEXT=$(cat "$private/context")
export HCP_RETAINED_WARM_CONTEXT
bash "$here/check-operator.sh" "$build" "$control" "$private/run"
```

For the ordinary route alone, source `"$build/engine-env.sh"`, use the
same exported context and connection, then run the following in a
fresh private directory. The final process intentionally returns 1
for the invalid path. Keep contexts, raw captures and saves private.

```bash
source "$build/engine-env.sh"
printf '%s\n' open 'tick 1' 'expand 0 . 0 1 2' 'tick 1' observe 'save current.v5' 'refold 0' 'load current.v5' 'tick 1' quit > live
printf '%s\n' observe 'expand 0 . 9' observe 'tick 1' 'refold 0' quit > resume
"$build/viewport/viewport_live_study" --retained --paused --threads 2 --commands live
"$build/viewport/viewport_live_study" --retained --paused --threads 2 --load current.v5 --commands resume
```
