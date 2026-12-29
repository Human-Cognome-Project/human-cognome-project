# Direct Warm v3 comparison

[Choose multiple live copies](SELECTION.md) from a supplied catalogue.
Compare two mechanical inputs with just one membership changed.

[Inspect two contributors live](INSPECT.md) in the experimental CPU study.
Find a shared field, watch a removal and reopen with the survivor in view.
[Admit a second occurrence](DUPLICATE.md) of a live pinned object under
an independent Hot ID and test the version 1 save boundary.

[Run the Phase 4 study](RESUME.md#operator-entry-point) to choose a
public roster after startup, save it and resume in another process.
The [full-span comparison](SPAN.md) adds optional clearance checks
between averaging and publication on the same study. The
[quiet roster study](QUIET.md) follows live additions, removal and
two ordinary restarts after the device queues empty. The
[whole group study](QUIET-GROUPS.md) adds a nested occurrence,
changes its exposure and compares both removal orders. The
[two-group comparison](QUIET-TWO.md) then removes the occurrence
used to instantiate a second group. The
[second definition study](QUIET-BRANCH.md) admits an explicitly
advertised branch as its own root and reuses a vacated lane.
The [traversal budget study](QUIET-BUDGET.md) compares four and five
cached root walks with the same six entry slots. The
[automatic comparison](QUIET-AUTO.md) sizes queues from the trusted
catalogues and compiles each walk on first use. The [larger roster
comparison](QUIET-ROWS.md) measures the rows needed by folded and
exposed copies at the same five roots and tests recovery on exhaustion.
The [independent row comparison](QUIET-FIELDS.md) holds entry capacity
fixed and checks recovery at the separate 32-field limit. The
[full multilingual catalogue](CATALOGUE.md) checks detached field
discovery against the retained operator and identifies the live
comparison’s admission and storage constraints. The
[retained CPU entry](LIVE-CATALOGUE.md) now opens that full publication,
edits exposure, places full spans and resumes its own ordinary V5.
The [Hot roster experiment](HOT-ROSTER.md) checks the composed V5
boundary after a removal and reconstructs the reduced study separately.
The [versioned study checkpoint](STUDY-CHECKPOINT.md) persists the
current roster through the retained comparison’s normal commands.

[Phase 1](../../../docs/snode-realignment-plan.md#1-establish-direct-execution)
and [Phase 2](../../../docs/snode-realignment-plan.md#2-resolve-the-relationships-the-path-cannot-supply)
start from a validated bundle, exposure, study-coordinate pose and schedule.
The prepared reference uses the production projection, a Harness with the
declared spaces, prepared owner, restart and tick. The independent candidate
specializes native reads from the pinned definitions before projection.
Each side uses a separate Runtime. The live cases keep one native tree across
all edits and ticks in a replay. The observer never supplies a tick input.

## Reproduction

Use a Release engine build with the matching Taichi fork and
`HCP_WITH_VIEWPORT=ON`. Run the [reference controls](../../../docs/snode-realignment-plan.md#reproduction-notes-for-the-first-comparison)
separately. The comparison tests use one and two CPU workers.

```sh
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" --no-tests=error -V -R '^snode_.*_[12]$'
```

| CTest prefix | Evidence |
|---|---|
| `snode_comparison` | Original carry, cancellation, hold, retry, changed ordinal, self expiry and sleep controls on #590 |
| `snode_fields` | Rebuilt first use, partial, full, last close and reopening through the other branch. F has mass 10, moment 50 and X = 5 whenever open. G stays dormant. The closed selection drops the inactive focal request. |
| `snode_omitted` | Seven listed paths and eight pinned ordinals. The unlisted unit stays on the folded cover. |
| `snode_large` | The six-ordinal fixture with a 64-bit entry and exact shares above 2⁵³. Check Z9 before emitting FP32 and compare repeated membership credits in ZB. |
| `snode_context` | The same parcel reaches F through two membership paths and its organizer. F counts it once. The organizer reads F without contributing. The dirty second poll includes a sleeping entry. |
| `snode_pairs` | Direct execution in both modes against pinned mixed-divisor and publication controls. A second pair scatters wakes while its centre holds. |
| `snode_roles` | F and M are unit aggregates. Definition F at 2, definition M and membership F at 7 are separate observations, with separate claims and ordered inputs. |
| `snode_live` | [Live exposure, recovery and reuse](LIVE.md) on one native tree per study. |
| `snode_reuse` | [Shared addresses](POOL.md), [earlier partitioned ranges](RANGES.md), [native field participation](NATIVE.md), mixed traversals, path permutations, shared packets and guarded reuse. The ordinary build pairs admission and the first two advances. |

### Separate prepared contact reference

The #590 base lacks the mixed prepared motion. The normal build therefore
runs the pair tests on the direct tree only. For the independent prepared
comparison use [#584 at `26324d3c`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/26324d3c0c0388222ec004747df1008d6c2f1dbc).
Use a separate checkout and a separate build directory configured with the
same engine options. `CMAKE_PROJECT_INCLUDE` adds only a test target to that
build. Its library, fixture headers and engine headers come from #584. Its
candidate and observer sources come from this directory.

```sh
comparison="$PWD/engine/tests/snode_comparison"
cmake -S "$CONTACT_SOURCE/engine" -B "$CONTACT_BUILD" \
  -DCMAKE_PROJECT_INCLUDE="$comparison/contact-reference.cmake"
cmake --build "$CONTACT_BUILD" --target snode_contact_reference \
  viewport_prepared_retained_profile_test retained_centroid_targets_test
ctest --test-dir "$CONTACT_BUILD" --no-tests=error -V \
  -R '^(snode_contact_reference_[12]|viewport_composed_neighbours|retained_linked_expiration_cpu)$'
```

Both endpoints read the completed pose with the existing native pair law.
The candidate derives each mixed divisor from one self, whole responses
and the distinct levels of the partial source declarations. The reference
observer independently uses the fixture's two partial levels for B. The
test compares every ordered offset, link target, reconstructed raw request,
publication, evaluation and pending bit. This does not add contacts to #590.

## Reading the trace

The three supplied corrections check native traversal before the real targets.
For each pose, the log prints X, evaluated and pending bits, and the ordered
inputs **for the next tick** as field, exact fraction and offset. On an
evaluation it also prints the divisor, incoming carry and raw target that
produced this pose. The test compares all three axes, including a swapped
ordinal fixture with nonzero Y and Z. The reference target is reconstructed
from the observed ordered inputs and actual parent displacement. The candidate
captures it before retained rounding. The test reads evaluated IDs from the
second row of the reference position workspace immediately after publication,
before another attempt can reuse it. It reads pending bits from committed
activity. It checks the same body and field handles throughout each reference
run. Candidate coordinates are fixed under one live tree, with lane identity
and any saved connector offset checked before each commit.

## Rechecking a held child

Each direct run must match its reference, including evaluations and pending
work. All cases require identical numerical results across modes. In
[`carry-end`](https://github.com/Human-Cognome-Project/human-cognome-project/issues/589)
the selective path keeps the existing work bit when a child consumes nonzero
parent carry on an advancing tick. A held child transmits zero displacement.

Use u = 2⁻²⁰, one FP32 ulp at 10. Start P at 10, B at 10 − 22u and the folded
root at 10 − 16u, with C hidden. On tick 1 the four unit-weight B offsets are
3u, 8u, 0 and 3u. The mean is 3.5u. P supplies −4u. B holds and its fields
hold. On tick 2 P holds. B has the same inputs with zero carry. Both modes
publish B = 0x411fffee, F = 0x411fffef and P's next self change = +4u.
Folded entry 9 sleeps through selective motion and wakes on the field change.
B clears pending on tick 10 and sleeps on tick 11.

`carry-retry` refuses tick 2 with zero work budget on the prepared path and
discards a staged candidate before direct commit. Both check committed state
and pending work, then retry against the clean run. `carry-hold` inserts
a zero-duration tick after the cancellation and checks resumption against
the same clean result.
The separate `expiry` case checks consumption of a cancelling self input and
same-tick carry to a sleeping child on tick 3.

## What the tree supplies

The entry lane and ordinal axes address exposed bodies and any intervening
connectors. The generator follows the tool's ordered edges, skips absent
subtrees and emits the active paths in a single outer native traversal.
Each child receives its nearest exposed parent's completed displacement
once. Local centres and self changes live at the organizer coordinate.
There is no projected occurrence hierarchy, frame lookup or global depth loop.

A path alone cannot establish whether another branch opens a comparison,
where a hidden parcel is represented, or which physical peer to read.
[Binding](bindings.h) walks the entire pinned construction twice at selection.
The first walk opens comparisons from primary uses. The second credits
terminal parcels, suppressing repeated routes within each parcel. Definition
and ordinal roles use the finest exposed cover at the declaration's level
when exposed. Membership uses the finest exposed position across levels.
An unlisted branch inherits its enclosing level. The fixed comparison supports ordinary
Warm roles, positive whole child contributions and fixed selections. It
rebuilds bindings and generated kernels on any recipe, span or exposure change.

## Cost and lifetime

| Owner and lifetime | What fails without it and what it costs |
|---|---|
| Selection temporaries | Pin and listed-path maps resolve revisions and level declarations. Membership closure stores distinct targets per pin. The recursive path and per-parcel set prevent duplicate credit. Active role maps combine exact slices by occurrence, ordinal and receiving level. Dropped after specialization. Two walks can expand repeated subtrees exponentially in definition depth. |
| Test shape, one run | One entry ID per lane, one tool pointer per selected prefix, one mass per exposed path and one width per depth are needed to emit and decode coordinates. Each ordered source stores an occurrence, ordinal and 64-bit count. Each reading stores a field index, exact weight and two role flags. Receiver-only sets prevent adding contextual mass. Mixed cases retain one target count per receiver. Host maps survive for diagnostics. There is no per-tick upload of these bindings or edit index. |
| Native bodies, one run | A pointer lane holds an 8-byte tag, a 4-byte visit witness and one bitmasked work cell with a 4-byte leaf. Each coordinate reserves 56 logical bytes for accepted or saved XYZ, trial XYZ, carry, raw target and two flags. The raw target and lane witness are diagnostic. Dense capacity at depth d is lane count times the product of the first d selected ordinal widths, including holes. |
| Native packets, one run | Each packet reserves 64 logical bytes for two XYZ centres, two masses, two self vectors, a dirty word and a diagnostic scatter word. There is a packet at every coordinate of an organizing depth plus a shared array sized to active fields. Local indices leave holes in the shared array. Only the shared coordinate for F is used for F. |
| Motion and field work, each attempt | Reset dirty words over active fields and scan exposed pending bits to select lanes. Moved sources mark fields atomically. Only evaluated bodies consume ordered responses. The reduction visits active packets, staging unchanged values and recomputing dirty centres from all ordered contributors. A dirty organizer also polls both local poses. Validation covers exposed bodies and active fields, then reads four status bytes. Serialized commit consumes bodies before scattering wakes. The host synchronizes before recording completion. |
| Test readback, admission and completed steps | The direct observer copies 4 bytes per lane, 44 per exposed body, 12 per reading, another 12 per link reading and 24 per field. It visits sleepers too. The reference uses detached viewport observations, one pending word and two workspace words per particle slot. Both traces retain decoded responses and field inventories per state. The retry checks add a snapshot around refusal or discard. |

`selection` reports each binding inventory. `visits` uses native lane,
evaluation and dirty witnesses. Response and source counts sum the ordered
rows on those witnesses once per logical calculation, excluding repeated
axis loads, validation and observer scans. `dormant` counts lanes skipped by
motion. `skipped_in_lane` counts exposed paths skipped inside visited lanes.
Dormant lanes still incur selection and validation work. Potential membership
and unlisted ordinals are never scanned at tick time.

Logical bytes exclude container overhead, path allocations, padding,
compiler state, traversal lists and pools. The [live comparison](LIVE.md) adds bounded edits and coordinate reuse.
[Phase 4](COST.md) measures bounded CPU and CUDA cases separately.
[Mixed traversals](MIXED.md) extend [the first reuse study](REUSE.md)
to two definitions advancing together on CPU and CUDA.
[Live composition](COMPOSITION.md) uses the explicit cost target to
add new definitions during an active study and trace their first use.
[Linked compositions](LINKED.md) trace inherited responses to their
original SNode trees and test the two startup capacity settings.
[Compiled accesses](COMPILED.md) resolve those reads at definition
arrival and measure the code, storage and tick costs of sharing patterns.
[Fixed totals and persistent mass](INVARIANTS.md) moves response totals
to compilation, checks membership edits and compresses repeated addresses.
[Occurrence-local moments](MOMENTS.md) combines source rows into one
weighted XYZ publication per occurrence and participating field.
[Selective composition](DELTAS.md) follows changes through sleeping
ancestors, late sources and next-tick receivers. It measures the
remaining scans and compares the same inputs fully loaded.
[Retained field moments](RETAINED.md) tests weighted displacement
updates and native pending lists against that comparison.
[Membership edits](EDITS.md) reproduces drift on retirement and
rebuilds only the affected field moments from current participants.
[Ordinary motion and batched release](MOTION.md) tests fixed-membership
cancellation, real propagation and one dispatch for 9,799 retirements.
[Overlapping fields](RELATIONS.md) checks relative responses under
translation and isolates rounding in motion and edit products.
[Release validation](RELEASES.md) compares the capacity bitmap with
sorting a mutable ticket batch.
[Live Warm exchange](EXCHANGE.md) changes arbitrary declared covers on
reusable walks and continues from the candidate's own V5 checkpoint.
[Exposure costs](FRONTIER.md) separates compiled structure, live cover
edits and pending motion with retained shared moments.
[Publication study](PUBLICATION.md) measures shared host state, variable row
ranges and the barrier between field completion and pose commit.
[Local exposure edits](LOCAL.md) checks packed capacity, removes the body
header table and measures affected relationships.
[Response weights and placement](PLACEMENT.md) tests combined shares,
temporary donor data and reopening at the live row limit.
[Individual contributions and crowded edits](PRESSURE.md) checks larger
weights and measures when unchanged relationships need to move.
[Wide responses and admission](WIDTH.md) reconciles movement against installed
rows and retries a late definition in a fresh wide receiver through V5.
[Shared-field restart](SHARED.md) keeps a separately admitted member
through a committed save, fresh acquisition and later retirement.
[On-demand assembly](DEMAND.md) publishes a public roster chosen after
startup and restores repeated occurrences through two checkpoints.
Occupancy and production retirement remain open.
