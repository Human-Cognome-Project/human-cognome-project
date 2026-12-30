# Understand HCP

To see how composition works on two occurrences of a letter, follow the [retained English-pair example](INTEGRATED-PATH.md#three-examples).

This path explains the model and component relationships. It does not require a build, the live PR queue or the detailed implementation stage. [Choose another path](README.md).

Think of composition in Minecraft: relatively few primitive building elements support a great variety of structures. HCP's intended model extends that reuse through successive levels: stable compositions are recorded as reusable definitions, which can themselves become elements of larger compositions. Complexity emerges from how elements combine, so every complex object need not be introduced as a new primitive. The comparison concerns composition and reuse; HCP's field mechanics determine how its live objects interact.

HCP uses a physics engine as an [n-dimensional scatter plotting engine](#an-n-dimensional-scatter-plot).
Storage supplies reusable definitions, the engine calculates relative motion
and a harness controls execution. Analyst functions are conceptually
designed within the overall architecture; their implementation structure must be
engineered and calibrated using engine results on real data structures. See the
[analyst design/engineering distinction](../../engine/ARCHITECTURE.md#analyst-design-and-engineering-status). Read [current state](../../AGENTS.md#current-state) for what is built,
accepted, held or still proposed.

## An n-dimensional scatter plot

Put language down the rows of a pivot table and written form across the
columns. A French use of `7` contributes to the cell where French and `7`
intersect. Lay those same dimensions out as two axes of a plot and the
pair locates the observation.

HCP extends that idea to **n dimensions**. The data supplies the axes of
comparison. A single occurrence can participate in fields for its construction,
function, language, numbering system and language family at the same time.
An axis can matter to just a few occurrences. Adding a relationship can
introduce another dimension without changing the solver.

The [isolated CPU digit study](../language-component-unicode-plan.md#decimal-study-review)
illustrates how these comparisons overlap.

| Occurrence | Written form | Numbering system | Function |
| --- | --- | --- | --- |
| English `7` | U+0037 | `latn` | Decimal digit |
| French `7` | U+0037 | `latn` | Decimal digit |
| Persian `۷` | U+06F7 | `arabext` | Decimal digit |

English and French `7` use the same structural endpoint. Under the
[Cold identity rule](../glyph-function-seed-review.md#shared-as-field)
they also reference the same U+0037-as-digit token. Its ID identifies
the field even when the role has no separate body. Persian `۷` has
a different endpoint and its own specific role token. All three share
the broader decimal-digit field.
Each keeps its own language relationship. French `A` and French `7`
share a language field. Only the latter participates in the digit field.

The two numbering systems draw on different contributors. The decimal field
brings both sets together. Adding its centre to each digit’s calculation can
change relative placement even though the roster stays the same. The
[comparison](../language-component-unicode-plan.md#from-field-membership-to-relative-placement)
separates the influence of that relationship from the space available to move.

The physics engine acts as a general field solver. Object composition
determines which fields are possible. The engine resolves every exposed field
using its participants and their shares. There is no preset list of axes.
Here, *n* counts dimensions of comparison. The displayed X, Y and Z give
the current position that results from their combined influence.

The [PoC](RELEASE.md#intended-local-study-and-release) asks what organization
emerges when those relationships act together. The data supplies the
relationships. The solver determines the relative placement. Language is
one example. The same calculation should work for arbitrary data described
through objects and fields.

## Objects, occurrences and fields

A definition describes reusable structure. A live occurrence is one copy in a
study, with its own execution identity and state. Two copies of the same letter
or assembled object remain two occurrences even when they share a definition.
Storage deduplication must not collapse them.

In Cold, a parent is a constituent. Its children are the definitions made
directly from it. Each token’s child list is its curated continuation list.
The planned [stream assembly](../glyph-function-seed-review.md#stream-assembly-from-any-token)
can start at any token. A listed next ID continues from that token.
An unlisted next ID ends the current level.

Every raw input starts with one of [sixteen nibble values](../glyph-function-seed-review.md#sixteen-starting-values).
The cache manager will use the natural order of the curated continuations
to narrow the possible definitions with each input. Each recognized piece
can then serve as the input to the next level. Neighbouring pieces can
reach different levels. Each becomes the largest compute unit recognized
for that part of the stream.

In the engine the containing occurrence is the parent and its exposed
parts are the children. Assembly preserves repeated positions. A possible
continuation in Cold adds no occurrence or mass by itself.

Membership links describe participation in fields. Multiple paths to the
same membership field contribute once per live occurrence. Different
occurrences contribute independently.

A structural endpoint has an ordered byte construction independent of
language. In the [function-layer trial](../language-component-unicode-plan.md#glyph-classification-by-use),
a linguistic symbol incorporates a use of that endpoint and its language.
Two occurrences of the same written form can serve different functions.

## Representation and calculation

Primary conceptual LoD changes the unit of distance. Secondary compression and
naming equivalence inherit their primary scale at 1:1; raw SNode nesting is not a
scale measurement. Exposure specifies which representation participates.
Mass must not be counted again merely because its components are exposed.

Distinguish three quantities:

| Quantity | Meaning |
|---|---|
| Potential capacity | Prepared space available for declarations; unused entries have no mass or fields. |
| Present objects | Live occurrences retaining state, mass and participation, including sleeping objects. |
| Awake work | Present elements selected by native binary activity for their type's calculation phase. |

Selected focal fields establish a relative origin through their combined
centroid. Present objects interact through the exposed fields. Their slot indices
are not physical coordinates. The production requirement is continuous,
engine-owned insertion near the current focus without resetting survivors or
allocating backing for each arrival. See [governing requirements](../../AGENTS.md#required-placement-and-allocation-behavior)
for that contract and its remaining implementation gap.

## Component boundaries

| Component | Responsibility |
|---|---|
| Cold stores | Retained definitions and structural relationships. |
| Warm PostgreSQL toolbox | Shared reusable definitions/assembly descriptions with scoped publication. |
| Analyst-owned hot workbench | Assembly of the study, including separately supplied private/local input. |
| HCP engine and harness | Field mathematics, execution lifecycle and its control interface. |
| Modified Taichi | Native storage/activity facilities, kernel compilation and backend execution. |
| Database, WAL and endpoint kernels | Separate cooperating infrastructure; local/remote transport is a topology concern. |

Current numerical state belongs to execution. Report copies support inspection.
The cache manager has no access to private DB codes or contents; privacy is
gated before lookup. The optional browser viewport reads captures and changes
only its own camera/display.

Native C++ is the operational path. Project Python is limited to early bulk
database bootstrap preparation/population/validation. Prefer the fork's native
facilities over a second allocator or scheduler.


## Go deeper when useful

- Overall system: [NAPIER guide](../napier-system-guide.md), observing its built/planned labels.
- Engine architecture: [responsibilities and analyst design](../../engine/ARCHITECTURE.md).
- Objects and language: [data model](DATA-MODEL.md), then its owning contracts.
- Motivation and governance: [Manifesto](../../MANIFESTO.md), [Covenant](../../covenant.md) and [Charter](../../charter.md).
- Present capabilities: [current state](CURRENT-STATE.md), only when you want implementation status.
- How decisions developed: [historical path](HISTORY.md).

You can stop here if the model and component roles answer your question. Follow a deeper link for the particular relationship you want to investigate.
