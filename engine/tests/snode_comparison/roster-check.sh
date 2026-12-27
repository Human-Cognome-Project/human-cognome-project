# shellcheck shell=bash
# Shared by the Hot witness and versioned checkpoint regressions.
# Dedicated, idle full v3 fixture. Only the reference lease may change.
set -euo pipefail
umask 077
: "${HCP_RETAINED_WARM_CONTEXT:?trusted composed publication required}"
: "${HCP_WARM_TEST_CONNINFO:?dedicated Warm database required}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO HCP_RETAINED_FIRST HCP_RETAINED_WATCH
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
finish_writer() {
  echo quit >&"$writer"
  cat <&"$reader" >> writer.log
  wait "$pid"
  trap - EXIT
}

reject() {
  local log=$1 reason=$2
  shift 2
  if "${study[@]}" "$@" </dev/null > "$log" 2>&1; then exit 1; fi
  grep -Fx "snode comparison: $reason" "$log"
  if grep -q '^ready' "$log"; then exit 1; fi
}
finish_checks() {
  snapshot finish
  cmp start.reference finish.reference
  read -r acquired changed released < start.leases
  read -r a b c < finish.leases
  test "$changed" = "$b"
  test "$((a-acquired))" = "$((c-released))"
  test "$a" -gt "$acquired"
  if (( $# )); then echo "removed=$1 folded=$2 expanded=465"; fi
  echo "Warm reference unchanged, publications=0 lease inserts=$((a-acquired)) deletes=$((c-released)) remaining=0"
}
