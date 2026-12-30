#!/usr/bin/env bash
# Run only on the isolated function_seed.py cluster. Keep all captures private.
set -euo pipefail
umask 077
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?Release Warm viewport build}")
seed=$(realpath "${2:?private function_seed.py output directory}")
out=$(realpath -m "${3:?fresh replay directory}")
mkdir "$out"
cd "$repo"
t=tools/linguistics
warm=kernels/database/warm
"${CXX:-clang++-15}" -std=c++17 -O2 -Wall -Wextra -Werror \
  -Ikernels/database -Iengine/tests/snode_comparison -Itools/viewport/vendor \
  -I"$(pg_config --includedir)" "$t/endpoint_study.cpp" \
  "$build/libwarm_toolbox.a" "$build/libwarm_values.a" -lpq -o "$out/publish"
trial=$(cat "$seed/trial")
[[ $trial =~ ^trial_[0-9a-f]{12}$ ]]
db="${trial}_scope_$$"
createdb "$db"
psql -Xq -v ON_ERROR_STOP=1 -d "$db" -f "$warm/schema.sql" \
  -f "$warm/migrations/002-structural-recipes.sql" -f "$warm/migrations/003-composed-recipes.sql"
cd "$out"
# Bind each source to its seed digest and the exact committed changes.
fingerprint() {
  { echo "$1"; cat "$seed/added.json" "$seed/removed.json"; } | sha256sum | cut -d' ' -f1
}
"$out/publish" "$trial" "$seed/study.json" "$repo/tools/linguistics/endpoint-study.json" "$db" \
  "$(fingerprint f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121)" \
  "$(fingerprint 9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296)"
cmp before.rows before.acquired
cmp after.rows after.acquired
export HCP_WARM_TEST_CONNINFO="dbname=$db"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
# shellcheck disable=SC1091
source "$repo/engine/tests/snode_comparison/operator-common.sh"
: "${binary:?operator path}"
status=0
"$out/guarded" --paused </dev/null > trap.log 2>&1 || status=$?
test "$status" = 97
echo "Prepared control intercepted $status"
printf '%s\n' open 'tick 1' quit > baseline
printf '%s\n' 'tick 1' 'refold 3' 'tick 1' quit > resume
snapshot start
args=(--retained --paused --threads 2 --direct --dt 0.000001)
for kind in ordinary guarded; do
  mkdir "$kind-run"
  cd "$kind-run"
  exe="$build/$binary"
  if [[ "$kind" == guarded ]]; then exe="$out/guarded"; fi
  echo "$kind"
  HCP_RETAINED_WARM_CONTEXT=$(cat ../before.context)
  export HCP_RETAINED_WARM_CONTEXT
  "$exe" "${args[@]}" --commands ../baseline > before.jsonl
  HCP_RETAINED_WARM_CONTEXT=$(cat ../after.context)
  "$exe" "${args[@]}" --commands ../live > live.jsonl
  mkdir fresh
  cp expanded.v5 hcp-template-*.json fresh/
  (cd fresh && "$exe" "${args[@]}" --load expanded.v5 --commands ../../resume > restart.jsonl)
  node "$repo/tools/viewport/tests/check-function-endpoints.mjs" "$seed/study.json" "$repo/$t/endpoint-study.json"
  cd ..
done
snapshot finish
cmp start.reference finish.reference
read -r x y z < start.leases
read -r a b c < finish.leases
test "$y" = "$b"
test "$((a-x))" = 6
test "$((c-z))" = 6
echo "Warm unchanged, lease inserts=6 releases=6 remaining=0"
