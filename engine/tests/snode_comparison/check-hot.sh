#!/usr/bin/env bash
set -euo pipefail
# shellcheck source=roster-check.sh
source "$(dirname "$0")/roster-check.sh"
send 'select 465 . 0 0/0 0/1'
send tick
send 'checkpoint-v5 control.v5'
send 'audit control'
cp control.v5 original
mapfile -t folded < <(awk '$1 ~ /^[0-9]+$/ && $1 != 465 { print $1 }' control.poses)
removed=${folded[0]}
survivor=${folded[1]}
send "drop $removed"
send 'audit absent'
send 'checkpoint-v5 unavailable.v5'
send 'probe-v5 incomplete.v5 control.v5'
send 'hot removed.hot'
send 'audit unchanged'
finish_writer
grep -Fx 'refused checkpoint roster' writer.log
test "$(grep -c '^refused ' writer.log)" = 1
test ! -e unavailable.v5
compare_frame absent unchanged
cmp absent.claims unchanged.claims
awk -v id="$removed" '$1!=id' control.poses > surviving
cmp surviving absent.poses
grep -q "^$survivor " absent.poses
grep -q "^E $removed absent$" removed.hot
grep -q "^E $survivor folded$" removed.hot
grep -q '^E 465 parts ' removed.hot
for path in 465 465/0 465/0/0 465/0/1; do grep -q "^$path " absent.poses; done

# All first-frame evidence is emitted before ready. No edit log is read.
reject invalid.log 'saved positions differ from the composed disclosure' ordinary incomplete.v5
sed "/^E $removed /d" removed.hot > missing-entry.hot
reject entry.log 'missing Hot membership' hot missing-entry.hot
sed "/^X $survivor /d" removed.hot > missing-pose.hot
reject pose.log 'missing or mismatched Hot pose' hot missing-pose.hot
sed '1s/^comparison-hot-1 /comparison-hot-1 wrong-/' removed.hot > wrong.hot
reject wrong.log 'Hot reference mismatch' hot wrong.hot
sed '$s/^/0/' removed.hot > damaged.hot
reject damaged.log 'Hot witness checksum' hot damaged.hot
bad=$(jq -ce '.composed_recipe.revision=.instance' <<<"$HCP_RETAINED_WARM_CONTEXT")
HCP_RETAINED_WARM_CONTEXT="$bad" reject revision.log 'publication head differs from requested revision' hot removed.hot
bad=$(jq -ce '.instance=.composed_recipe.revision' <<<"$HCP_RETAINED_WARM_CONTEXT")
HCP_RETAINED_WARM_CONTEXT="$bad" reject owner.log 'bundle owner' hot removed.hot
mkdir fresh
cp removed.hot fresh/
(
cd fresh
HCP_RETAINED_FIRST=restored "${study[@]}" hot removed.hot > restored.log <<COMMANDS
tick
audit advanced
add $removed
audit returned
checkpoint-v5 returned.v5
quit
COMMANDS
cmp removed.hot ../removed.hot
compare_frame ../absent restored
awk -v id="$removed" '$1!=id' returned.poses > surviving
cmp surviving advanced.poses
cmp returned.rows ../control.rows
cmp returned.ordered ../control.ordered
if grep '^refused ' restored.log; then exit 1; fi
)
for name in fresh/returned control; do
  HCP_RETAINED_FIRST="$name-first" "${study[@]}" ordinary "$name.v5" </dev/null > "$name.log"
  compare_frame "$name" "$name-first"
done
cmp original control.v5
manifest=(hcp-template-*.json)
test "${#manifest[@]}" = 1
cmp "${manifest[0]}" "fresh/${manifest[0]}"
finish_checks "$removed" "$survivor"
echo 'Hot comparison and V5 boundary passed.'
