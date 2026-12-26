#!/usr/bin/env bash
# One profile with matching #636 and #638 directories. Compare each
# successful reader with the last observation from its own writer.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
start=${8:?quiet-budget directory}/siblings-five
prior=${9:?quiet-rows directory}
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS HCP_COVER_ROWS
export HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1 HCP_BRANCH_ROOT=3001

check_size() {
  grep -Fxq "frontier=1 slots=$HCP_COVER_SLOTS" "$log"
  grep -Fxq "capacity rows=$capacity row_bytes=$((8*capacity)) fields=32" "$log"
}

# The operator emits the verifying observation before the refusal.
refuse() {
  local line request=$1 reason=$2
  send checkpoint 'checkpoint saves=1'
  cp "$log.1.v5" "$log.prior"
  printf '%s\n' "$request" >&"$writer"
  while IFS= read -r line <&"$reader"; do
    echo "$line" >> "$log"
    case "$line" in
      "refused $reason")
        cmp "$log.prior" "$log.1.v5"
        [[ ! -e $log.2.v5 ]]
        echo 'checkpoint bytes unchanged' >> "$log"
        return ;;
      work\ tick=*) [[ $line == "$work" ]] || return 1 ;;
      refused*|admitted*|phase\ edit*|snode\ comparison:*) return 1 ;;
    esac
  done
  return 1
}

capacity=432
log=$start
resume six resume "$start.1.v5"
check_size
send tick
finish

# Every batch shares the six-entry start. Only the last request can
# exceed the budget. Save its predecessor, verify, free 25 and retry.
for capacity in 519 520 540 541 569 570 672 670; do
  export HCP_COVER_ROWS=$capacity
  HCP_COVER_SLOTS=17
  reason=
  case "$capacity" in
    519|520) HCP_COVER_SLOTS=16 last=39 ;;
    540|541|569|570) last=41 ;;
    672) unset HCP_COVER_ROWS; HCP_COVER_SLOTS=36 last=45 ;;
    670) last=45 ;;
  esac
  case "$capacity" in
    519|540|569) reason="row budget required=$((capacity+1)) available=$capacity" ;;
    672|670) reason='field budget required=34 available=32' ;;
  esac
  name=r$capacity
  log=$start
  resume "$name" resume "$start.1.v5" "$out/$name"
  check_size
  for ((id=25; id<last; id+=2)); do
    send "group 7 $id"
    send "select $id . 0 0/1"
  done
  final="group 7 $last"
  if [[ $capacity != 540 && $capacity != 541 ]]; then
    send "$final"
    final="select $last . 0 0/1"
  fi
  saves=1
  if [[ -n $reason ]]; then
    refuse "$final" "$reason"
    send 'drop 25'
    saves=2
  fi
  send "$final"
  send tick
  send observe
  send checkpoint "checkpoint saves=$saves"
  finish
  resume "$name-check" resume "$out/$name.$saves.v5"
  check_size
  send tick
  finish
done

# The 520-row writer from #638 ran at 17 lanes before adding 41.
save=$prior/group.1.v5
cp "$save" "$out/short.prior"
HCP_COVER_SLOTS=16
export HCP_COVER_ROWS=519
rc=0
(launch resume "$save") </dev/null > "$out/short" 2>&1 || rc=$?
[[ $rc == 1 ]]
grep -Fxq 'frontier=1 slots=16' "$out/short"
grep -Fxq 'snode comparison: row budget required=520 available=519' "$out/short"
cmp "$save" "$out/short.prior"
test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
echo 'exit=1 checkpoint bytes unchanged leases=0' >> "$out/short"
capacity=520
HCP_COVER_ROWS=$capacity
log=$prior/exact-writer
resume exact resume "$save"
check_size
send tick
finish
cmp "$save" "$out/short.prior"
