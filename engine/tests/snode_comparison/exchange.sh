#!/usr/bin/env bash
# Source the chosen cost build's engine-env.sh and set both private
# fixture variables. Provide a new directory for each serial replay.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk, direct or cuda}
out=${4:?new private output directory}
mkdir "$out"
cat > "$out/before" <<'COMMANDS'
tick
invalid 7 0
select 7 . 0 0/1 2
select 7 . 0 0/1
select 9 . 1 2
tick
select 7 . 0/1
select 7
select 9
tick
select 7 . 0/1
select 7 . 0 0/1
tick
select 9 . 0 0/0 2
tick
budget 17 19 21
add 17 19
tick
duplicate 17 17
drop 19 17
add 21
stale
tick
drop 21
select 7 . 0/1 2
select 9
tick
tick
COMMANDS
cat > "$out/after" <<'COMMANDS'
tick
select 7 . 0 0/1 2
select 9 . 0/0 1
tick
add 17
tick
drop 17
select 7
tick
select 7 . 0 0/0 0/1 1 2
tick
tick
COMMANDS
last_frame() {
  awk '/^state /{s=""} /^(state |pose |point |audit |saved |work )/{s=s $0 ORS} END{printf "%s",s}' "$1"
}
# V5 carries the active geometry. Ignore local claims, history and clock.
boundary() {
  awk -v side="$2" '/^state /{if (side=="receiver" && n++) exit
    s=""; $2=$3=""; s=$0 ORS}
    /^(pose |point )/{s=s $0 ORS} END{printf "%s",s}' "$1"
}
for policy in selective all; do
  for cadence in full thin; do
    prefix=$out/$policy-$cadence
    run=("$binary" "$workers" exchange "$mode" "$policy")
    "${run[@]}" save "$prefix.v5" "$cadence" < "$out/before" > "$prefix.save"
    "${run[@]}" restore "$prefix.v5" "$cadence" < "$out/after" > "$prefix.restore"
    if [[ $cadence == full ]]; then
      diff -u <(boundary "$prefix.save" writer) <(boundary "$prefix.restore" receiver)
    fi
  done
  for phase in save restore; do
    diff -u <(last_frame "$out/$policy-full.$phase") <(last_frame "$out/$policy-thin.$phase")
  done
done
for phase in save restore; do
  diff -u <(grep -E '^(pose|state|saved|point) ' "$out/selective-full.$phase") \
          <(grep -E '^(pose|state|saved|point) ' "$out/all-full.$phase")
done
echo "checked $mode $workers"
