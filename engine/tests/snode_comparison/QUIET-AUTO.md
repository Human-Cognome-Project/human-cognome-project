# Traversal capacity at start and restart

**Five authorized roots covered both admission orders in six lanes.**
With `HCP_AUTO_WALKS=1` the comparison reserves one queue for each
distinct advertised root before creating the runtime. The same
three-root save installed just three walks with either four or five
queues. The extra cost at startup came mainly from acquiring the two
source catalogues.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095570804)
on [#636 at 8a36be69](https://github.com/Human-Cognome-Project/human-cognome-project/commit/8a36be694aa0eee044b5d6005934d0f2e98e24ac)
· [Native traces](quiet-auto-trace.txt) · [Phase medians](quiet-auto-costs.csv)
· [Reproduction](#reproduce) · [Follow-up on occurrence capacity](QUIET-ROWS.md)

## First limit

The [unchanged four-slot process](quiet-auto-trace.txt#L6-L30)
restored nine bodies at writer tick 1 in 52.992 ms. Runtime setup
took 79.442 ms, tree setup 1.678 ms with one synchronization and
common compilation 593.275 ms including seven kernels. Initial walk
installation then exited 1 with `snode comparison: definition budget`
before the first observation or `ready`. The 1,018-byte
`siblings-five.1.v5` was unchanged. Reopening it with
`HCP_FIVE_WALKS=1` matched the writer before input and advanced.
Both processes released their leases.

The [revised fixed control](quiet-auto-trace.txt#L31-L59) checks
the starting declarations immediately after restore. The same file
now exits 1 with `definition budget: required=5 available=4` before
runtime setup. Five slots again restored and advanced. The file
compared byte for byte after each attempt. Fixed controls still
default to four and use the [existing guard](QUIET-BUDGET.md)
on live edits.

## Authority and first use

The [manager](roster.inc) reacquires the first two configured sources,
base and leaf. It builds the optional 3001 catalogue in memory only
with `HCP_BRANCH_ROOT=3001`. It checks the base declarations,
revisions, geometry and complete occurrence paths against those
sources. A repeated occurrence contributes one shared walk. A tool
used only as a dependency contributes none. Later tickets can
identify a saved frame, but cannot advertise a root. With 3001
disabled the five-root save failed as `unadvertised declaration`.
Separate manager probes rejected an unadvertised root, a missing
path and a conflicting revision.

The [startup check](cover_study.inc) retains only the count for
queue sizing. Its two extra leases end before runtime setup. Edits
and publication still resolve their own inputs. Automatic and
explicit five-slot modes are mutually exclusive. The comparison
keeps its five-walk audit bound and refuses a larger count.

| Source of initial frame | Authorized | Walks compiled at install | First new walk |
|---|---:|---:|---|
| Fresh base or #636 three-root survivor, branch disabled | 4 | 3 | 3011 on `add 17` in survivor run |
| Same with 3001 enabled | 5 | 3 | 3011 on `add 17` in survivor run |
| #635 siblings or nested after removal of 5 and 21 | 5 | 4 | 3011 on `add 17` |
| #632 both, with 17 | 5 | 4 | 3001 on `branch 21` |
| #636 five-root saves with 17 or 27 | 5 | 5 | None |

The [forward run](quiet-auto-trace.txt#L215-L333) added 17 at lane 5,
pin 5, owner 2. Restore put 17 at lane 4, pin 4 and 23 at lane 5,
pin 5. After dropping 17 the next tick skipped its walk. Entry 27
reused lane 4 and pin 4 with owner 3 and no compilation. Restore
moved 27 to pin 5. Both original starts kept 23 and 23/1 exposed.
The 120 forward processes matched the corresponding explicit-five
runs on entries, walks, roster, visited work, publication counts,
compilations, launches, synchronizations and transfer bytes.

In [reverse order](quiet-auto-trace.txt#L405-L471), 17 stayed at
pin 4. Branch 21 took pin 5. Selecting its root and both children
gave ten exposed bodies, 18 declarations, six entries, five roots
and masses 268 / 7 for 3006 / 3007. Both ticks visited six lanes,
40 source rows and 44 responses.

Dropping [23 before adding 17](quiet-auto-trace.txt#L334-L404)
or [17 before branching 21](quiet-auto-trace.txt#L472-L547) left
pin 4 idle. The replacement took lane 4, pin 5, owner 3. Each
tick launched walks 1, 2, 3 and 5. The observer rejected a stale
launch for 4. The manager saved only live declarations, 15 with
entry 17 or 17 with entry 21. Each fresh reader compiled four walks
and assigned the replacement pin 4, owner 1.

## Storage and transfers

The [queue measurements](QUIET-BUDGET.md#storage-and-transfers)
held at both automatic sizes. Values below are bytes. Each extra
queue has six lane words and a length. Root cells include padding
and exclude compiled code, temporary host catalogues and other
runtime allocations. We measured the cell and explicit transfers,
without profiling peak process or device allocation.

| Slots | Queue payload | Queue audit | Local / stable audit | Local / stable cell |
|---:|---:|---:|---:|---:|
| 4 | 116 | 112 | 8616 / 10920 | 18424 / 20728 |
| 5 | 144 | 140 | 8644 / 10948 | 18456 / 20760 |

Bulk CPU and CUDA read 1,736 bytes per fit and 1,088 per display
plus the audit. Direct CPU recorded zero explicit transfers. Sizing
and ticks uploaded nothing. Bulk and CUDA uploads matched across
policies and workers for each layout.

| Upload sequence | Local | Stable |
|---|---:|---:|
| Restore three roots, add 17 | 4632, 3508 | 4692, 2708 |
| Restore #635, add 17, restore with either leaf | 5324, 3752, 5548 | 5452, 2728, 5744 |
| Drop 17, reuse with 27 | 3848, 3896 | 2388, 2424 |
| Drop 23, add 17, restore | 3620, 3580, 4856 | 2464, 2636, 4984 |
| Restore #632, branch 21, select, restore | 4856, 4236, 3312, 5632 | 4936, 3228, 3224, 5876 |
| Drop 17, branch 21, select, restore | 3508, 4024, 3308, 5408 | 2360, 3144, 3236, 5584 |

## Timings

Synchronized median milliseconds for each backend across both layouts
and dispatch policies. Capacity includes configuration and lease
release. Base and leaf measure the extra catalogue reads. Check
includes optional branch construction and selection. Each of these
four columns has 80 samples. Individual medians need not sum to
the total. Installation excludes capacity, runtime, tree and common
compilation. The two three-walk installs use the same save (four
samples each). The five-walk restore uses #636 with 17 (eight
samples). A separate regression of the 17 fixed-control processes
on local selective bulk CPU 1 passed. Its median capacity check took
0.015 ms. Fixed sizing does no extra catalogue reads.

| Backend | Capacity | Base | Leaf | Check | Install 3 of 4 | Install 3 of 5 | Install 5 of 5 |
|---|---:|---:|---:|---:|---:|---:|---:|
| bulk1 | 21.975 | 12.025 | 7.368 | 0.305 | 164.727 | 163.826 | 233.522 |
| bulk2 | 21.868 | 11.975 | 7.348 | 0.304 | 160.578 | 163.003 | 230.528 |
| direct1 | 21.868 | 12.131 | 7.278 | 0.303 | 162.675 | 158.680 | 227.806 |
| direct2 | 22.185 | 12.206 | 7.399 | 0.306 | 162.028 | 157.047 | 229.045 |
| cuda2 | 21.789 | 11.980 | 7.254 | 0.302 | 244.323 | 245.914 | 289.962 |

Requests include the separate source checks and any compilation,
ending before observation. Admitting 27 reused a cached walk but
still acquired the leaf on the first add in that process. Its edit
column excludes acquisition. The forward cases pool both #635 starts
(eight samples) and reverse cases use #632 (four).

| Backend | Add 17 | Compile 3011 | Branch 21 | Compile 3001 | Add 27 | Edit 27 |
|---|---:|---:|---:|---:|---:|---:|
| bulk1 | 39.349 | 30.204 | 59.690 | 37.675 | 9.152 | 0.576 |
| bulk2 | 38.813 | 30.160 | 64.607 | 39.554 | 9.473 | 0.535 |
| direct1 | 37.384 | 29.097 | 64.711 | 40.337 | 9.700 | 0.497 |
| direct2 | 38.226 | 29.609 | 63.384 | 40.149 | 9.491 | 0.586 |
| cuda2 | 30.841 | 21.393 | 49.220 | 25.109 | 9.693 | 0.821 |

The first two advances below include first use in their respective
processes. The final two follow a restart, an initial tick and
removal of 17. These short sequences measure individual operations.

| Backend | First tick with 17 and 23 | First tick with 17 and 21 | Idle pin 4 | Reuse with 27 |
|---|---:|---:|---:|---:|
| bulk1 | 49.076 | 45.832 | 0.264 | 0.280 |
| bulk2 | 49.368 | 49.502 | 0.229 | 0.249 |
| direct1 | 47.406 | 48.520 | 0.240 | 0.265 |
| direct2 | 49.029 | 48.255 | 0.206 | 0.215 |
| cuda2 | 134.386 | 134.576 | 0.738 | 0.666 |

## Evidence and decision

All 20 configurations ran. Each combined local or stable layout and
selective or all dispatch with bulk CPU 1/2, direct CPU 1/2 or CUDA 2.
Each used 20 fresh processes. The separate pilot, original exit,
fixed controls and fresh base starts are excluded from these totals.

- All 400 first observations matched the writer by identity before
  input, including the exposed poses, field sources, ordinals, weights
  and response roles. Ordinary V5 rebuilds centres. 360 of 400
  boundaries had at least one different centre coordinate. Across
  writers and readers the largest absolute component error against
  the fresh weighted mean was 9.537 × 10⁻⁷. No centre flags appeared.
- The 160 new publications covered 100 five-root saves and 60
  four-root saves. Both fixture lease tables were empty at shutdown.
- Each process compiled seven common kernels. Initial installations
  compiled 1,740 walks and edits compiled 160. No tick compiled.
  Each installation or edit used four launches and four syncs.
  Advances used seven with four live roots and eight with five.
  The native observer checked actual queues, field relationships,
  first claims and fitted motion with full spans. Later trajectories
  were free to differ.
- The [reader](quiet-auto.awk) assigned each fit to its completing
  phase. The 400 installations, 340 edits and 480 ticks covered
  11,900, 9,180 and 15,520 unordered XYZ pairs respectively.
  Minimum surface gap across all 36,600 pairs was zero. Sixteen
  altered logs failed checks covering authorization, startup,
  ownership, paths, mass, storage, dispatch, transfers and publication.

This bounded sizing covered every tested ordering at the fixed
definition set. It is a candidate for a larger roster after review.
Six entry lanes remain the occurrence limit. No larger roster,
additional root set, eviction or dispatch redesign was tested.
Production, shared interfaces, FP32 motion, Warm and ordinary V5
remain unchanged.

## Reproduce

Use the [#636 setup](QUIET-BUDGET.md#reproduce) with the extra-field
database, matching writer, tickets, manifests, logs, saves and
`compare` executable. Keep the `budget`, `branch` and `idle` directories
together. Run serially in the private fixture with fresh output
directories. Prepared source `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM
15 Release, contraction off. CUDA ran on an RTX 3060, driver 617.14.

First run the following in Bash with unchanged #636 and `out_name=auto-before`.
Repeat in a fresh shell on this revision with `out_name=auto-controls`
after building `snode_cost` in both trees. The revised run includes the
authorization controls and two separate fresh starts.

```bash
set -euo pipefail
umask 077
cd "$private"
set -- "$CPU" 1 bulk local selective "${out_name:?}" ./compare
source "$comparison/quiet-session.sh"
here=$comparison
unset HCP_SPAN_CHILD HCP_SPAN_FIRST HCP_FIVE_WALKS HCP_AUTO_WALKS
export HCP_BRANCH_ROOT=3001 HCP_QUIET_ROSTER=observe HCP_STUDY=1
log=budget/bulk1-local-selective/siblings-five
save=$log.1.v5
cp "$save" "$out/prior"
wc -c < "$save"
rc=0
(launch resume "$save") </dev/null > "$out/four" 2>&1 || rc=$?
echo "exit=$rc"
cat "$out/four"
[[ $rc == 1 ]]
cmp "$save" "$out/prior"
test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
if [[ $out == auto-controls ]]; then
  grep -Fx 'snode comparison: definition budget: required=5 available=4' "$out/four"
  rc=0
  (unset HCP_BRANCH_ROOT; export HCP_AUTO_WALKS=1; launch resume "$save") \
    </dev/null > "$out/unadvertised" 2>&1 || rc=$?
  [[ $rc == 1 ]]
  grep -Fx 'snode comparison: unadvertised declaration' "$out/unadvertised"
  cmp "$save" "$out/prior"
  "$CPU/snode_cost" 1 exchange branch-check
fi
export HCP_FIVE_WALKS=1
resume five resume "$save"
send tick
finish
cmp "$save" "$out/prior"
test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
if [[ $out == auto-controls ]]; then
  unset HCP_FIVE_WALKS HCP_BRANCH_ROOT
  export HCP_AUTO_WALKS=1 HCP_SPAN_CHILD=changed HCP_SPAN_FIRST=9
  for mode in base extended; do
    if [[ $mode == extended ]]; then export HCP_BRANCH_ROOT=3001; fi
    open_study "$mode" start "$out/$mode"
    send tick
    finish
    grep '^catalogues=' "$log"
  done
fi
```

For the full run use a clean shell at this revision with the same
private exports. The [driver](quiet-auto.sh) sends `observe`,
`checkpoint` and `quit` for each new save, then checks the first
observation of the next process before sending any input.

```bash
set -euo pipefail
umask 077
cd "$private"
mkdir auto
cd auto
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  for layout in local stable; do
    for policy in selective all; do
      p=$spec-$layout-$policy
      "$comparison/quiet-auto.sh" "$build" "${spec: -1}" "${spec%?}" \
        "$layout" "$policy" "$p" ../compare "../budget/$p" "../branch/$p" "../idle/$p"
      test "$(psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease')" = 0
    done
  done
done
LC_ALL=C gawk -f "$comparison/quiet-auto.awk" */base */extended \
  */{siblings,nested}-{direct-five,direct-reuse,five,reuse,reuse-check,idle,idle-check} \
  */reverse{,-check,-idle,-idle-check} > quiet-auto-costs.csv
awk -F, '
  NF!=14 || $1!=1 || $2!=0 || $4!=-1 || $5!=0 || $7!=0 { exit 1 }
  $3==0 { changed++ }
  $9>writer { writer=$9 }
  $10>reader { reader=$10 }
  END { print NR, changed, writer, reader }
' */*.boundary
```

To repeat the separate fixed-control regression after the matrix,
run the earlier driver in the same fixture.

```bash
cd "$private"
unset HCP_AUTO_WALKS
p=bulk1-local-selective
"$comparison/quiet-budget.sh" "$CPU" 1 bulk local selective auto-default \
  ./compare "branch/$p" "idle/$p"
cd auto-default
LC_ALL=C gawk -f "$comparison/quiet-budget.awk" \
  {siblings,nested}-{live,continued,idle,restored,five,reuse,survivors} \
  reverse-{live,idle,restored} > fixed.csv
```
