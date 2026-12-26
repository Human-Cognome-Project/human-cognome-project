# Two live groups with independent exposure

**Entry 5 kept its own exposure, claims and contributions when 19
left.** Both selections passed on all 20 configurations using the
unchanged #633 operator. The results support testing a different
definition family next. This fixture exercises multiple occurrences
of one nested definition. The [next comparison](QUIET-BRANCH.md)
tests an independently advertised three-row tree.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094210394)
on [#633 at 8ff06909](https://github.com/Human-Cognome-Project/human-cognome-project/commit/8ff069090489f294a3891bf5775d05821eb051c3).
[Selected native traces](quiet-two-trace.txt) · [Phase medians](quiet-two-costs.csv)
· [Reproduce](#reproduce).

## Same initial positions, different relationships

The [driver](quiet-two.sh) starts twice from the same #632
`both.1.v5` with 17 present. Each run removes 17, admits 19 from
7, exposes 19's root, 0 and 0/1, then admits 5 from 19. Only the
last selection differs between runs.

| Frame | Entries | Structural declarations | 3006 / 3007 mass |
|---|---:|---:|---:|
| Original survivor with 17 | 5 | 15 | 267 / 5 |
| After dropping 17 | 4 | 14 | 11 / 5 |
| With 19, folded or exposed | 5 | 20 | 16 / 7 |
| With 19 and 5 | 6 | 26 | 21 / 9 |
| After dropping 19 | 5 | 20 | 16 / 7 |

Entry 7 kept its parts and 9 stayed folded. Entry 19 occupied
lane 4 with owner 3. Entry 5 started **folded** in lane 5 with
owner 5 at (5, 1, 0), while 19 was already open. The disclosure
left 5's root claim in place and assigned owner 6 to the two
new claims. Both child requests started at the new root. The
root blocked each request and the accepted X coordinates were
4.75 and 5.25, with Y = 1 and Z = 0. All earlier claims held.

The [declaration check](shared_field.inc) charges each pinned leaf
once to its nearest exposed ancestor. It compares source identities,
ordinals, masses and response shares. The following contributions
of 5 were independent of 19's continued presence.

| Exposure of 5 | 3006 (mU) | 3007 (mV) |
|---|---|---|
| Aggregate on admission | Root × 5 | Root × 2 |
| Siblings, `select 5 . 1 2` | Root × 1, 5/1 × 2, 5/2 × 2 | Root × 2 |
| Nested, `select 5 . 0 0/1` | Root × 4, 5/0 × 1 | 5/0 × 1, 5/0/1 × 1 |

Here the term before × names an occurrence and the second term is
its weight. In the local selective bulk CPU 1 trace, both siblings
received the root's fitted shift (+4.154154, −0.115894, +0.013037).
In the nested run 5/0 received (+4.124775, −0.121475, +0.007156)
and 5/0/1 received only 5/0's own shift (+8.132849, −0.229504,
+0.021333). The [session](cover_study.inc) checks each FP32 request,
immediate parent carry, history and next work against the actual
committed frames. Later motion can differ.

## Remove the source and restart

The first checkpoint follows one advance with both groups. On
restore, 5 moved from lane 5 to 0 and 19 from lane 4 to 5.
After one advance the operator dropped 19. Direct notices went to
5 and its two exposed descendants, 7, 7/0, 7/0/1, 9 and 11. The
three pending lanes of the shared walk were 5, 7 and 9. Entry 11
was queued separately. Entry 13 remained a stationary obstacle.
The [audit](quiet_roster.inc) checked native patch notices, actual
queues and traversal counts. No claim, response, source, pending
work or dormant edge of 19 survived. All 40 detached injections of
a retired edge were rejected.

After the next advance the operator saved the survivors, restored
them in a third process and advanced again. The [manager](roster.inc)
verified published declarations against the live request at all
80 saves. Each publication selected three distinct roots and nine
tools. Both exposures produced 26 declarations at the first save
and 20 at the second.

All 120 first observations matched their writers before input.
The [boundary comparison](frontier_trace.cpp) checks active poses,
exposure, sources, ordinals, response roles and weights by identity.
Ordinary V5 rebuilds pending work and centres. No absolute clock,
lane or numerical history continuity is required. Across 520 fits
the minimum of 21,840 XYZ surface gaps was zero, including 8,160
pair checks on 160 advances. No centre flags, refusals or broken
relationships occurred.

## Work and transfers

All four occurrences used pin 1. With both groups present the
writer's four cached traversals had 4, 1, 1 and 0 users. It
launched the first three once per advance. The walk previously used
by 17 had no work. Each fresh process compiled seven common kernels
and either four initial walks in the writer or three in each later
process. **No edit or tick compiled a kernel.** Installations and
edits each used four launches and syncs, and ticks used six.

Visit stamps and evaluation bits come from the native runtime.
The observer counts source and response rows by expanding the
checked ledger. Each pair of row counts below is siblings / nested.
The same active body count gave different work in every configuration.

| Advance | Lanes | Evaluated | Source rows | Response rows |
|---|---:|---:|---:|---:|
| Both groups, before and after restart | 6 | 12 | 63 / 59 | 68 / 65 |
| After dropping 19, selective | 4 | 8 | 45 / 42 | 48 / 46 |
| After dropping 19, all | 5 | 9 | 46 / 43 | 49 / 47 |
| Restored survivors, both policies | 5 | 9 | 46 / 43 | 49 / 47 |

Bulk CPU and CUDA uploaded the following bytes. Direct CPU used
external arrays and recorded zero explicit transfers. No tick
uploaded data. Bulk and CUDA read back 1,736 bytes per fit.
Each observation separately read 1,088 display bytes and 8,616
local or 10,920 stable audit bytes.

| Upload | Local siblings | Local nested | Stable siblings | Stable nested |
|---|---:|---:|---:|---:|
| Install original survivor | 4856 | 4856 | 4936 | 4936 |
| Drop 17 | 3508 | 3508 | 2360 | 2360 |
| Admit 19 | 4240 | 4240 | 3316 | 3316 |
| Expose 19 | 3744 | 3744 | 3740 | 3740 |
| Admit 5 | 5012 | 5012 | 3552 | 3552 |
| Expose 5 | 4828 | 4020 | 4712 | 3872 |
| Install both groups | 7032 | 6888 | 7156 | 7012 |
| Drop 19 | 4712 | 4284 | 2532 | 2512 |
| Install survivors | 5856 | 5760 | 5948 | 5852 |

Median synchronized milliseconds across the four layout and policy
combinations follow. The first, resumed and survivor ticks each
include first use in a process. Only the tick immediately after
dropping 19 runs in a process that has already advanced. Timings
include fit diagnostics. The [full table](quiet-two-costs.csv)
separates observation, audit, compilation and manager phases.
This short run cannot establish steady throughput.

| Backend | Paths | Select 5 | First tick | Resumed tick | Drop 19 | Next tick | Survivor tick |
|---|---|---:|---:|---:|---:|---:|---:|
| bulk1 | siblings | 0.542 | 31.188 | 31.451 | 0.519 | 0.234 | 32.214 |
| bulk1 | nested | 0.487 | 31.632 | 31.293 | 0.550 | 0.252 | 31.893 |
| bulk2 | siblings | 0.544 | 31.137 | 30.757 | 0.511 | 0.206 | 31.879 |
| bulk2 | nested | 0.481 | 31.883 | 31.938 | 0.502 | 0.221 | 31.362 |
| direct1 | siblings | 0.444 | 29.513 | 30.043 | 0.443 | 0.212 | 29.927 |
| direct1 | nested | 0.446 | 29.741 | 29.996 | 0.436 | 0.227 | 28.923 |
| direct2 | siblings | 0.528 | 32.506 | 32.421 | 0.494 | 0.199 | 32.029 |
| direct2 | nested | 0.445 | 31.799 | 32.439 | 0.452 | 0.225 | 32.199 |
| cuda2 | siblings | 0.730 | 101.016 | 98.958 | 0.939 | 0.721 | 100.110 |
| cuda2 | nested | 0.780 | 100.276 | 94.696 | 0.821 | 0.633 | 97.976 |

## Reproduce

Use the [#633 setup](QUIET-GROUPS.md#reproduce) with prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release
and contraction off. CUDA used an RTX 3060, driver 617.14. Use the
same exported paths, private extra-field connection, tickets,
writer state and matching psql environment. These runs used the
existing #632 `idle` directories with their second saves, manifests
and writer logs. If needed, generate them with the
[#632 matrix](QUIET-EDITS.md#reproduce). Keep one writer and
fresh output paths. Keep raw data outside Git.

```bash
set -euo pipefail
umask 077
cd "$private"
mkdir two
cd two
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-two.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../idle/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-two.awk" \
  */{siblings,nested}{,-drop,-survivors} > quiet-two-costs.csv
```

The [reader](quiet-two.awk) rejected separate altered traces for
a different source, inherited exposure, changed child path, stale
lane, idle walk launch, wrong root count and retired queue entry.
The [single-group control](quiet-groups.sh) remains unchanged.
Rechecking its retained logs reproduced the #633 cost table.
The initial pilot is excluded from the matrix totals.

No requested cases were skipped. Other definition families,
larger rosters and longer trajectories remain untested here.
No changes to motion, placement, precision, defaults, production,
Warm, shared interfaces or V5 were needed.
