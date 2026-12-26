#!/usr/bin/env bash
# Same first seven arguments as quiet-roster.sh. Supply the matching
# directory with the original second checkpoint and its writer log.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
prior_dir=${8:?quiet-roster output directory}
unset HCP_SPAN_CHILD HCP_SPAN_FIRST
export HCP_QUIET_ROSTER=observe HCP_STUDY=1

for exposure in siblings nested; do
  log=$prior_dir/both
  prefix=$out/$exposure
  resume "$exposure" resume "$prior_dir/both.1.v5" "$prefix"
  send 'drop 17'
  send 'group 7 19'
  send 'select 19 . 0 0/1'
  send 'group 19 5'
  if [[ $exposure == siblings ]]; then
    send 'select 5 . 1 2'
  else
    send 'select 5 . 0 0/1'
  fi
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish

  resume "$exposure-drop" resume "$prefix.1.v5" "$prefix-drop"
  send tick
  send 'drop 19'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish

  resume "$exposure-survivors" resume "$prefix-drop.1.v5"
  send tick
  finish
done
