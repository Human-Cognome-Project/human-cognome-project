#!/usr/bin/env bash
set -euo pipefail

if (( $# != 4 )); then
  printf 'usage: %s BUILD EVIDENCE cpu|cuda point|occupied\n' "$0" >&2
  exit 2
fi
build=$1
evidence=$2
backend=$3
mode=$4
case "$backend" in cpu|cuda) ;; *) exit 2 ;; esac
case "$mode" in point|occupied) ;; *) exit 2 ;; esac

mkdir -p "$evidence"
stem="$evidence/$backend-$mode"
ticks=(1 2 3 4 8 16 32 64 256 1024 4096 8192 16384 32768 65536 100000 131072 150000 165000 170000 171000 172000)
project=1
if [[ $mode == point ]]; then
  ticks+=(180000 190000 195000 196000 198000 200000)
  project=0
fi
previous=0
for tick in "${ticks[@]}"; do
  printf 'tick %d\n' "$((tick-previous))"
  previous=$tick
done > "$stem.commands"
printf 'quit\n' >> "$stem.commands"

source "$build/engine-env.sh"
export TI_OFFLINE_CACHE_FILE_PATH="$evidence/cache-$backend-$mode"
probe="$build/viewport/viewport_nibble_occupancy_probe"
sha256sum "$probe" "$stem.commands" > "$stem.sha256"
printf 'requested_backend=%s mode=%s commanded_last_tick=%s\n' "$backend" "$mode" "$previous" > "$stem.run"
if HCP_ORDERED_BYTE_TRACE=1 HCP_NIBBLE_OCCUPANCY_EXPERIMENT=$project \
    /usr/bin/time -o "$stem.time" -f 'elapsed_s=%e max_rss_kib=%M exit=%x' \
    "$probe" all "$backend" "$stem.commands" --ordered > "$stem.jsonl" 2> "$stem.log"; then
  printf 'exit=0 stopping_command=quit\n' >> "$stem.run"
else
  status=$?
  printf 'exit=%s stopping_command=check_native_status\n' "$status" >> "$stem.run"
  exit "$status"
fi
