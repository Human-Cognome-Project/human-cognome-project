# Six entries and five root definitions

**An idle walk still occupies a slot.** With the default four slots,
a study with four live entries and three active definitions
refused a fourth distinct root because its cache was full.
Saving alone did not free the slot. The same request succeeded in a fresh process restored from
that save. With five slots the six entries and all five root
definitions could operate together.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095110554)
on [#635 at 9d82a5f7](https://github.com/Human-Cognome-Project/human-cognome-project/commit/9d82a5f7b7bcd7bc2421c2580a3bb03c3621dfc4)
· [Native traces](quiet-budget-trace.txt) · [Phase costs](quiet-budget-costs.csv)
· [Reproduction](#reproduce) · [Follow-up on automatic sizing](QUIET-AUTO.md).

## Where the unchanged operator stopped

The original local selective bulk CPU 1 executable exited with status
1 and `snode comparison: definition budget` in all six fresh processes.
The [original traces](quiet-budget-trace.txt#L3-L70) cover both #635
starting exposures and the reverse order from #632. Each process
matched its writer before input. None wrote a new checkpoint.

| Start | Commands through failure | Live entries before admission | Active roots requested | Cached before request |
|---|---|---:|---:|---:|
| #635 siblings or nested | `add 17` | 5 | 5 | 4 |
| Same | `drop 23` then `add 17` | 4 | 4 | 4 |
| #632 both | `branch 21` | 5 | 5 | 4 |
| Same | `drop 17` then `branch 21` | 4 | 4 | 4 |

The original walk allocation loop cleared proposed counts before
it reached the missing pin. In the first case it visited 17 before
23. The process exited before reporting staged counts. The
maintainer's detached probe observed the resulting discrepancy.
The trace shows the last committed roster and the first failed request.

The [comparison session](cover_study.inc) now checks the union of
cached pins and requested root revisions across the complete candidate
before it stages counts or compiles a walk. On exhaustion the
interactive operator reports a refusal and accepts another command.
The guard checks live and proposed counts, cache length and runtime
counters. A separate observation checks the clock, generation, claims
and every audit byte including pending flags and queue contents.
The [driver](quiet-budget.sh) compares the last V5 file byte for byte
and checks that no extra save appeared.

## Recovery at four slots

Both starting exposures for `add 17` with 23 present left live/proposed counts
at 2/2, 1/1, 1/1 and 1/1. The five queued lanes and eight bodies
survived. `group 23 25` then reused the fourth traversal, with a fresh
owner in lane 5. `select 25 . 0 1` exposed both children. The study
advanced, saved 20 declarations with four roots, restarted and
advanced again. Entry 23 kept its own exposure of the root and child 1.
In the reverse case, refusing `branch 21` left the study able to tick
with 17 present.

Dropping the last user of 3001 or 3011 left pin 4 cached with
0/0 users and an empty queue. Admission of the alternate definition
failed before and after checkpointing the four remaining entries.
Their save contained 14 declarations and three roots. Restart compiled
only those three walks, leaving room to compile either 3011 for 17
or 3001 for 21. Both restored studies advanced. The separate local selective bulk CPU 1
[#632 control](QUIET-EDITS.md#remove-17-advance-then-reuse-its-walk)
also exercised reusing the original leaf walk without restarting.

## Five walks in six lanes

`HCP_FIVE_WALKS=1` opts into five traversal slots for this quiet
comparison. The default remains four. The original three walks
belong to 3000, 3003 and 3010. Entry 23 uses 3001 and entries 17
and 27 use 3011. Each restart compiled the distinct live roots.
Only the first `add 17` in this sequence compiled a walk during an
edit. The [manager](roster.inc) resolved the actual declarations at
each save.

| Stage | Lane / pin / owner for 23 | Lane / pin / owner for the leaf | Declarations | 3006 / 3007 mass |
|---|---|---|---:|---:|
| Restore #635 | 4 / 4 / 1 | Absent | 17 | 12 / 7 |
| Add 17 | 4 / 4 / 1 | 5 / 5 / 2 | 18 | 268 / 7 |
| Restore with 17 | 5 / 5 / 1 | 4 / 4 / 1 | 18 | 268 / 7 |
| Drop 17 | 5 / 5 / 1 | Absent | 17 | 12 / 7 |
| Add 27 | 5 / 5 / 1 | 4 / 4 / 3 | 18 | 268 / 7 |
| Restore with 27 | 4 / 4 / 1 | 5 / 5 / 1 | 18 | 268 / 7 |

Immediately after removing 17, the queue for pin 4 was empty and
pin 5 still held 23. The next tick launched walks 1, 2, 3 and 5.
The observer rejected a synthetic stale launch for pin 4.
Entry 27 then reused pin 4 without compiling and held a fresh
claim. On restart it moved to pin 5. Each five-root publication
resolved ten tools. Entry 23 supplied one unit to 3006 from its root
and one each to 3007 from its root and 23/1 throughout.

| Advance | Lanes visited | Source rows | Response rows | Walk launches | Total launches and syncs |
|---|---:|---:|---:|---:|---:|
| First with 17 or restored with either leaf | 6 | 39 | 42 | 5 | 8 |
| After dropping 17, selective | 4 | 36 | 39 | 4 | 7 |
| After dropping 17, all | 5 | 37 | 40 | 4 | 7 |
| After adding 27, selective | 5 | 38 | 41 | 5 | 8 |
| After adding 27, all | 6 | 39 | 42 | 5 | 8 |

Each process compiled seven common kernels. In total, installations
compiled 1,380 walks and edits compiled 100. No tick compiled a walk.
Each accepted installation or edit used four launches and four
synchronizations. The refused edit itself compiled, launched,
synchronized and transferred nothing. Its verifying observation
used the usual separate display and audit calls. The field checks
use declared contributions and the actual pending work. Tick
checks use FP32 requests, immediate parent carry and fitted XYZ
positions. Later trajectories can differ.

## Storage and transfers

The [native queues](cover_native.inc) have six 32-bit lane words per
pin and one length per pin plus an unused index zero. The observer
reads the lanes and only the indexed lengths. Sizes are in bytes.

| Quantity | Four slots | Five slots |
|---|---:|---:|
| Queue and length payload | 116 | 144 |
| Queue portion of audit | 112 | 140 |
| Local audit | 8616 | 8644 |
| Stable audit | 10920 | 10948 |
| Local tree root cell | 18424 | 18456 |
| Stable tree root cell | 20728 | 20760 |

The reported root cell includes layout padding. It excludes compiled
code and other runtime allocations. Each bulk CPU and CUDA fit read
back 1,736 bytes. Display read 1,088 bytes per observation, plus the
audit above. No tick uploaded data. Direct CPU used external arrays
and recorded zero explicit transfers.

| Upload in bytes | Local | Stable |
|---|---:|---:|
| Restore #635 survivors at either capacity | 5324 | 5452 |
| Group 25, then select both children | 4424, 3372 | 3312, 3308 |
| Restore with 23 and 25 | 6100 | 6344 |
| Restore #632 with 17 | 4856 | 4936 |
| Drop 23, restore three roots, add 17 | 3620, 4632, 3508 | 2464, 4692, 2708 |
| Reverse order, drop 17, restore three roots, branch 21 | 3508, 4632, 4056 | 2360, 4652, 3208 |
| Add 17 as fifth root | 3752 | 2728 |
| Restore with 17 or 27 | 5548 | 5744 |
| Drop 17, then reuse with 27 | 3848, 3896 | 2388, 2424 |

## Timings

Median synchronized milliseconds across local/stable and selective/all
for each backend and starting save. The four-slot refusal and the
five-slot admission both request 17 from the same saved frame.
Compilation is included in the admission request. The first tick
includes first use in the process. The idle tick follows removal of
17 in the next process. The last tick follows admission of 27 there.

| Backend | Start | Refuse 17 | Admit 17 | Compile leaf | First tick | Idle leaf tick | Admit 27 | Edit 27 | Tick with 27 |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | siblings | 9.204 | 39.453 | 30.444 | 49.044 | 0.264 | 9.628 | 0.552 | 0.279 |
| bulk1 | nested | 8.941 | 38.197 | 29.072 | 48.061 | 0.254 | 9.072 | 0.516 | 0.295 |
| bulk2 | siblings | 9.695 | 39.591 | 29.493 | 49.673 | 0.259 | 9.283 | 0.545 | 0.258 |
| bulk2 | nested | 9.299 | 40.052 | 30.071 | 50.126 | 0.251 | 9.605 | 0.571 | 0.279 |
| direct1 | siblings | 9.116 | 39.720 | 29.694 | 47.738 | 0.236 | 8.850 | 0.472 | 0.254 |
| direct1 | nested | 8.594 | 40.540 | 29.703 | 50.074 | 0.255 | 9.225 | 0.510 | 0.250 |
| direct2 | siblings | 9.513 | 38.480 | 29.286 | 48.146 | 0.312 | 9.732 | 0.512 | 0.233 |
| direct2 | nested | 9.541 | 37.921 | 28.381 | 47.708 | 0.192 | 8.489 | 0.457 | 0.209 |
| cuda2 | siblings | 8.329 | 31.222 | 21.867 | 173.245 | 0.732 | 8.999 | 0.814 | 0.650 |
| cuda2 | nested | 9.224 | 32.021 | 21.708 | 139.348 | 0.708 | 9.827 | 0.834 | 0.610 |

Reusing the compiled walk removed the compile cost. The request for
27 still acquired the public leaf because it was the first `add` in
the restarted process. The edit column isolates the native edit from
that acquisition. The [CSV](quiet-budget-costs.csv) separates the
other phases. `idle-reject-0` and `idle-reject-1` bracket the
survivor save in the same process. The second `add 17` used the
already acquired leaf. Both `branch 21` requests checked their public
sources again. Request timings end before observation. The short
sequences do not measure steady throughput.

## Evidence and decision

The [driver](quiet-budget.sh) ran 17 processes for each of 20
configurations, with both #635 starts and one common reverse case.
Each configuration crossed local or stable layout with selective or
all dispatch on bulk CPU 1/2, direct CPU 1/2 or CUDA 2.
All 340 pre-input comparisons matched. All 180 refusals preserved the
study and the last checkpoint. The 180 publications comprised 60
three-root survivor saves, 40 four-root continuation saves and 80
five-root saves. The 340 installations, 320 accepted edits and 360
ticks gave 10,180, 9,800 and 12,960 unordered XYZ pair checks
respectively. Minimum surface gap across all 32,940 pairs was zero.
No centre flags or unexpected failures occurred. The local selective
bulk CPU 1 pilot, original exits and separate controls are excluded.

Both fixture lease tables were empty at shutdown.
The [reader](quiet-budget.awk) rejected twelve altered logs covering
counts, queues, ownership, compilation, preservation, storage,
declarations and launches. All requested configurations ran.
Larger rosters, other definition sets and longer runs remain open.

For this fixed fixture, sizing from the five authorized roots would
cover both admission orders without eviction. Separating active
dispatch slots from cached code could address idle retention, but
four active slots would still fall short when all five roots are live.
Eviction and sizing policy remain open for review. Production, shared
interfaces, FP32 motion, Warm and ordinary V5 remain unchanged.

## Reproduce

Use the [#635 setup](QUIET-BRANCH.md#reproduce) with the same
extra-field database, trusted tickets, writer and comparison tool.
Keep the #635 `branch` and #632 `idle` directories with their writer
logs, manifests and V5 files. Use a private directory, fresh output
prefixes and a single writer. Prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release,
contraction off. CUDA ran on the RTX 3060 with driver 617.14.

For the original failure, use the unchanged #635 CPU binary and
comparison scripts. The following Bash commands consume the first
observation before sending each request. The reverse case is common
to both variants.

```bash
set -euo pipefail
umask 077
cd "$private"
set -- "$CPU" 1 bulk local selective budget-before ./compare
source "$comparison/quiet-session.sh"
here=$comparison
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS
export HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_BRANCH_ROOT=3001
p=bulk1-local-selective
for x in siblings nested both; do
  for mode in live idle; do
    log="branch/$p/$x-drop"
    id=23
    request='add 17'
    if [[ $x == both ]]; then log="idle/$p/both"; id=17; request='branch 21'; fi
    resume "$x-$mode" resume "$log.1.v5" "$out/$x-$mode"
    if [[ $mode == idle ]]; then send "drop $id"; fi
    printf '%s\n' "$request" >&"$writer"
    cat <&"$reader" >> "$log"
    rc=0
    wait "$pid" || rc=$?
    trap - EXIT
    grep -F 'snode comparison: definition budget' "$log"
    [[ $rc == 1 && ! -e "$log.1.v5" ]]
  done
done
```

For the new comparison, rebuild the two trees at this revision
and run in a clean shell with the same private exports.

```bash
set -euo pipefail
umask 077
for build in "$CPU" "$GPU"; do
  cmake --build "$build" -j2 --target snode_cost
done
cd "$private"
mkdir budget
cd budget
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-budget.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../branch/$p" "../idle/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-budget.awk" \
  */{siblings,nested}-{live,continued,idle,restored,five,reuse,survivors} \
  */reverse-{live,idle,restored} > quiet-budget-costs.csv
cd ../branch
LC_ALL=C gawk -f "$comparison/quiet-branch.awk" \
  */{siblings,nested}{,-reuse,-drop,-survivors} | cmp - "$comparison/quiet-branch-costs.csv"
```

### Correction to the #635 tick subtotal

The previous counting script carried a tick label into later process
installations. The [updated reader](quiet-branch.awk) pairs each
`fit ... claims=N` with the completing phase and checks `N(N−1)/2`
per phase in each file. Across the retained 40 sequences the six ticks
covered 12, 12, 11, 11, 8 and 8 bodies, or 298 pairs per sequence.
The corrected tick count is **11,920**. The other phases account for
7,400 installation and 11,000 edit pairs. The total remains 30,320.
Reading the original logs reproduced the #635 timing CSV byte for
byte. Separate changes to an installation, edit and tick claim count
all failed the new checks.
