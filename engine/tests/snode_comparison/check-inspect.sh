#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
choice=${3:-1}
# shellcheck source=roster-check.sh
source "$here/roster-check.sh"

reports() {
  if grep '^refused ' "$1"; then exit 1; fi
  awk -v names="$2" '
    BEGIN { n=split(names,labels," ") }
    /^field / { active=labels[++i] ".report" }
    /^ready$/ { active="" }
    active { print >active }
    END { if (n!=i) exit 1 }
  ' "$1"
}

send 'audit before'
send "pair $choice"
watch=$(grep '^watch ' writer.log)
read -r _ field left right <<<"$watch"
mapfile -t selections < <(grep '^select ' writer.log)
test "${#selections[@]}" = 2
send "$watch"
send 'audit folded'
compare_frame before folded
cmp before.claims folded.claims
cmp before.detail folded.detail
send "${selections[1]}"
send 'audit single'
send "${selections[0]}"
send 'audit both'
send tick
send 'audit prior'
send "drop $left"
send 'audit after'
send tick
send 'audit saved'
send 'watch off'
send observe
send 'checkpoint saved.study'
finish_writer
reports writer.log 'folded single both prior after saved'
# Only the removed tree loses its claims and poses during the edit.
awk -F'[ /]' -v id="$left" '$1!=id' prior.poses | cmp - after.poses
awk -F'[ /]' -v id="$left" 'NR>1 && $1!=id' prior.claims > kept
tail -n +2 after.claims | cmp kept -
mkdir fresh
cp saved.study hcp-template-*.json fresh/
(
  cd fresh
  HCP_RETAINED_WATCH="$field $left $right" HCP_RETAINED_FIRST=resume "${study[@]}" saved.study >reader.log <<COMMANDS
add $left
audit returned
${selections[0]}
audit again
tick
audit final
quit
COMMANDS
  reports reader.log 'resume returned again final'
  awk '/^field / {seen++} /^ready$/ {exit seen!=1}' reader.log
  compare_frame ../saved resume
  for suffix in rows ordered; do
    cmp "returned.$suffix" "../single.$suffix"
    cmp "again.$suffix" "../both.$suffix"
    cmp "final.$suffix" "../both.$suffix"
  done
)
check() {
  gawk -v field="$field" -v a="$left" -v b="$right" -v tick="$2" -v step="$3" \
    -v modeA="$4" -v modeB="$5" -f "$here/check-inspect.awk" \
    "$1".{poses,ordered,rows,detail,report}
}
echo "field=$field removed=$left survivor=$right"
check folded 0 0 folded folded
check single 0 0 folded expanded
check both 0 0 expanded expanded
check prior 1 1 expanded expanded
check after 1 0 absent expanded
check saved 2 1 absent expanded
check fresh/resume 0 0 absent expanded
check fresh/returned 0 0 folded expanded
check fresh/again 0 0 expanded expanded
check fresh/final 1 1 expanded expanded
# No fixed expanded control in this study.
# shellcheck disable=SC2119
finish_checks
