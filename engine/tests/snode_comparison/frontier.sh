#!/usr/bin/env bash
# Use the same dedicated fixture and environment as exchange.sh.
# Each side acquires the same pins in a new process for each measurement.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk, direct or cuda}
out=${4:?new private directory}
mkdir "$out"
ticks() {
  local i
  for ((i=0;i<128;i++)); do echo tick; done
}
sequence() {
  local n=$1 i entries=
  for ((i=0;i<n;i++)); do entries+=" $((17+i))"; done
  echo "add$entries"
  ticks
  echo 'select 7 . 0 0/1 2'
  ticks
  echo 'select 9 . 0 0/0 1'
  ticks
  echo 'select 7 . 0/1 2'
  ticks
  echo "drop$entries"
  echo tick
}
last_frame() {
  awk '/^state /{s=""} /^(state |pose |point |audit |saved |work )/{s=s $0 ORS} END{printf "%s",s}' "$1"
}
for spec in 6-2 64-2 64-12 64-60; do
  export HCP_COVER_SLOTS=${spec%-*}
  sequence "${spec#*-}" > "$out/$spec.in"
  for side in dense frontier; do
    unset HCP_FRONTIER
    if [[ $side == frontier ]]; then export HCP_FRONTIER=1; fi
    for policy in selective all; do
      # Force participation away from the sparse case at fixed capacity.
      if [[ $policy == all && $spec != 64-* ]]; then continue; fi
      prefix=$out/$spec-$side-$policy
      for cadence in full thin; do
        "$binary" "$workers" exchange "$mode" "$policy" save "$prefix-$cadence.v5" "$cadence" \
          < "$out/$spec.in" > "$prefix-$cadence.log"
      done
      diff -u <(last_frame "$prefix-full.log") <(last_frame "$prefix-thin.log")
      echo "checked $mode $workers $spec $side $policy"
    done
  done
done
