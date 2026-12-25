#!/usr/bin/env bash
# Freshly acquire the same public fixture for every rule and position.
set -euo pipefail
umask 077
build=${1:?build}
workers=${2:?workers}
mode=${3:?backend}
out=${4:?new private directory}
compare=${5:?frontier_trace}
mkdir "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6 HCP_SPAN=1
unset HCP_STUDY HCP_CONTINUITY HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE
unset HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_REVERSE_SOURCES HCP_SPAN_RETAIN HCP_SPAN_REPLACE

# The first three numbers after the case name are parent fit, revised
# request and first published fit of the child on the first held pass.
check_case() {
  local p=$prefix.$1 rule file
  for rule in default retain replace; do
    file=$p.$rule
    (
      export HCP_SPAN_CHILD=$1
      case $rule in
        retain) export HCP_SPAN_RETAIN=1 ;;
        replace) export HCP_SPAN_REPLACE=1 ;;
      esac
      printf '%s\n' tick observe tick | "$build/snode_cost" "$workers" exchange "$mode" "$policy" save unused full
    ) > "$file"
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
    check_case second 0.5 0.625 1
    check_case lower 0.499999881 0.624999881 0.999999881
    check_case upper 0.500000119 0.625000119 1.00000024
    check_case middle 0.5625 0.6875 1.0625
    check_case touch 0.625 0.75 1.125
    echo "checked second blocker $layout $policy $mode $workers"
  done
done
