# On-demand public roster assembly

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8042558146)
on [#622](https://github.com/Human-Cognome-Project/human-cognome-project/pull/622)
at `f9455e1f2aa659c41e39e43b6d7abaa0c1dbfc42`. Experimental native
comparison. Production and V5 are unchanged. Pause for PoC review.

**The study can choose its roster after startup.** The same two source
publications produced a save with 17 and 23, a later save with only 23
from that pair, and a separate outcome with 47. The first observation
of every fresh receiver matched the writer's active poses and exact
relationships before any command. No addition or retirement was replayed.

## Manager and authority

[Seeding](live_pin.inc) publishes the original public base and the
independent public leaf 3011 with direct membership in the same revision
of 3006. The leaf catalogue has its own example identity. The harness
waits for the running base to report ready before sending occurrence
numbers. All occurrence identities and declarations used here are
synthetic and explicitly public.

The first unsupported operation in the **existing shared API** is
selecting roots advertised by two different tickets. The host-only
`catalogue-probe` acquired both sources and submitted their union to
[SharedManager::publish_selection](../../../kernels/database/warm/shared_manager.cpp#L65).
It rejected the leaf absent from the base after one pinned read and
zero publications. Ordinary `publish` accepts a complete public bundle
and can resolve supplied bodies against existing heads. It gives the
caller no multi-catalogue exact-root parameter.

The [comparison manager](roster.inc) exercises the existing lower-level
exact-root path under a bounded two-source authorization check.

1. The owner passes public occurrence IDs, paths and exact definition
   references at a checkpoint request. The single-level adapter rejects
   other scopes and roots outside the delegated prefix. The manager
   compares these declarations with its current leased recipe. An
   unchanged request reuses the ticket and lease, even across a new
   exposure. The measured repeats use unchanged motion and exposure.
2. On a miss, acquire both configured public heads through SharedManager.
   Require each base declaration, permit new identities only for the
   advertised leaf, check common dependency revisions and gather
   geometry from the sources. Deduplicate root pins, preserving every
   occurrence and path. Build a public structure with aggregate defaults.
   Poses, active exposure, history and dispatch state stay with the owner.
3. [Toolbox::prepare](../../../kernels/database/warm/toolbox.cpp#L196)
   follows the exact stored roots, parents and memberships, resolving
   repeated references once. The manager supplies no tool bodies.
   Publish under a fresh selection so earlier saves remain acquirable.
   Register the returned exact pair with the trusted public allowlist,
   reacquire it and verify the declarations. The live adapter checks
   tool bodies and applies active exposures for V5. Temporary source
   leases release after assembly. The cached lease lasts until replacement
   or exit. Its release does not delete the revision.
4. A fresh process reads V5 and its standard JSON manifest, uses
   `saved.catalogue` to request a configured ticket, and acquires that
   exact head. The [V5 reader](../../../tools/viewport/native/live_restart_packed.inc#L401)
   requires the same catalogue and recipe for this composed study.
   The [store](../../../kernels/database/warm/toolbox.cpp#L763) checks
   the requested revision and epochs before leasing. An absent ticket
   cannot authorize itself. The final read-only receiver has no writer
   configuration.

This test extends the trusted store configuration by one opaque ticket
per successful publication. It retains no roster lookup table, edit
journal or separate checkpoint record. The comparison assumes one
trusted writer, an isolated public store and retained exact heads.
Reuse is local to the current leased recipe. Independent runs publish
new selections even for equivalent rosters.

## Native study and refusal

[The script](demand-restart.sh) exercises both stable and local layouts
on CPU bulk and direct with one and two workers and actual CUDA. The
[oracle](shared_field.inc) walks the declared leaves to their nearest
active ancestors, counts the repeated branch ordinals separately and
checks both definition and membership participation. Native tick and
edit checks retain source order, shares, roles, divisors, queues and
sorted release validation.

| Event | Mass of 3006 | Sources | Late definition mass |
|---|---:|---:|---:|
| Mixed base at tick 3 | 11 | 6 | absent |
| Add 17, advance and save | 267 | 7 | 256 |
| Add 23 from the same pin | 523 | 8 | 512 |
| Fold 9, advance and save both | 523 | 6 | 512 |
| Restore, advance and reopen 9 | 523 | 8 | 512 |
| Retire only 17 at local tick 8 | 267 | 7 | 256 |
| Restore 23 and fold 9 again | 267 | 5 | 256 |

Each addition reads two shares of 256/256, divisor 512. The first
addition compiles the fourth traversal. The second reuses it. At the
second admission the two x positions were 17.083660 and 23. Their
definition centre was 20.041830 and the membership centre 20.040844.
Both reached 20.041336 on the next tick. Distinct occurrence IDs and
credits survived the coincident poses. A separate writer admitted 5
and 47 after startup, dropped 5 and saved. Its fresh receiver recovered
47 alone alongside the base.

With both additions committed, the test injected a stale expected
revision for source two after the base remained available. Warm refused
the acquisition before preparation or publication. The writer checked
the same tick, generation, claims, dispatch counts and byte-for-byte
diagnostics, including pending work. The harness checked digests of
the earlier save, templates and authorization file, and absence of a
second save. It retried the checkpoint in the same process with the
correct source and later reopened the earlier one-addition save.
A separate restore with only the original source permissions refused
before runtime creation. The correct allowlist restored the same file.

[35 layout comparisons](demand-layouts.csv) agreed on poses and centres.
For [motion against uninterrupted execution](demand-motion.csv), align
each 16-tick segment at its own saved boundary and compare relationships
in root units. Entry 13 stays at (80, 0, 0). The reader reports the
largest pairwise component change within 3006 and the unweighted mean
shift of its sources against 13.

| Segment | Peak internal change | Peak mean shift | Evaluations, continuous / restored |
|---|---:|---:|---:|
| Both present through retirement | 0.783218 | 0.197778 | 134 / 135 |
| Survivor through the next edit | 0.002113 | 0.011646 | 98 / 99 |

The first writer saved local tick 6 with eight active bodies, seven
pending, eight dirty fields and three dormant offsets. The receiver
rebuilt the queues at local tick zero with eight pending, nine dirty,
cleared organizer history and no dormant offsets. On reopening 9 the
continuous study retained x offsets −0.783218 for 9/1 and 9/2. The
receiver started them at 9. The next save held nine bodies at local
tick 16. Its fresh receiver matched that save, including the absence
of 17. The second segment starts with the earlier trajectory difference
against the uninterrupted control. Each restart evaluated isolated 13
once on first use. No settling criterion was applied.

## Storage and lifetime

[Store query](demand-storage.sql) on PostgreSQL 16, one revision per
selection. The byte count sums live composite rows including the head,
projections and epoch usage. It excludes indexes, page overhead, WAL,
dead rows and shared tool storage.

| Public recipe | Live rows | Row bytes | V5 bytes | Manifest | Recovery companion |
|---|---:|---:|---:|---:|---:|
| One extra occurrence at tick 4 | 55 | 9,095 | 1,042 | 708 | 1,220 |
| Both at tick 6 | 57 | 9,335 | 950 | 708 | 1,237 |
| Survivor at tick 16 | 55 | 9,095 | 1,043 | 708 | 1,220 |
| Alternate at tick 5 | 55 | 9,095 | 1,042 | 708 | 1,220 |

V5 size follows active exposure. The two-addition save has 9 folded.
The receiver directory for both principal restores omitted recovery
companions. Retain the manifest and publication authorization as long
as their saves are needed. The trusted allowlist grew by 74 bytes per
new selection. Twenty repeat saves reused their current revision and
template. Across the matrix, bundle revisions grew from 2 to 42 and
bundle-definition rows from 10 to 370. Tool revisions stayed at nine.
All new Warm selections used aggregate defaults. Lease count was zero
after every backend.

During development a wrong comparison argument closed the output pipe
while the receiver was finishing, leaving one lease in a separate
disposable pilot store. The harness now drains the receiver on failed
checks. Forcing a comparator failure with `/bin/false` verified zero
leases before and after in another fixture. The aborted pilot was left
intact. Both test servers were stopped. Abrupt process death and orphan
reconciliation remain outside this normal-exit test.

## Costs

Local layout samples in milliseconds. Resolution includes source
acquisition, structural assembly, exact-root preparation, publication,
registration and verification. Save measures the V5 adapter separately.
The [publication table](demand-publication.csv) lists all 60 saves.
Blank fields on a hit denote skipped manager work.

| Two-addition save | Assemble | Prepare | Publish | Resolve total | V5 | Repeat resolve | Repeat V5 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Bulk 1 | 0.147 | 6.53 | 10.92 | 53.40 | 19.58 | 0.025 | 3.72 |
| Bulk 2 | 0.140 | 5.64 | 12.49 | 53.69 | 12.59 | 0.027 | 3.50 |
| Direct 1 | 0.151 | 6.93 | 15.04 | 64.27 | 12.93 | 0.029 | 3.98 |
| Direct 2 | 0.145 | 6.31 | 11.69 | 55.85 | 11.55 | 0.026 | 4.19 |
| CUDA | 0.129 | 6.37 | 10.79 | 51.43 | 9.22 | 0.027 | 3.13 |

The first two columns below are writer edits. The remaining columns
cover the fresh receiver of both occurrences. Rebuild sums runtime,
tree, common kernels and initial binding. Later ticks are the median
of ticks 2–16. All ticks had zero compilation, uploads and downloads.

| Backend | Add 17 | Add 23 | Acquire | Reconstruct | Rebuild | Drop 17 | First tick | Later ticks |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Bulk 1 | 60.40 | 0.392 | 12.44 | 0.149 | 678.92 | 0.337 | 42.35 | 0.132 |
| Bulk 2 | 60.66 | 0.378 | 12.99 | 0.153 | 691.72 | 0.332 | 48.06 | 0.125 |
| Direct 1 | 66.36 | 0.506 | 12.97 | 0.173 | 678.36 | 0.308 | 41.32 | 0.140 |
| Direct 2 | 59.47 | 0.348 | 12.53 | 0.153 | 676.94 | 0.295 | 41.69 | 0.137 |
| CUDA | 46.83 | 0.565 | 12.79 | 0.154 | 846.56 | 0.449 | 128.25 | 0.235 |

[Per-process costs](demand-runtime.csv) separate compilation within
initial binding and first admission, late pin acquisition, observation
and audit. Restore includes file reading, acquisition and reconstruction.
Launch and synchronization counts cover advances. The rows follow the
script's process labels. `original` checks the earlier save, `middle`
continues with both, `final` continues with the survivor, `alt` and
`alternate` write and read the other outcome, and `live` runs without
restart. These short samples exclude process startup.

## Reproduce

Use [the comparison build](SHARED.md#reproduce), prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release,
contraction off, RTX 3060 driver 617.14. Configure a new private Warm
database with schema and migrations 002 and 003. Point the fixture
connection and psql's normal environment at that isolated database.
Keep all authorization, checkpoint and log files private. Seed once.

```bash
set -euo pipefail
umask 077
cd "$private"
unset HCP_SHARED_FIELD HCP_WIDE_ROWS HCP_NESTED_START HCP_RESPONSE_CASE
export HCP_DEMAND=1 HCP_COVER_PINS="$private/authority" HCP_ROSTER_WRITER="$private/writer"
source "$CPU/engine-env.sh"
HCP_SEED_LATE=256 "$CPU/snode_cost" 1 exchange seed
"$CPU/snode_cost" 1 exchange catalogue-probe
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
for spec in bulk1 bulk2 direct1 direct2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  bash "$comparison/demand-restart.sh" "$build/snode_cost" "${spec: -1}" "${spec%?}" "study-$spec" ./compare
  psql -X -Atc 'SELECT count(*) FROM warm_toolbox.bundle_lease'
done
psql -X -f "$comparison/demand-storage.sql"
unset HCP_DEMAND HCP_ROSTER_WRITER
```

With their own original stores and settings the [width retry](WIDTH.md),
[preassembled control](SHARED.md), capacity and exchange scripts passed
on CPU bulk 1/2 and CUDA, including sorted retirement and refusal checks.

## PoC decision

The same execution path now admits repeated public definitions, shares
one traversal, advances selectively, changes exposure, saves a newly
chosen roster and continues across two restarts. The comparison still
supplies the public fixture, a single root space, one kind of late leaf,
a fixed six-slot layout, commands and an independent observer. The
width-change test remains a separate control.

The smallest integration step is a cache-manager operation accepting
multiple authorized, pinned catalogues and a public declaration set,
with exact dependency conflict checks and issuance of a recoverable
ticket. Decide how the host durably authorizes that ticket across
processes. The test's serial file append and database commit are separate.
A crash between them can leave an unregistered publication. Cross-writer
reuse, lease recovery, arbitrary live graphs and private rosters remain
open. No production switch or retirement is proposed here.
