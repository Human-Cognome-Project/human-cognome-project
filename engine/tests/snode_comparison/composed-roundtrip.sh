#!/usr/bin/env bash
# Use one isolated, already published digit study. Never republish from Cold.
set -euo pipefail
umask 077
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?CUDA-enabled Release build}")
trial=$(realpath "${2:?decimal_seed.py output}")
reference="$trial/shared-run"
out=$(realpath -m "${3:?fresh private output directory}")
: "${HCP_WARM_TEST_CONNINFO:?select the isolated shared-run Warm database}"
mkdir "$out"
cd "$out"
cp "$reference"/{after.context,profile.json,after.rows,state-*.rows,live} .
cmp after.rows "$reference/after.acquired"
export HCP_RETAINED_WARM_CONTEXT
HCP_RETAINED_WARM_CONTEXT=$(cat after.context)
# shellcheck disable=SC1091
source "$build/engine-env.sh"
# shellcheck disable=SC1091
source "$repo/engine/tests/snode_comparison/operator-common.sh"
: "${binary:?operator path}"
status=0
"$out/guarded" --paused </dev/null > trap.log 2>&1 || status=$?
test "$status" = 97
echo "Prepared control intercepted $status"
printf '%s\n' observe 'tick 1' 'save gpu.v5' quit > cuda-commands
{ echo observe; cat "$reference/resume"; } > cpu-commands
args=(--retained --paused --threads 2)
snapshot start
# A valid checkpoint and reference with visibility removed must fail closed.
mkdir hidden
(
  cd hidden
  cp "$reference/ordinary-run"/{expanded.v5,hcp-template-*.json} .
  status=0
  CUDA_VISIBLE_DEVICES=-1 "$build/$binary" "${args[@]}" --cuda --load expanded.v5 \
    --commands ../cuda-commands > events.jsonl 2> error.log || status=$?
  test "$status" = 1
  grep -Fx 'CUDA requested but this build and driver expose no usable device' error.log
  test ! -e gpu.v5
  jq -es 'all(.[]; has("observation") | not)' events.jsonl >/dev/null
)
snapshot checked
cmp start.reference checked.reference
for kind in ordinary guarded; do
  echo "$kind"
  exe="$build/$binary"
  if [[ "$kind" == guarded ]]; then exe="$out/guarded"; fi
  mkdir -p "$kind-run"/{cuda,fresh}
  (
    cd "$kind-run"
    "$exe" "${args[@]}" --direct --dt 0.000001 --commands ../live > live.jsonl
    cp expanded.v5 hcp-template-*.json cuda/
    (cd cuda && "$exe" "${args[@]}" --cuda --load expanded.v5 \
      --commands ../../cuda-commands > restart.jsonl)
    cp cuda/gpu.v5 cuda/hcp-template-*.json fresh/
    (cd fresh && "$exe" "${args[@]}" --direct --load gpu.v5 \
      --commands ../../cpu-commands > restart.jsonl)
  )
done
snapshot finish
cmp start.reference finish.reference
read -r x y z < checked.leases
read -r a b c < finish.leases
test "$y" = "$b"
test "$((a-x))" = 6
test "$((c-z))" = 6
echo 'Warm unchanged, six successful leases acquired and released, none remaining'
for kind in ordinary guarded; do
  (cd "$kind-run" && node "$repo/tools/viewport/tests/check-selected-symbols.mjs" \
    "$trial/shared/study.json" ../profile.json --cuda-roundtrip)
done
