#!/usr/bin/env bash
# Fresh processes with the same private Warm fixture as exchange.sh.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk or cuda}
out=${4:?new private directory}
compare=${5:?compiled frontier_trace.cpp}
mkdir "$out"
export HCP_FRONTIER=1
unset HCP_FIRST_FIT HCP_COMPARE_RANGES HCP_EDIT_HEAP HCP_WIDE_ROWS HCP_HOST_HEAP HCP_VERIFY_PATCH HCP_RESPONSE_CASE HCP_NESTED_START
{
  echo 'select 7 . 0 0/1 2'
  for ((i=0;i<16;i++)); do echo tick; done
} > "$out/weight.in"
cat > "$out/common.in" <<'END'
select 7 . 0 0/0 0/1 1 2
select 9 . 0 0/0 0/1 1 2
select 17 . 0 0/0 0/1 1 2
select 18 . 0 0/0 0/1 1 2
select 19 . 0 0/0 0/1 1 2
select 20 . 0 0/0 0/1 2
END
cat > "$out/direct.in" <<'END'
select 21 . 0/0 0/1 1
END
cat > "$out/staged.in" <<'END'
select 21 . 0/0 0/1
select 21 . 0/0 0/1 1
END
cat > "$out/reopen.in" <<'END'
select 21 . 0/0 0/1
select 21 . 0/0 0/1 1
select 21
select 21 . 0/0 0/1 1
END
run_case() {
  "$binary" "$workers" exchange "$mode" selective save "$out/$side-$name.v5" full > "$log"
  grep -q "^completed tick=$1 pins=3 " "$log"
  test ! -e "$out/$side-$name.v5"
}
weights=(1 20 21 511 512 255 256 42 43 129 40000 524287 524288 524289)
for side in stable local; do
  export HCP_PUBLICATION=$side
  for name in "${weights[@]}"; do
    log=$out/$side-$name.log
    HCP_RESPONSE_CASE=$name HCP_COVER_SLOTS=6 run_case 16 < "$out/weight.in"
    case $name in
      255) before=892; after=1062 ;;
      256) before=897; after=1067 ;;
      524287|524288|524289) before=$((name-82000)); after=$name ;;
      511|512) before=$((name-80)); after=$name ;;
      *) before=$((21*name)); after=$((25*name)) ;;
    esac
    awk -F= -v a="$before" -v b="$after" '
      /^response9=/ {if ($2 != (++n==1 ? a : b)) bad=1}
      END {exit (bad || n!=19)}' "$log"
    case $name in
      256|43|129|40000|524287|524288|524289) grep -qx 'weight_column=1728' "$log" ;;
      *) grep -qx 'weight_column=0' "$log" ;;
    esac
    if [[ $side == local && $name == 129 ]]; then
      grep -q '^placement bytes=8 .* donor_max=258$' "$log"
    fi
    if [[ $name =~ ^(20|21|42|43|129|40000)$ ]]; then
      "$compare" "$out/$side-1.log" "$log" "$name" > "$out/$side-$name.csv"
    fi
  done
  for name in direct staged reopen; do
    log=$out/$side-$name.log
    { cat "$out/common.in" "$out/$name.in"; echo tick; echo tick; } |
      HCP_NESTED_START=1 HCP_COVER_SLOTS=10 run_case 2
    case $name in
      direct) expected=12 ;;
      staged) expected=8,4 ;;
      reopen)
        expected=8,4,0,0
        for path in 0/0 0/1 1; do grep -qx "saved 21/$path 0,0,0" "$log"; done
        if [[ $side == local ]]; then grep -qx 'placement bytes=0 capacity=0 restored=3 donor_max=0' "$log"; fi ;;
    esac
    awk -v expected="$expected" '
      /^placement / && ++n>7 {bytes=bytes sep substr($2,7); sep=","}
      / payload=/ {fits=($0 ~ / payload=463 /)}
      END {exit !(fits && bytes==expected)}' "$log"
  done
done
for name in "${weights[@]}" direct staged reopen; do
  "$compare" "$out/stable-$name.log" "$out/local-$name.log" > "$out/$name.csv"
done
echo "checked $mode $workers"
