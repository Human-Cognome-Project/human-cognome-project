#!/usr/bin/env bash
# Use the same operator entry point as a manual study. Each writer
# continues past its checkpoint to give the next process its own control.
set -euo pipefail
umask 077
build=${1:?build}
out=${2:?fresh directory}
compare=${3:?frontier_trace binary}
study=$(dirname "$0")/study.sh
mkdir "$out"
ticks() { local n=$1; while ((n--)); do echo tick; done; }
first() {
  printf '%s\n' tick 'select 7 . 0/1 2' tick 'select 9 . 1 2' tick 'add 17' tick \
    'add 23' tick 'select 9' tick checkpoint
}
middle() { printf '%s\n' tick 'select 9 . 1 2'; ticks 7; echo 'drop 17'; ticks 8; }
last() { printf '%s\n' tick 'select 9'; ticks 15; }
# Include the post-checkpoint observation at the start. Stop after the
# desired tick and before a second checkpoint or the final exit poll.
segment() {
  awk -v start="$2" -v end="$3" '
    /^state / && $2=="tick="start {show=1}
    show {print}
    show && /^work / && $2=="tick="end {exit}
  ' "$1"
}
for layout in stable local; do
  export HCP_PUBLICATION=$layout
  unset HCP_REVERSE_SOURCES
  if [[ $layout == local ]]; then export HCP_REVERSE_SOURCES=1; fi
  for variant in v5 offsets history both; do
    export HCP_CONTINUITY=$variant
    p=$out/$layout-$variant
    { first; middle; last; } | "$study" "$build" start "$p.a" > "$p.writer"
    { middle; echo checkpoint; last; } | "$study" "$build" resume "$p.a.1.v5" "$p.b" > "$p.middle"
    last | "$study" "$build" resume "$p.b.1.v5" > "$p.final"
    for part in writer middle final; do
      log=$p.$part
      grep -q '^completed .*pins=4 ' "$log"
      if grep -Eq '^refused|^phase tick .* (compile|up|down)=[1-9]' "$log"; then exit 1; fi
      if [[ $part != writer ]]; then
        grep -q '^phase initial .*compile=4 ' "$log"
        if grep -Eq '^request add|^phase edit .*compile=[1-9]' "$log"; then exit 1; fi
      fi
      if [[ $layout == local ]]; then
        "$compare" "$out/stable-$variant.$part" "$log" > "$p.$part.pair"
      fi
    done
    test "$(grep -c '^phase edit .*compile=1 ' "$p.writer")" = 1
    if grep -q '^pose 17 ' "$p.final"; then exit 1; fi
    awk '/^request checkpoint/{seen=1} seen' "$p.writer" > "$p.after"
    awk '/^request checkpoint/{seen=1} seen' "$p.middle" > "$p.next"
    segment "$p.after" 6 22 > "$p.first"
    segment "$p.middle" 0 16 > "$p.second"
    segment "$p.after" 22 38 > "$p.continuous"
    segment "$p.next" 16 32 > "$p.own"
    segment "$p.final" 0 16 > "$p.third"
    for pair in 'first second' 'own third' 'continuous third'; do
      read -r base receiver <<< "$pair"
      "$compare" "$p.$base" "$p.$receiver" resume > "$p.$base.csv"
      if [[ $base != continuous ]]; then
        for f in "$base" "$receiver"; do
          awk '{print} /^work /{exit}' "$p.$f" > "$p.$f.frame"
        done
        "$compare" "$p.$base.frame" "$p.$receiver.frame" boundary > "$p.$base.boundary"
      fi
    done
    echo "checked $layout $variant"
  done
done
