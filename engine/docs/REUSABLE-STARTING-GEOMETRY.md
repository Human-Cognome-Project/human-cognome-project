# Reusable one-level starting geometry

Proposed implementation sequence for the structural seed in #511. A seed
records the starting offsets of a definition's direct members relative to its
centroid. The cache manager can compose those records into an assembly. The
active owner keeps any geometry established by a particular occurrence.
[Composition direction](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#reusable-one-level-starting-geometry)

## Bulgarian control

The control used the pinned Bulgarian **З** (entry `1047`, glyph
`00.00.00.01.Ep`) and **Ж** (entry `1046`, glyph `00.00.00.01.Eo`).
Both glyphs contain byte D0, definition `00.00.00.00.4M` at revision
`562cdfb8-8581-4f92-8433-83d7e0eac47b`. A single calculation centred the
two ordered native offsets in the З byte, using exact mass 1 for each nibble.
The decoded seed positions were `(-0.5,0,0)` and `(0.5,0,0)` in D0
units. The one seed supplied both D0 occurrences in the primary control.
[Planning handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7776577930)

| Quantity | З | Ж |
| --- | --- | --- |
| Byte connector relative to glyph in base units | `(0,-0.5,0)` | `(1,1.5,0)` |
| First packed nibble position in base units | `(-9,1.5,0)` | `(16,-1.5,1)` |
| Second packed nibble position in base units | `(-7,1.5,0)` | `(18,-1.5,1)` |
| Native nibble separation in base units | 2 | 2 |

The glyph and byte units were 4 and 2 base units. Multiplying the D0 seed by
the declared byte-to-glyph ratio of `1/2` gave glyph-relative contributions of
`-0.25` and `+0.25` along X. Composing the two connectors and flattening them
into one glyph-relative offset produced equal positions for all four nibbles.
Each nibble retained its own occurrence ID, mass 1 and exact count 1 in its
owner-scoped D0 field. The byte and glyph masses stayed 2 and 4.

With a cell width of `2^-1` in D0 units, the six signed component codes were
`(-1,0,0)` and `(1,0,0)`. Equal-width two's-complement lanes needed **2 bits
per component** for those exact offsets. The twelve packed bits occupied
two bytes (`43 00` in hexadecimal). A signed exponent occupied one further
byte. These three bytes describe the control payload. The definition pin and
record metadata describe how to interpret it.

An ordinary tick changed the З pair's X offsets to
`-0.9999996423721313` and `0.9999996423721313`. Refolding and reopening
preserved the changed XYZ offsets. In a separate fresh admission, the first З
nibble used its retained offset and the second used its original seed offset.
The fresh Ж pair used the original seed on both ordinals and recovered the
two-base-unit separation. The distinct second byte used offsets observed in
ordinary initialization.

The probe acquired the existing public Warm recipe and supplied its generated
starts to fresh native admission using the prepared starting-position input.
The live fold/reopen used the existing occurrence owner. Native CPU and
RTX 3060 agreed on the decoded placements, exact memberships and reopened
geometry. Tests used #559 at `4ed0e803`, with separate native record numbers
on the two backends.
[Tested native source](https://github.com/Human-Cognome-Project/human-cognome-project/pull/559)

## Implementation sequence

1. Add an engine-independent seed value for a public definition and its exact
   revision. Index offsets by the direct-member ordinal, including repeated
   members, and retain the binary unit and width needed to decode them.
   Validate the decoded spacing against the captured local geometry before
   selecting a width. Use the declared child-to-parent scales while composing
   the seed through packed levels. The narrow codec above supplies an exact
   witness for one shape. Other seeds can choose their own width.
   [Current Warm values](../../kernels/database/warm/values.h)
2. Pass the composed geometry to the active owner as optional scoped
   placements in prepared admission. For selective opening, extend the
   composed geometry staging pass to check newly disclosed paths even when
   there are no retiring rows. Resolve each path from its retained offset
   when present, then a matching seed ordinal, then the existing initializer.
   Keep the retained offsets in the owning occurrence and give every use of
   the seed its own live positions and participation. Stage the placements
   before native claims under the existing publication boundary.
   [Current composed geometry staging](https://github.com/Human-Cognome-Project/human-cognome-project/blob/4ed0e803eed7f1e8b3bb7d3b5648328e02fe5f7c/engine/src/assembly/prepared_composed_exchange.cpp#L129-L237)
3. Qualify distinct and repeated member ordinals, a changed definition
   revision, a partial retained layout, and a path for which neither source
   supplies an offset. Compare composed and stepwise positions in the same
   frame. Advance the two glyphs through an ordinary tick and preserve
   occurrence-specific geometry through refold and reopen. Measure the seed
   payload separately from occurrence state and native working storage.
   [Restore guidance](../../docs/onboarding/OPERATOR.md#save-and-reload-a-retained-cpu-study)

The first implementation covers preparation in Warm and placement on the
active owner. The cache manager can use a seed first calculated inside any
larger construct that contains the same public definition and revision.
The active owner keeps each occurrence's mutable offsets and the engine
calculates its live field response.

For durable reuse, Cold stores the one-level structural seed with its
`token_id` and exact definition revision. The cache manager reads it into
Warm and composes it through the declared connector scales. Verify persistence
by building a fresh Warm assembly that uses the stored seed without repeating
the calculation. A newly calculated parent's direct-member arrangement can
supply another seed in the same way. Field-conditioned starting poses remain
a later extension.
[Ownership boundaries](../../docs/onboarding/SYSTEM-BOUNDARIES.md)
