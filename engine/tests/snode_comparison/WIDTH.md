# Complete wide responses and admission after V5 restart

Phase 4 comparison on [#620](https://github.com/Human-Cognome-Project/human-cognome-project/pull/620)
at `3f240dc837ced2ae28b45d67b6bd81091e1dfeb4`, per the
[review request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8010333152).
Only the comparison changes. Production, V5 and the Phase 5 hold stand.

## Count what actually moved

The parent compared a regenerated response before completing its first
word. When the stored word included high divisor bits this could release
an identical list. [Local binding](cover_local.inc) now resolves each
new wide sum once, writes the high bits before placement and retains the
total on the proposal for the one-based low part in the header. Equal
ordered credits imply equal low parts. Both columns, length and roles
remain significant. The narrow path still resolves the sum at binding.
There is no new per-tick lookup. First fit, bounded repair and complete
fallback retain the [parent policy](PRESSURE.md).

The maintainer's host diagnostic predicted 49 miscounts. The following
[results](width-ranges.csv) are **per native backend**. CPU bulk with
one and two workers and CUDA with two host workers agreed. Each replay
used the same 2,400 requests, excluding setup. 1,965 changed exposure,
73 repeated it and 362 hit capacity. The detached scaled copy multiplies
masses, edge contributions and present stored masses by 40,000 and
passes Warm validation. It never enters a store or checkpoint.

| Bounded repair | Claimed lists / rows | Observed lists / rows | False fixed / claims | Bad edits | Uploaded B |
|---|---:|---:|---:|---:|---:|
| Ordinary, either version | 3,167 / 13,843 | 3,167 / 13,843 | 0 / 331 | 0 | 2,428,028 |
| Scaled, parent | 3,175 / 13,892 | 3,236 / 14,197 | 20 / 355 | 49 | 3,274,100 |
| Scaled, corrected | 3,167 / 13,843 | 3,167 / 13,843 | 0 / 331 | 0 | 3,265,956 |

The parent missed 30 lists across 26 edits at ten slots and 31 across
23 at twelve. Each missed list had five rows. At ten slots request 155
(`select 20 . 0 0/0`) claimed zero and moved one. The corrected route
reported and moved three lists totalling eight rows. At twelve slots
request 39 (`select 21 . 0/0`) claimed zero and moved three. The
corrected route kept all unchanged lists fixed. Earlier placement
decisions affect later holes.

[RangeAudit](cover_range_audit.inc) takes the installed keys from the
committed bank, checks their intervals against synchronized readback
and compares consecutive images by key, position, length, packed rows,
active credits and decoded divisor. Weightless tails carry no credit.
[Reconciliation](reconcile.awk) checks unchanged moves, affected address
words, all relocations on repack and fixed claims. Packet bytes must
match the engine upload counter for each edit. This host observation
runs outside native planning and uses the existing full audit.

[Trace comparisons](width-scale.csv) include both subsequent advances.
The two scaled versions agreed on relationships, poses and centres.
Against ordinary units the corrected ledger matched after exact integer
normalization. The largest pairwise component or distance difference
was 0.000007630 or less. Independent boundary cases for folded entry 9
took divisors 442,287 through 442,289 to 524,287 through 524,289. The
middle value exercises a full low part and the next one carries.

## Admit a separately published leaf

On both layouts and all three backends, the parent admitted 255 and
failed at `packed row` for 256. The [new harness](width-restart.sh)
uses separate pinned publications for leaf 3011. With six slots it
advances, changes 7 and 9 on separate ticks and offers `add 17` only
after the mixed frame at tick 3. Both live controls (255 narrow, 256
wide) add one walk without recompiling existing traversals.

1. After validating the detached candidate, [Session](cover_study.inc)
   checks participating source and response credits on narrow roster
   growth before changing dispatch counts or compiling. A credit over
   255 triggers checks of field and response sums against the inclusive
   2²⁴ exact integer bound. Unsupported arithmetic remains fatal. Warm
   rejection and capacity exhaustion retain their own paths.
2. Narrow admission of 256 reported 8 bits, three pins and tick 3.
   The failed edit compiled, launched, synchronized and transferred
   nothing. Live and proposed counts, generation, claims, tick and
   repeated diagnostic bytes including pending work stayed unchanged.
   Only the full, saveable single-publication writer handles this retry.
   It saved the committed 1,014-byte V5 and exited 75 after draining.
3. The harness requires that exit and the matching width record. It
   keeps exact references and one uncommitted command alongside V5.
   A separate read-only receiver still chose narrow from the recipe.
   A fresh receiver with `HCP_WIDE_ROWS=1` reacquired the base and
   rebuilt the active frame. The harness checked the exposure, poses,
   members and centres before sending the command. The late pin was
   reacquired on demand. The harness checks file digests and leaves
   the checkpoint and inputs available if the receiver fails.
4. One retry added one occurrence at (17, 1, 0), ordinal zero, source
   share 256/256, field mass 256 and one new walk. The new body was
   pending and evaluated on the next tick. The study then folded 9,
   advanced twice, dropped 17 and advanced again. Each receiver built
   four common kernels and three initial walks. No tick compiled or
   transferred data.

A separate one-worker negative check in both layouts put `related 19`
and `drop 19` before the offer. The already catalogued tool still
triggered the width request. Restoring with the other store's refs
failed the V5 publication check and left the checkpoint digest intact.
Recovery here covers pre-publication refusal on this fixture. Saving
an active roster spanning publications remains outside the adapter.

## Which history matters

The [comparison](width-retry.csv) aligns at the addition, compares
relative ticks and retains exposure, source order, ordinals, roles,
shares and masses. It allows new claim and generation numbers and
sorts each body's response records to allow reassigned field ranks.
V5 preserves the active recipe, positions and saved tick. The receiver
starts local tick zero, rebuilds handles and queues, clears organizer
impulses and regenerates dormant geometry as needed. Seven pending
bodies, eight dirty fields and one saved offset became eight pending,
nine dirty and no saved offsets. Across the four advances the receiver
evaluated 24 bodies versus 23 uninterrupted because isolated entry 13
ran once on first use. Both accumulated 22 pending flags.

The wide uninterrupted control agreed at admission. The largest
pairwise distance differences over the next four ticks were 0.437389,
0.244232, 0.177101 and 0.154984. On the first advance, removing the
self offsets of −1.18800116 at weight 6 of 18 for 7 and +0.08968735
at 6 of 13 for 9 predicts a relative x shift of +0.43739. Their signed
x gap went from −0.719524 to −0.716698 uninterrupted and −0.279308
after restart. **A wide writer and fresh wide receiver with no failed
admission matched recovery at all nine observed frames** in all six
pairs. This isolates the observed difference to normal restart history
on this sequence.

## Costs and preserved controls

Reserving wide storage at six slots adds 432 four-byte credits, 1,728 B
each to host and native relationship storage. Stable goes from 4,792 to
6,520 B and local from 2,488 to 4,216 B. Placement stays outside that bank.

Local layout samples in milliseconds follow. Setup sums base acquisition,
V5 restore, runtime, tree, common kernels and initial binding. Late pin
acquisition is separate. Retry includes the one new walk.

| Backend | Refusal | Save | Receiver setup | Late pin | Retry | First tick | Later tick median | Other edit median |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| CPU 1 | 0.193 | 4.660 | 730.65 | 10.13 | 63.95 | 49.25 | 0.205 | 0.624 |
| CPU 2 | 0.223 | 3.894 | 760.09 | 9.22 | 67.30 | 54.49 | 0.150 | 0.327 |
| CUDA | 0.233 | 4.021 | 909.74 | 9.96 | 54.19 | 144.37 | 0.412 | 0.442 |

[All samples](width-cost.csv) separate the two live admissions, refused
writer, retry and independent reset. Offer is the edit phase. Other edits
exclude that offer. Observation and audit are separate medians. Blanks
mean absent phases. Timings exclude process creation and harness checks,
can overlap other tests and describe short runs. Pool, cell and peak
process RSS overlap. Avoid summing them.

[71 stable/local comparisons](width-geometry.csv) agreed on observed
centres and poses. These cover the weight and placement cases, seven-slot
exhaustion and retry, the 1,445-tick sweep and the original live V5
exchange with sorted retirement, stale refusal, selective and all-loaded
execution, including CPU direct. The ordinary exchange uses its original
late pin. Its first trial with the 256 fixture correctly requested a
restart, so it was rerun with the original fixture.

## Reproduce

Use the [build and ordinary exchange fixture](EXCHANGE.md#reproduce)
and [placement controls](PLACEMENT.md#reproduce). Prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release,
contraction off, RTX 3060 driver 617.14. Keep connection settings,
references, saves and logs private. Generate `commands` once per
[pressure replay](PRESSURE.md#reproduce). Start in a fresh private
directory with the ordinary pin and connection exported.

```bash
set -euo pipefail
umask 077
cd "$private"
unset HCP_RESPONSE_CASE HCP_EDIT_HEAP HCP_COMPARE_RANGES HCP_WIDE_ROWS HCP_FIRST_FIT
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
for spec in bulk1 bulk2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  args=("$build/snode_cost" "${spec: -1}" "${spec%?}")
  bash "$comparison/placement.sh" "${args[@]}" "check-$spec" ./compare
  args+=("check-$spec" commands ./compare)
  bash "$comparison/pressure.sh" "${args[@]}" "ordinary-$spec"
  HCP_RESPONSE_CASE=40000 bash "$comparison/pressure.sh" "${args[@]}" "scaled-$spec"
  for n in 10 12; do
    ./compare "ordinary-$spec/repair-$n.in.log" "scaled-$spec/repair-$n.in.log" 40000
  done
done
```

Provide two additional fresh Warm databases with the same migrations.
Set `HCP_NARROW_CONNINFO` for 255 and `HCP_WARM_TEST_CONNINFO` for 256.
Seed once, then use the same references throughout.

```bash
source "$CPU/engine-env.sh"
export HCP_NARROW_CONNINFO HCP_WARM_TEST_CONNINFO
export HCP_NARROW_PINS="$private/pins255" HCP_COVER_PINS="$private/pins256"
HCP_WARM_TEST_CONNINFO="$HCP_NARROW_CONNINFO" HCP_COVER_PINS="$HCP_NARROW_PINS" \
  HCP_SEED_LATE=255 "$CPU/snode_cost" 1 exchange seed
HCP_SEED_LATE=256 "$CPU/snode_cost" 1 exchange seed
for spec in bulk1 bulk2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  bash "$comparison/width-restart.sh" "$build/snode_cost" "${spec: -1}" "${spec%?}" \
    "restart-$spec" ./compare
done
```

For the parent baseline use #620 with only the detached nested scale
switch, diagnostic reader and seed option from this change. Keep the
original descriptor, observer header check, planner and admission path.
Replay the generated `10.in` and `12.in` as in [pressure.sh](pressure.sh)
with repair and range audit enabled. Use the reporting mode below on
each output to retain the discrepancies. For the parent admission
check use the same `offer` input and each pin pair in narrow save mode.

```bash
awk -v report=1 -v skip=7 -v expected=1108 -f "$comparison/reconcile.awk" "$ten"
awk -v report=1 -v skip=0 -v expected=857 -f "$comparison/reconcile.awk" "$twelve"
```
