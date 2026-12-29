#!/usr/bin/env bash
# Emit a replay for snode_cost WORKERS exchange MODE selective save PATH full|thin.
# The caller sets HCP_FRONTIER=1, HCP_COVER_SLOTS and optional HCP_PUBLICATION.
set -eu
kind=${1:?host, steady, add, related or mix}
count=${2:?number of temporary entries}
entries() {
  local first=$1 i
  list=
  for ((i=0;i<count;i++)); do list+=" $((first+i))"; done
}
ticks() {
  local i
  for ((i=0;i<$1;i++)); do echo tick; done
}
case "$kind" in
  host)
    entries 17
    echo "add$list"
    for ((j=0;j<20;j++)); do
      echo 'select 7 . 0 0/1'       # exact repeat
      echo 'select 7 . 0 0/1 0/0'   # the field for 11 is already open
      echo 'select 7 . 0 0/1'
      echo 'select 7 . 0 0/1 2'     # open the repeated leaf for folded 9
      echo 'select 7 . 0 0/1'
    done
    echo 'select 9 0 1 2'
    echo 'select 7 . 0 0/1 2'
    echo "drop$list"
    echo tick
    ;;
  steady)
    entries 17
    echo "add$list"
    ticks 128
    echo 'select 7 . 0 0/1 2'
    ticks 128
    echo 'select 9 . 0 0/0 1'
    ticks 128
    echo 'select 7 . 0/1 2'
    ticks 128
    echo "drop$list"
    echo tick
    ;;
  add|related|mix)
    # Keep participation constant within the tick blocks. Alternating
    # admission poses excite both groups without injecting a force.
    for ((j=0;j<24;j++)); do
      entries $((17+30*(j%2)))
      echo "$kind$list"
      ticks 8
      echo "drop$list"
    done
    echo tick
    ;;
  *) exit 2 ;;
esac
