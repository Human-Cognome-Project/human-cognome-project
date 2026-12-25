#!/usr/bin/env bash
# Run one layout/policy/backend with the extra-field fixture. One writer.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
export HCP_SPAN_CHILD=changed HCP_SPAN_FIRST=9

# Record the #630 strict outcome separately. The six requests here are
# the original diagnostic window, never the trigger for a live edit.
rc=0
printf '%s\n' tick tick tick tick tick tick |
  "$build/snode_cost" "$WORKERS" exchange "$BACKEND" "$policy" save unused full > "$out/strict" 2>&1 || rc=$?
if ((rc)); then
  [[ $rc == 1 ]]
  grep -q '^snode comparison: .* weighted centre$' "$out/strict"
  echo "strict centre stop after $(grep -c '^phase tick ' "$out/strict") ticks"
else
  grep -q '^completed tick=6 ' "$out/strict"
fi

export HCP_QUIET_ROSTER=observe HCP_STUDY=1

prior_dir=${8:-$out}
if [[ -z ${8:-} ]]; then
  from_idle related 'related 5'
  finish
  from_idle add 'add 17'
  send 'related 5'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish
  unset HCP_SPAN_CHILD HCP_SPAN_FIRST
  resume both resume "$out/add.1.v5" "$out/both"
  send 'drop 5'
  send tick
  send checkpoint 'checkpoint saves=1'
  finish
  resume survivor resume "$out/both.1.v5"
  send tick
  finish
else
  unset HCP_SPAN_CHILD HCP_SPAN_FIRST
fi

# Branch twice from the same saved survivor, before its first advance.
# Always compare against the actual writer, even when reusing a #631 run.
log=$prior_dir/both
resume reuse resume "$prior_dir/both.1.v5" "$out/reuse"
send 'drop 17'
send observe
send tick
send 'add 23'
send observe
send tick
send checkpoint 'checkpoint saves=1'
finish
resume reused resume "$out/reuse.1.v5"
send tick
finish

log=$prior_dir/both
resume blocked resume "$prior_dir/both.1.v5" "$out/blocked"
send 'add 16'
send observe
send checkpoint 'checkpoint saves=1'
finish
resume fitted resume "$out/blocked.1.v5"
send tick
finish
