# One definition as a branch and an independent root

**Entry 23 retained its own parts, claims and field contributions after
21 left.** The three-row definition at 7/0 could also serve as a root
once explicitly advertised. The results support a wider comparison
after review. They cover two nested definitions within six lanes and
four traversal slots. The [next comparison](QUIET-BUDGET.md)
checks exhaustion with active and idle walks.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094612747)
from [#634 at 73610306](https://github.com/Human-Cognome-Project/human-cognome-project/commit/73610306ad660505ec56623293ef1b48c3b2fd88)
· [Selected traces](quiet-branch-trace.txt) · [Phase medians](quiet-branch-costs.csv)
· [Reproduce](#reproduce).

## Authorization and controls

With `HCP_BRANCH_ROOT=3001` in the quiet study, the operator can
enter `branch ID` after startup. The [comparison manager](roster.inc)
acquires the configured base and leaf. A separate, in-memory public
catalogue explicitly advertises 3001 at the root, 3003 at 0 and
3004 at 1. It verifies these objects against the base declarations
7/0, 7/0/0 and 7/0/1, copies the exact tools and geometry, and
validates the recipe. The sample entry is local to the catalogue.

Only public declarations and the new entry ID cross into the manager.
It checks the proposed roster against the three sources. The
[operator](cover_study.inc) rekeys the authorized rows into a detached
candidate with a folded root. At checkpoint the manager builds the
catalogue again, requires the original base declarations, checks the
live roster and publishes through the existing writer. The extra
catalogue has no restart ticket. The initial saves and their tickets
stay intact.

- The original sources alone rejected the new root with
  `unadvertised declaration`. The matching catalogue passed. A missing
  child and a conflicting child revision failed in detached controls.
- With the option unset, `branch 21` was refused on the restored
  #634 frame. An observation verified all nine bodies, claims and
  queued work at tick zero. The original [two-group driver](quiet-two.sh)
  also passed on the rebuilt local selective bulk CPU 1.
- With 21 folded, `select 21 . 2` and `select 21 . 0 0/1` were
  refused in all 40 sequences. Observations checked the unchanged
  device audit, claims, queues and clock after each refusal. The valid
  selection then succeeded.

## Claims, contributions and restart

The [driver](quiet-branch.sh) starts from the two #634 survivor
checkpoints. The only starting difference in exposure is entry 5.
The [membership oracle](shared_field.inc) derives mass, sources,
ordinals and response shares from the declared tools and nearest
exposed ancestors. The table gives the observed results.

| Roster change | Entries | Declarations | 3006 / 3007 mass | Traversal users by pin |
|---|---:|---:|---:|---|
| Restore 5 with 7, 9, 11, 13 | 5 | 20 | 16 / 7 | 3, 1, 1 |
| Admit 21 | 6 | 23 | 17 / 9 | 3, 1, 1, 1 |
| Drop 5 | 5 | 17 | 12 / 7 | 2, 1, 1, 1 |
| Admit 23 from 21 | 6 | 20 | 13 / 9 | 2, 1, 1, 2 |
| Drop 21 | 5 | 17 | 12 / 7 | 2, 1, 1, 1 |

Entry 7 kept its exposed root, 7/0 and 7/0/1. Entry 9 stayed
folded. Entry 21 joined at (21, 1, 0) in lane 5 with owner 2.
The new children took owner 3. The root held its first claim,
so 21/0 fitted at (21, 1, 0.25) and 21/1 at (21.25, 1, 0).
In the local selective bulk CPU 1 sibling run the two children
each carried the same fitted shift of 21 on the first tick,
(−4.45214844, −0.103366733, 0.0110293385). Each tick checked
FP32 requests and one-level carry against the committed frames.

After restoring and advancing, the operator dropped 5. Its lane
0 went to 23 with owner 3. The new root started folded at (23, 1, 0).
Only 23/1 opened, with owner 4 at (23, 1, 0.25). The
[roster audit](quiet_roster.inc) checked fresh claims and the absence
of inherited offsets. Pin 1's queue held 7 and 9. Pin 4 held 21 and
23. The trace reader checks these identities independently of queue
order. After restart, 21 and 23 occupied lanes 4 and 5. Removing 21
left 23 alone on pin 4. Entry 23 moved to lane 4 on the last restore.
Each restart establishes fresh local claim generations.

| Occurrence | Supply to 3006 | Supply to 3007 |
|---|---|---|
| Branch in 7 | 7/0 × 1 | 7/0 × 1, 7/0/1 × 1 |
| Folded 21 or 23 | Root × 1 | Root × 2 |
| Fully exposed 21 | 21/0 × 1 | 21/0 × 1, 21/1 × 1 |
| Partly exposed 23, including after removal and restart | 23 × 1 | 23 × 1, 23/1 × 1 |

All 160 first observations matched their writers by identity before
input. The 120 publications each resolved four distinct roots and
nine tools. Across 640 full-span fits the minimum of 30,320 XYZ gaps
was zero, including 11,920 pair checks on 240 ticks. The [reader](quiet-branch.awk)
assigns each claim count to the following phase. Installations
account for 7,400 pairs and edits for 11,000. The earlier tick
subtotal included 1,100 installation pairs. No centre flags
or unexpected refusals occurred. The checks allow later poses to vary
within the field constraints.

## Work and transfers

Each process compiled seven common kernels. The initial restore
compiled walks for 3000, 3003 and 3010. Admission of 21 compiled
one additional walk for 3001. Each later process compiled those
four walks on restore. Entry 23 reused 21's walk. No other edit or
tick compiled a kernel. Each installation and edit took four launches
and four synchronizations. Every advance launched each active walk
once, with seven launches and seven synchronizations in total.

The [native session](cover_study.inc) checks device visits and
evaluation bits. Source and response counts expand the checked
ledger. Paired values give siblings / nested. After dropping 5 both
starting exposures gave the same work counts.

| Tick | Lanes | Evaluated | Source rows | Response rows |
|---|---:|---:|---:|---:|
| With 5 and 21, before and after restart | 6 | 12 | 57 / 54 | 62 / 60 |
| After reuse, selective | 5 | 10 | 47 | 52 |
| After reuse, all or restored | 6 | 11 | 48 | 53 |
| After dropping 21, selective | 4 | 7 | 36 | 39 |
| After dropping 21, all or restored | 5 | 8 | 37 | 40 |

Bulk CPU and CUDA uploaded the following bytes per operation. No
tick uploaded data. Each fit returned 1,736 bytes. Observation
separately read 1,088 display bytes plus 8,616 local or 10,920 stable
audit bytes. Direct CPU used external arrays with zero explicit transfers.

| Upload | Local siblings | Local nested | Stable siblings | Stable nested |
|---|---:|---:|---:|---:|
| Install #634 survivors | 5856 | 5760 | 5948 | 5852 |
| Admit 21 | 4820 | 4724 | 3340 | 3340 |
| Expose 21 | 3368 | 3392 | 3304 | 3304 |
| Install with 5 and 21 | 6632 | 6536 | 6840 | 6744 |
| Drop 5 | 4276 | 4156 | 3328 | 2872 |
| Admit 23 | 4428 | 4380 | 3188 | 3204 |
| Expose 23 | 3140 | 3116 | 3076 | 3044 |
| Install with 21 and 23 | 6100 | 6100 | 6344 | 6344 |
| Drop 21 | 3900 | 3900 | 2552 | 2552 |
| Install survivors | 5324 | 5324 | 5452 | 5452 |

## First admission and reuse

Median synchronized milliseconds across the four layout and policy
combinations follow. The 21 request includes source acquisition,
catalogue checks and the edit. Compilation is part of the edit.
The 23 request uses a live source. Request timings end before
observation. Each column is a separate median.

| Backend | Starting 5 | Catalogue | Edit 21 | Compile 3001 | Request 21 | Request 23 | First tick | Tick after reuse | Tick after drop 21 |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | siblings | 25.751 | 43.728 | 42.834 | 68.789 | 0.564 | 45.479 | 0.342 | 0.284 |
| bulk1 | nested | 24.622 | 41.776 | 40.890 | 67.076 | 0.563 | 43.088 | 0.294 | 0.289 |
| bulk2 | siblings | 25.016 | 41.409 | 40.621 | 66.279 | 0.625 | 42.539 | 0.246 | 0.247 |
| bulk2 | nested | 23.382 | 41.749 | 40.908 | 65.510 | 0.562 | 43.340 | 0.232 | 0.227 |
| direct1 | siblings | 23.451 | 41.032 | 40.271 | 64.518 | 0.486 | 41.463 | 0.225 | 0.274 |
| direct1 | nested | 22.775 | 40.942 | 40.097 | 63.690 | 0.498 | 42.552 | 0.244 | 0.276 |
| direct2 | siblings | 22.829 | 40.718 | 39.932 | 63.545 | 0.454 | 42.309 | 0.216 | 0.208 |
| direct2 | nested | 23.082 | 40.666 | 39.913 | 63.718 | 0.459 | 42.553 | 0.199 | 0.232 |
| cuda2 | siblings | 23.477 | 25.748 | 24.288 | 49.386 | 0.912 | 162.776 | 0.698 | 0.914 |
| cuda2 | nested | 23.429 | 25.761 | 24.356 | 49.230 | 0.788 | 118.784 | 0.640 | 1.076 |

Ticks include fitting and diagnostics. The first tick includes first
use in a process. The slowest was 420.717 ms on the first CUDA
sibling run. The last two columns each follow an earlier tick in
the same process. The [phase table](quiet-branch-costs.csv) includes
process setup, restoration, observation, publication and save.
These short sequences do not establish steady throughput.

## Reproduce

Use the [#634 setup](QUIET-TWO.md#reproduce) and its matching
`two` directories with `siblings-drop.1.v5`, `nested-drop.1.v5`,
writer logs and manifests. Keep the trusted tickets, writer and
connection to the extra-field database together outside Git.
Use the existing `compare` reader and a single writer. Prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release,
contraction off. CUDA used an RTX 3060 with driver 617.14.

```bash
set -euo pipefail
umask 077
for build in "$CPU" "$GPU"; do
  cmake --build "$build" -j2 --target snode_cost
done
cd "$private"
source "$CPU/engine-env.sh"
export HCP_DEMAND=1
unset HCP_BRANCH_ROOT
HCP_BRANCH_ROOT=3001 "$CPU/snode_cost" 1 exchange branch-check
mkdir branch
cd branch
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-branch.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../two/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-branch.awk" \
  */{siblings,nested}{,-reuse,-drop,-survivors} > quiet-branch-costs.csv
```

The initial local selective bulk CPU 1 pilot and separate controls
are excluded from matrix totals. The [reader](quiet-branch.awk)
rejected nine altered traces covering the pin, compilation, exposure,
preserved queue length, reuse owner, branch queue, root count,
contribution and active path. Both fixture lease tables were empty
at shutdown.

All requested configurations ran. Other definition families, larger
capacities and longer trajectories remain untested. Production,
shared interfaces, defaults, FP32 motion, Warm and ordinary V5
are unchanged. Further scope awaits review.
