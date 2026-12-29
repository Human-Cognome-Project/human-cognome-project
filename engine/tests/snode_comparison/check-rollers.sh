#!/usr/bin/env bash
# Supply two empty, isolated v3 stores. Never configure a retained store.
set -euo pipefail
umask 077
: "${HCP_WHOLE_TEST_CONNINFO:?empty v3 whole fixture required}"
: "${HCP_PART_TEST_CONNINFO:?empty v3 part fixture required}"
here=$(cd "$(dirname "$0")" && pwd)
repo=$(git -C "$here" rev-parse --show-toplevel)
cpu=$(realpath "${1:?comparison build}")
out=$(realpath -m "${2:?fresh private directory}")
mkdir "$out"
cd "$out"
"${CXX:-clang++-15}" -std=c++17 -O2 -Wall -Wextra -Werror \
  -I"$repo/kernels/database" -I"$repo/kernels/database/warm" \
  -I"$repo/tools/viewport/vendor" -I"$(pg_config --includedir)" \
  "$here/selection_fixture.cpp" "$cpu/libwarm_toolbox.a" "$cpu/libwarm_values.a" -lpq -o producer
cp "$here/rollers.json" whole.json
jq '(.tools[] | select(.name=="carriage").groups) -= ["inspection"] |
    (.tools[] | select(.name=="roller").groups) += ["inspection"]' whole.json > part.json
for variant in whole part; do
  if [[ $variant == whole ]]; then
    export HCP_WARM_TEST_CONNINFO="$HCP_WHOLE_TEST_CONNINFO"
  else
    export HCP_WARM_TEST_CONNINFO="$HCP_PART_TEST_CONNINFO"
  fi
  ./producer "$variant.json" "$(sha256sum "$variant.json" | cut -d' ' -f1)" > "$variant.context"
  HCP_RETAINED_WARM_CONTEXT=$(cat "$variant.context")
  export HCP_RETAINED_WARM_CONTEXT
  "$here/check-selection.sh" "$cpu" "$out/$variant" "$variant"
done
cmp whole/executable part/executable
cmp whole/line.rows part/line.rows
echo "Same CPU executable and identical control field rows"
