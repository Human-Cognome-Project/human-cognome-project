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

for entry in 19 5; do
  log=$prior_dir/both
  prefix=$out/$entry
  resume "$entry" resume "$prior_dir/both.1.v5" "$prefix"
  send "group 7 $entry"
  send "select $entry . 0 0/1"
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish
  for mode in direct fold; do
    run=$entry-$mode
    log=$prefix
    resume "$run" resume "$prefix.1.v5" "$out/$run"
    send tick
    if [[ $mode == fold ]]; then send "select $entry"; fi
    send "drop $entry"
    send tick
    send checkpoint 'checkpoint saves=1'
    # Keep the writer's last saved frame before probing the released
    # lane in this process. The restart below uses only the survivors.
    cp "$log" "$log.writer"
    send 'group 9 23'
    send 'select 23 . 0 0/1'
    send tick
    finish
    log=$out/$run.writer
    resume "$run-survivors" resume "$out/$run.1.v5"
    send tick
    finish
  done
done
