# Live exposure through a V5 restart

Experimental Phase 4 response to [the live study request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7994212179).
Only the explicit Linux cost target changes. Production, checkpoint
formats, occupancy decisions and Phase 5 stay as they were.

[Replay](exchange.sh) · [poses and vectors](exchange-bodies.csv) ·
[field sources and centres](exchange-fields.csv) · [costs](exchange-cost.csv)

## What ran

The comparison is stacked on #613 (`1c3d41bfc97ab17cc24665f31fe6a92c76930a1b`),
including #594. Build the candidate at this PR's source revision against
#586 (`b689eb9f7526761b42d061f950d49244d478551f`) and Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. Local Release builds used Clang
and LLVM 15, strict FP32, contraction off. The CPU runs use one and two
workers with both bulk and direct host access. The CUDA run uses bulk,
two host workers and an RTX 3060 with 12 GiB and driver 617.14. Each
runtime checks its backend. All pins and checkpoint files stay local.

[Warm setup and V5 adapter](live_pin.inc) create two synthetic publications
in a dedicated test store. The receiver holds acquisition guards for the
study lifetime. Its first root P has C at ordinal 0 and two occurrences of
D at 1 and 2. C has leaves A and B. Their masses are P 6, C 2, D 2,
A 1 and B 1. Entries 7 and 9 use the same P pin, with 7 initially
showing P, C and B and 9 folded. Entry 11 is a separate A, sharing the
second membership field across branches. Entry 13 is isolated. The
second publication supplies a different leaf only on the first roster
request. All spaces here use a single level, unit 1 and zero frame anchor.

The commands arrive on stdin after the first compilation and admission.
Each `select` line supplies an entry followed by the active paths. A dot
selects the root as a part. Empty means aggregate. [The owner](cover_study.inc)
validates the request, walks the pinned construction through `Shape`,
assigns surviving fields their previous ranks and takes free ranks for
new fields. It retains addresses for every declared path under an admitted
root, including hidden connectors. The resulting native table holds
live flags, ancestor and donor indices, per-field sources with exact
integer counts and ordinals, and ordered receiver roles. Host source
counts are 64-bit. This small fixture checks that the native table
entries fit signed 32-bit integers. All actual weights are exactly
representable in FP32.

[Native kernels](cover_native.inc) own positions, valid saved offsets,
pending work, trials, centres and relative history. Each root pin gets a
walk over its declared domain. A selected lane follows parent-before-child
order. Movement carries the nearest exposed ancestor's completed shift.
A target is published once using the retained one-bit rule. Context-only
receivers do not dirty a source field. A changed local impulse or its expiry
can wake the organizer without a centre change. This experiment uses
#594's ordered, first-source anchored reduction over affected fields.
It does not measure #613's retained displacement arithmetic. Edits
reconstruct only changed source sets, reset replaced local history and
notify old and new recipients. Release validation uses #613's sorted
mutable batch. The roster itself is still copied and rebuilt on the host.

## What happened

The CSVs capture every request, including refusals, on the one-worker
selective bulk run. The other selective traces matched, including
diagnostics. Field keys abbreviate the common synthetic address prefix.
Each source is written as path, colon, ordinal, x and exact share.
Body vectors are body minus entry 7, in study units. The diagnostic
organizer column is the local x impulse. Evaluation describes the last
dispatch and is cleared by an accepted edit. An unchanged refusal
retains that dispatch. The two process clocks are separate.

* The initial 9 minus 7 vector was (16, 0, 0). After one tick its length
  was 2.62819. The incomplete `7 0` request left the publication intact.
  The next request exposed ordinal 2 on 7 for the first time. Refolding
  it immediately saved a **valid zero**. Entry 9 then exposed both D
  ordinals independently. No traversal compiled during these changes.
* On tick 2, hiding C then B saved successive x offsets 4.31931305 and
  1.09749603. Folding 9 removed the last direct member of mT. Tick 3
  moved 7 from 20.57798 to 21.3629341. Reopening B through hidden C
  gave 26.7797432. C's return reopened mT with mass 12. The next tick
  separated the coincident P roots again as their dependencies differed.
* The over-budget batch of three left the owner unchanged. Retrying
  with 17 and 19 compiled the fourth traversal once. Their separation
  fell from 2 to 0 on tick 6 at (18, 1, 0). Duplicate release failed.
  Releasing 19 then 17, reusing 17's address for 21 and trying 17's old
  ticket rejected the stale occupation. Both the stale refusal and the
  valid retirement were followed by successful work. Entry 13 stayed
  at (80, 0, 0) and slept after the initial selective evaluation.
* At tick 9 the active paths were 7, 7/0/1, 7/2, 9, 11 and 13.
  The mT ledger was 3 + 1 + 2 + 6 with centre x 21.7404881. The mU
  ledger was 3 + 2 + 5 + 1 from 7, 7/2, 9 and 11 with x 21.7326927.
  The local field of 7 contained B at ordinal 1 with one unit and D
  at ordinal 2 with two. The root separation was about 0.00030136.

## Restart and independent checks

