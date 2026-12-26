#!/usr/bin/env bash
# Serial operator entry point for the native comparison, in a private
# directory with the dedicated public Warm fixture. Reads commands on stdin.
set -euo pipefail
umask 077
build=${1:?engine build directory}
action=${2:?seed, start, resume or recover}
: "${HCP_WARM_TEST_CONNINFO:?dedicated synthetic Warm database required}"
: "${HCP_COVER_PINS:?path to trusted fixture tickets}"
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_STUDY=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1
if [[ ${HCP_QUIET_ROSTER:-} == observe && ${HCP_AUTO_WALKS:-} == 1 ]]; then
  export HCP_COVER_SLOTS=${HCP_COVER_SLOTS:-6}
else
  export HCP_COVER_SLOTS=6
fi
export HCP_PUBLICATION=${HCP_PUBLICATION:-local}
unset HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_HOST_HEAP HCP_VERIFY_PATCH
run=("$build/snode_cost" "${WORKERS:-1}" exchange)
case "$action" in
  seed)
    : "${HCP_ROSTER_WRITER:?path to trusted writer state}"
    [[ ! -e $HCP_COVER_PINS && ! -e $HCP_ROSTER_WRITER && $HCP_COVER_PINS != "$HCP_ROSTER_WRITER" ]]
    HCP_SEED_LATE=256 exec "${run[@]}" seed ;;
  recover) exec "${run[@]}" recover ;;
  start) [[ $# == 3 ]]; args=(save "$3" full) ;;
  resume)
    [[ $# == 3 || $# == 4 ]]
    args=(restore "$3" full)
    if [[ $# == 4 ]]; then args+=("$4"); fi ;;
  *) echo 'Expected seed, recover, start PREFIX or resume SAVE [PREFIX]' >&2; exit 2 ;;
esac
if [[ $action == start || $# == 4 ]]; then
  : "${HCP_ROSTER_WRITER:?writer required to publish a new roster}"
  if [[ -e ${!#}.1.v5 ]]; then echo 'Choose a fresh output prefix' >&2; exit 2; fi
fi
if [[ ${HCP_QUIET_ROSTER:-} == observe ]]; then
  echo 'At ready use group SOURCE ID, select ID [PATH...], add ID..., related ID..., drop ID..., tick, observe, checkpoint or quit.'
else
  echo 'At ready use tick, observe, add ID..., related ID..., select 7|9 [PATH...], drop ID..., checkpoint or quit.'
fi
exec "${run[@]}" "${BACKEND:-bulk}" selective "${args[@]}"
