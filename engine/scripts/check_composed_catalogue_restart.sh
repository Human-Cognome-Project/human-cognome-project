#!/usr/bin/env bash
# Exercise the full retained v3 catalogue using its configured Warm publication.
set -euo pipefail
umask 077
: "${HCP_WARM_TEST_CONNINFO:?Set the isolated Warm store connection}"
: "${HCP_RETAINED_WARM_CONTEXT:?Set its trusted manager instance and exact composed recipe pins}"

repo=$(git rev-parse --show-toplevel)
build=$(realpath "${HCP_FULL_COMPOSED_BUILD:-$repo/engine/build}")
out=$(realpath -m "${1:?Pass a new evidence directory}")
mkdir "$out" "$out/warm-only"
git -C "$repo" rev-parse HEAD 'HEAD^{tree}' > "$out/source.txt"

source "$build/engine-env.sh"
cat > "$out/producer.commands" <<'COMMANDS'
open
tick 1
expand 465 . 0 0/0
tick 1
expand 465 . 0 0/0 0/1
tick 1
save expanded.v5
quit
COMMANDS
cat > "$out/warm-only/receiver.commands" <<'COMMANDS'
tick 1
quit
COMMANDS

cd "$out"
env -u HCP_CORE_TEST_CONNINFO -u HCP_LING_TEST_CONNINFO \
  "$build/viewport/viewport_live_study" --retained --paused --threads 2 --direct \
  --dt 0.000001 --commands producer.commands > producer.jsonl
manifest=(hcp-template-*.json)
test "${#manifest[@]}" -eq 1
cp expanded.v5 "${manifest[0]}" warm-only/

cd warm-only
env -u HCP_CORE_TEST_CONNINFO -u HCP_LING_TEST_CONNINFO \
  "$build/viewport/viewport_live_study" --retained --paused --threads 2 --direct \
  --load expanded.v5 --commands receiver.commands > receiver.jsonl
node "$repo/tools/viewport/tests/check-composed-v5-replay.mjs" \
  expanded.v5 ../producer.jsonl receiver.jsonl | tee verified.log
jq -e -s '
  map(select(.command == "create")) | length == 1 and
  (.[0] | (.live_occurrences|length) == 2135 and
  (.source_occurrences|length) == 2136 and (.live_fields|length) == 3010 and
  (.participation|length) == 8840)
' receiver.jsonl > /dev/null
