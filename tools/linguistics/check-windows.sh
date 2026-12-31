#!/usr/bin/env bash
# Private CPU test on the existing #658 isolated Warm publication.
set -euo pipefail
umask 077
: "${HCP_WARM_TEST_CONNINFO:?identify the isolated corrected covered-catalogue Warm database}"
build=$(realpath "${1:?Release Warm viewport Ninja build}")
prior=$(realpath "${2:?#657 replay root}")
current=$(realpath "${3:?#658 replay root}")
out=$(realpath -m "${4:?fresh private output directory}")
t=$(realpath "$(dirname "$0")")
mkdir "$out"
cd "$out"
# Use the same compiler, ABI flags and libraries as the ordinary operator.
# Like operator-common.sh this expects single-config Ninja paths without shell quoting.
(
  cd "$build"
  compile=$(ninja -t commands viewport_live_study | grep ' -c .*letter_capture.cpp$')
  read -r -a args <<< "${compile%% -MD *}"
  "${args[@]}" -Werror -c "$t/folded-windows.cpp" -o "$out/test.o"
  link=$(ninja -t commands viewport_live_study | tail -1)
  link=${link% && :}
  [[ $link == *" -o viewport/viewport_live_study "* ]]
  read -r -a libs <<< "${link#* -o viewport/viewport_live_study }"
  "${args[0]}" "$out/test.o" -o "$out/observe" "${libs[@]}"
  "${args[0]}" -O3 -ffp-contract=off -std=c++17 -Wall -Wextra -Werror \
    -I"$t/../viewport/vendor" "$t/check-folded-fit.cpp" -o "$out/verify"
)
# shellcheck disable=SC1091
source "$build/engine-env.sh"
node "$t/folded-start.mjs" "$current" "$out"
arms=(catalogue alternate reverse shuffle)
compare_arm() {
  ./observe "$1" 1000 > "$1.log" 2>&1 || { tail "$1.log" >&2; return 1; }
  ./verify "$1" > "$1.check"
}
pids=()
for arm in "${arms[@]}"; do
  compare_arm "$arm" &
  pids+=("$!")
done
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=1; done
if ((status)); then exit 1; fi
for arm in "${arms[@]}"; do
  tail -1 "$arm.log"
  cat "$arm.check"
done
node "$t/compare-windows.mjs" "$prior" "$current" "$out"
