# Expanded V5 study across CPU and CUDA

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad5364e64851ddcd61c5295d7f81928367b4a125/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent)
· [Replay](composed-roundtrip.sh) · [Frame checks](../../../tools/viewport/tests/check-selected-symbols.mjs)
· [Local output](composed-roundtrip.txt)

**Local result, 30 December 2026.** The RTX 3060 resumed the expanded
[#655 study](../../../tools/linguistics/DECIMAL-FUNCTIONS.md), completed
a tick and saved it again. A fresh CPU process recovered the CUDA result,
advanced, refolded all three sevens and advanced again. Both handoffs
preserved every pose, exposure, field centre, mass and contribution row
before the next tick. This qualifies that operation on the tested hardware.
Performance, other GPU targets and release packaging remain open.

## What ran

Base `385c5adce5ccd0f75588129dd71fe4eafbdb2d96`. The two builds used
the same fork tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Clang and LLVM 15 Release, PostgreSQL 16 and Node 24. The matched CUDA
build used the WSL driver 617.14. The operator reported NVIDIA GeForce
RTX 3060, visible index 0, compute capability 8.6 and 12,884,377,600 bytes.

The [owner](../../src/assembly/composed_snode.cpp) checks the runtime
against the request before building the tree. The operator still checks
eligibility and coverage. Both devices use the same seven [Taichi
kernels](../../src/field/composed_kernels.cpp). The opening event carries
the host path and, on CUDA, the bound device. Each event with an observation
carries the owner's actual backend. No change to V5 or the solver was needed.

All processes used the original isolated Warm selection
`fa9159e1-615e-4412-86d2-61954a2ce834` at revision
`b2a63157-149e-47c8-8966-1e6afa98e785`. The template SHA-256 was
`902cac796e9d123e48ea8da10258db5ee7ddae0be1ac9ca1331219a126cacbec`.
Each handoff copied only the checkpoint and the shared JSON template
into a new directory. The matching Warm reference remained available.
No Cold connection or private recovery sidecar was supplied.

An initial check used the original #655 CPU save on the CUDA build
and returned its saved result to the CPU-only build. Both starting
frames matched by occurrence position, logical field centre and all rows.
The full replay then used one CUDA-enabled binary for all three legs.
A second replay relinked the same objects with prepared entry points
trapped. The prepared positive control exited 97.

| Request | Actual | Starting observation | Subsequent observations |
| --- | --- | --- | --- |
| CPU `--direct` | `native_cpu` | 2,907 folded symbols | Open English 7, French 7 and Persian ۷ in order. Save expanded at tick 4. |
| CUDA `--cuda` bulk | `native_cuda` | Saved tick 4, local tick 0 | Tick 1 changed 2,860 positions. Save expanded at tick 1. |
| CPU `--direct` | `native_cpu` | Saved tick 1, local tick 0 | Tick 1 changed 2,791 positions. Refold and tick to 2. |

Each expanded handoff had 2,910 bodies, 5,908 fields, 27,625 sources and
27,646 reads. The decimal field retained 200 votes of weight 420 and
three contextual reads in addition to the source reads. The final
folded rows matched the original 5,898 fields, 20,320 sources and 20,320
reads. Movement counts are observations. The verifier compares restored
values to the immediately preceding save, with no trajectory requirement.
It matches occurrence IDs and logical field keys independently of record
numbers. Each replay checked 27 frames, including full spans and claims
and poses of survivors during edits. The minimum gap was zero.

With `CUDA_VISIBLE_DEVICES=-1`, the same binary and original CPU save
returned exit 1 with no observation or new save. Requesting `--direct`
and `--cuda` together also exited 1 at argument validation. The reference
hashes and write counters matched the #655 final snapshot, the start of
the replay, the hidden-device check and the final snapshot. Lease insert
and delete counters advanced together from 7 to 8 for the refusal and
from 8 to 14 for the two three-process runs. No lease remained.

## Reproduce

Use the [matched CUDA build instructions](../../README.md#local-cuda-build)
through `taichi_c_api`, with separate CPU and CUDA build trees. The local
run reused the matching CUDA archive and bitcode. Set `fork_build` to
that absolute CUDA build path. Use Bash, jq, the locked viewport dependencies
and an isolated PostgreSQL cluster. Follow the [#655 replay](../../../tools/linguistics/DECIMAL-FUNCTIONS.md#replay)
through the shared publication if starting from scratch. Preserve its
`d` directory, socket environment and Warm database. Select the specific
Warm database created by that shared run if there are multiple replays.

```bash
set -euo pipefail
umask 077
gpu="$PWD/engine/build-composed-cuda"
cmake -S engine -B "$gpu" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++-15 -DENGINE_LLVM_CONFIG="$(command -v llvm-config-15)" \
  -DENGINE_TAICHI_BUILD="$fork_build" -DENGINE_TAICHI_CUDA=ON \
  -DHCP_WITH_WARM_INTEGRATION=ON -DHCP_WITH_VIEWPORT=ON
cmake --build "$gpu" -j4 --target viewport_live_study
trial=$(cat "$d/shared/trial")
[[ $trial =~ ^trial_[0-9a-f]{12}$ ]]
db=$(psql -XAt -v ON_ERROR_STOP=1 -d postgres \
  -c "SELECT datname FROM pg_database WHERE datname ~ '^${trial}_scope_[0-9]+$'")
[[ $db =~ ^${trial}_scope_[0-9]+$ ]]
export HCP_WARM_TEST_CONNINFO="dbname=$db"
bash engine/tests/snode_comparison/composed-roundtrip.sh "$gpu" "$d" "$d/roundtrip"
```

The script requires a fresh private output directory. Keep the raw captures,
contexts and credentials local. New fixture publications have their own
selection, revision and template hashes.
