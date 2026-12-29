# Live admission and removal of a whole group

**A new occurrence of the pinned tree can join folded, disclose its
own parts, advance, save and restart.** The operator can drop it
directly or fold it before removal. The same compiled walk serves
7, 9 and the new occurrence. No requested operation remained
unsupported in this six-slot comparison.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8072702309)
from [#632 at de7f1e30](https://github.com/Human-Cognome-Project/human-cognome-project/commit/de7f1e303533aec1e196a5bdd2eaad527b1189cd).
[Trace excerpts](quiet-groups-trace.txt) · [Measured costs](quiet-groups-costs.csv)
· [Reproduce](#reproduce).
The [two-group comparison](QUIET-TWO.md) checks whether a new
occurrence stays independent after its source leaves.

## Operator sequence

In the opt-in `HCP_QUIET_ROSTER=observe` study, resume #632's
`both.1.v5` with a fresh output prefix. At the prompt use

```text
group 7 19
select 19 . 0 0/1
tick
observe
checkpoint
quit
```

`group SOURCE ID` requires a live nested source and an unused
entry ID. The [native session](cover_study.inc) reads the validated
catalogue for that source, changes the occurrence ID on each
structural row and starts with aggregate exposure. Paths including
the repeated ordinal, tools, geometry and membership definitions
come from the pinned bundle. The sole initial pose is the new
root's own (ID, 1, 0) request. Selection choices follow the new
entry's declared paths. Ordinary operator commands and default
execution stay unchanged.

In the bulk CPU 1 local selective trace, 19 took lane 5, owner 2
and pin 1. The root stayed at (19, 1, 0) during disclosure.
Both new requests started there. Child 0 fit at (19, 1, 0.25)
and 0/1 at (19.25, 1, 0). These coordinates illustrate the fit.
The root, child and grandchild received separate claims. The
existing active bodies retained claims and positions on each edit.
Entry 7 stayed open and 9 folded.

| State | Entries | Declarations | 3006 / 3007 | Added sources in 3006 | Added sources in 3007 |
|---|---:|---:|---:|---|---|
| Initial or removed | 5 | 15 | 267 / 5 | None | None |
| Folded | 6 | 21 | 272 / 7 | Root × 5 | Root × 2 |
| Exposed | 6 | 21 | 272 / 7 | Root × 4, child × 1 | Child × 1, grandchild × 1 |

The [membership check](shared_field.inc) credits each declaring
leaf to its nearest exposed ancestor and verifies every response
share. Admission directly notified 7, 7/0, 7/0/1, 9, 11, 17 and
the new root. Disclosure added both new children to that list.
The restored work for 13 was pending independently. The observer
compared notices with the native patch and queues with pending
bodies. On the first advance all ten evaluated. The fitted shift
into 19/0 was (−2.37825012, −0.0922095776, +0.00475477614).
Only 19/0's own fitted shift (−5.46585846, −0.215459824,
−0.128387421) passed to 19/0/1. The tick check reconstructs the
FP32 request, one parent carry, history and next work for each body.

## Two routes to the survivor checkpoint

The [driver](quiet-groups.sh) resumes the exposed save in two
independent processes. Both advance once before any edit. The first
drops the group. The second issues `select 19` with no paths, then
`drop 19`. Each advances again and checkpoints the five survivors.
The manager resolves four distinct roots for both the 21-row and
15-row rosters. All first observations are compared with their
writers by occurrence, active pose, exposure, source, ordinal,
response role and weight before any input. V5 rebuilds pending
work and centres.

After saving, each writer stays open to probe its freed lane.
`group 9 23` followed by `select 23 . 0 0/1` uses the old address
with a new owner. Both child requests start at (23, 1, 0) with
no dormant offsets. A tick verifies dispatch with that replacement.
The driver keeps a copy of the log at checkpoint time so that the
survivor restart is compared against the five-entry writer frame.
The replacement never enters that save.

The second run uses 5 in place of 19. Reacquisition moves it from
lane 5 to lane 0. On both runs the restored group had owner 1.
Direct removal gave the replacement owner 3 and the extra fold
gave it owner 4. The released ticket failed the live ownership
check. Entries 7 and 9 retained their exposures throughout.

## What stopped before correction

1. On unchanged #632, both the group command and selection of 19
   were refused at the operator boundary. Observation confirmed
   generation 1 at tick zero, seven bodies and five queued lanes.
2. With live admission and disclosure enabled, direct removal
   committed on native CPU, then the previous edit checker stopped
   at a missing map key. The fold committed on a separate restart,
   then the previous roster audit called the hidden child retired.
3. After distinguishing hidden claims in the roster audit, a
   diagnostic run identified both offset lookups. Direct removal
   requested a folded edge for 19/0. Removal after folding tried
   to preserve its old dormant edge. Both edits reported
   `refused=0`. The [trace](quiet-groups-trace.txt) labels those
   development runs `group-before` and `group-probe` respectively.

The [edit checker](cover_study.inc) now checks folded edges only
while a live cover of the occurrence remains. A fold preserves the
two local offsets and their validity, including an exact zero.
Removal releases every claim, source, response and pending lane
for the occurrence. The [roster audit](quiet_roster.inc) distinguishes
hidden structural cells from removed cells and checks fresh ownership.
A detached negative control injects a valid-looking zero offset
for a removed child into a copy of each committed state. The same
checker must reject it. No corrupted input is sent to the device.

## Matrix and cost

Both IDs completed both routes in all 20 configurations. The runs
crossed local/stable publication, selective/all dispatch and bulk
or direct CPU 1/2 plus actual CUDA 2. All 200 initial comparisons
passed, including 80 survivor restarts. All 40 additional comparisons
of the direct save against the fold-first restart matched active
poses and ledgers. This agreement is a result for the measured
window. Subsequent motion may vary.

The native solver and publication checks covered 30,040 XYZ pair
gaps in 920 fits, including 12,360 gaps on 360 advances. The
minimum gap was zero. All 80 injections of stale dormant state
were rejected. The new runs reported no centre flags, refusals
or failed relationships.

Each fresh process compiled seven common kernels and four walks.
All edits and advances compiled zero kernels. Each installation and
edit made four launches and syncs. Each advance made seven, including
four walk calls. The table uses actual native visit stamps and
evaluations. The observer expands row counts from the checked
response ledger.

| Advance | Selective lanes / evaluations / rows | All lanes / evaluations / rows |
|---|---:|---:|
| Exposed group or its restart | 6 / 10 / 49 | 6 / 10 / 49 |
| Following removal | 4 / 6 / 30 | 5 / 7 / 31 |
| Reused lane with 23 exposed | 5 / 9 / 48 | 6 / 10 / 49 |
| Restored survivors | 5 / 7 / 31 | 5 / 7 / 31 |

Bulk CPU and CUDA upload ranges in bytes reflect the two orderings
and routes. No tick uploaded data. Fit readback was 1,736 bytes
per installation, edit or advance. Each observation added a
1,088-byte display read and an 8,616-byte local or 10,920-byte
stable audit read. Direct CPU used external arrays and recorded
zero explicit transfer bytes.

| Operation | Local | Stable |
|---|---:|---:|
| Install seven bodies | 4856 | 4936–4984 |
| Install ten bodies | 5984 | 6144 |
| Admit group | 4428–4540 | 3320–3376 |
| Disclose | 3780–3852 | 3736–3744 |
| Drop exposed | 3884–3892 | 2512–2776 |
| Fold | 2940–3212 | 2784–3056 |
| Drop folded | 3908–3916 | 2512–2856 |
| Admit replacement | 4332–4364 | 3136–3320 |
| Disclose replacement | 3644–3668 | 3192–3608 |

Median synchronized wall times in milliseconds include fit readback
and in-phase diagnostics. The first tick includes first use. The
[full table](quiet-groups-costs.csv) separates compilation, manager
resolve, save, restore, display and audit. Drop folded measures
the removal alone. Folding is a separate edit.

| Backend | Admit | Disclose | First tick | Drop exposed | Fold | Drop folded | Tick after drop |
|---|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 0.770 | 0.643 | 47.031 | 0.638 | 0.629 | 0.591 | 0.324 |
| bulk2 | 0.748 | 0.630 | 46.699 | 0.667 | 0.647 | 0.581 | 0.281 |
| direct1 | 0.701 | 0.531 | 45.561 | 0.552 | 0.521 | 0.509 | 0.311 |
| direct2 | 0.654 | 0.555 | 47.994 | 0.554 | 0.569 | 0.491 | 0.241 |
| cuda2 | 1.144 | 0.896 | 137.043 | 0.881 | 0.857 | 0.740 | 0.678 |

## Regression checks

The #631 and #632 sequences passed again on bulk CPU 1 and CUDA 2
with both layouts and selective dispatch. The separate strict
observation stopped at mS after tick 6. The two original live
starts flagged ticks 6 and 7 only. On the base fixture, ordinary
operator replay passed both layouts. The original non-span
disclosure and fold of 9 preserved a valid zero offset for 9/1
through an intervening addition and tick before redisclosure.

Seven malformed or unsupported requests were refused on a separate
survivor replay. They covered a leaf or missing source, an occupied,
negative or extra ID, a full roster and a missing path. Observation
after the single valid admission still showed eight bodies at tick
zero. The reader rejected five independently altered logs covering
the walk pin, reuse owner, child seed, missing folded offset and
field mass. Both fixture lease counts returned to zero.

## Reproduce

Use the [#632 setup](QUIET-EDITS.md#reproduce) with prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release
and contraction off. CUDA used an RTX 3060, driver 617.14. Set
absolute paths for the two build trees, comparison sources and
private directory. Use the matching `frontier_trace.cpp` tool as
`$private/compare`. Keep the extra-field connection, public tickets,
writer, manifests and logs together outside Git. Run one writer at
a time and point psql at that dedicated database.

These runs used the existing #632 `idle` outputs. If needed, run
the [full original matrix](QUIET-EDITS.md#reproduce) once to produce
them. To see the #632 refusals on the unchanged parent, run this
in a clean shell with the matching fixture exports.

```bash
set -euo pipefail
umask 077
cd "$private"
(
  export WORKERS=1 BACKEND=bulk HCP_PUBLICATION=local HCP_SPAN=1 HCP_QUIET_ROSTER=observe
  unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_SPAN_RETAIN HCP_SPAN_REPLACE
  unset HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_CENTRE_STUDY HCP_CONTINUITY
  printf '%s\n' 'group 7 19' 'select 19 . 0 0/1' observe quit |
    "$comparison/study.sh" "$CPU" resume idle/bulk1-local-selective/both.1.v5
)
```

Rebuild `snode_cost` in each tree with this revision. The group
driver's last argument is the corresponding #632 output directory.
Each invocation runs ten processes. The [reader](quiet-groups.awk)
checks both IDs, all command paths, first disclosure seeds, owner
changes, work queues and phase counts. The last loop independently
compares each direct survivor save with the first observation from
the fold-first restart.

```bash
set -euo pipefail
umask 077
cd "$private"
mkdir groups
cd groups
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-groups.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../idle/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-groups.awk" \
  */{19,5}{,-direct,-fold,-direct-survivors,-fold-survivors} > quiet-groups-costs.csv
for path in */; do
  for id in 19 5; do
    ../compare "$path$id-direct-survivors.before" \
      <(awk '{print} /^work /{exit}' "$path$id-fold-survivors") boundary
  done
done
```

No requested matrix cases were skipped. This comparison did not
test multiple new groups at once, arbitrary definition families,
larger slot counts, longer trajectories or continuity extensions.
It leaves motion, priority, precision, production, shared interfaces,
Warm and the V5 format unchanged. Further scope awaits review.
