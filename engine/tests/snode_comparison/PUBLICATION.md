# What has to finish before a pose can change?

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8005231873)
· [#616 control](FRONTIER.md) · [commands](publication.sh)
· [host](publication-host.csv) · [ticks](publication-ticks.csv)
· [geometry](publication-geometry.csv) · [restart](publication-replay.csv)

**Keep the boundary between field completion and pose commit.** Independent
fields can finish together. Commits can also run together after the last
old-pose read. The small active sets here make that split expensive.
The largest space savings come from sharing pinned definitions and
replacing worst-case row slices with relocatable lists. This is a
single-level native comparison. Production, V5 and the Phase 5 hold
remain unchanged.

| HCP_PUBLICATION with HCP_FRONTIER=1 | Host | Rows | Publisher |
| --- | --- | --- | --- |
| unset | #616 | fixed | serial |
| shared | common pins, declared-path index, one mirror | fixed | serial |
| compact | shared | concatenate all current lists | serial |
| stable | shared | retain fitting ranges, first fit for growth | serial |
| parallel | shared | same as stable | two ordered parallel ranges |

## Work behind one edit

The [513-tick sequence](publication.sh) with 64 participants first
discloses 7/2 after tick 128. The control still sends 652 B at both
six and 64 participants. In one two-worker run it copied the proposal
in 20 µs, validated in 49, projected 7 in 47, merged in 65, indexed in
23, built the ledger in 56, bound pins in 11, built the patch in 48
and released the superseded plan in 40. The 531 µs request includes
transfer, two launches and two synchronizations. Display, uncached
reprojection, queue inspection and heap accounting are separate.

[Host replay](publication-host.csv) uses one CPU worker. It repeats
three cases 20 times, returning to the starting selection between
changes. The 0/0 test precedes the 2 test. That matters for stale
inactive words. At 64 residents the first 2 packet **in this sequence**
is 644 B in fixed storage. The table gives median request times in µs
and the first packet for that opening.

| Layout | Exact repeat | Add 7/0/0 | Add 7/2 | Packet B |
| --- | ---: | ---: | ---: | ---: |
| Control | 412 | 475 | 494 | 644 |
| Shared | 3 | 435 | 445 | 644 |
| Compact | 3 | 444 | 471 | 4,420 |
| Stable | 3 | 505 | 532 | 836 |

* An exact match to the accepted exposure and ordered paths advances
  only the request stamp. There is no copy, validation, upload or
  dispatch. An invalid request still takes the refusal path.
* Showing 0/0 redistributes mass in fields already supplied by 11
  and others. Showing 2 opens mQ. Folded 9 must now supply four units
  alongside two each from 7 and 7/2. Five source lists change and six
  bodies wake. The unrelated group can sleep. These credits require
  latent contributions even from a fragment that opens no such field.
* [Fragments](cover_fragments.inc) own their slices and share immutable
  tool storage. The command set can only append pins. A new tool
  collection gets a new allocation. Surviving fragments retain the
  allocation their branch pointers reference. The catalogue groups
  structural rows once per roster, retaining path order. Root lookup
  uses the resolved branch even when the root is hidden. The pin
  recount loses 96, 4,736 and 17,664 row tests at 6, 64 and 128 live
  entries. Binding existing tickets and checking declaration sizes
  still cost 7 µs at 64 in shared mode.
* After `select 9 0 1 2`, showing 2 on 7 visits one donor node
  instead of seven. With the repeat shortcut disabled a detached
  #616 plan agreed on **all 1,483 packets** including admission.
  Donor visits fell from 4,634 to 3,494. Only geometry lanes consume
  donor lists. The unchanged hidden root never reads the omitted list.
* Sorted release checks current address, generation and pin before
  removal. An address index and one filter per collection replace
  repeated roster scans. Removing 60 took 46 µs in the control and
  14 µs shared, excluding device work. A retirement rebuilds pending
  lists from survivors. Rejected edits preserve the committed mirror,
  native state, pending work and clock.
* Changes still copy and validate the entire Warm proposal. This
  preserves the existing validation boundary. Merging every fragment,
  indexing all addresses, rebuilding the ledger and comparing every
  active range are implementation costs. Only changed credits and
  recipients require new bindings. At 64 the shared opening still
  checks 673 destinations. A future reverse index would need to find
  folded suppliers and readers as well as the opener.

## Where the bytes go

At 64 slots just after disclosing 7/2 with 64 residents, 74 declared
paths include 67 live bodies. Eleven fields have 90 sources. The 273
payload words comprise 90 field rows, 90 sends, 92 responses and one
donor. All entries below are bytes.

| Native booking | Fixed | Compact or stable |
| --- | ---: | ---: |
| Lane, body and field headers | 23,552 | 23,552 |
| Response totals, receiver ends, send ends, participant list | 2,688 | 2,688 |
| Explicit send starts | 0 | 256 |
| Used rows | 1,092 | 1,092 |
| Unused row reservation | 74,684 | 2,492 |
| **Binding table** | **102,016** | **30,080** |
| Complete root cell including table | 161,776 | 89,840 |
| Ordinary read | 6,656 | 6,656 |
| Audit read including table and queues | 138,896 | 66,960 |

The headers still reserve eight body cells per lane and 32 field
slots. Only 74 of 512 body headers describe paths. The fixed bank
allows 16 reads and eight donors per body, 64 sends per lane and
80 rows per field here. The alternative reserves 384 + 8 × slots
rows across all lists. None of these fixture budgets or the packed
10/8/6-bit row encoding is an engine requirement.

Outside the table, each of four pin queues reserves 64 addresses
(1,024 B total), though at most 64 are queued together. Lengths
take 20 B. Changed keys, commits and two counts reserve 128, 2,048
and 8 B. Direct per-pin reservation avoids a shared allocator during
concurrent wakes. The audit exposes 1,040 B of lengths and addresses
including unused tails. Full observation can hold the previous audit,
current audit and ordinary view together, plus decoded maps. These
buffers never supply motion. The diagnostic transfer grew by the
queue evidence even in the control.

[Plan::patch](cover_study.inc) compares distinct destinations against
the committed image. After dispatch it moves the single mirror to the
new plan and applies the transmitted pairs. The control copies the
entire mirror. Both retain a flat scratch header with expanded rows
(47,104 B vector capacity here). The detached heap replay measures
linked scalar C++ allocation requests for a freshly reconstructed
dense roster and a simultaneous proposed opening, including its packet.

| Layout | Standing | Both live | Peak through both constructions |
| --- | ---: | ---: | ---: |
| Control | 821,508 | 1,029,904 | 1,083,520 |
| Shared | 357,768 | 459,224 | 524,708 |
| Compact | 285,832 | 391,064 | 452,772 |
| Stable | 292,552 | 401,064 | 459,492 |

The sizing replay fills missing admission seeds locally. It does
not infer live poses. A fresh catalogue may have fewer tool
generations than a long-lived session. These figures exclude the
runtime, code, trace, connection, allocator overhead and allocations
outside the linked probe. RSS and reserved pool bytes overlap other
measurements. Smaller cells alone do not predict process memory.

Fixed offsets allow direct leaf and send indexing. Concatenation
keeps rows contiguous but shifts unrelated lists. With 128 residents
its first host replay opening moved 7,492 B. Stable placement keeps
survivors that fit their ranges, reuses holes and falls back to
repacking on fragmentation. It sent 836 B at 6, 64 and 128 residents
in that replay. No sweep needed the fallback. It pays for range
maps and extra offset reads. At 64 its median opening patch took
71 µs against 38 µs shared. Stable body addresses do not require
stable payload offsets.

## What the publisher orders

[The walk and publisher](cover_frontier.inc) keep one compiled walk
per definition. Walks write trial poses and retain the old poses,
combine weighted displacements per occurrence and shared key, mark
dirty fields once, and enqueue moving or carried bodies for commit.
The parallel variant emits two top-level range tasks and a count reset
in one compiled publisher.

1. A field owns its centre, moments, correction and history. Shared
   fields apply the accumulated displacement. Local fields still need
   the old and trial positions of their ordered sources and organizer.
   The difference of the two relative means supplies the impulse.
   Expiry wakes the organizer even if its new impulse is zero.
2. Once every relative read has finished, each commit owns one pose.
   It copies the trial value and invites that body. Only then may the
   counts reset. Observation and the next command follow synchronization.
3. Concurrent invitations atomically set the body pending flag and
   claim the lane. Only the first lane claim reserves an index by
   atomic addition on that pin's length. The next walk consumes the
   completed queue. Edit invitations remain serial. The diagnostic
   checks every live queue entry against pending bodies grouped by
   pin and current address, rejects duplicates and checks for omissions.
   It also checks the arithmetic, history, wake reasons, current claims,
   folded offsets, unchanged refusals and native table.

At 64 slots and 16 residents, 24 blocks admit 12 leaves, advance
eight times, and remove them. Successive blocks alternate x ranges
17–28 and 47–58. A final tick follows retirement. This changes the
definition mix independently of resident count. The pulses come from
admission at the stated poses. There is no injected motion.

| Leaves | Walks | Active / idle ticks | Commit rows | Invitations → unique lanes | History invitations |
| --- | ---: | ---: | ---: | ---: | ---: |
| Separate mZ group | 4 | 84 / 109 | 492 | 1,566 → 425 | 91 |
| All same pin as 11 | 3 | 193 / 0 | 3,269 | 12,895 → 2,883 | 386 |
| Six of each | 4 | 193 / 0 | 2,261 | 9,583 → 1,875 | 386 |

In the mixed run the two groups move independently while mR and
mU can both invite the same leaf. Up to 40 calls in one tick
coalesced behind existing lane claims. These are logical attempts
derived from checked scatter, impulse and commit events. They measure
contention opportunities, not hardware stalls. No queue violation or
partial frame was observed. With four walks the first 192 ticks used
five launches and five synchronizations each. Last exit removed one
walk from tick 193. Tick traffic and tick compiles were zero.

### Active versus idle

At six residents increasing capacity from six to 64 left 154 lane
visits and 206 commits. At 64 residents the same script visited
270 lanes and committed 264 bodies. All three cases had 51 active
and 462 idle ticks. The owner still dispatches each live definition
and publisher even for an empty device range. A host readback to
discover emptiness would introduce another dependency.

The following medians are µs with full observation **outside** the
timers. The first two columns are whole ticks in the 64-resident
study. The last two use the continuously active mixed study at
16 residents. One-worker results use the isolated repeat because
the first run overlapped local checks. Both runs are in the CSV.

| Backend and layout | Active | Idle | Mixed tick | Mixed publisher |
| --- | ---: | ---: | ---: | ---: |
| CPU 1 fixed | 150 | 148 | 141 | 26 |
| CPU 1 stable | 138 | 140 | 139 | 26 |
| CPU 1 parallel | 171 | 167 | 173 | 52 |
| CPU 2 fixed | 127 | 133 | 132 | 31 |
| CPU 2 stable | 126 | 140 | 125 | 30 |
| CPU 2 parallel | 165 | 165 | 175 | 63 |
| CUDA fixed | 278 | 204 | 234 | 53 |
| CUDA stable | 278 | 290 | 237 | 53 |
| CUDA parallel | 260 | 202 | 253 | 67 |

On CPU the extra range scheduling and atomic claims together cost
more than serial completion at these sizes, even with empty ranges.
Keep the serial publisher here. Direct indexing saved some host
patch work but showed no consistent tick advantage. The added offset
loads and row locality are measured together.

**CUDA timing remains variable.** Reversing variant order in fresh
processes moved mixed stable and parallel publisher medians to
73 and 68 µs. For the 64-resident final-only study the stable tick
median changed from 176 to 269 µs, parallel from 249 to 286 µs
and fixed from 266 to 184 µs. Neither ordering establishes a CUDA
winner. All 24 repeated traces agreed with their originals and
all 94 host and long full/final-only pairs agreed at final readout.
No geometry change explained the timing shifts.

## Live replay and reconstruction

The [restart matrix](publication-replay.csv) repeats the
[exchange sequence](exchange.sh) in CPU bulk and direct modes at
one and two workers and actual RTX 3060 CUDA bulk with two host
workers. Each policy ran with full and final-only readout, saving
then exiting before the fresh receiver. Both policies retained
three initial walks and compiled one new walk at late admission
in each process. Four common kernels bring each total to eight.
The incomplete cover, over-budget batch, duplicate and stale
tickets left pending work and the previous observation intact.
The retry, zero-offset return, hidden connector and same-address
reuse all passed.

V5 preserved the mixed disclosure and poses at saved tick 9.
Reacquiring the same pins rebuilt roles, queues, addresses and
moments at local tick zero with first-use invitations, zero initial
impulses and no dormant offsets. Six more ticks included further
disclosures and a transient arrival. The [original restart
boundary](EXCHANGE.md#restart-and-independent-checks) still applies.
Transients leave before saving. This does not extend multi-publication
restart or add neighbours to the live fixture. The independent
context and pair controls ran separately.

The [trace comparison](publication-geometry.csv) uses the original
#616 logs on the same pins for save, restore and the 38 × 38 sweep.
It pairs long runs against this binary's instrumented serial control.
All 59 comparisons agreed on selections, claims, fields, roles,
ordinals and integer shares. There were no observed pose or centre
differences. Each sweep checked 2,929 frames including 1,445 advances,
9,903 evaluations and 818 pending body observations on advances.
The maximum error against a fresh weighted centre across all cases
was below 0.000005 study units. The [relationship criterion](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7994023976)
allows native summation order and unconstrained motion. The observed
agreement does not impose a settling tick or bitwise replay rule.

## Reproduce

Follow [the original setup](FRONTIER.md#reproduce) for the two
synthetic Warm publications, private working directory, comparison
binaries and trace reader. Parent `1e15d08946bde4a9a9caa448fbc187e9aa39c3ee`,
prepared reference `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi `a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15
Release, FP32 contraction off, CUDA driver 617.14. Use this PR's
comparison sources. Keep all connection data, binary checkpoints
and raw logs in the private directory.

```bash
set -euo pipefail
umask 077
cd "$private"
export HCP_FRONTIER=1
unset HCP_VERIFY_PATCH HCP_HOST_HEAP
for spec in bulk1 bulk2 direct1 direct2 cuda2; do
  mode=${spec%?}
  workers=${spec: -1}
  build=$CPU
  if [[ $mode == cuda ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  binary=$build/snode_cost
  export HCP_PUBLICATION=parallel HCP_COVER_SLOTS=6
  bash "$comparison/exchange.sh" "$binary" "$workers" "$mode" "new-$spec"
  if [[ $mode == direct ]]; then continue; fi
  run=("$binary" "$workers" exchange "$mode" selective save)
  bash "$comparison/exchange-covers.sh" | "${run[@]}" "sweep-$spec.v5" full > "sweep-$spec.log"
  if [[ $spec == bulk1 ]]; then
    bash "$comparison/exchange-covers.sh" | HCP_PUBLICATION=shared HCP_VERIFY_PATCH=1 \
      "${run[@]}" verified.v5 full > verified.log
  fi
  cases=(steady-2-6 steady-2-64 steady-60-64 add-12-64 related-12-64 mix-12-64)
  if [[ $spec == bulk1 ]]; then cases+=(host-2-6 host-2-64 host-60-64 host-124-128); fi
  for cfg in "${cases[@]}"; do
    IFS=- read -r kind n slots <<< "$cfg"
    export HCP_COVER_SLOTS=$slots
    bash "$comparison/publication.sh" "$kind" "$n" > "$cfg.in"
    sides=(control stable parallel)
    if [[ $kind == host ]]; then sides=(control shared compact stable); fi
    for side in "${sides[@]}"; do
      unset HCP_PUBLICATION
      if [[ $side != control ]]; then export HCP_PUBLICATION=$side; fi
      for cadence in full thin; do
        unset HCP_HOST_HEAP
        if [[ $kind == host && $cadence == full ]]; then export HCP_HOST_HEAP=1; fi
        f=$cfg-$side-$spec-$cadence
        "${run[@]}" "$f.v5" "$cadence" < "$cfg.in" > "$f.log"
      done
      ./compare "$cfg-control-$spec-full.log" "$cfg-$side-$spec-full.log"
    done
  done
done
```

Times are milliseconds in the CSVs. The host file uses thin request
medians, with one final removal. Counts and first packet refer to
the first instance of the named edit. Blank cells denote skipped or
inapplicable phases. The heap columns use a separate full replay.
The ticks file counts all advances. Warm medians exclude the first
dispatch and the last post-retirement tick. Full readout supplies
the actual lane stamps for active and idle classification. The
publisher timer covers launch including synchronization. Thin
timings use only a final observation. `packet3` is the third
transfer including initial admission. The restart file uses full
runs, edit medians excluding late compilation and tick medians
excluding the first tick. Setup times include the nested compiler
cost. Direct mode bypasses explicit upload and readback wrappers.
Geometry follows [the #616 column definitions](FRONTIER.md#reading-the-files).
