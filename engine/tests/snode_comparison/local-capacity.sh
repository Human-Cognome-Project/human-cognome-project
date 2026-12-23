#!/usr/bin/env bash
# Use the private Warm setup for exchange.sh. Each regression starts
# in a fresh native process. Only the ordinary replay writes V5.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk or cuda}
out=${4:?new private directory}
mkdir "$out"
export HCP_FRONTIER=1 HCP_NESTED_START=1
unset HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_HOST_HEAP HCP_VERIFY_PATCH
cat > "$out/expansion.in" <<'END'
select 7 . 0 0/0 0/1 1 2
select 9 . 0 0/0 0/1 1 2
select 17 . 0 0/0 0/1 1 2
select 18 . 0 0/0 0/1 1 2
tick
END
cat > "$out/context.in" <<'END'
select 7 0 0/0 0/1 1 2
select 9 0 0/0 0/1 1 2
select 17 0 0/0 0/1 1 2
select 18 0 0/0 0/1 1 2
select 19 0 0/0 0/1 1 2
tick
END
cat > "$out/exhaustion.in" <<'END'
select 7 . 0 0/0 0/1 1 2
select 9 . 0 0/0 0/1 1 2
select 17 . 0 0/0 0/1 1 2
select 18 . 0 0/0 0/1 1 2
select 19 . 0 0/0 0/1 1 2
select 20 . 0 0/0 0/1 1 2
exhaust 21 . 0 0/0 0/1 1 2
select 21 . 2
tick
END
for side in stable local; do
  export HCP_PUBLICATION=$side
  for name in expansion context exhaustion; do
    export HCP_COVER_SLOTS=7
    if [[ $name == exhaustion ]]; then export HCP_COVER_SLOTS=10; fi
    file=$out/$name-$side
    "$binary" "$workers" exchange "$mode" selective save "$file.v5" full \
      < "$out/$name.in" > "$file.log"
    grep -q '^completed tick=1 pins=3 ' "$file.log"
    case $name in
      expansion) grep -q ' payload=283 ' "$file.log" ;;
      context)
        grep -q ' payload=219 ' "$file.log"
        awk '/^state /{context=0; sources=0}
             /^point membership.*mT /{sources=NF-4}
             /^audit .*mT:context:/{context++}
             END {exit !(context==5 && sources==20)}' "$file.log" ;;
      exhaustion)
        grep -q '^capacity refused' "$file.log"
        if [[ $side == local ]]; then grep -q '^needed=475 available=464$' "$file.log"; fi
        grep -q '^request select 21 . 2$' "$file.log"
        grep -q ' payload=445 ' "$file.log" ;;
    esac
  done
done
echo "checked $mode $workers"
