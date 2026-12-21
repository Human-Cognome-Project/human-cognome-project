# Adjacent composition boundaries in the retained tick

## Study and readback

The probe opens one Warm v3 composition in an ordinary prepared
`ActiveSession` on main at `da4ea612`. Entry 7 is parent P. Tile A
at path `[0]` exposes three mass-2 byte slots. Tile B at `[1]` is a
folded mass-6 peer built from the same byte definitions. The parent
has mass 12. The fixture uses matching axes and unit scale at both
boundaries. Both tiles start at X = `5.461805344` in P, with A's
bytes seeded from the geometry held in #577. The FP32 study
positions recover local X `(−2.875, −0.291666508, 2.8125)`.
Other membership targets come from the ordinary composed planner.
A's initial whole target is X = 6.
[Investigation handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation)
[Held-child reference](https://github.com/Human-Cognome-Project/human-cognome-project/blob/67493e6ccc0adc2fa269292d1cb46cc0b82a701b/engine/docs/ORDERED-CODE-GEOMETRY.md#centroid-self-across-live-child-publications)

Each row below gives the selected packet's source tick and the
receiving tick. The local centres come from the actual member
positions relative to their receiving centroid. Each member has
equal mass within the boundary, and unit scale leaves the change
in enclosing units numerically equal to the local difference.
All entries show X. The JSON includes every receiving row and
exact weight, and verifies the rounded native publication from the
prior packet offsets and accepted outer carry.

| Receiver | Source → receiving tick | Local member centre before → after | Member change | Enclosing start | Native preferred target | Other native targets | Enclosing publication |
| --- | --- | --- | ---: | ---: | ---: | --- | ---: |
| A | 0 → 1 | −0.118055503 → −1.539930026 | −1.421874523 | 5.461805344 | 5.343750000 | 5.461805344, 6.000000000 | 5.601851463 |
| A | 1 → 2 | −1.539930026 → −2.832247734 | −1.292317708 | 5.601851463 | 4.061921597 | 4.724102974, 4.820023060 | 4.535349369 |
| A | 2 → 3 | −2.832247734 → −3.270344734 | −0.438097000 | 4.535349369 | 1.703101635 | 3.586595058, 3.767566204 | 3.019087791 |
| P | 0 → 1 | 5.461805344 → 4.724102974 | −0.737702370 | 0 | 5.461805344 | −1.000000000 | 2.230902672 |
| P | 1 → 2 | 4.724102974 → 3.586595058 | −1.137507915 | 2.230902672 | 6.955005646 | 0.365451336 | 3.660228252 |
| P | 2 → 3 | 3.586595058 → 2.353109837 | −1.233485222 | 3.660228252 | 7.246823311 | 1.546476841 | 4.396650314 |

Each of A's three rows carries weight 6, giving divisor 18. Each
of P's two rows carries weight 12, giving divisor 24. On tick 1
A moves by `+0.140046120` in P and B moves by `−1.615450859`. Their
equal-mass aggregate is `−0.737702370`. The held-child reference
would give `+0.134548664` with A's measured #577 motion and a
stationary B. The observed change comes from the completed
positions of both active tiles.

## Publication order and the missing self input

The planner binds a `LiveRefreshOrganizer` and direct member
participations for each boundary. During tick N, the target
kernel reads the selected packets from completed tick N−1.
`TickExecution::run_hierarchy` visits P before A and B and then
visits the exposed bytes. A deeper pass composes its correction
with the enclosing frame's accepted displacement. The field poll
then reduces the direct members' candidate positions and publishes
the next selected centre with the tick. A changed packet wakes
recipients for their next body pass.
[Organizer binding](https://github.com/Human-Cognome-Project/human-cognome-project/blob/da4ea61228463ea0f9c8034d6c464ba7807570d7/engine/src/assembly/structural_admission_plan.cpp#L621)
[Frame dispatch](https://github.com/Human-Cognome-Project/human-cognome-project/blob/da4ea61228463ea0f9c8034d6c464ba7807570d7/engine/src/field/tick_execution.cpp#L1033)
[Packet publication](https://github.com/Human-Cognome-Project/human-cognome-project/blob/da4ea61228463ea0f9c8034d6c464ba7807570d7/engine/src/field/live_hierarchy.cpp#L1175)

The member-field poll produces an absolute selected centre for
both A and P. `publish_target` consumes that packet directly in
the organizer's one full-mass preferred row. The missing
connection at both boundaries is the completed direct members'
**change of local barycentre**, expressed in the receiver's
enclosing units and carried once into the intended
`x + Δmembers` self target. On tick 2, P reads packet X =
`6.955005646` from the previous completed pose. Applying the
measured tick-1 member change once to P's tick-2 start would
give self X = `1.493200302`. The trace establishes the
current consumption order and leaves the consume timing for the
new self input open.
[Current preferred target read](https://github.com/Human-Cognome-Project/human-cognome-project/blob/da4ea61228463ea0f9c8034d6c464ba7807570d7/engine/src/field/live_hierarchy.cpp#L296)
[Composition contract](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#composition-scale-and-the-construct-origin)

The separately reviewed physical-neighbour mode in #575 rejects
organizer, contextual-recipient and moving-frame bindings at live
hierarchy admission. The probe uses the held-child pose as a start
and lets the ordinary composed membership rows drive its ticks.
[Physical-neighbour admission](https://github.com/Human-Cognome-Project/human-cognome-project/blob/091d901c8005d801aa77fd1e15a3ec0d2eb2ba26/engine/src/field/live_hierarchy_refresh.inc#L496)

## Sibling read at the same pose

At tick 3, byte occurrence `7/[0,2]` supplies the point in A.
The destination is tile B at `7/[1]`. Their nearest shared
enclosing frame is P at `7/[]`.

| Coordinate at tick 3 | X |
| --- | ---: |
| A connector in P, scale 1 | 3.019087791 |
| B connector in P, scale 1 | 1.687131882 |
| Point in A | −3.224555016 |
| Point after ascent to P | −0.205467224 |
| Point after descent into B | −1.892599106 |
| Point after return to A | −3.224555016 |

Y and Z are zero. The completed native responses of A and B
to the same parent packet independently give their relative
connector displacement. The fixture uses the same accepted
positions to ascend and descend in FP32, and recovers A's
original point exactly. Translating the completed pose by one
base unit on X preserves the two connectors and all three
byte positions in A. The main-path check uses occurrence
identities and frame placements from the report. The native
owner-local key lookup is on the separate open addressing
branch. [Addressing contract](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#opening-an-objects-address-space)
[Native addressing PR #559](https://github.com/Human-Cognome-Project/human-cognome-project/pull/559)
[Connector walk on #559](https://github.com/Human-Cognome-Project/human-cognome-project/blob/2d14edd1/engine/src/field/live_composed_coordinates.inc#L32)

## Reproduce

```bash
cmake --build "$BUILD" --target viewport_prepared_retained_profile_test
source "$BUILD/engine-env.sh"
ctest --test-dir "$BUILD" -R '^viewport_(composed_(capacity_retry|restart_cover|organizers|boundaries)|point_targets|prepared_retained_profile_(1|2)_(bulk|direct))$' --output-on-failure
"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-boundaries > "$EVIDENCE/composed-boundaries-cpu.json"
"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-boundaries --cuda > "$EVIDENCE/composed-boundaries-cuda.json"
diff -u <(jq -S 'del(.backend)' "$EVIDENCE/composed-boundaries-cpu.json") \
        <(jq -S 'del(.backend)' "$EVIDENCE/composed-boundaries-cuda.json")
```

Native CPU and CUDA produced identical normalized traces with
bulk transfer in the Clang 15 Release build using Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. The sorted JSON
after removing the backend label had SHA-256
`f606f7d26c3cd3986ce47f50825f65e15f2984798823efa9c41edce8e14c56e9`.
The CPU direct-transfer run also matched that trace.

## Organizer self input on the ordinary Warm v3 path

An advancing tick reduces the same direct member cohort at its two
accepted poses. At each pose it subtracts the organizer's origin,
then calculates the FP32 barycentre from the exact source counts.
The positions already use prepared study units. The difference of
the two centres therefore enters the enclosing average in those units.
The organizer supplies one response with its full receiving mass,
including when the difference is zero. The other rows read their
selected points. Once the weighted average is complete, the body pass
adds the accepted parent carry and applies the retained rounding rule.

A new or replaced member cohort starts with zero displacement, as
does a V5 pose restore. An advancing tick spends the completed input
and supplies the next one.
A refused tick preserves the input. A zero-duration publication also
preserves it until motion resumes. The previous absolute-point
controls are available through `--composed-boundaries` and the
[two-group byte fixture](../../research/field/two-group-bytes/README.md).

The adjacent-boundary fixture uses the same unit-scale poses and
exact receiving weights as the preceding probe. It checks the native
rows against the direct members' actual accepted positions. P's two
rows each have weight 12. A's three rows each have weight 6. The
trace reports each selected point, row weight, carry and rounded
position. Both tiles use one addressing level. This checks nested
frame carry. The following table and digest record the earlier
[organizer control at a5ce0bda](https://github.com/Human-Cognome-Project/human-cognome-project/pull/581).
The [shared-field control](#shared-field-control) below records the
changed source positions. All coordinates below show X.

| Receiver | Source poses | Receiving tick | Self offset | Divisor | Parent carry | Published position |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| P | Admission | 1 | 0 | 24 | 0 | −0.500000000 |
| A | Admission | 1 | 0 | 18 | −0.500000000 | 5.141202927 |
| P | 0 → 1 | 3 | −0.718027115 | 24 | 0 | −1.109013557 |
| A | 0 → 1 | 3 | −1.421874762 | 18 | −0.609013557 | 3.947072029 |
| P | 2 → 3 | 4 | −0.723674774 | 24 | 0 | −1.506097555 |
| A | 2 → 3 | 4 | −0.624348879 | 18 | −0.397083998 | 3.336552620 |

The fixture refuses an under-budget tick after tick 1 and completes
tick 2 at zero duration. Tick 3 reads the change from poses 0 and 1,
and tick 4 reads the change from poses 2 and 3. The one-boundary
control in `retained_centroid_targets_test` translates two mass-2
members with their mass-2 organizer. Their absolute centre advances
from 2 to 6, 7 and 7.25. Their local centre stays at 2, so the exact
self weight of 2 contributes zero displacement to the divisor of 4.

The sparse control grows the retained storage between two ticks.
On tick 2 one member moves from 2 to 2.25 while its sibling stays at
2 and the organizer stays at 4. Both sleeping records supply their
accepted coordinates. With equal member masses the local centre
changes from −2 to −1.875, giving a self offset of +0.125. The test
checks the evaluated records as well as the organizer's native input.

The [expiration control](https://github.com/Human-Cognome-Project/human-cognome-project/pull/581#issuecomment-7890798849)
starts four equal masses at X = (0, 3, −9, 9). P carries C, G pulls C,
and T pulls P and G. Each of P's three rows has weight 2. Selective
and `AllLoaded` execution gave the same poses on CPU and CUDA.

| Advancing tick | P offsets (local, self, T) | Accepted X (P, C, G, T) |
| ---: | --- | --- |
| 1 | 0, 0, +9 | 3, 0, 0, 9 |
| 2 | 0, −6, +6 | 3, 0, 4.5, 9 |
| 3 | 0, 0, +6 | 5, 4.25, 6.75, 9 |

On tick 2 the offsets cancel. P and C hold, so the next self input
is zero and P's absolute packets stay unchanged. Expiring the −6
wakes P for tick 3. P advances by 2 × 6 / 6 = 2 and C receives that
carry once. Before the fix, selective execution on `960719a3` left
P at 3 and C at 2.25.

```bash
ctest --test-dir "$BUILD" -R '^(retained_centroid_targets_cpu|viewport_composed_(organizers|boundaries|member_self|restart_cover))$' --output-on-failure
"$BUILD/retained_centroid_targets_test" --cuda > "$EVIDENCE/retained-centroid-targets-cuda.log"
"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-member-self > "$EVIDENCE/member-self-cpu.json"
"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-member-self --cuda > "$EVIDENCE/member-self-cuda.json"
diff -u <(jq -S 'del(.backend)' "$EVIDENCE/member-self-cpu.json") \
        <(jq -S 'del(.backend)' "$EVIDENCE/member-self-cuda.json")
```

CPU and CUDA produced identical normalized traces in the Clang 15
Release build with the Taichi revision used above. Sorted JSON with
the backend removed had SHA-256
`2e1091bbebf68ee3c92d4455c27501ca2e55cecedf66a86b39f340baaafb9cf8`.

## Shared-field control

The Warm v3 `--shared-fields` fixture uses two addressing levels.
Two units start at X = 0 and 2. An object at X = 6 holds eight
repeated unit ordinals. A separate folded path carries membership
in G throughout. Each row below checks the exact sources, the
single F comparison, and each receiver's weight and offset to X = 5.

| Open units in entry 1 | Open units in entry 2 | Sources in F | Mass in F | Centre X |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 0 | 3 | 10 | 5 |
| 2 | 3 | 6 | 10 | 5 |
| 2 | 8 | 10 | 10 | 5 |
| 0 | 8 | 9 | 10 | 5 |
| 0 | 0 | 0 | 0 | dormant |
| 0 | 8 | 9 | 10 | 5 |
| 2 | 8 | 10 | 10 | 5 |

The partial fold retains five units at the aggregate. Closing the
last use removes F from focus and leaves three whole-definition
responses. An advancing tick holds the folded bodies. Reopening
restores the other entry's shares and the study moves again.
G stays dormant. A separate restore places both enclosing bodies
at 40 and the eight children at 1, 3, 5, 5, 7, 7, 9 and 11.
The first moment is still 50. Both zero-offset participants at 5
remain in the calculation.

### Pinned shares without listed child paths

A second variant removes just the last child path of entry 2 and
keeps all eight construction ordinals. The reviewed head `1b1b519f`
gave mass 9 and X = 4.88889 on CPU. With the pinned shares included,
the folded body supplies 8 at X = 6. F again has mass 10, moment 50
and X = 5. Closing entry 1 retires F. A placement-budget refusal
leaves the generation, tick, body claims and folded response count
unchanged. Retrying opens F with the full eight-unit share. Opening
the seven listed children leaves one unit on the covering body.

The [acquired six-ordinal control](../../tools/viewport/native/retained_capture_check.cpp)
uses `s = 9007199254740993`. Each Z1 contains eight Z7 leaves.
Only two have separate leaf paths. With Z9 open, the exact shares
before FP32 conversion are as follows.

| Source | Z9 share |
| --- | ---: |
| Folded entry | 8s |
| Open entry at `/0` | 2s |
| Open entry at `/1` | 4s |
| First exposed leaf | s |
| Second exposed leaf | s |
| Total | 16s |

The capacity control opens one unit in a study with eight other
folded entries. Each folded definition covers 1,048,576 leaves.
Half qualify through a named use and two membership paths to the
same group. Each applicable field receives 524,288 per folded
entry. Participation rises from 9 to 44 and returns to 9 on
closure. The study keeps nine live bodies throughout.

### Adjacent-boundary comparison

The adjacent fixture now distributes whole memberships to the
exposed sources. Tile B supplies folded mass to the byte comparisons
opened by A. At admission P's whole field reads X = 1.701388836
and A's reads X = 5.940972328. Their divisors remain 24 and 18.
Tick 2 still holds at zero duration.

| Receiver | Receiving tick | Self offset | Parent carry | Published X |
| --- | ---: | ---: | ---: | ---: |
| P | 1 | 0 | 0 | 0.850694418 |
| A | 1 | 0 | 0.850694418 | 6.472222328 |
| P | 3 | −0.397569180 | 0 | 1.559895992 |
| A | 3 | −0.746527672 | 0.709201574 | 6.563947678 |
| P | 4 | −0.559823036 | 0 | 2.136773109 |
| A | 4 | −0.687500358 | 0.576877117 | 6.406040192 |

```bash
ctest --test-dir "$BUILD" -R '^viewport_composed_shared_fields$' --output-on-failure
"$BUILD/viewport/viewport_prepared_retained_profile_test" --shared-fields --cuda
```

The Clang 15 Release CPU and CUDA runs agreed on the shared-field
checks. The normalized adjacent member-self traces produced by the
commands above both had SHA-256
`06418259130ca3fd986f688406f810a1498fbdc21f58afd57fc6f4a7eae22b64`.
These controls use prepared study coordinates. Local geometry
retention and new placement seeds remain separate work.

## Declared contacts in moving frames

The [ordinary Warm v3 control](../../tools/viewport/native/prepared_retained_profile_test.cpp)
extends the adjacent fixture on `529a1d3c`. P encloses tiles A and B.
A exposes bytes 0, 1 and 2. B starts four units to the right of A.
Warm contacts A–B, 0–1 and 1–2 have spans 2, 1 and 1 in study units.
All axes agree and the supplied positions lie on X. Both levels have
unit scale. The independent 512-byte point control is unchanged.

The [link calculation](../src/field/physical_pair_target.h) reads
the starting endpoints. For an axis from A to B, each moves toward
the other by its partner's mass fraction times the signed gap.
On tick 1 A and B start at 5.461805344 and 9.461805344. Their raw
targets are 6.461805344 and 8.461805344. The ordinary two-source
member field still supplies the same point 7.461805344 to both.

The table lists A's four targets in the common frame. The two points
are P's member centre and A's whole membership. A's self target adds
the preceding completed change in its members' local centre. A
refused tick left the response trace intact. Tick 2 held the accepted
pose at zero duration and preserved the pending self input.

| Tick | Start | Self | Member point | Whole point | A–B target |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 5.461805344 | 5.461805344 | 7.461805344 | 5.940972328 | 6.461805344 |
| 3 | 7.682291031 | 7.758321762 | 8.321303368 | 6.989693642 | 7.321303368 |
| 4 | 8.643566132 | 8.110315323 | 8.873035431 | 7.312134743 | 7.873035431 |

The numerator is the FP32 sum of exact receiving weights times
target offsets. Divide by the receiver mass times the target count.
Add the accepted parent shift to this correction, then add the
starting coordinate. Round once at publication. The local request
column shows the position before carry for comparison.

| Tick | Receiver | Start | Numerator | Divisor | Local request | Carry | Requested | Accepted |
| ---: | :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | P | 0 | 32.416664 | 24 | 1.350694 | 0 | 1.350694299 | 1.350694180 |
| 1 | A | 5.461805 | 20.875002 | 24 | 6.331597 | 1.350694 | 7.682291031 | 7.682291031 |
| 1 | B | 9.461805 | −77.791664 | 42 | 7.609623 | 1.350694 | 8.960316658 | 8.960315704 |
| 1 | Byte 1 | 5.170139 | 1.763890 | 14 | 5.296131 | 2.220486 | 7.516616821 | 7.516616821 |
| 3 | A | 7.682291 | −2.031252 | 24 | 7.597655 | 1.045910 | 8.643565178 | 8.643566132 |
| 3 | Byte 1 | 7.516617 | −6.157712 | 14 | 7.076780 | 0.961275 | 8.038055420 | 8.038055420 |
| 4 | A | 8.643566 | −14.434462 | 24 | 8.042130 | 0.956623 | 8.998752594 | 8.998752594 |
| 4 | Byte 1 | 8.038055 | −6.704273 | 14 | 7.559179 | 0.355186 | 7.914365292 | 7.914365768 |

Byte 1 has mass 2, one simple self, four whole points and two
physical links. On tick 1 its link targets are 4.378472328 and
6.222222328. Its carry is A's entire accepted change. Adding P's
change again would double count it.

B has mass 6, one simple self, three whole points, one link and
four partial shares of 2 each. The last folded byte belongs to a
second level even though A opened its comparison at the root.
The four offsets contribute their own weights in the numerator.
Their two levels contribute 12 to the divisor. In the development
control with all four shares on one level, the divisor was 36 and
tick 1 accepted B at 8.651618958. Moving the last share to the
second level gives 42 and 8.960315704. The tick-1 numerator holds.

### Occupancy after averaging

[Direct tick execution](../src/field/tick_execution.cpp) runs the
target and field passes. [Publication](../src/field/live_hierarchy.cpp)
checks numerical validity and rounds the request. There is no
subsequent search for a free span. On tick 1 the raw A–B targets
fit exactly. The accepted separation is 1.278024673 against span 2.
The signed gaps below use accepted positions. A negative value
means overlap.

| Tick | A–B | 0–1 | 1–2 |
| ---: | ---: | ---: | ---: |
| 1 | −0.721975 | −0.275297 | 0.095652 |
| 3 | −1.541061 | −0.746374 | −0.655668 |
| 4 | −1.581654 | −0.907543 | −0.889261 |

The run stopped at the scripted limit of three advancing ticks.
Post-average placement remains open. The control assigns no tie
winner, coincident direction or virtual opposition span. All three
links had a defined axis throughout. This selection stays fixed.
The current composed exchange guard excludes Warm contacts.

### Separate controls and reproduction

The [isolated pair and chain](../../research/field/direct-placement/trace.cpp)
retain their span of 2. The equal pair at (−4, 4) reads (−1, 1)
and accepts (−2.5, 2.5) then (−1.75, 1.75). The 3-to-1 pair at
(−2, 6) reads (−0.5, 1.5) and accepts (−1.25, 3.75) then
(−0.875, 2.625). The touching pair holds. The chain keeps divisors
(4, 6, 4) and finishes its second tick at (−2.875, −0.291666687,
2.8125), the three local starts used above.

The [linked cancellation check](../tests/retained_centroid_targets_test.cpp)
has an organizer starting at 0 with its neighbour at 54 and span 18.
They reach 27 and 45 on tick 1. The organizer's −36 self offset
cancels the +36 contextual offset on tick 2. Both endpoints hold.
The pending change expires and the organizer wakes to reach 39
on tick 3. Selective and all-loaded execution agree.

The first CUDA run combined both cancellation variants with all
the existing centroid controls in one Taichi runtime. Both variants
passed before the runtime exhausted its preallocated CUDA memory
after the frame allocation control. The linked case now has a
separate CTest process and a fresh runtime. The device allocation
settings are unchanged.

```bash
"$BUILD/retained_centroid_targets_test" --linked-expiration --cuda
"$BUILD/retained_centroid_targets_test" --cuda
ctest --test-dir "$BUILD" --output-on-failure -R '^(retained_(centroid_targets|linked_expiration)_cpu|viewport_(composed_neighbours|native_(pair|neighbour)_placement_cpu|two_group_bytes_cpu))$'

"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-neighbours > "$EVIDENCE/cpu.json"
"$BUILD/viewport/viewport_prepared_retained_profile_test" --composed-neighbours --cuda > "$EVIDENCE/cuda.json"
diff -u <(jq -S 'del(.backend)' "$EVIDENCE/cpu.json") <(jq -S 'del(.backend)' "$EVIDENCE/cuda.json")
```

The Clang 15 Release CPU and CUDA mixed traces agreed for every
receiver under both scheduling modes. The sorted JSON above,
excluding the backend label, had SHA-256
`c9d4c326f216f19520d81b001c84fc09e97406011b36d0fd1d87b58fc2fd207b`.
