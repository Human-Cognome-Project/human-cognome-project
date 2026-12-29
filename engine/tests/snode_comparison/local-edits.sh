#!/usr/bin/env bash
# Emit exchange commands. Run with HCP_COVER_SLOTS at least count + 4.
set -eu
kind=${1:?add or related}
count=${2:?temporary population}
entries=
for ((i=0;i<count;i++)); do entries+=" $((17+i))"; done
echo "$kind$entries"
echo tick
for ((j=0;j<${3:-12};j++)); do
  echo 'select 7 . 0 0/1'
  echo 'select 7 . 0 0/1 0/0'
  echo 'select 7 . 0 0/1'
  echo 'select 7 . 0 0/1 2'
  echo 'select 9 . 2'
  echo 'select 7 . 0 0/1'
  echo 'select 9'
  echo 'select 7 . 0 0/1 2'
  echo 'select 7 . 0 0/1'
  echo tick
done
echo "drop$entries"
echo tick
