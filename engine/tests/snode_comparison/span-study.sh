#!/usr/bin/env bash
# Run serially with a fresh public study seed. Each run owns its leases.
set -euo pipefail
umask 077
build=${1:?build directory}
workers=${2:?workers}
mode=${3:?bulk direct cuda}
out=${4:?new private output directory}
compare=${5:?compiled frontier_trace.cpp}
mkdir "$out"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
unset HCP_STUDY HCP_CONTINUITY HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_SPAN_CHILD
ticks() { local n=$1; while ((n--)); do echo tick; done; }
boundary() {
  awk '/^state /{s=""} {s=s $0 ORS} END{printf "%s",s}' "$1" > "$1.tail"
  awk '{print} /^work /{exit}' "$2" > "$2.head"
  "$compare" "$1.tail" "$2.head" boundary > "$2.boundary"
}
# A fitted +0.75 parent shift replaces +1. In both directions the
# child's new status must take effect before cell 8 searches.
child_transition() {
  local file=$p.$1
  echo tick | HCP_SPAN_CHILD=$1 "${run[@]}" save unused full > "$file"
  grep -q '^fit .* passes=2 claims=6 self_hits=0$' "$file"
  grep -Fqx 'claim 13 slot=24 stationary=1 request=1,0,0 accepted=1,0,0' "$file"
  grep -Fqx 'claim 7 slot=0 stationary=0 request=1,0,0 accepted=0.75,0,0 blocker=13 hits=1' "$file"
  grep -Fqx 'carry 7/0 0.75,0,0' "$file"
  grep -Fqx "claim 7/0 slot=1 stationary=$2 request=$3,0,0 accepted=$3,0,0" "$file"
  awk -v x="$4" '$1=="claim" && $2=="9" && $6=="accepted="x",0,0" && $7=="blocker=7/0" {ok=1}
    END{exit !ok}' "$file"
  grep -Fqx "pose 9 $4,0,0" "$file"
  grep -qx 'surface minimum=0' "$file"
  grep -q '^work tick=0 evaluated=0 pending=6 ' "$file"
  grep -q '^work tick=1 evaluated=6 pending=5 ' "$file"
  [[ $(grep -c '^phase tick ' "$file") == 1 ]]
  grep -q '^completed tick=1 ' "$file"
}
# The two attempts must follow the same alternating cycle, with an
# observation between them. Only the tick after folding 7 may publish.
child_refusal() {
  printf '%s\n' tick observe tick 'select 7' tick |
    HCP_SPAN_CHILD=alternate "${run[@]}" save unused full > "$p.alternate"
  awk '
    /^pass / {
      n++
      if ($2!=n || $3!="parent_request=1" || $7!="delta=-1") exit 1
      if (n%2) {
        if ($4!="parent_fit=0.75" || $5!="blocker=7/0" || $6!="child_held=1" ||
            $8!="child_request=0.75" || $9!="next_hold=0") exit 1
      } else if ($4!="parent_fit=1" || $5!="blocker=none" || $6!="child_held=0" ||
                 $8!="child_request=1" || $9!="next_hold=1") exit 1
    }
    /^unresolved stationary set$/ {if(n!=48) exit 1; n=0; refusals++}
    /^phase tick / {if (!folded) exit 1; ticks++}
    /^request select 7$/ {if(refusals!=2) exit 1; folded=1}
    END {if(n || refusals!=2 || ticks!=1) exit 1}
  ' "$p.alternate"
  [[ $(grep -c '^fit .* passes=48 claims=6 self_hits=0$' "$p.alternate") == 2 ]]
  [[ $(grep -c '^refused tick=0$' "$p.alternate") == 2 ]]
  [[ $(grep -c '^work tick=0 evaluated=0 pending=6 ' "$p.alternate") == 4 ]]
  [[ $(grep -c '^preserved tick=0 generation=1 bodies=6 fields=9 queued=4 ' "$p.alternate") == 3 ]]
  [[ $(grep -c '^fit .* passes=1 claims=4 self_hits=0$' "$p.alternate") == 2 ]]
  grep -q '^state tick=1 generation=2 7=fold ' "$p.alternate"
  grep -q '^work tick=1 evaluated=4 pending=3 ' "$p.alternate"
  grep -q '^claim 9 .* blocker=7 hits=1$' "$p.alternate"
  grep -qx 'surface minimum=0' "$p.alternate"
  grep -q '^completed tick=1 ' "$p.alternate"
}
child_nearby() {
  echo tick | HCP_SPAN_CHILD=nearby "${run[@]}" save unused full > "$p.nearby"
  [[ $(grep -c '^fit .* passes=1 claims=6 self_hits=0$' "$p.nearby") == 2 ]]
  grep -q '^work tick=1 evaluated=6 pending=5 ' "$p.nearby"
  grep -q '^claim 7/0 .* blocker=7 hits=1$' "$p.nearby"
  grep -qx 'surface minimum=0' "$p.nearby"
  grep -q '^completed tick=1 ' "$p.nearby"
}
# In the opt-in matrix, pair the four comparison cases with fresh
# controls. The control folds after two refusals, the candidate folds
# from the identical starting observation in a separate process.
child_control() {
  local p=$1
  (
    unset HCP_SPAN_RETAIN HCP_SPAN_REPLACE
    child_transition moves 0 1.75 2
    child_transition holds 1 2 2.25
    child_nearby
    child_refusal
  )
}
child_return() {
  local part
  printf '%s\n' tick tick | HCP_SPAN_CHILD=alternate "${run[@]}" save unused full > "$p.return"
  awk '
    /^request tick$/ {step++}
    /^phase tick / {commits++}
    /^fit / && ($3!="passes=1" || $5!="self_hits=0") {exit 1}
    /^return / && step==1 && $2=="searches=1" && $3=="matches=1" {kept++}
    /^return / && step==2 && $2=="searches=0" && $3=="matches=0" {fresh++}
    /^audit 7\/0 / && step==1 && $4=="evaluated=1" && $5=="pending=1" {pending++}
    /^claim 7\/0 / && step==2 && $4=="stationary=0" && $6!="accepted=1,0,0" {moved++}
    END {if(step!=2 || commits!=2 || kept!=1 || fresh!=1 || pending!=1 || moved!=1) exit 1}
  ' "$p.return"
  grep -Fqx 'claim 7 slot=0 stationary=0 request=1,0,0 accepted=0.75,0,0 blocker=7/0 hits=1' "$p.return"
  grep -Fqx 'claim 7/0 slot=1 stationary=1 request=0.75,0,0 accepted=1,0,0 blocker=7 hits=1' "$p.return"
  grep -q '^claim 9 .* accepted=1.25,0,0 blocker=7/0 hits=2$' "$p.return"
  grep -Fqx 'carry 7/0 0.75,0,0' "$p.return"
  grep -Fqx 'carry 7/0/1 0,0,0' "$p.return"
  grep -q '^completed tick=2 ' "$p.return"

  printf '%s\n' 'select 7' tick | HCP_SPAN_CHILD=alternate "${run[@]}" save unused full > "$p.folded"
  awk '/^request select 7$/{show=1} show' "$p.control.alternate" > "$p.control.folded"
  # Start both folded comparisons at the committed edit.
  awk '/^request select 7$/{show=1} show' "$p.folded" > "$p.folded.tail"
  "$compare" "$p.control.folded" "$p.folded.tail" > "$p.folded.pair"
  for part in moves holds nearby; do
    "$compare" "$p.control.$part" "$p.$part" > "$p.$part.pair"
  done
  awk -F, '$3!=-1 || $4!=-1 {exit 1}' "$p".{moves,holds,nearby,folded}.pair
  grep -Fqx 'return searches=1 matches=0' "$p.moves"
}
for layout in stable local; do
  export HCP_PUBLICATION=$layout
  for policy in selective all; do
    run=("$build/snode_cost" "$workers" exchange "$mode" "$policy")
    p=$out/$layout-$policy
    unset HCP_SPAN
    printf '%s\n' 'add 17 23' tick | "${run[@]}" save unused full > "$p.base"
    for id in 17 23; do grep -qx "pose $id 19.9990463,0.989483714,0" "$p.base"; done
    export HCP_SPAN=1
    child_transition moves 0 1.75 2
    child_transition holds 1 2 2.25
    child_nearby
    if [[ -v HCP_SPAN_RETAIN || -v HCP_SPAN_REPLACE ]]; then
      child_control "$p.control"
      child_return
    else
      child_refusal
    fi
    HCP_SPAN_PROBES=1 HCP_RIGID_CONTROL=1 "${run[@]}" save unused full </dev/null > "$p.probe"
    grep -qx 'span probes passed' "$p.probe"
    grep -qx 'rigid centre_shift=1 self_change=0' "$p.probe"
    printf '%s\n' 'add 17' tick 'zero-self 7' tick | "${run[@]}" save unused full > "$p.zero"
    printf '%s\n' 'add 17' tick tick | "${run[@]}" save unused full > "$p.self"
    grep -q '^pose 7 19.34166' "$p.zero"
    grep -q '^pose 7 20.09610' "$p.self"
    if grep -q ' blocker=' "$p.self" "$p.zero"; then exit 1; fi
    printf '%s\n' 'add 23 17' tick | "${run[@]}" save unused full > "$p.reverse"
    grep -q '^claim 17 .* blocker=23 ' "$p.reverse"
    printf '%s\n' 'add 17 23' confined tick tick 'select 9 . 1 2' tick \
      'select 9' tick 'select 9 . 1 2' tick checkpoint |
      "${run[@]}" save "$p.a" full > "$p.write"
    grep -qx 'refused tick=0' "$p.write"
    grep -q '^claim 23 .* blocker=17 ' "$p.write"
    grep -q '^claim 9/1 .* direction=' "$p.write"
    grep -q '^claim 9/1 .* blocker=' "$p.write"
    grep -q '^completed tick=5 pins=4 ' "$p.write"
    { echo tick; echo 'drop 17'; ticks 16; echo checkpoint; } |
      "${run[@]}" restore "$p.a.1.v5" full "$p.b" > "$p.middle"
    boundary "$p.write" "$p.middle"
    grep -q '^completed tick=17 pins=4 ' "$p.middle"
    ticks 16 | "${run[@]}" restore "$p.b.1.v5" full > "$p.last"
    boundary "$p.middle" "$p.last"
    grep -q '^completed tick=16 pins=4 ' "$p.last"
    if grep -q '^pose 17 ' "$p.last"; then exit 1; fi
    for part in base self zero reverse write middle last; do
      if [[ $policy == all ]]; then
        "$compare" "$out/$layout-selective.$part" "$p.$part" > "$p.$part.work"
      fi
      if [[ $layout == local ]]; then
        "$compare" "$out/stable-$policy.$part" "$p.$part" > "$p.$part.layout"
      fi
    done
    echo "checked $layout $policy $mode $workers"
  done
done
