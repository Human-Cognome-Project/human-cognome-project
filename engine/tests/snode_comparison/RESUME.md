# Run and resume a native SNode study

[Phase 4 handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8043168660)
on [#623](https://github.com/Human-Cognome-Project/human-cognome-project/pull/623)
at `5137f43fa2f34958d489e93eaa7abd6f30c1dd05`. Experimental comparison.
Production and ordinary V5 are unchanged. Phase 5 remains on hold.

## Operator entry point

Use [study.sh](study.sh) for seed, live commands, resume and manager
recovery. It runs the existing C++ exchange driver with selective work,
six slots and wide weights. No reference trajectory or expected roster
is needed. Use the [comparison build](SHARED.md#reproduce), the
`snode_cost` target and its matching `engine-env.sh`. For a first run,
provide an empty, dedicated PostgreSQL database with the Warm schema
and migrations 002 and 003. Keep its connection and all study files
in a private environment. Use one writer at a time.

Set `CPU` to the absolute build directory, `comparison` to this source
directory, `private` to a new directory and `HCP_WARM_TEST_CONNINFO` to
the fixture connection. The seed configures the store. Run it only once.

```bash
set -euo pipefail
umask 077
cd "$private"
export HCP_COVER_PINS="$private/public" HCP_ROSTER_WRITER="$private/writer"
export WORKERS=1 BACKEND=bulk HCP_PUBLICATION=local
unset HCP_CONTINUITY HCP_REVERSE_SOURCES
"$comparison/study.sh" "$CPU" seed
"$comparison/study.sh" "$CPU" start first
```

Wait for `ready`. For example, enter these lines at the study prompt.

```text
tick
add 47
related 5
select 9 . 1 2
tick
observe
checkpoint
quit
```

Start a fresh process with the same store settings. Keep each V5 file
with its standard JSON manifest. The first observation precedes input.

```bash
"$comparison/study.sh" "$CPU" resume first.1.v5 second
```

```text
drop 47
select 9
tick
checkpoint
quit
```

```bash
"$comparison/study.sh" "$CPU" resume second.1.v5
```

Omit the new prefix for a session without saves. This also works
without the writer file. Use a fresh prefix for every writing process.
Checkpoints are numbered from 1. Exit with `quit` or EOF. Neither
implicitly saves. Use `BACKEND=direct` for CPU external arrays or
`BACKEND=cuda WORKERS=2` with the CUDA build. Layouts are `local`
and `stable`. CPU workers are 1 or 2.

| Command | Effect |
|---|---|
| `tick` | Advance once and display the frame. |
| `observe` | Read the same completed frame without advancing. |
| `add ID ...` | Add occurrences of the independent 256-unit leaf. |
| `related ID ...` | Add occurrences of the one-unit definition advertised by base entry 11. |
| `drop ID ...` | Retire the listed additions as a batch. |
| `select 7` or `select 9` | Fold that entry. Append a covering list of paths to disclose parts. |
| `checkpoint` | Resolve the public roster, save V5 and print the filename. |

The fixed base occupies 7, 9, 11 and 13. Two slots remain. Use distinct
positive decimal 64-bit IDs for synthetic public entries. The admission
fixture seeds X from the ID converted to FP32, so large adjacent IDs
can have identical positions. The six possible paths on 7 and 9 are
`.`, `0`, `0/0`, `0/1`, `1` and `2`. Selection must cover the parcels.
The fixture has one root space, eight path cells per slot, four compiled
definitions and 32 field slots. The old narrow-to-wide retry remains
a separate control.

## Manager and recovery

[PublicManager](roster.inc) accepts explicit public declarations and
configured catalogue pins. The fixture adapter names the base as
required. Each requested root must be advertised. Each subordinate path
must match the exact tree after remapping its sample entry number.
The manager rejects conflicting dependency pins and geometry, unifies
repeated roots and asks Toolbox for their existing closure once. Public
selections use aggregate defaults. Private identities, exposure, motion
and history never enter the operation. Unchanged rosters reuse the
current leased recipe.

The two seed roles still occupy the first line of trusted configuration.
The matrix reverses their order at the manager call on the local layout.
The host probe also republishes the leaf alone under another ticket and
a different example ID, then substitutes that catalogue in a union.
It rejects an incomplete tree, an unadvertised root and a conflicting
dependency. The two-source operation remains in the comparison. The
production [single-catalogue gate](../../../kernels/database/warm/shared_manager.cpp#L64)
continues to reject a union.

An extra test exposed an ordering constraint in
[select_composed](../../src/assembly/active_workbench.cpp#L116).
Adding 47 before 5 produced a valid publication followed by a failed
save. The [adapter](live_pin.inc) now supplies the exposure of each
pinned entry by identity, in publication order. The corrected test
saved and reopened on both layouts, retired both additions together
and reopened the base. The failed attempt left its separate public
revision in the test store.

### Interrupt after commit

Before publication the manager records the exact prepared selection
and revision in trusted writer state. After publication it reacquires
that exact head, checks owner, scope and creator, registers the ticket
and clears the intent. The ordinary reader consults only the trusted
publication list. A process interruption in this window can be
reconciled by the writer with no checkpoint input.

```bash
"$comparison/study.sh" "$CPU" recover
```

[The isolated host test](resume-checks.sh) exits with status 86 via
`std::_Exit` immediately after database publication. The host publisher
releases source leases after preparation and owns no live study.
There was one more durable revision, zero leases and no change to the
allowlist, earlier checkpoint or templates. A stale intent failed the
exact-head check. A source-only reader failed before runtime creation.
The first recovery registered the exact intended pair. Repeating it
did nothing. The prior save still opened. Each registration adds 74
bytes. The writer file grows from 37 to 111 bytes while pending.

This is process-exit recovery for a serial publisher. Separate file
renames do not guarantee power-loss durability. An intent with no
committed head blocks a new publication pending inspection. No test
kills a live owner holding unrelated leases. Reconciliation of abandoned
leases, concurrent writers and ticket durability need a store contract.

## What changes on resume

The default is ordinary V5. It restores active poses, reconstructs
work and starts a new local clock with cleared history and no dormant
offsets. The three other diagnostic modes use
[an owner capture](continuity.inc) beside the save. Set
`HCP_CONTINUITY=offsets`, `history` or `both` on **both** processes.
Keep the corresponding `.v5.owner` file private. Ordinary V5 ignores it.

The capture is bound to the packed file digest, which also binds its
manifest. An offset record denotes validity, even for an exact zero.
An absent record is missing. A nonzero organizer displacement is keyed
by its owner, field and ordered cohort of source IDs, ordinals and
weights. The receiver validates all keys against the fresh frame before
one native installation. Subsequent membership edits use the existing
invalidation path. No saved address, queue or tick count is installed.

The tests refused a capture from another save and an invalid cohort
key. Folding immediately after opening 9 produced two valid zero
offsets which survived a restore. After dropping 41 and replacing it
with the base leaf under the same ID, its new pose was (41, 1, 0) and
its shares were 1/1. The other addition retained its 256/256 shares.
Only leaves can be replaced in this fixture. Organizer replacement is
outside that coverage.

## Native comparison

[Measured motion](resume-motion.csv) uses root units. The largest
absolute change in a component of a pairwise vector among the sources
of 3006 is separate from the translation of their unweighted mean
relative to stationary 13. The independent [trace reader](frontier_trace.cpp)
checks source order, ordinals, masses, shares and roles before measuring
drift. No settling or error threshold is imposed.

The first writer folds 9 and saves at tick 6 with 17 and 23 active.
It continues for two more 16-tick segments. The middle process restores,
advances once, reopens 9, retires 17 after eight advances and saves at
local tick 16. It also continues. The final receiver restores 23, advances,
folds 9 and completes 16 ticks. Thus each receiver has its own writer
reference, and the first writer also measures drift inherited by the
survivor. No addition is replayed.

| Extra state | First observation | First advance | Reopen 9 | Retire 17 | First segment peak |
|---|---:|---:|---:|---:|---:|
| None | 0 | 0.0170144 | 0.783218 | 0.0392723 | 0.783218 |
| Offsets | 0 | 0.0170144 | 0.0170144 | 0.00121927 | 0.0170144 |
| History | 0 | 0 | 0.783218 | 0.0398178 | 0.783218 |
| Both | 0 | 0 | 0 | 0 | 1.19209e-7 |

| Extra state | Survivor peak vs own writer | Inherited at restore | Peak vs uninterrupted | Peak mean shift vs uninterrupted |
|---|---:|---:|---:|---:|
| None | 0.00122857 | 0.00211334 | 0.00211334 | 0.0116457 |
| Offsets | 0.00124431 | 0.000171185 | 0.00133300 | 0.000922169 |
| History | 2.38419e-7 | 0.00215149 | 0.00215149 | 0.0115040 |
| Both | 2.38419e-7 | 0 | 1.19209e-7 | 2.38419e-8 |

**Two distinct effects explain the first segment.** The pending
organizer displacement on 7 accounts for the first advance. The
dormant edges of 9/1 and 9/2 account for the jump on reopening.
The capture also retained the edge of 7/0, which this sequence never
reopens. Both kinds of state were sufficient here. The remaining
differences are small FP32 variations. Exact trajectory replay and
a general minimum state for arbitrary graphs are unproven.

The [matrix](resume-study.sh) produced 60 stable/local process pairs
with identical poses and centres across both layouts. All 80 direct
writer-to-receiver comparisons agreed on active poses and exact
relationships before edits. CPU bulk and direct with one and two
workers and actual CUDA with two host workers agreed on the motion
tables. Each receiver evaluated isolated 13 once on first use.
Evaluations were 134 versus 135 in the first segment and 98 versus 99
in the survivor segment. Wake attempts and queued lanes agreed at
731/72 and 525/64 respectively. The first 256-unit admission compiled
the fourth traversal. Its second occurrence shared it. No advance
compiled a kernel or transferred data.

## Durable storage and measured costs

[PostgreSQL 16 row accounting](demand-storage.sql) for the main matrix
showed 40 new six-entry selections at 9,335 live row bytes each and 40
five-entry selections at 9,095 each. Nine tool revisions remained
throughout. This excludes shared tools, indexes, page overhead and WAL.
The allowlist grew from 185 to 6,105 bytes. Lease count was zero after
each backend.

| Bytes | Both additions | Survivor |
|---|---:|---:|
| V5 | 950 | 1,043 |
| Standard manifest | 708 | 708 |
| Standard recovery companion | 1,237 | 1,220 |
| Extra owner file, ordinary V5 | 0 | 0 |
| Offsets only | 155 | 99 |
| History only | 169 | 257 |
| Both | 244 | 276 |

[Process samples](resume-costs.csv) separate acquisition, assembly,
preparation, intent, publication, verification, registration, V5 save,
owner capture, receiver setup, compilation, editing and observation.
Times are milliseconds. The following local-layout samples use both
kinds of state. The first three costs are from the writer. The remaining
columns are from its receiver. Resolve includes manager work. Rebuild
includes runtime, tree, common kernels and initial binding. Owner install
includes a validation read, compilation and installation. Later ticks
are the median of advances 2–32, excluding observations and edits.

| Backend | Assemble | Resolve | V5 | Reconstruct | Rebuild | Owner install | Retire edit | First tick | Later ticks |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Bulk 1 | 0.129 | 46.76 | 12.96 | 0.134 | 626.1 | 43.08 | 0.333 | 37.35 | 0.123 |
| Bulk 2 | 0.150 | 56.11 | 12.48 | 0.153 | 714.3 | 49.26 | 0.357 | 45.20 | 0.140 |
| Direct 1 | 0.134 | 51.30 | 12.20 | 0.144 | 671.6 | 46.33 | 0.333 | 40.21 | 0.128 |
| Direct 2 | 0.130 | 51.78 | 9.68 | 0.148 | 650.6 | 44.07 | 0.371 | 41.10 | 0.132 |
| CUDA | 0.157 | 60.79 | 12.44 | 0.190 | 927.9 | 85.63 | 0.360 | 136.01 | 0.264 |

The main timing pass overlapped some separate regression controls.
I repeated all CUDA variants in isolation to check that timing.
The same receiver measured 0.227 ms for later ticks, 118.76 ms for
the first tick and 67.23 ms for owner installation. All 24 motion
rows matched the earlier run exactly. This repeat added 16 public
revisions, with nine tool revisions and zero leases at exit. The
[additional cost rows](resume-costs.csv) are labeled `cuda2-isolated`.
The samples describe short runs on this host.

## Reproduce the evidence

Use Clang/LLVM 15 Release with contraction off, prepared source
`b689eb9f7526761b42d061f950d49244d478551f` and Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. CUDA used an RTX 3060,
driver 617.14. Set `GPU` to the matching CUDA build. Run the seed
instructions above in a fresh directory. Point psql at that same
dedicated store. Use a separate fresh seed and directory for
[the host and interruption checks](resume-checks.sh).

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o measure
for spec in bulk1 bulk2 direct1 direct2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  WORKERS=${spec: -1} BACKEND=${spec%?} "$comparison/resume-study.sh" "$build" "$spec" ./measure
  psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease'
done
psql -X -f "$comparison/demand-storage.sql"
gawk -f "$comparison/resume-costs.awk" {bulk1,bulk2,direct1,direct2,cuda2}/{local,stable}-{v5,offsets,history,both}.{writer,middle,final}
```

The three CSV suffixes per variant are `first` for the first receiver,
`own` for the survivor against its writer and `continuous` for the
survivor against the first writer. The event columns record 3006
relative component differences. In the separate host directory run
`"$comparison/resume-checks.sh" "$CPU"` with each layout and fresh
output paths. That script deliberately interrupts a host publisher.

[Demand](DEMAND.md), [preassembled](SHARED.md) and [width retry](WIDTH.md)
controls passed CPU bulk 1/2 and CUDA. After the exposure-order fix,
the full four-mode matrix ran again, plus those earlier controls on
bulk 1 and CUDA. Local smoke, scoped CPU engine and geometry checks
passed. Taichi emitted cache-lock warnings during sandboxed CPU checks.
No direct CPU rerun of the earlier controls, GPU worker sweep,
production switch, schema change or V5 extension was attempted.

## Review boundary

This study combines public assembly, selective execution, live edits,
checkpointing and two fresh resumes. The comparison still supplies
the public fixture, single space, fixed capacities, operator and
trusted writer configuration. A production decision is needed on
multi-catalogue manager authorization and durable publication recovery.
Separately, decide whether any study requires continuation of dormant
geometry and pending displacement beyond ordinary pose restore.
