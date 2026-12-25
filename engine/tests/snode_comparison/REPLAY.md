# When replay changes an earlier fit

**The guard refused all three orders at X = 0.5.** With 9 first, it
stopped as soon as 9 changed. With 11 first, it preserved 11's fit
before detecting a change to 7. The next higher published X allowed
all three orders to proceed under the replacement rule.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8068876532)
from [#628](https://github.com/Human-Cognome-Project/human-cognome-project/commit/4dcb1f5b9c55d6b3715ddda852b0a19d747c8453).
This tests the [existing guard](BLOCKER.md#three-rules). The three
rules, 48-pass bound, motion and publication calculations are unchanged.

## Six fresh starts

The [fixture](cover_study.inc) assigns X by identity. For 7, 7/0,
7/0/1, 9, 11 and 13 use 0, 0.875, −23.375, 7.5, −30.125 and either
0.5 or 0.5 + 2⁻²³. Y, Z and local history start at zero. Keep the
real response rows and move just the selected first entry to the
front. Every run issues `tick`, `observe`, `tick`.

| Order | Slots of 7, 7/0 | Replacement at 0.5 | Replacement rule at 0.5 + 2⁻²³ |
|---|---|---|---|
| 7, 9, 11, 13 | 0, 1 | 7 changes from 0.25 to 1 | Replay 7, commit on pass 3 |
| 11, 7, 9, 13 | 8, 9 | 11 stays at −3.25, then 7 changes from 0.25 to 1 | Replay 11 then 7, commit on pass 3 |
| 9, 7, 11, 13 | 8, 9 | 9 changes from 1.125 to 1, stop before 7 | Commit on pass 2 without replacement |

[Trace excerpts](replay-claims.txt) include both attempts. At 0.5 the
held child blocks 7's request at 1. The parent fits at 0.25 against
13. The child's revised request is `0.875 + (−1 + 0.25) = 0.125`.
Its first clear fit excluding its own reservation is 0.75. Without
the child's old claim 7 can reach 1 on pass two. The child requests
0.875 again and restores the reservation.

On pass three the replacement at 0.75 would just touch a parent at
1. Replay finds 1 free. Keeping 0.25 would violate the earlier first
fit even though the final spans could clear. With 9 first, its last
blocker is 7/0 both times, but the change from 1.125 to 1 already
invalidates the proposal. No later fit needs checking.

Both the default and retention controls exhaust 48 passes twice for
each order at 0.5. At the higher neighbour those controls still exhaust
the bound with 7 or 11 first. With 9 first all three rules commit in
two passes. These are passes **within** one placement attempt.

## Acceptance and feedback

At the upper neighbour, 0.750000119 still obstructs 7's request at
1. The replayed parent fit stays at 0.250000119. With 11 first its
earlier fit also stays at −3.25. With 9 first, 9 takes 0.750000119
when the old child claim is released. The child now fits against 9.
The first tick gives the following results.

| First entry | Child X | X of 9 | Carry to 7/0 | Carry to 7/0/1 | Child X on tick 2 |
|---|---:|---:|---:|---:|---:|
| 7 | 0.750000119 | 1.00000024 | +0.250000119 | −0.124999881 | 3.98418522 |
| 11 | 0.750000119 | 1.00000024 | +0.250000119 | −0.124999881 | 4.04988384 |
| 9 | 1.00000024 | 0.750000119 | +0.250000119 | +0.125000238 | 4.09277153 |

Every accepted tick passes all 15 pairwise clearance checks. The minimum
surface gap is zero. The first tick records +17.4874992 for the child's
2/2 self row from the accepted relative motion of 7/0/1. On tick two
the child moves freely without a trial. With 11 first, 11 now blocks
7, changing the carry compared with 7 first. The replay condition
applies within the attempt. It does not impose equal motion across
orders.

Both ticks have 31 wake attempts, three queued lanes, two history
updates and five pending bodies. The first evaluates six. The second
evaluates five under selective scheduling and six under all-loaded.
The independent tick checks reconstruct each raw average from the
previous rows plus one fitted carry, and verify accepted geometry,
dispatch, local feedback and wakes.

## Diagnostics and audit

The [reader](span_session.inc) resolves the watched child through
the active roster. The [native trace](span_native.inc) uses the
supplied slot and its parent link. It records the parent's first fit
before replay overwrites scratch. For each replayed mover the final
pass records its prior XYZ, last blocker and comparison result. The
ordinary claim record supplies replayed XYZ and last blocker. Physical
slot order gives the check order. Each fixture attempts at most one
replacement per solve. The attempt count covers all passes. The
commit marker appears only after the tick advances.

On refusal the [audit](cover_study.inc) compares the full committed
frame byte for byte after refusal, observation and unchanged retry.
This includes local history, carry, pending flags, queue lengths and
contents. The two claim maps and clocks are checked separately. Tick
0, generation 1, six pending bodies, nine field claims and four queued
lanes stay intact. [The trace test](span-replay.awk) distinguishes
pass exhaustion from a changed earlier fit, verifies the first
changed identity and rejects leaked claims, carry, wake or commit
records after refusal.

## Coverage and extra work

Both layouts and policies ran on CPU bulk/direct with one and two
workers and actual RTX 3060 CUDA with two host workers. The 360 fresh
runs yielded 720 attempts. The default and retention rules together
exhausted 400 attempts. The replacement guard rejected 120 attempts
on pass three. All 780 tick-zero preservation audits passed. No
self-hits occurred. The remaining 200 attempts committed, including
100 fresh second ticks.

There were 160 replacement proposals and 220 earlier fits checked.
Of those proposals, 40 committed, 80 changed 7 and 40 changed 9.
Each attempted replacement used two child searches. Each retention
exhaustion used 24. The two-pass upper case with 9 first needed one
child trial under retention or replacement. No second tick required
a trial.

The new trace adds one scalar for the watched slot. Only extended
replacement diagnostics add readback space for an installed slot
and five words per roster slot. This is 964 extra bytes per solve,
4,828 bytes total on bulk and CUDA. Direct uses external arrays.
There are no new persistent cells, solve launches or searches for
tracing. No extra replay data enters ordinary runs or V5.

First attempted solve, median milliseconds over four layout and
scheduling combinations. This includes synchronization and diagnostic
transport. The differing outcomes and short runs do not establish a
speed ranking.

| Backend | First | 0.5 default | Retain | Replace | Upper default | Retain | Replace |
|---|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 7 | 0.0943 | 0.0966 | 0.0860 | 0.1096 | 0.1186 | 0.0918 |
| bulk1 | 11 | 0.1011 | 0.0932 | 0.0936 | 0.0853 | 0.1081 | 0.1195 |
| bulk1 | 9 | 0.0963 | 0.0945 | 0.1170 | 0.0942 | 0.0990 | 0.0932 |
| bulk2 | 7 | 0.0764 | 0.0819 | 0.0843 | 0.0856 | 0.0805 | 0.1258 |
| bulk2 | 11 | 0.0803 | 0.0815 | 0.0822 | 0.0838 | 0.0894 | 0.0901 |
| bulk2 | 9 | 0.0933 | 0.0870 | 0.0809 | 0.0735 | 0.0721 | 0.0740 |
| direct1 | 7 | 0.0606 | 0.0466 | 0.0496 | 0.0465 | 0.0515 | 0.0437 |
| direct1 | 11 | 0.0470 | 0.0708 | 0.0507 | 0.0848 | 0.0531 | 0.0462 |
| direct1 | 9 | 0.0488 | 0.0489 | 0.1129 | 0.0429 | 0.0429 | 0.0410 |
| direct2 | 7 | 0.0570 | 0.0771 | 0.0508 | 0.0575 | 0.0660 | 0.0549 |
| direct2 | 11 | 0.0604 | 0.0894 | 0.0544 | 0.0601 | 0.0630 | 0.0544 |
| direct2 | 9 | 0.0596 | 0.0593 | 0.0672 | 0.0503 | 0.0521 | 0.0530 |
| cuda2 | 7 | 1.1313 | 1.5322 | 0.2754 | 1.4764 | 1.3000 | 0.3114 |
| cuda2 | 11 | 1.2811 | 1.7821 | 0.2755 | 1.2791 | 1.8324 | 0.3209 |
| cuda2 | 9 | 1.5698 | 1.8813 | 0.3071 | 0.2837 | 0.2802 | 0.3496 |

All 300 [previous blocker cases](BLOCKER.md) retained their poses and
centres. The earlier regression suite also matched 335 saved #628
traces. All 140 scheduling and layout comparisons, 40 ordinary
restart boundaries and eight operator boundaries passed. The 17/23
order and five 215-hit searches were preserved.

## Reproduce

Use the [same builds and fixture pins](SPAN.md#reproduce) and run
[the previous matrix](BLOCKER.md#reproduce) in a fresh private
directory. From its parent directory containing `compare`, `replaced`
and `blockers`, with the same seeded environment, run the new cases
serially. The final argument selects the replay checks. The script
sets each rule in a fresh process.

```bash
set -euo pipefail
umask 077
mkdir guard-replay
cd guard-replay
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  "$comparison/span-blocker.sh" "$build" "${spec: -1}" "${spec%?}" "$spec" ../compare replay
  psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease'
done
awk -F, '$3!=-1 || $4!=-1 {exit 1} END{if(NR!=200) exit 1}' */*.pair
gawk '
BEGINFILE {split(FILENAME,id,"[/.-]"); step=0}
/^request tick$/ {step++}
step==1 && /^fit / {
  key=id[1] " " id[4] " " id[5] " " id[6]
  samples[key][FILENAME]=substr($2,4)+0
  nextfile
}
END {
  for (key in samples) {
    if (asort(samples[key],v)!=4) exit 1
    print key,(v[2]+v[3])/2
  }
}' */*.{default,retain,replace} | sort
```

For just the two-mover refusal use the following commands. Set
`HCP_SPAN_CHILD=adjacent` for its successful neighbour. The first
entry can be 7, 11 or 9.

```bash
(
  source "$CPU/engine-env.sh"
  unset HCP_CONTINUITY HCP_STUDY HCP_SPAN_RETAIN HCP_SPAN_PROBES HCP_RIGID_CONTROL
  export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
  export HCP_PUBLICATION=local HCP_SPAN=1 HCP_SPAN_REPLACE=1
  export HCP_SPAN_CHILD=changed HCP_SPAN_FIRST=11
  printf '%s\n' tick observe tick | "$CPU/snode_cost" 1 exchange bulk selective save unused full
)
```

These cases cover one and two earlier movers in a six-body study.
They do not test longer cycles, larger rosters or long-term motion.
The default and priority decision remain unchanged.
