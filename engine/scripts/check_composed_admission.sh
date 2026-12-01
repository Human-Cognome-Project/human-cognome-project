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
  composed-branches) seed=--seed-composed-branches ;;
  composed-cover) seed=--seed-composed-cover ;;
  composed-sparse) seed=--seed-composed-sparse ;;
  *) exit 2 ;;
esac
fixture=$("$@" "$package/warm_active_integration" "$seed")
mapfile -t setup <<< "$fixture"
test "${#setup[@]}" -eq 2
HCP_RETAINED_WARM_CONTEXT=${setup[0]}
export HCP_RETAINED_WARM_CONTEXT
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
case "$mode" in
  composed-native)
    printf '%s\nopen\ntick 1\nquit\n' "${setup[1]}" > "$evidence/commands.txt" ;;
  composed-sparse)
    printf 'open\ntick 1\nquit\n' > "$evidence/commands.txt" ;;
  composed-branches)
    cat > "$evidence/commands.txt" <<'EOF'
open
tick 1
expand 7 . 0 1 0/0
expand 7 . 0 1 0/0 0/1
tick 1
expand 7 . 0 1
tick 1
quit
EOF
    ;;
  composed-cover)
    cat > "$evidence/commands.txt" <<'EOF'
open
tick 1
expand 7 . 0 1
expand 7 0
expand 7 0 1
expand 7 . 0
expand 7 0 1
refold 7
tick 1
quit
EOF
    ;;
  composed-exchange)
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
    ;;
esac
status=0
"$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
  --dt 0.000001 --commands "$evidence/commands.txt" > "$evidence/events.jsonl" || status=$?
if [[ "$mode" = composed-native ]]; then
  test "$status" = 0
  "$@" "$package/viewport_retained_capture_check" --composed-admission "$evidence/events.jsonl"
elif [[ "$mode" = composed-exchange || "$mode" = composed-cover ]]; then
  # The reader verifies the deliberate refusal and the successful retry in
  # the same study.
  test "$status" = 1
else
  test "$status" = 0
fi
psql -X -At -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO" -c \
  'SELECT (SELECT count(*) FROM warm_toolbox.bundle_revision),
          (SELECT count(*) FROM warm_toolbox.bundle_lease)' > "$evidence/warm-after.txt"
test "$(cat "$evidence/warm-after.txt")" = '1|0'
