# Last-user removal and blocked admission

**Both edits committed on #631.** Its optional audit incorrectly
required every cached traversal to have a live user and every new
occurrence to occupy its requested seed. The correction is confined
to the native comparison. Placement, dispatch policy, FP32 motion,
production, Warm and ordinary V5 are unchanged.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8072133538)
from [#631 at 3b5cbbbe](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3b5cbbbefd00717d98d800ed152b1f279a137109).
See the [before and after traces](quiet-edits-trace.txt),
[phase costs](quiet-edits-costs.csv) and [commands](#reproduce).
The [whole group study](QUIET-GROUPS.md) uses the same survivor
to exercise a new nested occurrence and independent disclosure.

## Two independent stops

On the unchanged parent, bulk CPU 1, local, selective, I resumed
the original second save twice with its private tickets and extra
field. Both initial observations matched the writer. Each command
ran before the first tick in its own process. Both printed
`refused=0`, reached generation 2 at local tick zero, published the
changed roster and exited 1 during observation.

| Command | 3006 / 3007 | Minimum XYZ surface gap | Audit stop |
|---|---:|---:|---|
| `drop 17` | 11 / 5 | 1.38240186e−6 | `unused walk` |
| `add 16` | 523 / 5 | 6.03824896e−9 | `admission seed` |

A refused fit would preserve the previous claims, clocks, queues
and diagnostic bytes. A wrong accepted pose, overlap or stale
dispatch would fail a relationship check. Neither occurred here.
The [audit](quiet_roster.inc) now checks live counts including
zero, and compares the admission request with the seed and the
publication with the accepted fit.

## Remove 17, advance, then reuse its walk

Removing 17 released owner 1. The remaining six bodies retained
their claims and poses. The direct notices went to 7, 7/0, 9 and
11. Work from the first restored observation also kept 7/0/1 and
13 pending. There was no live lane, claim, source, response or
queued work for 17. The fourth queue was empty through the next
advance. The four cached definitions had **2, 1, 1, 0 users**.
Only the first three walks launched.

After that advance, `add 23` admitted (23, 1, 0) unchanged. The
same lane 4 and pin 4 now belonged to owner 3. The old ticket
remained invalid. Entry 23 appeared in queue 4 and its walk
launched once on the next tick without recompilation. Masses
returned to 267 / 5. The manager checkpointed the five entries
after this same-process advance at tick 2. A new process restored
the saved frame and advanced with 23, with 17 absent throughout.

## Preserve a fitted admission

Starting again from the original survivor, the requested position
of 16 was (16, 1, 0). Its distance to 17 at
(16.0397949, 0.943897963, 0) was about 0.0688, below the 0.25
minimum. The native claim trace identified 17 as the blocker.
The accepted position (16, 1, −0.240351677) cleared all other
spans. The independent observer checks the seed conflict, blocker,
surviving poses and claims, accepted publication and every XYZ gap.
The offset is an observation. The regression permits another valid
fit. The [free request check](span_session.inc) still applies.

This time the driver saved **before advancing**. The two 256-unit
entries shared pin 4. The first restored observation matched both
positions by identity even though 16 and 17 exchanged physical
slots. The next advance evaluated all eight bodies. In the selected
trace they requested the same new point for 16 and 17. Entry 16
took it and 17 cleared 16.

The [driver](quiet-roster.sh) checks each first observation
against the writer before sending input. Boundary comparisons use
exposure, poses, field sources, ordinals, response roles and
weights. Ordinary restart rebuilds centres and pending work.
The two detached negative controls give the dispatch checker a
spurious launch for the idle walk and the publication checker the
blocked seed instead of the fit. Neither reaches the device.

## Matrix and cost

The full regression crossed local and stable publication, selective
and all-loaded evaluation, bulk and direct CPU with one or two
workers, and actual CUDA with two host workers. All 20 configurations
completed. No case in this matrix was skipped.

* The [original sequence](QUIET.md) still passed its 40 restart
  comparisons, free admissions and 13,080 pair checks. Each strict
  control stopped at the mS observation after tick 6. The separate
  live observer flagged X on ticks 6 and 7 in each fresh start.
* The new branches passed 80 comparisons before input, including
  40 from the two new saves. All 4,800 pair gaps across 220 fits
  were nonnegative, including 1,700 gaps on 80 advances. No
  additional centre flags, failed relationships or refusals occurred.
  Both negative controls rejected their inputs in every configuration.

The [native session](cover_study.inc) records walk launches, device
queue membership, visit stamps and evaluation bits. The observer
expands response counts from the live ledger. Each advance also
launches the solve, acceptance and gathering kernels.

| Advance | Walk launches | Selective lanes / evaluations / rows | All lanes / evaluations / rows |
|---|---:|---:|---:|
| No 17 | 3 | 4 / 6 / 29 | 4 / 6 / 29 |
| 23 in same process | 4 | 4 / 6 / 30 | 5 / 7 / 31 |
| Restored 23 | 4 | 5 / 7 / 31 | 5 / 7 / 31 |
| Restored 16 and 17 | 4 | 6 / 8 / 33 | 6 / 8 / 33 |

Each of the 80 new processes compiled seven common kernels and four walks.
No edit or tick compiled anything. The restored installation and
each edit used four launches and four synchronizations. Bulk CPU
and CUDA transferred the following bytes. Tick uploads were zero.
The fit readback was 1,736 bytes per installation, edit or tick.
Display and audit added 1,088 and 8,616 local or 10,920 stable
bytes per observation. Direct CPU used external arrays and recorded
zero explicit transfer bytes.

| Upload | Local | Stable |
|---|---:|---:|
| Restore seven bodies | 4856 | 4936 |
| Remove 17 | 3508 | 2360 |
| Admit 23 | 3556 | 2388 |
| Admit 16 | 3832 | 2744 |
| Restore eight bodies | 5044 | 5192 |

Median synchronized phase times in milliseconds follow. The
[full table](quiet-edits-costs.csv) includes compilation, separate
manager acquisition (`late`), resolve, save, restore, observation
and audit. The four advance columns correspond to `reuse-tick1`,
`reuse-tick2`, `reused-tick1` and `fitted-tick1`. They include
first use and diagnostic fit readback. Each backend has four observations per edit and per named
advance. These wall times include startup effects.

| Backend | Drop 17 | Tick | Add 23 | Tick | Add 16 | Tick restored 23 | Tick restored 16 |
|---|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 0.545 | 32.795 | 0.653 | 7.293 | 0.599 | 39.534 | 39.647 |
| bulk2 | 0.523 | 31.535 | 0.633 | 7.539 | 0.642 | 39.829 | 39.548 |
| direct1 | 0.420 | 31.477 | 0.516 | 7.191 | 0.531 | 37.482 | 38.021 |
| direct2 | 0.419 | 31.299 | 0.459 | 7.317 | 0.497 | 38.515 | 38.661 |
| cuda2 | 1.020 | 99.863 | 1.129 | 19.032 | 1.034 | 117.554 | 118.136 |

This study covers the specified admissions and one traversal's
last-user transition. Other placements, simultaneous admissions,
larger rosters and long continuations were unrun. No change to
defaults or expansion beyond the fixture is proposed.

## Reproduce

Use [the #631 build and extra-field fixture](QUIET.md#reproduce)
with prepared source `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Clang/LLVM 15 Release and contraction off. CUDA used an RTX 3060,
driver 617.14. Retain the same private Warm connection, tickets,
writer, V5 manifests and comparison tool. Run serially. Use fresh
output directories. Keep all of these private files outside Git.

For the two original stops use the unchanged #631 build and
its `quiet` output. Each status should be 1. Check the error text
to distinguish the audit stops from another failure.

```bash
set -euo pipefail
umask 077
cd "$private"
mkdir before
(
  export WORKERS=1 BACKEND=bulk HCP_PUBLICATION=local HCP_SPAN=1 HCP_QUIET_ROSTER=observe
  unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_SPAN_RETAIN HCP_SPAN_REPLACE
  unset HCP_SPAN_PROBES HCP_RIGID_CONTROL HCP_CENTRE_STUDY HCP_CONTINUITY
  prior=quiet/bulk1-local-selective
  for edit in 'drop 17' 'add 16'; do
    f=before/${edit% *}
    rc=0
    printf '%s\n' "$edit" observe quit |
      "$comparison/study.sh" "$CPU" resume "$prior/both.1.v5" > "$f" 2>&1 || rc=$?
    echo "$rc" > "$f.status"
    tail -1 "$f"
    awk '{print} /^work /{exit}' "$f" > "$f.first"
    ./compare "$prior/survivor.before" "$f.first" boundary
  done
)
```

With this revision rebuild `snode_cost` in each tree. The optional
eighth argument to the driver points at an existing #631 writer
directory. This rechecks the strict window and runs the two new
branches without repeating the quiet sequence. With the final build,
all four boundary results from the original bulk CPU 1 save matched
the corresponding results from the fresh regression.

```bash
cd "$private"
"$comparison/quiet-roster.sh" "$CPU" 1 bulk local selective replay ./compare quiet/bulk1-local-selective
gawk -f "$comparison/quiet-edits.awk" replay/{reuse,reused,blocked,fitted}
```

For the full regression below, the driver runs the original
sequence as well and branches from each newly written second save.
Run with the same exported variables and psql connection as #631.

```bash
cd "$private"
mkdir idle
cd idle
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      "$comparison/quiet-roster.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$spec-$layout-$policy" ../compare
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-roster.awk" */{related,add,both,survivor} > original.csv
LC_ALL=C gawk -f "$comparison/quiet-edits.awk" */{reuse,reused,blocked,fitted} > quiet-edits-costs.csv
```

The [reader](quiet-edits.awk) checks the fixture's commands, queue
membership, launches, compilation, ownership and admission evidence.
As a separate check it rejected copies with a fourth launch during
the first reuse tick or a printed position of (16, 1, 0) on the
blocked edit. The measurements exclude the parent stops, pilot
runs and separate replay of the original save.