The save adapter converts a detached **candidate** snapshot to the
existing V5 writer's report layout. It uses the pinned assembly only for
selection, coverage and provenance. No prepared execution provides a
position. An initial adapter probe left the report frame uninitialized.
The receiver's zero-anchor check caught it. The corrected adapter
value-initializes the report and sets the anchor explicitly. All reported
matrix runs start from new processes after this correction.

The original process exits before each receiver starts. V5 and the
shared template retain identity, catalogue and recipe references,
revision and structural checks, space and disclosure, frame, FP32
positions, saved tick 9 and dt 0.000001. One example took 894 B for
the checkpoint and 708 B for the template JSON. The fresh manager
reacquires the configured publication. The existing reader verifies the
template against that recipe. Restoring positions at unit 1 in the zero
frame reproduces the active operating coordinates exactly. The script
compares every path, exposure, pose, source, ordinal, mass and centre
across the boundary. No operating time is inferred from the label 9.

Local tick starts at zero. The new runtime rebuilds ranks, claims,
activity, participation and centres. It starts all bodies pending and
resets relative history, including the x impulse of −0.0608329698 on 7.
Five dormant offsets disappear, including the 0.717189789 edge to C.
There is no guarantee of the same subsequent trajectory as an
uninterrupted process. Local tick 6 ended with 9 minus 7 approximately
(0.003708, 0, 0) after further disclosure, insertion, retirement and
refolding. Both D ordinals on 7 were at 21.7436371, with C receiving a
contextual membership reading. The separate declared-neighbour
`pairs` control passed for CPU 1 and 2, selective and all-loaded, with
divisors 24, 42 and 14. The exchange fixture itself has no contacts.

The reference controls run **after** candidate teardown. The checks
compare source identities and exact multiplicities, ordered response
roles, pending sets and the maximum component difference over every
pairwise relative vector. Within the candidate, a separate observer
checks each FP32 target and publication, carry, local impulse and expiry,
wakes, dirty set and fresh double weighted centres from that run's poses.
It also verifies the native binding payload, surviving claims, folded
offsets and refusal invariance. The runner reads ordinary state and
diagnostics separately. A second run omits both until the end of each
process. The late definition and roster never depend on those reads.

* At CPU 1 bulk, both #594 and the prepared reference agreed on the
  16 frames through tick 5 before the first roster request. The maximum
  relative-vector component difference was zero.
