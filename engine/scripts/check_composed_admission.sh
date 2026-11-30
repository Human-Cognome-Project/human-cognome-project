#!/usr/bin/env bash
# Qualify a new dedicated v3 fixture through the retained CPU operator.
set -euo pipefail
evidence=$1
package=$2
shift 2
: "$HCP_WARM_TEST_CONNINFO"
mkdir -p "$evidence"
HCP_RETAINED_WARM_CONTEXT=$("$@" "$package/warm_active_integration" --seed-composed-admission)
export HCP_RETAINED_WARM_CONTEXT
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
printf 'open\ntick 1\nquit\n' > "$evidence/commands.txt"
"$@" "$package/viewport_live_study" --retained --paused --threads 2 --direct \
  --dt 0.000001 --commands "$evidence/commands.txt" > "$evidence/events.jsonl"
"$@" "$package/viewport_retained_capture_check" --composed-admission "$evidence/events.jsonl"
psql -X -At -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO" -c \
  'SELECT (SELECT count(*) FROM warm_toolbox.bundle_revision),
          (SELECT count(*) FROM warm_toolbox.bundle_lease)' > "$evidence/warm-after.txt"
test "$(cat "$evidence/warm-after.txt")" = '1|0'
