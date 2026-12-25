#!/usr/bin/env bash
# Follow the same exposure and retirement sequence as span-study.sh,
# leaving the first writer alive across both restart boundaries.
set -euo pipefail
umask 077
build=${1:?build}
workers=${2:?workers}
mode=${3:?backend}
out=${4:?completed span-study directory}
compare=${5:?frontier_trace}
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_SPAN=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6 HCP_PUBLICATION=local
unset HCP_STUDY HCP_CONTINUITY HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_SPAN_CHILD
p=$out/local-selective
sequence() {
  printf '%s\n' 'add 17 23' tick tick 'select 9 . 1 2' tick 'select 9' tick 'select 9 . 1 2' tick tick 'drop 17'
  for ((j=0;j<32;j++)); do echo tick; done
}
run=("$build/snode_cost" "$workers" exchange "$mode" selective save unused full)
sequence | (unset HCP_SPAN; "${run[@]}") > "$p.plain"
if [[ -v HCP_SPAN_RETAIN || -v HCP_SPAN_REPLACE ]]; then
  # Compare each opt-in rule with its predecessor.
  if [[ -v HCP_SPAN_REPLACE ]]; then
    sequence | env -u HCP_SPAN_REPLACE HCP_SPAN_RETAIN=1 "${run[@]}" > "$p.control"
  else
    sequence | env -u HCP_SPAN_RETAIN "${run[@]}" > "$p.control"
  fi
  grep -q '^completed tick=38 ' "$p.control"
fi
sequence | "${run[@]}" > "$p.live"
if [[ -v HCP_SPAN_RETAIN || -v HCP_SPAN_REPLACE ]]; then
  "$compare" "$p.control" "$p.live" > "$p.placement"
fi
for file in "$p.plain" "$p.live"; do grep -q '^completed tick=38 ' "$file"; done
# Tick 22 of this uninterrupted run must still clear the long search.
awk '/^work tick=21 / {check=1}
     check && /^claim 9 / && $7=="blocker=7/0/1" && substr($8,6)+0>192 {ok=1}
     /^work tick=22 / {exit}
     END{exit !ok}' "$p.live"
"$compare" "$p.plain" "$p.live" > "$p.drift"
segment() {
  awk -v t="$2" -v end="$3" '/^state / && $2=="tick="t {show=1}
    show{print} show && /^work / && $2=="tick="end {exit}' "$1" > "$4"
}
for spec in 'middle 5 22 17' 'last 22 38 16'; do
  read -r part start end ticks <<< "$spec"
  segment "$p.live" "$start" "$end" "$p.reference"
  segment "$p.$part" 0 "$ticks" "$p.reader"
  "$compare" "$p.reference" "$p.reader" shared > "$p.$part.motion"
  cat "$p.$part.motion"
done
