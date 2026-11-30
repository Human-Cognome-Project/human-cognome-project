#!/usr/bin/env bash
# Qualify a new dedicated v3 fixture through the retained CPU operator.
set -euo pipefail
evidence=$1
package=$2
mode=$3
shift 3
: "$HCP_WARM_TEST_CONNINFO"
mkdir -p "$evidence"
case "$mode" in
  composed-native) seed=--seed-composed-admission ;;
  composed-exchange) seed=--seed-composed-exchange ;;
  *) exit 2 ;;
esac
fixture=$("$@" "$package/warm_active_integration" "$seed")
mapfile -t setup <<< "$fixture"
test "${#setup[@]}" -eq 2
HCP_RETAINED_WARM_CONTEXT=${setup[0]}
export HCP_RETAINED_WARM_CONTEXT
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
if [[ "$mode" = composed-native ]]; then
  printf '%s\nopen\ntick 1\nquit\n' "${setup[1]}" > "$evidence/commands.txt"
else
  entry=18446744073709551615
  parent_paths='. 0 0/0 0/0/0 0/0/0/0 0/0/0/0/0 1'
  children='0/0/0/0/0/0 0/0/0/0/0/1'
  cat > "$evidence/commands.txt" <<EOF
open
tick 1
expand $entry . 0/0/0/0/0/0
expand $entry $parent_paths
tick 1
expand $entry $parent_paths $children
tick 1
refold $entry
tick 1
refold $entry
expand $entry $parent_paths $children
tick 1
quit
EOF
fi
status=0
"$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
  --dt 0.000001 --commands "$evidence/commands.txt" > "$evidence/events.jsonl" || status=$?
if [[ "$mode" = composed-native ]]; then
  test "$status" = 0
  "$@" "$package/viewport_retained_capture_check" --composed-admission "$evidence/events.jsonl"
else
  # The missing prior-level parent deliberately refuses. The reader verifies
  # the refusal and subsequent successful exchanges in this same study.
  test "$status" = 1
fi
psql -X -At -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO" -c \
  'SELECT (SELECT count(*) FROM warm_toolbox.bundle_revision),
          (SELECT count(*) FROM warm_toolbox.bundle_lease)' > "$evidence/warm-after.txt"
test "$(cat "$evidence/warm-after.txt")" = '1|0'
