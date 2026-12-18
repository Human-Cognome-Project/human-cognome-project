# Two-group byte study

## Native run

One Warm v3 construct contains two live groups. Each owns one occurrence of every
byte `00`–`FF`, and every byte exposes its two ordered nibble occurrences.
The 1,539 native claims comprise the root, two groups, 512 bytes and 1,024
nibbles. The halves of the roster each contain the 256 supplied values in
loading order. The 512 decoded input bytes match the handoff's SHA-256
`110009dcee21620b166f3abfecb5eff7a873be729d1c2d53822e7acc5f34eb9b`.
[Input roster and run instructions](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7854011154)

The run uses the prepared composed owner, normal unhinted IndependentFields
bootstrap, and retained FP32 direct targets on `main` at `da4ea612`. The
owner receives no saved positions. Group, byte and nibble levels have distinct
layout bindings. Positions and centroids are reported in common study units.
The trace compares declared spans of 2 per byte and 1 per nibble in those units.
The direct-target path uses point positions, so signed gaps here measure the
declared geometry and can show overlap. Native all-loaded selection exposes
every target read on every tick. [Placement and seed path](https://github.com/Human-Cognome-Project/human-cognome-project/blob/da4ea61228463ea0f9c8034d6c464ba7807570d7/engine/src/field/placement.cpp#L583)

## Shared fields and actual reads

| Exposed scope | Native fields | Contributions per group per field | Exact mass and receivers per field |
| --- | ---: | ---: | ---: |
| Nibble value | 16 | 32 | 64 |
| Ordinal slot | 2 | 256 | 512 |
| Slot × value | 32 | 16 | 32 |

The admission trace verifies both the native source ledger and the receiving
map. Every eligible nibble supplies exactly one unit to its value, ordinal and
intersection. Each scope resolves to one native packet shared by both groups.
The slot-qualified nibble definitions supply the intersections through the
ordinary sibling-definition field. Sixteen values and two ordinal fields are
explicit shared memberships. The full hierarchy has 1,114 selected fields and
7,178 receiving rows. All 1,539 bodies were evaluated and all 7,178 rows were
read on every advancing tick. No position proposals were invalid.
[Construct-wide assembly rule](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#study-space-assembly-at-field-intersections)

The ordered `00` bytes at paths `[0,0]` and `[1,0]` expose two separate
receivers each, despite having equal high and low values. Their high nibbles
both read comparisons 1097 for value 0, 1113 for slot 0, and 260 for
`(slot 0, value 0)`. Their low nibbles share comparison 1097 and read
comparisons 1114 for slot 1 and 276 for `(slot 1, value 0)`.

| Scope read by both high nibbles | Comparison | Centroid XYZ at publication 0 | Consumed at |
| --- | ---: | --- | ---: |
| Value 0 | 1097 | (−0.016720921, 0.004882842, 0.040347897) | 1 |
| Slot 0 | 1113 | (−0.000274822, 0.028562784, 0.018512879) | 1 |
| Slot 0 × value 0 | 260 | (0.035596386, 0.023923129, 0.040014245) | 1 |

The trace associates packets with their exact receivers and records their
publication stamps. Each of the 50 fields was read from publication N−1 on
tick N throughout the run. The organizer rows followed the same native
absolute-centre path seen in #578. For example, Group 1's byte `00` reads
comparison 585 with its one mass-2 preferred row over its two nibble
positions. Group 1 reads comparison 551 over its 256 bytes at weight 512.
The root reads comparison 294 over both groups at weight 1,024. Positions
advance from the outer frame inward and the field poll publishes the next
centres from the completed poses.
[Packet ordering and organizer input](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9744b8841d7a1c62fe6643c3264ab50ac6670b05/engine/docs/COMPOSED-BOUNDARY-READBACK.md#publication-order-and-the-missing-self-input)

## Pair histories

| Pair set | Pairs | Inside declared span at tick 0 | First entry at tick 1 | Later exit | Exact surface contact sampled |
| --- | ---: | ---: | ---: | ---: | ---: |
| Like-valued bytes across groups | 256 | 256 | 0 | 0 | 0 |
| High and low nibbles within a byte | 512 | 469 | 43 | 0 | 0 |

No tracked pair had coincident centres at admission. The signed gaps at tick 0
ranged from `−1.918258` to `−0.708728` for matching bytes and from
`−0.954970` to `+0.283336` for high–low nibble pairs. All 43 initially
clear nibble pairs crossed into overlap by the first completed tick.
Every pair inside its declared span stayed inside through the stop. The
history file records the intervals for each pair, indexed by group and byte.

Nearest counterparts are measured against all 256 byte centres in the other
group, using squared distance and retaining equal minima as ties. No
like-valued pair was mutually unique at any measured tick. Across the run,
29 Group 1 values and 22 Group 2 values had a uniquely nearest like-valued
counterpart in their own direction at least once. The first nearest tie
appeared at tick 28, and all 256 matching pairs participated in a nearest tie
by tick 36. All 512 high–low distances were zero at tick 40, all nibble centres
coincided at tick 50, and all byte centres coincided at tick 51. At both tick
100 and the stop, every byte had 256 tied counterparts and the signed gaps
were `−2` for matching bytes and `−1` for high–low pairs.

## Stop and artifacts

Both runs completed the scripted window through tick 256. The archives
contain 257 poses per backend, including tick 0, and a record for every
completed tick. The full pose kept changing on every tick despite the
coincident byte geometry. The final byte centre was
`(687.664795, 1184.165283, 1659.069336)`, and the shared nibble centre
was `(687.686401, 1184.200195, 1659.090576)`. The recorded stop reason is
`scripted_tick_limit`.

The JSONL trace starts with a static roster. Parent and receiver indices refer
to its body list. Each tick carries the positions, selected field packets,
publication stamps, stamps consumed during the tick, and all 768 pair
measurements. The last two records carry the per-pair histories and the stop
reason. The interval endpoints are inclusive.

Native CPU and CUDA produced identical logical records after removing the
backend label and the backend-specific record numbers in the roster. The raw
archives retain those record numbers. The Clang 15 Release builds used Taichi
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`. The shared logical trace SHA-256 is
`40eb036b0ff0190f9e9ccc98d71c429710f5246d25fbad266fd3205dcbd5a8a0`.
All seven scoped local CTests passed.

## Reproduce

```bash
cmake --build "$BUILD" --target viewport_two_group_bytes viewport_direct_placement viewport_prepared_retained_profile_test
source "$BUILD/engine-env.sh"
ctest --test-dir "$BUILD" -R '^viewport_(two_group_bytes_cpu|composed_(capacity_retry|restart_cover|organizers)|point_targets|direct_placement_cpu|native_pair_placement_cpu)$' --output-on-failure
for backend in cpu cuda; do
  "$BUILD/viewport/viewport_two_group_bytes" "$backend" 256 > "$EVIDENCE/$backend-256.jsonl"
  gzip -n -c "$EVIDENCE/$backend-256.jsonl" > "$EVIDENCE/$backend-256.jsonl.gz"
done
jq -c 'select(.kind=="histories")' "$EVIDENCE/cpu-256.jsonl" > "$EVIDENCE/pair-histories.json"
compare='del(.backend,.bodies[]?.record,.fields[]?.record)'
cmp <(jq -cS "$compare" "$EVIDENCE/cpu-256.jsonl") \
    <(jq -cS "$compare" "$EVIDENCE/cuda-256.jsonl")
```
