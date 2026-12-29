#!/usr/bin/env bash
# One fresh reader per comparison. Configure the matching seeded fixture first.
set -euo pipefail
umask 077
build=${1:?build}
workers=${2:?workers}
mode=${3:?backend}
out=${4:?new private directory}
fixture=${5:?base or extra}
[[ $fixture == base || $fixture == extra ]]
mkdir "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6 HCP_SPAN=1
unset HCP_STUDY HCP_CONTINUITY HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE
unset HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_REVERSE_SOURCES HCP_SPAN_RETAIN HCP_SPAN_REPLACE
unset HCP_CENTRE_STUDY

run_case() (
  local file=$out/$layout-$policy.$first.$child.$rule
  local end=38 rc=0 i
  export HCP_SPAN_FIRST=$first HCP_SPAN_CHILD=$child
  case $rule in
    retain) export HCP_SPAN_RETAIN=1 ;;
    replace) export HCP_SPAN_REPLACE=1 ;;
  esac
  # #629 refusals get the unchanged observe and retry. Require both.
  if [[ $fixture == base && ($child == changed || ($first != 9 && $rule != replace)) ]]; then
    end=2
  fi
  run() {
    {
      echo tick
      echo observe
      for ((i=2;i<=end;i++)); do echo tick; done
    } | "$build/snode_cost" "$workers" exchange "$mode" "$policy" save unused full > "$1" 2>&1
  }
  run "$file.strict" || rc=$?
  if ((rc)); then
    [[ $rc == 1 && $end == 38 ]]
    grep -q '^snode comparison: .* weighted centre$' "$file.strict"
    echo "strict centre failure $file"
  elif ((end==2)); then
    [[ $(grep -c '^refused tick=0$' "$file.strict") == 2 ]]
    grep -q '^completed tick=0 ' "$file.strict"
  else
    grep -q '^completed tick=38 ' "$file.strict"
  fi

  HCP_CENTRE_STUDY=observe run "$file.observe"
  if [[ $fixture == extra ]]; then
    grep -q '^moment tick=0 field=mV mass=5 ' "$file.observe"
  elif grep -q '^moment tick=0 field=mV ' "$file.observe"; then
    exit 1
  fi
  if ((end==2)); then
    [[ $(grep -c '^refused tick=0$' "$file.observe") == 2 ]]
    grep -q '^completed tick=0 ' "$file.observe"
  else
    grep -q '^completed tick=38 ' "$file.observe"
  fi
)
for layout in stable local; do
  export HCP_PUBLICATION=$layout
  for policy in selective all; do
    for first in 7 11 9; do
      for child in changed adjacent; do
        for rule in default retain replace; do
          run_case
        done
      done
    done
    echo "checked $fixture $layout $policy $mode $workers"
  done
done
