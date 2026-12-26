#!/usr/bin/env bash
# Match each layout/backend to its #635 and #632 checkpoint directories.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
branch=${8:?quiet-branch directory}
idle=${9:?quiet-roster directory}
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS
export HCP_BRANCH_ROOT=3001 HCP_QUIET_ROSTER=observe HCP_STUDY=1

# Only this path accepts a refusal. The native session compares its
# entire audit against the committed frame before emitting the result.
reject_budget() {
  local line prior=$2
  cp "$prior" "$log.prior"
  printf '%s\n' "$1" >&"$writer"
  while IFS= read -r line <&"$reader"; do
    echo "$line" >> "$log"
    case "$line" in
      'refused definition budget')
        cmp "$prior" "$log.prior"
        echo 'checkpoint bytes unchanged' >> "$log"
        return ;;
      refused*|snode\ comparison:*|completed*) echo "$line" >&2; return 1 ;;
      work\ tick=*) [[ $line == "$work" ]] || return 1 ;;
      admitted*|phase\ edit*) return 1 ;;
    esac
  done
  return 1
}

for variant in siblings nested reverse; do
  unset HCP_FIVE_WALKS
  start=$branch/$variant-drop
  request='add 17'
  remove='drop 23'
  if [[ $variant == reverse ]]; then
    start=$idle/both
    request='branch 21'
    remove='drop 17'
  fi
  prefix=$out/$variant
  log=$start
  resume "$variant-live" resume "$start.1.v5" "$prefix-live"
  reject_budget "$request" "$start.1.v5"
  [[ ! -e $prefix-live.1.v5 ]]
  if [[ $variant == reverse ]]; then
    send tick
    finish
  else
    send 'group 23 25'
    send 'select 25 . 0 1'
    send tick
    send checkpoint 'checkpoint saves=1'
    finish
    resume "$variant-continued" resume "$prefix-live.1.v5"
    send tick
    finish
  fi

  log=$start
  resume "$variant-idle" resume "$start.1.v5" "$prefix-idle"
  send "$remove"
  reject_budget "$request" "$start.1.v5"
  send checkpoint 'checkpoint saves=1'
  reject_budget "$request" "$prefix-idle.1.v5"
  [[ ! -e $prefix-idle.2.v5 ]]
  finish
  resume "$variant-restored" resume "$prefix-idle.1.v5"
  send "$request"
  send tick
  finish

  [[ $variant != reverse ]] || continue
  export HCP_FIVE_WALKS=1
  log=$start
  resume "$variant-five" resume "$start.1.v5" "$prefix-five"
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
  send observe
  send checkpoint 'checkpoint saves=1'
  finish
  resume "$variant-survivors" resume "$prefix-reuse.1.v5"
  send tick
  finish
done
