#!/usr/bin/env bash
# Run serially against the dedicated synthetic public store. Its owner
# extends the trusted publication list as new recipes become available.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?workers}
mode=${3:?backend}
out=${4:?new private directory}
compare=${5:?compiled frontier_trace.cpp}
mkdir "$out"
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_COVER_SLOTS=6
unset HCP_SHARED_FIELD HCP_WIDE_ROWS HCP_NESTED_START HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_HOST_HEAP HCP_VERIFY_PATCH
run=("$binary" "$workers" exchange "$mode" selective)
head -1 "${HCP_COVER_PINS:?public sources}" > "$out/sources"
printf '%s\n' tick 'select 7 . 0/1 2' tick 'select 9 . 1 2' tick > "$out/start"
printf '%s\n' 'add 17' tick > "$out/one"
printf '%s\n' 'add 23' tick 'select 9' tick > "$out/two"
{
  printf '%s\n' tick 'select 9 . 1 2'
  for ((i=1;i<8;i++)); do echo tick; done
  echo 'drop 17'
  for ((i=0;i<8;i++)); do echo tick; done
} > "$out/continue"
{
  printf '%s\n' tick 'select 9'
  for ((i=1;i<16;i++)); do echo tick; done
} > "$out/last"
cat "$out"/{start,one,two,continue,last} > "$out/live"
printf '%s\n' 'add 5' 'add 47' tick 'drop 5' tick checkpoint > "$out/other"

# In particular, choose the roster only after the process has admitted
# the base. Compare a restored operating frame before releasing input.
study() (
  local log=$1 case=$2
  shift 2
  if [[ $1 == save ]]; then export HCP_WIDE_ROWS=1; fi
  if [[ $case == last || $case == inspect ]]; then unset HCP_ROSTER_WRITER; fi
  coproc RECEIVER { exec "${run[@]}" "$@"; }
  pid=$RECEIVER_PID
  exec {reader}<&"${RECEIVER[0]}" {sender}>&"${RECEIVER[1]}"
  original=${RECEIVER[1]}
  exec {original}>&-
  # A failed boundary check must still let the receiver finish its last
  # observation and release its lease. Closing stdout early risks SIGPIPE.
  drain() {
    exec {sender}>&-
    cat <&"$reader" >> "$1"
    wait "$pid"
  }
  trap 'drain /dev/null || true' EXIT
  until_marker() {
    while IFS= read -r line <&"$reader"; do
      echo "$line"
      if [[ $line == "$1" ]]; then return; fi
    done
    return 1
  }
  until_marker ready > "$log"
  if [[ $1 == restore ]]; then
    "$compare" "$2.frame" "$log" boundary > "$log.boundary"
    grep -qx 'recipe_wide=1 configured_wide=1' "$log"
    grep -q '^phase initial .*compile=4 ' "$log"
  else
    grep -q '^phase initial .*compile=3 ' "$log"
  fi
  case "$case" in
    write)
      cat "$out/start" "$out/one" >&"$sender"
      echo checkpoint >&"$sender"
      until_marker 'checkpoint saves=1 refused=0' >> "$log"
      awk '/^state /{s=""} {s=s $0 ORS} END {printf "%s",s}' "$log" > "$log.1.v5.frame"
      sha256sum "$log.1.v5" "$HCP_COVER_PINS" "$out"/hcp-template-* > "$log.guard"
      cat "$out/two" >&"$sender"
      echo stale-source >&"$sender"
      until_marker 'checkpoint saves=1 refused=1' >> "$log"
      sha256sum --check --status "$log.guard"
      test ! -e "$log.2.v5"
      printf 'checkpoint\ncheckpoint\n' >&"$sender"
      ;;
    continue) cat "$out/continue" >&"$sender"; printf 'checkpoint\ncheckpoint\n' >&"$sender" ;;
    other) cat "$out/start" "$out/other" >&"$sender" ;;
    live|last) cat "$out/$case" >&"$sender" ;;
    inspect) echo tick >&"$sender" ;;
  esac
  trap - EXIT
  drain "$log"
  grep -q '^completed .*pins=4 ' "$log"
  if [[ $1 == restore ]]; then
    if grep -Eq '^request add |^phase edit .*compile=[1-9]' "$log"; then exit 1; fi
  fi
)

