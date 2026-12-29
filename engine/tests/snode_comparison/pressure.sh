#!/usr/bin/env bash
# Provide placement.sh's output and the two concatenated batches from #476.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk or cuda}
cases=${4:?placement.sh directory}
commands=${5:?2400 lines}
compare=${6:?compiled frontier_trace.cpp}
out=${7:?new private output directory}
dir=$(dirname "$0")
test "$(sha256sum < "$commands" | cut -d' ' -f1)" = 103945fc8f676d0ab5d3c5ebf2b3b8aea33be75c07726d1a2c63588487288887
mkdir "$out"
export HCP_PRESSURE=1 HCP_FRONTIER=1 HCP_PUBLICATION=local HCP_NESTED_START=1
unset HCP_HOST_HEAP HCP_WIDE_ROWS HCP_VERIFY_PATCH
export HCP_RANGE_AUDIT=1
cat "$cases/common.in" "$cases/direct.in" > "$out/setup"
{
  cat "$out/setup"
  for ((i=0;i<20;i++)); do
    echo 'select 21'
    cat "$cases/direct.in"
  done
} > "$out/cycles"
{ cat "$out/setup"; head -1200 "$commands"; } > "$out/10.in"
tail -1200 "$commands" > "$out/12.in"
for name in cycles 10.in 12.in; do
  printf 'tick\ntick\n' >> "$out/$name"
  unset HCP_LAYOUT_TRACE
  export HCP_COVER_SLOTS=10
  skip=7
  case $name in
    cycles) export HCP_LAYOUT_TRACE=1; expected=40,0,0 ;;
    10.in) expected=1108,40,52 ;;
    12.in) export HCP_COVER_SLOTS=12; skip=0; expected=857,33,310 ;;
  esac
  for policy in base repair; do
    if [[ $policy == base ]]; then export HCP_FIRST_FIT=1; else unset HCP_FIRST_FIT; fi
    f=$out/$policy-$name.log
    "$binary" "$workers" exchange "$mode" selective save "$out/unused.v5" full < "$out/$name" > "$f"
    awk -v skip="$skip" -v expected="${expected%%,*}" -f "$dir/reconcile.awk" "$f"
    awk -v skip="$skip" -f "$dir/range-summary.awk" "$f" > "$f.csv"
    awk -v skip="$skip" -v expected="$expected" '
      /^request select / {n++}
      n>skip && /^unchanged$/ {r++}
      n>skip && /^capacity refused/ {b++}
      n>skip && /^local / {a++}
      END {exit ((a "," r+0 "," b+0)!=expected)}' "$f"
    if [[ $name == cycles ]]; then
      awk '/^ranges/ && ++n>=8 && n%2==0 {
             if (n>8 && $0==last) restored++
             last=$0
           }
           END {print "identical prior placements",restored+0; exit (n!=48)}' "$f"
    fi
  done
  "$compare" "$out/base-$name.log" "$out/repair-$name.log" > "$out/$name.csv"
done
test ! -e "$out/unused.v5"
echo "checked $mode $workers"
