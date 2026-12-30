# shellcheck shell=bash
# Sourced from the operator replay scripts in a new private directory.
: "${build:?build directory}" "${out:?private replay directory}"
# Link the exact ordinary objects again, trapping every prepared boundary.
# Ninja Release, ELF and a build path without shell quoting.
binary=viewport/viewport_live_study
(
  cd "$build" || exit 1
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

snapshot() {
  local sql=(psql -XqAt -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO")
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
