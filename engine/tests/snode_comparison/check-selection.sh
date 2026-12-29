#!/usr/bin/env bash
# One executable, one supplied v3 publication, one private output directory.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
variant=${3:?catalogue, whole or part}
case "$variant" in
  catalogue)
    a=937 b=938
    left='. 0 0/0 0/1' right='. 0 0/0 0/1'
    field=membership/02.02.00.00.01 ;;
  whole|part)
    a=0 b=99
    left='. 0 1 2' right='. 0 1'
    field=membership/00.00.00.00.Z7 ;;
  *) exit 2 ;;
esac
max=18446744073709551615
export HCP_RETAINED_RESERVE="$a $b $a"
# shellcheck source=roster-check.sh
source "$here/roster-check.sh"
sha256sum "$cpu/snode_cost" | cut -d' ' -f1 > executable
send 'checkpoint good.study'
cp good.study original
manifest=(hcp-template-*.json)
test "${#manifest[@]}" = 1
cp "${manifest[0]}" original.manifest
send "select $a $left"
send 'audit single'
send "duplicate $a $max"
send "duplicate $b 5001"
send "duplicate $a 5002"
send "select 5001 $right"
send "watch $field $a $max"
send tick
send 'audit full'

# Verify the exact cause of refusal, the watch and the entire committed
# frame. The capacity case also tests that a refused ID can be retried.
observe_watch() {
  local start
  start=$(wc -l < writer.log)
  send observe
  tail -n "+$((start+1))" writer.log > "$1.watch"
  grep -q "^field $field " "$1.watch"
}
observe_watch full
attempt=0
refuse() {
  local start
  start=$(wc -l < writer.log)
  send "$1"
  tail -n "+$((start+1))" writer.log | grep -Fx "refused $2"
  attempt=$((attempt+1))
  observe_watch "bad$attempt"
  cmp full.watch "bad$attempt.watch"
  send "audit bad$attempt"
  compare_frame full "bad$attempt"
  cmp full.claims "bad$attempt.claims"
  cmp full.detail "bad$attempt.detail"
  cmp original good.study
  cmp original.manifest "${manifest[0]}"
}
refuse 'drop -1' 'expected unsigned entry ID'
refuse "drop ${a}x" 'expected unsigned entry ID'
refuse "add +$a" 'expected unsigned entry ID'
refuse "select -$a ." 'expected unsigned entry ID'
refuse "duplicate $a 0" 'expected fresh Hot ID'
refuse "duplicate $a $max" 'expected fresh Hot ID'
refuse "watch $field $a -1" 'expected watch FIELD LEFT RIGHT or watch off'
read -ra parts <<<"$right"
refuse "duplicate $b 5003" "Hot path capacity need=${#parts[@]} free=0"
refuse 'checkpoint extra.study' 'unknown or empty study membership'
test ! -e extra.study

send "select 5002 $left"
send 'audit opened'
send "drop $a"
send 'audit removed'
send tick
send 'audit moved'
send 'drop 5001'
send 'audit gap'
observe_watch gap
send "duplicate $b 5001"
observe_watch retired
cmp gap.watch retired.watch
cmp original good.study
cmp original.manifest "${manifest[0]}"
send 'audit retired'
compare_frame gap retired
cmp gap.claims retired.claims
cmp gap.detail retired.detail
test "$(grep -c '^refused expected fresh Hot ID$' writer.log)" = 3
attempt=$((attempt+1))
send tick
send 'audit advanced'
send "duplicate $b 5003"
send "select 5003 $right"
send 'audit reused'
send 'select 5002'
send 'audit folded'
send "select $max $left"
send tick
send 'audit survivor'
send "drop $max"
send 'drop 5002'
send 'drop 5003'
send "add $a"
send "select $a $left"
send tick
send 'audit final'
send 'checkpoint final.study'
finish_writer
test "$(grep -c '^refused ' writer.log)" = "$attempt"
cmp original good.study
cmp original.manifest "${manifest[0]}"
cmp single.rows final.rows
cmp single.ordered final.ordered
mkdir fresh
cp final.study "${manifest[0]}" fresh/
(
  cd fresh
  HCP_RETAINED_FIRST=resume "${study[@]}" final.study </dev/null >reader.log
  compare_frame ../final resume
)
# Removing an occurrence preserves every surviving pose and claim.
removed_only() {
  awk -F'[ /]' -v id="$3" '$1!=id' "$1.poses" | cmp - "$2.poses"
  awk -F'[ /]' -v id="$3" 'NR>1 && $1!=id' "$1.claims" | cmp - <(tail -n +2 "$2.claims")
  # A field may close with its last exposed organizer. For every field
  # still open, only the departing occurrence's sends may disappear.
  gawk -v id="$3" '
    $1=="F" {key=$2; if (ARGIND==2) live[key]=1}
    $1=="S" && (ARGIND==2 || ($2!=id && index($2,id "/")!=1)) {
      sends[ARGIND,key]=sends[ARGIND,key] $0 "\n"
    }
    END {for (key in live) if (sends[1,key]!=sends[2,key]) exit 1}
  ' "$1.ordered" "$2.ordered"
}
removed_only opened removed "$a"
removed_only moved gap 5001
grep -q "^D $max $a$" survivor.detail
grep -q "^D 5002 $a$" survivor.detail
grep -q "^D 5003 $b$" survivor.detail
if grep -q '^D ' final.detail; then exit 1; fi
awk '/^A 5001( |\/)/ {print $3}' full.detail > released
test "$(wc -l < released)" = "${#parts[@]}"
awk '/^A 5003( |\/)/ {print $3}' reused.detail | cmp released -
# Compare the actual pinned paths (object, revision, scale node, units
# and mass). Divisors may vary as fields open or close.
same_paths() {
  local old=$1 prior=$2 new=$3 current=$4
  grep -E "^B $old(/| )" "$prior.ordered" | cut -d' ' -f1-7 | sed "s/^B $old/B $new/" > pins
  test -s pins
  grep -E "^B $new(/| )" "$current.ordered" | cut -d' ' -f1-7 | cmp pins -
}
same_paths "$a" single 5002 advanced
same_paths "$a" single "$max" survivor
same_paths 5001 full 5003 survivor
# Claim generations belong to each admission and exposure. They survive
# unrelated removal and the re-use of other physical slots.
for frame in full opened removed moved gap advanced reused folded survivor; do
  grep -Fxq "$max 3" "$frame.claims"
  grep -Fxq "5002 5" "$frame.claims"
  awk '$1=="A" && seen[$3]++ {exit 1}' "$frame.detail"
done
grep -Fxq '5001 4' full.claims
grep -Fxq '5003 10' survivor.claims
# The same five kernels and tree must serve the full session.
awk '/^frame / {
  for(i=1;i<=NF;i++) {
    if ($i ~ /^layouts=/ && $i!="layouts=1") exit 1
    if ($i ~ /^compiled=/) {if ($i!="compiled=5") exit 1; n++}
    if ($i ~ /^projected=/ && $3!="generation=1" && substr($i,11)+0>1) exit 1
  }
} END {if (!n) exit 1}' writer.log
if [[ "$variant" != catalogue ]]; then
  gawk -v variant="$variant" -v max="$max" -f "$here/check-rollers.awk" full.rows
  sed -n '/membership\/.*\.Z6 /p' full.rows > line.rows
  if [[ "$variant" == part ]] && grep -q '^F membership/.*\.Z7$' folded.rows; then exit 1; fi
fi
echo "$variant complete. Refusals=$attempt. Stable survivors, released slots reused, saved frame restored."
# shellcheck disable=SC2119
finish_checks
