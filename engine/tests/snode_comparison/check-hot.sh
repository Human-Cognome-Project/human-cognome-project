#!/usr/bin/env bash
# Dedicated, idle full v3 fixture. Only the reference lease may change.
set -euo pipefail
umask 077
: "${HCP_RETAINED_WARM_CONTEXT:?trusted composed publication required}"
: "${HCP_WARM_TEST_CONNINFO:?dedicated Warm database required}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO HCP_RETAINED_FIRST
cpu=$(realpath "${1:?comparison build}")
out=$(realpath -m "${2:?new private output directory}")
mkdir "$out"
cd "$out"
# shellcheck disable=SC1091
source "$cpu/engine-env.sh"
study=("$cpu/snode_cost" 1 exchange retained)
sql=(psql -XqAt -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO")
snapshot() {
  # Hash every reference row in stable order. Also check tuple counters
  # to catch writes that would leave equal content at the two endpoints.
  "${sql[@]}" > "$1.reference" <<'SQL'
BEGIN ISOLATION LEVEL REPEATABLE READ READ ONLY;
SELECT format(
  'SELECT %L,count(*),encode(sha256(convert_to(coalesce(string_agg(v,chr(10) ORDER BY v COLLATE "C"),''''),''UTF8'')),''hex'') FROM (SELECT row_to_json(t)::text AS v FROM warm_toolbox.%I t) r',
  relname,relname)
FROM pg_stat_user_tables
WHERE schemaname='warm_toolbox' AND relname<>'bundle_lease' ORDER BY relname
\gexec
SELECT relname,n_tup_ins,n_tup_upd,n_tup_del FROM pg_stat_user_tables
WHERE schemaname='warm_toolbox' AND relname<>'bundle_lease' ORDER BY relname;
COMMIT;
SQL
  grep -q '^bundle_revision|' "$1.reference"
  test "$("${sql[@]}" -c 'show track_counts')" = on
  test "$("${sql[@]}" -c 'select count(*) from warm_toolbox.bundle_lease')" = 0
  "${sql[@]}" -F ' ' -c "select n_tup_ins,n_tup_upd,n_tup_del from pg_stat_user_tables
    where schemaname='warm_toolbox' and relname='bundle_lease'" > "$1.leases"
}
compare_frame() {
  for suffix in rows poses ordered; do cmp "$1.$suffix" "$2.$suffix"; done
}
snapshot start
# Pick a folded neighbour from the actual full observation after startup.
coproc WRITER { "${study[@]}" 2>&1; }
pid=$WRITER_PID
exec {reader}<&"${WRITER[0]}"
exec {writer}>&"${WRITER[1]}"
original_writer=${WRITER[1]}
exec {original_writer}>&-
ready() {
  local line
  while IFS= read -r line <&"$reader"; do
    echo "$line" >> writer.log
    if [[ "$line" == ready ]]; then return 0; fi
  done
  return 1
}
send() {
  printf '%s\n' "$1" >&"$writer"
  ready
}
close_writer() {
  exec {writer}>&-
  cat <&"$reader" >> writer.log || true
  wait "$pid" || true
}
trap close_writer EXIT
ready
send 'select 465 . 0 0/0 0/1'
send tick
send 'checkpoint control.v5'
send 'audit control'
cp control.v5 original
mapfile -t folded < <(awk '$1 ~ /^[0-9]+$/ && $1 != 465 { print $1 }' control.poses)
removed=${folded[0]}
survivor=${folded[1]}
send "drop $removed"
send 'audit absent'
send 'checkpoint unavailable.v5'
send 'probe-v5 incomplete.v5 control.v5'
send 'hot removed.hot'
send 'audit unchanged'
echo quit >&"$writer"
cat <&"$reader" >> writer.log
wait "$pid"
trap - EXIT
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
reject() {
  local log=$1 reason=$2
  shift 2
  if "${study[@]}" "$@" </dev/null > "$log" 2>&1; then exit 1; fi
  grep -Fx "snode comparison: $reason" "$log"
  if grep -q '^ready' "$log"; then exit 1; fi
}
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
checkpoint returned.v5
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
snapshot finish
cmp start.reference finish.reference
read -r acquired changed released < start.leases
read -r a b c < finish.leases
test "$changed" = "$b"
test "$((a-acquired))" = "$((c-released))"
test "$a" -gt "$acquired"
echo "removed=$removed folded=$survivor expanded=465"
echo "Warm reference unchanged, publications=0 lease inserts=$((a-acquired)) deletes=$((c-released)) remaining=0"
echo 'Hot comparison and V5 boundary passed.'
