#!/usr/bin/env bash
# Dedicated full catalogue fixture. Keep captures and manager references private.
set -euo pipefail
umask 077
: "${HCP_RETAINED_WARM_CONTEXT:?trusted v3 context required}"
: "${HCP_WARM_TEST_CONNINFO:?dedicated Warm fixture required}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?Warm and viewport engine build}")
out=$(realpath -m "${2:?new output directory}")
here="$repo/engine/tests/snode_comparison"
tests="$repo/tools/viewport/tests"
mkdir "$out" "$out/warm-only"
git -C "$repo" rev-parse HEAD 'HEAD^{tree}' > "$out/source.txt"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
"${CXX:-clang++-15}" -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror \
  -I"$repo/kernels/database" -I"$repo/kernels/database/warm" \
  -I"$repo/tools/viewport/vendor" -I"$(pg_config --includedir)" \
  "$here/catalogue_check.cpp" "$build/libwarm_toolbox.a" "$build/libwarm_values.a" \
  -lpq -o "$out/check"
run=("$build/viewport/viewport_live_study" --retained --paused --threads 2 --direct --dt 0.000001)
cd "$out"
printf '%s\n' open 'tick 1' 'expand 465 . 0 0/0' 'tick 1' 'expand 465 . 0 0/0 0/1' 'tick 1' > mixed
cat mixed > composed.commands
printf '%s\n' 'refold 465' 'tick 1' quit >> composed.commands
"${run[@]}" --response-work-limit 1000000000 --commands composed.commands > composed.jsonl
node "$tests/check-composed-retained-catalogue.mjs" composed.jsonl
cat mixed > save.commands
printf '%s\n' 'save expanded.v5' quit >> save.commands
"${run[@]}" --commands save.commands > producer.jsonl
manifest=(hcp-template-*.json)
test "${#manifest[@]}" -eq 1
cp expanded.v5 "${manifest[0]}" warm-only/
cd warm-only
printf '%s\n' 'tick 1' 'refold 465' 'tick 1' quit > continue.commands
"${run[@]}" --response-work-limit 1000000000 --load expanded.v5 \
  --commands continue.commands > continued.jsonl
node "$tests/check-composed-v5-replay.mjs" expanded.v5 ../producer.jsonl continued.jsonl
../check ../composed.jsonl continued.jsonl | tee ../comparison.txt
test "$(psql -XAt --dbname="$HCP_WARM_TEST_CONNINFO" -c 'SELECT count(*) FROM warm_toolbox.bundle_lease')" = 0
