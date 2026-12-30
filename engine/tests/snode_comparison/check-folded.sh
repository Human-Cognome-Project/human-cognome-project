#!/usr/bin/env bash
# HCP_* designates the isolated catalogue. Supply the separate mechanical
# store and its three private manager contexts as the last two arguments.
set -euo pipefail
umask 077
: "${HCP_WARM_TEST_CONNINFO:?dedicated catalogue store}"
: "${HCP_RETAINED_WARM_CONTEXT:?retained catalogue publication}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?Release Warm viewport build}")
control=$(realpath "${2:?operator binary at 1ecab707}")
out=$(realpath -m "${3:?fresh private directory}")
mechanical=${4:?private mechanical conninfo}
contexts=$(realpath "${5:?selection_fixture output directory}")
mkdir "$out"
cd "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
# shellcheck disable=SC1091
source "$repo/engine/tests/snode_comparison/operator-common.sh"
: "${binary:?operator path}"
sha256sum "$control" "$build/$binary"
status=0
./guarded --paused </dev/null > trap.log 2>&1 || status=$?
test "$status" = 97
echo "Prepared fixture intercepted, status=$status"
finish() {
  snapshot finish
  cmp start.reference finish.reference
  read -r acquired changed released < start.leases
  read -r a b c < finish.leases
  test "$changed" = "$b"
  test "$((a-acquired))" = "$1"
  test "$((c-released))" = "$1"
  echo "Reference unchanged, lease inserts=$1 releases=$1 remaining=0"
}

args=(--retained --paused --threads 2 --direct --dt 0.000001)
check="$repo/tools/viewport/tests/check-folded.mjs"
(
  export HCP_WARM_TEST_CONNINFO="$mechanical"
  mkdir mechanical
  cd mechanical
  snapshot start
  printf '%s\n' open 'tick 1' 'expand 0 . 0 1 2' 'tick 1' quit > commands
  for variant in whole same implicit; do
    HCP_RETAINED_WARM_CONTEXT=$(cat "$contexts/$variant.context")
    "$control" "${args[@]}" --response-work-limit 1000000 --commands commands > "$variant.before"
    "$build/$binary" "${args[@]}" --commands commands > "$variant.ordinary"
    "$out/guarded" "${args[@]}" --commands commands > "$variant.guarded"
  done
  HCP_RETAINED_WARM_CONTEXT=$(cat "$contexts/same.context")
  printf '%s\n' open 'expand 0 . 0 1 2' 'expand 99 . 1' 'tick 1' quit > partial
  "$control" "${args[@]}" --response-work-limit 1000000 --commands partial > partial.before
  "$out/guarded" "${args[@]}" --commands partial > partial.guarded
  node "$check" mechanical
  finish 11
)

snapshot start
printf '%s\n' open 'tick 1' 'expand 465 . 0 0/0' 'tick 1' 'expand 465 . 0 0/0 0/1' 'tick 1' > mixed
cp mixed baseline
printf '%s\n' 'refold 465' 'tick 1' quit >> baseline
"$control" "${args[@]}" --response-work-limit 1000000000 --commands baseline > prepared.jsonl
cp mixed live
printf '%s\n' observe 'expand 465 . 0 0/2' observe 'save full.v5' 'refold 465' 'tick 1' 'load full.v5' 'tick 1' quit >> live
printf '%s\n' 'tick 1' 'refold 465' 'tick 1' quit > restart
for kind in ordinary guarded; do
  echo "$kind"
  mkdir "$kind-run"
  cd "$kind-run"
  exe=$build/$binary
  if [[ $kind == guarded ]]; then exe=$out/guarded; fi
  status=0
  "$exe" "${args[@]}" --commands ../live > live.jsonl || status=$?
  test "$status" = 1
  mkdir fresh
  cp full.v5 hcp-template-*.json fresh/
  (cd fresh && "$exe" "${args[@]}" --load full.v5 --commands ../../restart > restart.jsonl)
  node "$check" catalogue
  cd ..
done
finish 5
