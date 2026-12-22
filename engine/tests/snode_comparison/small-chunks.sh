#!/usr/bin/env bash
# Build test-only bitcode in a fresh output directory. Run from the repo root.
set -euo pipefail
out=${1:?supply a new output directory}
stock=${2:?supply a geometry build taichi-runtime directory}
root=$PWD/engine/taichi
src=$root/taichi/runtime/llvm/runtime_module
mkdir "$out"
# One page of traversal records, 1024 cells per allocator chunk.
sed -e 's/sizeof(Element), 1024 \* 64/sizeof(Element), 64/' \
    -e 's/runtime, node_size, 1024 \* 16/runtime, node_size, 1024/' \
    "$src/runtime.cpp" >"$out/runtime.cpp"
grep -Fq 'runtime, sizeof(Element), 64);' "$out/runtime.cpp"
grep -Fq 'runtime, node_size, 1024);' "$out/runtime.cpp"
for arch in x64 cuda; do
  if [[ -f "$stock/runtime_$arch.bc" ]]; then
    clang++-15 -c "$out/runtime.cpp" -o "$out/runtime_$arch.bc" \
      -fno-exceptions -emit-llvm -std=c++17 -D"ARCH_$arch" -I "$root" -I "$src"
  fi
done
if [[ -f "$stock/slim_libdevice.10.bc" ]]; then
  cp "$stock/slim_libdevice.10.bc" "$out/"
fi
