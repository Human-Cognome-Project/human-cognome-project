# Recycling native pointer slots at fixed chunk sizes

[Investigation #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [CPU measurements and hashes](../../tools/linguistics/primary-recycling-trace.txt) · [Earlier sizing comparison](PRIMARY-POOLS.md)

**Recommendation.** Keep the 512-entry directory floor and recycle by
the slot already selected on allocation. The compiled two-parent control
removed 2,531,650 reverse-lookup probes over 212,994 pointer releases
in each release order. The measured host pool growth was identical.
The improvement was concentrated in retirement under churn.

## Native path

[LLVM](../taichi/taichi/codegen/llvm/struct_llvm.cpp) gives each pointer
cell an eight-byte auxiliary word and a separate eight-byte data pointer.
[locked_task](../taichi/taichi/runtime/llvm/runtime_module/locked_task.h)
uses the first i32 for its mutex. [Pointer activation](../taichi/taichi/runtime/llvm/runtime_module/node_pointer.h)
stores the selected i32 slot in the other half under that lock, before
publishing the data pointer. This works for both newly reserved and reused
slots. On a successful deactivation the same lock protects reading the
slot and appending it to the existing recycled list. The pointer alone
determines presence. Slot zero is valid and a new activation overwrites
the old index.

This costs one extra i32 store on a successful allocation and one i32
load on release, with no additional bytes, locks or work on ordinary
reads. [NodeManager](../taichi/taichi/runtime/llvm/runtime_module/runtime.cpp)
still resolves an index to a data pointer on allocation and during GC.
Collection still zeroes released storage before reuse. The direct path
eliminates only the reverse search. Callers that have just a pointer,
including dynamic nodes, retain the old search. Their chunk defaults
are unchanged. Rebuild runtime bitcode and start a fresh tree. Do not
mix activation and release code from different revisions on a live tree.
A change to the mutex width would require revisiting the auxiliary layout.

## Work and bytes

Both builds used the [owner's sizing rule](../src/field/composed_kernels.cpp).
Each published or provisional pool has 2¹⁷ possible chunks. The first
three levels start at 512 elements, giving 2²⁶ slots each for 2¹²,
2¹⁷ and 2²² possible groups per scope. The leaf floor is 2,048,
giving 2²⁸ slots for 2²⁷ groups of 32 cells. Each scope retains all
2³² local addresses. The capacity is shared across parents of one
declaration. Two full leaf generations would use the entire floor.

The [allocation control](../tests/primary_allocator_test.cpp) has only
the sentinel and no fit roster. The single-focus owner uses N roster
positions excluding the sentinel. For G groups it sizes the provisional
pool for at least `max(2G, min(N,G) × (N+1))` slots, doubling until it
reaches that bound or the old 16,384 chunk limit. This accounts for
retries and final reindexing before GC. Signed list sizes, actual memory
and available pre-GC headroom still limit simultaneous populations.
The 24-row replay and five-row child stayed at the floors. For example
N=16,384 would take 4,096 per provisional leaf chunk even though the
control moved 16,384 leaves using the 2,048 floor.

The [diagnostic](../../tools/linguistics/trace-primary-runtime.sh) counts
each executed `get_chunk` inside `ptr2index` with a per-call counter.
It counts direct releases at the pointer deactivation call site. The
[checker](../../tools/linguistics/check-primary-lists.mjs) reconciles
both paths with unlinks, chunk and page requests with native reservation
queries, and the control's total with the host pool. No count depends on
the returned slot. The fallback scan can still visit up to 131,072
chunks. Direct pointer release has a worst case of zero search probes.

| CPU case | Releases | Scan probes | Scan max | Direct probes / max |
| --- | ---: | ---: | ---: | ---: |
| Dense two-parent, reverse | 212,994 | 2,531,650 | 33 | 0 / 0 |
| Dense two-parent, shuffled | 212,994 | 2,531,650 | 33 | 0 / 0 |
| Single-focus replay | 318 | 318 | 1 | 0 / 0 |
| Child focus | 136 | 136 | 1 | 0 / 0 |

The shuffled run permutes the release rows by a coprime stride and
recomputes last departures per prefix. It visits the same allocated
chunks in a different order. Each build reused **all 16,384 leaves
per tree** from the retired parent with no increase in data-list length.
The other parent's live value and claim survived. Both masks, slots,
claims and candidates matched through growth, retirement and refill,
including occupied zero versus absent zero and local addresses
`0`, `0x7fffffff`, `0x80000000` and `0xffffffff`.

| Host pool growth in bytes, both builds | Requested | Cursor including alignment | Gap |
| --- | ---: | ---: | ---: |
| First particle, two-parent control | 4,005,888 | 4,007,676 | 1,788 |
| Grown | 61,349,888 | 61,351,676 | 1,788 |
| First retirement and subsequent refill | 62,267,392 | 62,856,956 | 589,564 |
| Final release | 62,312,448 | 62,914,300 | 601,852 |
| Replay or child, final observation | 4,128,768 | 4,153,084 | 24,316 |

These are measured [HostMemoryPool](../taichi/taichi/rhi/common/host_memory_pool.cpp)
deltas from empty warm launches for the control, or from installation
for the owner. Raw reservations grew by zero over those intervals.
This is bump cursor consumption within a retained pool. Padding depends
on allocation order. The first child observation differed by 2,048
cursor bytes between runs, with the same final cursor. Setup, including
the 4 MiB traversal chunk and its 4 KiB page, precedes both origins.

The control's final requests were 61,317,120 data bytes in 168 chunks,
454,656 free, 442,368 recycled and 98,304 directory page bytes.
The two fixed scopes occupy 264,288 bytes before root alignment.
Linked children peaked at 57,348,280 bytes. In the owner, data took
3,973,120 bytes in eight chunks, free and recycled took 28,672 each
and pages took 98,304. Separate published and provisional peaks were
63,068 and 18,620 in the replay and 12,940 and 5,076 in the child.

## Untraced timing

Medians of five fresh processes per control and release order,
alternating the two builds. Times include launch and synchronization.
Input preparation, compilation, diagnostics, checks and pool queries
were outside the timed regions.

| Case | First µs | Grow ms | Retire ms | Refill ms | Final release ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Scan reverse | 171 | 22.26 | 12.41 | 5.33 | 11.39 |
| Scan shuffled | 119 | 21.45 | 17.97 | 11.49 | 19.62 |
| Direct reverse | 173 | 22.28 | 10.58 | 5.54 | 11.04 |
| Direct shuffled | 141 | 21.15 | 16.20 | 10.74 | 16.59 |

Three untraced ordinary operator runs per build took a median of
5.14 seconds with scanning and 5.02 seconds with direct recycling,
including startup, compilation and output. The spread does not
establish a whole-study speedup. Both versions matched 19 frames,
68 motion visits, 232 observation visits, 961 span tests and 184
blocked attempts, including 41 with only provisional blockers.
Ordered shares, relationships, positions and claims matched.
The 18 child frames were byte-identical. Warm snapshots matched
and all leases returned. Multiple parents were confined to the test.

## Replay

From [#672 at 71790583](https://github.com/Human-Cognome-Project/human-cognome-project/tree/717905830c29ddbc4c8e2468331ebb9bca065a14),
compare [512 baseline](https://github.com/Human-Cognome-Project/human-cognome-project/tree/f159ef4988a79569a9684d0771c23cf53e984568)
and [direct release](https://github.com/Human-Cognome-Project/human-cognome-project/tree/bc918dd28bebc7dc162732f31dd4af27f1159d4f).
The [ledger](../../tools/linguistics/primary-recycling-trace.txt)
pins both fork trees and binaries. Use separate matched Release CPU
builds with Clang and LLVM 15.0.7 and two workers. Normal Program
optimization, strict math and the #671 lookup correction apply in both.
Use the final diagnostic scripts for both builds.

```bash
set -eu
ninja -C "$fork" taichi_core_static
cmake -S engine -B "$build"
ninja -C "$build" primary_allocator_test composed_primary_test viewport_live_study
source "$build/engine-env.sh"
unset HCP_COMPOSED_TRACE_MASK
ctest --test-dir "$build" -R '^(primary_allocator_.*|composed_primary_test)$' --output-on-failure
out=$(mktemp -d)
# t points to the final tools/linguistics directory
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" "$out/audit" 1
for order in reverse shuffled; do
  args=(dense 2)
  if [[ $order = shuffled ]]; then args+=(shuffled); fi
  for trial in 1 2 3 4 5; do "$build/primary_allocator_test" "${args[@]}"; done
  TI_LIB_DIR="$out/audit" "$build/primary_allocator_test" "${args[@]}" >"$out/$order.log"
  node "$t/check-primary-lists.mjs" "$out/$order.log"
done
```

Use the [private setup and ordinary timing command](PRIMARY-POOLS.md#reproduction)
and [full-space replay and child checks](../../tools/linguistics/FULL-PRIMARY.md#replay)
with the covered seed. Capture stderr separately for the traced
`pool installed` and `pool observed` snapshots. Keep raw captures
private. This study qualifies CPU only.
