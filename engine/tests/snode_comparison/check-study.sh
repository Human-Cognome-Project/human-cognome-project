#!/usr/bin/env bash
set -euo pipefail
# shellcheck source=roster-check.sh
source "$(dirname "$0")/roster-check.sh"

send 'select 465 . 0 0/0 0/1'
send tick
send 'audit full'
send 'checkpoint-v5 control.v5'
send 'checkpoint full.study'
mapfile -t folded < <(awk '$1 ~ /^[0-9]+$/ && $1 != 465 { print $1 }' full.poses)
removed=${folded[0]}
survivor=${folded[1]}
send "drop $removed"
send 'audit first'
send 'checkpoint first.study'
cp first.study original
send "add $removed"
send "drop $survivor"
send 'audit second'
send 'checkpoint second.study'
send 'checkpoint first.study'
send 'audit preserved'
finish_writer
grep -Fx 'refused expected new checkpoint path' writer.log
test "$(grep -c '^refused ' writer.log)" = 1
cmp original first.study
compare_frame second preserved
cmp second.claims preserved.claims
awk -v id="$removed" '$1!=id' full.poses > surviving
cmp surviving first.poses
test "$(wc -l < first.poses)" = "$(wc -l < second.poses)"
grep -q "^$survivor " first.poses
grep -q "^$removed " second.poses
if grep -q "^$survivor " second.poses; then exit 1; fi
for path in 465 465/0 465/0/0 465/0/1; do grep -q "^$path " first.poses; done

# A fresh receiver gets one study and the unmodified standard manifest.
manifest=(hcp-template-*.json)
test "${#manifest[@]}" = 1
mkdir fresh
cp first.study "${manifest[0]}" fresh/
(
  cd fresh
  HCP_RETAINED_FIRST=restored "${study[@]}" first.study > restored.log <<COMMANDS
tick
audit advanced
add $removed
audit returned
checkpoint returned.study
quit
COMMANDS
  if grep '^refused ' restored.log; then exit 1; fi
  compare_frame ../first restored
  awk -v id="$removed" '$1!=id' returned.poses > surviving
  cmp surviving advanced.poses
  cmp returned.rows ../full.rows
  cmp returned.ordered ../full.ordered
  cmp first.study ../original
  cmp "${manifest[0]}" "../${manifest[0]}"
)
for name in second fresh/returned full; do
  HCP_RETAINED_FIRST="$name-first" "${study[@]}" "$name.study" </dev/null > "$name.log"
  compare_frame "$name" "$name-first"
done
HCP_RETAINED_FIRST=legacy "${study[@]}" control.v5 </dev/null > legacy.log
compare_frame full legacy

# Construct damaged cases from valid captures. Seal the semantic cases
# so each exercises its own check after the envelope integrity check.
head -n 4 first.study > header
read -r count width < <(tail -n 1 header)
test "$width" = "$(((count+7)/8))"
offset=$(wc -c < header)
for case_name in full first second; do
  head -n 4 "$case_name.study" | cmp - header
  dd if="$case_name.study" of="$case_name.bits" bs=1 skip="$offset" count="$width" status=none
  tail -c "+$((offset+width+1))" "$case_name.study" | head -c -64 > "$case_name.payload"
done
# The rebuilt reference starts with entries 1 and 2. Check actual bit
# order separately from the round trip, including the re-admission.
test "$removed" = 1
test "$survivor" = 2
for sample in full first second; do
  od -An -tx1 -N1 "$sample.bits" | tr -d ' ' > "$sample.byte"
done
grep -Fxq ff full.byte
grep -Fxq fe first.byte
grep -Fxq fd second.byte
cmp <(tail -c +2 first.bits) <(tail -c +2 full.bits)
cmp <(tail -c +2 second.bits) <(tail -c +2 full.bits)
seal() {
  local name=$1 digest
  shift
  cat "$@" > "$name.bad"
  digest=$(sha256sum "$name.bad" | cut -d ' ' -f1)
  printf '%s' "$digest" >> "$name.bad"
}
seal missing header full.bits first.payload
reject missing.log 'missing required study pose' missing.bad
seal extra header first.bits full.payload
reject extra.log 'pose for absent entry' extra.bad
# Only entry 1 remains present. The payload still discloses 465.
printf '\001' > single.bits
head -c "$((width-1))" /dev/zero >> single.bits
seal closed header single.bits first.payload
reject closed.log 'disclosure for absent entry' closed.bad
seal absent header first.payload
reject absent.log 'missing or malformed study bitmap' absent.bad
head -c -1 first.bits > short.bits
seal short header short.bits first.payload
reject short.log 'missing or malformed study bitmap' short.bad
sed '4s/ .*/ 0/' header > length.header
seal length length.header first.bits first.payload
reject length.log 'study bitmap length' length.bad
test "$((count%8))" -ne 0
printf '\377' >> short.bits
test "$(wc -c < short.bits)" = "$width"
seal padding header short.bits first.payload
reject padding.log 'study bitmap padding' padding.bad
sed '2s/^/wrong-/' header > wrong.header
seal wrong wrong.header first.bits first.payload
reject wrong.log 'study reference mismatch' wrong.bad
cat header second.bits first.payload > integrity.bad
tail -c 64 first.study >> integrity.bad
reject integrity.log 'study integrity' integrity.bad
cmp first.study original
finish_checks "$removed" "$survivor"
echo 'Study membership, V5 control and checkpoint refusal checks passed.'
