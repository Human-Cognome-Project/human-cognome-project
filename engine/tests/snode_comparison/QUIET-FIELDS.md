# Independent row capacity and the 32-field limit

**Opening 45 exhausted fields even when all 670 relationship rows
fit.** The operator reported 34 required and 32 available. It kept
the folded copy live. Removing 25 released two fields and let 45
open in the same session. This held with 17 lanes and 670 rows and
with the default 672 rows at 36 lanes.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8097226370)
from [#638 at fe08a279](https://github.com/Human-Cognome-Project/human-cognome-project/commit/fe08a279b74a02a374db9dc2e8f500864a76894f)
· [Native traces](quiet-fields-trace.txt) · [Phase counts and costs](quiet-fields-costs.csv)
· [Reproduce](#reproduce)

## First failure

On [unchanged #638](quiet-fields-trace.txt#L1-L55), local and stable
selective bulk CPU 1 each exited 1 with `unexpected capacity refusal`.
Both had just checkpointed 45 folded at tick 0, generation 22.
The only timing printed for the failed selection was for the
candidate copy. The saved bytes were unchanged and the lease table
was empty after each exit.

A [separate instrumented replay](quiet-fields-trace.txt#L56-L115)
checked the state that the original exit did not report.
Both layouts retained 40 body claims, 32 field claims, 17 queued
entries, the clock and generation and the full committed audit.
The first walk stayed at 13 live and 13 proposed users. No walk
count, placement direction or placement result changed. There were
zero compiles, launches, synchronizations or explicit transfers
before the verifying observation. Both processes then took the
original exit.

## The two capacity checks

- [Row capacity](cover_native.inc) accepts `HCP_COVER_ROWS` only in
  the automatic quiet comparison. The entire decimal input must
  parse to an integer from 1 through 2,047. The upper bound comes
  from the 11-bit packed address. Unset capacity remains
  `384 + 8 × slots` and the default six lanes still give 432 rows.
- [Full proposals](cover_study.inc) check the projected field count
  before rank assignment or walk staging. [Local selection](cover_local.inc)
  counts retained ranks after closure plus distinct newly active
  keys before binding any new rank. The operator handles field
  exhaustion specifically. Other `Full` failures retain their prior
  handling. The [last-send marker](cover_frontier.inc) still uses
  `F = 32`. Neither the field width nor the send encoding changed.

Each batch restored its own matching #636 `siblings-five.1.v5`
with entries 17 and 23. For each odd ID starting at 25, the driver
sent `group 7 ID`, then `select ID . 0 0/1` unless the series ended
folded. The local tick stayed at zero through all edits. Five
authorized roots compiled on installation. Copies reused pin 1.

## Row limits at fixed lanes

Only the final operation refused at each short size. At exact size
the same operation succeeded including placement. Each retry below
followed `drop 25` and used the original short capacity.

| Lanes | Final operation | Used before | Short / exact | Exact fields | Exact bodies | Rows after successful retry |
|---:|---|---:|---:|---:|---:|---:|
| 16 | [Open 39](quiet-fields-trace.txt#L134-L263) | 491 | 519 / 520 | 28 | 33 | 470 |
| 17 | [Admit 41 folded](quiet-fields-trace.txt#L264-L381) | 520 | 540 / 541 | 28 | 34 | 491 |
| 17 | [Open 41](quiet-fields-trace.txt#L382-L511) | 541 | 569 / 570 | 30 | 36 | 520 |

At 570 rows the 36 exposed bodies occupied 15 entries with 72
declarations and 30 fields. Their tick visited 15 lanes and 72 paths,
with 183 sources, 183 sends and 204 responses. The field masses were 313 / 25.
The 541-row folded admission used 174 sources, 174 sends and 193
responses. The difference was 29 rows for the newly exposed parts.

### The same 520-row save

The [#638 exact-fit save](quiet-fields-trace.txt#L668-L697) still
contained 2,268 bytes after an exit 1 at 16 lanes and 519 rows.
Startup reported `row budget required=520 available=519` after
common compilation. It released the lease. At 520 rows the same
file opened at 16 lanes and matched the original writer before
input. Compared with the [17-lane start](QUIET-ROWS.md#recovery),
the identity comparison, entries, queues, work and tick launch
counts matched. The tick used 14 lanes, 66 paths, 167 sources and
186 responses in each case.

## Field recovery

| Stage | Entries | Declarations | Bodies | Fields | Rows | Users of first walk |
|---|---:|---:|---:|---:|---:|---:|
| Open through 43 | 16 | 78 | 39 | 32 | 620 | 12 |
| Add 45 folded and save | 17 | 84 | 40 | 32 | 641 | 13 |
| Open 45, requested | 17 | 84 | 42 | 34 | 670 | 13 |
| After refusal | 17 | 84 | 40 | 32 | 641 | 13 |
| Drop 25 | 16 | 78 | 37 | 30 | 591 | 12 |
| Retry opening 45 | 16 | 78 | 39 | 32 | 620 | 12 |

The requested 670-row total in this table is derived from the folded
state plus the 29-row exposure delta. Both allocators stopped at
the field check. On retry, the [17-lane example](quiet-fields-trace.txt#L586-L651)
kept 45 at (45, 1, 0). Both descendants requested that position.
The first stopped at X = 45.25 against 45. The next stopped at
45.5 against 45/0 after two hits. The root kept its claim. The
new claims split five units to 3006 across the root and child 0,
and two to 3007 across 0 and 0/1. The final masses were 318 / 27.
The [36-lane run](quiet-fields-trace.txt#L512-L585) and
[stable examples](quiet-fields-trace.txt#L698-L758) reached the
same roster and work counts.

Each row or field refusal checked the placement generator and
live/proposed counts before the verifying reads. A separate display
and audit checked the clock, generation, body and field claims,
pending flags and queues. The driver compared the prior checkpoint
byte for byte and verified that no extra save appeared. Each batch
then advanced, published only live declarations, restarted in a
new process and advanced again.

## Storage and transfers

A row reserves one 32-bit packed word and one 32-bit weight.
Each single-row increase at fixed lanes added eight bytes to the
root cell and eight bytes per audit in both layouts. Measured sizes
below are bytes. Root cells include padding and exclude compiled
code, runtime overhead and temporary host catalogues.

| Lanes | Rows | Row bytes | Root cell local / stable | Audit local / stable | Display | Fit |
|---:|---:|---:|---:|---:|---:|---:|
| 6 | 432 | 3456 | 18456 / 20760 | 8644 / 10948 | 1088 | 1736 |
| 16 | 519 | 4152 | 37152 / 43296 | 15180 / 21324 | 2048 | 4616 |
| 16 | 520 | 4160 | 37160 / 43304 | 15188 / 21332 | 2048 | 4616 |
| 17 (#638) | 520 | 4160 | 38960 / 45488 | 15772 / 22300 | 2144 | 4904 |
| 17 | 540 | 4320 | 39120 / 45648 | 15932 / 22460 | 2144 | 4904 |
| 17 | 541 | 4328 | 39128 / 45656 | 15940 / 22468 | 2144 | 4904 |
| 17 | 569 | 4552 | 39352 / 45880 | 16164 / 22692 | 2144 | 4904 |
| 17 | 570 | 4560 | 39360 / 45888 | 16172 / 22700 | 2144 | 4904 |
| 17 | 670 | 5360 | 40160 / 46688 | 16972 / 23500 | 2144 | 4904 |
| 36 | 672 | 5376 | 74376 / 88200 | 28084 / 41908 | 3968 | 10376 |

Bulk CPU and CUDA used the same explicit transfers by layout
and operation. Direct CPU reported zero explicit transfers. The
next table gives upload bytes as local / stable. Edit totals
include drops and retries. No tick uploaded data.

| Row capacity | Install six entries | All accepted edits | Reopen after batch |
|---:|---:|---:|---:|
| 519 | 9388 / 9584 | 163204 / 133800 | 17284 / 17704 |
| 520 | 9388 / 9584 | 151744 / 132120 | 18412 / 18864 |
| 540 | 9772 / 9968 | 184072 / 153936 | 18236 / 18592 |
| 541 | 9772 / 9968 | 171324 / 150264 | 19364 / 19752 |
| 569 | 9772 / 9968 | 193280 / 158820 | 18796 / 19248 |
| 570 | 9772 / 9968 | 180816 / 156912 | 19924 / 20408 |
| 670 | 9772 / 9968 | 242488 / 195468 | 21052 / 21568 |
| 672 | 17068 / 17264 | 410296 / 363276 | 28348 / 28864 |

Reopening the original #638 save on 16 lanes uploaded 18,412 /
18,696 bytes, down from 18,796 / 19,080 at 17. The new 520-row
batch saved after advancing once. The original exact-fit save
predated the first tick.

## Timings

Medians in milliseconds across both layouts and dispatch policies.
Each refusal time covers the request through the guard. Accepted
times cover the native edit including synchronized placement.
The CSV separates verification display and audit calls. Each
cell below has four samples.

| Backend | Refuse 519 | Open 39 at 520 | Refuse 540 | Admit 41 at 541 | Refuse 569 | Open 41 at 570 |
|---|---:|---:|---:|---:|---:|---:|
| bulk1 | 0.323 | 0.742 | 0.418 | 0.828 | 0.339 | 0.719 |
| bulk2 | 0.332 | 0.725 | 0.480 | 0.864 | 0.342 | 0.680 |
| direct1 | 0.353 | 0.670 | 0.503 | 0.803 | 0.327 | 0.676 |
| direct2 | 0.321 | 0.600 | 0.415 | 0.773 | 0.415 | 0.708 |
| cuda2 | 0.332 | 1.244 | 0.416 | 1.292 | 0.339 | 1.297 |

The two field runs differ in both lanes and rows. Each tick is
the first in its process and includes first-use costs.

| Backend | Refuse 670 | Refuse 672 | Retry 670 | Retry 672 | Tick 670 | Tick 672 |
|---|---:|---:|---:|---:|---:|---:|
| bulk1 | 0.261 | 0.241 | 0.812 | 0.767 | 47.213 | 47.881 |
| bulk2 | 0.242 | 0.257 | 0.738 | 0.726 | 48.966 | 48.419 |
| direct1 | 0.262 | 0.242 | 0.672 | 0.740 | 46.636 | 46.888 |
| direct2 | 0.239 | 0.246 | 0.660 | 0.662 | 48.342 | 48.438 |
| cuda2 | 0.251 | 0.259 | 1.355 | 1.690 | 172.423 | 172.784 |

Sizing and common compilation pool 76 starts per backend including
the 519-row startup refusals. The other columns use the four
successful 16-lane starts from the #638 checkpoint. Installation
includes compilation of the five walks.

| Backend | Size walks | Common | Install | Walk compile | Tick |
|---|---:|---:|---:|---:|---:|
| bulk1 | 21.537 | 558.061 | 220.825 | 157.368 | 46.593 |
| bulk2 | 21.628 | 560.197 | 223.844 | 159.526 | 50.275 |
| direct1 | 21.588 | 559.238 | 222.056 | 158.855 | 46.903 |
| direct2 | 21.855 | 558.915 | 224.054 | 159.743 | 47.409 |
| cuda2 | 21.648 | 470.646 | 289.324 | 109.745 | 137.819 |

## Evidence and decision

The [reader](quiet-rows.awk) checks the prescribed command order,
counts, first claims, shares, dispatch and publication for each
process. The [CSV](quiet-fields-costs.csv) groups by backend and
operation. Counts and bytes are totals. A label such as
`r520-exact-select` isolates the selection reaching the precise
budget. `retry` covers the drop and subsequent edit. `verify`
isolates the two reads after each refusal.

All 20 configurations ran across local/stable, selective/all
and bulk CPU 1/2, direct CPU 1/2 and actual CUDA 2. Each started
19 processes. One intentionally failed on startup, 18 matched
their writers by identity before input and 13 saves were published.
The original failures, diagnostic reruns, input controls and
regressions are excluded from the table.

| Phase | Calls | XYZ pairs | Compiles | Launches | Syncs | Up bytes | Down bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| Restore | 380 | 0 | 0 | 0 | 0 | 0 | 0 |
| Size walks | 380 | 0 | 0 | 0 | 0 | 0 | 0 |
| Runtime | 380 | 0 | 0 | 0 | 0 | 0 | 0 |
| Tree | 380 | 0 | 0 | 0 | 380 | 0 | 0 |
| Common | 380 | 0 | 2660 | 0 | 0 | 0 | 0 |
| Install | 360 | 109620 | 1800 | 1440 | 1440 | 3274752 | 1135296 |
| Accepted edits | 3020 | 907140 | 0 | 12080 | 12080 | 18850920 | 10282272 |
| Refusals | 100 | 0 | 0 | 0 | 0 | 0 | 0 |
| Verify display | 100 | 0 | 0 | 100 | 100 | 0 | 149376 |
| Verify audit | 100 | 0 | 0 | 100 | 100 | 0 | 1345296 |
| Tick | 360 | 196440 | 0 | 2880 | 2880 | 0 | 1135296 |
| Other displays | 4520 | 0 | 0 | 4520 | 4520 | 0 | 6415872 |
| Other audits | 4520 | 0 | 0 | 4520 | 4520 | 0 | 57745152 |
| Resolve | 260 | 0 | 0 | 0 | 0 | 0 | 0 |
| Save | 260 | 0 | 0 | 0 | 0 | 0 | 0 |

All 60 row refusals and 40 field refusals recovered. The 20
undersized starts left intact saves and no leases. The minimum
clearance over 1,213,200 XYZ pairs was zero. Rebuilding centres on
ordinary V5 restart gave at least one coordinate difference at
340 of 360 boundaries. The largest absolute component error
against a fresh weighted mean was 3.815 × 10⁻⁶. No centre flags appeared.
Motion checks used live contributions, full spans, first claims
and FP32 publication. Later poses could differ.

The [input controls](quiet-fields-controls.sh) rejected ten invalid
values, including empty input, zero, signs, whitespace, trailing
text, 2,048 and integer overflow. Runs outside the automatic quiet
scope or with a manual walk override failed. Counts 1 and 119
passed input validation. Installation then reported that the
starting frame requires 120 rows. [Counts 120 and 2,047](quiet-fields-trace.txt#L795-L804)
restored and advanced.
The default-row and fixed-walk regressions passed again on local
selective bulk CPU 1. The extended reader reproduced the #638 CSV
from retained logs and rejected 25 altered traces. Both lease
tables were empty at shutdown.

**Recommendation for review.** Keep the independent setting as an
experimental control. It isolates row costs at fixed lane count and
shows that more rows alone cannot admit the two new fields. The
study leaves field capacity, general sizing policy, the five-walk
audit bound, production, shared APIs, Warm and ordinary V5 unchanged.

## Reproduce

Use the [#638 fixture](QUIET-ROWS.md#reproduce) with its private
extra-field database, matching writer, trusted tickets, manifests,
logs, comparator and ordinary V5 files. Keep the #636 `budget`
and #638 `rows` directories together. Use fresh output names and
a single writer. Prepared source `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, LLVM/Clang
15 Release, contraction off. CUDA ran on an RTX 3060, driver 617.14.

### First exit

Start in a separate checkout of #638 at
`fe08a279b74a02a374db9dc2e8f500864a76894f`. Use that comparison
source directory and its CPU build. The first run used the unchanged
binary. For the second, apply the [diagnostic patch](quiet-fields-before.patch)
to that checkout with `git apply`, rebuild and repeat with
`output=fields-probe` in a clean shell. The probe adds a read-only
observation and counters to the original failure path.

```bash
set -euo pipefail
umask 077
cmake --build "$CPU" -j2 --target snode_cost
cd "$private"
output=${output:-fields-before}
set -- "$CPU" 1 bulk local selective "$output" ./compare
source "$comparison/quiet-session.sh"
here=$comparison
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS HCP_COVER_ROWS
export HCP_BRANCH_ROOT=3001 HCP_QUIET_ROSTER=observe HCP_STUDY=1 HCP_AUTO_WALKS=1 HCP_COVER_SLOTS=36
for layout in local stable; do
  export HCP_PUBLICATION=$layout
  log=budget/bulk1-$layout-selective/siblings-five
  resume "$layout" resume "$log.1.v5" "$out/$layout"
  for id in {25..43..2}; do
    send "group 7 $id"
    send "select $id . 0 0/1"
  done
  send 'group 7 45'
  send checkpoint 'checkpoint saves=1'
  cp "$log.1.v5" "$log.prior"
  printf 'select 45 . 0 0/1\nquit\n' >&"$writer"
  cat <&"$reader" >> "$log"
  rc=0
  wait "$pid" || rc=$?
  trap - EXIT
  echo "$layout exit=$rc"
  grep -E '^(failure |preserved |snode comparison:)' "$log"
  cmp "$log.prior" "$log.1.v5"
  test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
done
```

### Full comparison

Use a clean shell at this revision with the same private exports.
The [driver](quiet-fields.sh) sets the lane and row counts for each
fresh process. It waits for the [identity comparison](frontier_trace.cpp)
before sending input. Each short series saves before its last
request, compares the bytes after refusal, drops 25 and retries.
Each series then ticks, observes, saves, quits, restores and ticks.
`r672` leaves the row override unset. `exact` and `short` both use
the #638 `group.1.v5` file with `exact-writer` retained for comparison.

```bash
set -euo pipefail
umask 077
for build in "$CPU" "$GPU"; do
  cmake --build "$build" -j2 --target snode_cost
done
cd "$private"
mkdir fields
cd fields
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-fields.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../budget/$p" "../rows/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -v independent=1 -f "$comparison/quiet-rows.awk" \
  */six */r{519,520,540,541,569,570,672,670}{,-check} */short */exact \
  > quiet-fields-costs.csv
awk -F, '
  NF!=14 || $1!=1 || $2!=0 || $4!=-1 || $5!=0 || $7!=0 { exit 1 }
  $3==0 { changed++ }
  $9>writer { writer=$9 }
  $10>reader { reader=$10 }
  END { print NR, changed, writer, reader }
' */*.boundary
cd ..
"$comparison/quiet-fields-controls.sh" "$CPU" fields-controls ./compare budget/bulk1-local-selective
```

To compare each 16-lane restart directly with the prior 17-lane
evidence and to compare both field runs, stay in `$private`.
Remove only the intentional difference in available rows from
the two field reports.

```bash
compare_work() {
  awk '/^(entries |bank |walks |visited |roster |work |V5 |state )/{print}
       /^phase (initial|tick) /{print $2,$4,$6,$7}' "$1"
}
for dir in fields/*/; do
  p=$(basename "$dir")
  cmp "fields/$p/exact.boundary" "rows/$p/exact.boundary"
  diff -u <(compare_work "rows/$p/exact") <(compare_work "fields/$p/exact")
  for suffix in "" -check; do
    diff -u <(compare_work "fields/$p/r670$suffix" | sed 's/available=670/available=672/') \
            <(compare_work "fields/$p/r672$suffix")
  done
done
```
