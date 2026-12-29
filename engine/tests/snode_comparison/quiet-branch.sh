#!/usr/bin/env bash
# As for quiet-two.sh, with the matching #634 output directory last.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
prior_dir=${8:?quiet-two output directory}
unset HCP_SPAN_CHILD HCP_SPAN_FIRST
export HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_BRANCH_ROOT=3001

# Only these commands may be refused. An observation checks the previous
# audit bytes, queue contents and ownership before the next input.
reject_path() {
  local line
  printf '%s\n' "$1" >&"$writer"
  IFS= read -r line <&"$reader"
  [[ $line == 'refused command or capacity, state unchanged' ]]
  printf 'negative %s rejected\n' "$1" >> "$log"
  send observe
}

for exposure in siblings nested; do
  log=$prior_dir/$exposure-drop
  prefix=$out/$exposure
  resume "$exposure" resume "$log.1.v5" "$prefix"
  send 'branch 21'
  reject_path 'select 21 . 2'
  reject_path 'select 21 . 0 0/1'
  send 'select 21 . 0 1'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish

  resume "$exposure-reuse" resume "$prefix.1.v5" "$prefix-reuse"
  send tick
  send 'drop 5'
  send 'group 21 23'
  send 'select 23 . 1'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish

  resume "$exposure-drop" resume "$prefix-reuse.1.v5" "$prefix-drop"
  send tick
  send 'drop 21'
  send tick
  send observe
  send checkpoint 'checkpoint saves=1'
  finish

  resume "$exposure-survivors" resume "$prefix-drop.1.v5"
  send tick
  finish
done
