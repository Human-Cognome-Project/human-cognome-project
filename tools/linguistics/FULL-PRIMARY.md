# Full 32-bit primary space for simple particles

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) · [64³ comparison](GROUP-PLACEMENT.md) · [Trace and source pins](full-primary-trace.txt)

The existing opt-in [native owner](../../engine/src/assembly/composed_snode.cpp)
can address all 2³² cells in one focused occurrence on the CPU fork.
The price for this small replay is **66.875 MiB of pointer data chunks**
and **10,396 search word reads**. The 64³ trial used 9,504,832 bytes
for its two fixed mask trees and 6,153 search reads.

## Layout and lifetime

The [kernel](../../engine/src/field/composed_kernels.cpp) takes the selected
occurrence's position and units. Each local index is floor of displacement
in units divided by pitch, plus half the axis extent. The pitch is uniform
and the simple levels retain their 2× linear step. The 11/11/10 split
gives x and y twice the extent of z. Finer detail would need a nested
scope. This experiment keeps the focus fixed.

Pack `((x * 2048) + y) * 1024 + z` as unsigned bits. Taichi receives
two nonnegative indices, the 22-bit row and 10-bit z. The slot index
and samples carry presence independently of raw i32 words. The observer
widens unsigned values before using −1 for missing motion. Adding one
to a 32-bit cell would conflate the last address with absence.

| Prefix bits | Coordinates resolved | Cells covered by one bit |
| ---: | --- | ---: |
| 12 | x and upper y half | 1,048,576 |
| 17 | x and y group | 32,768 |
| 22 | x and y | 1,024 |
| 27 | x, y and z group | 32 |
| 32 | x, y and z | 1 |

Each of the two native trees starts with a 4,096-bit mask. Each set
non-leaf bit owns a one-entry pointer to the next 32-way bitmasked
container. Missing pointers supply the fork's zero ambient node for
direct probes. First arrival opens the missing path. Last departure
unlinks it for recycling. New published bits precede removals so an
occupied prefix survives a change of occupants. A box search clips
the two trees separately and visits their union in ascending address
order. Motion and observation only descend through published bits.

The two focused kernels that change pointers use the engine's existing
local optimization mode. Changing just fit back to program optimization
gave a false initial cell collision. Changing just publication back failed
the first child-focus assertion. A lookup before activation can return
an ambient node, so reusing such a lookup across activation is suspect.
These controls isolate the kernel settings. They do not identify the
compiler pass responsible. No fork change was needed.

## Allocation and work

Each fixed top occupies 4,096 × 16 + 512 = 66,048 bytes including its
pointer table. Each allocated directory is 520 bytes with alignment.
A 32-cell leaf takes 1,028 published or 132 provisional bytes including
the mask. The highest simultaneously linked child storage **per tree**
was 63,068 and 18,620 bytes respectively. These are separate peaks.

The [fork allocator](../../engine/taichi/taichi/runtime/llvm/runtime_module/runtime.cpp)
obtains storage in chunks of 16,384 containers. The runtime recorded six
8,519,680-byte directory chunks and one leaf chunk per tree, 16,842,752
and 2,162,688 bytes. They remain available for reuse after unlinking.
The trace also saw sixteen 64 KiB free/recycle chunks and one 4 MiB
root list. Counts exclude directory pages, ambient nodes, other banks,
JIT and process overhead. A dense 32+4 bytes per possible cell alone
would take 144 GiB.

| Word loads | #668 | Full space |
| --- | ---: | ---: |
| Placement and retries | 6,153 | 10,396 |
| Published maintenance | 211 | 332 |
| Provisional maintenance | 282 | 510 |
| Five motion passes | 140 | 838 |
| Nineteen observations | 517 | 3,157 |

Full walks read 128 top words per pass and one word per linked
container. The [child control](../../engine/tests/composed_primary_test.cpp)
went from two to three populated z branches and back to two with three
particles. Same-cell motion, exchange and refusals changed no published
bits. The two corner pairs round-tripped 0, 0x7fffffff, 0x80000000 and
0xffffffff. The last also survived as the previous address after motion.

The replay matched #668 for positions, claims, centres, ordered shares
and relationships. Of 184 blocked attempts, 41 had only provisional
branch blockers and 19 of those retries changed branches. During expansion
at tick 4 slot 20 held 2142249466 provisionally. Slot 21 retried from
that address to 2142251514. The full-span tests and ordering matched
the independent ray replay. Warm reference snapshots stayed equal and
each run returned its lease. Live data stayed in Hot.

## Replay

Use the [private replay setup and commands](MASK-PLACEMENT.md#replay)
with the covered seed, viewport Node dependencies, LLVM 15 Release CPU
build and two threads. Use the #668 ordinary capture for the baseline
comparison. In the private run directory after the ordinary pass, run

```bash
bash "$t/trace-primary-runtime.sh" "$TI_LIB_DIR/runtime_x64.bc" audit 1
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/$binary" "${args[@]}" > runtime.log
node "$t/check-primary.mjs" "$a/covered/study.json" runtime.log
node "$t/check-primary-cells.mjs" "$baseline/live.jsonl"
HCP_COMPOSED_TRACE_MASK=1 TI_LIB_DIR="$PWD/audit" "$build/composed_primary_test" > control.log
node "$t/check-mask-placement.mjs" control.log
```

Here `baseline` points to the private #668 directory. The checker pairs
logical prefixes with actual LLVM calls by SNode id and local index.
It rejects redundant pointer activations, unexpected word loads, changed
span order and provisional leakage. Keep raw captures local. Scope is
CPU simple particles only. The unfocused profile, saves, focus switching
and complex objects are outside this experiment.
