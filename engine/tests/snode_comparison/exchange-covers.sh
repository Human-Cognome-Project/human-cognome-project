#!/usr/bin/env bash
# Feed one pair per tick to an already compiled candidate. An empty
# suffix is aggregate. "." alone retains the parts declaration.
set -eu
paths=(. 0 0/0 0/1 1 2)
covers=('')
for ((mask=1;mask<64;mask++)); do
  # With no root, cover both repeated branches and both leaves of C.
  if (( !(mask&1) && (!(mask&16) || !(mask&32) || (!(mask&2) && (mask&12)!=12)) )); then
    continue
  fi
  suffix=
  for i in "${!paths[@]}"; do
    if (( mask & (1<<i) )); then suffix+=" ${paths[i]}"; fi
  done
  covers+=("$suffix")
done
echo tick
for i in "${!covers[@]}"; do
  echo "select 7${covers[i]}"
  for j in "${!covers[@]}"; do
    index=$((i%2 ? ${#covers[@]}-1-j : j))
    echo "select 9${covers[index]}"
    echo tick
  done
done
