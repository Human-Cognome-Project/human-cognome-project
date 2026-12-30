#!/usr/bin/env bash
# Only use the private test cluster holding the fresh clones.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
repo=$(git -C "$here" rev-parse --show-toplevel)
out=$(realpath "${1:?function_seed.py output directory}")
trial=$(cat "$out/trial")
[[ $trial =~ ^trial_[0-9a-f]{12}$ ]]
cd "$repo"
warm=kernels/database/warm
"${CXX:-clang++-15}" -std=c++17 -O2 -Wall -Wextra -Werror \
  -Ikernels/database -Iengine/tests/snode_comparison -Itools/viewport/vendor \
  -I"$(pg_config --includedir)" "$here/function_readback.cpp" \
  "$warm"/{cold_reader,shared_manager,toolbox,values}.cpp kernels/database/codec/codec.cpp \
  -lpq -o "$out/readback"
psql -Xq -v ON_ERROR_STOP=1 -d "${trial}_core" -f "$here/function-core.sql"
# SharedManager requires a dedicated Toolbox connection. No publication or
# store operation is needed for manager.read and this host-only comparison.
createdb "${trial}_warm"
"$out/readback" "$out/study.json" "$trial" "${trial}_warm"
