# Reusing a definition in primary space

[31 December assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f2c92a318b9d9626a00dcb48b1c95b94e9b435a/docs/core-local-study-continuation-plan.md#primary-space-check) · [Native trace](primary-trace.txt) · [Replay](#replay)

**English and French 7 share one AS definition and moved independently.**
The ordinary CPU operator put the same Warm tool revision of
`02.ZZ.ZZ.00.iB` in definition slot 21. Paths `0/0` and `1/0` used body
slots 4 and 5. At tick 2 their separation changed from **4.416707 to
4.158040** in the primary frame. Each contributed two units of mass to the
shared definition field. All 19 observed frames passed the ordered share,
centre, claim and clearance checks.

**Implementation boundary for review.** The [object model](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f2c92a318b9d9626a00dcb48b1c95b94e9b435a/docs/snode-realignment-plan.md#decision)
describes a distinct hosted SNode subtree for each definition. The
[current owner](../../engine/src/assembly/composed_snode.cpp#L34-L149)
assigns each tool a pin and stores definitions, edges, paths and other
records in [dense banks](../../engine/src/field/composed_kernels.cpp#L9-L17)
under one Taichi root. The [native walk](../../engine/src/field/composed_kernels.cpp#L366-L444)
follows shared definition edges from separate paths. This verifies indexed
reuse in that tree. There is no separate physical SNode subtree per tool
in this build. The study leaves that representation unchanged.

## Where the doublings occur

The [publisher](primary_study.cpp) follows the literal ordered parents of
four presentations in the isolated #658 Cold pair. Each edge joins two
adjacent object levels. The nibble floor has unit length 1. A definition
above its children takes twice their linear unit. A shared pin receives
one level, independent of how often it occurs. Membership edges supply
fields without adding a level. A definition with children of unequal
depth would be outside this simple fixture.

| Presentation | Ordered UTF-8 bytes | Nibble | Byte | Scalar | AS | Presentation unit | Mass | Radius in primary frame |
| --- | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| English 7, French 7 | 37 | 1 | 2 | same byte | 4 | 8 | 2 each | 1 |
| Persian ۷ | DB B7 | 1 | 2 | 4 | 8 | 16 | 4 | 2 |
| English 3 | 33 | 1 | 2 | same byte | 4 | 8 | 2 | 1 |

The ASCII byte and scalar have the same Core ID. For both sevens, nibbles
3 then 7 form `00.00.00.00.1t`, which feeds the shared role and then the
distinct presentation. The Persian bytes contribute D,B and B,7 to a
separate scalar and role. English 3 exercises repeated input. Both
ordinals use nibble definition slot 0 at separate body slots 18 and 19.
The [full path table](primary-trace.txt) records all 24 paths and 16
physical definitions. The earlier [1 and 64 profile](endpoint-study.json)
and its saves were left intact. This study has at most four doublings.

## What the tick uses

Three operations use the geometry differently.

1. The [initial root draw](../../engine/src/assembly/composed_snode.cpp#L268-L301)
   multiplies a random number in [−0.5, 0.5) by the root's declared unit.
   Newly exposed descendants start from their parent's staged position
   before fitting. The comparison below starts after exposure and fitting.
2. [Span construction](study_publication.h) encloses ordered nibbles of
   diameter 1 about their mass centre. The publisher divides the resulting
   radius by the definition's unit. The [owner](../../engine/src/assembly/composed_snode.cpp#L117-L129)
   multiplies back once. For the English AS this is 0.25 × 4 = 1.
3. [Centres and motion](../../engine/src/field/composed_kernels.cpp#L449-L513)
   use the same primary coordinates for every exposed level. Neither the
   field offsets nor the [carried motion](../../engine/src/field/composed_kernels.cpp#L220-L231)
   receive another factor of two. To express the observed separation in
   units of the shared AS, divide by 4. The start is 1.104177 AS units.
   That conversion is for reporting. The engine takes the difference in
   the common primary frame.

### English AS at tick 2

All numbers below are in primary units. The [trace](primary-trace.txt)
includes both AS paths and every English read in native accumulation order.

| Quantity | x | y | z |
| --- | ---: | ---: | ---: |
| Starting position | 3.233175 | 0.887155 | −0.168931 |
| Weighted field displacement | −1.818753 | 0.706915 | 1.022515 |
| Parent's achieved displacement | −0.136878 | 0.517542 | 0.920263 |
| Requested position | 1.277544 | 2.111612 | 1.773848 |
| Fitted position | 3.096297 | 1.404697 | 0.751333 |
| Achieved displacement | −0.136878 | 0.517542 | 0.920263 |

Nine reads of weight 2 give a divisor of 18. Definition 63 and membership
65 use the same AS ID and happen to share a centre here. They are distinct
fields with two contributions each, one per AS occurrence. Ordinal field
64 takes its shares from the two presentations. The local field for the
English parent takes its one share from the English AS. The parent also
has a contextual read of the AS membership, with zero extra source mass.

The completed request adds the FP32 field displacement and parent carry
to the starting pose and applies one-bit rounding once. The English
presentation's held span blocks the request. Contact on the return ray
leaves the child moving almost exactly with the parent. Its displacement
in AS units is (−0.034220, 0.129386, 0.230066). The French AS instead moves
by (−0.680776, −0.388471, 0.100123) in primary units.

## Exposure and verification

| Tick | Deepest active detail | Bodies | Fields | Sources | Reads |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | Presentations | 4 | 18 | 32 | 32 |
| 2 | AS | 8 | 28 | 44 | 76 |
| 3 | Scalar or aliased byte | 12 | 41 | 65 | 113 |
| 4 | ASCII nibbles and Persian bytes | 20 | 54 | 136 | 196 |
| 5 | All nibbles | 24 | 60 | 168 | 234 |

The shared AS membership follows the finest exposed representatives, from
two presentations to two roles to two bytes to four unit nibbles. The
definition field continues to use the two AS occurrences once exposed.
Number and decimal each retain weight 10. The [checker](check-primary.mjs)
derives those memberships independently and compares all source and read
rows to a [separate walk](../../engine/tests/snode_comparison/bindings.h)
of the construction. It checks each source's path, revision, ordinal,
mass, level, span and surviving claim, and reconstructs every FP32 centre.

Each tick follows admission or expansion, so the preferred centre change
starts at zero and its read remains in the divisor. The checker uses the
observed parent movement, reconstructs each child request and
[replays contact](placement-ray.mjs) against the held spans in slot order.
All 68 tick results matched. Minimum surface gap was zero, with no overlap.
This tests the primary frame only. It leaves internal focus, complex
objects, checkpoint demonstrations and persistent motion for later work.

## Replay

Native sources at [#660, 911faea9](https://github.com/Human-Cognome-Project/human-cognome-project/commit/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c).
Use this PR's tools, the private [#658 covered seed](SHARED-AS.md#repeat-the-correction)
under `$a`, and its isolated PostgreSQL 16 socket and role. Keep
`PGHOST` set to that private socket directory. Set `build` to the existing
Release Warm viewport Ninja build and `run` to a fresh private directory.
The local run used Clang/LLVM 15, the matching CPU Taichi fork, two threads,
Node 24 and the locked viewport dependencies. From the repository root run

```bash
bash tools/linguistics/check-primary.sh "$build" "$a/covered" "$run"
```

The [driver](check-primary.sh) creates a fresh disposable Warm database,
publishes one study and invokes the ordinary retained operator. The Cold
pair is read-only. Fresh publications get new UUIDs. Keep the connection,
context and raw operator files private. To check an existing capture
without publishing or running again, use absolute paths and run

```bash
repo=$PWD
(cd "$run" && node "$repo/tools/linguistics/check-primary.mjs" "$a/covered/study.json")
```

The local test ran the publication and operator steps once and the final
checker separately on that capture. The operator acquired and released
one lease. Warm reference hashes and tuple counters were unchanged.
Disposable negative controls rejected a doubled AS unit, an altered ordinal
and a changed read weight. Both native publishers compiled. The earlier
#659 offline comparison reproduced its published output byte for byte
after sharing the ray check. Local inventory validation passed 75 tests,
four evidence files and the scalar audit. Hosted CI covers the inventory.
