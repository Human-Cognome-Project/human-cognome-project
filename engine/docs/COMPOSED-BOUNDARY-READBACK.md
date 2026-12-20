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
