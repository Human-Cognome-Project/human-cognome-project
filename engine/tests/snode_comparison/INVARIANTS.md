# Phase 4 · Fixed response totals and persistent field mass

See [occurrence-local moments](MOMENTS.md) for the next publication experiment.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7960271954) ·
[#605 control](COMPILED.md) · [Driver at #606](https://github.com/Human-Cognome-Project/human-cognome-project/blob/a9b8bf06f5bf9563ca01b9ad0116a7911b88f505/engine/tests/snode_comparison/composition.inc) ·
[Emitted operations](invariant-ir.csv) · [Mixed trace](invariant-mix.txt) ·
[Builds](invariant-builds.csv) · [Live edits](invariant-stages.csv) ·
[Serial pairs](invariant-paired.csv)

**The full large tick still evaluates 4,431,167 responses and reads
3,254,983 contributing XYZ vectors. It now performs zero response
weight additions and zero field mass atomics.** Those are logical
operation counts for this composition. Wall time also includes the
dynamic numerators, carry, means, shared moments, publication and
launches. The experiment uses the same fully exposed Warm profile and
runtime input protocol as #605.

## What the walk actually divides by

`Plan::schedule` sums the ordered shares for each exposed position
after composition supplies all inherited and additional responses.
The grouping key includes the exact total. Each group receives one
FP32 literal in generated code. The numerator still reads each exact
unsigned share directly from its original leaf. The parent displacement
and completed target still use the [compiled traversal order](COMPILED.md#what-is-resolved-when).

| Use of E | Root divisor | Child divisors in ordinal order | Explanation |
|---|---:|---|---|
| Standalone | 32 | 6, 12, 6, 4 | Definition 8, four ordinal shares totalling 8, self 8, contextual F 8 |
| Four times under 17 children | 40 | 8, 12, 8, 4 | Parent response adds 8. Each A gains a G response of weight 2 |
| Nine times under 65 children | 40 | 6, 12, 6, 4 | Parent response adds 8 |
| Parents consisting solely of 9, 65 or 513 E | 40 | 6, 12, 6, 4 | Each occurrence keeps its own position and carry |

The contextual F term affects the divisor. Only its actual contributors
credit the field. Audited advances write the literal's FP32 bits once per
body of the sampled copy, alongside [#605's physical read tokens](linked-trace.txt)
and [source shares](compiled-sources.txt). The detached observer sums
the expanded sequence independently, checks those bits and recomputes
every live body's motion, carry, mean and history from observed poses.

The driver accepts whole positive shares bounded by the signed 64-bit
tool mass. With fewer than 2²⁷ edges per recipe and 2²⁶ live copies,
even their product times a maximal share is below 2¹¹⁶. Host sums and
batch multiplication use unsigned 128-bit arithmetic. One definition's
credit to a field is checked against its root mass before narrowing
to a 64-bit share. The walk divisor and each published packet mass
convert from the exact total to FP32 once. Above FP32's consecutive
integer range that can differ from summing individually rounded
weights. The oracle uses the same exact-total convention. Diagnostic
visits and write counts must remain exactly representable in the
snapshot, as in the [bounded controls](COMPOSITION.md#live-identity-and-exhaustion).

### Evidence from generated Taichi IR

The [site counts](invariant-ir.csv) cover the seven walks in `mix`
before backend optimization. In pin 6 the 34 accumulator updates and
24 field-mass atomic sites disappeared. All 72 moment atomic sites
remain, plus 24 hit-counter sites guarded by audit mode. The eight
body groups now use literal divisors for all 24 motion divisions.
Loop trips and live copies account for the much larger logical counts.
These are not device instruction measurements.

Selected lines from the standalone E walk show the change. Statement
numbers are local to the dump. The old IR updated the same accumulator
at each emitted response site and deposited a mass into S32.

```text
$12266 = local load [$12236]
$12267 = add $12266 $12248
$12268 : local store [$12236 <- $12267]
$12593 = local load [$12236]
$12594 = div $12592 $12593
<f32> $12693 = global ptr [S32place<f32>], index [$12670] activate=true
$12694 = atomic add($12693, $12669)
```

The new root shares one constant across XYZ.

```text
<f32> $12318 = const 32
$12674 = div $12673 $12318
$12696 = div $12695 $12318
$12718 = div $12717 $12318
```

The only mass store is in the edit helper. Finish reads S33 for
normalization, clears the three moments and resets the visit counter.
It no longer clears or publishes mass. S32 now counts publications.

```text
<f32> $288 = global ptr [S33place<f32>], index [$285] activate=true
$289 : global store [$288 <- $287]
```

## Field history across edits

At definition installation the host combines only source rows into a
per-copy credit for each participating field. Warm's parcel rules give
single credit along overlapping paths. After a successful claim the
owner adds credit times copy count. A valid retirement subtracts the
departing definition's credit. A replacement can change a share,
remove it or introduce it. The test uses immutable pins, so it expresses
a change of share through replacement. No scan of the population
enters this update.

The owner remembers each touched field's pre-edit total, coalesces
changes and uploads only fields whose exact total changed. The existing
edit helper publishes one packed 64-bit word per such field (packet
index and FP32 mass bits) and increments that field's native write
counter once. The host keeps the exact totals across edits. Rejected
claims leave the ledger, IDs and native snapshots intact.

| Mixed stage | F mass / writes | G mass / writes | D mass / writes | Fields written |
|---|---:|---:|---:|---:|
| Initial population | 10 / 1 | 8 / 1 | 5 / 1 | 6 |
| Add two E | 26 / 2 | 16 / 2 | 5 / 1 | 9 |
| Add four 17-child objects | 242 / 3 | 248 / 3 | 5 / 1 | 11 |
| Add 120 65-child objects | 20,282 / 4 | 13,568 / 4 | 5 / 1 | 11 |
| Fill free lanes with A | 22,064 / 5 | 13,568 / 4 | 5 / 1 | 2 |
| E → B | 22,059 / 6 | 13,567 / 5 | 5 / 1 | 8 |
| B → E | 22,064 / 7 | 13,568 / 6 | 5 / 1 | 8 |
| Last D exits | 22,064 / 7 | 13,568 / 6 | 0 / 2 | 1 |
| D returns | 22,064 / 7 | 13,568 / 6 | 5 / 3 | 1 |

In the [mixed trace](invariant-mix.txt), changes give field/old/new.
F, G and D use indices 1, 3 and 5. B's own definition credit is
unchanged across E → B because E already contains one B. The last D
leaves a zero centre on every axis. Its replacement has a fresh ID.

On CPU 1 at full occupancy, F's X moved from 0.00914678 through
0.00737419 to 0.00497333 with mass 22,064 and five cumulative writes
throughout. Independent full sums over observed copies checked host
totals, native mass, visits and weighted XYZ at initialization and
after both moving advances. Every field's write count and mass also
survived the next 15 timed ticks unchanged. The timed window permits
only occupied walks and finish, one synchronization per tick, no
transfers and no compilation or new registrations.


## Repetition and irregular layouts

`Walk::offset` tries an affine sequence first. The first change of
stride suggests a block of length p. For at least two blocks the
generator verifies the following expression against the entire input,
including any partial final block.

```text
x(n) = x(0) + block_shift × floor(n / p) + inner_stride × (n % p)
```

A zero coefficient eliminates that term. For the two A positions in
repeated E, this gives `1 + floor(n / 2)` for the parent and
`7 + 2 × (n % 2)` for the local response row. These follow from the
offsets supplied at runtime. An additional eleven-copy [A, A, A, C]
control exercised a three-position cycle. Sequences outside this
family retain #605's piecewise arithmetic. No tree dispatch or
per-occurrence address table is introduced.

| Parent | #605 extra pieces | Current regular formulas | Current extra pieces | Audit formulas / extra pieces |
|---|---:|---:|---:|---:|
| 9 E | 16 | 2 | 0 | 0 / 0 |
| 65 E | 128 | 2 | 0 | 0 / 0 |
| 513 E | 1,024 | 2 | 0 | 0 / 0 |
| 11 triple-A children | — | 3 | 0 | 2 / 0 |
| Mixed 17 | 29 | 1 | 16 | 0 / 10 |
| Mixed 65 | 78 | 4 | 10 | 0 / 48 |
| Deep | 85 | 7 | 46 | 0 / 26 |

#605 counted extra selections including audit addresses. The new
generator separates logical trace bases under the sample guard.
Regular formulas count non-affine blocks. These are generator counts.
The 513 case has 2,566 positions and 11,801 responses. Its five
groups, 21 motion sites and 14 contributor sites match the 9 and 65
cases. It still evaluates all 8,209 warranted contributions per copy.

## Storage, live additions and refusal

* The mixed seven trees still take 3,232 bytes. Their original field,
  role and 64-bit share rows are unchanged. No occurrence stores a
  divisor. On this ABI the owner adds 39 (field, credit) pairs at
  16 bytes each and 13 exact totals at 16 bytes each, or 832 logical
  host bytes. This excludes container overhead, spare capacity, the
  transient map of touched fields and the [existing detached reference](COMPILED.md#retained-storage-and-live-limits).
* A native field uses 36 bytes of values and visit counters plus four
  bytes of write diagnostics in the former mass accumulator slot.
  The large arena is still 73,978,880 bytes. Edit staging holds
  max(5 × lane capacity, field capacity) 64-bit words. The snapshot
  reserves one additional float per field, and trace mode adds one
  64-bit slot per exposed position of the sampled copy. Neither trace
  storage nor host checks supply motion inputs.
* In `mix`, the seven serialized walk sizes total 697,979 / 699,298 /
  1,435,524 bytes on CPU 1 / CPU 2 / RTX 3060. #605 measured 697,233 /
  698,554 / 1,403,312. This includes metadata and audit branches and
  is separate from resident tree memory.
* The 36-ID arena and five IDs per definition still admit 197
  definitions by default. At 8,192 IDs and 256 trees, all 200 joined
  the running study. The first four handles had 3,548 launches each
  at pin 199 and the newest had 20. During D's absence its handle
  remained at 3,602 while A reached 3,620. On return D reached 3,620
  and A reached 3,638. There were still 204 compiler calls and
  registrations, including four shared helpers, and 201 trees.
* The 66-ID and six-tree controls separately refused pins 6 and 5.
  The default refused pin 197. Each continued with the preceding
  roster. The body-budget and full-lane refusals checked native
  snapshots before the next accepted edits. The existing Program,
  root, code and stale-ticket assertions remain active.


## Matched costs

The primary matrix overlapped local checks. For timing, the
[serial runs](invariant-paired.csv) followed those checks. Each
backend ran #605 then this experiment on identical inputs. Each
tick value is the median of three five-tick means including one
synchronization per tick. Both versions launch one traversal per
occupied definition and a finish. Values below are local milliseconds.

The full large workload holds 10,240 occurrences and 1,000,180 bodies.
Build includes IR generation and compilation. Install includes
registration, transfers and verification. These two costs are paid
once for each of seven definitions. Sums exclude the four helpers,
Warm binding, routing and measurement of serialized size.

| Backend | Build, #605 → current | Install, #605 → current | Full tick, #605 → current |
|---|---:|---:|---:|
| CPU 1 | 10079 → 9643 | 325 → 316 | 76.49 → 61.21 |
| CPU 2 | 10056 → 9675 | 325 → 313 | 125.78 → 82.23 |
| RTX 3060 | 9940 → 10313 | 772 → 773 | 11.88 → 9.36 |

Each edit updates the ledger in `edit_ms`. The extra `mass_ms` covers
coalescing, publication and synchronization. At the 9,800-copy edit
only 11 packet totals changed, costing one additional launch and
88 bytes uploaded. Compaction and the initializing moment pass
remain separate. That pass still visits all contributors to publish
the post-edit centres. The following measurements are for that edit,
before the final fill.

| Backend | Edit, #605 → current | Mass publication | Compact | Initialize |
|---|---:|---:|---:|---:|
| CPU 1 | 7.560 → 7.628 | 0.071 | 0.096 | 66.45 |
| CPU 2 | 6.060 → 6.546 | 0.077 | 0.223 | 60.21 |
| RTX 3060 | 25.227 → 20.318 | 0.231 | 0.335 | 56.63 |

The repeated inputs use different copy counts. Compare the two
versions of each row at the same population. Nine E uses enter
first in four copies, followed by 120 copies of the 65-E parent.
The 513-E parent enters separately in 16 copies. It has fewer
independent workers for a similar total amount of arithmetic.
All three are timed immediately after admission.

| E uses | Bodies live | CPU 1, #605 → current | CPU 2, #605 → current | RTX 3060, #605 → current |
|---:|---:|---:|---:|---:|
| 9 | 201 | 0.239 → 0.230 | 0.256 → 0.186 | 0.377 → 0.311 |
| 65 | 39,321 | 3.574 → 2.592 | 3.610 → 2.515 | 2.874 → 2.635 |
| 513 | 41,073 | 7.281 → 2.686 | 7.172 → 2.553 | 15.112 → 12.100 |

For 513 E, building that parent alone fell from 3,569 to 1,641 ms
on CPU 1 and from 3,544 to 1,739 ms on CUDA. Its serialized walk
shrank from 198,890 to 129,570 bytes on CPU 1 and from 423,032 to
287,997 bytes on CUDA. The mixed large case instead saw a 373 ms
increase in total CUDA build time. Two CPU workers were still slower
than one on that full tick. These timings cover one serial pair per
input and backend with all three changes together. They do not
isolate each change's effect or establish a throughput guarantee.


## Reproduce

Start with this comparison source over #605
`c75794d919f888de47e1c56d0be2ebbcc5d44b7d`. Use the [separate geometry
builds](VISITS.md#reproduce) at #586
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Release, Clang/LLVM 15,
FP contraction off, absolute build paths and the CUDA driver on the
library path. See [record format](COMPOSITION.md#reproduce).

```bash
set -e
cmake --build "$GEOMETRY_BUILD" --target snode_cost
cmake --build "$GPU_BUILD" --target snode_cost
out=$(mktemp -d)
supply_compositions() {
  echo '2 0 4 0 1 0 2'
  echo '4 1 17 4 1 2 4 0 1 2 4 1 0 2 0 2 0 1 0 4'
  printf '%s -1 65' "$1"
  for ((j=0;j<65;j++)); do printf ' %d' "$((j%8 == 0 ? 4 : j%3))"; done
  printf '\n'
}
supply_compositions 120 > "$out/mix"
supply_compositions 9800 > "$out/large"
supply_compositions 2 > "$out/ids"
for ((j=0;j<20;j++)); do
  printf '1 -1 1 0\n1 -1 2 1 2\n1 -1 3 2 0 1\n' >> "$out/ids"
done
head -2 "$out/mix" > "$out/deep"
echo '3 -1 5 5 4 1 5 0' >> "$out/deep"
cp "$out/ids" "$out/long"
for ((j=0;j<133;j++)); do echo '1 -1 1 0' >> "$out/long"; done
head -1 "$out/mix" > "$out/repeat"
for spec in '4 -1 9' '120 -1 65'; do
  printf '%s' "$spec"
  for ((j=0;j<${spec##* };j++)); do printf ' 4'; done
  printf '\n'
done >> "$out/repeat"
head -1 "$out/mix" > "$out/extended"
{
  printf '16 -1 513'
  for ((j=0;j<513;j++)); do printf ' 4'; done
  printf '\n'
} >> "$out/extended"
printf '2 0 4 0 0 0 2\n4 -1 11 4 4 4 4 4 4 4 4 4 4 4\n' > "$out/triple"
for config in cpu1 cpu2 cuda2; do
  backend=${config%?}
  workers=${config: -1}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    run_comparison() { "$dir/snode_cost" "$workers" traversal "$backend" "$@"; }
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=256 \
      run_comparison compose 256 2048 256 < "$out/long" > "$out/$config-high.txt"
    run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-mix.txt"
    run_comparison compose 10240 1024000 128 < "$out/large" > "$out/$config-large.txt"
    run_comparison compose 1024 65536 128 < "$out/repeat" > "$out/$config-repeat.txt"
    run_comparison compose 128 4096 128 < "$out/deep" > "$out/$config-deep.txt"
    TI_LLVM_SNODE_CAPACITY=66 TI_LLVM_SNODE_TREE_CAPACITY=32 \
      run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-limited.txt"
    TI_LLVM_SNODE_CAPACITY=8192 TI_LLVM_SNODE_TREE_CAPACITY=6 \
      run_comparison compose 1024 65536 128 < "$out/mix" > "$out/$config-trees.txt"
    run_comparison compose 256 2048 256 < "$out/long" > "$out/$config-ids.txt"
    run_comparison compose 128 65536 128 < "$out/extended" > "$out/$config-extended.txt"
    run_comparison compose 128 4096 128 < "$out/triple" > "$out/$config-triple.txt"
    run_comparison pool
    if [[ $backend == cuda ]]; then "$dir/snode_cost" 2 reuse-cuda; fi
  )
  grep -E '^(trace|use|extra) ' "$out/$config-mix.txt" > "$out/trace"
  grep '^loads ' "$out/$config-mix.txt" > "$out/loads"
  grep -E '^(mass |divisors )' "$out/$config-mix.txt" > "$out/changes"
  cmp engine/tests/snode_comparison/invariant-mix.txt "$out/changes"
  cmp engine/tests/snode_comparison/linked-trace.txt "$out/trace"
  cmp engine/tests/snode_comparison/compiled-sources.txt "$out/loads"
done
```

For the serial pairs build #605 separately with the same settings.
Run large, repeat and extended with the commands above, using #605
then this version for each input before starting the next pair.
Compare the `trace`, `use`, `extra` and `loads` lines in logical order.
All nine inputs shared with #605 matched byte for byte, including the
513 E control. The triple-A control and all other inputs matched
across the three current configurations, including the divisor and
mass-change lines.

For the IR observation only, in a detached copy of each version
replace the single return in `Writer::build` with the following lines.
Rebuild and run the one-worker mix in separate empty directories.

```cpp
    auto ir=extract_ir();
    std::string text;
    irpass::print(ir.get(),&text);
    std::ofstream(name+".tir")<<text;
    return Code(runtime,name,std::move(ir),params,engine::MathMode::Strict);
```

In `compose_walk_<pin>.tir` follow the FP32 motion division's second
operand to the local accumulator or literal. Count only the updates of
that accumulator. Exclude local-mean divisions and integer address
arithmetic. Follow the destination pointer of each atomic add to the
moment leaves S29–31, old mass accumulator S32 or diagnostic counter
S35. Inspect `compose_edit.tir` and `compose_finish.tir` for S33 stores
and loads. The extra IR output was disabled for all performance runs.

All 30 primary runs passed, with 1,344 builds and 1,404 stages.
The CSVs preserve 45 selected builds, 108 selected stages and the
separate serial pairs. In the stage CSV, initial and last handles
include cumulative launch counts. All handles were checked in
process. The pool controls and 65 paired CUDA frames per mode passed. Taichi offline cache lock warnings occurred.
The primary matrix and retained CSVs use driver print precision.
Native checks precede printing. This Linux test uses the compiler's unsigned 128-bit integer extension.
The [same bounds](COMPOSITION.md#live-identity-and-exhaustion)
apply to the synthetic profile. No production or restart policy changes.
