# Combined response weight and first disclosure

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8006842518)
· [Parent study](LOCAL.md) · [Cases](placement.sh)
· [Edits](placement-edits.csv) · [Scale](placement-scale.csv)
· [Geometry](placement-geometry.csv) · [Ticks](placement-ticks.csv)
· [Restart](placement-replay.csv)

**Opening mQ took folded 9 from 432 to 512. Direct disclosure,
staged disclosure and reopening all reached 463 live rows out of 464.**
The temporary credits traveled in the edit. Reopening used three
saved zero offsets and no credits. These are native C++ comparison
results only. Production and V5 are unchanged. Phase 5 remains held.

## Where the ninth bit ran out

I replayed [#618](https://github.com/Human-Cognome-Project/human-cognome-project/pull/618)
at `22802c9f9cf3a2e65c6fcbcf6d32cba9727a023a` with the detached
fixture and response logging added to the driver, CPU bulk, one worker.
For each independent six-slot run, select `7 . 0 0/1 2`, observe,
and advance 16 times. The two replacement vectors apply to addresses
3000–3006 in order. Uniform factors apply to the original recipe.
[The driver](cover_study.inc) updates contributions and present stored
masses from their targets, validates Warm and suppresses checkpoint
writes for these variants.

| Masses or factor | Folded 9 before → after | Parent local |
| --- | --- | --- |
| Original | 21 → 25 | Passed |
| 123 43 40 19 24 83 59 | 431 → 511 | Installed and advanced, failed final diagnostic comparison |
| 123 43 40 20 23 83 60 | 432 → 512 | Refused at response header |
| ×20 | 420 → 500 | Passed |
| ×21 | 441 → 525 | Refused at response header |

Parent stable passed all five at 93 rows including one donor. At 511,
the old local descriptor's upper bits were `511 << 22 = 0x7fc00000`.
Comparing the repeated diagnostic as floats treated an unchanged bit
pattern as unequal. The repeated read and refusal check now compares
raw bytes. Local binding diagnostics also carry integer words by bit
cast to preserve all bits. Ordinary observations still report FP32
poses and centres.

Both layouts now pass all five at 92 live rows. The [local
descriptor](cover_local.inc) keeps the first row in bits 0–10 of
the existing participation word and the sum above it. Zero means
inactive. In the first response row, bits 0–9 give the field rank,
10–17 the individual weight, 18–19 the role and 20–30 the length.
Subsequent rows need no length. Source, organizer and context roles
keep their original shares. The [walk](cover_frontier.inc) adds one
first-row load and a shift/add per evaluated nested response and
masks the two role bits while iterating. Single-body leaf walks still
know their count and divisor from the definition.

[Construction](cover_native.inc) checks 1–2,047 readings of 1–255
units before narrowing the unsigned 64-bit sum. Even 2,047 × 255 =
521,985 fits the 20 available bits and is exact in FP32. The actual
shared bank has 384 + 8 × slots rows for 6–128 slots, at most 1,408,
so even the loose whole-bank bound is 359,040. Other live lists
consume that same bank. Existing individual credit and address bounds
remain. The host resolves the divisor on binding or rebinding,
including moved ranges during repacking. Ticks retain it. A full
diagnostic independently rebuilds the projection and checks the
installed descriptor, binding words, active claims and free intervals.
At 64 slots the native table remains 5,504 B local and 30,080 B
stable. No padded local body table was added.

## Spending the last row

Start with ten slots. Fully expose 7, 9, 17, 18 and 19 in order.
On 20 omit path 1. All selections precede any motion. The parent
refused both direct opening and direct reopening on both layouts.
Local printed 466 needed for 464 available. The proposed 463 live
rows plus three donors explain the excess. Staging fit at 464
including one donor. The [regression](placement.sh) checks the
following sequence on each layout, then observes two advances.

| Operation on 21 | Live rows | Placement B | Local placement vector capacity B | Stable / local upload B | Stable / local proposal peak B |
| --- | ---: | ---: | ---: | ---: | ---: |
| Direct `. 0/0 0/1 1` | 463 | 12 | 16 | 5,248 / 5,084 | 89,506 / 75,908 |
| Stage 1 `. 0/0 0/1` | 448 | 8 | 8 | 5,036 / 4,944 | 87,426 / 72,060 |
| Stage 2 add 1 | 463 | 4 | 4 | 3,424 / 4,788 | 83,558 / 72,236 |
| Fold after stage 2 | 426 | 0 | 0 | 524 / 664 | 72,850 / 31,040 |
| Reopen directly | 463 | 0 | 0 | 532 / 704 | 78,166 / 38,272 |

1. [Construct](cover_local.inc) disjoint credits. For a newly
   exposed path without a saved offset, walk its terminals and
   accumulate each mass under its finest previously live ancestor.
   Here 21 supplies 1, 1 and 2 units to 0/0, 0/1 and 1. The host
   retains one validity byte per eight-path slot plus vector overhead.
   Successful changes update the edited paths, new occupants start
   clear and the full audit checks device validity. The offset stays
   native. A valid zero skips the same descent as a nonzero offset.
2. Allocate only live lists. On direct opening the local projection
   revisited one lane and six paths. Fragmentation still forced a
   repack, comparing 564 destinations, writing 545 and sending 42
   response header pairs. Reopening also triggered repacking, with
   190 comparisons, 37 writes and four pairs. The stable control
   still stages host triplets and uses its existing body slots for
   edit-relative bounds. Local geometry carries two bounds per path.
3. [Install](cover_native.inc) from the edit array. Each donor word
   has the old address and exact credit. The words follow wake notices
   and any local header pairs. Book edits occupy the tail. Parent-first
   geometry uses the reconstructed base through hidden connectors.
   Surviving donors keep their poses and closing donors retain theirs
   through the last read. An independent old-cover calculation subtracts
   live descendants from their nearest live ancestors to check origins.
   The bulk packet lasts through synchronized installation. CPU direct
   binds host storage. Host staging ends with the edit. No donor rows
   or new tick transfers persist.

Uploads include placement once. Host vector capacity and packet
capacity are separate. For direct opening the local packet reserved
8,520 B and transferred 5,084 B. The 12 donor bytes are part of that
transfer. Bulk installation used a packet-sized temporary native
array, two launches and two synchronizations including gather.
Proposal peaks come from a separate one-worker scalar C++ allocation
replay, through packet construction before transport. They include
temporary containers and any surviving new allocations. Stable begins
after copying the candidate input, local before constructing the
patch. These figures exclude the existing plan, allocator overhead,
native array, runtime pool and observer. They do not measure total
process peak. The edit CSV gives both live and peak allocated bytes
where measured. Blank cells indicate unmeasured or inapplicable data.

The [seven-slot checks](local-capacity.sh) used 283 and 219 of 440
live rows. The latter retained 20 mT sources and five context-only
readers. In the separate exhaustion sequence, fully exposing 20 used
429 rows. Fully exposing 21 needed 475 live rows. Both paths refused
with the complete diagnostic unchanged, including 40 pending bodies
and eight dirty fields. Retrying with `select 21 . 2` used 445 rows
and evaluated 41 bodies on the next tick.

## Relationships, work and restart

Across CPU bulk with one and two workers and actual CUDA, all 62
[stable/local trace pairs](placement-geometry.csv) agreed on the
ledger, including ordinals, claims, shares and response roles. There
was no observed centre or pose difference. Recomputing weighted
centres from accepted positions gave a largest component discrepancy
of 0.00000382 study units or less. For each layout the three routes
also agreed on poses and field observations through both advances.
Claim generations depend on the edit sequence.

For the 12 [uniform comparisons](placement-scale.csv) the reader
requires exact division of every scaled mass, contributor weight and
response fraction term by the requested scale. It uses unmodified
positions and each run's actual masses for the geometry checks.
Both scales preserved the relationships. The first pose difference
was at tick 9 for ×20 and tick 2 for ×21. The maximum change in
pairwise separation and relative component was 0.000015259 at ticks
15 and 7 respectively, about eight FP32 steps near x = 20. Mean
translation stayed below 0.00000872. Both sides had 97 evaluations
and 96 pending flags summed across 16 ticks. These are observations
under the [relationship criterion](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7994023976).

Each 38 × 38 sweep produced 2,929 frames and 9,903 evaluations.
Each 193-tick mixed run coalesced 9,583 invitations into 1,875
reservations. Steady runs at 64 residents had 51 active and 462 idle
ticks. All 12 extended full observations agreed with their final-only
counterparts at the end. No ticks compiled or explicitly transferred
data. The 64-slot runs kept four common kernels and one walk per
definition, including one late admission. These are measured warm
medians including launch and synchronization, excluding observation.

| Backend | Mixed active µs stable / local | Local steady active / idle µs |
| --- | ---: | ---: |
| CPU bulk 1 | 137 / 142 | 143 / 144 |
| CPU bulk 2 | 132 / 130 | 133 / 139 |
| CUDA | 297 / 252 | 245 / 202 |

CUDA times varied with observation cadence. This sample cannot
isolate the first-row load's latency or establish a ranking.
[Timing columns](PUBLICATION.md#reproduce) use milliseconds, bytes
and peak RSS in KiB. Setup and short edit runs could overlap other
checks. Extended timings ran serially.

[Live exchange](exchange.sh) also covered CPU direct at both worker
counts, selective and all-loaded controls, sorted retirement, stale
tickets and refusal followed by retry. At tick 2 the bulk-one local
run saved 7/0/1's x offset of 1.09749603. At tick 3 the root had
moved to 21.3629341. Restoring through hidden 7/0 placed the child
at 26.7797432 with no donor. The tick-9 V5 save and newly acquired
receiver shared x = 21.8138504 for 7/0/1 and 21.7970695 for 7/2.
The new process started at local tick zero with fresh queues and
history, no dormant offsets and no validity bits carried across.
It advanced six ticks with further edits. Both processes compiled
three initial walks and one newly admitted definition. The restart
CSV reports the local layout. The existing single-publication V5
scope and full rebuilds for roster changes remain.

## Reproduce

Use the [parent build and private fixture setup](LOCAL.md#reproduce)
with these comparison sources. Prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15
Release, contraction off, RTX 3060 driver 617.14. Use fresh private
output directories. Keep connection details, pins, logs and saves
local. Run the parent replay loop for the capacity cases, exchange,
sweeps and just `steady-60-64` and `mix-12-64`. Unset
`HCP_RESPONSE_CASE` and `HCP_EDIT_HEAP` first. Add these checks.

```bash
set -euo pipefail
umask 077
cd "$private"
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
for spec in bulk1 bulk2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  bash "$comparison/placement.sh" "$build/snode_cost" "${spec: -1}" "${spec%?}" "check-$spec" ./compare
done
source "$CPU/engine-env.sh"
export HCP_FRONTIER=1 HCP_EDIT_HEAP=1 HCP_COVER_SLOTS=10 HCP_NESTED_START=1
for side in stable local; do
  export HCP_PUBLICATION=$side
  for route in direct staged reopen; do
    { cat check-bulk1/{common,"$route"}.in; echo tick; echo tick; } |
      "$CPU/snode_cost" 1 exchange bulk selective save unused.v5 full > "heap-$side-$route.log"
  done
  (unset HCP_NESTED_START
   HCP_RESPONSE_CASE=512 HCP_COVER_SLOTS=6 "$CPU/snode_cost" 1 exchange bulk selective save unused.v5 full \
     < check-bulk1/weight.in > "heap-$side-512.log")
done
```

Use `compare stable.log local.log` for same-input full traces.
`placement.sh` also runs `compare original.log scaled.log factor`.
The outputs follow the geometry and scale CSVs after the first
three identifying columns. For the edit CSV, match the request
to the following placement, host or local, transfer and phase lines.
Match heap lines by selection in the separate replay.