* At CPU 2 direct, the five-frame continuation through local tick 2
  exposed a limit in [#594's first-disclosure rule](live_tree.inc).
  At local tick 1, P was 21.7306747 and the already exposed B was
  21.773735. With no saved edge, #594 assigns P's pose to C. The
  [prepared transfer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/assembly/prepared_composed_exchange.cpp#L87-L128)
  credits one unit from P and one from B. I corrected the candidate to
  use those disjoint old shares for a first disclosure. C appeared at
  21.7522049 and the surviving B held. The corrected candidate matched
  prepared relative vectors on all five frames. The maximum difference
  from #594 was 0.0215301514 at disclosure and 0.0197372437 after motion.
  This is an origin choice at the edit, well above a publication bit.
  A saved zero still overrides donor placement. The older control stays
  unchanged for comparison.
* Separately, CPU 2 direct visited all 38 × 38 exposure pairs with
  selective motion in one process. Each side has aggregate, 32 sets
  containing the root, and five complete-cover choices without it.
  This includes child-only covers and the two leaf paths through a
  hidden C. All 1,445 advances, including the first tick, passed the
  candidate checks with three walk compiles total. Coverage is by pair of states. Transition coverage remains partial.

## Cost and scope

The full matrix used 40 serial candidate processes. Each row below
gives ordinary tick medians in microseconds for one full-observation
writer and one receiver per policy. The samples comprise seven writer
ticks and four receiver ticks after separating the first dispatch of
the initial and late code. These are short mixed workloads.

| Transfer and workers | Writer selective | Writer all | Receiver selective | Receiver all |
| --- | ---: | ---: | ---: | ---: |
| CPU bulk 1 | 166.7 | 154.2 | 172.8 | 166.2 |
| CPU bulk 2 | 146.1 | 156.4 | 178.5 | 166.8 |
| CPU direct 1 | 159.8 | 161.4 | 165.4 | 158.7 |
| CPU direct 2 | 158.3 | 151.4 | 179.2 | 183.1 |
| CUDA bulk 2 | 300.1 | 260.1 | 355.7 | 387.5 |

The nine writer ticks evaluated 58 bodies and gathered 77 packets
selectively versus 66 and 87 all-loaded. The six receiver ticks used
48 and 51 versus 53 and 58. Poses, fields and dormant geometry matched
between policies. The saved and restored final frames including audits
matched between observation schedules. The lower work counts did not
give a consistent timing advantage here.

There were five common compiles, three initial walks and one late walk
in **each** process. Editing exposures, removing both late entries and
reusing an address added zero compiles. On CUDA selective the first
writer dispatch took 159.69 ms and first use of the new walk took
52.65 ms. The corresponding receiver times were 97.36 and 31.30 ms.
These are separated from compiler call times. The longest remaining
CUDA tick was 0.668 ms, all-loaded receiver tick 4 after folding 7.
Ticks 5 and 6 were 0.389 and 0.386 ms after the next edit. These
windows are too short to resolve the prior intermittent slowdown.
The timing variation did not accompany a change in the checked
relationships.

Remaining work and storage costs are material.

* Exposure alternatives are never precomputed by the candidate.
  Every accepted edit copies a host input, reprojects the full current
  shape and installs a complete used table of 2,888–3,692 B. The
  native install still visits the reserved cells. Even unchanged
  fields have their bindings copied. The controls alone use #594's
  prebuilt menu. A detached allocation probe at writer tick 5 requested
  12,677 B for input, 8,260 B for shape and 3,668 B for table contents,
  plus 4,060 B across cell, rank, claim, packet and lane maps. These
  are copy payloads excluding inline objects, allocator overhead and
  spare capacity. Old and proposed states coexist during validation.
* The root cell is 15,560 B. CPU root backing is 16,384 B. The CUDA
  root query reports zero and leaves its extent unknown. Each runtime
  owns one tree. Every compiled walk checks six slots including after
  last exit. Proof flags are cleared on matching paths. The activity
  bit gates descent and each awake lane tests its declared paths.
  Gather checks 32 field slots. Commit checks 6 × 8 body slots and
  visits live readings. Each ordinary tick launches and synchronizes
  five times, then six after late admission. It uses no explicit
  upload or readback. Edits use three launches and three synchronizations.
* Ordinary observation reads a fixed 1,088 B view and resolves names and
  membership from the committed ledger. Audit separately downloads
  targets, offsets, history, flags and the table to check the ledger.
  CPU direct binds caller storage for these arrays. A zero count for
  engine copies on direct access excludes the memory traffic of those
  loads and stores. Bulk selective writer totals were 54,356 B up,
  32,640 B down for views and 230,916 B down for audit.

[Cost CSV](exchange-cost.csv) times are wall milliseconds. `common`,
`initial` and `edit_new` include compilation. `compile_ms` is nested
compiler time over the entire process. `late` is the separate acquisition.
`edit_med` covers accepted requests reusing code, including host copying
and validation. `bind_med` measures the validation and plan construction
portion across all bindings. Observer medians exclude first access and
host interpretation. `checkpoint` measures adapter and writer or
reader and reconstruction, excluding the separate native admission.
Work sums cover advances only. Transfer bytes and wrapper call counts
include the full observation schedule. Pool reservation, runtime
requested bytes and process RSS peak in KiB overlap and must not be
added. The counters see engine API boundaries, excluding internal fences.

The first unsupported operation in the independent replay is adding
a newly supplied definition to the reference menu. The candidate
continues through that request. Saving while the transient entries
are still present is outside this single-publication V5 adapter.
The fixture accepts all covers in its declared domain. Arbitrary
catalogues, cross-level exchange, contact edits and large populations
remain outside the evidence. Refusals here occur before native mutation.
No backend-failure rollback or production replacement is claimed.

## Reproduce

Use [the cost build](COST.md#reproduce) for CPU and CUDA. Provide a
fresh isolated PostgreSQL test store with the Warm schema and migrations
002 and 003, and export its private `HCP_WARM_TEST_CONNINFO`. Seed once.
Set absolute paths for the build directories, comparison and an empty
private working directory. The scripts intentionally leave their outputs
in that directory. No database strings or checkpoint payloads are needed
in the report.

```bash
set -eu
umask 077
cd "$private"
export HCP_COVER_PINS="$private/pins"
source "$CPU/engine-env.sh"
"$CPU/snode_cost" 1 exchange seed
for mode in bulk direct; do
  for workers in 1 2; do
    bash "$comparison/exchange.sh" "$CPU/snode_cost" "$workers" "$mode" "$mode$workers"
  done
done
bash "$comparison/exchange-covers.sh" > sweep.in
"$CPU/snode_cost" 2 exchange direct selective save sweep.v5 full < sweep.in > sweep.log
# Paired prefixes stop just before transient roster operations.
sed '/^budget/,$d' bulk1/before > prefix.in
sed '/^add/,$d' direct2/after > resumed.in
"$CPU/snode_cost" 1 exchange bulk selective save prefix.v5 control < prefix.in > prefix.log
"$CPU/snode_cost" 2 exchange direct selective restore direct2/selective-full.v5 control \
  < resumed.in > resumed.log
for workers in 1 2; do "$CPU/snode_cost" "$workers" pairs; done
source "$GPU/engine-env.sh"
bash "$comparison/exchange.sh" "$GPU/snode_cost" 2 cuda cuda2
```

The scripts supply the published sequences. For an interactive run use
the same binary without input redirection. Wait for `ready`, enter
commands line by line, and send EOF to complete the process. The
`invalid`, `budget`, `duplicate` and `stale` commands assert a refusal.
The replay's exact text comparisons guard observation independence and
repeatability on identical inputs. Across implementations the evidence
is structural agreement and developing relative geometry.
