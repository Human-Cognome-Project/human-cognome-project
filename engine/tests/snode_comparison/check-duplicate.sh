#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
choice=${3:-2000}
hot=${4:-4294967297}
# shellcheck source=roster-check.sh
source "$here/roster-check.sh"

# Only newly exposed paths can obtain new claims. The remaining
# paths retain their exact positions and first claims across each edit.
preserved() {
  local suffix
  for suffix in poses claims; do
    gawk -v skip="$3" -v suffix="$suffix" '
      suffix=="claims" && FNR==1 {next}
      ARGIND==1 && (!skip || ($1!=skip && index($1,skip "/")!=1)) {expected[$1]=$0}
      ARGIND==2 && ($1 in expected) {
        if ($0!=expected[$1]) exit 1
        delete expected[$1]
      }
      END {if (length(expected)) exit 1}
    ' "$1.$suffix" "$2.$suffix"
  done
}
send 'audit initial'
send 'checkpoint good.study'
cp good.study original
manifest=(hcp-template-*.json)
test "${#manifest[@]}" = 1
cp "${manifest[0]}" original.manifest

# Choose a branching contributor from the live pair command, then use
# its declared ordinals for both selections. The neighbour stays folded.
send "pair $choice"
read -r _ field source_id neighbour < <(grep '^watch ' writer.log)
mapfile -t selections < <(grep '^select ' writer.log)
read -r _ id paths <<<"${selections[0]}"
test "$id" = "$source_id"
awk '{for(i=1;i<=NF;i++) {p=$i; sub(/(^|\/)[0-9]+$/,"",p); if($i!="." && ++n[p]>1) ok=1}} END {exit !ok}' <<<"$paths"
send "${selections[0]}"
send 'audit single'
send "duplicate $source_id $neighbour"
send "duplicate $source_id -1"
send "duplicate $source_id $hot"
send "watch $field $hot $source_id"
send 'audit mixed'
send tick
send 'audit moved'
if [[ ${5:-} == original-first ]]; then
  # shellcheck source=check-identity.sh
  source "$here/check-identity.sh"
  exit 0
fi
send "select $hot $paths"
send 'audit both'
send tick
send 'audit advanced'
send 'checkpoint both.study'
send 'audit refused'
compare_frame advanced refused
cmp advanced.claims refused.claims
cmp advanced.detail refused.detail
cmp good.study original
cmp "${manifest[0]}" original.manifest
test ! -e both.study
send "drop $hot"
send 'audit survivor'
send tick
send 'audit final'
send 'checkpoint final.study'
finish_writer

grep '^refused ' writer.log | cmp - <(printf '%s\n' 'refused expected fresh Hot ID' \
  'refused expected fresh Hot ID' 'refused unknown or empty study membership')
cmp good.study original
cmp "${manifest[0]}" original.manifest
preserved single mixed ""
preserved moved both ""
preserved advanced survivor "$hot"
for sample in survivor final; do
  cmp single.ordered "$sample.ordered"
  cmp single.rows "$sample.rows"
  tail -n +2 "$sample.claims" | cmp - <(tail -n +2 single.claims)
done

mkdir fresh
cp final.study "${manifest[0]}" fresh/
(
  cd fresh
  HCP_RETAINED_FIRST=resume HCP_RETAINED_WATCH="$field $neighbour $source_id" \
    "${study[@]}" final.study </dev/null > reader.log
  compare_frame ../final resume
  awk '/^field / {active=1} /^ready$/ {exit} active' reader.log > resume.report
)
gawk -v names="mixed moved both advanced survivor final" '
  BEGIN { n=split(names,labels," ") }
  /^field / { active=labels[++i] ".report" }
  /^ready$/ { active="" }
  active { print >active }
  END { if (n!=i) exit 1 }
' writer.log
check() {
  gawk -v field="$field" -v a="${5:-$hot}" -v b="$source_id" -v tick="$2" -v step="$3" \
    -v modeA="$4" -v modeB=expanded -f "$here/check-inspect.awk" \
    "$1".{poses,ordered,rows,detail,report}
}
check mixed 0 0 folded
check moved 1 1 folded
check both 1 0 expanded
check advanced 2 1 expanded
check survivor 2 0 absent
check final 3 1 absent
check fresh/resume 0 0 folded "$neighbour"
gawk -v original="$source_id" -v hot="$hot" -v field="$field" \
  -f "$here/check-duplicate.awk" advanced.{claims,detail,ordered}
echo "V1 refused, original save, manifest and live frame unchanged"
echo "Survivor $source_id restored before input, Hot ID $hot absent"
# shellcheck disable=SC2119
finish_checks
