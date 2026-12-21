# SNode realignment plan

**Human Cognome Project · NAPIER · 21 December 2026**

**Phase 2 is authorized.** Extend the native C++ comparison to [relationships across branches](#2-resolve-the-relationships-the-path-cannot-supply). Keep the direct path in tests and preserve the production calculation. Return the PR and evidence on [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) for review before Phase 3.

**Phase 1 result.** [#588](https://github.com/Human-Cognome-Project/human-cognome-project/pull/588#issuecomment-7917707676) established successive Warm v3 ticks for a bounded shape. [#590 at `5e868598`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/590#issuecomment-7918851043) corrected the [disappearing carry case](https://github.com/Human-Cognome-Project/human-cognome-project/issues/589#issuecomment-7918856221) in prepared activity and the direct test. A held child that consumed nonzero carry on an advancing tick stays eligible for a fresh evaluation. It passes zero motion to descendants. The [one- and two-worker CPU results](https://github.com/Human-Cognome-Project/human-cognome-project/issues/589#issuecomment-7918106851) support provisional continuation. Final integration depends on the hosted checks.

[Investigation](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7916481916) · [Object contract](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#opening-an-objects-address-space) · [Original design](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ef13323f734ae7b8499da30abb7fe44fcd2508f/docs/napier-system-discussion.md#L155-L172)

## Decision

**Make the composed SNode tree the executable object definition.** A compatible definition supplies one typed layout, its ordered constituents and the code that traverses them. Each occurrence has its own coordinates and mutable values. A kernel starting at an occurrence should reach its constituents, carry its movement and calculate its local centre directly there.

The Phase 1 baseline is **two successive Warm v3 ticks**. The second consumes the first tick’s published fields, member changes and wake decisions. Run the reference and candidate separately against identical inputs. The candidate must work with the reference projection and frame tables absent. Today the [session layout](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/assembly/active_session.cpp#L89-L106) describes study spaces. The [admission pass](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/assembly/structural_admission_plan.cpp#L276-L306) separately reconstructs each moving parent. Direct execution moves the ordered constituents and their values into the layout itself.

Use the same construction rules for arbitrary objects. Letters, bytes and the numbered entries below are test data. The change preserves the present numerical model and the Analyst’s controls.

## Where each responsibility belongs

| Responsibility | Representation and lifetime |
| --- | --- |
| Shared definition | Warm supplies the exact revision, ordered child pins, integer shares, roles, declared scales and membership rules. Construct the typed SNode layout from those values. Reuse compatible layouts and kernels across occurrences. A layout descriptor alone cannot recover the pin or its meaning. |
| Live occurrence | The active owner binds a guarded occurrence to native coordinates. Cells hold the accepted pose or retained local offset with validity, exposure, pending work, candidate values and local member history. Presence, exposure, participation and wake state are independent. A valid zero offset survives a fold. |
| Relationships across branches | Give each active shared field one native coordinate across the study. Keep its centre, mass and work state there. Generate fixed references where possible. For changing relationships, bind only the applicable ordered sources and receiver roles. A field can live in the study tree even when its participants belong to different subtrees. |
| Control outside the calculation | The Analyst selects exposure and interventions. The session and harness validate ownership, revisions, capacity and reuse, coordinate execution, then publish or refuse a complete result. HCP specifies the calculation in native C++. Taichi supplies storage, addressing, traversal and execution. |

For every proposed extra table, copy or pass, record the operation that needs it, what fails without it, its owner, lifetime, invalidation rule and measured cost. Distinguish a correctness requirement, a fork constraint, a measured speedup and a temporary adapter. Give each adapter a named consumer and a removal condition.

## Reference and first assignment

Use [main at `3ef13323`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3ef13323f734ae7b8499da30abb7fe44fcd2508f) for integrated organizer self and shared fields. At planning time [#584](https://github.com/Human-Cognome-Project/human-cognome-project/pull/584) at `26324d3c` adds declared neighbours and [#586](https://github.com/Human-Cognome-Project/human-cognome-project/pull/586) at [`b689eb9f`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/b689eb9f7526761b42d061f950d49244d478551f) adds live fold geometry on that stack. Both were open when the plan was written. Start Phase 1 from current `main` and run both paths from the same inputs. Use `b689eb9f` as the reference for the combined neighbour and live geometry behaviour in the later phases. Recheck the exact base before implementation and identify any difference from these references. [#585](https://github.com/Human-Cognome-Project/human-cognome-project/pull/585) corrects a command in documentation.

The contributor’s isolated one- and two-worker CPU check exercised native indexing, ordered carry, cancellation and a two-source gather with supplied corrections. The full calculation, edits, transactional publication, scale and CUDA remain to be demonstrated on the direct path.

### First change for the coding agent

Build a bounded native C++ comparison using the [#350 traversal](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/tests/native_instance_inspection_test.cpp#L90-L112) and the existing numerical helpers. Start both runs at the same validated [Warm bundle](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/kernels/database/warm/values.cpp#L201-L246), exposure and initial pose. Split the two runs before the [current projection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/assembly/letter_projection.cpp#L391-L440). Keep the experiment within the test boundary. Run each implementation with its own execution lifetime. Neither supplies the other’s calculated values.

1. Instantiate entries 7 and 9 from one pinned definition. Each contains a parent P, connector C and two ordered parts A and B under C. Give the entries distinct poses. Let B in 7 expose F while 9 contributes its eligible folded share. Exercise both entries moving as well as one sleeping. Derive the paths and references from the recipe. Change the ordinals or use a second compatible recipe to catch hardwired routing.
2. Reproduce the first three movement cases below. Then replace the supplied corrections with real ordered targets, one self contribution per organizer and one shared-field calculation. Compare the starting inputs, evaluations, displacement, published coordinates, member change, next field and next wakes across successive ticks.
3. Return a focused test change, exact source and backend, replay commands, the first differing operand if any, and an inventory of every retained structure. Identify which existing reads and allocations the candidate bypassed. Keep the production route unchanged during this comparison.

| Movement check | Expected result |
| --- | --- |
| Start P = 10, C = 12, B = 15. P moves +4 and exposed C contributes −1 locally. | C reaches 15. B receives +3 once and reaches 18. With a folded unit at 30 the equal-share F centre is 24. |
| Same start with C hidden at the same scale | C retains +2. B receives +4 and reaches 19. F reaches 24.5. |
| Same start with C exposed and its local correction −4 | C holds at 12. A sleeping B with no independent work stays at 15 without evaluation. F is 22.5. |
| Continue the hidden case by folding B, moving P from 14 to 16 and reopening | B retains +3 relative to C. Restore B at 16 + 2 + 3 = 21. Reopening C at 18 leaves B in place. F becomes dormant on the last close and returns at 25.5 on reopening. Test this edit in stage 3. |

The numbers isolate the traversal rule. The production comparison derives its own corrections from the actual fields.

## Migration sequence

### 1. Establish direct execution

Complete the first assignment. Start one outer traversal for each compatible layout, with one invocation per selected top-level entry. An awake descendant selects its entry even when the enclosing cell sleeps. Generate ordered work within that occurrence. The [fork distributes work](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/taichi/taichi/runtime/llvm/runtime_module/runtime.cpp#L1616-L1657) without guaranteeing parent completion and [rejects nested struct-for](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/taichi/taichi/transforms/offload.cpp#L709-L719). Use explicit dependent statements and serialized ordinal loops for the first comparison.

- **Descend.** Read the last completed field and neighbour values. Finish a parent’s target before its members. Pass the difference between its rounded candidate and accepted position once. Hidden connectors pass the incoming movement through. A nonzero carry reaches a sleeping exposed child in this tick. Cancellation stops carry while independently pending descendants still run.
- **Reduce.** A local organizer can reduce its direct members on return. Its next full-mass self term uses the change of their local barycentre. Its members still read the appropriate absolute member point. Finish all contributing occurrences before reducing a dirty shared field in stable source order. Read candidate positions for evaluated sources and accepted positions for sleepers.
- **Publish.** Keep the [current publication guarantees](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/field/tick_execution.cpp#L1216-L1304) throughout. Validate candidates before making a result visible. Finalize body work before scattering new field wakes. Publish the completed tick last.

**Exit evidence.** Compare one and two CPU workers, selective and all-loaded execution, cancellation, self expiry and a zero-duration tick. A zero-duration tick leaves the pending self change intact. Preserve FP32 operation order, rounding, exact integer counts before conversion and declared transforms. Compare logical paths, field roles and values independently of allocation order. For fixed inputs, backend and precision, record the first differing FP32 bit and the operations that produced it. Check any conflict with the model against a worked example before treating the reference as correct. Check handle continuity within each run.

### 2. Resolve the relationships the path cannot supply

**Starting point.** Use a new branch from [`5e868598`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/5e868598d9ec407241ea0bed28175b2d3674140b) on #590 while the stack is open, or current `main` once it includes the correction. Name the base in the PR. Keep the [existing comparison](https://github.com/Human-Cognome-Project/human-cognome-project/tree/5e868598d9ec407241ea0bed28175b2d3674140b/engine/tests/snode_comparison) and its hold, retry, carry and sleep checks. Run the prepared and direct paths independently from the same validated Warm v3 input, exposure and pose. Split before projection.

**First change.** Replace the [two-entry assumptions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5e868598d9ec407241ea0bed28175b2d3674140b/engine/tests/snode_comparison/direct.cpp#L24-L110) with participation derived from the pinned construction and exposed paths. Start with one shared field F across unlike branches. Keep local organizers on their occurrences. Give F one native coordinate in the study tree. Generate fixed references from the definition and show which ordered source or receiver bindings still depend on the selection. Check the [exposure sequence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/docs/COMPOSED-BOUNDARY-READBACK.md#shared-field-control) using validated selections. Rebuilding a selection is sufficient to test its participation here. Live edit transactions and retained geometry belong to Phase 3.

**Then cover the other roles.** Use the [field contract](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#study-space-assembly-at-field-intersections) and the fixed contact control in [#584 at `26324d3c`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/26324d3c0c0388222ec004747df1008d6c2f1dbc). Record the exact prepared reference for each comparison. If the contact code is still on a separate branch, run that control there and identify any difference in activity from #590. Keep the correction in the candidate. Leave integration to the maintainer.

Derive active field participation at admission and on exposure changes. Primary use anywhere opens the field. Each eligible parcel contributes through its finest exposed cover exactly once. Preserve repeated ordinals and unlisted shares. Definitions and ordinal roles retain their declared levels. Closing the final primary use removes the calculation, divisor terms and wakes. A local edit can therefore affect other entries. During a tick visit the selected branches, their active responses and each dirty field’s actual contributors, including sleepers. Count visits to dormant branches and avoid scanning the potential membership catalogue. Add a reverse lookup for edits only if measurements justify it.

Exercise unlike branches, repeated definitions, contextual receivers and physical neighbours. Preserve the distinction between shared point targets and declared pair targets. Keep physical endpoints on the same completed input pose. Count one full self term, each whole target and each participating partial level once in the mixed divisor.

**Exit evidence.** The [shared-field fixture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/docs/COMPOSED-BOUNDARY-READBACK.md#shared-field-control) gives mass 10, moment 50 and X = 5 with 3, 6 or 10 sources. An omitted child path still contributes. Check first use, last close and reopen with a second eligible field dormant throughout. Verify the exact `16s` total with `s = 9007199254740993` before FP32 conversion. The [neighbour fixture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/docs/COMPOSED-BOUNDARY-READBACK.md#declared-contacts-in-moving-frames) gives first-tick divisors 24, 42 and 14 for A, B and byte 1. A dirty physical link wakes both ends even when its centre holds.

**Return for review.** Run selective and all-loaded execution with one and two CPU workers. Compare exact sources, receiver roles, ordered weights, targets, publications and next wakes within each mode. Require numerical agreement across modes. Report the first difference, if any. Separate admission and selection work from tick visits, including dormant visits. For each structure outside the tree, give the operation that fails without it, owner, lifetime, invalidation and cost. Identify test readback separately. Keep occupancy and the production switch outside this comparison.

### 3. Change exposure, refuse edits and reuse storage

Stage only affected connector chains, participation changes and claims. Preserve surviving positions in common study units. Reconstruct hidden origins on demand. Keep saved offsets alive when [work bits](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/field/native_set.h#L9-L47) clear. Deactivating a pointer can recycle its storage. Preserve the logical path and declared scale through packed levels. Honour the existing cross-level exposure checks.

Exercise add, remove, fold, reopen after parent motion, unrelated dormant siblings, growth, refused tick, refused edit and retry. Retire and reuse a coordinate with identical values. Reject the old handle before accessing the new occupant. Reset history on cohort replacement and respect the existing V5 pose-restore rules. Checkpoint persistence of new dormant geometry remains a separate decision.

**Exit evidence.** Replay the case from [#553](https://github.com/Human-Cognome-Project/human-cognome-project/issues/553) and [#586](https://github.com/Human-Cognome-Project/human-cognome-project/pull/586) with the survivor fixed, returning child at X = 0.492156506 and centre at X = 0.545961559. A precommit refusal preserves committed poses, fields, pending work, history, claims, generation, tick and last output. A retry matches the clean run. If the backend fails after commitment begins, leave the owner unavailable and expose no partial state. Preserve the [owner and lifetime controls](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/docs/PRIVATE-INSTANCE-BINDING.md#acceptance-required-before-changing-representation).

### 4. Measure the complete replacement

Compare the same inputs on the reference and candidate. Exercise CPU direct and bulk transfer, then repeat supported cases on actual CUDA hardware. Record the device used. Report compilation, admission, edit cost and steady ticks separately. Record host and device allocations, peaks during changes, native list and pool backing, bytes transferred, launches, synchronization, evaluated cells, active responses and dirty sources. Separate shared layout costs, mutable state per occurrence and costs per active relation. Report steady tick time over repeated runs, including a mostly sleeping study and a fully active one.

| Workload | Decision it informs |
| --- | --- |
| [2,263 slots and two independently selectable links](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/tests/retained_centroid_targets_test.cpp#L363-L405) | The current frame payload is 96 bytes. The proposed general index would consume 81,468 bytes. Treat the [earlier index](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7915657280) as a cost comparison. Preserve sparse choices where the API permits independent transport. Ordinary rooted movement needs zero separate frame rows. |
| Many copies of one shape, then a mixture of shapes | Check layout reuse, independence and compilation growth. Vary exposure and the proportion asleep. |
| One wide active entry and a deeper packed path | Measure the cost of serial work inside an entry. Test ordered branch launches or branch masks if the trace shows a bottleneck. Preserve logical 64-bit addresses and declared levels across the fork’s finite index dimensions. |
| Acquired Warm v3 study with live edits, observation, save and restore | Demonstrate the same path on real definitions. Report the exact publication available and keep historical measurements separate. |

The frame comparison counts only those rows. Include new descriptor, candidate, control and field storage in the overall result. Judge the change by correct behaviour, representation removed and measured resource use. A study’s visual settling time is outside this decision.

### 5. Switch the ordinary path and retire superseded machinery

Switch one reviewed scope at a time. Run comparisons in tests. Switch after the direct route reproduces the relevant controls, handles edits and recovery, and has a measured resource budget for that workload. Each live study has one execution authority. Preserve the reference revision for rollback and replay. On a discrepancy, isolate the first divergent operation and retain the working route for that scope.

| Candidate for removal | Evidence required |
| --- | --- |
| Eager v3 occurrence projection, copied path text and full reprojection | Admission, edits, observations and restart can resolve identity from the pinned construction. Materialize legacy views only for callers that still need them. |
| [Frame remap and upload](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/field/live_hierarchy_refresh.inc#L1353-L1373), [binary lookup](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/field/live_hierarchy.cpp#L1192-L1215) and [depth launches](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/src/field/tick_execution.cpp#L1036-L1047) | Direct movement and wake cases pass without any of those inputs. Preserve independent transport controls for their remaining consumers. |
| Host dormant-offset map and record translations | Retained geometry survives folds, edits and reuse. Every remaining handle, observation and release consumer has a validated replacement. |
| Full field copies and capacity-wide checks | Every writer validates its candidate. Unchanged rows remain valid. Touched values, histories, activity and outputs commit or discard together. Keep full staging until the refusal tests establish this. |

Update the [owning continuation plan](https://github.com/Human-Cognome-Project/human-cognome-project/blob/main/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) and [current-state page](https://github.com/Human-Cognome-Project/human-cognome-project/blob/main/docs/onboarding/CURRENT-STATE.md) as each scope changes. Remove obsolete production paths and their reservations in reviewable commits. Keep the regression inputs and independent expected results. Preserve the existing supported recipe versions, observation interfaces and read-only viewer behaviour.

## Subsequent work

Keep [first-come, first-filled occupancy](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7913664941) separate from the equivalence comparison. It changes the result after averaging. When introduced, reserve stationary spans first, including sleepers, then resolve competing claims. A descendant must inherit the parent’s final fitted displacement. Recheck ordering across branches at that point. Native traversal order alone cannot settle competing claims.

Carry the reviewed owner-scoped addressing and [seed rules](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/docs/REUSABLE-STARTING-GEOMETRY.md#implementation-sequence) forward independently. An occurrence’s retained placement takes precedence, followed by a matching definition seed, then ordinary initialization for missing positions. Preserve known interiors through unseeded connectors. Continue the [Cold definition review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/568) and sample construction from the reconciled runtime.

## Reproduction notes for the first comparison

Use a configured Release build with the matching Taichi fork and `HCP_WITH_VIEWPORT=ON`. Set `BUILD` to the engine build directory. This selector matches nine existing reference controls at `3ef13323` and thirteen at `b689eb9f`. The four additional controls cover linked expiry, neighbours, geometry and siblings. Record the actual selection at the tested revision. Register and run the new comparison as a separate CTest and identify which tests exercised the direct path.

```bash
ctest --test-dir "$BUILD" --output-on-failure --no-tests=error \
  -R '^(native_instance_inspection_[12]|retained_(centroid_targets|linked_expiration)_cpu|viewport_composed_(organizers|boundaries|member_self|shared_fields|neighbours|siblings|geometry|capacity_retry|restart_cover))$'
```

[Engine test registration](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/CMakeLists.txt) · [Composed test registration](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/tools/viewport/native/CMakeLists.txt) · [Warm acquisition and replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b689eb9f7526761b42d061f950d49244d478551f/engine/scripts/check_composed_admission.sh)

Record the source revision, actual backend, worker count, fixture, build options and command. Use the same ordered inputs in both runs. For each mismatch report the first differing occurrence or field, tick, operand, expected result and observed result. Separate measured values from estimates and list anything left untested.
