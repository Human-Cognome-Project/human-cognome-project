# Changing a quiet roster

**All 20 configurations resumed the expected work and completed both
restarts.** The two additions differ at 7/0/1. Adding 17 leaves it
off the notice list. The fitted shift of 7/0 then causes it to
evaluate. Admitting 5 directly notifies it while 7/0 stays still.
No requested operation was unsupported in the live comparison.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8071011770)
on [#630](https://github.com/Human-Cognome-Project/human-cognome-project/commit/066ec02ec928891e9fa3e815d22b16d2ddc08557).
See the [selected native trace](quiet-trace.txt), [phase medians](quiet-costs.csv)
and [reproduction commands](#reproduce). The [follow-up](QUIET-EDITS.md)
branches twice from the second save to check removal of the last
user of a traversal and admission on an occupied span.

## From quiet to the first two advances

Each configuration used two fresh processes with 9 first, default
placement, 13 at (0.5, 0, 0) and the additional 3007 field. The
[driver](quiet-roster.sh) waits for observed zero pending bodies,
advances once and observes again. In all 40 starts the last pending
work cleared on tick 10. The four queues stayed empty through tick
11. The X positions of 7, 7/0, 7/0/1, 9, 11 and 13 stayed at
0.75, 1, 0, 0.25, −0.25 and 0.5, with Y and Z zero. The last
selective fit of 7/0 on tick 10 reported sleeping 13 as a blocker.

The [declaration check](shared_field.inc) charges each direct leaf
to its nearest exposed ancestor. It verifies source identity, ordinal,
mass, and each numerator and denominator against the pinned bundle.
The shares below apply while each occurrence is live. A dash means
there is no response row in that field.

| Occurrence | 3006 (mU) | 3007 (mV) |
|---|---:|---:|
| 7 | 4/6 | — |
| 7/0 | 1/2 | 1/2 |
| 7/0/1 | — | 1/1 |
| 9 | 5/6 | 2/6 |
| 11 and 5, each | 1/1 | 1/1 |
| 13 | — | — |
| 17 | 256/256 | — |

The quiet masses were 11 and 5. Edits preserved every survivor's pose
and claim, consumed no tick and evaluated nobody. The [audit](quiet_roster.inc)
compares the actual patch notice cells with the added bodies and the
readers of fields whose ordered sources changed. It checks pending
bits including retained work. The native queue readback groups bodies
by entry and traversal. For example, an invitation to 7/0 shares a
lane with 7 and 7/0/1. Queue order and pin numbers can change.

| Live command | mU / mV | Direct edit notices | First selective evaluation |
|---|---|---|---|
| `add 17` | 267 / 5 | 7, 7/0, 9, 11, 17 | Direct five plus 7/0/1 |
| `related 5` from quiet | 12 / 6 | 5, 7, 7/0, 7/0/1, 9, 11 | Same six |
| `related 5` after two advances with 17 | 268 / 6 | 5, 7, 7/0, 7/0/1, 9, 11, 17 | Same seven |
| `drop 5` after restore | 267 / 5 | 7, 7/0, 7/0/1, 9, 11, 17 | These six plus 13 from restore |

* **17** entered at (17, 1, 0). Its two 256-weight rows give divisor
  512. On tick 12, 7/0 requested (5.08149242, 0.279012471, 0)
  and fit at (5.08149242, 0.279012442, 0). Its child received
  (+4.08149242, +0.279012442, 0) once and requested
  (4.35927010, 0.279012442, 0). The next carry was
  (+3.62795353, +0.230881214, 0). Both advances left six pending
  bodies on four lanes, with two history contributions each.
* **5** entered at (5, 1, 0) using 11's walk. On tick 12 it fit
  against 7/0 at (1.17593002, 0.177619368, 0). It alone moved.
  Both advances had zero carry into 7/0/1 and zero history
  contributions. Six bodies were pending after the first and none
  after the second.

For each tick [check_tick](cover_study.inc) reconstructs dispatch,
the FP32 row sum, raw target, nearest exposed parent's fitted
displacement, relative organizer history and next wake. The fit
and published poses agreed. The [span check](span_session.inc)
measured every XYZ pair including sleepers. Across 740 fits there
were 13,080 pair gaps, including 9,680 on 580 advances. The minimum
was zero. No refusal or violated relationship occurred.

## Two restarts

After the second advance with 17 the driver admits 5, advances,
observes and checkpoints at tick 14. The manager resolves six
entries, four roots, ten tools and sixteen declarations. The new
process restores ordinary V5 and its manifest. Before sending any
command the driver compares its first observation with the last
saved frame via [frontier_trace boundary](frontier_trace.cpp).

All 40 comparisons matched exposures, XYZ poses and source and
response ledgers by identity, including ordinals, weights and roles.
Rebuilt centres differed at both boundaries. Each restore starts
a new tick-zero frame with all live bodies pending. The comparison
does not require continuous numerical history or identical future
motion.

Dropping 5 before the first advance kept 17 and 11. The latter
still used the walk it had shared with 5. No claim, field source,
response or pending lane retained 5. The next tick evaluated all
seven including 13, which stayed at (0.5, 0, 0) and went back to
sleep. The second checkpoint had five entries and fifteen
declarations. After restoring that checkpoint, 17 survived and 5
remained absent through the next advance. Both advances ended with
six pending bodies on four lanes.

## Numerical controls

In all 20 extra-field strict processes the first stop was the
weighted centre observation of mS after six committed ticks
(exit 1). Only the opt-in live study records finite shared-field
residuals beyond the unchanged bound on XYZ. Organizer, mass and
nonfinite failures remain fatal. Neither observer feeds a reference
value back. All 40 live starts flagged only mS on X, before any edit.

| Tick | Signed error | Bound |
|---:|---:|---:|
| 6 | −7.41332769e−7 | 2.01428463e−7 |
| 7 | −1.78813934e−7 | 1.27990333e−7 |

On the original upper-neighbour seed, local selective bulk CPU 1
and CUDA 2 still stopped strictly after tick 5. The separate
[#630 observer](CENTRES.md) reached 38 with flags at 5, 6 and 9.
The [ordinary operator replay](span-operator.sh) passed both layouts
on these backends, including its negative boundary tests.

## Device work and host costs

The readback includes native lane visit stamps, evaluation bits,
pending bits and queue contents. The table gives visited lanes /
evaluated bodies / response rows. Row counts expand the evaluated
bodies against the checked ledger on the host. Wake attempts and
history counts are also host reconstructions. They do not measure
device instructions.

| Advance | Selective | All |
|---|---:|---:|
| Idle | 0 / 0 / 0 | 4 / 6 / 29 |
| First and second after 17 | 4 / 6 / 30 | 5 / 7 / 31 |
| First and second after 5 alone | 4 / 6 / 31 | 5 / 7 / 32 |
| Both additions | 5 / 7 / 33 | 6 / 8 / 34 |
| After drop and after final restore | 5 / 7 / 31 | 5 / 7 / 31 |

Each process compiled seven common kernels and either three fresh
or four restored walks. Only 17 added a walk during editing. The
two uses of 5 and the removal compiled none. Initial installation
and edits each made four launches and four syncs. Every tick made
six launches and syncs before 17, seven with 17, even when the
queues were empty. No tick compiled a kernel or uploaded data.

| Phase | Bulk and CUDA upload bytes, local / stable | Readback bytes |
|---|---:|---:|
| Initial | 4616 / 4588 | 3848 |
| Add 17 | 3476 / 2708 | 3848 |
| Related 5 alone | 3820 / 2820 | 3848 |
| Related 5 with 17 | 4000 / 2864 | 3848 |
| Restore both, initial | 5108 / 5272 | 1736 |
| Drop 5 | 3828 / 2600 | 1736 |
| Restore survivor, initial | 4856 / 4936 | 1736 |

The fit readback per tick was also 3848 bytes in the fresh
processes with the child trace and 1736 on ordinary restore.
Each of 920 observations added two single-launch synchronized
reads, 1088 bytes for display and 8616 local or 10920 stable for
audit. Direct CPU uses external arrays and recorded zero explicit
transfer bytes. It still produced and checked the diagnostics.
Manager resolve, save and restore had no native launches or
transfers. Restored installation is a separate phase above.

Median milliseconds over both layouts and policies follow.
The [full table](quiet-costs.csv) includes sample counts. Times
are synchronized wall times including fit diagnostics and trace
formatting within each phase. Observe and audit are timed separately.
These measurements do not isolate GPU execution or establish
throughput. The first advance in each restored process includes first-use
costs.

| Backend | Compile 17 | Edit 17 incl. compile | Next tick | Second tick | Edit 5 alone | Tick after drop | Survivor tick |
|---|---:|---:|---:|---:|---:|---:|---:|
| Bulk 1 | 30.617 | 31.441 | 7.504 | 0.274 | 0.553 | 38.420 | 38.253 |
| Bulk 2 | 31.484 | 32.417 | 7.320 | 0.255 | 0.611 | 38.633 | 39.374 |
| Direct 1 | 30.483 | 31.322 | 6.899 | 0.237 | 0.488 | 37.674 | 37.870 |
| Direct 2 | 32.076 | 32.763 | 7.183 | 0.214 | 0.487 | 39.802 | 38.943 |
| CUDA 2 | 22.563 | 23.617 | 19.420 | 0.611 | 0.834 | 163.424 | 119.081 |

`late` measures the separate manager acquisition on the first
addition of either kind. The
`related` and `combined` phases admit 5 alone and with 17.
`start-tick` pools all pre-edit ticks including startup and idle.
Process peak RSS ranged from 106,560 to 110,364 KiB on CPU and
266,068 to 286,416 KiB with CUDA. RSS includes the runtime and
compiler and does not measure device memory.

## Reproduce

Use [the span build](SPAN.md#reproduce) with this comparison,
prepared source `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15,
Release and contraction off. CUDA used an RTX 3060, driver 617.14.
Set absolute paths for `CPU`, `GPU`, `comparison` and a private
working directory `private`. Use the [extra-field seed](CENTRES.md#reproduce)
once on a dedicated empty Warm fixture with schema and migrations
002 and 003. If already seeded, reuse its private connection,
public tickets and writer state and skip the seed command.
Point psql at the same database. Run with one writer.

```bash
set -euo pipefail
umask 077
cd "$private"
export HCP_WARM_TEST_CONNINFO="$extra_connection"
export HCP_COVER_PINS="$private/public" HCP_ROSTER_WRITER="$private/writer"
unset HCP_STUDY HCP_SHARED_FIELD HCP_CENTRE_STUDY HCP_QUIET_ROSTER HCP_SPAN
HCP_SEED_MV=1 "$comparison/study.sh" "$CPU" seed
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
mkdir quiet
cd quiet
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
LC_ALL=C gawk -f "$comparison/quiet-roster.awk" */{related,add,both,survivor} > quiet-costs.csv
```

The driver records a separate strict window, then enables
`HCP_QUIET_ROSTER=observe` for the four live sessions. A failed
observation or refusal stops the driver and leaves its logs and
completed checkpoints in place. The [reader](quiet-roster.awk)
checks the observed transitions without choosing an edit tick.
Changing one notice, removing the first carry after 17, injecting
a negative gap or adding a stale source after removal each failed
on a separate copy of the logs.

No combinations in the requested matrix were skipped. Other
exposures, admission orders, retention, replacement, forced
refusals in this sequence and longer trajectories were unrun.
Keep this result scoped to the fixture pending review. No change
to placement, priority, motion, precision, production, Warm or V5.
