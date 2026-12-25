#!/usr/bin/env bash
# Run one layout/policy/backend with the extra-field fixture. One writer.
set -euo pipefail
umask 077
build=${1:?build}
export WORKERS=${2:?workers} BACKEND=${3:?backend} HCP_PUBLICATION=${4:?layout}
policy=${5:?policy}
out=${6:?new private directory}
compare=${7:?frontier_trace}
here=$(dirname "$0")
mkdir "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
unset HCP_SPAN_RETAIN HCP_SPAN_REPLACE HCP_SPAN_PROBES HCP_RIGID_CONTROL
unset HCP_REVERSE_SOURCES HCP_CONTINUITY HCP_CENTRE_STUDY HCP_QUIET_ROSTER HCP_STUDY
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6 HCP_SPAN=1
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
# study.sh uses selective dispatch. For the all-loaded control call
# the same exchange entry point with only its policy argument changed.
launch() {
  if [[ $policy == selective ]]; then
    exec "$here/study.sh" "$build" "$@"
  fi
  local args
  if [[ $1 == start ]]; then args=(save "$2" full)
  else args=(restore "$2" full "${@:3}"); fi
  exec "$build/snode_cost" "$WORKERS" exchange "$BACKEND" "$policy" "${args[@]}"
}

# Drive the ordinary command stream from observed work. Stop immediately
# on refusal or failed observation, retaining the trace and any saved V5.
receive() {
  local line target=$1
  while IFS= read -r line <&"$reader"; do
    echo "$line" >> "$log"
    case "$line" in
      refused*|snode\ comparison:*) echo "$line" >&2; return 1 ;;
      preserved\ tick=*)
        # A refused action emits an unchanged frame before its refusal.
        if [[ $target == 'work tick=' && $command != observe ]]; then target=refused; fi ;;
      work\ tick=*) work=$line ;;
    esac
    if [[ $line == "$target"* ]]; then return 0; fi
  done
  return 1
}
send() {
  local command=$1
  printf '%s\n' "$command" >&"$writer"
  receive "${2:-work tick=}"
}
close_input() {
  # Let the reader release its pin on failure, including a failed
  # boundary check while it is waiting for the first command.
  exec {writer}>&-
  cat <&"$reader" >> "$log" || true
  wait "$pid" || true
}
open_study() {
  log=$out/$1
  shift
  coproc STUDY { launch "$@" 2>&1; }
  pid=$STUDY_PID
  reader=${STUDY[0]}
  writer=${STUDY[1]}
  trap close_input EXIT
  receive ready
}
finish() {
  echo quit >&"$writer"
  cat <&"$reader" >> "$log"
  wait "$pid"
  trap - EXIT
  grep -q '^completed tick=' "$log"
}
from_idle() {
  open_study "$1" start "$out/$1"
  until [[ $work == *' pending=0 '* ]]; do send tick; done
  send tick
  [[ $work == *' pending=0 '* ]]
  send observe
  send "$2"
  send tick
  send tick
}
resume() {
  local prior=$log
  open_study "$@"
  # No input to the new session until the identity comparison passes.
  awk '/^state /{s=""} {s=s $0 ORS} END{printf "%s",s}' "$prior" > "$log.before"
  "$compare" "$log.before" "$log" boundary > "$log.boundary"
}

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
