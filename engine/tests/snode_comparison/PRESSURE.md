# How often must an unchanged relationship move?

[Phase 4 request and input generator](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8007675400)
· [Parent study](PLACEMENT.md) · [Allocation results](pressure-ranges.csv)
· [Individual weights](pressure-weights.csv) · [Relative geometry](pressure-scale.csv)

**Keep the cheap first attempt. If it fails, first rearrange changed
lists, then release a few unchanged ranges before resorting to full
placement.** On the original 590 fallbacks, 299 had room with every
unchanged list fixed. The other 291 required movement. Across two
complete native sequences the bounded repair reduced total uploads
by 37% and displaced rows by 92%. First attempts failed more often
and the median packet grew by 28 B. I recommend this policy for the
comparison. The evidence does not establish a production allocator
or a speed ranking. Production and V5 are unchanged. Phase 5 stays held.

## Individual weights and divisors

On [#619 at `b1fa3b51`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/619)
with the new weight inputs alone, one-worker bulk reproduced admission
failure on 256 and ×43 in both layouts. Both accepted 255 and ×42.
The [driver](cover_study.inc) changes a detached copy, updates edge
contributions and existing stored masses from targets, and validates
Warm. Each six-slot run selects `7 . 0 0/1 2` and takes 16 ticks.
No variant writes V5. The two nonuniform vectors have gcd 1.

| Masses at 3000–3006 or factor | Folded 9 before → after | Largest reading | Placement credit |
| --- | --- | ---: | ---: |
| Original | 21 → 25 | 6 | 2 |
| 255 85 85 42 43 170 127 | 892 → 1,062 | 255 | 85 |
| 256 86 85 43 43 171 128 | 897 → 1,067 | 256 | 85 |
| ×42 | 882 → 1,050 | 252 | 84 |
| ×43 | 903 → 1,075 | 258 | 86 |
| ×129 | 2,709 → 3,225 | 774 | 258 |
| ×40,000 | 840,000 → 1,000,000 | 240,000 | 80,000 |

Both paths passed every case on CPU bulk with one and two workers
and actual CUDA. [Normalized trace pairs](pressure-scale.csv) required
integer division without remainder for every source, field mass and
response fraction term. The largest difference in pairwise separation
or relative component from ×1 was 0.000019074 study units, about ten
FP32 steps near x = 20. The largest mean translation was below
0.000011. Each run had 97 evaluations and 96 pending flags summed
across ticks. Fresh centres used each trace's own masses and poses.
These are observations under the [relationship criterion](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7994023976).

[Storage and decoding](cover_native.inc) follow the initial tool
inventory. A mass above 255 selects a parallel i32 weight column before
tree creation. A run expecting larger late definitions can reserve it
with `HCP_WIDE_ROWS=1`. A narrow tree cannot widen in place. Both
paths guard the 10-bit address and six-bit tag before shifting. Source
ordinals, send group ends and response roles retain their own bits.
In wide mode the same logical row indexes both columns. Context-only
tails contribute no weight. Range movement copies both columns. The
donor packet pairs old address and weight outside the bank. Each new
credit is checked during disjoint accumulation. Diagnostic binding
readback compares raw words.

The comparison accepts positive individual credits, field masses,
donor totals and combined divisors through 2²⁴, subject to the same
bound on each enclosing sum. It checks the remaining integer budget
before addition and narrows only checked values. The i32 column has
more range. FP32 represents every integer up to this inclusive bound.
Beyond it, consecutive integers can coincide. Products, positions and
centres still incur ordinary FP32 rounding. The study keeps its
6–128 slots, 32 field ranks and maximum 1,408 shared rows.

The [local binding](cover_local.inc) stores the first row and
`1 + ((total - 1) & 524287)` in the participation word for wide
responses. The five high bits of `total - 1` occupy spare weight bits
in the first row beside its length and role. This keeps participation
nonzero even at row zero for a multiple of 524,288. The [walk](cover_frontier.inc)
reconstructs the cached divisor with a shift, mask, multiply and add
from the already needed first row. Stable uses its existing divisor
slot. Leaf specializations retain their known mass. General wide
reads load one extra integer per weighted row instead of extracting
eight bits. No tick repeats the divisor reduction or performs allocation.

At 432 rows, wide storage adds 1,728 B per book, including the host
mirror's corresponding increase. The local native book grows from
2,488 to 4,216 B and stable from 4,792 to 6,520 B. Placement takes
8 B per credit versus 4 B narrow. Local edit uploads were 956 B
original, 1,392 B at 256 and 1,384 B at ×43. The [cost table](pressure-weights.csv)
separates book, cell, upload, edit, first tick and median remaining
tick times. For local ×1 / 256 these warm medians were 124 / 124 µs
on CPU 1, 111 / 116 µs on CPU 2 and 303 / 242 µs on CUDA. Short
samples can overlap other checks and do not isolate load latency.

## Deciding whether movement is necessary

The two [crowded sequences](pressure.sh) use original masses and
fixed 464- and 480-row banks. There are no intervening ticks.
Excluding setup, the 10-slot run had 40 repeats, 52 refusals and
1,108 changes. The 12-slot run had 33, 310 and 857. Both policies
refused the same requests with the same required row counts on every
backend. Each full observation audits the projection and covers
claims, dormant offsets, queues and pending work. Refusal checks the
entire repeated diagnostic. Each sequence advances twice at the end.

The **base** policy is #619 local first fit then complete placement,
with the current instrumentation. It reuses starts on shrink and
fills gaps in key order. A failed first attempt triggers a fallback.
A complete placement pass is a separate event. An unchanged list is
a surviving key with identical encoded rows, including regenerated
lists that compare equal. The stricter count of displaced lists
outside the update set is reported separately. A changed start counts
as movement. A refreshed response descriptor can have the same start.

With `HCP_COMPARE_RANGES` on the base run, a second host proposal
reads the same committed plan before native dispatch. Only the base
packet is sent. [The repair](cover_relocation.inc) pins unchanged
lists at their prior offsets. It sorts all remaining lengths largest
first and places them into the coalesced free space. This allows
adjacent growth and reuse of holes left by other changed lists.
For fixed anchors, only remaining capacities matter. Every placement
inside one hole can be slid to an end. Equal capacities are symmetric.
Exhausting this search proves a move is necessary. Hitting the
4,096-node budget leaves the question open.

| Same prior layout, excluding setup | Cases | Median unchanged lists moved, base / repair | Median such rows, base / repair | Median packet B, base / repair |
| --- | ---: | ---: | ---: | ---: |
| Fixed placement found online | 296 | 46 / 0 | 282 / 0 | 4,424 / 1,602 |
| Fixed placement impossible | 291 | 48 / 3 | 295 / 4 | 4,432 / 1,724 |
| Budget reached, fixed placement found offline | 3 | 29 / 2 | 88 / 3 | 4,544 / 3,912 |

When the fixed search fails, release one list at a time, favoring
the most adjacent free space per released row. Retry with 128 nodes
after each release, up to 12 releases. Complete placement in key order
always remains available when the live total fits. Among the 291
necessary cases, 68 moved exactly one list, attaining the minimum
list count. One needed the final fallback under this policy. The
median number of address words changed by moving unchanged lists
fell from 78 to 9. One-worker median proposal peak fell from 67,528
to 45,244 B. These are achievable costs. There is no general
minimality claim.

A separate diagnostic build increased the fixed search to 4,194,304
nodes and allowed 24 releases. The same three fixed questions stayed
open and their proposal encoding took 45–62 ms. A scratch trace of
free lengths and loose lengths after sorting gave an easier offline
check. The [explicit assignments](pressure-witnesses.csv) resolve all
three, plus three budget hits on the independent repair history.
Each group gives a hole capacity followed by the lengths placed there.
Zero denotes an empty hole. The placed lengths match the requested
multiset exactly and no group exceeds its capacity. Equal-length
keys are interchangeable for this feasibility test. The offline
assignments did not change native execution or timings.

## What changes over a complete run?

At 463/464, base direct disclosure ran complete placement, moving
60 unchanged lists occupying 304 rows. The bounded repair also
fell back here. There were seven one-row holes, only one free row
at completion and no loose list shorter than three. At least one
unchanged range had to move. [An offline placement](pressure-direct.csv)
shows that 11 unchanged lists totaling 27 rows suffice. Keep all
unlisted keys at their common-state offsets. Place the listed keys
at their given offsets. The result has 463 distinct occupied rows.
I found this upper bound by sampling subsets of short ranges and
placing lengths into the resulting gaps. This layout was checked
offline only.

The first stage to 448 rows kept all unchanged lists fixed with
repair. Completing that staged disclosure still needed movement
and ran complete placement. Both routes and reopening completed at
463. Saved zero offsets required no donor data. In 20 fold/reopen
cycles after direct success, base entered complete placement all
20 times. Every reopening recreated the preceding open arrangement
and moved zero unchanged lists. Each sent four response headers and
704 B. Repair avoided every complete pass, also moving zero unchanged
lists. It changed four starts on the first reopening, sending 1,136 B,
then restored its own prior open arrangement 19 times at 704 B.

| Across the same 1,965 accepted changes | Base | Repair |
| --- | ---: | ---: |
| Failed first attempt | 590 | 814 |
| Complete placement passes | 590 | 26 |
| Edits moving unchanged lists | 588 | 483 |
| Unchanged lists moved | 26,825 | 3,167 |
| Of those, outside the update set | 26,348 | 3,129 |
| Rows in moved unchanged lists | 163,331 | 13,843 |
| Address words changed for those lists | 43,187 | 5,875 |
| Response header pairs sent, all causes | 22,589 | 8,713 |
| Total upload B | 3,864,932 | 2,428,028 |
| Median upload B | 1,112 | 1,140 |
| Maximum proposal peak B | 80,356 | 76,628 |
| Maximum packet vector capacity B | 8,192 | 7,424 |

The base fallbacks split 274 and 316 by slot count. Median base
upload was 4,430 B with fallback and 920 B otherwise. Of 672 changes
ending at ≥95% occupancy, 382 triggered base fallback and 475
triggered repair. Median uploads there fell from 3,686 to 1,406 B.
Repair's own history required moving unchanged ranges 480 times.
331 fixed placements succeeded online and three more were feasible
offline. Smaller transfers today can leave more fragmented space
tomorrow. The extra search adds host edit work only. The ordinary
1,444-pair exposure sweep never reached fallback.

| Backend | Crowded median edit µs, base / repair | Mixed warm active tick µs, stable / local |
| --- | ---: | ---: |
| CPU bulk 1 | 392 / 384 | 162 / 154 |
| CPU bulk 2 | 385 / 382 | 150 / 140 |
| CUDA | 421 / 406 | 270 / 278 |

The [crowded motion traces](pressure-motion.csv) compare both
policies through both advances. All nine pairs agreed on the ledger,
poses and centres. The [80 stable/local pairs](pressure-geometry.csv)
also agreed. Maximum component error against fresh centres was below
0.000004 study units. The seven-slot controls used 283 and 219 rows.
The 475/464 refusal preserved 40 pending bodies and eight dirty fields.
The 445-row retry advanced. All 12 [extended runs](pressure-ticks.csv)
agreed with their final-only readouts. The 193-tick mixed runs had
9,583 invitations and 1,875 reservations. No tick compiled or
explicitly transferred data.

[Fresh restart](pressure-restart.csv) included CPU direct with both
worker counts, both observation schedules and selective and all-loaded
execution. Sorted batch retirement and stale refusal precede the
tick-9 mixed save. A fresh process reacquired the pins, checked the
active boundary, rebuilt queues and history and continued six ticks
with further edits. Each runtime compiled the four common kernels
and one walk per definition, three initially and one on late admission.

## Reproduce

Use the [parent setup](PLACEMENT.md#reproduce) with this comparison
atop `b1fa3b51b51d8b1c5d2a103f3e6cad0487553425`, prepared source
`b689eb9f7526761b42d061f950d49244d478551f`, Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`, Clang/LLVM 15 Release,
contraction off, RTX 3060 driver 617.14. The parent loop covers weights,
capacity, sweep, motion and restart. Keep all private data local.
For the pressure input, use the [supplied CPython 3.12 generator](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8007675400)
from the comparison directory. At the placeholder inside the loop
emit `print("\n".join(commands))`. Redirect the whole stream to
`$private/commands` once. The runner checks the concatenated digest.

```bash
set -euo pipefail
umask 077
cd "$private"
unset HCP_FIRST_FIT HCP_EDIT_HEAP HCP_COMPARE_RANGES HCP_PRESSURE HCP_LAYOUT_TRACE HCP_WIDE_ROWS
for spec in bulk1 bulk2 cuda2; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  source "$build/engine-env.sh"
  bash "$comparison/pressure.sh" "$build/snode_cost" "${spec: -1}" "${spec%?}" \
    "check-$spec" commands ./compare "serial-$spec"
done
source "$CPU/engine-env.sh"
HCP_EDIT_HEAP=1 HCP_COMPARE_RANGES=1 bash "$comparison/pressure.sh" \
  "$CPU/snode_cost" 1 bulk check-bulk1 commands ./compare paired
```

[The extractor](range-summary.awk) excludes setup and keeps request
numbers one-based within each batch. The ranges CSV groups by backend,
policy, slot count and sample. `high` uses the inclusive 95% cutoff.
`first` means first attempt succeeded. Paired groups compare the
serial base edit with the matching host-only shadow by request number.
`fixed` marks a search witness, `necessary` a complete negative search,
and `budget` the three offline witnesses. Movement counts sum lists
and rows across edits. Each moved unchanged field changes three
address words, a send list two and a response one. The header column
counts all transmitted response pairs. Planning and patching costs
are included in edit time. Shadow patch times include the heap probe.
The peak columns on all backends refer to the separate one-worker
[host allocation replay](PLACEMENT.md#spending-the-last-row). They
exclude native buffers and existing state. Times are milliseconds,
storage and transfers bytes and process RSS KiB. Serial pressure and
extended motion timings exclude the shadow. Short checks can overlap.

To reconstruct the offline feasibility inputs in a scratch build,
log `holes` lengths and `loose` sizes immediately before the recursive
search in [fit](cover_relocation.inc) when `released == 0`. Replay
the paired commands. Match each witness by policy, slot count and
request. For base, use the shadow proposal. To check the direct map,
use the cycle log's `ranges` before and after the initial opening.
Keys are field rank, 32 + slot for sends and 32 + slots + body address
for responses. The scratch diagnostics and offline assignments
are independent of the reported native timings.
