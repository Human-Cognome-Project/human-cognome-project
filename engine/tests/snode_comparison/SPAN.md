# Fit declared spans after averaging

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8044727514)
on [#624](https://github.com/Human-Cognome-Project/human-cognome-project/pull/624)
at `4179f5a5171603c11fed41f5fd6c3dcbb4b0f250`. Experimental native
comparison only. Production, Warm, shared APIs and ordinary V5 are
unchanged. Phase 5 remains held.

See [the one-tick child claim comparison](RETURN.md) for the opt-in
alternative to the alternating refusal and [the second blocker](BLOCKER.md)
for replacement after a repeated cycle. Leave `HCP_SPAN_RETAIN` and
`HCP_SPAN_REPLACE` unset for the default throughout this page.

## Run it

Use the [operator setup and seed](RESUME.md#operator-entry-point) once
in a dedicated private directory. Keep the authorized public fixture
tickets, writer, manifests and V5 files there. With that environment
and fresh output prefixes, run the same commands with `HCP_SPAN=1`.
Unset the variable for the original calculation.

```bash
unset HCP_CONTINUITY
export HCP_SPAN=1
printf '%s\n' 'add 17 23' tick tick 'select 9 . 1 2' tick checkpoint quit |
  "$comparison/study.sh" "$CPU" start fitted
printf '%s\n' observe tick 'drop 17' tick quit |
  "$comparison/study.sh" "$CPU" resume fitted.1.v5
```

## What changes

[The definition walk](cover_frontier.inc) still reads the ordered rows,
exact weights, divisor and one direct-member local change per organizer.
It stages FP32 deltas on queued lanes. It can precompute a descendant's
delta before knowing whether its parent will move. The evaluation count
measures actual dispatch after carry. The all-loaded control visits every
lane. [Placement](span_native.inc) runs in a single serial native range
after those walks, independent of their worker order.

* Each active body in this fixture declares one centred sphere of radius
  0.125 in one unit-scale space. [Admission](span_session.inc) checks
  those assumptions before using the compiled test. A different shape
  or scale is outside this comparison. No separate instance geometry
  was needed.
* Reserve unchanged world positions first, including unvisited sleepers.
  Then use increasing physical slot across branches, parent before
  descendant in each eight-cell lane. New entries use the first free
  lanes in admission order. Recompute the stationary set if a fitted
  ancestor changes a descendant's status. Refuse an unresolved set
  after a roster-sized pass budget (48). A restart may repack lanes.
* For an awake receiver let `c` be the nearest active parent's final
  shift. Inspect `raw = x + (delta + c)`, use ordinary retained FP32
  publication for `q`, and take `s = x + c`. Keep a free q exactly.
  Only on obstruction, follow `q + t(s − q)` from zero, without stopping
  at one. No retreat vector enters the next average.
* Test both the continuous point and the actual published coordinates
  against every earlier claim. Touching is clear. Jump to the latest
  exit of the open sphere intervals containing the current point.
  If publication still overlaps, step across the next rounding boundary
  along the ray and test again. The geometry predicate and parameter
  use double. The ordinary arithmetic and accepted coordinates use FP32.
  The study covers the fixture's scale and observed rays. Arbitrary
  scales and degenerate rays remain unverified.
* Edits reserve survivors, then try the supplied seed, saved offset or
  donor origin. Only blocked new admissions or disclosures with no
  approach use the staged random signed axis (MT19937 seeded with 137,
  draws in ID order, direction printed on use). Restored initial poses
  have no fallback. Nonfinite publication, zero approach on obstruction
  or failure to advance refuses the proposal.
* Trial claims stay in scratch. Only success consumes the queue and
  commits accepted positions, computes centres and one-level local
  history, and issues wakes. A diagnostic read verifies all pair gaps
  before commit. The host supplies no replacement coordinates.
  The [study checks](cover_study.inc) independently recompute raw motion,
  carry, history, dispatch, dirty fields and pending work. They compare
  the observation with the accepted result. The ordered source ledger
  and fresh barycentre checks remain enabled.

## Controls and traces

See the [bulk 1 excerpts](span-claims.txt). A claim shows the raw
request (seed on edit), trial result, last blocker and cumulative
blocking tests, including repeats. A refused trial publishes nothing.
Surface gap is centre distance less 0.25.

| Fresh request | First at cell 32 | Cell 40 after tick | Minimum gap |
|---|---|---|---:|
| Original, 17 then 23 | 17 at (19.9990463, 0.989483714, 0) | 23 at the identical point | −0.25 |
| Fitted, 17 then 23 | 17 at the same point | 23 at (20.2490463, 0.990359783, 0) | 0.00000153499 |
| Fitted, 23 then 17 | 23 at the same point | 17 at (19.7490463, 0.99036026, 0) | 0.00000153666 |

The seeds were (17, 1, 0) and (23, 1, 0). Both raw X requests were
19.9990444. Confining the ray to t = 0 deliberately refused cell 40
against 17 at tick 0. The diagnostic observation including pending work
and claim state compared byte for byte. An ordinary tick retried the same
requests successfully with 37 wake attempts and five queued lanes.

The detached #584 pair used an exact 1/8 scale for the same kernel.
In original units A kept X = 7.682291031 and B moved from 8.960315704
to 9.682291031. Gap was zero, also after translating by two. A sleeper
at cell 47 held zero against cell 0 requesting 0.125, which took 0.25.
Blockers at 0, 0.375 and 0.75 moved 0.0625 to 1. At Y = 0.125,
oblique contact needed another rounding check, yielding X = 0.216506392
and gap 3.535e−8.

With only 17 added, 7's second X was 20.0961075. Suppressing only the
pending local vector (X = 2.26331711 at 6/18) gave 19.3416672.
Neither run needed retreat. An isolated native reduction under common
translation +1 moved the centre by one and gave zero local change.

After two ticks the first disclosure of 9/1 and 9/2 met 9 at its
origin. They cleared along +Y and −Y at contact. At tick 3, 9/1
inherited (0.581085205, 0.0655055046, 0) once. Its request
(22.2707195, 0.614298582, 0) backed up against 9 to
(22.3670273, 0.743261456, 0). After folding, ticking and reopening,
both saved offsets were clear. At tick 5, 9 itself retreated against
7/0. Its children inherited the fitted (−0.384914398, 0.0272971392, 0).

### A failed search and its replay

An early uninterrupted local selective bulk 1 run refused tick 22
after a trial limit of 192 iterations. Cell 8 (9) requested
(21.6777687, 0.192148656, 0) and still met 7/0/1. Roster size does
not bound the number of rounding cells. Requiring forward progress
instead let it reach (21.7946701, 0.0167791843, 0) after 215 blocker
hits. The minimum gap that tick was 9.943e−11. The same 38 ticks
completed on all five backends. Near contact can still be expensive.

### Changing the stationary set after parent placement

[Correction on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8045895033)
after [the original fit](https://github.com/Human-Cognome-Project/human-cognome-project/commit/d8f061875950dc4e9972ca54ed757ff8aa25c237).
The earlier runs needed only one pass. They missed a child whose
stationary status changes when a parent backs up.

For the native reproduction on that head, the only fixture change was
the initial pose override below. A temporary diagnostic stopped the
ray after the first scan reporting `blocker == t`, cancelled the retry
and returned a refusal before acceptance. In the moving case, pass 1
reported `7/0` blocking itself at X = 1.75 with one hit. Tick stayed at
zero, six bodies remained pending and the observation was unchanged.
The reverse case already passed. Avoid running the old solver on these
inputs without that stop.

The corrected solver ends the search for the current pass on either
status change. The next pass reserves the new stationary set before
any mover searches. It also rejects an existing claim for the searching
slot before inspecting blockers. The 48-pass refusal remains separate
from the number of rounding steps on a ray.

[span-study.sh](span-study.sh) runs both first ticks on the base
exposure, with zero local history and Y = Z = 0. Initial X order is
7, 7/0, 7/0/1, 9, 11, 13. Body 13 holds 1, so 7's request for 1
fits at 0.75. The child takes that carry once. In both cases 7/0
blocks 9 at contact.

| HCP_SPAN_CHILD | Initial X | Child delta | Child X | 9 X | Grandchild carry | Wake attempts |
|---|---|---:|---:|---:|---:|---:|
| moves | 0, 2, 16, 3, −33.5, 1 | −1 | 1.75 | 2 | −0.25 | 31 |
| holds | 0, 2, 16, 2.5, −25.5, 1 | −0.75 | 2 | 2.25 | 0 | 29 |

Each control takes two passes with zero self-hits, minimum surface
gap zero and one committed tick. Six bodies evaluate, five remain
pending and three lanes queue. The [uninterrupted control](span-continue.sh)
also checks that the tick 22 search still crosses the former limit.

### Alternating claims and recovery

[Refusal check on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067018991)
from [#625 at `55c61bf8`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/55c61bf8e5c02e29a1e06839f65ebd336ca9bdb4).
[span-study.sh](span-study.sh) runs two more fresh base cases in each
matrix configuration. Use the [same build and seed](#reproduce).
The following commands replay both cases with local selective work
in the private fixture directory.

```bash
source "$CPU/engine-env.sh"
unset HCP_CONTINUITY HCP_STUDY HCP_SPAN_PROBES HCP_RIGID_CONTROL
export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
export HCP_SPAN=1 HCP_PUBLICATION=local
run=("$CPU/snode_cost" 1 exchange bulk selective save unused full)
printf '%s\n' tick observe tick 'select 7' tick | HCP_SPAN_CHILD=alternate "${run[@]}"
echo tick | HCP_SPAN_CHILD=nearby "${run[@]}"
```

The [trace excerpts](span-claims.txt) end with both new controls.
The alternating case starts with X = (0, 1, −19, 7, −30.5, 80)
for (7, 7/0, 7/0/1, 9, 11, 13). Y and Z are zero.
On both attempts 7 requests 1 and 7/0 has local delta −1. The native
trace records the child's reservation before the change and its next
classification. No provisional position is published.

| Pass | Child held | Parent blocker | Fitted 7 | Requested 7/0 | Next child claim |
|---|---|---|---:|---:|---|
| 1 and every odd pass through 47 | Yes | 7/0 | 0.75 | 0.75 | Moving |
| 2 and every even pass through 48 | No | None | 1 | 1 | Stationary |

Both attempts refuse at 48 passes with zero self-hits. After each
refusal and the intervening observation, the full audit matches the
prior frame byte for byte, including history, pending bits, queue
lengths and entries. The test also compares the host clocks and both
claim maps. Tick 0, generation 1, six pending bodies, nine fields and
four queued lanes survive all three checks. Only `alternate` adds a
diagnostic readback of eight FP32 words per possible pass (1,536 bytes
per solve). The ordinary study and its timing controls omit that trace.

Folding 7 leaves four pending bodies at tick 0. One pass commits
tick 1. Body 7 takes X = 1.26767683 and blocks 9 at 1.51767683.
The shared field still has mass 11 across three sources. Three bodies
remain pending. In the separate `nearby` run only 11 changes to −30.25.
One pass commits tick 1 with 7 at 1.00505042 and 7/0 at 1.25505042
against 7. Five bodies remain pending. Both final surface gaps are
zero. Priority and the pass budget remain unchanged pending review.

## Checkpoint and motion evidence

[The matrix](span-study.sh) ran stable and local layouts, selective
and all-loaded, on CPU bulk and direct with one and two workers, plus
actual CUDA with two host workers. Each writer saved after tick 5.
A fresh reader advanced once, retired 17, advanced 16 and saved again.
A second fresh reader advanced 16 more. Each fresh process acquired
the authorized revision and ordinary manifest, checked the restored
poses before input and rebuilt its fields. No owner capture was loaded.

All 40 immediate comparisons matched their own committed poses and
ledgers. The largest component residual of the rebuilt centres against
a fresh double mean at these boundaries was 9.537e−7. The 70 layout
and 70 scheduling comparisons matched poses and centres throughout.
All fitted observations checked full clearance.

| Process | Ticks | Claims | Retreats | Evaluated selective / all | Wake attempts | Lanes queued | History | Min gap |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Writer | 5 | 44 | 14 | 40 / 44 | 214 | 25 | 11 | 0 |
| First receiver | 17 | 154 | 114 | 138 / 154 | 831 | 69 | 46 | 4.683e−9 |
| Survivor | 16 | 144 | 112 | 129 / 144 | 763 | 64 | 27 | 4.110e−9 |

These are per-run tick totals, excluding edits and refused attempts.
[Uninterrupted local selective runs](span-continue.sh) had 196 retreats,
1,802 attempts and 158 queued lanes. The original uninterrupted
control had 1,835 attempts and 158 queued lanes. All fitted ticks in
this uninterrupted schedule resolved the stationary set in one pass.
The first resumed advance already differed in pose. Against that uninterrupted run, maximum pair-distance
changes over the two segments were 0.811847 and 1.186991. Maximum
shared-source relative component changes were 0.770824 and 0.787601.
The second segment includes drift accumulated during the first segment.
Ordinary V5 rebuilds current centres and starts local history fresh.
The ordered membership of the shared field retained mass 523 through
the first resume and 267 after retirement. The same exposure, roles,
shares and valid distances allow different subsequent positions.

In a separate commit the [trace reader](frontier_trace.cpp) keys
restart exposures by unique entry ID and rejects duplicate poses.
[Operator replay](span-operator.sh) used `add 47` then `related 5`.
The writer displayed 47 before 5, the receiver 5 before 47. Both
layouts passed on bulk 1 and CUDA, including retirement and a second
resume (eight more immediate boundaries). Mutations of exposure,
ordinal, role or share and a duplicate exposure ID were rejected.
The reader still checks sources in their original order.

## Cost

[Per-process measurements](span-costs.csv) include the one-tick original
control (`base`), the three checkpoint processes and two uninterrupted
runs (`plain` and `live`). The following medians in milliseconds use
the same 38 ticks with local layout and selective scheduling. Tick times exclude
tick 1, edits and subsequent observations. Solve measures the native
claim launch, synchronization and diagnostics transport over all ticks.
The fitted tick also includes host verification, logging and acceptance.
These short runs describe this host. The two runs follow different
trajectories after the first collision.

| Backend | Original tick | Fitted tick | Solve | Max solve |
|---|---:|---:|---:|---:|
| bulk1 | 0.1283 | 0.2193 | 0.0404 | 0.1607 |
| bulk2 | 0.1232 | 0.1930 | 0.0411 | 0.0708 |
| direct1 | 0.1267 | 0.2048 | 0.0295 | 0.1184 |
| direct2 | 0.1291 | 0.1754 | 0.0178 | 0.0434 |
| cuda2 | 0.2506 | 0.6899 | 0.3315 | 1.5012 |

Fitting adds 5,488 bytes of cells (49 × 28 four-byte words). Local
grows from 12,936 to 18,424 bytes and stable from 15,240 to 20,728.
Peak KiB in the CSV is process RSS, including runtime and compiler.
VRAM was not measured. Each fitted tick uses seven launches
and synchronizations versus five, no upload and a 1,736-byte claim
readback on bulk and CUDA. Direct uses external arrays. Each process in the matrix
compiled three walks and one on first addition, or four at restore.
No tick compiled a walk. The serial claim scan and diagnostic
readback are material costs of this implementation.

## Reproduce

Use the [comparison build](SHARED.md#reproduce), prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648` and Clang/LLVM 15
Release with contraction off. CUDA ran on an RTX 3060, driver 617.14.
Build the `snode_cost` target in each build tree.
Use absolute build paths in `CPU` and `GPU`, with `comparison` set to
this source directory. From the private directory after seeding, use
fresh output paths and point psql at the same store.

```bash
set -euo pipefail
umask 077
unset HCP_CONTINUITY HCP_REVERSE_SOURCES HCP_SPAN
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
for test in span-study span-continue; do
  for spec in bulk1 direct2 bulk2 direct1 cuda2; do
    build=$CPU
    if [[ $spec == cuda2 ]]; then build=$GPU; fi
    "$comparison/$test.sh" "$build" "${spec: -1}" "${spec%?}" "$spec" ./compare
    psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease'
  done
done
WORKERS=1 BACKEND=bulk "$comparison/span-operator.sh" "$CPU" operator-bulk1 ./compare
WORKERS=2 BACKEND=cuda "$comparison/span-operator.sh" "$GPU" operator-cuda2 ./compare
awk -F, '$3!=-1 || $4!=-1 {exit 1} END{if(NR!=140) exit 1}' {bulk1,bulk2,direct1,direct2,cuda2}/*.{layout,work}
gawk -f "$comparison/span-costs.awk" {bulk1,bulk2,direct1,direct2,cuda2}/{stable,local}-{selective,all}.{base,write,middle,last} \
  {bulk1,bulk2,direct1,direct2,cuda2}/local-selective.{plain,live}
```

Local repository smoke, scoped CPU engine, placement and geometry
controls passed. Sandboxed CPU controls emitted Taichi cache-lock
warnings. No GPU worker sweep, other layouts, extended shapes,
production population, interruption replay or owner persistence
experiment was run for this change. The dedicated database had zero
leases when stopped. This comparison is ready for maintainer review.
