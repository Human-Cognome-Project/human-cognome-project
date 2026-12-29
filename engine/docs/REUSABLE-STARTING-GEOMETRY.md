# Reusable one-level starting geometry

**Cold covers exactly one level.** A definition supplies the structure of its
direct members. Derive their starting arrangement from the data wherever
possible. Only a defining spatial relationship that cannot be derived calls
for extra local geometry on that definition and revision.

Warm assembles the larger reference through the connectors. Hot owns each
live occurrence, its position, claims, exposure and motion.
[Composition direction](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#reusable-one-level-starting-geometry)

## Derive the start

Place an ordered string along any permitted local axis. Keep the ordinals
and use the occupied spans to separate adjacent centres. When the centres
must be expressed about the local origin, subtract their mass-weighted
mean. For identical masses and spans this gives `i − (n − 1)/2` in full
spans at ordinal `i`. An equal mass never cancels an ordinal.

With no ordering or other directional constraint, equal masses can be
distributed freely within the chosen scope. Respect full spans and all
other declared relationships. Each exposed field still resolves. A change
of axis, a different valid distribution or a bend in a later tick does
not call for a Cold record.

In the historical control below, the byte places its two nibbles and
the encoded character places its bytes. The two offsets are derivable
from order and span. The measured storage cost illustrates an optional
representation for cases that require it.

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

1. At each definition, identify the direct members and the facts that
   constrain their relative placement. Use the ordinary placement rules
   where sufficient. If geometry is essential and cannot be recovered,
   identify only the missing information for that definition and revision.
   Preserve distinct direct slots for repeated members. Any explicit
   offsets use the owning frame, local units and sufficient precision.
   [Current Warm values](../../kernels/database/warm/values.h)
2. Assemble the larger Warm reference through the declared scales. For
   example, a character can place `D0` and `97` without storing their
   nibble layouts. Keep a known interior available through a connector
   even if the enclosing placement is derived. At first opening, use a
   coherent start for the current exposure. Retained offsets on reopening
   belong to the Hot occurrence. Resolve occupied spans before committing.
   [Current composed geometry staging](https://github.com/Human-Cognome-Project/human-cognome-project/blob/4ed0e803eed7f1e8b3bb7d3b5648328e02fe5f7c/engine/src/assembly/prepared_composed_exchange.cpp#L129-L237)
3. In a fresh assembly, verify the ordered roles, local units, mass,
   relationships and clearance. Equivalent placements can differ.
   If a stored exception is needed, check its revision and the direct
   member slots it constrains. Keep that check separate from restoring
   a live study.
   [Restore guidance](../../docs/onboarding/OPERATOR.md#save-and-reload-a-retained-cpu-study)

The [current comparison](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193563125) first checks the
[existing Cold data](https://github.com/Human-Cognome-Project/human-cognome-project/issues/568) in isolated fixtures.
A missing coordinate row is expected when the data already determines
a usable start. Record the specific gap if a required relationship or
span cannot be recovered. This review makes no storage format change.
[Ownership boundaries](../../docs/onboarding/SYSTEM-BOUNDARIES.md)
