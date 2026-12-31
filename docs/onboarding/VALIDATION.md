# Validation and evidence

The [standalone route](FIRST-RUN.md#optional-check-logical-assembly-without-the-native-runtime) checks logical behavior. The hosted native workflow separately exercises CPU profiles, admission, tick and observation. Match the tested path to the claim in your review.

Read when building, testing or reviewing a contribution. [Choose another path](README.md).

## Choosing a backend for PoC tests

The coding agent may use either Taichi CPU IR or CUDA IR for routine PoC
tests, whichever is more efficient for the workload and available hardware.
One backend is sufficient. Record the backend that actually ran. Use the
same study definitions and judge the same relationships, contributions
and full spans on either backend. Report speed separately.

A test of a particular device or a transfer between backends still needs
evidence from the devices involved. The [#656 restart study](https://github.com/Human-Cognome-Project/human-cognome-project/pull/656)
illustrates that separate question.

## Build, recovery and evidence discipline

The native CPU baseline uses Ubuntu 24.04, LLVM/Clang 15, CMake and Ninja;
the checked-in [workflow](../../.github/workflows/native-engine-cpu.yml) records
dependency packages, configuration and the full acceptance matrix. Build the
repository's fork first, then its matching HCP wrapper. A pip/system Taichi is
not interchangeable. Keep exact submodule commits; use the documented Eigen
mirror fallback if needed. Do not copy build caches, headers, libraries or runtime
bitcode from an unknown previous environment.

Start with the one-test smoke check in First run. Enable PostgreSQL/viewport
clients only when needed. A native smoke run requires neither a GPU nor database
credentials. If source-only work is possible but compilation is blocked, record
the exact missing dependency or resource and preserve the completed work.
Do not report missing/skipped tests as passes.

For changed behavior, run focused tests followed by the owning plan's required
matrix. Check existing jobs before triggering CI; do not duplicate a running
suite or rerun an accepted baseline merely because the environment changed.
Record source SHA, actual backend, toolchain/configuration, commands, results,
compiler artifacts where required, and unchanged-state/retry witnesses. Separate
local contributor evidence, personally executed checks and hosted CI.

CPU success or CUDA-enabled compilation is not GPU execution. #196 has bounded
local GTX 1070 evidence; full integrated GPU qualification remains open. The
CUDA f32-to-f64 `0x1p-149` promotion failure is still a separate task. Keep the
C3 CUDA qualification guard and supported-backend limits explicit.

## Local evidence and provisional continuation — 2026-11-02

Patrick confirmed that contributions from the app on his local machine will
include local CI evidence for provisional maintainer acceptance and continued
work. Review the source and evidence appropriate to the changed scope; do not
hold otherwise accepted follow-on work solely for hosted CI latency.

Record the tested commit, actual backend, configuration, commands, results,
retained evidence and the profiles not run. A focused local pass supports only
its tested scope. Distinguish contributor-reported results from raw evidence
personally inspected, and local execution from hosted execution. Machine-local
hashes identify evidence but do not make the raw bundle remotely available.

Hosted CI remains authoritative for the checks it can perform. Provisional
acceptance is permission to continue the reviewed scope, not a claim that
pending hosted checks passed or that untested behavior is qualified. Reconcile
later hosted findings before final acceptance/merge; do not duplicate a running
suite merely to permit local progress. Keep dependent work in reviewable
commits or stacked PRs, with its provisional dependencies explicit. GPU behavior
requires actual local hardware evidence and is not inferred from hosted CPU CI.

