#!/usr/bin/env bash
# Run only on the isolated function_seed.py cluster. Keep all captures private.
set -euo pipefail
umask 077
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
: "${PGHOST:?set the isolated cluster socket directory}"
[[ $PGHOST == /* ]]
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?Release Warm viewport build}")
seed=$(realpath "${2:?#658 covered seed directory}")
out=$(realpath -m "${3:?fresh replay directory}")
mkdir "$out"
cd "$repo"
t=tools/linguistics
warm=kernels/database/warm
"${CXX:-clang++-15}" -std=c++17 -O2 -Wall -Wextra -Werror \
  -Ikernels/database -Iengine/tests/snode_comparison -Itools/viewport/vendor \
  -I"$(pg_config --includedir)" "$t/primary_study.cpp" \
  "$build/libwarm_toolbox.a" "$build/libwarm_values.a" -lpq -o "$out/publish"
trial=$(cat "$seed/trial")
[[ $trial =~ ^trial_[0-9a-f]{12}$ ]]
db="${trial}_primary_$$"
createdb "$db"
psql -Xq -v ON_ERROR_STOP=1 -d "$db" -f "$warm/schema.sql" \
  -f "$warm/migrations/002-structural-recipes.sql" -f "$warm/migrations/003-composed-recipes.sql"
cd "$out"
# Bind each source to its seed digest and the exact committed changes.
fingerprint() {
  {
    echo "$1"
    cat "$seed/added.json" "$seed/removed.json"
    if [[ -f "$seed/hierarchy.json" ]]; then cat "$seed/hierarchy.json"; fi
  } | sha256sum | cut -d' ' -f1
}
"$out/publish" "$trial" "$seed/study.json" "$db" \
  "$(fingerprint f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121)" \
  "$(fingerprint 9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296)"
cmp primary.rows primary.acquired
export HCP_WARM_TEST_CONNINFO="dbname=$db"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
# shellcheck disable=SC1091
source "$repo/engine/tests/snode_comparison/operator-common.sh"
: "${binary:?operator path}"
snapshot start
args=(--retained --paused --threads 2 --direct --dt 0.000001)
export HCP_RETAINED_WARM_CONTEXT
HCP_RETAINED_WARM_CONTEXT=$(cat primary.context)
"$build/$binary" "${args[@]}" --commands live > live.jsonl
snapshot finish
cmp start.reference finish.reference
read -r x y z < start.leases
read -r a b c < finish.leases
test "$y" = "$b"
test "$((a-x))" = 1
test "$((c-z))" = 1
echo "Warm unchanged, one operator lease acquired and released"
node "$repo/$t/check-primary.mjs" "$seed/study.json"
