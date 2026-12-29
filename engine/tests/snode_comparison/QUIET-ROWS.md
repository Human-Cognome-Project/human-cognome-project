# How exposure fills the relationship rows

**The same 12 entries used 246 rows folded and 420 with the six
copies opened.** All five root walks were already present. Opening
the eighth copy at 16 lanes ran out of rows with two entry lanes
free. At 17 lanes that same exposure used all 520 rows. The next
folded copy required another 21.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8096169538)
from [#637 at 6766f31b](https://github.com/Human-Cognome-Project/human-cognome-project/commit/6766f31b998fa78739b1ae204f1d1e0070ae8dc2)
· [Selected traces](quiet-rows-trace.txt) · [Counts and costs](quiet-rows-costs.csv)
· [Reproduce](#reproduce) · [Independent rows and field limits](QUIET-FIELDS.md)

## First failure

The [probe](quiet-rows-before.patch) enabled wider quiet runs on #637
and measured the two original allocation paths before changing
refusal handling. Local and stable selective bulk CPU 1 restored the
matching #636 `siblings-five.1.v5` with 17 and 23. Each process
opened one new copy at a time through 37 and admitted 39 folded.
All four [attempts](quiet-rows-trace.txt#L1-L45) exited 1 with
`unexpected capacity refusal`. Their last committed claims, clock,
generation and device audit still matched. The input saves compared
byte for byte. Each process released its lease.

| Layout | Lanes | Request | Required / available | First walk live / proposed after attempt | Launches and syncs | Up / down bytes |
|---|---:|---|---:|---:|---:|---:|
| Local | 16 | Open 39 | 520 / 512 | 10 / 10 | 0 | 0 / 0 |
| Stable | 16 | Open 39 | 520 / 512 | 10 / 10 | 2 | 6160 / 4616 |
| Local | 17 | Add 41 folded | 541 / 520 | 10 / 11 | 0 | 0 / 0 |
| Stable | 17 | Add 41 folded | 541 / 520 | 10 / 11 | 2 | 6528 / 4904 |

No attempt compiled a walk. Both group requests had staged an
eleventh user. Stable packing ran the placement stage and solver
first, changing the scratch result and the direction generator.
Local allocation stopped before placement. The separate verifying
observation is excluded from the attempt counters.

## Copies and exposure

Every start used `HCP_AUTO_WALKS=1` and `HCP_BRANCH_ROOT=3001`,
with the manual override unset. The [six-lane control](quiet-rows-trace.txt#L48-L63)
refused a seventh entry and still ticked. At 12 lanes the
[driver](quiet-rows.sh) sent `group 7 ID` for 25, 27, 29, 31, 33
and 35. In a separate process it followed each admission with
`select ID . 0 0/1`. Both runs ticked once after the batch, observed,
saved, quit and advanced once in a new reader. Both had 54
declarations, walk users 8/1/1/1/1 and masses 298 / 19 on
3006 / 3007. The five initial walks were sufficient throughout.

| Live state | Entries | Bodies | Fields | Sources | Sends | Responses | Used rows |
|---|---:|---:|---:|---:|---:|---:|---:|
| #636 with 17 and 23 | 6 | 9 | 12 | 39 | 39 | 42 | 120 |
| Six folded copies | 12 | 15 | 12 | 81 | 81 | 84 | 246 |
| Six opened copies | 12 | 27 | 24 | 135 | 135 | 150 | 420 |
| Seven opened, 39 folded | 14 | 31 | 26 | 158 | 158 | 175 | 491 |
| Seven opened after retry | 13 | 30 | 26 | 151 | 151 | 168 | 470 |
| Eight opened | 14 | 33 | 28 | 167 | 167 | 186 | 520 |

A folded copy contributed five units to 3006 and two to 3007. Its
response shares were 5/6 and 2/6. Opening it kept the root's claim
and gave fresh claims to the two children. The root supplied four
units to 3006 (4/6). Child 0 supplied one unit to each (1/2).
Descendant 0/1 supplied one to 3007 (1/1). The [native oracle](shared_field.inc)
checks the contributions from the live exposure by occurrence.
The [reader](quiet-rows.awk) also checks each copy's claims and shares.

In the [local selective CPU example](quiet-rows-trace.txt#L180-L202)
35 held its seed at (35, 1, 0). Both descendants requested that
position. The first stopped at X = 35.25 against the root. The
second stopped at X = 35.5 against the first child after two hits.
All 20 configurations checked existing claims, full spans and
FP32 motion against the current field relationships. Subsequent
coordinates could differ.

## Recovery

The [full proposal check](cover_study.inc) counts field sources,
one send per source, contextual receivers and body readings before
staging walk users or preparing spans. For a [local selection](cover_local.inc)
the allocator already knows the exact total from changed lists and
retained lengths. It reports exhaustion there, before placement.
The [observer](quiet_roster.inc) checks the accepted total against
actual packed list lengths. The allocation formula is unchanged.

- **16 lanes.** [Opening 39](quiet-rows-trace.txt#L225-L315) needed
  520 of 512 rows. The operator preserved tick 0, generation 16,
  31 bodies, 26 fields and 14 queued entries. Dropping 25 freed
  50 rows. Opening 39 then took 29, leaving 470 used.
- **17 lanes.** [Adding 41](quiet-rows-trace.txt#L316-L417) needed
  541 of 520. The prior 520-row checkpoint held 66 declarations
  at tick 0, generation 17, 33 bodies and 28 fields. Dropping 25
  let 41 reuse lane 6 with owner 19, still on pin 1. Opening it
  brought use back to 520 at generation 20.

Each refusal kept live/proposed users at 10/10 followed by four
1/1 pairs. The runtime counters were unchanged. The verifying
observation compared the whole device audit, including pending
flags and queue contents, and verified the host clock, generation
and claims. The driver checked the first save byte for byte and
checked for an unexpected second file. Each recovery ticked,
checkpointed and advanced after restart.

For [startup](quiet-rows-trace.txt#L418-L446), the first 17-lane
save with 39 still present was 2,268 bytes. At 16 lanes it exited 1
with `row budget required=520 available=512` after the seven common
compilations and before walk compilation or observation. The save
was intact and the lease count was zero. At 17 lanes it matched its
original writer before input and advanced.

## Storage and transfers

The row bank reserves `384 + 8 × slots` records. Each record has
a packed 32-bit word and a 32-bit weight. Five walk queues use
one word per lane per walk plus six length words. Sizes below are
bytes. The measured root cell includes padding. It excludes
compiled code and temporary host allocations.

| Lanes | Rows | Row bytes | Queues | Cell local / stable | Audit local / stable | Fit read | Display read |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 6 | 432 | 3456 | 144 | 18456 / 20760 | 8644 / 10948 | 1736 | 1088 |
| 12 | 480 | 3840 | 264 | 29640 / 34248 | 12532 / 17140 | 3464 | 1664 |
| 16 | 512 | 4096 | 344 | 37096 / 43240 | 15124 / 21268 | 4616 | 2048 |
| 17 | 520 | 4160 | 364 | 38960 / 45488 | 15772 / 22300 | 4904 | 2144 |

Bulk CPU and CUDA transferred the same bytes for each layout and
operation under both policies. Direct CPU used external arrays and
recorded zero explicit transfers. The table sums uploads over each
batch of edits, including recovery. The last column is the initial
upload in the fresh reader of the resulting save.

| Batch | Accepted edits | Starting upload local / stable | Edit uploads local / stable | Reopen local / stable |
|---|---:|---:|---:|---:|
| Folded | 6 | 7852 / 8048 | 46412 / 36052 | 11260 / 11072 |
| Opened | 12 | 7852 / 8048 | 90664 / 75856 | 14620 / 15008 |
| 16 lanes | 17 | 9388 / 9584 | 163204 / 133800 | 17284 / 17704 |
| 17 lanes | 19 | 9772 / 9968 | 193872 / 161948 | 18796 / 19248 |

The separate exact-fit save reopened with 18,796 / 19,080 bytes.
No tick uploaded data.

## Timings

Median milliseconds across both layouts and policies. Sizing and
common compilation have 44 samples per backend including undersized
starts. Exact installation has four samples and includes compiling
five walks. Each copy or opening column pools 24 accepted edits
from the indicated 12-lane batch.

| Backend | Sizing | Common | Exact install | Walk compile | Folded batch copy | Opened batch copy | Open |
|---|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 22.012 | 569.090 | 223.707 | 159.302 | 0.605 | 0.674 | 0.569 |
| bulk2 | 21.761 | 570.498 | 226.773 | 161.210 | 0.627 | 0.641 | 0.567 |
| direct1 | 22.154 | 567.760 | 222.968 | 158.839 | 0.558 | 0.611 | 0.504 |
| direct2 | 21.963 | 572.493 | 228.812 | 163.276 | 0.530 | 0.590 | 0.514 |
| cuda2 | 21.741 | 466.748 | 298.539 | 112.750 | 0.958 | 1.055 | 0.988 |

The next table uses four samples per column and backend. Refusal
time covers the request through the guard, before verification.
Retry times measure native edits after removal of 25. Every tick
was the first in its process, so these timings include first use.

| Backend | Folded tick | Opened tick | Refuse selection | Retry selection | Refuse group | Retry group | Open 41 | Exact restart tick |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 47.764 | 47.808 | 0.313 | 0.667 | 0.448 | 0.851 | 0.749 | 47.620 |
| bulk2 | 48.980 | 48.563 | 0.307 | 0.642 | 0.446 | 0.856 | 0.760 | 48.676 |
| direct1 | 48.069 | 47.546 | 0.318 | 0.604 | 0.413 | 0.725 | 0.640 | 47.901 |
| direct2 | 48.764 | 49.258 | 0.327 | 0.674 | 0.459 | 0.738 | 0.634 | 48.507 |
| cuda2 | 174.251 | 137.111 | 0.349 | 1.194 | 0.478 | 1.218 | 1.314 | 138.166 |

## Evidence and decision

All 20 combinations ran across local/stable, selective/all and
bulk CPU 1/2, direct CPU 1/2 and actual CUDA 2. Each included ten
successful readers and one expected undersized exit. The separate
diagnostic probe, pilot and six-lane regressions are excluded.
[CSV](quiet-rows-costs.csv) times are medians. Counts and bytes are
totals. The first word of a batch label identifies the driver log.
`retry` covers the operations after the refusal.

| Phase | Calls | XYZ pairs | Compiles | Launches | Syncs | Up bytes | Down bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| Restore, sizing, runtime (each) | 220 | 0 | 0 | 0 | 0 | 0 | 0 |
| Tree | 220 | 0 | 0 | 0 | 220 | 0 | 0 |
| Common | 220 | 0 | 1540 | 0 | 0 | 0 | 0 |
| Install | 200 | 42540 | 1000 | 800 | 800 | 1468032 | 474432 |
| Edit | 1080 | 241660 | 0 | 4320 | 4320 | 5410848 | 2808000 |
| Row refusal | 40 | 0 | 0 | 0 | 0 | 0 | 0 |
| Tick | 200 | 68040 | 0 | 1600 | 1600 | 0 | 474432 |
| Display | 1920 | 0 | 0 | 1920 | 1920 | 0 | 2204928 |
| Audit | 1920 | 0 | 0 | 1920 | 1920 | 0 | 19611072 |
| Resolve, save (each) | 120 | 0 | 0 | 0 | 0 | 0 | 0 |

All 200 first observations matched writer poses and the identity
ledger before input. Rebuilt centres differed in 180 comparisons.
The largest absolute component deviation from a fresh weighted mean
was 2.543 × 10⁻⁶. No centre flags appeared. The minimum gap over
352,240 unordered XYZ pairs was zero. The reader rejected 20 altered
traces covering sizing, shares, claims, dispatch, saves and recovery.
The prior [fixed](quiet-budget.sh) and [automatic](quiet-auto.sh)
six-lane sequences and readers passed again on local selective bulk
CPU 1. Separate direct invocations rejected 12-lane spans both outside
the quiet comparison and with automatic sizing disabled. Both fixture
lease tables were empty at shutdown.

**Recommendation for review.** Budget relationship rows separately
from entry lanes in the next comparison. Each additional lane here
buys eight rows. A folded occurrence needs 21 and an opened one
needs 50, with the same traversal set. At the exact fit, three
lanes and four field slots were still free. The comparison retains
the existing formula, six-lane default and five-walk audit bound.
No production, shared API, Warm, ordinary V5 or precision changes.

## Reproduce

Follow the [#637 setup](QUIET-AUTO.md#reproduce). Keep the extra-field
database, matching private writer, trusted tickets, comparator and
#636 `budget` directory with its V5 saves, manifests and writer logs.
Use fresh prefixes, a single writer and the same private exports.
Prepared source `b689eb9f7526761b42d061f950d49244d478551f`, Taichi
tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, LLVM/Clang 15
Release, contraction off. CUDA used an RTX 3060 with driver 617.14.

For the first failure alone, use a separate checkout of
`6766f31b998fa78739b1ae204f1d1e0070ae8dc2`. Set `probe` to the
absolute path of [the diagnostic patch](quiet-rows-before.patch)
from this revision. Point `comparison` and `CPU` at the separate
comparison source directory and build. Run these Bash commands in that checkout.

```bash
set -euo pipefail
umask 077
git apply --unidiff-zero "$probe"
cmake --build "$CPU" -j2 --target snode_cost
cd "$private"
set -- "$CPU" 1 bulk local selective rows-before ./compare
source "$comparison/quiet-session.sh"
here=$comparison
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS
export HCP_BRANCH_ROOT=3001 HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1
for layout in local stable;do
 export HCP_PUBLICATION=$layout
 log=budget/bulk1-$layout-selective/siblings-five
 save=$log.1.v5
 cp "$save" "$out/$layout.prior"
 for slots in 16 17; do
  export HCP_COVER_SLOTS=$slots
  log=${save%.1.v5}
  resume "$layout-$slots" resume "$save"
  grep -Fx "frontier=1 slots=$slots" "$log"
  for id in 25 27 29 31 33 35 37 39; do
   send "group 7 $id"
   if [[ $slots == 16 && $id == 39 ]]; then break; fi
   send "select $id . 0 0/1"
  done
  if [[ $slots == 16 ]]; then request='select 39 . 0 0/1'; else request='group 7 41'; fi
  printf '%s\n' "$request" >&"$writer"
  cat <&"$reader" >> "$log"
  rc=0
  wait "$pid" || rc=$?
  trap - EXIT
  echo "$layout-$slots exit=$rc"
  grep -E '^(needed=|failure |snode comparison:|preserved )' "$log"
  cmp "$save" "$out/$layout.prior"
  test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
 done
done
```

For the revised run use a clean shell and the comparison source
and builds at this revision. The [driver](quiet-rows.sh) sources
[quiet-session.sh](quiet-session.sh), starts with its six-lane
default, then sets `HCP_COVER_SLOTS` before each wider batch.
[study.sh](study.sh) carries this setting through the selective
launcher only for automatic quiet runs. The driver verifies the
effective slot count for both policies.

```bash
set -euo pipefail
umask 077
for build in "$CPU" "$GPU"; do
  cmake --build "$build" -j2 --target snode_cost
done
cd "$private"
mkdir rows
cd rows
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
 build=$CPU
 if [[ $spec == cuda2 ]];then build=$GPU; fi
 for layout in local stable;do
  for policy in selective all;do
   p=$spec-$layout-$policy
   "$comparison/quiet-rows.sh" "$build" "${spec: -1}" "${spec%?}" "$layout" "$policy" "$p" \
     ../compare "../budget/$p"
   leases=$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')
   echo "checked $p leases=$leases"
   [[ $leases == 0 ]]
  done
 done
done
LC_ALL=C gawk -f "$comparison/quiet-rows.awk" \
  */six */{folded,opened,selection,group}{,-check} */short */exact > quiet-rows-costs.csv
awk -F, '
  NF!=14 || $1!=1 || $2!=0 || $4!=-1 || $5!=0 || $7!=0 { exit 1 }
  $3==0 { changed++ }
  $9>writer { writer=$9 }
  $10>reader { reader=$10 }
  END { print NR, changed, writer, reader }
' */*.boundary
```
