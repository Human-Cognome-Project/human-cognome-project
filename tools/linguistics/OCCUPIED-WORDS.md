# Bounded reads of occupied Taichi cells

[Study #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Trace and pins](occupied-words-trace.txt) · [Previous cell probes](MASK-PLACEMENT.md)

These results describe [#664 at a09ce82b](https://github.com/Human-Cognome-Project/human-cognome-project/tree/a09ce82bd267257d13eb8f341583a84ca442b83a).
The [motion and observation study](PARTICLE-WALK.md) accounts for the
remaining probes and changes those two traversals.

For the English `7` at tick 2, the native CPU operator read 2,080 mask
words across three searches. It visited 16 set bits, ran six pairwise
span tests and made zero individual occupancy queries inside those boxes.
The fit matched #663.

| Attempt for slot 4 | Centre cell | 32-bit reads, both masks | Cell probes | Set bits | Spans | Slot 0 overlap, exact / rounded |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Request | 133218 | 676 | 0 | 8 | 3 | yes / yes |
| Ray exit | 149536 | 728 | 0 | 6 | 2 | yes / no |
| Next rounding cell | 149536 | 676 | 0 | 2 | 1 | no / no |

The requested centre was empty. Slot 0 in cell 133152 blocked it and
the first retry. Both retries indexed the mover's old cell. Its bit
remained published, but it had no held span. The final fit was
(3.0962973, 1.4046969, 0.7513328).

## What the fork reads

The [LLVM struct-for loop](../../engine/taichi/taichi/codegen/llvm/codegen_llvm.cpp#L2265)
tests individual cells. The [bitmasked runtime](../../engine/taichi/taichi/runtime/llvm/runtime_module/node_bitmasked.h)
answers `is_active` with one bit from a byte. Activation and deactivation
already address 32-bit words. The [fork change](../../engine/taichi/HCP-DELTA.md)
exposes the containing word as a read-only LLVM SNode operation.

The [serial fit](../../engine/src/field/composed_kernels.cpp) reads one
published and one temporary word per intersecting 32-cell z segment.
It clips their union at both ends and clears the lowest set bit on each
iteration. Empty words need no slot lookup. The first box intersects
13 × 13 rows, two words per row and two masks, giving 676 reads.
A published slot points to its current replacement chain. An earlier
claim at a formerly empty address uses the temporary slot instead.
Only stationary or already accepted spans reach the two distance tests.

Over 276 searches the trace recorded 195,032 word loads, zero individual
occupancy queries, 2,196 set-bit visits and 961 pairs tested. The runtime
also saw 6,293,167 individual queries **outside** searches, including
observation and motion loops. This change only bounds placement and retries.

## Checks and replay

The [checker](check-mask-placement.mjs) compares actual word addresses
and values with the previous publication and temporary mask changes.
It independently replays initial and disclosure rays from their FP32
inputs. For ticks it reconstructs requests from field shares and parent
motion. An exhaustive pass over held particles checks each search box,
candidate order, exact and rounded blockers and retry. Corrupting a word,
inserting one probe or flipping an exact blocker flag each failed the check.

The ordinary and instrumented runs matched #661 across 19 frames and
68 motion visits, including positions, claims, field centres, ordered
shares and relationships. Minimum surface gap was zero. Published changes
matched every occupied-set difference (+71/−47), with +71/−71 temporary
changes. The [child-focus control](../../engine/tests/composed_primary_test.cpp)
exchanged occupants and refused overlapping and out-of-window fits without
published writes. A provisional bit at z = 31 blocked a request at z = 32.
The study keeps one fixed occurrence frame, a 64³ window and the 2×
linear scale between adjacent simple levels.

Rebuild the fork and engine together using the [CPU workflow](../../.github/workflows/native-engine-cpu.yml#L113-L148)
with Clang/LLVM 15 and a fresh Release build. Follow the [private replay
commands](MASK-PLACEMENT.md#replay) on this revision. The diagnostic step
uses the same two-thread binary with a private runtime copy.

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
```

Each run released its lease. Warm reference hashes and tuple counters
stayed unchanged. Raw logs and connection details stay local. Evidence
covers CPU simple particles only.
