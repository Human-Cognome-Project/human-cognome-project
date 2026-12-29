#!/usr/bin/env bash
# Private synthetic Warm fixture. Each binary invocation owns its leases.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk direct or cuda}
out=${4:?new private output directory}
compare=${5:?compiled frontier_trace.cpp}
mkdir "$out"
export HCP_FRONTIER=1 HCP_COVER_SLOTS=6 HCP_SHARED_FIELD=1
unset HCP_WIDE_ROWS HCP_NESTED_START HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_HOST_HEAP HCP_VERIFY_PATCH
run=("$binary" "$workers" exchange "$mode" selective)
cp "${HCP_COVER_PINS:?shared fixture}" "$out/refs"
export HCP_COVER_PINS="$out/refs"
# Leave the base intact. Substitute the base revision for the late
# revision, then independently offer the late ticket as the assembled one.
awk 'NF==7 {print $1,$2,$3,$4,$3,$6,$7}' "$out/refs" > "$out/wrong-late"
awk 'NF==7 {print $1,$2,$3,$4,$5,$4,$5}' "$out/refs" > "$out/wrong-joined"
# Recovery of the committed roster should work with no usable late ticket.
awk 'NF==7 {print $1,$2,$3,"-","-",$6,$7}' "$out/refs" > "$out/assembled"
awk 'NF==7 {print $1,$2,$3}' "$out/refs" > "$out/base"
printf '%s\n' tick 'select 7 . 0/1 2' tick 'select 9 . 1 2' tick > "$out/before"
echo 'add 17' > "$out/request"
cat "$out/before" "$out/request" > "$out/offer"
printf '%s\n' tick 'select 9' tick > "$out/motion"
cat "$out/request" "$out/motion" > "$out/retry"
cat "$out/offer" "$out/motion" > "$out/write"
{
  printf '%s\n' tick 'select 9 . 1 2'
  for ((i=1;i<16;i++)); do echo tick; done
  echo 'drop 17'
  for ((i=0;i<16;i++)); do echo tick; done
} > "$out/after"
cat "$out/write" "$out/after" > "$out/live"

# Read and check the receiver's first frame before it can see a command.
resume() (
  local writer=$1 log=$2 phase=$3 saved=$4 next=$5 input=$6 tick=$7 rows=$8
  coproc LIVE { exec "${run[@]}" "$phase" "$saved" full "$next"; }
  pid=$LIVE_PID
  exec {reader}<&"${LIVE[0]}" {sender}>&"${LIVE[1]}"
  original=${LIVE[1]}
  exec {original}>&-
  while IFS= read -r line <&"$reader"; do
    echo "$line"
    if [[ $line == ready ]]; then break; fi
  done > "$log"
  grep -qx ready "$log"
  grep -qx "V5 saved_tick=$tick local_tick=0 rows=$rows" "$log"
  awk '/^state / {s=""} {s=s $0 ORS} END {printf "%s",s}' "$writer" > "$log.last"
  "$compare" "$log.last" "$log" boundary > "$log.boundary"
  if [[ $phase == joined ]]; then
    grep -qx 'shared mass=267 sources=5 late_divisor=512' "$log"
    grep -qx 'recipe_wide=1 configured_wide=1' "$log"
  else
    grep -qx 'recipe_wide=0 configured_wide=1' "$log"
  fi
  cat "$input" >&"$sender"
  exec {sender}>&-
  cat <&"$reader" >> "$log"
  wait "$pid"
)

check_writer() {
  awk '
    /^request add 17$/ {adds++}
    /^phase edit / {walks+=substr($4,9)}
    /^shared mass=11 sources=6 late_divisor=0$/ && !adds {before++}
    /^shared mass=267 sources=7 late_divisor=512$/ && !folded {mixed++}
    /^shared mass=267 sources=5 late_divisor=512$/ {folded++}
    /^audit 17 .*evaluated=1 / {evaluated++}
    /^completed .*pins=4 / {done++}
    END {exit !(before && adds==1 && walks==1 && mixed==2 && folded>=2 && evaluated && done)}' "$1"
}

