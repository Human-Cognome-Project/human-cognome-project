#!/usr/bin/env bash
# Run serially in a fresh private directory. The configured public store
# and psql must point to the same isolated comparison database.
set -euo pipefail
umask 077
build=${1:?build}
study=$(dirname "$0")/study.sh
# shellcheck disable=SC1091
source "$build/engine-env.sh"
export HCP_DEMAND=1 HCP_CONTINUITY=both
manager=("$build/snode_cost" 1 exchange)
leases() { psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease'; }
bundles() { psql -X -Atc 'select count(*) from warm_toolbox.bundle_revision'; }
denied() {
  local reason=$1
  shift
  if "$@" </dev/null > refused 2>&1; then exit 1; fi
  grep -q "$reason" refused
  if grep -qx ready refused; then exit 1; fi
}
cp "${HCP_COVER_PINS:?}" sources
"${manager[@]}" sources
# Fold immediately after a first disclosure. A saved zero edge must
# be present on the receiver before it can be used or discarded.
printf '%s\n' 'select 9 . 1 2' 'select 9' 'add 41' tick checkpoint quit |
  "$study" "$build" start prior > writer
grep -q '^saved 9/1 0,0,0$' writer
sha256sum prior.1.v5* hcp-template-* > previous
sha256sum "$HCP_COVER_PINS" > registered
before=$(bundles)
status=0
"${manager[@]}" interrupt || status=$?
[[ $status == 86 && $(leases) == 0 && $(bundles) == $((before+1)) ]]
sha256sum -c --status previous
sha256sum -c --status registered
# A pending file in trusted writer configuration is invisible to readers.
# Wrong expected revision, right selection. Never alter the original.
awk 'NR==1{actor=$1; print} NR==2{print $1,actor}' "$HCP_ROSTER_WRITER" > stale
HCP_ROSTER_WRITER=$PWD/stale denied 'head differs' "$study" "$build" recover
sha256sum -c --status registered
HCP_COVER_PINS=$PWD/sources denied 'not configured' "$study" "$build" resume prior.1.v5
tail -1 "$HCP_ROSTER_WRITER" > expected
[[ $(wc -w < expected) == 2 ]]
"$study" "$build" recover | grep -x recovered=1
tail -1 "$HCP_COVER_PINS" | cmp - expected
"$study" "$build" recover | grep -x recovered=0
[[ $(leases) == 0 && $(bundles) == $((before+1)) ]]
sha256sum -c --status previous

# Discard the first occurrence, reuse its ID and address for a different
# advertised root. A duplicate batch and over-capacity addition must fail.
printf '%s\n' observe 'drop 41' 'related 41' 'add 5 5' 'add 5 6' 'add 5' \
  'select 9 . 1 2' tick checkpoint quit |
  "$study" "$build" resume prior.1.v5 changed > receiver
grep -q '^saved 9/1 0,0,0$' receiver
[[ $(grep -c '^refused command' receiver) == 2 ]]
awk '/^request related 41$/{check=1}
     check && /^pose 41 / {if ($3!="41,1,0") exit 1; seed=1}
     check && /^audit 41 / {if (!/:source:1\/1@/ || /256\/256/) exit 1; share=1; check=0}
     END{if (!seed || !share) exit 1}' receiver
"$study" "$build" resume changed.1.v5 </dev/null > survivor
grep -q '^audit 41 .*:source:1/1@' survivor
grep -q '^audit 5 .*:source:256/256@' survivor
cp changed.1.v5 mismatch.v5
cp prior.1.v5.owner mismatch.v5.owner
denied 'owner capture mismatch' "$study" "$build" resume mismatch.v5
# A stale cohort key with the correct V5 digest is independently refused.
cp changed.1.v5 cohort.v5
awk 'length($1)==64 {$1="stale"} {print}' changed.1.v5.owner > cohort.v5.owner
denied 'changed organizer cohort' "$study" "$build" resume cohort.v5
[[ $(leases) == 0 ]]
echo 'checked publication interruption, refusals, zero offsets and replacement'
