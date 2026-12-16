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
  composed-exchange|composed-restart) seed=--seed-composed-exchange ;;
  composed-branches) seed=--seed-composed-branches ;;
  composed-cover) seed=--seed-composed-cover ;;
  composed-sparse) seed=--seed-composed-sparse ;;
  *) exit 2 ;;
esac
fixture=$("$@" "$package/warm_active_integration" "$seed")
mapfile -t setup <<< "$fixture"
publications=1
if [[ "$mode" = composed-cover ]]; then publications=2; fi
extra=0
if [[ "$mode" = composed-native || "$mode" = composed-branches ]]; then extra=1; fi
test "${#setup[@]}" -eq "$((publications+1+extra))"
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
  composed-restart)
    entry=18446744073709551615
    cat > "$evidence/commands.txt" <<EOF
open
tick 1
save $evidence/folded.v5
expand $entry . 0 0/0 0/0/0 0/0/0/0 0/0/0/0/0 0/0/0/0/0/0 0/0/0/0/0/1 1
tick 1
save $evidence/expanded.v5
expand 7 .
save $evidence/root-parts.v5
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
responses=()
if [[ "$mode" = composed-native ]]; then responses=(--response-work-limit 100000); fi
"$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
  --dt 0.000001 "${responses[@]}" --commands "$evidence/commands.txt" > "$evidence/events.jsonl" || status=$?
if [[ "$mode" = composed-native ]]; then
  test "$status" = 0
  "$@" "$package/viewport_retained_capture_check" --composed-admission "$evidence/events.jsonl"
  printf '%s\n' "${setup[2]}" > "$evidence/surface.json"
  printf 'open\ntick 1\nquit\n' > "$evidence/surface-commands.txt"
  "$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
    --composed-surface "$evidence/surface.json" --commands "$evidence/surface-commands.txt" \
    --response-work-limit 100000 > "$evidence/surface-events.jsonl"
elif [[ "$mode" = composed-exchange || "$mode" = composed-cover ]]; then
  # The reader verifies the deliberate refusal and the successful retry in
  # the same study.
  test "$status" = 1
else
  test "$status" = 0
fi
if [[ "$mode" = composed-cover ]]; then
  printf 'open\ntick 1\nquit\n' > "$evidence/incomplete-commands.txt"
  status=0
  HCP_RETAINED_WARM_CONTEXT=${setup[2]} \
    "$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
    --dt 0.000001 --commands "$evidence/incomplete-commands.txt" > "$evidence/incomplete-events.jsonl" || status=$?
  test "$status" = 1
fi
if [[ "$mode" = composed-branches ]]; then
  cat > "$evidence/seed-commands.txt" <<'EOF'
open
expand 7 . 0 1 0/0
expand 7 . 0 1 0/0 0/1
tick 1
expand 7 . 0 1
expand 7 . 0 1 0/0 0/1
quit
EOF
  HCP_RETAINED_WARM_CONTEXT=${setup[2]} \
    "$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
    --dt 0.000001 --commands "$evidence/seed-commands.txt" > "$evidence/seed-events.jsonl"
fi
if [[ "$mode" = composed-restart ]]; then
  receiver="$evidence/warm-only"
  mkdir "$receiver"
  manifest=("$evidence"/hcp-template-*.json)
  test "${#manifest[@]}" -eq 1
  cp "${manifest[0]}" "$evidence/"{folded,expanded,root-parts}.v5 "$receiver/"
  head -c -1 "$receiver/expanded.v5" > "$receiver/truncated.v5"
  cat > "$receiver/commands.txt" <<EOF
tick 1
load $receiver/truncated.v5
load $receiver/folded.v5
load $receiver/root-parts.v5
tick 1
quit
EOF
  status=0
  "$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
    --load "$receiver/expanded.v5" --commands "$receiver/commands.txt" > "$receiver/events.jsonl" || status=$?
  test "$status" = 1
fi
psql -X -At -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO" -c \
  'SELECT (SELECT count(*) FROM warm_toolbox.bundle_revision),
          (SELECT count(*) FROM warm_toolbox.bundle_lease)' > "$evidence/warm-after.txt"
test "$(cat "$evidence/warm-after.txt")" = "$publications|0"
