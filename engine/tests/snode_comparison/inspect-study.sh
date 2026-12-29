#!/usr/bin/env bash
set -euo pipefail
umask 077
: "${HCP_RETAINED_WARM_CONTEXT:?trusted composed publication required}"
: "${HCP_WARM_TEST_CONNINFO:?dedicated Warm database required}"
cpu=$(realpath "${1:?usage: inspect-study.sh CPU [CHECKPOINT]}")
shift
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
# shellcheck disable=SC1091
source "$cpu/engine-env.sh"
cat >&2 <<'HELP'
At ready, enter pair or pair 2 to find shared contributors.
Paste the printed watch and select lines, one per ready prompt.
Use duplicate SOURCE HOT for each folded copy with a fresh nonzero unsigned ID.
To size spare paths, set HCP_RETAINED_RESERVE=prompt before launch and list
one reference ID per desired copy when asked. Repeated IDs are allowed.
Use tick, drop ID, add ID, observe, watch off, checkpoint FILE or quit.
HELP
exec "$cpu/snode_cost" 1 exchange retained "$@"
