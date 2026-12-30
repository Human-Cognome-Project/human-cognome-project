#!/usr/bin/env bash
# Run after the mechanical producer on an idle, private v3 fixture.
set -euo pipefail
umask 077
: "${HCP_WARM_TEST_CONNINFO:?dedicated test store}"
: "${HCP_RETAINED_WARM_CONTEXT:?acquired rollers.json publication}"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
repo=$(git rev-parse --show-toplevel)
build=$(realpath "${1:?Release Warm viewport build}")
control=$(realpath "${2:?separate prepared control binary}")
out=$(realpath -m "${3:?fresh private directory}")
mkdir "$out"
cd "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
# Link the exact ordinary objects again, trapping every prepared boundary.
# Ninja Release, ELF and a build path without shell quoting.
binary=viewport/viewport_live_study
(
  cd "$build"
  nm --defined-only "$binary" > "$out/symbols"
  flags=()
  for boundary in retained_population_submission retained_restart_submission ActiveSession15submit_prepared ActiveSession13tick_prepared Harness13tick_prepared ActiveSession16restore_prepared; do
    symbol=$(awk -v b="$boundary" '$2=="T" && $3 ~ (b "E") {print $3}' "$out/symbols")
    [[ $symbol =~ ^_Z[a-zA-Z0-9_]+$ ]]
    echo "void __wrap_$symbol(void) { _Exit(97); }" >> "$out/traps.c"
    flags+=("-Wl,--wrap=$symbol")
  done
  cc -include stdlib.h -c "$out/traps.c" -o "$out/traps.o"
  link=$(ninja -t commands viewport_live_study | tail -1)
  link=${link#*: && }
  link=${link% && :}
  [[ $link == *" -o $binary "* ]]
  read -r -a args <<< "${link/ -o $binary / }"
  "${args[@]}" "${flags[@]}" "$out/traps.o" -o "$out/guarded"
)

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

printf '%s\n' open 'tick 1' 'expand 0 . 0 1 2' 'tick 1' observe 'save current.v5' 'refold 0' 'load current.v5' 'tick 1' quit > live
printf '%s\n' observe 'expand 0 . 9' observe 'tick 1' 'refold 0' quit > resume

snapshot start
sha256sum "$control" "$build/$binary"
printf '%s\n' open 'tick 1' 'expand 0 . 0 1 2' 'save points.v5' 'tick 1' observe 'refold 0' quit > baseline
"$control" --retained --paused --threads 2 --response-work-limit 1000000 --commands baseline > control.jsonl

# Positive control for the trap using the ordinary prepared fixture.
status=0
./guarded --paused </dev/null > trap.log 2>&1 || status=$?
test "$status" -eq 97
echo "Prepared fixture intercepted, status=$status"
# This prepared save places exposed children at their parent's centre.
# The supported publication must still reach SNode fit and refuse it.
cp points.v5 before.v5
status=0
./guarded --retained --paused --load points.v5 </dev/null > rejected.jsonl 2> reject.log || status=$?
test "$status" -eq 1
grep -Fx "SNode full-span fit refused" reject.log
if grep -q '"observation"' rejected.jsonl; then exit 1; fi
cmp points.v5 before.v5
for kind in ordinary guarded; do
  mkdir "$kind-run"
  cd "$kind-run"
  exe=$build/$binary
  if [[ $kind == guarded ]]; then exe=$out/guarded; fi
  echo "$kind"
  args=(--retained --paused --threads 2)
  "$exe" "${args[@]}" --commands ../live > live.jsonl
  status=0
  "$exe" "${args[@]}" --load current.v5 --commands ../resume > resume.jsonl || status=$?
  test "$status" -eq 1
  node "$repo/tools/viewport/tests/check-snode-operator.mjs" ../control.jsonl
  cd ..
done
snapshot finish
cmp start.reference finish.reference
read -r acquired changed released < start.leases
read -r a b c < finish.leases
test "$changed" = "$b"
test "$((a-acquired))" = 6
test "$((c-released))" = 6
echo "Warm reference unchanged, lease inserts=6 releases=6 remaining=0"
