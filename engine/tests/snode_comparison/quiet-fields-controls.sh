#!/usr/bin/env bash
# Separate local selective CPU 1 input and scope controls.
set -euo pipefail
umask 077
start=${4:?quiet-budget profile}/siblings-five
set -- "${1:?CPU build}" 1 bulk local selective "${2:?output directory}" "${3:?frontier_trace}"
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS
export HCP_BRANCH_ROOT=3001 HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1
cp "$start.1.v5" "$out/prior"
reject_start() {
  local rc=0
  (launch resume "$start.1.v5") </dev/null > "$out/$1" 2>&1 || rc=$?
  [[ $rc == 1 ]]
  grep -Fx "snode comparison: $2" "$out/$1"
  if grep -Eq '^phase (initial|edit|tick) |^ready' "$out/$1"; then return 1; fi
  cmp "$start.1.v5" "$out/prior"
}
i=0
export HCP_COVER_ROWS
for HCP_COVER_ROWS in '' 0 -1 +1 1.5 ' 520' '520 ' 520x 2048 99999999999999999999; do
  reject_start "invalid-$((++i))" 'expected row count from 1 through 2047'
done
HCP_COVER_ROWS=520
scope='row override requires automatic quiet comparison'
(unset HCP_AUTO_WALKS HCP_QUIET_ROSTER; reject_start neither "$scope")
(unset HCP_QUIET_ROSTER; reject_start outside "$scope")
(unset HCP_AUTO_WALKS; reject_start fixed "$scope")
(export HCP_FIVE_WALKS=1; reject_start manual 'automatic walks require the quiet comparison without a manual override')
for HCP_COVER_ROWS in 1 119; do
  reject_start "small-$HCP_COVER_ROWS" "row budget required=120 available=$HCP_COVER_ROWS"
done
for HCP_COVER_ROWS in 120 2047; do
  log=$start
  resume "valid-$HCP_COVER_ROWS" resume "$start.1.v5"
  send tick
  finish
  grep '^capacity rows=' "$log"
done
cmp "$start.1.v5" "$out/prior"
test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