for side in stable local; do
  export HCP_PUBLICATION=$side
  p=$out/$side
  HCP_WIDE_ROWS=1 "${run[@]}" save "$p.live.v5" full < "$out/live" > "$p.live"
  check_writer "$p.live"
  # The tenth observation is the shared checkpoint boundary.
  awk '/^state / {n++} n>=10' "$p.live" > "$p.tail"
  HCP_WIDE_ROWS=1 "${run[@]}" save "$p.wide.v5" full < "$out/write" > "$p.wide"

  rc=0
  "${run[@]}" save "$p.base.v5" full < "$out/offer" > "$p.fail" || rc=$?
  test "$rc" = 75
  grep -qx 'width request contribution=256 bits=8 pins=3 tick=3' "$p.fail"
  grep -q '^completed tick=3 pins=3 ' "$p.fail"
  sha256sum "$p.base.v5" "$out/request" "$out/refs" > "$p.digest"
  if HCP_COVER_PINS="$out/wrong-late" HCP_WIDE_ROWS=1 "${run[@]}" restore "$p.base.v5" full \
      "$p.partial.v5" < "$out/request" > "$p.stale" 2>&1; then exit 1; fi
  grep -qx ready "$p.stale"
  grep -q 'publication head differs from requested revision' "$p.stale"
  test ! -e "$p.partial.v5"
  sha256sum --check --status "$p.digest"
  HCP_WIDE_ROWS=1 resume "$p.fail" "$p.retry" restore "$p.base.v5" "$p.retry.v5" "$out/retry" 3 8
  "$compare" "$p.wide" "$p.retry" retry > "$p.offer.csv"

  for route in wide retry; do
    f=$p.$route
    check_writer "$f"
    saved=5
    if [[ $route == retry ]]; then saved=2; fi
    sha256sum "$f.v5" "$out"/hcp-template-* >> "$p.digest"
    if HCP_COVER_PINS="$out/wrong-joined" "${run[@]}" joined "$f.v5" full \
        < /dev/null > "$f.wrong" 2>&1; then exit 1; fi
    grep -q 'mixed V5' "$f.wrong"
    if grep -Eq '^(phase runtime |state |ready)' "$f.wrong"; then exit 1; fi
    sha256sum --check --status "$p.digest"

    # Recover using just V5 and its standard manifest in a new directory.
    mkdir "$f.read"
    cp "$out"/hcp-template-*.json "$f.v5" "$f.read/"
    HCP_COVER_PINS="$out/assembled" resume "$f" "$f.resume" joined "$f.read/${f##*/}.v5" "$f.retired.v5" "$out/after" "$saved" 7
    awk '
      /^phase initial .*compile=4 / {built++}
      /^phase edit / {walks+=substr($4,9)}
      /^request add / {bad++}
      /^request drop 17$/ {drop++}
      /^shared / && !drop && $2!="mass=267" {bad++}
      /^shared / && drop && $2!="mass=11" {bad++}
      /^shared mass=267 sources=7 / {opened++}
      /^audit 17 / && drop {bad++}
      /^completed tick=32 pins=4 / {done++}
      END {exit !(built && !walks && opened && drop==1 && !bad && done)}' "$f.resume"
    "$compare" "$p.tail" "$f.resume" shared > "$f.csv"
    cmp "$f.v5" "$f.read/${f##*/}.v5"
    HCP_COVER_PINS="$out/base" "${run[@]}" restore "$f.retired.v5" full < /dev/null > "$f.final"
    grep -qx 'V5 saved_tick=32 local_tick=0 rows=8' "$f.final"
    grep -qx 'recipe_wide=0 configured_wide=0' "$f.final"
    grep -q '^completed tick=0 pins=3 ' "$f.final"
    if grep -q '^pose 17 ' "$f.final"; then exit 1; fi
    awk '/^state /{s=""} {s=s $0 ORS} END {printf "%s",s}' "$f.resume" > "$f.final.last"
    sed '/^ready$/q' "$f.final" > "$f.first"
    "$compare" "$f.final.last" "$f.first" boundary > "$f.final.boundary"
    sha256sum --check --status "$p.digest"
  done
done
for part in live fail wide retry {wide,retry}.{resume,final}; do
  "$compare" "$out/stable.$part" "$out/local.$part" > "$out/$part.pair"
done
echo "checked $mode $workers"
