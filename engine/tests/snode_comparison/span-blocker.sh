#!/usr/bin/env bash
# Freshly acquire the same public fixture for every rule and position.
set -euo pipefail
umask 077
build=${1:?build}
workers=${2:?workers}
mode=${3:?backend}
out=${4:?new private directory}
compare=${5:?frontier_trace}
suite=${6:-blocker}
[[ $suite == blocker || $suite == replay ]]
mkdir "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6 HCP_SPAN=1
unset HCP_STUDY HCP_CONTINUITY HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE
unset HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_REVERSE_SOURCES HCP_SPAN_RETAIN HCP_SPAN_REPLACE

run_case() {
  (
    export HCP_SPAN_CHILD=$1
    case $2 in
      retain) export HCP_SPAN_RETAIN=1 ;;
      replace) export HCP_SPAN_REPLACE=1 ;;
    esac
    printf '%s\n' tick observe tick | "$build/snode_cost" "$workers" exchange "$mode" "$policy" save unused full
  ) > "$3"
}
check_replay() {
  local p=$prefix.$1.$2 rule
  for rule in default retain replace; do
    HCP_SPAN_FIRST=$1 run_case "$2" "$rule" "$p.$rule"
    awk -v rule="$rule" -v first="$1" -v test="$2" -f "$(dirname "$0")/span-replay.awk" "$p.$rule"
  done
  "$compare" "$p.default" "$p.retain" > "$p.pair"
  # The lower starts all refuse. Only 9 first advances under all three rules.
  if [[ $2 == changed || $1 == 9 ]]; then
    "$compare" "$p.retain" "$p.replace" >> "$p.pair"
  fi
  awk -F, '$3!=-1 || $4!=-1 {exit 1}' "$p.pair"
}

# The first three numbers after the case name are parent fit, revised
# request and first published fit of the child on the first held pass.
check_case() {
  local p=$prefix.$1 rule file
  for rule in default retain replace; do
    file=$p.$rule
    run_case "$1" "$rule" "$file"
    awk -v rule="$rule" -v test="$1" -v parent="$2" -v request="$3" -v trial="$4" \
      -f "$(dirname "$0")/span-blocker.awk" "$file"
  done
  "$compare" "$p.default" "$p.retain" > "$p.pair"
  if [[ $1 != lower && $1 != second ]]; then
    "$compare" "$p.retain" "$p.replace" >> "$p.pair"
  fi
  awk -F, '$3!=-1 || $4!=-1 {exit 1}' "$p.pair"
}
for layout in stable local; do
  export HCP_PUBLICATION=$layout
  for policy in selective all; do
    prefix=$out/$layout-$policy
    if [[ $suite == replay ]]; then
      for first in 7 11 9; do
        check_replay "$first" changed
        check_replay "$first" adjacent
      done
      echo "checked replay guard $layout $policy $mode $workers"
      continue
    fi
    check_case second 0.5 0.625 1
    check_case lower 0.499999881 0.624999881 0.999999881
    check_case upper 0.500000119 0.625000119 1.00000024
    check_case middle 0.5625 0.6875 1.0625
    check_case touch 0.625 0.75 1.125
    echo "checked second blocker $layout $policy $mode $workers"
  done
done
