# Bounded active workbench — Stage D

## Shared composed projection

`ActiveAssembly::assemble` projects acquired v3 recipes with the same study
ownership and occurrence index used for the retained letter recipes. Its
`projected_occurrence` view carries the exact definition pin and construction
prefix, the incoming ordinal and integer share, and the supplied space binding.
The root and each primary step introduce a conceptual level. Secondary
compression and naming-equivalent nodes inherit the level of their attachment.
Exposing a path across levels requires the construction parent at each
crossing. Internal genealogy can coexist at one level.

Each exposed descendant replaces its share of the nearest exposed ancestor at
the same level. The ancestor retains the rest of its mass and each remaining
ordered parent share. A fully represented ancestor can remain in the selection
as an identity with zero residual mass. Each represented share carries the
groups of its exposed occurrence, its active construction ancestors at the
same level, and its owning root. The projection counts each share once for
each group, including when the exposed occurrence and an ancestor share it.
Raw construction links retain their full exact shares. Separate conceptual
levels describe separate representations of the same underlying mass.

The [acquired control](../tests/composed_projection_fixture.h) publishes two
identical non-text objects to Warm. It follows one through a six-ordinal path,
partial and full expansion, and refolding while the other stays folded.

### Shared fields in native admission and exchange

The logical projection describes the available representations. Native
admission resolves [one field per declared use across the study](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7891751792).
The selected paths with represented mass expose their definitions and
membership closures. A named construction role exposes its selected
share. An ordinary stored slot needs an exposed child to open its parent
comparison. The observer can follow a field without activating it.

Admission visits each terminal occurrence or unexpanded ordinal once.
For each exact share it walks the declaration path outward, crediting each
active field once. Definition and construction roles use the declared
representation. Membership shares follow their deepest exposed body,
including when a folded path qualifies through its retained membership.
Repeated ordinals retain their mass. A fully distributed organizer can
still receive its whole-field comparison while its member reduction
supplies the local self input and frame carry.

A folded ordinal may lack a separate occurrence path. In that case
[the pinned share calculation](../src/assembly/folded_field_shares.h)
follows its complete definition and upward memberships at the containing
binding. It reuses a summary for each definition and level within one
preparation. Every incoming ordinal contributes its exact share. A group
already credited for the whole cannot gain that same mass from a descendant.
Admission filters these shares to active comparisons. Capacity planning uses
the possible declared comparisons and reserves the affected participation
rows without allocating child particles.

