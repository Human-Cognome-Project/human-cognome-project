# Language letter endpoints over shared Unicode value trees

**Lexical continuation (2026-10-23):** After letter testing, use a separate word
list (not yet selected) for structural word tools, then LDOCE ingestion through
its supplied phases; defer Kaikki lexical expansion until that path stabilizes.
The older broad Kaikki coverage goals below are future coverage, not the current
first-ingestion order. See [concept catalogue direction](precision-exposure-and-concept-catalogue.md#conceptdb-compositional-recipes-across-media)
and #173. Do not preseed the source's semantic relationships as centroid answers.

Status: **Plan accepted in PR #127, with Patrick's membership clarification,
2026-10-11; language-letter endpoints and core child listings corrected by
Patrick on 2026-10-12.** The [bulk bootstrap preparation and read-only export validator](../tools/linguistics/README.md)
are now implemented, with reproducible source/manifest evidence. The accepted
bounded writer adds isolated persistent memberships and reciprocal construction
links. #136 completed retained language-letter population and paired export validation:
2,772 Linguistics tokens and 2,741 additive core child links. Bounded warm A–D
landed through #149 and coordinate-free v2 recipes in #171. Installation into a
particular user's stores is separate; engine-owned admission remains under #156.

## Glyph classification by use

The [current design review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193563125) concerns a shared classification
layer between the encoded endpoint and the way it is used. The retained
letter seed below is the baseline. Preserve its Core identities, ordered
construction, original spelling, linguistic addresses and source evidence.

An endpoint can have a role in a language, a family, a particular written
presentation or a computational structure. The relation must tell us which
use belongs to which context. For every endpoint in use, be able to recover
its classification in that context. Conversely, a shared role should let us
find the contributing presentations across languages without giving all of
them membership in every participating language.

**Discussion point for Patrick and the maintainer.** The purpose of this layer
is to give every element the fullest definition the evidence supports.
An ordinary form with a single unambiguous use benefits from every
available relationship. More unusual uses help check the design.
No representation or insertion procedure has been selected.

### Start with an ordinary element

I matched all 2,707 entries to their retained addresses and checked
their ordered Core references against the source inventory. They use
913 distinct written forms, 322 of which occur in several languages.
All entries have an inventory and language association. Applying the
[#545 membership map](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df06212ae381088764f08a618c57fe0e8f4c6892/tools/linguistics/bootstrap-groups.json)
also gives each language a branch and family. These are source checks.
A source inventory alone does not establish the full classification.

| Existing evidence | English A | French A |
| --- | --- | --- |
| Core endpoint | `U+0041` at `00.00.00.00.23` | Same endpoint |
| [Linguistics address](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/letter-seed-ledger.json) | `02.00.00.00.03` | `02.01.00.00.03` |
| Inventory and language | English alphabet, English | French alphabet, French |
| Branch and family under #545 | Germanic, Indo-European | Romance, Indo-European |

The [source reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/unicode_values.py#L102-L109) has access
to name, category, script and script extensions. The [manifest](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/manifest.py#L193-L208)
retains scalar metadata during preparation. The [writer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/populate.py#L169-L189)
emits the surface form, mass, ordered construction and declared memberships.
Which available facts about the form, such as Latin script and uppercase,
and which facts about its use as a letter should become shared definitions
or relationships? How should each be followed in a particular presentation?

### What to trace through the cache manager

| Stage | Current evidence | Decision for discussion |
| --- | --- | --- |
| Cold lookup | The [reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/warm/cold_reader.cpp#L26-L54) reads notation, mass, ordered parents and memberships. | Which existing facts can be reused and what needs insertion or adjustment when the form is known but the use is new? |
| Cold relationships | [Reciprocal memberships](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/schema/schema.sql#L231-L268) are distinct from ordered construction. | What identifies the association between endpoint, class and context in both directions? How does a repeat encounter find the same association? |
| Warm assembly | The cache manager composes reusable definitions across levels. | Which shared and context-specific relationships belong to the assembled reference? What reference changes when new evidence arrives? |
| Hot exposure | The [comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/engine/tests/snode_comparison/bindings.h#L65-L74) follows reachable groups. | How does the declared presentation expose the applicable relationships without importing unrelated uses, duplicating mass or suppressing fields? |

Cold stores geometry only for an essential relationship that cannot be
derived, and then only for a definition’s direct members. Warm assembles
larger references. Hot owns live positions and resolves every exposed field.
[One-level geometry](../engine/docs/REUSABLE-STARTING-GEOMETRY.md#derive-the-start)

### Inspection of the existing data

The [20-language inventory](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json) contains 2,707 language-specific
endpoints. Its 2,133 alphabet entries and 575 punctuation entries overlap at
[Hebrew U+05F4](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L21374-L21401). There are no decimal digits in
the endpoint forms. An inventory label records the source list. The
[validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/manifest.py#L94-L104) currently rejects any additional
direct group on an endpoint. The [writer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/populate.py#L169-L189)
already handles ordered parents separately from reciprocal memberships.

The [English comma](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L37936-L37952) and
[German comma](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L30416-L30432) both reference
`U+002C` at `00.00.00.00.1i`. Each carries structural mass 2. The
[CLDR number symbols](https://unicode.org/cldr/charts/48/by_type/numbers.symbols.html) provide examples of distinct numeric
uses. Verify the locale and numbering system from the selected source.

| Presentation | Use to distinguish |
| --- | --- |
| English number `1,234` | Digit grouping |
| German number `1,234` | Decimal separator |
| A call `f(a,b)` in a grammar using commas between arguments | Argument separator |
| Ordinary prose in either language | Punctuation |

The two numeric uses distinguish roles even if they share a broad class.
A different test should show different characters sharing a role. Verify the
data supplies each connection. The engine can resolve ordinary exposed
fields without knowing the characters, language names or grammar.

### Class vocabulary for review

Letter, Numeral, Punctuation, Mark and Symbol are candidates. The
[Unicode character database](https://www.unicode.org/reports/tr44/tr44-36.html#General_Category_Values) uses Number and also includes
Separator and Other. Its categories apply to individual code points.
Use this information alongside evidence for the language and presentation.
Preserve control characters, combining marks and multi-scalar endpoints.
Keep the set of classes open and report uses lacking evidence.

[Issue #138](https://github.com/Human-Cognome-Project/human-cognome-project/issues/138) tracks the proposed mapping and its evidence.
Verify the identity of the endpoint, the active role and the receiving
groups in each direction. A classification supplies a relationship.
An additional structural parent would alter mass. Preserve each applicable
share once per exposed field. No change to the stored ledger or schema is
part of this comparison.

## Intended result

Shared core character values retain one identity. Each language's letter or
punctuation endpoint has its own identity in Linguistics, with ordered parents
referencing those core character values. Even a one-scalar letter has a core
character parent. Each referenced core endpoint receives the language endpoint
in its child listing. The language endpoint joins its language and applicable
alphabet/punctuation groupings through memberships.

Individual letters in each language are the current test objects. The seed
data must include their definitions, core parent/child links and membership
reciprocals together. Reusing a core reference as the linguistic endpoint,
with memberships alone, is incomplete.

Language subdivisions use the same membership axis: English variant groups
are members of English, and English is a member of its broader groupings.
The cache manager follows these memberships and the literal value trees to
assemble language-appropriate warm objects and applies them to byte
structures. Each grouping has its own centroid representation. Alphabet and
punctuation have distinct groupings and centroids. Conceptual grouping work
comes later; this plan does not define new analyst behavior.

The current root decisions are `00` for the lightweight common computational
communication core and `02` for one shared multilingual Linguistics base.
Reserve `02.FS.LR.00.*` for language-frame word-component organization. Shared
core endpoints remain at their existing addresses; membership does not move
them into this branch or allocate copies. Higher-frame code examples remain
provisional. Shared script inventories and lexical bases can be reused, with
language/region differences stored as deltas and references.
This work focuses on iconographic structure and word commonality. Ideographic
modeling follows the `concept_db` work; the first major lexical ingestion
still targets every available Kaikki language.

**Addressing supersession (Patrick confirmed, 2026-10-11):** the shared
`02` Linguistics base replaces the earlier proposed English `01` / common
`01.00` allocation. Do not implement that earlier language-per-database layout.
Remaining allocations follow this plan's reviewed write slice; this change
does not assign a new meaning to `01`.

## Membership and construction contract

**Membership aggregates values and groups.** Store both directions through
`members` / `member_of`. A subgroup joins a broader group by membership; it
does not become a literal constituent of that broader group. For example:

```text
Australian English MEMBER_OF English
UK English         MEMBER_OF English
Canadian English   MEMBER_OF English
English            MEMBER_OF Germanic
Germanic           MEMBER_OF Indo-European
```

These are illustrative named relationships, not new address allocations.
Common membership in English and the practical lexical fallback route are
separate: Australia's usual UK-first lookup preference does not require its
group to be nested under UK English. Base/delta storage remains as discussed.

English `A` and French `A` are distinct linguistic endpoints. Both have the
existing core `A` as their parent, and core `A` lists both as children. Each
linguistic endpoint joins its own language/alphabet groups. Punctuation uses
the same construction/link discipline and separate punctuation groupings.

**Parents describe literal construction.** Store ordered constituents through
`token_parent` / `token_child`:

```text
multibyte Unicode character endpoint -> ordered byte codes -> ordered nibbles
ASCII character endpoint = existing byte code -> ordered nibbles
language-letter/punctuation endpoint -> ordered Unicode character endpoint(s)
```

At letter-level exposure the language endpoint binds the appropriate Unicode character object as its direct structural parent. The character is itself a composed object. Its ordered byte constituents, and the nibbles composing those bytes, become relevant at finer exposure. A rolled-up character carries its structural effect at the current level. Count that effect once when changing exposure. English `A` and French `A` can therefore bind the same core definition while retaining distinct endpoint identities. An imposed comparison between those endpoints is a separate field relationship.

ASCII character endpoints reuse the existing byte-code tokens. A multibyte
character is one existing endpoint even though several bytes construct it.
For example, the ellipsis `…` is `U+2026`, encoded as `E2 80 A6`: a language's
ellipsis endpoint has that **one** core character endpoint as its parent.
Constructed three-period ellipses are deferred to later engine discovery work.

A source-defined form containing multiple Unicode scalars retains one ordered
parent per scalar. Keep repeated occurrences, exact scalar order and exact
UTF-8 reconstruction. Preserve source sequences rather than normalizing,
folding case or replacing them with visually similar forms. Case-related
forms require source evidence and language-appropriate casing rules.

A source-defined form has a distinct endpoint in each language where it is
used, preserving its actual ordered core parents. Repeated core parents retain
separate ordinals; a core child listing includes a given language endpoint
once. Child updates add to the existing listings, preserving existing core
relationships. Source inventory roles remain evidence for applicable groups;
an index exemplar is not automatically an alphabet member or a seeded endpoint.

The active language's memberships and base/delta references determine which
values are assembled. The grouping centroid is a calculated/cache aggregation
representation, separate from a literal's structural mass. Do not replace a
character's `token.mass` with a group aggregate or put group containment into
`token_parent`. Concrete centroid preparation and nested rollup mechanics
remain cache-manager implementation work. Final grouping identities and any
new literal slot allocations belong to the reviewed write slice.

Cold definitions supply the native records described in
[first-stage-data-object-model.md](first-stage-data-object-model.md): resolved
identities, ordered parent occurrences and exact structural counts for literal
construction. Language/group memberships are separate from those parent
occurrences; the bounded API does not implement group centroid aggregation.
Warm live uses remain separate from reusable definitions. Endpoint-to-character
use is the previously identified 1:1 equivalence; storage/composition depth does not
create an extra conceptual LoD step. General cache-manager assembly remains
planned; the bounded native preparation API is already built.

## Reverse child storage follow-up

The [range-compressed child-list direction](../kernels/database/WORKING-SET-AND-LEDGER.md#range-compressed-reverse-child-listings-patrick-2026-10-13)
is accepted for follow-up in #134. Dictionary-order word allocation should
improve locality for later lexical ingestion; it does not replace the accepted
scalar ordering or stable ledger for current letter seeds. Keep low-value
traversal references for common words complete, even when they are rarely used
to enter documents. Future string dedupe may shorten direct listings through
real composition rewrites. Logical reciprocal counts remain distinct from
physical range-entry counts. Current manifests still enumerate individual
child additions until the representation is implemented and reviewed.

## Machine-readable sources

Use a scripted import with pinned inputs and source hashes:

- [Unicode Character Database 17.0.0](https://www.unicode.org/Public/17.0.0/ucd/):
  scalar identity, names, general categories, script/script-extension metadata
  and casing data. UTF-8 is computed from the exact scalar sequence.
- [CLDR 48.2](https://github.com/unicode-org/cldr/tree/11299982335beb974c1c63c45265184e759c0f41/common/main),
  commit `11299982335beb974c1c63c45265184e759c0f41`: language/locale exemplar
  sets, including main, auxiliary and punctuation inventories. Retain each
  set's source role and draft status. Index exemplars are additional evidence,
  not a declaration of a language's alphabet or alphabet order.
- The complete selected Kaikki exports, when lexical ingestion begins:
  source language codes and observed written forms extend the coverage audit.
  Observed characters and declared alphabet inventories remain distinguishable.

Parse CLDR's UnicodeSet syntax with ICU, including ranges, escapes and
multi-character strings. Resolve CLDR aliases, explicit parent locales and
inheritance markers before producing a full inventory. Case expansion must
respect the language, including Turkish dotted/dotless I. Do not treat a
Unicode script block as the alphabet of every language using that script.

CLDR supplies many language inventories, but does not cover every Kaikki
language or every historical orthography. Produce a coverage matrix keyed by
source language/locale/script, with provenance, inherited coverage and missing
inventory sources. Additional machine-readable sources can be added without
changing the parent-resolution contract. An absent inventory must stay visible
in the report; it cannot silently remove a language from the ingestion scope.

The existing `sources/unicode_table.txt` is an approximately 2,000-character
summary with explicitly incomplete coverage, so it cannot drive this import.

## Script output and acceptance checks

The first implementation is an offline bootstrap/import script. It emits a
deterministic candidate manifest and a coverage report before writing data.
Python here is restricted to bulk bootstrap population and preparation/checks
of those batches. Offline operation alone does not authorize Python components.

The v2 candidate manifest separates source values, language endpoints, core
child additions, group descriptions and membership edges. Each source record
retains its language/locale, script
context where available, inventory role, exact scalar sequence and pinned
provenance. Each language endpoint carries ordered core character parents,
including single-scalar letters. Core child additions carry each referenced
endpoint's complete set of language children for this batch. Source sequences
are evidence, not an extra set of shared linguistic tokens. Group descriptions
distinguish languages, their
subgroups, alphabet groupings and punctuation groupings, including the required
centroid representation without inventing centroid coordinates.

Deduplicate memberships by exact member/group identity, retaining their source
evidence. Preserve literal repetitions at separate parent ordinals. Report
source memberships, unique source values, language endpoints, parent occurrences,
core child edges, actual group memberships and case-expanded candidates as
separate counts. UTF-8 bytes and derived structural
counts remain validation evidence. Source keys are preview identifiers;
the initial group and new-literal addresses now have a retained bootstrap ledger.

Before a batch is accepted, verify automatically:

1. Each sequence contains valid scalars and reconstructs the exact input bytes.
2. Every referenced endpoint exists in the target core inventory with complete
   structural mass and the expected construction: ordered nibble parents for
   ASCII byte-token endpoints, ordered byte parents for multibyte endpoints.
   Missing or inconsistent endpoints produce a report rather than a core edit.
3. Ordinals are contiguous and repeated parents remain separate occurrences.
   Each language-to-core parent has a matching core-to-language child entry;
   duplicate, missing or unrelated child entries fail validation. Core child
   updates must be additive, preserving existing listings.
4. Language, language-subgroup, alphabet and punctuation memberships use
   `members` / `member_of`; both directions agree with their owning records.
   Every grouping has its distinct centroid representation. Group containment
   creates no literal parent edges or duplicate character definitions.
5. A rerun matches the existing full construction, producing no duplicate
   records; conflicting definitions are reported before writing.
6. Per-language coverage and expected batch totals agree with the pinned input.

## Completed read-only preview

An offline preview parsed five inventory roles for six base locales using
CLDR 48.2 and Unicode 17.0.0. These counts are **source memberships**, not
alphabet-letter counts or allocated HCP objects:

| Locale | Source memberships | Distinct scalar sequences | Memberships using multiple endpoints |
|---|---:|---:|---:|
| English `en` | 122 | 122 | 0 |
| Czech `cs` | 133 | 133 | 2 |
| Turkish `tr` | 132 | 131 | 0 |
| Arabic `ar` | 111 | 83 | 0 |
| Persian `fa` | 119 | 85 | 0 |
| Urdu `ur` | 154 | 107 | 0 |

The 771 CLDR source memberships reference 247 distinct character endpoints.
They are evidence rows, not 771 new character objects or the final HCP edge
count; the membership-driven importer must derive shared-value/group edges.
The preview preserves inventory roles, expands literal UnicodeSet patterns with ICU 76,
and resolves the selected base locales' empty auxiliary-punctuation fields
through `root`. It does not implement general locale inheritance, aliases or
language-sensitive case expansion, and is not the production importer. Full
property-based parsing needs an ICU version compatible with the pinned UCD.

| Source form | Scalar sequence | Derived core value reference(s), in order | UTF-8 |
|---|---|---|---|
| English `A` | `U+0041` | `00.00.00.00.23` | `41` |
| English `a` | `U+0061` | `00.00.00.00.2Z` | `61` |
| English `.` | `U+002E` | `00.00.00.00.1k` | `2E` |
| English `…` | `U+2026` | `00.00.00.04.bi` | `E2 80 A6` |
| Czech `ch` | `U+0063 U+0068` | `00.00.00.00.2b`, `00.00.00.00.2g` | `63 68` |
| Turkish `ı` | `U+0131` | `00.00.00.01.2r` | `C4 B1` |
| Turkish `İ` | `U+0130` | `00.00.00.01.2q` | `C4 B0` |
| Arabic `؟` | `U+061F` | `00.00.00.01.ND` | `D8 9F` |

The preview checked all 256 byte definitions against the retained
[2026-09-28 encoding-floor export](../data/postgres/snapshots/2026-09-28-encoding-floor/MANIFEST.md):
addresses, mass-2 byte values and ordered mass-1 nibble constituents. The
export's parent-row mass cells remain NULL; this check does not populate them.
Non-ASCII addresses are derived from the native address layout in
[PR #111](https://github.com/Human-Cognome-Project/human-cognome-project/pull/111),
at head `5120ee6e6316bf76b6cd7a91ec51913054464877`.

A separate pure-data check compared the preview's address calculation and
UTF-8 encoding to that native bootstrap implementation for **all 1,112,064
valid Unicode scalars**, including ASCII. Addresses were strictly increasing;
address and UTF-8 mismatches were zero. This verifies derivation, not the
existence/integrity of every row in a current live core store. No database was
connected, created, restored or populated for either check.

## Phased execution

The [accepted letter population plan](linguistic-bootstrap-population-plan.md)
defines the initial numeric frame map and bounded two-store bootstrap work.
PR #132 accepts implementation and isolated validation. The
[bounded writer](letter-population-writer.md) now has isolated PostgreSQL
population, recovery and unchanged-rerun evidence. Existing user stores remain
unmodified pending implementation/schema review and explicit target selection.

**Offline slice built:** `tools/linguistics/` pins CLDR 48.2, UCD 17.0.0 and
ICU4J 78.1, resolves source inheritance/aliases and emits distinct language
endpoints, core child additions, symbolic group descriptions, deduplicated
reciprocal membership candidates and coverage. Its English pilot has 84
linguistic endpoints referencing 84 existing core character values. The expanded
six-locale run preserves the 771 source memberships while separating casing
candidates and actual group edges. Index exemplars remain evidence only;
multi-scalar case mappings do not fabricate literal constructions. The
[checked-in evidence](../data/linguistics/previews) is regenerated and compared
in CI. The validator inspects supplied plain/gzip COPY exports without SQL
execution or restoration. The current **2026-10-03 full UTF-8 export**, extracted
from #111 into [snapshot PR #130](https://github.com/Human-Cognome-Project/human-cognome-project/pull/130),
passes the English and six-locale endpoint checks with zero missing values or
observed construction conflicts. The September 28 floor remains historical
evidence and is correctly reported as partial; its 14 missing English
punctuation endpoints are present in the current export. Current reports
validate 286 and 492 endpoints/dependencies respectively, using the supplied
export without connecting to a live core. No persistent membership or centroid
assembly is implemented by this offline slice.

**Multilingual bulk seed preparation, 2026-10-12:** the initial
profile now covers 20 languages across Latin, Greek, Cyrillic, Hebrew, Arabic,
Armenian and Georgian scripts. It has 2,707 linguistic component endpoints,
65 group descriptions and 5,460 membership edges, with no source gaps. Its
2,741 ordered core parent references have 2,741 reciprocal child additions
on 890 core endpoints. All
1,082 referenced core endpoints/dependencies pass the current export check.
The batch retains shared core identities, distinct language endpoint identities,
exact forms and both construction/membership reciprocals for database seed
review. A flat catalog lists the complete batch's alphabet/punctuation
endpoints, parents and additive core child updates. The accepted address ledger
and isolated population now retain these records; the full-snapshot load and
unchanged rerun pass exact read-back. The generic Python selector and its working-area
bundle format were removed; this work is limited to database seeding.
The current test objects are individual letters in each language.

The objective is functional bootstrapping: create an initial connected
framework around which further structure can form. UTF-8 is the encoding
target for now. Once sufficient density supports viable physics, subsequent
material and other encoding-table qualification come through standard methods.
This stage does not assign a new analyst architecture or impose another
general physics qualification gate.

1. **Script and manifest:** implement the reusable source importer and
   read-only target-core validator; generate per-language inventories and
   report missing sources. Begin with English's 52 ASCII letters and 32
   CLDR punctuation forms, including the single-character ellipsis. These
   are 84 linguistic endpoints with core character parents, reciprocal core
   child additions and applicable language/alphabet/punctuation memberships. Emit
   the language/alphabet/punctuation grouping descriptions and English's
   broader-group membership evidence. Then add auxiliary inventories/locales.
2. **Persistent link slice:** finalize grouping/new-literal allocation and the
   bounded cross-store reference/write contract, then add the reviewed
   memberships and any required group naming constructions through the owning
   controller. Validate shared identities, membership reciprocals, distinct
   group centroid representations and an unchanged rerun. Every language
   endpoint's parent list and its core child additions belong to this batch.
3. **Warm assembly:** feed the pilot memberships and value trees to the
   cache-manager/native preparation boundary. Check that an English selection
   assembles the distinct language-letter objects and distinct alphabet/
   punctuation group centroid representations over the exact byte structures.
   Follow English variant -> English -> broader-group membership links. This is
   data/assembly validation, without reopening general physics qualification.
4. **Expand coverage:** repeat the source-driven cycle for additional alphabetic
   language inventories and local deltas. Retain source gaps for later inputs.
   Detailed conceptual and ideographic modeling follows its own discussion.

The current controller resolves references in one PostgreSQL connection, and
the schema's parent/member foreign keys target its local `token` table.
Those keys cannot directly reference a separate Linguistics database. The
generated manifest carries the linguistic endpoint definitions, core-value
parent references, reciprocal core child additions and membership edges.
Persistent population must cover both stores and both reciprocal pairs. The
bounded bootstrap boundary is implemented in the accepted-scope population writer;
the unchanged native controller remains excluded from mutation of these stores.
Core inventories are reused rather than repopulated as a side effect.
Previously identified record-integrity work in PR #111 remains separate and
is not cleared by the derivation check. Appropriate source/data/native checks
belong in local CI.
