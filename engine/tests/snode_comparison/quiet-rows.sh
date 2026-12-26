#!/usr/bin/env bash
# Use matching #636 saves. quiet-session starts at six lanes. Each later
# process explicitly sets the count for both study.sh and direct exchange.
set -euo pipefail
umask 077
# shellcheck source=quiet-session.sh
source "$(dirname "$0")/quiet-session.sh"
start=${8:?quiet-budget directory}/siblings-five
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS
export HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1 HCP_BRANCH_ROOT=3001

check_size() {
  grep -Fxq "frontier=1 slots=$HCP_COVER_SLOTS" "$log"
  grep -Fxq 'catalogues=3 authorized=5 starting=5 declarations='"$1" "$log"
}

# A row refusal emits a read-only observation before returning control.
reject_rows() {
  local line
  cp "$log.1.v5" "$log.prior"
  printf '%s\n' "$1" >&"$writer"
  while IFS= read -r line <&"$reader"; do
    echo "$line" >> "$log"
    case "$line" in
      "refused row budget required=$2 available=$3")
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

log=$start
resume six resume "$start.1.v5"
check_size 18
printf 'group 7 25\n' >&"$writer"
IFS= read -r line <&"$reader"
echo "$line" >> "$log"
[[ $line == 'refused command or capacity, state unchanged' ]]
send tick
finish

for batch in folded opened selection group; do
  last=35 saves=1
  case "$batch" in
    folded|opened) HCP_COVER_SLOTS=12 ;;
    selection) HCP_COVER_SLOTS=16 last=39 saves=2 ;;
    group) HCP_COVER_SLOTS=17 last=39 saves=2 ;;
  esac
  log=$start
  resume "$batch" resume "$start.1.v5" "$out/$batch"
  check_size 18
  for ((id=25; id<=last; id+=2)); do
    send "group 7 $id"
    if [[ $batch != folded && ! ( $batch == selection && $id == 39 ) ]]; then
      send "select $id . 0 0/1"
    fi
  done
  if [[ $saves == 2 ]]; then
    send checkpoint 'checkpoint saves=1'
    if [[ $batch == selection ]]; then
      reject_rows 'select 39 . 0 0/1' 520 512
      send 'drop 25'
      send 'select 39 . 0 0/1'
    else
      # Retain the matching writer for the exact-fit startup checks.
      cp "$log" "$out/exact-writer"
      reject_rows 'group 7 41' 541 520
      send 'drop 25'
      send 'group 7 41'
      send 'select 41 . 0 0/1'
    fi
  fi
  send tick
  send observe
  send checkpoint "checkpoint saves=$saves"
  finish
  resume "$batch-check" resume "$out/$batch.$saves.v5"
  send tick
  finish
done

save=$out/group.1.v5
HCP_COVER_SLOTS=16
rc=0
(launch resume "$save") </dev/null > "$out/short" 2>&1 || rc=$?
[[ $rc == 1 ]]
grep -Fxq 'frontier=1 slots=16' "$out/short"
grep -Fxq 'snode comparison: row budget required=520 available=512' "$out/short"
cmp "$save" "$out/group.prior"
test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
echo 'exit=1 checkpoint bytes unchanged leases=0' >> "$out/short"
HCP_COVER_SLOTS=17
log=$out/exact-writer
resume exact resume "$save"
check_size 66
send tick
finish
cmp "$save" "$out/group.prior"