An edit preserves the claims of other entries. The first primary use
adds eligible rows from those entries, and the last close retires them.
Capacity includes those rows in the batch for the edited entry. The
[shared-field control](../../tools/viewport/native/prepared_retained_profile_test.cpp)
checks the selected sources, receivers, folded-only tick and restart.
The [readback](COMPOSED-BOUNDARY-READBACK.md#shared-field-control)
records the CPU and CUDA results.

### Local positions across live cover edits

On the retained FP32 organizer path, surviving claims keep their study
coordinates. [Composed exchange](../src/assembly/prepared_composed_exchange.cpp)
indexes folded children by the immutable projection row for their entry
and ordinal path. A fold records the child's accepted XYZ minus its
parent's XYZ. When the parent returns in that edit, its native weighted
placement supplies the origin. On disclosure the departing parent can
still supply that origin.

Exchange walks the paths from child to parent to mark the origins
needed for each save and restore. A hidden intermediate can supply
an origin. Other folded siblings retain their offsets without evaluating
a position, even if it would overflow at the current origin.

[Admission](../src/field/prepared_update.cpp) resolves the marked paths
from parent to child before the prospective field reduction. A first
disclosure takes its native donor placement. A returning child adds its
saved FP32 offset to the current parent position. A nested reopen uses
the restored parent. The owner updates the saved offsets only after the
edit succeeds. These offsets belong to the live study and do not extend
the checkpoint format.

The [Warm cover check](../../tools/viewport/tests/check-composed-corrections.mjs)
tracks both shares of 2, the surviving claim and the immediate field
centre at completed tick 1. Run the
[native controls](../../tools/viewport/native/prepared_retained_profile_test.cpp)
with `ctest --test-dir engine/build -R '^viewport_composed_(organizers|siblings|geometry)$' --output-on-failure`.
They exercise a refused reopen and retry after parent movement and a
two-level reopen without an intervening observation. The sibling control
supplies translated FP32 positions directly. It checks a hidden connector
at 10 + 2 + 3, folds B while A stays dormant, then checks overflow
refusal on opening A and recovers both offsets at a valid origin.
For a CUDA build run `viewport_prepared_retained_profile_test` separately
with `--composed-organizers --cuda`, `--composed-siblings --cuda` and
`--composed-geometry --cuda`.

### Declared neighbours inside moving frames

For an ordinary Warm v3 selection with contacts, use
`retained_population_submission` with retained FP32,
`PreparedMotion::ComposedNeighbourTargets`, organizers enabled and
one positive FP32 span per Warm contact in recipe order. A span is
the sum of the occupied radii in study units. The two endpoints must
be distinct active occurrences. An absent span refuses admission.
A binary packet for a declared link contains two full-mass sources.
A shared comparison with two sources still supplies its point centroid.

[Structural admission](../src/assembly/structural_admission_plan.cpp)
preserves the level of each partial share at its declaration.
[Live refresh](../src/field/live_hierarchy_refresh.inc) counts each
receiver's whole fields and participating partial levels, including
when a shared packet first opened at another level. This count plus
one self term is stored alongside the receiver's response offsets.
A simple self contributes zero displacement. An organizer's preferred
row contributes its completed member change with full weight.

The [retained kernel](../src/field/live_hierarchy.cpp) reads both
endpoints at tick start, even when the parent already has an accepted
candidate. It adds the accepted parent shift once before rounding.
Dirty physical links schedule both endpoints even if their centroid
holds. Changed shared packets still schedule all their recipients.

The [moving-frame control](COMPOSED-BOUNDARY-READBACK.md#declared-contacts-in-moving-frames)
uses a fixed selection. The existing composed exchange guard still
refuses contact-bearing recipes. The direct tick has no post-average
span placement. Neither interaction ties nor coincident axes are
resolved by this profile.

### Qualify the full retained catalogue through Warm v3

The local probe publishes a new composed study from an exact retained v2
catalogue. It reuses all public definition pins, ordered construction shares,
memberships, and the recorded geometry. It declares folded letter roots and
their inactive character and byte paths. A direct one-byte character uses
the recorded edge from the letter. A multibyte character has its own prefix
before each byte. This control gives the letter and intervening character
the owning node at 64 units and the exposed bytes the finer node at 1 unit.
The definitions retain the construction below the declared byte bindings.

Use an isolated copy of the qualified Warm v2 catalogue store. The
[multilingual handoff](https://github.com/Human-Cognome-Project/human-cognome-project/pull/520)
identifies the source publication. Supply the test manager's authorized
actor and instance and the exact catalogue selection and revision. Apply
migration 003 to the copy. With Warm integration enabled, build and run
the probe from the repository root.

```bash
psql -Xq -v ON_ERROR_STOP=1 --dbname="$HCP_WARM_TEST_CONNINFO" \
  -f kernels/database/warm/migrations/003-composed-recipes.sql
cmake --build engine/build --target composed_retained_catalogue_probe viewport_live_study
engine/build/composed_retained_catalogue_probe \
  "$MANAGER_ACTOR" "$MANAGER_INSTANCE" "$CATALOGUE_SELECTION" "$CATALOGUE_REVISION" \
  > composed-context.json
export HCP_RETAINED_WARM_CONTEXT="$(cat composed-context.json)"
source engine/build/engine-env.sh
printf '%s\n' open 'tick 1' 'expand 465 . 0 0/0' 'tick 1' \
  'expand 465 . 0 0/0 0/1' 'tick 1' 'refold 465' 'tick 1' quit > composed.commands
env -u HCP_CORE_TEST_CONNINFO -u HCP_LING_TEST_CONNINFO \
  engine/build/viewport/viewport_live_study --retained --paused --threads 2 --direct \
  --dt 0.000001 --commands composed.commands > composed.jsonl
node tools/viewport/tests/check-composed-retained-catalogue.mjs composed.jsonl
```

The local run re-acquired the new publication with 2,133 folded roots,
7,977 declared occurrences, and all 3,103 original exact definitions. It
processed four ordinary FP32 ticks through the Warm-only operator. French
`í` disclosed C3, then AD, and refolded. Its owning level maintained four
represented units and its fine level showed the two-unit shares in order.
At each edit all 2,132 unrelated roots kept their exact state and native
claims at the completed tick. Composed V5 replay on this catalogue follows
[#519](https://github.com/Human-Cognome-Project/human-cognome-project/pull/519).

## Logical header and standalone target — 2026-11-23

Contributor implementation under [#343](https://github.com/Human-Cognome-Project/human-cognome-project/issues/343),
following [#419 decision 7109569209](https://github.com/Human-Cognome-Project/human-cognome-project/pull/419#issuecomment-7109569209)
at reviewed `eabf688d3508524596d2deda5759b569b3a21fe8`. Tested source
`77559b32e5af1f1873bd8b58de85ff158f056103`, tree
`3b9582c0ae06762b1b4e9aa9ffc7d5d045ceb854`, native fork tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`; recursive pins match.
Published source `bbfd866adfca29ecbbbf280d452fc567a103b360` has the exact tested
tree. Connected-app commit metadata differs because shell HTTPS push lacked
credentials; the evidence's incremental Git bundle retains the exact local
tested commits, with both initial/corrected tree mappings verified.

[`active_assembly.h`](../src/assembly/active_assembly.h) now holds the unchanged
logical declarations. [`active_workbench.h`](../src/assembly/active_workbench.h)
includes it as the compatibility umbrella and retains the native session/report
declarations. Logical implementation stays in `active_workbench.cpp` and calls
the existing `detail::intrinsic_enclosing_radius` directly for supplied local
geometry. The public `assembly::enclosing_radius` symbol and its delegation in
`study.cpp` remain unchanged. There is no new geometry formula or API semantics.

[`active_assembly.cmake`](../src/assembly/active_assembly.cmake) exposes the
existing logical target with only `membership_fields → letter_projection →
warm_values` dependencies. The native session explicitly links `study_assembly`;
structural preparation explicitly links `field_core`. Its test also explicitly
links `study_assembly` because the existing test compares the public enclosure
wrapper with the intrinsic helper. The first qualification build exposed that
previously transitive test dependency; the correction and failed logs are retained.

An actual standalone [`active_assembly_test`](../tests/active_assembly_test.cpp)
compiles, links and exercises both legacy logical binding and v2 structural
binding, private scope/owner/version refusal, unavailable inputs, provenance,
revision/restart, inherited/replaced/cleared focus and geometry exceptions.
Opaque layout tokens are copied only; this test creates no native tree, runs no
physics and accesses no database. Shared/alternative occurrence rows remain
distinct from selected live exposure. Initial development assertions that
confused those rows and assumed definition order were corrected, with failed
logs retained; production behavior was unchanged by those test corrections.

### Qualification and preserved boundaries

- Fresh standalone Clang 15, GCC 11 and GCC 13 builds pass all five CTests.
  Dependency files contain no native engine/field/Taichi or libpq headers;
  link commands and `ldd` contain no Taichi, LLVM or libpq dependency.
  The active archive no longer has an unresolved public geometry-wrapper symbol.
  These runs used `5a3f35ad`; pure source, test and standalone CMake are identical
  at tested `77559b32`. Only the explicit native test link changed afterwards,
  so the successful standalone suite was reused without rerunning it.
- The same 29 logical checks pass against original `eabf688d` implementation and
  declarations, adapting only the new test's include spelling to the old umbrella
  and using the original native-linked wrapper. Their output matches all three
  standalone compilers and both native wrapper builds exactly. This before
  comparator is native-linked; it is not a claim of standalone support before
  this change.
- Clean-source quick local CI and sixteen Clang/fourteen GCC 11 native CTests
  pass at `77559b32` against the matching Clang/LLVM 15 CPU SDK. Existing native
  active-workbench, assembly, provenance, plan, viewport, prepared-plan lifetime,
  prepared submission and real refusal/retry/sibling controls are reused.
  Clang covers active submission with one/two workers × bulk/direct; GCC uses
  one-worker bulk/two-worker direct. No native test assertion was replaced.
- Original #418 real histories match across 132 phases and 24,024 row/dylib
  observations. Native registrations/backing and retirement record sets match,
  with only compilation duration normalized and independent UUID-keyed final
  Execution retirement order compared as sets. Earlier ordered records and
  existing drain assertions remain intact. The original archive/manifests and
  reused raw logs are verified.
- Source reconstruction proves byte-identical logical declarations and unchanged
  native declarations, class layouts and function signatures. The logical
  implementation reconstructs after reversing only includes and the geometry
  call substitution. The public wrapper/intrinsic source, session, prepared
  owner, field code and fork are unchanged. The existing Clang study archive
  remains byte-identical, retaining the public geometry symbol. Runtime bitcode
  stays `4a57d249a308b5a4523e788025515e7adbccce7565ecafe2871cc34094ca7ada`.

Archive `/tmp/hcp-active-assembly-77559b32-evidence.tar.gz`, SHA-256
`b44c1c0e4b928089238b1553aa23de429bcddac0c0577aee6b1d21acdc5f1c68`,
retains source pins, commands, exact source proof, standalone
headers/link/dependency evidence, original comparator, clean native tests,
before/after comparisons, failed development/build logs and verified reused
evidence. Fresh extraction verifies root and qualification manifests. This is
machine-local contributor evidence, not independently inspected hosted evidence.
The native command-file capture was reconciled to the actual executed runner;
the initial capture, original manifest and correction receipt are retained.

### Hosted state and next action

Main remains `3080687a`. #417–#419 are open and source-accepted; this branch pins
reviewed #419. Smoke passed on all three. #417's native run
[45220070965, job 137859808354](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45220070965/job/137859808354)
failed in `native-compiler (2, direct)` / `Collect and audit modules, then exercise
no-unroll modes`; its aggregate failed. The job log is retained, but detailed
assertions are redirected into the uploaded artifact, which was not inspected
here. Do not classify this as a flake or a repaired gate. #418/#419 native CI
remains pending at handoff. This local pass does not clear the hosted failure.

Return the bounded implementation for review and authoritative GitHub CI;
reconcile the existing hosted failure before dependency-order integration.
The prepared candidate transaction remains together under its session owner.
Native rollback/cleanup, complete accounting, admission credit, concurrency/GPU
and #324 are separate; #75/#111/#123 remain held. All merges stay maintainer-only.

**Current scope (2026-10-23):** This is the retained bounded **v1/FixedStudy**
workbench. #153 completed the type-phase simplification previously requested in
#152. Earlier local-test prerequisites below are historical; the full operational
GPU handoff now follows [#170's integrated CPU exit](../../docs/core-operation-readiness-plan.md).
[#171 structural v2](../../kernels/database/warm/STRUCTURAL-RECIPES.md) is built,
but enduring owner refresh, admission and lifecycle remain under #156. Do not
copy supplied-start/equal-count refresh behavior into that operational path.

**Explicit prepared entry — 2026-11-18 (awaiting review):**
[`ActiveSession::submit_prepared`](ACTIVE-PREPARED-SUBMISSION.md) is a separate
opt-in operation for the supported shared v2/f64 subset. It accepts pinned
source/model/resource choices, provisions its own Program-owned layout/Harness,
delegates to the existing prepared owner, and publishes a handle after bootstrap.
Core and viewport observations use its native completed state. Legacy `submit`,
tick and refresh semantics below remain v1; prepared tick is explicit and legacy
refresh cannot replace a prepared execution. This does not migrate the retained
capture executable or qualify actual retained source acquisition.

The [legacy source-layout lifetime inspection](LEGACY-SUBMISSION-LIFETIMES.md)
at `a0ec440b` observes the real `submit` path: registration discards its returned
tree handle, so late parameter failures and successful Execution teardown leave
source roots live until the pre-Runtime-finalization boundary. Activity roots
retire independently. The proposed existing-Execution ownership correction must
drain and destroy FixedStudy before source retirement. This inspection changes
no production lifetime, legacy semantics or numerical behavior.

The authorized [Execution ownership correction](SESSION-SOURCE-TREE-OWNERSHIP.md)
at `e226b76a` captures the source handle on both submit paths and uses the existing
owner/drain with ordered member destruction. Prepared owner dies before Harness;
legacy FixedStudy dies before native source retirement. Failed candidates retire
before returning, successful bindings survive through following ticks, and
Runtime remains alive throughout teardown. Numerical/public operation semantics
and source-pin boundaries are unchanged.

The [retained-to-C3 source trace](RETAINED-C3-HANDOFF.md) (inspection awaiting
review) distinguishes this legacy session from the built bounded prepared-owner
route. `submit` uses v1 binding/FixedStudy and refuses v2; it does not provision a
prepared Harness or accept explicit comparison/resource bindings. The existing
prepared owner already supplies native bootstrap and actual claim publication.
The remaining retained-entry request/lifetime operation is a separate boundary;
it should delegate to that owner rather than duplicate native installation.

Accepted/merged in [#149](https://github.com/Human-Cognome-Project/human-cognome-project/pull/149)
at `867c310`, under [#148](https://github.com/Human-Cognome-Project/human-cognome-project/issues/148),
after A/B/C and [design #147](../../docs/pre-d-hot-workbench-design.md) acceptance.
This is native C++ integration using supplied requests, not an analyst or scheduler.

**GPU validation status (2026-10-19):** #150 is accepted/merged at `755bcefb`,
including focus-local motion, native activity and combined CPU/PostgreSQL
acceptance on both host paths. The CPU-review prerequisite for bounded local
GPU tests is satisfied; actual hardware/pinning evidence remains under #145.
#152 requests a focused type-phase activity simplification. The command examples
exercise the accepted baseline; they are not evidence of executed GPU tests.

`ActiveAssembly::focus()` supplies exact prepared field keys without manager
access. Focus configuration survives logical revision/restart. Preparation
subtracts a nearby double reference before narrowing to f32; numerical reports
carry local positions and `frame_anchor` separately. Owner checks apply to both
full reports and `ActiveSession::demand()`, including private-derived focal data.
The revised shared checks cover translated unit motion, centroid propagation,
failed focal refresh and controlled restart on BulkCopy and CpuDirect. The
original D evidence below records its preceding baseline, not the combined run.

`warm::SharedManager` wraps a dedicated shared-only Stage A store. Its public
source directory delegates only `00`/`02` prefixes. A non-shared scope is refused
before prefix/source resolution; all recipe keys are gated before storage
preparation. Errors contain no supplied codes/payloads. Only this publication
path mints `SharedTicket`s. A ticket identifies an immutable public publication;
if its head changes, acquisition refuses before adding any lease. Existing owned
pins retain A's epoch behavior and cannot be removed by a failed acquisition.
The embedding owner supplies
only public credentials and keeps the generic `Toolbox` API out of request scope.
This does not turn A's generic private-storage capabilities into manager authority.

Public recipe inputs must be explicitly public. Scope checking cannot establish
that a caller secretly derived shared-key geometry from private information.
Active inputs use a separate type/API with no publication method; they never
become a joint `warm::Bundle` or pass back to the manager.

`assembly::ActiveAssembly` retains the pinned shared recipe, B/C projection and
an optional supplied immutable `LocalInput`, outside any Taichi Program. Local
references carry instance scope, owner and version. The owner attests snapshot
coherence; no private DB is opened and random fixture versions do not claim
real-source verification. The bounded fixture supports supplied root-unit local
primitives, explicit context memberships on named live occurrences, placements
and geometry overrides. It neither infers context nor automatically exposes
hidden component fields. Equal addresses in different scopes stay distinct.
Local groups add no live particle unless a `LocalValue` is explicitly supplied.
All local fixture identifiers are synthetic; no production addresses are allocated.
Native preparation deduplicates identical membership requests; parent ordinals
and the shared source membership graph remain intact.

`inputs_available()` reports presence of required inputs. It does not claim
assembly validation or backend readiness. `bind()` creates a joint native input;
`prepare()` checks coherent geometry, active references, exact mass and explicit
units before backend allocation/compilation. The session then stages bulk scalar
arrays and seeds centroids. Only completion of transfer and seeding makes its
execution handle ready. Failed/incomplete refresh invalidates execution, with
no fallback to manager access. A valid equal-count generation can recover it.
Exposure changes/new layouts need a new study, even at equal counts.

`ActiveSession` owns all runtime bindings and fixed studies. Handles carry
session, study and generation UUIDs; old handles/reports fail validation after
refresh or restart. Reports include exact scoped occurrence/source provenance
and the analyst snapshot, go only to their active owner, and retain no SNode
pointers. They are active values, never manager reports. Call `accept()` when
admitting a retained report into a current session; old report copies are not
current execution state. Owner arguments are trusted embedding capabilities,
not an authentication system against malicious native code.

Session destruction synchronizes, destroys studies/kernels/arrays while their
Program lives, then finalizes it. `ActiveAssembly::restart()` reconstructs from
retained logical inputs with a new study UUID. Shared DB leases belong to the
outer client and remain held across teardown. Missing local inputs keep the
joint study incomplete. This is controlled component restart, not arbitrary
checkpoint recovery or isolation from a process-fatal native/GPU fault.

## Native implementation split — 2026-11-15

Contributor implementation under #343, awaiting review. Public source
`7b998501d07c85384c827d4768a7cfc120f38035` builds on #342 at
`9b5c19261998a146b9152904fb948913bd509f5f`, which incorporates main
`a2f192cf` and #345's qualified publication correction. #342's structural source
is accepted for bounded continuation but remains a separate pending integration
dependency; this move does not accept or merge it.

[`active_workbench.cpp`](../src/assembly/active_workbench.cpp) now contains the
logical `ActiveAssembly` implementation, including #342's inherited/replaced/
cleared focus and revision/restart distinction.
[`active_session.cpp`](../src/assembly/active_session.cpp) contains
`ActiveSession::Execution` and all session methods. The `active_workbench` target
builds both files with the same dependencies and flags. The public header,
class layouts, function signatures, handle/report rules and teardown order are
unchanged. The internal validation helper is copied with identical behavior;
`<chrono>` moves with its users.

This is an implementation-file boundary. The public header still includes the
native study interface, and logical geometry validation still uses
`enclosing_radius` in study preparation. No runtime-free logical target, new
Analyst API, prepared admission bridge, scheduler or numerical change follows
from the move. In particular, retained session execution still uses FixedStudy;
#342's structural handoff is not an implicit C3 execution migration.

Local qualification at the public source above, actual x64, Clang/LLVM 15
Release:

- Quick local CI passed: three CTests, 632 independent placement-math samples
  and placement capacity, using the matching CPU-only Taichi build.
- Source comparisons prove the complete moved session block is byte-identical
  to the #342 base, logical implementation is identical apart from the relocated
  include, and the validation helper is identical. Public header, tests, field
  code and substrate are unchanged. This is source identity evidence, not a
  claim of identical linked binaries or performance.
- `active_workbench_test` passed its 165 checks, including the inherited
  structural/focus/private-input controls and the existing native lifecycle,
  owner, stale-handle/report and restart checks. `viewport_snapshot_test` passed.
  The two native CTests completed in 21.02 seconds.
- A fresh GCC 11 standalone configure/build passed all four projection,
  membership, structural recipe and bootstrap-reservation CTests in 1.03 seconds,
  without Taichi/PostgreSQL dependencies.

Evidence directories: `/tmp/hcp-session-quick-7b998501` and
`/tmp/hcp-session-focused-7b998501`. Both checksum manifests verified. Archive
`/tmp/hcp-active-session-7b998501.tar.gz`, SHA256
`84844fc0bbfde352c4c0e1b5279f317c5b7462c62d16296f0123fcf0f3bf1879`,
retains the source/base pins, exact comparison/build/test commands, before/after
source blocks, toolchain/configuration and binary pins, complete test logs and
post-PASS offline-cache warnings. This is contributor-local evidence, not
independently inspected hosted evidence. Final follow-up changes documentation
only. Full local regression, DB, browser, GPU, extra compiler modes, pinning and
performance qualification were not run. Maintainer-reviewed local evidence may
permit bounded continuation; authoritative hosted disposition still governs
final integration.

## Scalar transfer and measurement

The accepted ABI is unchanged: f32 particles `{11,P*}`, groups `{8,G*}`, edge
shares `{1,E*}`; i32 edge indices `{2,E*}` and contacts `{2,K*}`, where `*` means
`max(logical_count,1)`. Row stride follows physical shape, not reserved capacity.
Logical zero-sized determiner reports remain empty. `engine::PackedView` checks
scalar type, positive shape, product/byte overflow, alignment, bounds and a sealed
generation. Views are borrowed only inside synchronous operations. A single
owner must not mutate/resize staging during a call. No async submission or
early-reuse API exists; synchronization precedes return/reuse. These views are
not independent asynchronous leases or a claim that ordinary vectors are pinned.

Default `HostPath::BulkCopy` retains resident Ndarrays on CPU/GPU, with five
bulk payload uploads per successful publication. The bounded `CpuDirect` path
binds the same host vectors as external arrays, allocates no numerical Ndarrays
and makes no payload upload/readback copies. It is refused on CUDA. The seven
field kernels and their static schema/IR are identical; runtime values, scoped
identities, private geometry/context and reports never enter compiler names or
IR constants. Each study construction still invokes compilation/cache lookup;
no zero-compilation-overhead claim is made. Tick now synchronizes so timings and
borrowed-host completion have a defined boundary.

The density experiment fills final packed views directly, with no extra full
repack. Its diagnostic reads all five uploaded spans before seeding and compares
scalar bit patterns, including i32 edges/contact sentinels. Diagnostic readback
is excluded from reported transfer/reporting time and byte counts. Compilation
includes cache lookup; first launch includes lazy materialization. Integration
`assembly_ms` measures binding, layout materialization and preflight; FixedStudy
also performs its existing validation/staging. The density experiment separately
measures packing, allocation, compilation/cache, upload, seeding, first tick,
steady ticks and reporting. Each run reports P/N/G/E/K, payload bytes and process
minor/major page faults. Kernel timing includes synchronization/launch overhead.

The fixture matrix is P/G/E = 16/4096/65536, 4096/32/8192,
4096/4096/65536 uniform, and the same counts skewed onto 16 participants.
All P slots carry mass; degree-zero live slots in the skew case remain live.
Each case has K=0, one full upload and four dt=0 ticks. This isolates layout,
transfer and reduction shape; it does not measure contact/update-frequency
variation, production rollups or production CPU/GPU crossover.

Measured small-fixture centroid/force budgets are absolute `1e-5`/`1e-6`.
Density reductions use centroid absolute `1e-3` and force absolute `0.005` plus
relative `0.001` to allow high-degree f32 accumulation. Mass/identities/ordinals,
counts and initial scalar transfer stay exact. A separate integrated 16-step
nonzero-dt fixture checks finite bounded state and unchanged live mass. No
cross-exposure, backend or restart trajectory equality is asserted.

Unmeasured: host registration/pinning, device bandwidth, async completion,
backend argument-buffer allocator counts, true compiler cache-hit attribution,
and balanced cold/warm performance trials. Copy runs precede direct runs and
may populate caches; their raw timings cannot establish a speedup. Numeric
payload copy counts follow the five bulk calls (zero for direct); runtime/compiler
internal copies and allocations are not counted. These limits and actual GPU
qualification remain in [#145](https://github.com/Human-Cognome-Project/human-cognome-project/issues/145).

## Reproduce

Build the matched native Taichi fork as described in [engine setup](../README.md),
then configure the optional libpq client (PostgreSQL headers/library >=16):

```sh
cmake -S engine -B engine/build -DHCP_WITH_WARM_INTEGRATION=ON
cmake --build engine/build -j 2
ctest --test-dir engine/build --output-on-failure
. engine/build/engine-env.sh
engine/build/active_transfer_experiment
bash engine/scripts/run_warm_active_acceptance.sh engine/build \
  YOUR_OWNED_CONTAINER YOUR_RETAINED_CORE_DB YOUR_RETAINED_LINGUISTICS_DB
```

The container helper packages the built native executable, matching Linux
loader/libraries and runtime bitcode. It creates only a new warm fixture DB,
retains it/evidence, and compares complete before/after cold data-only hashes
(excluding only pg_dump restriction nonces), including on failure. No retained
store is reset, dropped or truncated. The client uses fresh connections, owned
pins and a coherent paired epoch/policy rotation. The hosted CPU job restores
verified paired exports only into new cold fixtures and runs the same client.

After #91's required math/CPU validation, for Patrick's GPU run build against
a CUDA-enabled matched fork and use the
existing connection configuration to supply `HCP_WARM_TEST_CONNINFO` naming a
**new empty warm DB with schema.sql installed**, and the two retained read-only
source conninfos `HCP_CORE_TEST_CONNINFO`/`HCP_LING_TEST_CONNINFO`:

```sh
. engine/build/engine-env.sh
engine/build/warm_active_integration --cuda
engine/build/active_workbench_test --cuda
engine/build/active_transfer_experiment --cuda
```

The GPU commands run the same fixtures with resident arrays, including restart;
they do not enable direct external host binding or explicit pinning. GPU work
is unexecuted in this CPU-only cloud environment. See the adjacent
[acceptance record](../tests/active_workbench/acceptance.json) for executed evidence.
