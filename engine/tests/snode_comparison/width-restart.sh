#!/usr/bin/env bash
# One trial per process. Keep exact refs, retry input and V5 private.
set -euo pipefail
umask 077
binary=${1:?snode_cost}
workers=${2:?1 or 2}
mode=${3:?bulk or cuda}
out=${4:?new private output directory}
compare=${5:?compiled frontier_trace.cpp}
mkdir "$out"
export HCP_FRONTIER=1 HCP_COVER_SLOTS=6
unset HCP_WIDE_ROWS HCP_NESTED_START HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_HOST_HEAP HCP_VERIFY_PATCH
cp "${HCP_COVER_PINS:?256 fixture}" "$out/refs"
cp "${HCP_NARROW_PINS:?255 fixture}" "$out/refs255"
export HCP_COVER_PINS="$out/refs"
run=("$binary" "$workers" exchange "$mode" selective)
cat > "$out/before" <<'END'
tick
select 7 . 0/1 2
tick
select 9 . 1 2
tick
END
echo 'add 17' > "$out/request"
cat > "$out/after" <<'END'
tick
select 9
tick
tick
drop 17
tick
END
cat "$out/before" "$out/request" > "$out/offer"
cat "$out/offer" "$out/after" > "$out/live"

boundary() {
  awk '/^state /{s=""; $2=$3=""; s=$0 ORS}
       /^(pose |point )/{s=s $0 ORS} END{printf "%s",s}' "$1"
}
check_add() {
  awk -v w="$2" '
    /^request add 17$/ {attempt++; adding=1}
    /^phase edit / {walks+=substr($4,9); if (adding && $4=="compile=1") bound++}
    /^state / && adding && / 17=fold$/ {present++}
    /^pose 17 / && adding {one++}
    /^point / && adding && $3=="mass=" w && $4=="centre=17,1,0" && $5=="17:0x" w && NF==5 {field++}
    /^audit 17 / && adding && $5=="pending=1" && $6 ~ (":source:" w "/" w "@0$") && NF==6 {share++}
    /^work / {adding=0}
    /^audit 17 .*evaluated=1 / {evaluated++}
    /^request select 9$/ {edit++}
    /^completed / && $3=="pins=4" {complete++}
    END{exit !(attempt==1 && bound==1 && walks==1 && present==1 && one==1 &&
               field==1 && share==1 && evaluated && edit && complete)}' "$1"
}

# Compare the receiver to the writer before sending the retained command.
retry() (
  export HCP_WIDE_ROWS=1
  coproc RECEIVER { exec "${run[@]}" restore "$file.v5" full; }
  pid=$RECEIVER_PID
  exec {reader}<&"${RECEIVER[0]}" {writer}>&"${RECEIVER[1]}"
  input=${RECEIVER[1]}
  exec {input}>&-
  while IFS= read -r line <&"$reader"; do
    echo "$line"
    if [[ $line == ready ]]; then break; fi
  done > "$file.retry"
  grep -qx 'ready' "$file.retry"
  grep -qx 'recipe_wide=0 configured_wide=1' "$file.retry"
  grep -qx 'V5 saved_tick=3 local_tick=0 rows=8' "$file.retry"
  grep -qx 'work tick=0 evaluated=0 pending=8 dirty=9 saved=0' "$file.retry"
  diff -u <(boundary "$file.fail") <(boundary "$file.retry")
  cat "$out/request" "$out/after" >&"$writer"
  exec {writer}>&-
  cat <&"$reader" >> "$file.retry"
  wait "$pid"
)

for side in stable local; do
  export HCP_PUBLICATION=$side
  file=$out/$side
  HCP_WARM_TEST_CONNINFO="${HCP_NARROW_CONNINFO:?255 store}" HCP_COVER_PINS="$out/refs255" \
    "${run[@]}" save "$file.narrow.v5" full < "$out/live" > "$file.narrow"
  HCP_WIDE_ROWS=1 "${run[@]}" save "$file.wide.v5" full < "$out/live" > "$file.wide"
  grep -qx 'recipe_wide=0 configured_wide=0' "$file.narrow"
  grep -qx 'recipe_wide=0 configured_wide=1' "$file.wide"
  check_add "$file.narrow" 255
  check_add "$file.wide" 256

  rc=0
  "${run[@]}" save "$file.v5" full < "$out/offer" > "$file.fail" || rc=$?
  test "$rc" = 75
  grep -qx 'width request contribution=256 bits=8 pins=3 tick=3' "$file.fail"
  grep -q '^completed tick=3 pins=3 ' "$file.fail"
  test -s "$file.v5"
  sha256sum "$file.v5" "$out/refs" "$out/request" > "$file.digest"
  # A read-only control confirms that the checkpoint alone stays narrow.
  "${run[@]}" restore "$file.v5" full < /dev/null > "$file.check"
  grep -qx 'recipe_wide=0 configured_wide=0' "$file.check"
  diff -u <(boundary "$file.fail") <(boundary "$file.check")
  sha256sum --check --status "$file.digest"
  retry
  sha256sum --check --status "$file.digest"
  check_add "$file.retry" 256
  "$compare" "$file.wide" "$file.retry" retry > "$file.csv"

  # Isolate ordinary V5 history loss from the failed width admission.
  HCP_WIDE_ROWS=1 "${run[@]}" save "$file.reset.v5" full < "$out/before" > "$file.before"
  diff -u <(boundary "$file.before") <(boundary "$file.fail")
  cat "$out/request" "$out/after" |
    HCP_WIDE_ROWS=1 "${run[@]}" restore "$file.reset.v5" full > "$file.reset"
  check_add "$file.reset" 256
  "$compare" "$file.reset" "$file.retry" > "$file.reset.csv"
done
echo "checked $mode $workers"
