#!/usr/bin/env bash
# Use the retained #640 fixture captures and the same trusted ticket.
set -euo pipefail
umask 077
: "${HCP_RETAINED_WARM_CONTEXT:?configured composed publication required}"
: "${HCP_WARM_TEST_CONNINFO:?dedicated Warm store required}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
cpu=$(realpath "${1:?snode_cost build}")
reference=$(realpath "${2:?check-catalogue.sh output directory}")
out=$(realpath -m "${3:?new output directory}")
mkdir "$out"
# shellcheck disable=SC1091
source "$cpu/engine-env.sh"
cd "$out"
before_input() {
  awk '/^frame / { observed=1 } /^ready$/ { ok=observed; exit } END { exit !ok }' "$1"
}
"$reference/check" "$reference/composed.jsonl" "$reference/warm-only/continued.jsonl" ref > oracle.log
study=("$cpu/snode_cost" 1 exchange retained)
# The reference point study is densely overlapping. Exact restore cannot
# grant it new coordinates. Both inputs must remain unchanged.
original="$reference/warm-only/expanded.v5"
cp "$original" prior
if "${study[@]}" "$original" </dev/null > conflict.log 2>&1; then exit 1; fi
grep 'overlapping V5 spans' conflict.log
cmp prior "$original"
"${study[@]}" > writer.log <<'COMMANDS'
audit folded
select 465 . 0 0/0
audit partial
select 465 . 0 0/0 0/1
audit both
tick
audit writer
checkpoint-v5 live.v5
select 465 0/0
audit refused
quit
COMMANDS
before_input writer.log
cmp folded.rows ref0
cmp partial.rows ref2
cmp both.rows ref4
cmp writer.rows ref5
grep -Fx 'refused uncovered parcel' writer.log
test "$(grep -c '^refused ' writer.log)" = 1
cmp refused.poses writer.poses
cmp refused.rows writer.rows
cmp refused.claims writer.claims
mkdir warm-only
cp live.v5 hcp-template-*.json warm-only/
(
  cd warm-only
  "${study[@]}" live.v5 > reader.log <<'COMMANDS'
audit restored
tick
audit continued
select 465
audit refolded
select 465 . 0 0/0 0/1
audit reopened
select 465
tick
drop 465
add 465
audit returned
quit
COMMANDS
  before_input reader.log
  cmp live.v5 ../live.v5
  cmp restored.poses ../writer.poses
  cmp restored.rows ../writer.rows
  cmp continued.rows ../ref5
  cmp refolded.rows ../ref6
  cmp reopened.rows ../ref4
  cmp returned.rows ../ref6
  if grep '^refused ' reader.log; then exit 1; fi
)
test "$(psql -XAt --dbname="$HCP_WARM_TEST_CONNINFO" -c 'select count(*) from warm_toolbox.bundle_lease')" = 0
echo 'Retained full-span CPU study, ledger, V5 and roster checks passed.'

study=("$cpu/snode_cost" 2 exchange retained)
# Supply a valid save under a mismatched trusted configuration.
for key in owner revision; do
  case $key in
    owner) change='.instance=.composed_recipe.revision' ;;
    revision) change='.composed_recipe.revision=.instance' ;;
  esac
  changed=$(jq -ce "$change" <<<"$HCP_RETAINED_WARM_CONTEXT")
  if HCP_RETAINED_WARM_CONTEXT=$changed "${study[@]}" live.v5 </dev/null > "$key.log" 2>&1; then exit 1; fi
  if grep '^ready' "$key.log"; then exit 1; fi
done
grep -Fx 'snode comparison: bundle owner' owner.log
grep -Fx 'snode comparison: publication head differs from requested revision' revision.log
"${study[@]}" live.v5 > two.log <<'COMMANDS'
audit parallel
tick
audit second
drop 465
checkpoint-v5 unavailable.v5
add 465
audit complete
quit
COMMANDS
grep -Fx 'refused checkpoint roster' two.log
test "$(grep -c '^refused ' two.log)" = 1
test ! -e unavailable.v5
cmp parallel.rows writer.rows
cmp parallel.poses writer.poses
cmp second.rows warm-only/continued.rows
cmp second.poses warm-only/continued.poses
cmp complete.rows ref6
cmp live.v5 warm-only/live.v5
test "$(psql -XAt --dbname="$HCP_WARM_TEST_CONNINFO" -c 'select count(*) from warm_toolbox.bundle_lease')" = 0
echo 'CPU 2 restore, continuation and invalid ticket controls passed.'