# The receiver directory omits the optional recovery companion.
copy_save() {
  local f=$1 n=$2
  cp "$out"/hcp-template-*.json "$f.$n.v5" "$out/read/"
  awk '/^state /{s=""} {s=s $0 ORS} END{printf "%s",s}' "$f" > "$out/read/${f##*/}.$n.v5.frame"
}

mkdir "$out/read"
for side in stable local; do
  export HCP_PUBLICATION=$side
  p=$out/$side
  before=$(wc -l < "$HCP_COVER_PINS")
  study "$p.live" live save "$p.unused" full
  study "$p.write" write save "$p.write" full
  grep -qx 'assembly reused=0 entries=5 roots=4 tools=9 declarations=15' "$p.write"
  grep -qx 'assembly reused=0 entries=6 roots=4 tools=9 declarations=16' "$p.write"
  grep -qx 'assembly reused=1 entries=6' "$p.write"
  test "$(grep -c '^phase edit .*compile=1 ' "$p.write")" = 1
  grep -qx 'shared mass=523 sources=8 late_divisor=512' "$p.write"
  grep -qx 'shared mass=523 sources=6 late_divisor=512' "$p.write"
  # The pre-refusal save still opens on its original ticket.
  study "$p.original" inspect restore "$p.write.1.v5" full
  grep -qx 'shared mass=267 sources=7 late_divisor=512' "$p.original"
  if grep -q '^pose 23 ' "$p.original"; then exit 1; fi

  copy_save "$p.write" 2
  saved=$out/read/$side.write.2.v5
  if HCP_COVER_PINS="$out/sources" "${run[@]}" restore "$saved" full < /dev/null > "$p.denied" 2>&1; then exit 1; fi
  grep -q 'public publication is not configured' "$p.denied"
  if grep -Eq '^phase runtime |^state |^ready' "$p.denied"; then exit 1; fi
  study "$p.middle" continue restore "$saved" full "$p.middle"
  grep -qx 'V5 saved_tick=6 local_tick=0 rows=8' "$p.middle"
  grep -qx 'assembly reused=1 entries=5' "$p.middle"
  awk '/^request drop 17$/ {drop++}
       /^shared / && $2!=(drop ? "mass=267" : "mass=523") {bad++}
       /^pose 17 / && drop {bad++}
       /^pose 23 / {seen++}
       /^state / {states++}
       END{exit !(drop==1 && !bad && seen==states)}' "$p.middle"
  copy_save "$p.middle" 1
  study "$p.final" last restore "$out/read/$side.middle.1.v5" full
  grep -qx 'V5 saved_tick=16 local_tick=0 rows=9' "$p.final"
  grep -q '^request select 9$' "$p.final"
  if grep -Eq '^pose 17 |^shared mass=523 ' "$p.final"; then exit 1; fi
  grep -q '^completed tick=16 ' "$p.final"

  study "$p.alt" other save "$p.alt" full
  copy_save "$p.alt" 1
  study "$p.alternate" inspect restore "$out/read/$side.alt.1.v5" full
  grep -q '^pose 47 ' "$p.alternate"
  if grep -Eq '^pose (5|17|23) ' "$p.alternate"; then exit 1; fi
  test "$(wc -l < "$HCP_COVER_PINS")" = "$((before+4))"

  # Compare uninterrupted and restarted motion at equal relative ticks.
  # Include the boundary on both sides and exclude checkpoint observations.
  awk '/^state tick=6 /{show=1} show{print} /^work tick=22 /{exit}' "$p.live" > "$p.first"
  awk '/^request checkpoint/{exit} {print}' "$p.middle" > "$p.motion"
  awk '/^state tick=22 /{show=1} show' "$p.live" > "$p.last"
  "$compare" "$p.first" "$p.motion" shared > "$p.middle.csv"
  "$compare" "$p.last" "$p.final" shared > "$p.final.csv"
done
for part in live write original middle final alt alternate; do
  "$compare" "$out/stable.$part" "$out/local.$part" > "$out/$part.pair"
done
echo "checked $mode $workers"
