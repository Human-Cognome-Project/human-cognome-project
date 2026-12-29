# shellcheck shell=bash
# Sourced from check-duplicate.sh after advancing the mixed pair.
: "${source_id:?}" "${neighbour:?}" "${field:?}" "${paths:?}" "${here:?}" "${manifest[0]:?}"
test "${hot:?}" = 18446744073709551615
export LC_ALL=C
same_live() {
  compare_frame "$1" "$2"
  cmp "$1.claims" "$2.claims"
  cmp "$1.detail" "$2.detail"
  cmp good.study original
  cmp "${manifest[0]}" original.manifest
}
# Capture exactly one response, so a missing or changed watch cannot
# accidentally match an earlier report.
response() {
  local start
  start=$(wc -l < writer.log)
  send "$1"
  tail -n "+$((start+1))" writer.log > response.log
}
report() {
  response "$1"
  sed -n '/^field /,/^ready$/p' response.log | sed '$d' > "$2.report"
  test -s "$2.report"
}

report observe moved
count=0
refusal() {
  local reason=$1 command
  shift
  for command; do
    response "$command"
    grep -Fxq "refused $reason" response.log
    echo "$command -> refused $reason"
    report observe observed
    cmp moved.report observed.report
    count=$((count+1))
    send "audit bad$count"
    same_live moved "bad$count"
  done
}
overflow=18446744073709551616
for bad in -1 "+$source_id" "${source_id}x" "$overflow"; do
  refusal 'expected unsigned entry ID' "drop $bad" "add $bad" "select $bad ." "duplicate $bad 5000"
  refusal 'expected fresh Hot ID' "duplicate $source_id $bad"
  refusal 'expected watch FIELD LEFT RIGHT or watch off' "watch $field $bad $neighbour" "watch $field $neighbour $bad"
done
refusal 'unexpected command arguments' "drop $source_id $neighbour" "add $source_id extra" "duplicate $source_id 5000 extra"
refusal 'invalid ordinal' "select $hot . 0 junk"
refusal 'expected watch FIELD LEFT RIGHT or watch off' "watch $field $source_id $hot extra" "watch off extra"
echo "malformed=$count watch, full audit, save and manifest unchanged after each refusal"

report "drop $source_id" folded
send 'audit folded'
report "select $hot $paths" expanded
send 'audit expanded'
report tick survivor
send 'audit survivor'
response 'checkpoint survivor.study'
grep -Fxq 'refused unknown or empty study membership' response.log
test ! -e survivor.study
send 'audit refused'
same_live survivor refused
report observe observed
cmp survivor.report observed.report
echo 'Version 1 refused without changing the survivor, watch or good save'

# Valid folded select, watch off, re-admission and exact maximum-ID drop.
report "select $hot" closed
send 'audit closed'
send 'watch off'
response observe
if grep '^field ' response.log; then exit 1; fi
send "add $source_id"
send "drop $hot"
send 'audit returned'
finish_writer
test "$(grep -c '^refused ' writer.log)" = "$((count+3))"
if grep -q '^D ' returned.detail; then exit 1; fi
cmp initial.rows returned.rows
cmp initial.ordered returned.ordered
cmp good.study original
cmp "${manifest[0]}" original.manifest

preserved single mixed ""
preserved moved folded "$source_id"
preserved folded expanded ""
# Keep native source order when removing exactly the original's sends.
senders() {
  gawk -v key="$field" -v omit="${2:-}" '
    $1=="F" {sub(/\/00000000-0000-0000-0000-000000000000\//,"/",$2); active=($2==key)}
    active && $1=="S" && $2!=omit && index($2,omit "/")!=1 {print}
  ' "$1.ordered"
}
senders moved "$source_id" > kept
test -s kept
senders folded | cmp kept -
# Replacing the original by the copy changes IDs, including local owners.
# Compare the entire relationship multiset with the original-only study.
equivalent() {
  sed -E "s|owner/$source_id/|owner/$hot/|g; s@^([SR] [^ ]+ )$source_id([/ ])@\\1$hot\\2@" "$1.rows" | sort > expected
  sort "$2.rows" | cmp expected -
  # Include exact revision pins, nodes, units, masses and read divisors.
  grep -E "^B $source_id(/| )" "$1.ordered" | sed "s/^B $source_id/B $hot/" > bindings
  grep -E "^B $hot(/| )" "$2.ordered" | cmp bindings -
}
equivalent initial folded
equivalent single expanded
equivalent initial closed
cmp expanded.rows survivor.rows
cmp expanded.ordered survivor.ordered
tail -n +2 expanded.claims | cmp - <(tail -n +2 survivor.claims)

check_report() {
  grep -Fxq "D $hot $source_id" "$1.detail"
  grep -F "object $hot " "$1.report" | grep -Fq " source_entry=$source_id"
  gawk -v field="$field" -v a="$hot" -v b="$source_id" -v tick="$2" -v step="$3" \
    -v modeA="$4" -v modeB="$5" -f "$here/check-inspect.awk" "$1".{poses,ordered,rows,detail,report}
}
check_report moved 1 1 folded expanded
check_report folded 1 0 folded absent
check_report expanded 1 0 expanded absent
check_report survivor 2 1 expanded absent
check_report closed 2 0 folded absent
echo "Exact ID $hot expanded, folded and removed. Reference $source_id re-admitted."
# shellcheck disable=SC2119
finish_checks
