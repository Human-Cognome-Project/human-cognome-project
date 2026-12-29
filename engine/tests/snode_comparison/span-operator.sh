#!/usr/bin/env bash
# Independent manual-entry replay including a reordered publication.
set -euo pipefail
umask 077
build=${1:?build}
out=${2:?fresh private directory}
compare=${3:?frontier_trace}
study=$(dirname "$0")/study.sh
mkdir "$out"
export HCP_SPAN=1
unset HCP_CONTINUITY HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_SPAN_CHILD
for layout in local stable; do
  export HCP_PUBLICATION=$layout
  p=$out/$layout
  printf '%s\n' tick 'add 47' 'related 5' 'select 9 . 1 2' tick observe checkpoint quit |
    "$study" "$build" start "$p.a" > "$p.write"
  printf '%s\n' 'drop 47 5' tick checkpoint quit |
    "$study" "$build" resume "$p.a.1.v5" "$p.b" > "$p.resume"
  "$study" "$build" resume "$p.b.1.v5" </dev/null > "$p.clean"
  for pair in 'write resume' 'resume clean'; do
    read -r source next <<< "$pair"
    awk '/^state /{s=""} {s=s $0 ORS} END{printf "%s",s}' "$p.$source" > "$p.$source.tail"
    awk '{print} /^work /{exit}' "$p.$next" > "$p.$next.head"
    "$compare" "$p.$source.tail" "$p.$next.head" boundary
  done
  grep -q '^state .*47=fold 5=fold' "$p.write.tail"
  grep -q '^state .*5=fold .*47=fold' "$p.resume.head"
  if grep -Eq '^pose (47|5) ' "$p.clean"; then exit 1; fi
  for change in 's/5=fold/5=fold 5=fold/' 's/5=fold/5=parts/' 's/7:0x/7:1x/' \
                's/source:1\//context:1\//' 's/256\/256/255\/256/'; do
    sed "$change" "$p.resume.head" > "$p.invalid"
    if "$compare" "$p.write.tail" "$p.invalid" boundary > "$p.rejection" 2>&1; then exit 1; fi
    grep -Eq 'duplicate exposure|ordinal, weight' "$p.rejection"
  done
done
