#!/usr/bin/env bash
# Use matching #636, #635 and #632 outputs. Each restart compares with
# the writer before any input, including for pre-existing five-root saves.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
budget=${8:?quiet-budget directory}
branch=${9:?quiet-branch directory}
idle=${10:?quiet-roster directory}
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS HCP_BRANCH_ROOT
export HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1

# Same three-root checkpoint in both configurations.
for mode in base extended; do
  if [[ $mode == extended ]]; then export HCP_BRANCH_ROOT=3001; fi
  log=$budget/siblings-idle
  resume "$mode" resume "$log.1.v5"
  send 'add 17'
  send tick
  finish
done

save_and_check() {
  local name=$1
  send observe
  send checkpoint 'checkpoint saves=1'
  finish
  resume "$name-check" resume "$out/$name.1.v5"
  send tick
  finish
}

for variant in siblings nested; do
  for stage in five reuse; do
    log=$budget/$variant-$stage
    resume "$variant-direct-$stage" resume "$log.1.v5"
    send tick
    finish
  done

  log=$branch/$variant-drop
  prefix=$out/$variant
  resume "$variant-five" resume "$log.1.v5" "$prefix-five"
  send 'add 17'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish
  resume "$variant-reuse" resume "$prefix-five.1.v5" "$prefix-reuse"
  send tick
  send 'drop 17'
  send tick
  send 'add 27'
  send tick
  save_and_check "$variant-reuse"

  log=$branch/$variant-drop
  resume "$variant-idle" resume "$log.1.v5" "$prefix-idle"
  send 'drop 23'
  send 'add 17'
  send tick
  save_and_check "$variant-idle"
done

for mode in reverse reverse-idle; do
  log=$idle/both
  resume "$mode" resume "$log.1.v5" "$out/$mode"
  if [[ $mode == reverse-idle ]]; then send 'drop 17'; fi
  send 'branch 21'
  send 'select 21 . 0 1'
  send tick
  save_and_check "$mode"
done
