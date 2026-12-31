# Core continuation plan

## Current assignment for the coding agent

### Canonical SNode integration

**[Coding agent · Show a live change in the running PoC](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) · 31 December 2026.** Start from [#660 at `911faea9`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c) on `codex/folded-placement-windows`. Use the #658 catalogue with a fresh 2× Warm revision on the ordinary native SNode operator. After the arrangement has developed, what changes when the analyst exposes five endpoints alongside their symbols and folds them back in?

**[Backend choice](onboarding/VALIDATION.md#choosing-a-backend-for-poc-tests).** The coding agent may choose whichever Taichi IR is more efficient for the test, CPU or CUDA. One backend is sufficient for this comparison. Record the backend that actually ran. Apply the same criteria for relationships, contributions and full spans on either backend.

**An object is a summary for a working scope.** The cache manager assembles raw data into one point when that point can represent the element for the current calculation. The composition stays exact. Every constituent, its place in the construction and its field contributions remain available through the definition. A single point can participate in many fields.

**[Primary scale and focus](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#composition-scale-and-the-construct-origin) · 31 December 2026.** Within the active frame, each step between exposed object levels doubles the linear scale once. Three successive simple levels have units 1, 2, 4. A complex object also takes one step in its parent frame. The cache manager composes its self-contained subspace and the parent treats it as one Markov marble. Opening that object directly shifts focus into its local frame. Count its object levels there. Internal depth adds no steps to the parent.

**What the current operator exposes.** The catalogue has two simple working levels in one frame. The [builder](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L147-L152) declares an endpoint and a linguistic symbol separated by one primary step. The [edit](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L86-L98) retains the symbol and adds the selected endpoint. The [operator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/viewport/native/composed_study.cpp#L206-L222) changes exposure on the same owner. [#658](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as-class-trace.txt#L28-L39) went from 3,165 to 3,170 bodies. The [#660 runs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/folded-windows.cpp#L43-L54) kept the symbols folded. Neither exercise demonstrates a switch to a complex object’s local frame. AS, language and other exposed fields still resolve. A field or an intervening Cold definition adds no spatial step of its own.

**Use 1 → 2 for the live comparison.** Keep the [1 → 64 trial](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint-study.json#L5-L7) and its saves intact. The [Warm validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/kernels/database/warm/values.cpp#L374-L392) accepts explicit positive units for a primary step. It does not enforce the 2× rule. Build a distinct isolated Warm revision from the same #658 catalogue with a unit floor and one doubling for its one primary step. Derive scale from the object levels exposed in the frame, independent of token IDs and field counts. Hold the data, field rules, physical span derivation and claim priority fixed. Create a fresh V5 for this revision and use it for both runs.

**Trace English `7` across that step.** Show which exact inputs the folded point represents. Follow the same share from the symbol to its exposed endpoint and back without losing or duplicating it. Report [initial placement](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/assembly/composed_snode.cpp#L284-L295), the coordinate units, one nonzero separation and the displacement used by the [native calculation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/field/composed_kernels.cpp#L449-L513). Use another exposed pair if needed. Show how the two levels relate in common units. Check full spans independently. The [builder](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L175-L187) divides the radius by node units and the [owner](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/assembly/composed_snode.cpp#L119-L128) multiplies it back. A radius or a profile label alone cannot prove the spatial conversion. If the ratio affects only the starting spread or stored units, show the first missing conversion with a small reproducible example. Leave the solver and complex-object focus machinery alone.

[Review of #660](language-component-unicode-plan.md#folded-study-review-for-660) · [Effect of adding Number earlier or later](language-component-unicode-plan.md#when-the-number-relationship-is-introduced) · [Contributor’s evidence](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8241816222) · [Previous assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/559342371bba58018c5d7d45dee48ec5d8918e88/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent)

**Why this is next.** The folded study showed similar group scales from two starts and a lasting effect of claim priority. Once space was occupied, a changed request could leave very little visible movement. Test a supported change on the running study. Apply the [standing review rule](onboarding/RELEASE.md#judging-relative-positions-over-time) and keep first-come, first-filled placement.

1. **Make a runnable example.** Give one command for the isolated #658 catalogue at 2×, with its prerequisites. Use the ordinary operator and record the actual owner, backend and Warm selection and revision. The [#660 fixture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/folded-windows.cpp#L70-L86) called the owner directly and checked CPU. Either IR remains available for this task.
2. **Start both runs from one saved study.** Advance the ordinary folded study for hundreds or thousands of ticks, for example 1,000. Save [V5 with its matching Warm reference](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/viewport/native/composed_study.cpp#L233-L252). Resume that same point in two fresh processes. Check the starting positions, exposure and relationships by occurrence. Keep one run folded as the control. Use the same priority and tick intervals. No swapping V5 between revisions.
3. **Use the existing live controls.** In the other run replay the [#658 catalogue sequence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/symbol-studies.json#L26-L37) with the ordinary [expand and refold commands](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/viewport/native/composed_study.cpp#L205-L232). Expose the endpoints of English and French `A`, English and French `7` and Persian `۷` alongside their symbols using the declared paths. Use the [existing order and intermediate steps](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L80-L115) so the original row checks can be reused. Leave them open for hundreds of ticks, then refold and continue. Match elapsed ticks in the control. Use sparse observations for the longer intervals.
4. **Show what changed.** At each edit check surviving positions and claims, source paths, represented shares and full spans. Track the AS, language, decimal and Number relationships by ID. In the [#658 example](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/SHARED-AS.md#scalar-class-correction-after-657) the three digit shares move to the exposed endpoints. The organizers retain contextual reads. Number still has 235 sources of total weight 540, with 238 reads while the three sevens are open. Derive those values from the declarations. Check the folded relationships on return. Keep every exposed field active.
5. **Compare with continued folded operation.** Distinguish the placement of newly exposed bodies from the response of surviving bodies. Compare the first response after the edit and relative positions over later intervals. Show a few examples and the spread of changes in units of each object’s own span. Identify direct effects, downstream effects and remaining uncertainty. Report requested positions only where supported by the actual reads, including local and contextual contributions. The [folded checker](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/check-folded-fit.cpp#L88-L119) assumes source reads only. No minimum movement, exact return pose or time to settle is required.
6. **Return one PR and evidence on [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation).** Include the command, source pins, compact observations and any specific reproducible constraint failure. Show what a viewer could learn from the placement and what needs the contributions displayed alongside it. Check that Warm stayed unchanged and all leases closed. Leave any presentation or mechanics decision for review.

**PoC decision.** Show how the same calculation combines different axes. Report what the data contributes, what each occurrence requests and where its span fits. Equivalent arrangements can differ in position, orientation, motion and timing. The visual treatment remains open.

**The AS token ID defines the field.** A neutral endpoint enters linguistic space through its use. English and French A share that specific role and retain separate presentations. A broad Letter category also includes B. Subsuming the role into a linguistic symbol carries its field and contribution forward without another body. A constituent contributes its full mass once to its selected role, which can be a partial share of a larger object.

**Keep the declaration authoritative.** The levels and object boundaries come from the study. The pinned construction may contain several intermediate definitions at a single working level. Follow every constituent down to the next defined object. Share the structure across occurrences. Exposure controls what participates.

**Warm is reference only. Hot owns all live study data.** Object composition determines the potential fields. Resolve every exposed field, including local fields and folded contributions. Inspection filters the display. Analyst suppression stays separate. Timing differences are immaterial when relationships and full-span clearance remain coherent.

Keep this a comparison on isolated copies. Use the existing native owner. No solver, priority policy, Cold data, schema, V5, UI, packaging or retained-store changes. Keep private captures and connection details local. No merge, rollout or Phase 5.

**Review handoff.** Whenever a review leaves work open, record the next coding-agent task on the owning issue and update this section, the owning plan and [current state](onboarding/CURRENT-STATE.md#current-state) in the same review. Give the starting revision, the result to verify and the point to return for review. If a decision is pending, prepare the comparison that will inform it and leave the decision open.

<details>
<summary>Earlier assignments and comparison results</summary>

## Earlier assignments

### Live exposure, storage and restart

[#615](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7994971870) combined live exposure and restart with the reusable traversal. [#616](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8004821939), [#617](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8005753905) and [#618](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8006464901) examined host work, storage, publication and local edits. [#619](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8007301463) and [#620](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8008258840) addressed contribution weights and placement near capacity. [#621](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8010838286) corrected the movement counts for wide responses and demonstrated reconfiguration. [#622](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8042211753) restored a preassembled shared field. [#623](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8042965776) assembled the public roster at save and restored both the pair and the survivor. These are historical experiments. The [current cache decision](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8124259311) keeps all live membership in Hot.

The [runnable study assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8043168660) returned in [#624](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8043662376). The operator can choose occurrences, change exposure, checkpoint and resume. The comparison also exercised serial publisher recovery and isolated two optional forms of private state. Neither is required for ordinary V5 pose restore.

The [full-span assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8044727514) returned in [#625](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8045264187). The fitted comparison preserved the first claim in either admission order and kept the original calculation available as a control. The original runs all settled stationary claims in one pass. Review exposed a failure when fitting the parent changes a child’s claim.

The [follow-up](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8045895033) returned in [`55c61bf8`](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8046177268). A change of stationary status ends the provisional pass before another search. Both first-tick controls settled in two passes without self-hits. The [reconciliation through #625](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067018991) separates the hosted results from the local CPU and CUDA evidence.

The [alternating claims check](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067018991) returned in [#626](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067315223). Two attempted ticks refused with the same committed state. The native study recovered after folding 7 and also advanced with a nearby starting position. The contributor left the proposed change to priority for a separate comparison.

The [one-tick assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067568439) returned in [#627](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067889294). With all six bodies exposed, the child stayed at X = 1 and passed zero movement down. It moved freely on the next tick. The contributor reports 20 native configurations, including CUDA. A separate C++ replay matched the [two recorded ticks](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c0a2043cb31fd1e25e8d4e1017ba173352c1188e/engine/tests/snode_comparison/span-claims.txt#L267-L302) and found another cycle when a second stationary body blocked the parent’s retreat.

The [second-blocker assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8068292852) returned in [#628](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8068769712). In the [two cycling cases](https://github.com/Human-Cognome-Project/human-cognome-project/blob/4dcb1f5b9c55d6b3715ddda852b0a19d747c8453/engine/tests/snode_comparison/BLOCKER.md#boundary-and-adjacent-centres), replacing the child’s reservation and rechecking the parent let the third pass commit. The parent’s first fit survived all 40 reported native replacements. The successful replays each checked one earlier mover.

The [changed-fit assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8068876532) returned in [#629](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8069809171). Both attempts at X = 0.5 refused in all three orders. The next published position allowed all three orders to advance under replacement. With 9 first, replay changed 9’s fit while its blocker stayed the same. The [ordered checks](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ca20e6c108fc695a058fc073a41eed5305e8594c/engine/tests/snode_comparison/replay-claims.txt#L168-L204) stopped before replaying 7.

The [centre comparison](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8070024159) returned in [#630](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8070729196). The original upper 9-first case flagged ticks 5, 6 and 9. The strict observer stopped after tick 5. With discrepancies logged separately, the [native study](https://github.com/Human-Cognome-Project/human-cognome-project/blob/066ec02ec928891e9fa3e815d22b16d2ddc08557/engine/tests/snode_comparison/CENTRES.md#attempts-and-completed-ticks) found no loss of coherence through tick 38. The added field removed the initial cancellation. Leave the calculation at FP32 for this scope.

The [quiet-roster assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8071011770) returned in [#631](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8071747465). All 20 native configurations completed both restarts. In the [two separate starts](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3b5cbbbefd00717d98d800ed152b1f279a137109/engine/tests/snode_comparison/QUIET.md#from-quiet-to-the-first-two-advances), 7/0/1 received its parent’s fitted shift once per advance after 17 joined. When 5 joined instead, 7/0/1 received a direct notice with zero carry. The manager assembled both additions, then the surviving roster after 5 left. All 40 restored observations preserved the active frame by occurrence. Entry 11 still used 5’s traversal. Neither admission was obstructed.

The [last-user and blocked-admission assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8072133538) returned in [#632](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8072370810). The original edits committed before the optional audit stopped. The [new checks](https://github.com/Human-Cognome-Project/human-cognome-project/blob/de7f1e303533aec1e196a5bdd2eaad527b1189cd/engine/tests/snode_comparison/quiet_roster.inc#L28-L99) allow a cached traversal with zero users and compare the published position with the accepted fit. Entry 23 reused 17’s traversal without recompilation. In a separate run 16 kept its fitted position across a restart that exchanged its slot with 17’s. All 20 reported configurations completed both branches.

The [whole-group assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8072702309) returned in [#633](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8073061238). In separate runs, 19 and 5 each joined folded, shared a traversal with 7 and 9, disclosed two parts and restarted. The operator [removed the new group directly or folded it first](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8ff069090489f294a3891bf5775d05821eb051c3/engine/tests/snode_comparison/QUIET-GROUPS.md#two-routes-to-the-survivor-checkpoint). A fold retains valid local offsets. Removal releases the entire group. The replacement received fresh ownership. The [26 December reconciliation](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094210394) covers 40 open SNode code PRs through #633, with 84 successful hosted workflows and 808 passing jobs.

The [two-group assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094210394) returned in [#634](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094444031). Entry 5 joined folded from the open group 19. It kept its own visible parts and contributions through lane reordering, removal of 19 and a fresh restart. The [two selections](https://github.com/Human-Cognome-Project/human-cognome-project/blob/73610306ad660505ec56623293ef1b48c3b2fd88/engine/tests/snode_comparison/QUIET-TWO.md#same-initial-positions-different-relationships) produced different response counts at the same active body count. The contributor reports 120 pre-input comparisons and 80 on-demand saves across 20 configurations. Both groups used the same root definition.

The [second-definition assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094612747) returned in [#635](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8094955593). The comparison catalogue explicitly advertised the three-row tree at 7/0 as a separate root. Entry 21 compiled a fourth traversal. Entry 23 reused it in the slot released by 5. After 21 left, 23 retained its own exposure and shares through a fresh restart. The [native runs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9d82a5f7b7bcd7bc2421c2580a3bb03c3621dfc4/engine/tests/snode_comparison/QUIET-BRANCH.md#claims-contributions-and-restart) covered both starting exposures across 20 configurations, including 160 matching first observations and 120 saves.

The [six-entry assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095110554) returned in [#636](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095415028). A full cache now refuses an over-budget interactive edit while preserving the study. Saving alone leaves idle code in place. Restoring the survivors compiles just their live roots. Five slots supported 17 and 23 together. After 17 left, 27 reused the traversal with a fresh claim. The [native comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8a36be694aa0eee044b5d6005934d0f2e98e24ac/engine/tests/snode_comparison/QUIET-BUDGET.md#evidence-and-decision) reported 340 matching first observations, 180 preserved refusals and 180 saves across 20 configurations. The [#635 recount](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8a36be694aa0eee044b5d6005934d0f2e98e24ac/engine/tests/snode_comparison/QUIET-BUDGET.md#correction-to-the-635-tick-subtotal) confirmed 11,920 tick pairs and 30,320 overall.

The [startup and restart assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095570804) returned in [#637](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8095937032). An undersized fixed start reports the required and available traversal slots before runtime setup. The opt-in comparison derives capacity from the trusted sources. A restart ticket alone cannot authorize a missing root. Both admission orders and direct five-root restores passed. The [native comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6766f31b998fa78739b1ae204f1d1e0070ae8dc2/engine/tests/snode_comparison/QUIET-AUTO.md#evidence-and-decision) reported 400 matching first observations and 160 publications across 20 configurations. Recomputed centres varied within the field constraints.

The [larger-roster assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8096169538) returned in [#638](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8096586473). Adding copies reused the five traversals. Opening six copies increased row use from 246 to 420 with 12 entries. The [native comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/fe08a279b74a02a374db9dc2e8f500864a76894f/engine/tests/snode_comparison/QUIET-ROWS.md#evidence-and-decision) reported 40 recoverable row refusals, 200 matching first observations and 120 live-roster publications across 20 configurations. Opening 39 needed 520 rows and adding 41 needed 541. Dropping 25 allowed each retry. A 520-row save survived a short start and reopened at sufficient capacity. The existing layout adds eight rows per lane while each extra folded copy uses 21 and an opened one uses 50.

The [independent row and field assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8097226370) returned in [#639](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8097686223). The same edit needed 34 fields with 32 available at both row budgets. The study now refuses that request without changing the committed state. Releasing two fields allowed the retry and fresh restart. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8120769856) reconciled 96 hosted workflows and 928 jobs on 46 open code heads through #639. The remaining issue is how the live layout represents per-object parent centres and shared fields.

The [field discovery assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8120769856) returned in [#640](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8121330380). The rebuilt Warm v3 catalogue preserved 3,103 definition pins and 7,977 paths. The retained operator restored all 2,136 positions and four disclosure paths at the expanded exposure. Across 12 frames the [detached check](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1f376639759baacde6deb79c5b0adfdf7824ad89/engine/tests/snode_comparison/catalogue-trace.txt#L1-L30) agreed on 26,162 field observations. The [live comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1f376639759baacde6deb79c5b0adfdf7824ad89/engine/tests/snode_comparison/CATALOGUE.md#live-failure-and-required-change) still assumes two source tickets, Core alone, one space node and fixed storage. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8121595833) moves the comparison to the complete retained input.

The [retained admission assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8121595833) returned in [#641](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8122194202). The experimental live CPU owner opened 2,133 folded entries, disclosed both bytes of one letter and restored the resulting 2,136 bodies in a fresh process without overlap. The [old point save](https://github.com/Human-Cognome-Project/human-cognome-project/blob/306c0f39ef8087a87a7ad94e7c844d8f84482a0a/engine/tests/snode_comparison/LIVE-CATALOGUE.md#L12-L19) remains reference evidence. The [save refusal after removal](https://github.com/Human-Cognome-Project/human-cognome-project/blob/306c0f39ef8087a87a7ad94e7c844d8f84482a0a/engine/tests/snode_comparison/retained-trace.txt#L119-L127) exposed a checkpoint assumption that the live roster equals the reference catalogue.

The [changed roster assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8124259311) returned in [#642](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8125468043). A [separate comparison file](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6d8f91d3f56ef355db173016aa370bf049968a28/engine/tests/snode_comparison/hot_roster.inc#L15-L43) preserved membership, exposure and poses against the unchanged reference. The [trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6d8f91d3f56ef355db173016aa370bf049968a28/engine/tests/snode_comparison/hot-roster-trace.txt#L56-L94) shows 2,135 bodies restored with zero overlaps, a successful tick and re-admission. The original and returned full studies reopened through ordinary V5. The [ordinary composed receiver](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6d8f91d3f56ef355db173016aa370bf049968a28/tools/viewport/native/live_restart.cpp#L655-L696) rejected the deliberately incomplete control.

The [study checkpoint assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8125668502) returned in [#643](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8126356259). The [fresh CPU receivers](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b76c2279344d91c89d7f884e5d38c6da1c04f6fc/engine/tests/snode_comparison/study-checkpoint-trace.txt#L45-L74) restored different rosters of 2,132 entries each, including the same four paths of the expanded survivor. A tick and re-admission restored the full relationships. The [versioned comparison format](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b76c2279344d91c89d7f884e5d38c6da1c04f6fc/engine/tests/snode_comparison/STUDY-CHECKPOINT.md#checkpoint-boundary) records presence in reference order. It needs no command replay or separate membership file. The original V5 control opened and Warm reference data stayed unchanged.

The [live inspection assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8126536876) returned in [#644](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8127236601). The [interactive demonstration](https://github.com/Human-Cognome-Project/human-cognome-project/blob/a01d38d881cdde68cd0e65beec9fd8fe0dadc566/engine/tests/snode_comparison/INSPECT.md#try-it) discovers pairs in the loaded catalogue. Both the A and B study and the ц and ч study restored the expanded survivor in a fresh CPU process. In each case the removed object’s shares disappeared and returned through its folded representative. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8128302342) found that the retained operator can re-admit a reference entry. Creating another occurrence of the same definition while the original stays present still requires a distinct Hot identity.

The [second occurrence assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8128302342) returned in [#645](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8155097600). With ц and then Ê, `duplicate SOURCE HOT` admitted a folded copy while the original was live. Both could contribute independently. Version 1 refused a save containing the copy without affecting the running study or previous save. Each fresh receiver recovered the original after the copy left. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8155496563) identified a command that could remove the wrong occurrence and tested the proposed link between a new Hot ID and its pinned source in memory.

The [identity assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8155496563) returned in [#646](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8191520236). Both CPU studies rejected all 34 malformed commands per run. Removing the original first left a usable copy with its source, mass and claims intact. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8192109139) identified a valid entry numbered 0 that the command parser refuses. A second simultaneous extra copy is also refused. Host tests showed the projected fields respond to a changed membership in non-language inputs. Native verification with those inputs remains open.

The [live selection assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8192109139) returned in [#649](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193296464). The same CPU executable admitted multiple Hot copies for the catalogue and two non-language revisions. Changing one membership changed the inspection contribution from 33 to 18 while the line held at 47. Existing ID 0 worked. The [review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193563125) reproduced the host results and found that the data comparison can proceed. The reservation sets available path storage for the session. Version 1 still refuses extra IDs safely.

### Displacement, retirement and overlapping fields

The [#610 follow-up](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7969741493) covered fixed-membership drift and batched release. The [#612 follow-up](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7992879662) tested the effect on overlapping fields and compared validation costs at different capacities.

### Initial Phase 4 comparison

The [first Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7921727982) started from [#594 at `ecaf2a15`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/594#issuecomment-7921657876). [#596’s paired study](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c8e7aaa0ff5a1d52da61cc0a25b6356f84525fe2/engine/tests/snode_comparison/COST.md) covered folded admission, later exposure of a higher ordinal, layout reuse and the cost of matched studies.

### Phase 3 of SNode realignment

Proceed with [live exposure changes, refusal and storage reuse](snode-realignment-plan.md#3-change-exposure-refuse-edits-and-reuse-storage) in the native comparison. First separate the two field roles in the [#592 readback case](https://github.com/Human-Cognome-Project/human-cognome-project/pull/592#issuecomment-7920143078). Then fold and reopen a child after parent motion in one live study. Preserve survivor claims and prove refusal, retry and stale-handle rejection. Keep the direct path in tests. Return the PR, source revisions and CPU evidence on [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) before Phase 4.

### Phase 2 of SNode realignment

Proceed with [shared fields, receivers and declared neighbours](snode-realignment-plan.md#2-resolve-the-relationships-the-path-cannot-supply) in the native C++ test comparison. Start with one field across unlike branches and vary which paths are exposed. Show which relationships the SNode definition can supply directly and justify any additional storage. Preserve the [#590 carry correction](https://github.com/Human-Cognome-Project/human-cognome-project/pull/590#issuecomment-7918851043) and keep the prepared path available as the independent reference. Return the PR, exact revisions, CPU results and remaining structures on [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) before Phase 3.

### Phase 1 of SNode realignment

Proceed with the [first native C++ comparison](snode-realignment-plan.md#first-change-for-the-coding-agent) and [Phase 1 checks](snode-realignment-plan.md#1-establish-direct-execution). Use the same pinned Warm v3 inputs for two successive ticks on the current and direct paths. Begin the direct calculation at the active SNode coordinates, with no parallel occurrence projection or frame table. Keep production execution and the numerical model unchanged. Return the test PR and evidence to [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) for review.

### Reconcile the ordinary composed path

[PR #581](https://github.com/Human-Cognome-Project/human-cognome-project/pull/581) integrated the organizer’s full-mass self target from its direct members’ local change. Preserve this term and the accepted parent carry through each boundary. [PR #582](https://github.com/Human-Cognome-Project/human-cognome-project/pull/582) covers the shared-field calculation. Exposure at the current base activates a field. Every eligible share of the pinned construction contributes once, including folded ordinals without separate occurrence rows. See the [active handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation) for the reviewed base and integration status.

Bring declared physical-neighbour targets into moving frames on the ordinary Warm v3 path. Trace the receiver’s self term, individual link targets, whole fields and partial shares from each parent level through the positional average. Keep shared centroids as point readings. Trace where occupancy is decided after the average and record both the requested and accepted positions. Use the [pair and chain controls](https://github.com/Human-Cognome-Project/human-cognome-project/pull/575) and the [adjacent-boundary readback](../engine/docs/COMPOSED-BOUNDARY-READBACK.md#organizer-self-input-on-the-ordinary-warm-v3-path). The 512-byte study remains an isolated reference. [Composition contract](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#composition-scale-and-the-construct-origin)

Recover the retained local geometry and reusable definition seeds from their reviewed source branches. Address the surviving child’s frame change and preserve a known interior when an enclosing seed is absent. The 20-language alphabet already contains two- and three-byte scalar endpoints and ordered multi-scalar letters. After runtime integration, review Cold definitions, build the objects from the reviewed data and assemble the sample study. [Frame-change regression](https://github.com/Human-Cognome-Project/human-cognome-project/issues/553) · [Seed composition finding](https://github.com/Human-Cognome-Project/human-cognome-project/pull/561#issuecomment-6380315098) · [Alphabet inventory](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#byte-to-code-child-lists-by-width) · [Cold bookkeeping](https://github.com/Human-Cognome-Project/human-cognome-project/issues/568)

### Use definition seeds in ordinary Warm assembly

PR #561 built the Warm connector and native placement path on the #559 addressing branch at `2d14edd1`. The controls used revision-pinned seeds at ordinary admission and selective first opening. Persistent retrieval from Cold is tracked in #568. [Current coding-agent handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7783746271) · [Implementation sequence](../engine/docs/REUSABLE-STARTING-GEOMETRY.md#implementation-sequence)

### Complete the folded catalogue’s family memberships

The retained operator, CUDA live viewer, and Warm organizer bindings are integrated through [#543](https://github.com/Human-Cognome-Project/human-cognome-project/pull/543) at `78fa02c6`. The earlier [coding-agent assignment on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#rebuild-warm-with-the-full-language-hierarchy-and-replay-the-folded-study) called for adding 19 missing language-to-branch links and eight branch-to-family links to the seed, rebuilding Warm and replaying the 2,133 folded letter occurrences on the RTX 3060 from the original FP32 tick-zero positions, timestep and distance factors. The [baseline observations](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7605569056) give the comparison ticks, field connectivity and cluster measurements. [Completed hierarchy replay](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7636214028)

<a id="scale-retained-contact-storage-and-discovery"></a>

<a id="investigate-contact-scope-and-range-before-implementation"></a>

<a id="work-one-retained-contact-example-before-implementation"></a>

<a id="investigate-field-span-and-point-coincidence"></a>

<a id="investigate-retiring-direct-contact-from-retained-particle-motion"></a>

<a id="trace-retained-ticks-with-no-contact-or-overlap-processing"></a>

<a id="investigate-publishing-the-per-tick-target-directly"></a>

<a id="resolve-the-retained-all-fields-target-and-packet-timing"></a>

<a id="verify-which-targets-enter-the-per-tick-vector-average"></a>

<a id="specify-how-an-occurrence-selects-its-target-fields"></a>

<a id="investigate-sequencing-at-the-exposed-lod"></a>

<a id="prepare-the-change-plan-using-the-retained-poc-data"></a>

### Implement field discovery for the retained PoC

The revised plan is accepted for implementation. The normal operator supplies a population of retained objects and its exposure. For every particle, derive every field it participates in, then calculate each common centroid from its participants’ positions and represented masses. Use the existing native reduction and activation tags. The Analyst can inspect any published field. [Revised plan](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7244826575) · [Maintainer review](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7245416847)

Carry the population through recipe preparation, native admission, live edits, LoD exchange, save and both reload routes without a selected byte or field. #493 lets warm v2 recipes persist and project an empty focus. #495 integrated fresh independent-field admission on `main` at `10ef8572` after smoke and all hosted native CPU gates passed. Preserve legacy save validation. Check derived fields against the pinned catalogue records independently of the acquisition code’s language-address filter. [Stored recipe](https://github.com/Human-Cognome-Project/human-cognome-project/pull/493) · [Native admission](https://github.com/Human-Cognome-Project/human-cognome-project/pull/495) · [Source acquisition](../tools/viewport/native/letter_capture.cpp#L184-L203)

The follow-on reviews cover opening the retained population at aggregate and parts exposures (#497), inserting into the running aggregate study (#498), and checking completeness from the candidate field index (#499). The #499 review permits evaluation of the preparing owner’s remaining field-by-ledger scan on the same retained insertion. Use #476 for the current assignment, qualification and integration status. [Retained operator](https://github.com/Human-Cognome-Project/human-cognome-project/pull/497) · [Aggregate insertion](https://github.com/Human-Cognome-Project/human-cognome-project/pull/498) · [Indexed refresh review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/499#issuecomment-7258788754) · [Active handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-assignment)

Each distinct field keeps its receiving weight, including at zero displacement or when two fields have identical effects. Combine duplicate routes to the same field for the same occurrence while retaining its ordered constituent shares. Check moving centroids against the source rows or child publications acquired for that calculation. The native hierarchy permits complete child publications of different ages. [Placement and weighting decisions](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7245309605) · [Publication order](../engine/docs/LIVE-HIERARCHY.md#L105-L136)

**Insertion timing is relative to each admission.** If an occurrence enters on tick N, particles begin N with the previously published centroids, which exclude its mass. The occurrence stays at its insertion point on N. During N, each field it participates in incorporates its represented share and publishes its centroid. On N+1, the new occurrence and affected existing particles first use those completed centroids to calculate positional variation. Check both ticks during a live insertion, including the case where the represented mass changes at an unchanged centre. [Patrick’s timing clarification](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7245541234)

Run all retained letters across the represented languages in one study through the same operator. Use English A, French A, English B and the retained multibyte example for exact checks. Record the catalogue revision, exposures, derived fields and actual participation. The old profile reserves space both for all unordered particle pairs and for every particle times every field. Size the discovery path from the relationships supported across both exposures and live edits. Report the reserved slots and bytes alongside active visits so each saving can be checked. [Capacity calculation](../tools/viewport/native/prepared_letter_profile.cpp#L511-L532)

The [multilingual CPU handoff](onboarding/OPERATOR.md#run-the-multilingual-population-on-cpu) records the recipe v2 publications, first tick, folded branch observation and V5 restore commands. [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-assignment) tracks publishing the full catalogue as a composed recipe v3 and qualifying it through the same operator.

**Deferred object-level sequencing.** The word and sentence example describes a future use when specific works are ingested. If needed, ordered relationships can be defined on ordinary objects in the working database. The completed experiment used a test adapter to supply word and sentence objects, part-of-speech memberships, peer-position targets and trial direction weights. Those fixtures and their proposed sequencing storage are outside PoC development and testing. The current catalogue already stores the ordinal and exact contribution of each parent. [Disposable experiment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7244551007) · [Existing participation rows](../engine/src/assembly/structural_admission_plan.cpp#L373-L401)

### Earlier retained target-binding evidence

The retained CPU probe at `9f073f7b` used a complete structural partition and one independent direct alphabet membership. Each centre already included its source masses. Each receiving row supplied its own exact share of the occurrence’s mass to the vector average, including at zero displacement. At aggregate exposure the structural input was the whole byte. At parts exposure it was the two ordered nibble shares. A parent summarizing those same shares can replace their expansion. In the probe the selected membership comparison IDs were marked by the test adapter at preparation and refresh. [Native retained report](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7243804213) · [Numerical model](onboarding/NUMERICS.md#target-terminology-for-324)

**Verified positions.** With English A at 1 and French A at 1.03125, the native probe published 1.0078125 and 1.0234375 at both exposures. With English A at 1 and English B at 1.125, aggregate exposure produced 1.03125 and 1.09375. At parts exposure, the shared nibble `4` pulled alongside English membership, and the complementary nibble stayed with its member. The pair published 1.046875 and 1.078125. FP32 and FP64 body arithmetic agreed on these inputs. In the noncollinear four-share witness the recipient evaluated once, remained stationary and triggered zero downstream field visits. A subsequent perturbation gave a shift of 1/16 with the stationary fourth weight included. [Reported inputs, outputs and controls](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7243804213)

The subsequent ordinary-object report proposed resolving independent targets per use from the pinned recipe, exposure and exact coverage. A rollup can represent covered structural shares. A selected membership may use its absolute centre, while a relationship that transmits a shift must identify the parent and child comparisons under the same acquired inputs. In its disposable FP64 housing fixture, the same inputs gave 5/6 for an absolute membership target and 1/3 for a transmitted shift. [Binding contract and controls](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7244042320)

**Precision.** Ordinary FP32 remains the intended trial with an FP64 reference. The probe narrowed body operands, accumulated and published a binary32 value into the existing FP64 body array. The field reductions, packet banks and resident transaction stayed FP64. Both modes copied 40,432 destination bytes per timed tick. The FP32-body median was 3.68 ms and the FP64 median was 3.82 ms, with overlapping quartile ranges. The half-share, half-ULP result stayed at 1 under FP32 and moved under FP64, changing downstream publication. A true retained FP32 profile needs typed sources, accumulators, packet banks, body storage and compatible staging/validation. Keep exact counts until the quotient is rounded at working precision. An Analyst-selected FP64 study needs the original source precision across the selected dependencies. Qualify resource savings on the completed profile. [Retained refresh precision](../engine/src/field/live_hierarchy_refresh.inc#L494-L506)

One arithmetic cross-check on a mixed population uses English A, French A and English B. Their existing pins imply byte `41` mass 4, shared nibble `4` mass 3 at parts exposure and English membership mass 4. These values are predictions for checking the fields after discovery. Generic mixed admission is still pending. Production integration and contact retirement, D7 momentum transfer, legacy motion reports, model time and packet scheduling retain their own review boundaries. The Analyst derives motion from completed positions in compatible frames.

### Retained CPU restart and paced local inspection — November 27, 2026

PR #465 merged at `7697f4d6`. PR #471 adds retained CPU position saves and validates saved catalogue selectors at `38c8fffb`. PR #473 includes that correction and the operator clock at `1c4a7769`. Match the binary to its source when running a local study. [Restart PR](https://github.com/Human-Cognome-Project/human-cognome-project/pull/471) · [Operator guide for the combined revision](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1c4a776989c1610efd5169e2c880b93a98a5e4ff/docs/onboarding/OPERATOR.md#control-the-timestep-and-the-clock)

The maintainer implemented the live reload correction on #471. Startup and live reload compare the saved letter order and optional byte focus with the pinned recipe. Both production validators accepted the original English A/French A save and rejected a different focus, a null focus and reversed letters against its stored recipe. The retained CPU regression exercises these refusals on a running receiver and checks its tick, generation, claims, positions and subsequent tick. [Original reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/pull/471#issuecomment-7222599337) · [Correction and regression](https://github.com/Human-Cognome-Project/human-cognome-project/commit/38c8fffbff02a4433b8f597390e86299d4390f88)

**What passed.** Using the hosted binary, the maintainer ran the retained acceptance script on separate writer and receiver processes and warm databases. The one-worker English A/French A producer saved tick 128. The two-worker direct CPU receiver restored both positions at tick zero, reported focal mass 4 and advanced to tick 1. An out-of-range position left the live receiver intact and able to tick again. Parts exposure also restored and advanced. A separate receiver restored the moving tick-1 save with matching positions and D3 zero velocity. The earlier warm structural dump/restore and browser observation checks passed on #465. [Native CPU workflow](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/46023673454) · [Earlier reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/blob/eaac042b9b00d4d0afee2fd584727c108dd12b37/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent)

**Local inspection.** Patrick's fresh local context will drive the CPU engine and browser. Use the existing English A `02.00.00.00.03` and French A `02.01.00.00.03` focused on byte 41 (`00.00.00.00.23`). With the same read-only retained sources and a fresh warm v2 database, start the receiver with `viewport_live_study --retained --load FILE`. Read the first completed observation before advancing. The event gives the saved tick, receiver tick and actual backend. The browser can watch completed observation snapshots as the model runs. [Local setup and save format](https://github.com/Human-Cognome-Project/human-cognome-project/blob/d5193619abff0ecaacad0cfa3886dcb93b33179c/docs/onboarding/OPERATOR.md#open-the-retained-qualification-study)

**Pace the model by default.** After opening the study, the local driver should advance it continuously at a documented, steady wall-clock tick rate. Patrick has left the numerical rate open. Pause must hold the last completed tick, single-step must advance exactly one tick while paused, and resume must continue the same study. Keep the physical step per tick fixed as the wall-clock pace changes. The browser can sample less often and must be able to stop watching while the engine continues. Record tick numbers and sample cadence when comparing orbital phase.

The #473 driver accepts `dt`, `run [MS]`, `pause` and `tick 1`. Its original CPU trial verified a moving save in an independent receiver, two physical timesteps from the same seed, automatic ticking, a pause, one manual tick and resume. Patrick owns the local CPU inspection. The same-study GPU trial follows that inspection.

**Viewport status.** The particle and centroid panels have a separately tested local prototype with trails for the selection, checkboxes to keep trails visible, a tail-length slider, centroid mass and members. A fresh pull of main still has the existing viewer. The proposed 16-colour nibble palette is browser display work. Shaded Hill boundaries for overlapping fields can wait until after the first visual inspection.

### Live stress test review — November 28, 2026

Patrick intends to run one field continuously at substantially larger resident
counts, add and remove elements in the same session, and inspect movement
patterns and timing as the field evolves. The English A/French A study is a
preflight for the controls and viewport. Patrick will select the experimental
elements, counts, simulation timestep, wall-clock pace and run duration. The
maintainer reviewed the scale findings in #475 and assigned the contact work above.

**Preflight evidence.** Main `b7f55f1b` integrates #465, #471 and #473.
The #473 native CPU, offline viewport and repository smoke workflows passed.
A local build of that main revision with LLVM/Clang 15, warm integration and
viewport enabled ran the in-memory CPU fixture with one worker and bulk
transfer. It started paused at `dt=0.125`, ran at a target period of 350 ms,
held tick 1 while paused, changed to `dt=0.25`, stepped once to tick 2 and
resumed to tick 3. Headless Chromium used the viewer's watch test adapter to
apply native snapshots at ticks 0 and 3 and rendered both objects.
[Native CI](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/46053061356) ·
[Viewport CI](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/46053061286) ·
[Repository smoke](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/46053061275)

**Confirmed contact reservation.** The retained catalogue adapter sets particle
capacity `P` to twice the larger of the declared aggregate and parts body
counts, then reserves `P × (P − 1) / 2` contact rows. Its separate field and
cascade-node capacities use the number of field identities. An archived
nine-A CPU run at `8823eb65` reported 18 particle slots, 153 contact slots and
33 field slots at creation, with one live body. Native storage sizes the
contact headers, adjacency and geometry workspaces from that contact capacity.
Switching exposure can lower the present-body count. The prepared reserve
remains sized for the larger exposure.
[Catalogue sizing change](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3b5446130bad0253af76348bc5c8db35a3b994ff) ·
[Replay context](https://github.com/Human-Cognome-Project/human-cognome-project/pull/465#issuecomment-7200687937) ·
[Native contact storage](../engine/docs/CONTACT-SAFE-TICKS.md#reservations-and-measurement)

**Confirmed contact work.** The prepared tick examines every unordered pair of
present physical bodies, including sleepers, at both the pre-motion and
post-motion boundaries. The ledger stores the union of explicit contacts and
contacts found from physical geometry. For a constant population of `N`, the
two pair scans alone charge `N × (N − 1)` geometry work. The current catalogue
profile's one-million-unit tick geometry allowance is exceeded at 1,001
present bodies by those scans alone. Ordering the explicit rows and the
discovered union can consume more work at lower counts. The centroid hierarchy
has its own publication path: parents consume child centroid packets. Patrick
expects field reservations to follow centroids as they aggregate across levels.
The subsequent contact-free CPU probe measured this cost on fixed-field profiles. The direct-publication study then compared a candidate target rule against that control.
[Geometry work model](../engine/docs/PREPARED-GEOMETRY.md#contact-union-and-resource-bounds) ·
[Tick transaction](../engine/docs/CONTACT-SAFE-TICKS.md#ownership-and-execution) ·
[Centroid publication](../engine/docs/LIVE-HIERARCHY.md#force-and-phase-ownership)

**Measurements for the run.** Record exact source and catalogue pins, actual
backend and hardware, worker count and transfer path, exposure, live body and
field counts, requested pace, achieved committed ticks per second, and
simulation time per tick. Mark additions, removals and exposure changes against
the completed tick. Preserve refusals, memory readings and completed snapshots
around each edit. For movement comparisons record the viewport sample cadence,
positions, focal centroid and relative motion. The Harness records native tick
latency in `Demand::tick_ms`. The live CLI emits a full observation after each
automatic tick and currently omits that timing. Record native tick latency
when available and keep startup/JIT, observation/readback, export and browser
sampling costs identifiable in the results. Record significant operator and
viewer observations with their tick ranges for the joint experimental report.
[Harness timing](https://github.com/Human-Cognome-Project/human-cognome-project/blob/b7f55f1bcd994e147a26a0144dc98c6d03c30295/engine/src/field/tick_execution.cpp#L1050-L1058) ·
[Live clock and observation](onboarding/OPERATOR.md#control-the-timestep-and-the-clock)

**Hardware scope.** The local host reported an Intel Core i7-12700F and an
RTX 3060 with 12 GiB on NVIDIA driver 617.14. Record concurrent load on this
general-purpose host when taking measurements. The local live operator is a
CPU build, and the existing guarded C3 CUDA qualification path admits the GTX
1070. The GPU trial is for actual Taichi compilation and execution through
the Harness on the target hardware. Compare functional behavior on matched
inputs and settings where the backend path allows it. Record timing as a
measurement. GPU overhead may dominate at the initial counts and speedup is
outside the functional pass criteria.
[Backend qualification issue](https://github.com/Human-Cognome-Project/human-cognome-project/issues/70) ·
[Current C3 CUDA boundary](../engine/docs/CUDA-C3-QUALIFICATION.md)

**Maintainer decision.** The revised field-discovery plan is accepted. Implementation and end-to-end evidence on the full retained multilingual population are pending. [Current assignment](#implement-field-discovery-for-the-retained-poc)
[Operation contract](core-operation-readiness-plan.md#3-contact-coverage-and-numerical-publication) ·
[Catalogue constraints](onboarding/OPERATOR.md#open-a-retained-englishfrench-study)

<a id="continuing-nine-a-orbit-and-catalogue-investigation"></a>

### Catalogue expansion after #465

Patrick closed the nine-A worker-count investigation for current PoC work. Revisit it if later experiments show the difference matters. On the expanded field, the English and German byte occurrences were 12.6243 units apart with both worker counts at tick 896. At tick 1,024 their separations were 790.78 and about 1.183 billion. The cause and orbital period remain undetermined. The separate rollup refusal preserved all nine occurrences and the study continued ticking. [Measurements and replay](https://github.com/Human-Cognome-Project/human-cognome-project/pull/465#issuecomment-7200687937) · [Maintainer disposition](https://github.com/Human-Cognome-Project/human-cognome-project/pull/465#issuecomment-7225958274)

**Catalogue workload.** Use the normal operator to load the existing catalogue objects for the study. Derive each occurrence’s field relationships from its pins as it enters, changes exposure or leaves. On sustained runs, record the catalogue revision, exposed population and published fields. Check a sample of the resulting centres against participating source rows and confirm which fields changed after a live edit. Preserve the earlier small studies as focused numerical regressions. [Current scope](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7245082186)

The A/B/í catalogue completed an immediate three-root round trip at mass 8. After several ticks, a clone insertion and removals, the same three definitions reached the retained operator’s placement budget during rollup (65,537 cells requested, 65,536 available). The refusal preserved the claims and generation. The study ticked, removed í, rolled the surviving A/B up and ticked again. Keep this sequence for placement investigation as the catalogue grows. [Replay sequence](https://github.com/Human-Cognome-Project/human-cognome-project/pull/463#issuecomment-7198086403)

**Intended operator workload.** Patrick intends to load at least one live occurrence of every letter object for every language represented in the retained catalogue, together in one running field. The small studies make individual contributions easy to verify. Use the same object admission and tick path for the catalogue, with the selected definitions and occurrences determining the workload. When that study runs, record the catalogue revision, languages covered and live occurrence count so its scale can be checked against the input.

A letter is an ordinary composed object. #438 integrated data-derived endpoint and branch coverage with selective polling, including the changed `abá` witness and the refusal case. #446 integrated the ordered binary64 publication check. Keep the fixed Unicode operator replay as a CPU regression. The same-input GPU trial is separate, and Patrick will examine patterns over ticks before selecting PoC criteria. [Admission evidence](../engine/docs/REPEATED-ENDPOINT-ROLLUP.md#data-driven-admission-correction) · [Numerical review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/446#issuecomment-7176160407) · [GPU trial](https://github.com/Human-Cognome-Project/human-cognome-project/issues/70#issuecomment-7172012834)

</details>

<details>
<summary>Earlier dated handoffs and validation history</summary>

## Dated handoffs

## November 25, 2026 — first live Unicode operator observation

Main is `9fb4e7a5`. The maintainer provisionally accepted #441 at
`0522268b` as the observation point for the fixed disjoint cohort.
#438 through #441 remain open in parent order. The viewport workflow passed
on #441, and its hosted native workflow has work in progress.
Repeated and overlapping live exchange remains deferred.
[#441 review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/441#issuecomment-7171671405) · [#432 handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432#issuecomment-7171674217)

The local operator replay compresses and re-expands at tick 2. It observes
the recreated byte claims, the same character field, and focal x moving
from −0.5 to −1 without advancing the tick. The completed records follow
the two eligible inherited responses and the diagnostic candidate when the
bytes are exposed. [Commands, observation and evidence](../engine/docs/LIVE-UNICODE-EXCHANGE.md#observe-a-round-trip-without-advancing-the-tick)

## November 25, 2026 — live Unicode operator preset

Main remains at `9fb4e7a5`. The maintainer provisionally accepted the
corrected #439 head `5e744e34` and the #440 carry-forward head `307511a8`.
The hosted native runs are pending. [#439 review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/439#issuecomment-7170688784) · [#440 review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/440#issuecomment-7170691456)

The existing temporary CLI now selects the fixed disjoint `í` profile with
`--unicode-i`. The native test and CLI use the same prepared submission.
Operators can observe, expand to `C3 AD`, choose their tick counts, and
compress to `í` on the same study handle. Presence edits report
`unsupported` and leave the current exposure available. Repeated and
overlapping live exchanges remain deferred. [Maintainer assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432#issuecomment-7170694271) · [Operator commands](onboarding/OPERATOR.md#change-the-live-í-studys-level-of-detail) · [Scope and evidence](../engine/docs/LIVE-UNICODE-EXCHANGE.md#live-cli-qualification)

## November 25, 2026 — hosted scoped displacement audit

Main `9fb4e7a5` integrates #435, #436 and #437. On #439, the hosted
default repeated rollup hit a response assertion. The no-unroll regression
and ordinary compiler jobs passed. Integration of #439 and #440 is held
for the correction and authoritative CI.
[Maintainer finding](https://github.com/Human-Cognome-Project/human-cognome-project/pull/439#issuecomment-7169839218)

The local optimizer comparison reproduced the assertion when LLVM packed
X and Z into a two-lane response. The checker verifies the two lanes
through LLVM scalarization on its diagnostic copy. Local scoped and
ordinary checks pass in both compiler modes. Hosted capture runs before
the audit assertions. [Correction and evidence](../engine/docs/SCOPED-HIERARCHY-COMPILER-AUDIT.md#hosted-default-audit-correction)

The maintainer provisionally accepted the disjoint `í` exchange in #440.
After the audit correction, the next operator slice makes that study
selectable in the existing live CLI.
[Maintainer handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432#issuecomment-7169853406)

## November 25, 2026 — live Unicode character exchange

Main `06414eee` includes #430, #431 and #433. #439 is provisionally
accepted at `a8e0d8d0` for the fixed repeated endpoint compiler audit.
Its hosted database and four compiler jobs passed.
[Maintainer review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/439#issuecomment-7169133212) · [Native CI](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45657234407)

The live `í` fixture now expands one aggregate into `C3 AD` and compresses
it in the same prepared study. Both directions preserve the character field
claim and verify native coverage and mass 4. The following ticks retain the
ordered occurrence paths. The `ó` seed and poll audits pass in both
compiler modes and reject the shifted source row.
[Implementation and evidence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3164ee50a93ee4cd255bc2071886bf7c9181a2e0/engine/docs/LIVE-UNICODE-EXCHANGE.md)

The exchange evidence is bounded to the explicit disjoint character cohort.
The repeated endpoint remains a fixed-study witness. Hosted CI and review
gate the integration sequence.

## November 25, 2026 — scoped hierarchy compiler audit

Main includes #430 at `6e290f5b`. The maintainer provisionally accepted
the fixed `aá` study in #438 at `39523794` and requested the scoped
compiler check before the live Unicode exchange.
[Maintainer direction](https://github.com/Human-Cognome-Project/human-cognome-project/pull/438#issuecomment-7167787666)

The scoped reduction, force and paired wake operands pass on LLVM CPU
in default and no-unroll modes. Both modes reject an incorrect scoped
source and an omitted response operand. Ordinary packet and refresh
transport checks pass with both settings. The parent hosted database
job stopped on an HTTP 502 fetching LFS fixtures before acceptance ran.
[Audit evidence and hosted status](../engine/docs/SCOPED-HIERARCHY-COMPILER-AUDIT.md)

After review, return to changing Unicode levels of detail in the same running
prepared study. Preserve ordered occurrence paths and compare exact coverage
and mass through the exchange and a following native tick. Hosted CI and
parent-first integration still apply.

## November 25, 2026 — fixed repeated endpoint rollup

The maintainer provisionally accepted #437 at `72bf6fc9` for the fixed `ó`
experiment. The #432 follow-up now publishes the complete `aá` endpoint.
[Maintainer review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/437#issuecomment-7166806156) · [#432 direction](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432#issuecomment-7166806643)

Four native byte claims preserve paths and exact parent contributions 2 + 2 + 4.
Nibble 1 retains one global field with three exact rows. Each selected row
reaches its own branch, and the endpoint publishes mass 8 through the next tick.
The proposed scoped inherited response uses the singleton byte position and the
owning byte comparison. It is flagged for review alongside the source and CI.
The scoped compiler-shape audit and live Unicode exposure remain separate.
[Implementation and evidence](../engine/docs/REPEATED-ENDPOINT-ROLLUP.md)

### Data-driven admission correction

The #438 follow-up takes the implementation assignment from #443. It derives
endpoint and branch coverage from pinned parent contributions and occurrence
paths. The same executable admits the changed `abá` recipe, publishes mass
10 through five byte paths and follows a native tick. An inconsistent branch
declaration refuses without publishing on the Harness used for the valid retry.
Integration and the downstream carry remain subject to maintainer review.
[Correction and local evidence](../engine/docs/REPEATED-ENDPOINT-ROLLUP.md#data-driven-admission-correction)

The follow-up routes accepted movement to scoped byte comparisons during
ordinary selective ticks. In the multi-tick `abá` witness, both shared
nibble packets stay fixed while the byte centre moves and the endpoint
republishes. [Selective polling evidence](../engine/docs/REPEATED-ENDPOINT-ROLLUP.md#selective-polling-correction)

## November 25, 2026 — scoped nibble experiment

The residual witness in #436 is provisionally accepted at `e5744bc0`.
The maintainer selected `ó` as the first branch coverage experiment.
[Maintainer review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/436#issuecomment-7164713155) · [#432 direction](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432#issuecomment-7164713699)

The submitted CPU experiment uses the same global nibble field and ledger
for C3 and B3, with each byte branch selecting its own exact count-1 row.
The field publishes mass 2, the byte branches mass 2 each and the root mass 4.
Local publication, tick, refusal and disjoint controls pass. Hosted checks
and maintainer review gate integration on the #436 stack. The next #432
slice applies the row rule to the repeated-parent endpoint and its complete
rollup. [Experiment and evidence](../engine/docs/SCOPED-NIBBLE-ROLLUP.md)

## November 25, 2026 — single-character acceptance and repeated-parent evidence

The maintainer provisionally accepted #435 at `16e4ffb4` for fixed-study `í`
rollup. The PR remains open, with integration gated by hosted CI and parent
order. [Maintainer review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/435#issuecomment-7164198854)

The #432 follow-up preserves both `a` ordinals in the published aggregate.
Its byte paths identify a shared nibble whose full cohort adds coverage
outside two whole-byte branches. A single-scalar control reproduces the
refusal with a complete character root, then disjoint `í` publishes and ticks
on the same prepared Harness. The evidence is submitted for review of how
branch coverage should be represented. [Repeated-parent evidence](../engine/docs/REPEATED-PARENT-OVERLAP.md)

## November 25, 2026 — hosted qualification and integration

The onboarding rebuild (#424) and structural/confounded target guidance (#425) are integrated. The editable CPU operator and native claim observations are available on main. [Operator guide](onboarding/OPERATOR.md).

The corrected placement run passed all four compiler profiles and all four regression shards. The combined test uses 2,094 cumulative SNode IDs, including 90 from the three grouped-exchange fixtures. Its test-only reservation is 4,096. Production capacity policy remains open. [Failed run](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45493722124) · [Passing run](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45518394895).

The response observer (#431) and seven-profile worked trace (#433) also passed their overnight checks on their submitted heads. Integrate in order, preserving whole-field mode and response capture together. Qualify a combined exchange with response capture. The next representation task is the single Unicode parent í, followed by the repeated-parent overlap case. [#432 scope](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432).

## November 24, 2026 — hosted #430 hold and active reviewed work

Main `0945f548` integrates #426's prose-CI scoping; #427/#429 were already
integrated. Chat acceptance is reconciled with the following actual dispositions.

- #430 at `8dbe7ec7` is on integration hold: [native run 45493722124](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45493722124)
  failed all four compiler jobs at the explicit 2,048 SNode-ID test budget.
  Cancelled regression shard 4 also records three placement test failures at
  that limit, then stops during the fourth after about 90 minutes. Native build,
  projection, database and regression shards 1–3 passed; the overall native
  gate failed. The earlier preparation-probe hold is resolved.
- #431 at `164708c5` remains provisionally accepted for raw response observation
  under [review 7146490937](https://github.com/Human-Cognome-Project/human-cognome-project/pull/431#issuecomment-7146490937).
- #433 at `145c7b2d` remains provisionally accepted as the seven-profile worked
  trace on #431 under [review 7147550063](https://github.com/Human-Cognome-Project/human-cognome-project/pull/433#issuecomment-7147550063).
  Its fixed-input and Unicode/refusal observations retain their narrow meanings.
  [#432](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432)
  tracks literal-character rollup and overlapping-path representation.

#431's [native CPU gate](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45502438771),
smoke and viewport checks passed. #433's smoke and viewport checks passed;
its [native CPU gate](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45507401577)
is still running at this handoff.
None of these three contributions is integrated. Maintainer-owned #424/#425
and deliberately held #75/#111/#123 remain separate.

The corrected #430 head is `124e7e08752a4506ac24bcfc953c7ed4932403aa`.
The [investigation, commands and evidence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/124e7e08752a4506ac24bcfc953c7ed4932403aa/engine/docs/PLACEMENT-QUALIFICATION-ID-BUDGET.md)
confirm the runner disables environment reads and fixes the placement test's
startup reservation explicitly. It needs 2,094 cumulative SNode IDs (highest
2,093), including 90 from the three new grouped-exchange fixtures. This is
Program-lifetime metadata, including released layouts. The placement-only
reservation is now 4,096 with per-case ID accounting. Production defaults,
native tree ownership, model capacity and allocation policy are unchanged.
Regression jobs receive 180 minutes for the same serial inventory; compiler-job
and per-test limits remain unchanged. Cancellation near the old 90-minute
allowance is consistent with budget exhaustion, but the raw log only reports
cancellation; its three test failures remain explicit.

Fresh local CPU evidence at executable source `49997818` passes three complete
placement invocations (75 named case passes, identical census), three quick
CTests, placement arithmetic/capacity controls and build/backend checks.
Orchestration controls and ShellCheck pass. The final documentation/workflow
head leaves that executable source unchanged; the retained evidence archive
verifies after fresh extraction. This is scoped local evidence, not a complete
hosted matrix. Fresh automatic [native CI 45518394895](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/45518394895)
is running at the corrected head. The original failed run remains failed, and
the integration hold remains pending maintainer re-review and authoritative CI.
GitHub's generated merge `a40bb122` has current main `0945f548` and the
corrected head as parents. Its executable sources match the qualified head;
the differences are #426's integrated workflow scoping. No agent integration
merge or existing-run rerun was performed.

The maintainer integrates all merges. After #430/#431 integration, preserve both
CLI options and qualify a whole-field exchange with response capture enabled.
General structural/confounded targets, fixed-input brake comparison, literal/
aspect rollup and live Unicode exchange remain separate from this CI correction;
peripheral rollup and formal pattern/PoC checks follow later.

## Integrated operator baseline

#427 and #429 provide live occurrence edits and native claim counts. Continue with whole-field exposure and per-level observation.

## November 24 — operator study objectives

The research aim is to establish whether field mathematics can serve as a computational basis for data analysis. The immediate deliverable is an explorable engine. Provide a temporary command-line interface usable by a human or an agent driving the study for Patrick. Create a composition, add/remove live occurrences, advance ticks, change whole-field LoD in place, and inspect completed observations through the same session. “Remove” withdraws an occurrence from the active model; its reusable definition remains available. A visible LoD change loads the selected representation by adding/removing active particles across the whole field. Defer peripheral rollup.

Review preallocation against this workload: record configured particle/field/participation/contact capacities, active counts, and scratch or staging reserved for the transition. Establish what must coexist for a coherent exchange, which reservations are actually used, and what the existing refusal preserves when the requested exposure exceeds capacity. Use this evidence to decide which reservations to retain or revise.

Give the operator one running study in which to create nested SNode-backed objects, insert or remove live occurrences at will, and follow the survivors across ticks. Build and expose the same composition explicitly down to nibbles or rolled up at a selected LoD. Surface the confounding contributions at that exposure and the structural value they supply one level up. The operator examines the traces before choosing patterns, PoC claims or formal pattern checks.

The original handoff began with the [existing prepared update](../engine/docs/PREPARED-UPDATES.md), [representation exchange](../engine/docs/ATOMIC-EXCHANGE.md), [session](../engine/src/assembly/active_workbench.h) and [completed observation](../tools/viewport/native/completed_state.cpp). Trace one operator add and one removal through session authorization, native commit, handle retirement and the next completed observation. Connect existing operations where supported and identify the smallest missing owner operation. Keep successful edits observable between completed ticks, preserve surviving motion and keep shared definitions reusable. Then expose the multi-level trace described in [Pass 4](engine-refactoring-plan.md#pass-4-inspect-and-implement-the-mathematical-distinction-separately).


## November 24, 2026 — live study accepted; LoD claim observation for review

[#427 re-review 7140102237](https://github.com/Human-Cognome-Project/human-cognome-project/pull/427#issuecomment-7140102237)
resolves the destination-template finding and provisionally accepts `389cfdd3`
for the first live editable CPU study. It remains unmerged; authoritative hosted
CI is separate. Whole-field LoD exchange is the assigned continuation.

The [claim-overlap measurement increment](../engine/docs/EXCHANGE-CLAIM-OBSERVATION.md) at `4267c1e1`
records actual native map occupancy during the existing atomic exchange:
particles 1→3→2 / fields 3→9→7 on expansion, particles 2→3→1 / fields 7→9→3
on compression. The final-fit/peak-overflow control still refuses nine fields
against seven slots without claims. The operator exposes sampled observations
and keeps refusal/no-op distinct from zero peaks. No allocation policy changed.

Ten local CTests, eight native exchange/preflight controls and two placement
controls pass on clean pinned CPU source, including a minimal build without
viewport/warm integration. Raw captures, actual capacities/scratch, inline result
bytes and freshly verified evidence are linked above. Return this separate
dependent increment for review and authoritative CI. It is a measurement
prerequisite, not whole-field operator completion. [#428](https://github.com/Human-Cognome-Project/human-cognome-project/issues/428)
records per-logical-occurrence state staging, whole-field publication and the
focus-preset question. Continue that integration, then confounding/structural
trace; peripheral rollup and allocation-policy revision remain separate. All
merges remain maintainer-only.

## November 24, 2026 — #427 destination correction awaiting re-review

[#427 finding 7139439148](https://github.com/Human-Cognome-Project/human-cognome-project/pull/427#issuecomment-7139439148)
holds `40257763` for an immutable-template check bypass after instance metadata
reuse. The [correction and captured trace](../engine/docs/LIVE-EDITABLE-STUDY.md#declared-destination-correction--awaiting-re-review)
at `deacbe68` validate the declared destination independently of slot residency.
The regression rejects a mismatched template without changing generation, full
claims or physical state, then restores the original template and verifies no-op
adds. A captured CLI trace completes subsequent edits/ticking in the same study.

Quick local CI, twelve Clang/eight GCC edit profiles and three minimal native
controls pass at the same clean source: 26 CTests plus two placement controls.
The report preserves the red reproduction, source-pinned raw evidence and
original qualification as separate scopes. Return this correction for maintainer
re-review and authoritative CI; the hold is not treated as acceptance. Existing
hosted jobs were left running. Whole-field LoD and allocation policy remain
separate follow-ups. All merges remain maintainer-only.

## November 24, 2026 — first live editable study awaiting review

Following [#343's live-study handoff](https://github.com/Human-Cognome-Project/human-cognome-project/issues/343#issuecomment-7137040893),
the [implementation and captured run](../engine/docs/LIVE-EDITABLE-STUDY.md) at
`36c38715` add a native CLI and a bounded prepared-owner occurrence edit. One
study adds a distinct declared-template occurrence, ticks, removes it and ticks
again while preserving active survivor state, full identity and reusable source
definitions. The existing observer exposes completed ticks/generations/live rows.

The branch starts at current main `98cdbe03`, integrating #423. Quick CI,
23 Clang/20 GCC focused CTests and three minimal native CTests pass locally
on the same clean implementation pin, including all new worker/path profiles.
Commands, raw capture, refusal/budget/failure/survivor controls and freshly verified
source-pinned evidence are linked above. This is contributor CPU evidence for
provisional review; authoritative GitHub CI remains separate.

Next is whole-field LoD exchange in place over declared compositions, then the
fine confounding/next-level structural trace alongside targets and motion. Record
actual capacities, live counts and old-plus-incoming peak on a real exchange
before changing allocation policy. No further mechanical refactor, target/brake
arithmetic or onboarding rebuild is assigned to this slice; #424/#425 remain
maintainer-owned documentation. Peripheral rollup and pattern/PoC acceptance
follow later. All merges remain maintainer-only.

## November 24, 2026 — accepted CPU refactor boundary

Main `01dc9783` integrates #421 and #422 after hosted smoke and native CPU qualification. The maintainer accepts Passes 1–3 for the supported CPU path. The [exit evidence](../engine/docs/RESPONSIBILITY-MAP.md#refactor-exit-reconciliation--2026-11-23) identifies the owners, independent logical build and native reuse decisions. The [leaf diagnostic](../engine/docs/LEAF-FAILURE-DIAGNOSTICS.md) captures future mismatches. The original #417 operands remain unknown. Pass 4 proceeds separately under #324. The maintainer owns the onboarding rebuild against this integrated code.

### Prior handoffs

## November 23, 2026 — refactor exit disposition awaiting review

[#422 decision 7114219288](https://github.com/Human-Cognome-Project/human-cognome-project/pull/422#issuecomment-7114219288)
source-accepts the diagnostic and authorizes reconciliation of #343's exits.
The [existing responsibility map](../engine/docs/RESPONSIBILITY-MAP.md#refactor-exit-reconciliation--2026-11-23)
checks those criteria at main `fae58e79`, integrated through #420. It proposes
completion of Passes 1–3's ownership/build work for the supported CPU path.
Native-reuse decisions distinguish necessary semantics, implemented replacements
and unsupported capabilities. No new extraction is justified by this trace.
The owning plan also reconciles the integrated positive retained preset,
preserving the original preset's refusal and broader limits.

Fresh pure/native graphs, header/source and boundary checks pass. Verified quick,
sixteen Clang/fourteen GCC native CTests and three standalone five-test suites
are reused with exact executable equivalence, not rerun. #420's twelve native
jobs and smoke passed on the exact integrated tree. Source-pinned raw evidence,
commands, initial probe corrections and inspection are retained and verified.
Return this documentation-only completion disposition for review/hosted CI.

#421/#422 remain open and separate from this main-based inspection; preserve
their reviewed diagnostic and reconcile their gates before maintainer integration.
Pass 4/#324, full B/admission, registered/JIT retirement, general instance updates,
GPU/concurrency and concrete Analyst work remain separate. After integration,
the maintainer-owned onboarding rebuild can use the resulting main. Further
engineering needs an accepted capability scope or a demonstrated ownership/
build-boundary gap. Held #75/#111/#123 and maintainer-only merges remain.
## November 23, 2026 — leaf failure diagnostics awaiting review

[#421 decision 7113221968](https://github.com/Human-Cognome-Project/human-cognome-project/pull/421#issuecomment-7113221968)
authorizes failure-only capture at the existing leaf assertion. The
[implementation and evidence](../engine/docs/LEAF-FAILURE-DIAGNOSTICS.md) at
tested public `e107c337` record caller context, complete packet bits, ordered
source handles/ratios/weights and body positions from completed host views.
The original comparison, rejection, reference and production arithmetic remain
unchanged. The native Q6 witness verifies the captured output, unchanged state
and silent successful comparison; it does not diagnose the original #417 failure.

Quick local CI, sixteen Clang/GCC diagnostic profiles and fifteen existing caller
controls pass on one clean source pin. Raw output, reconstruction of the entire
parent test source and freshly verified evidence are retained. This branch pins
reviewed #421 `f739cfbc`, reconciled with main `fae58e79`; #421 remains open with
smoke passed and native CI pending. Return this dependent slice for review and
authoritative hosted CI. Any arithmetic/reference correction needs separate
review and actual failure operands. All merges remain maintainer-only.

## November 23, 2026 — integrated through #420

Main `fae58e79` integrates #417–#420 after hosted qualification. The prepared layout helper and standalone logical ActiveAssembly target are integrated. The first #417 attempt remains evidence of a leaf/reference mismatch in round 28. Its same-head retry passed. The constructed Q6 boundary witness explains how the calculations can diverge; the original operands are unknown.

The next bounded task is failure-only capture of the tick, leaf, packets and ordered inputs at the existing assertion. Preserve its exact predicate and the production calculation. [Inspection and evidence](../engine/docs/LEAF-REFERENCE-INSPECTION.md)

## November 23, 2026 — standalone logical boundary awaiting review

[#419 decision 7109569209](https://github.com/Human-Cognome-Project/human-cognome-project/pull/419#issuecomment-7109569209)
source-accepts `eabf688d` and authorizes the combined logical header/target slice.
The [implementation and evidence](../engine/docs/ACTIVE-WORKBENCH.md#logical-header-and-standalone-target--2026-11-23)
at tested `77559b32` preserve the old umbrella, public geometry wrapper, logical
declarations/semantics and native owner/lifecycle. `active_assembly` now links
only membership/projection/warm values; native consumers declare their own
field/study dependencies. No further prepared orchestration helper was added.

Quick local CI, sixteen Clang/fourteen GCC native CTests and five standalone
tests on Clang 15/GCC 11/GCC 13 pass. Standalone `5a3f35ad` source equivalence
and 29 original-versus-new logical checks are verified. Real native histories,
132 phases and 24,024 row/dylib observations match with prior retirement-order
limits intact. The first missing native test link and development assertion
failures are retained with the correction; no native assertion was weakened.
Published `bbfd866a` has the exact tested tree; source-pin mappings and an
incremental bundle retain the local tested commits in the evidence archive.

Main is still `3080687a`; this branch pins reviewed #419. #417–#419 are open and
source-accepted with smoke passed. #417 native run 45220070965 failed its
two-worker direct compiler job 137859808354 and aggregate. The component report
links the exact step/log and uninspected redirected-artifact limit. #418/#419
native CI remains pending. Do not treat the local pass as hosted qualification.

Return this implementation for review and authoritative CI; reconcile that
existing failure before integration in dependency order. Native rollback/cleanup,
complete accounting, admission credit, GPU/concurrency and #324 remain separate;
#75/#111/#123 stay held. All merges remain maintainer-only.

## November 23, 2026 — responsibility disposition source-accepted

[#418 decision 7109138534](https://github.com/Human-Cognome-Project/human-cognome-project/pull/418#issuecomment-7109138534)
source-accepts `7831326c` and requests reconciliation before another extraction.
The [existing map now reconciles the current prepared path](../engine/docs/RESPONSIBILITY-MAP.md#current-prepared-path-reconciliation--2026-11-23)
at that exact source. The prepared transaction has a sufficient owner boundary:
keep staging, refusal propagation and publication together. Caller choices,
prepared ownership, native authority and completed observation remain distinct.

The next outstanding boundary is the logical caller's dependency on native
study/session declarations and geometry linkage. Fresh Clang include probes and
a newly compiled logical object confirm both dependencies. The proposed next
slice separates value-only declarations while retaining the umbrella, reuses
the existing intrinsic validation and proves an independent logical target.
It must preserve geometry exceptions, private-input/identity/focus behavior and
native lifecycle. This is a reviewable proposal; no code/build move is made here.

Boundary/fork checks pass; executable sources match tested #418 `68448975`.
Original quick/eight Clang/six GCC evidence is verified and reused, not rerun.
The map retains commands, source pins, new versus reused evidence and archive.
Main `3080687a` integrates qualified #416 with the exact reviewed `adc3ad29`
tree. #417 `0d1fd0a2` and #418 `7831326c` remain open and source-accepted;
smoke passed, native CPU CI remains in progress. This branch depends on #418.

#419 decision 7109569209 source-accepts this disposition and authorizes the
logical-header/geometry implementation above. The map retains its original
inspection pin and acceptance/files list. Do not peel more prepared orchestration
helpers merely to shrink the method. Complete accounting, native rollback/cleanup,
admission credit, GPU/concurrency and #324 remain separate; #75/#111/#123 stay held. All merges and
dependency integration remain maintainer-only.

## November 23, 2026 — private source-layout helper source-accepted

[#417 decision 7108110435](https://github.com/Human-Cognome-Project/human-cognome-project/pull/417#issuecomment-7108110435)
source-accepts `0d1fd0a2` and authorizes the prepared-specific unregistered graph
helper. #418 decision 7109138534 source-accepts the resulting `7831326c`.
Main `3080687a` integrates qualified #416. At that review #417/#418 had smoke
success and native CI pending; subsequent findings and current work are above.

The [implementation](../engine/docs/PREPARED-SOURCE-LAYOUT-HELPER.md) at tested
`68448975` moves only root/optional primary/i32-place construction and pointer
binding into a private helper in the same translation unit. It takes validated
`AdmissionBindings &` and returns `unique_ptr<SNode>`, with no Program, Runtime,
staging map, Harness or candidate owner. Source registration and guard assignment
remain immediately after the helper call, before unchanged Harness construction.
Preflight, request-copy semantics, shapes, pointer identity, ownership/drain,
bootstrap, publication/map transfer and ticks retain their original contract.

Inlining the helper reconstructs the entire parent file byte for byte. Quick CI,
eight Clang/six GCC CTests pass locally, with matching active results, native root
and retirement record sets, original refusal/retry/survivor histories, 132 phases
and 24,024 row/dylib observations against the verified before bundle. The
initial ordered-retirement audit and its random-UUID final-order diagnosis are
retained; comparisons exclude independent final Execution order without changing
any runtime assertion. The
[inspection decision](../engine/docs/PREPARED-SOURCE-LAYOUT.md) retains its source
and native-materialization-failure limit; no rollback improvement is claimed.

The extraction's authoritative GitHub CI remains pending. Complete accounting,
native rollback, cleanup, admission credit, GPU/concurrency and #324 remain
separate. Keep `complete=false` for
unmeasured resources; #75/#111/#123 remain held. All merges remain maintainer-only.

**Recipe-backed parent targets — integrated in #398:**
[Actual 72-byte rows, complete exports and pool phases](../engine/docs/PROJECTION-PARENT-TARGET-INDICES.md)
at tested `c63bf01d` is accepted in [review 7062570528](https://github.com/Human-Cognome-Project/human-cognome-project/pull/398#issuecomment-7062570528).
#396–#398 passed hosted native/smoke and were merged parent-first at
`f706f056` / `a1ac5250` / `c2b2d4d2`. Main's tree equals qualified `0ddb8b35`;
the nine post-test files are Markdown. Mixed-owner retained/peak reduction is
9,120 bytes with guard/output costs separate. Every merge remains maintainer work.

**Repeated membership target pins — 2026-11-19 (inspection accepted in #387):**
[Actual backing, source lifetime and proposal](../engine/docs/MEMBERSHIP-TARGET-PINS.md)
at `01b09c77` starts from accepted #386 `1c10f14c`. Returned live/catalogue/copy
rows retain 676 / 1,352 target-pin bytes for five full targets; one observed
representative per target occupies 424. Native one/four/three owners repeat one
full pin across 3 / 12 / 6 rows, requesting 267 / 1,068 / 534 bytes. Inline extent
is reported separately and achieved runtime saving is zero. Quick CI, membership
value/native suites, five Clang/three GCC hierarchy cases and both standalone
compiler suites pass: 4,922 checks, 36 target observations and 52 unchanged
factory/owner/export records. Context/full-revision refusal, exact work retry,
allocation/lifetime cleanup, native publication and ticks are preserved. #387
accepts one owning full pin per catalogue target and checked row indices; the
runtime follow-up above measures overhead and public copy/export lifetime.

At that source handoff main was `6dcf3fef`. Current main `0e3c0fdf` integrates
qualified #385/#386; #387's full hosted gate passed. Its integration and this
runtime review remain separate. Evidence is verified; merges stay maintainer work.

**Catalogue-owned membership study — 2026-11-19 (integrated in #386):**
[Numeric rows, explicit public values and net costs](../engine/docs/MEMBERSHIP-HEADER-IDENTITY.md)
at `e7733a8c` implements #385's accepted direction from `fc0e7f65`, including the
maintainer's combined #384 baseline. Private rows retain entry/path under one
owned study header; public count/index extraction materializes full owning keys.
Real owner retained/requested peaks fall 303 / 1,212 / 606 bytes; live/catalogue
factories fall 680 / 1,360. Export and ordinary catalogue copy costs are separate.
Quick CI, nine Clang/seven GCC CTests, thirteen Clang/eight GCC native cases and
GCC 11/13 standalone suites pass: 4,886 value checks, 34 actual comparisons,
27 owner observations and 872 export refusal/retry sites. Full study association,
detached/domain/weak lifetime, exact work/unwind, native publication and following
ticks remain qualified within that CPU scope. Raw evidence and reused before
source equivalence are verified. #386 passed hosted qualification and is
integrated at `0e3c0fdf`. #343's other candidates and #324 stay separate.

**Membership row study identity — 2026-11-19 (inspection accepted in #385):**
[Actual strings, inline extent, context/lifetime and proposal](../engine/docs/MEMBERSHIP-STUDY-IDENTITY.md)
at `47c97926` follows accepted combined #384 `4d4695ac`. Every row study equals
the catalogue's existing owned header. Public/bounded live output retains eight
duplicate study requests / 296 bytes; all-alternative output and ordinary copy
retain sixteen / 592. Native owners attribute 111 / 444 / 222 bytes separately
from inline UUID capacity. Production is unchanged and runtime saving is zero.
Quick CI, native membership value/physics suites, five Clang/three GCC hierarchy
cases and GCC 11/13 standalone suites pass: 4,527 value checks, twenty owner and
sixteen factory/copy observations. Context/key/text equivalence, foreign-study
refusal, exact work retry, source death and every copy/collector allocation
failure are retained. #385 accepted the private numeric-row/header and explicit
detached-value boundary; the runtime follow-up is above. No registry is introduced.

#384 is provisionally accepted in comment 7015927137, including the maintainer's
#383 reconciliation. Main `c961fe86` integrates #382; #384 combined native CI
remains pending after smoke success. Source-pinned raw evidence is verified,
new hosted CI is authoritative and all merge events remain with the maintainer.

Maintainer update (2026-11-19). #385/#386 passed hosted qualification and
landed on main `0e3c0fdf`. #387 at `a912e6a6` is provisionally accepted in review
7020608389; all twelve native and six smoke jobs passed. Its integration and the
new table runtime review/CI remain separate. Earlier entries preserve their
source-specific handoffs; all merges remain with the maintainer.

**Private owner recipe parents — 2026-11-19 (provisionally accepted in #384):**
[Pinned indices, actual net costs, lifetime and evidence](../engine/docs/EXCHANGE-RECIPE-PARENTS.md)
at `45ff81f3` follows #383 comment 7014581181 on accepted #382 `e7915da7`.
One strong exact recipe pin per private declaration supplies ordered parents
through validated recipe-local indices; public/value/domain copies detach.
Net retained/requested-peak reductions are 1,245 / 4,980 / 2,217 bytes including
pin/index overhead. Cumulative reductions differ where relocation adds setup
bytes. Equal-three setup work rises 444 units; detached value sizes also grow.
Quick CI, thirteen Clang/eight GCC native cases and GCC 11/13 standalone suites
pass: twelve actual comparisons, nine complete lifetime controls and existing
full owner budgets/unwind/native exchange/publication/following ticks. The failed
initial Clang value-replacement accounting control is preserved with its fix.
Review and new authoritative GitHub CI remain; all merges stay with the maintainer.

Main `952e1651` integrates #381. #382/#383 are provisionally accepted but unmerged;
this branch uses #382's runtime, independently of #383's inspection source.
Maintainer integration must adapt that inspection's private parent-copy observer
to `ExchangeOwnerAccess::contract_parents` and retain public/historical controls,
then qualify the combined tree. No integration merge is created here.

**Adoption-local validator — 2026-11-19 (provisionally accepted in #382):**
[Actual production reuse, invalidation, peak and evidence](../engine/docs/ADOPTION-LOCAL-VALIDATOR.md)
at `3d9424e4` implements #381's explicit authorization on `616a2987`. One existing
binding owns five buffers for the declaration loop, releases before spare/coordinator
setup, and performs full per-selection capture/validation on the shared setup meter.
Validity clears before all helper refusals, including pre-stage inventory bounds.
Actual cumulative requested-byte reductions are 129,840 / 86,560 for four/three
selections; retained/observed peaks remain 294,636 / 258,014 and one selection is
unchanged. Quick CI, thirteen Clang/eight GCC cases and twelve before/after fixture
comparisons pass. Twenty-seven production observations cover release ordering,
full facts/masks, 54 inventory refusals, exact retries and full owner/standalone
allocation/work/unwind/source/native publication/tick controls. Raw evidence and
both baseline binaries are verified. Maintainer comment 7013865241 accepts
continuation from `e7915da7`; its authoritative hosted gate remains separate.

At that original handoff, main `3e76bf1e` integrated #375–#380 and #381 awaited
integration. Current main `952e1651` supersedes that state. Older records retain
their source-specific evidence and all merges remain maintainer work.

**Adoption-validator reuse inspection — 2026-11-18 (accepted in #381):**
[Source-pinned costs, exact scratch replay and proposal](../engine/docs/ADOPTION-VALIDATOR-REUSE.md)
at `244ef0b0` starts independently from main `4bb937d8`. Actual adoption constructs
five capture buffers / 43,280 requested bytes for each selection. The existing
private binding replays fresh-reference facts and masks on one scratch allocation
set without recapture allocation. Four/three selections expose candidate cumulative
reductions of 129,840/86,560 bytes; neither retained-owner nor whole-peak saving is
implemented. Runtime saving is zero. Quick CI, four Clang/two GCC probe modes and
a full mixed-owner control pass: nineteen observed fixtures, forward/reverse
selection order, work/role refusal, exact retry, unchanged maps/native state and
complete domain/weak release. The authorized runtime follow-up above preserves
shared setup admission/full validation and measures actual owner interleaving,
failure and peak behavior; standalone and persistent bindings stay separate.
Source-pinned evidence is verified; authoritative GitHub CI remains pending.

At that initial handoff, main `4bb937d8` integrated #377/#378, while qualified #376
was on #375 (`f5076e72`) for combined checking. #379/#380 were accepted on reconciled
`8373ce08`/`2b53d0a8`. Main `3e76bf1e` now supersedes those pending states; this
inspection's original code/evidence is independent. All merges remain maintainer work.

**Contributor native C3 refresh metadata transport — 2026-11-18 (awaiting review):**
[Runtime change, actual traffic and shared-caller evidence](../engine/docs/NATIVE-REFRESH-METADATA-TRANSPORT.md)
at `6196eca8` follows #379's explicit authorization at `5b5fd4c2`. Only three
second metadata uploads become full reserved native copies. Host requests fall
8,816 bytes at H8 / 9,312 at H70, with completed native-copy request bytes reported
separately. Existing staging, semantic/remapped metadata, transaction/work rules,
allocations, bindings and numerical kernels are preserved. Quick CI, nine Clang
and five GCC CTests plus fifteen shared cases pass, including 36 refresh
observations, 30 refresh fault/guard controls and 24 shared commits through actual
bootstrap/admission/atomic exchange. Exact padding/u64, recycled claims,
survivor/retirement, healthy retry, late failure and following ticks are checked.
This is stacked on accepted but unmerged #379. Runtime review and authoritative
GitHub CI remain pending; all integration stays with the maintainer.

**C3 refresh transport inspection — 2026-11-18 (provisionally accepted in #379):**
[Source-pinned measurement and narrow native-copy proposal](../engine/docs/REFRESH-METADATA-TRANSPORT.md)
at `9043bcb8`, independently based on main `22ea6d55`, identifies three identical
candidate/commit inputs: 8,816 bytes at H8 and 9,312 at H70. Quick CI, five Clang
and three GCC suites pass, including 36 actual refresh/native scratch comparisons
and existing refresh regressions. Runtime at that inspection source is unchanged;
achieved saving is zero. The authorized runtime follow-up is recorded above,
covering bootstrap/generated admission/atomic exchange and preserving failure,
full padding, exact u64, generation, history and retry behavior. Authoritative
GitHub CI and all maintainer integration remain separate gates.

Provisionally accepted #375–#378 remain open at this handoff, including the
retained prepared witness and private bootstrap plan retirement. Their evidence
and pending gates remain on those branches; this independent inspection has no
code dependency on them. Older entries retain their source-specific status.

**Contributor retained positive preset — 2026-11-18 (provisionally accepted; hosted CI pending):**
[Actual acquired pins, native claims, tick and release](../engine/docs/RETAINED-POSITIVE-CAPTURE.md)
at `e86b588e` follows #375's provisional decision, comment 6989241451. Separate
`prepared-retained-english-pair` preserves the four membership targets/NULL naming
masses, reviewed six-comparison chain, ParentValue focus and finite budgets.
Quick CI, seven Clang and four GCC suites pass. The actual retained producer
acquires eight exact warm pins, exposes both full body claims/all six comparison
identities, completes tick 1 and releases its lease; cold fingerprints match.
The old refusal and populated-warm preservation controls pass. Hosted database
CI now runs both cases on separate fresh stores; authoritative results remain
pending. Ten zero responses keep #324 open. Main `22ea6d55` includes #374; this
slice is stacked on reviewed #375 `eea1314b`. #376 review 6990227900 provisionally
accepts `9fbf11ac`; the requested wording correction attributes populated-store
refusal to the acceptance wrapper and freshness to the direct caller's precondition.
All merges remain maintainer work.
Earlier entries below retain their historical evidence/status.

**Contributor retained membership decision — 2026-11-18 (awaiting review):**
[Explicit comparison/focus/resource proposal and executable evidence](../engine/docs/RETAINED-MEMBERSHIP-DECISION.md)
at `9d9d491f` follows #374 comment 6985194174. Read-only traversal of the verified
retained source finds four unique targets: Alphabet, English, Germanic and
Indo-European. The two direct paths form a diamond; inherited memberships dedup
per occurrence. All four source naming masses remain NULL.

Propose a separate explicit six-node qualification chain, retaining the current
ParentValue focus and 52-bit precision. Raise Fields/Nodes/Levels to 6 and Links
to 5, with other finite profile bounds retained and scratch recomputed. Existing
coverage requires a complete rooted tree: omission, independent roots and
overlapping full-cohort forks reject. Equal-cohort ancestors give zero
complement response, so this decision does not establish independent category
forces or #324's structural/nonstructural distinction.

Quick CI, six Clang and three GCC suites pass. Six new fixture modes expose two
full native body claims, six comparison identities, twelve participation rows,
one combined bootstrap and a following tick; actual retained ticking stays
unqualified. Production profiles, runtime, database/common code and workflows
are unchanged. Review the decision before adding the separate retained preset;
preserve #374's existing refusal case, source pins/unknown masses and privacy.
Main `66edfb18` integrates #372/#373. #374 is provisionally accepted at `03e2a6e9`
with its final CI separate; this witness uses current-main APIs and introduces
no source dependency on its unmerged transport scripts. All merges remain with
the maintainer. Earlier handoffs below retain their historical scope/status.

**Private bootstrap consumption — 2026-11-18 (integrated in #378):**
[Publication boundary, actual before/after and evidence](../engine/docs/PREPARED-BOOTSTRAP-CONSUMPTION.md)
at `9568f7e9` implements #377 review 6990952403 on reviewed `0302c527`.
After final native claim/source-mass verification, the owner moves typed rows
and retires its private replay plan. Published loans retain the composed source,
full claims and checked native exact ledger; standalone plans remain complete.
Actual owner-domain retained requests fall 3966→1521 / 4870→1741 bytes; replacement
headers and setup peak rise by 64 bytes. Quick CI, 17 Clang and seven GCC suites
pass. Final probe-only scoping `14ff61f9` passes Clang/GCC and matching historical
comparisons with unchanged runtime. No database/GPU execution is claimed.
The maintainer integrated #377/#378 as main `4bb937d8`; the local metrics above
retain their exact historical source. All merges remain maintainer work.

**Prepared-plan lifetime inspection — 2026-11-18 (integrated in #377):**
[Ownership trace, measured backing and private consumption proposal](../engine/docs/PREPARED-PLAN-LIFETIME.md)
at `b07adf29` starts from main `22ea6d55`, independently of open #375/#376.
Six bootstrap buffers retain 1812/2496 requested bytes through a native tick in
aggregate/parts fixtures; these are candidates, with achieved saving zero.
Published body reports still read command-table exact mass. The proposal must
preserve full source/typed mappings, current native claims and standalone plan
lifetime before retiring private bootstrap backing. Quick CI, six Clang and three
GCC suites pass, including twelve fixture observations and complete measured
release. Runtime at the inspection source is unchanged; the authorized #378
implementation is now integrated above. #324, full accounting and GPU stay separate.

**Hosted transport correction for #374 — 2026-11-18:** Corrected source
`65b502e9` clears the container `LD_LIBRARY_PATH` and scopes the matching loader/
`--library-path` to the staged native executable. An awk dependency check fails
closed without rg. Local transport regression and both restored-defect controls
pass; the retained probe/runtime are unchanged. Hosted native build and
[native-database job 134949499123](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/44341840215/job/134949499123)
pass. Downloaded artifact `14447427435` was inspected: actual membership
refusal, warm `2|0|0|0|0 → 2|2|0|0|0`, zero publications/leases and unchanged cold
fingerprints. The test-merge tree matches the corrected source exactly.
The earlier hosted delivery failure is corrected for this scope; full native
matrix/review gates remain separate, and all merges remain with the maintainer.
A retained C3 completed tick is still unqualified; no membership policy changed.

**Contributor actual retained-source qualification — 2026-11-18 (awaiting review):**
[Source-backed refusal, exact mismatch and CI witness](../engine/docs/RETAINED-PREPARED-QUALIFICATION.md)
at `8fa4dbb1` follows #373 review 5959051551. The actual opt-in executable
runs against isolated PostgreSQL restores of both hash-verified 2026-10-13
payloads and a fresh, explicitly migrated v2 warm store. English A has memberships
`02.00.00.00.00` (English) and `02.00.00.00.01` (Alphabet (en)), both with NULL
whole mass. The profile refuses its unsupported membership comparison choices.
Source records are preserved; no recipe publication/pin acquisition, native
claims/comparisons/generation or completed tick is reached. A lease release is
not applicable. This is a verified refusal, with retained C3 completion still open.

The canonical probe, populated-warm preflight refusal/policy preservation, complete
cold before/after fingerprints, shell checks and hosted orchestration contracts
pass locally. Existing database CI now runs this explicit negative case through
the actual executable and retains its qualification JSON/logs; Docker delivery
remains a hosted check. Runtime/fork/database implementations are unchanged.
Corrected #373 `0e2add68` restores the fresh, dedicated qualification-store rule
for both profiles; ownership/schema alone do not justify persistent binding-policy
updates. #371 is maintainer-integrated as main `bf47b2ae`; this slice is stacked
on corrected #373 with remaining hosted gates distinct. All merges remain with
the maintainer. Next: explicit membership topology/focus/resource decision,
preserving NULL/unknown mass and both source memberships, then an actual retained
source-to-tick/lease-release witness. #324 and wider accounting remain separate.

**Contributor opt-in retained prepared capture — 2026-11-18 (awaiting review):**
[Input trace, profile, acquisition blocker and evidence](../engine/docs/RETAINED-PREPARED-CAPTURE.md)
at `3999550e` follows #372 review 5958354207. The existing retained producer now
offers `--study prepared-english-pair`: two explicit English aggregates with
caller-selected comparisons, intrinsics, focus and bounded resources. It publishes/
acquires shared v2, reuses `submit_prepared`, native ticks and the existing observer.
Default v1 capture remains. Actual claims, completed tick and acquired source pins
are captured; no detached report supplies admission inputs or comparison policy.

Quick CI, eight Clang suites and four GCC suites pass. Six new profile modes
preserve exact fixture pins, expose two actual native claims and complete a
nonzero-dt prepared tick plus a following legacy tick. Evidence is **synthetic
source only**. Genuine acquisition remains blocked: all three connection settings
are absent, service `hcp-core` is undefined and PostgreSQL is down. No retained
store was changed or schema migrated. Acquire matching read-only sources and an
owned warm v2 store before claiming a retained source-to-tick witness; unsupported
membership/construction choices need explicit review.

#371's native 44306271650 and smoke 44306271701 passed; it remains open for
maintainer integration. #372 is provisionally accepted for continued work at
`3ea13f0e`, with native 44320901936 still pending at this handoff. This slice is
stacked on that source. All merge events are maintainer operations. The earlier
contributor entries below retain their historical evidence/status; this entry
records the current disposition. Full retained execution, broader accounting,
general prepared revisions, refresh transport and #324 remain separate.

**Contributor explicit prepared active submission — 2026-11-18 (awaiting review):**
[Operation, ownership, supported inputs and evidence](../engine/docs/ACTIVE-PREPARED-SUBMISSION.md)
at `ae9b6485` implements #371 review 5956829592. ActiveSession now has an
explicit shared-v2/f64 submission taking a pinned source, caller comparison/
intrinsic/focus/resource choices and pointer-free layout declarations. The session
provisions Program-owned layout/Harness, delegates prepare/combined bootstrap,
and publishes an authorized handle only after success. The owner, Harness and
Runtime teardown order is explicit. Legacy v1 paths remain; no standalone C3
installer or viewport-derived policy is added. Core/viewport reports share one
claim metadata builder and use current native physical values.

Quick CI, 13 scoped Clang suites and four GCC suites pass. Six new-entry modes
cover 12 successful aggregate/parts submissions, early unsupported/scratch
refusal, placement/plan retry, healthy prior executions, actual claims, source
lifetime, authorization and following native ticks. Native kernels/fork/common/
database/workflows are unchanged. Setup/reporting allocate; metadata reservation
and native capacity are separate, with no full accounting or retained-DB claim.
#370 passed native/smoke and is integrated as main `15299964`; #371 is retargeted
to main and its native workflow 44306271650 remains pending. Merge `718e79a0`
preserves qualified main with the exact tested source tree. Review/authoritative
hosted gates remain separate. Retained-source acquisition/client use can follow
once matching sources and explicit choices are available; refresh transport,
general prepared revisions and #324 remain separate.

**Contributor retained-study/C3 handoff inspection — 2026-11-18 (awaiting review):**
[Source trace, focused witness and first missing operation](../engine/docs/RETAINED-C3-HANDOFF.md)
at `ff27ecac` follows #370 review 5956165492. Main remains `2c7ec4d0`;
normal merge `543cfbf4` explicitly carries provisionally accepted #370 `eee4ef07`,
whose native hosted gate is still separate. The retained capture adapter uses v1
normalization and legacy ActiveSession/FixedStudy, with C3 intent unavailable.
Bounded v2 PreparedStudyOwner already seals source, bootstraps native C3 through
combined admission and publishes actual claim maps. It does not call the standalone
initial installer optimized in #370. No duplicate native installer is required.

The first missing retained entry is an explicit prepared request/context lifetime
handoff with caller-supplied supported comparisons, intrinsics, focus and resources.
Review that boundary before runtime implementation; do not infer it from a detached
report or add Analyst policy. Quick CI, four Clang worker/path CTests and two GCC
probes pass: six flat/refusal traces and 12 aggregate/parts prepared traces retain
source pins, actual handle mapping, authorization/currentness and completed ticks.
The saved study's 16 paths/notations/masses are reproduced with fixtures; byte IDs
remain synthetic. No current DB reacquisition, numeric replay or full retained-C3
execution is claimed. Production equals #370. Hosted CI is authoritative; dependency
and this inspection's gates remain distinct. Refresh transport and #324 stay separate.

**Contributor native initial C3 seed transport — 2026-11-18 (awaiting review):**
[Implementation, actual before/after transfers and controls](../engine/docs/NATIVE-HIERARCHY-SEED-TRANSPORT.md)
at `98da1f2f`, based on integrated main `2c7ec4d0`, implements #369 review
5955551516. Synchronous private descriptor/native-copy access shares the full
observation/currentness guard. Initial installation clears actual native bank
storage, then copies the active published XYZ/mass prefix into both banks.
Public inspection and all source/structural/work/publication/failure checks remain.
At H=70, actual readback drops 4,448→248 bytes and upload 76,928→72,448:
8,680 fewer host-transfer bytes. The 4,480 native zero writes and 192 copy-request
bytes for three nodes are separately measured, not claimed as free or retained
memory/latency savings.

Quick CI, all 16 scoped Clang suites (four full C3 and four seed modes included),
dirty refresh, two GCC seed probes, four GCC controls and four GCC public suites
pass. The 18 fixture comparisons retain Q31/both-bank/source-padding/dirty-native-
destination controls, exact/short work and healthy retry, 21 provenance refusals,
public inspection, 16 following owner ticks and injected copy/final-sync unreadiness.
Historical binaries were actually rerun for before/after totals. Review this
runtime change and reconcile authoritative GitHub CI before integration. Subsequent
bounded inspection under #343 should use actual owner/lifetime and native cost
evidence. Refresh transport, reservations, validator/capture reuse and #324 remain
separate; CPU passes do not qualify CUDA execution.

**Maintainer integration of #369 (2026-11-18)**

[Review 5955551516](https://github.com/Human-Cognome-Project/human-cognome-project/pull/369#pullrequestreview-5955551516) accepts the C3 seed transport inspection at `473807bb`. All 12 native jobs and smoke passed, including the four seed transport cases and 185 regression passes. Main `22273dd2` also passed native and smoke. The three-node H=70 fixture identifies 4,200 additional host readback bytes and 4,480 seed upload bytes during installation. The CPU scratch witness reproduces the two banks using eight active-prefix copies totaling 192 bytes.

The coding agent can implement native seed transport for initial C3 installation. Preserve currentness, public inspection, work and source validation, publication and failure semantics. Prove inactive destination rows on actual storage with a dirty-destination control, retain both-bank Q31 and tick-history checks, and measure all actual transfers including initialization. Refresh and reservation changes remain separate. See the linked review for the acceptance scope.

**Contributor hierarchy seed transport inspection — 2026-11-17 (awaiting review):**
[Owner/lifetime trace, actual transfers and native-copy proposal](../engine/docs/HIERARCHY-SEED-TRANSPORT.md)
at `c2c553c1` completes the inspection requested by #368 review 5949686979,
starting from integrated main `22273dd2`. Installation reads full reserved centroid
values/validity to the host, then uploads two live seed banks. At H=70 its actual
readback is 4,448 bytes versus 248 reported; the extra 4,200 inspection bytes are
outside that result. Seed upload adds 4,480 reported bytes. Existing Taichi
intra-device copies reproduce the actual seed bit for bit using eight active
slices (192 bytes for three nodes), with Q31 and poisoned-padding controls.
This is isolated scratch evidence, not an implemented transport saving.

Quick CI, four Clang CTests, two GCC probes (18 fixture observations) and eight
existing basic/publication case runs pass. Production/fork/workflows are unchanged;
failed development controls are retained. Review the bounded proposal before
replacing runtime transport; preserve descriptor/source/currentness validation,
public inspection, zero inactive slots and publication/failure behavior. No full
local regression or GPU qualification is claimed. GitHub CI is authoritative;
review/hosted checks remain pending. Validator reuse, capture-buffer resizing,
refresh slot transport, broader accounting and #324 remain separate.

**Maintainer integration of #366, #367 and #368 (2026-11-17)**

This merge integrates the reviewed heads `dc0854aa`, `d49e6329` and `80b52d34`. All three passed their hosted workflows. [Review 5949686979](https://github.com/Human-Cognome-Project/human-cognome-project/pull/368#pullrequestreview-5949686979) accepts direct capture from the owner's prepaid initial maps. On #368 all 12 native jobs and smoke passed, including 181 regression tests and database verification with 24 addressed reads and zero private reads. Contributor-local comparisons report 48,369 / 205,000 / 149,169 fewer cumulative requested bytes for one/four/three selections. Retained size and whole-adoption peak stayed the same in those fixtures.

The coding agent can proceed under #343 with one bounded inspection of a remaining duplicated structural responsibility. Identify the owner and lifetime, check existing Taichi support, and measure the actual path before proposing a runtime change. Validator reuse and capture-buffer resizing remain separate decisions.

**Contributor prepaid-map adoption capture — 2026-11-17 (awaiting review):**
[Implementation, bounds and actual before/after evidence](../engine/docs/ADOPTION-SOURCE-CAPTURE.md)
at `da083031` implements the private adoption change authorized by #367 review
5948664040. Each temporary receives the owner's single prepaid map snapshots
synchronously through a required shared setup meter. Its independent five
capture/mask buffers and all typed key/pin/direction/native/ledger/currentness
checks remain. Checked reservation sums and inventory bounds are preserved.
No map loan escapes construction; standalone value constructors remain owned.
Initial prepayment, retained candidates and the native transaction are unchanged.

Actual whole-owner construction removes 578 / 2,444 / 1,779 allocations and
48,369 / 205,000 / 149,169 cumulative requested bytes in the one/four/three-selection
fixtures. Setup work reduces by 84,895 / 377,396 / 267,927 units. Retained bytes
and observed whole-adoption peaks stay 242,404 / 294,636 / 258,014. Each temporary
retains only its 43,280 capture-buffer bytes; candidate backing stays separate.
No retained-memory or equal whole-peak saving is claimed.

Quick CI, all 48 owner mode runs, 12 standalone lifetime/exchange cases and four
new request probes pass. Historical binaries execute both before/after probes;
source-fact/mask, zero/short/exact work, independent field-bound, all owner
allocation/budget/unwind, retry, faults 7/8, survivor and following-tick controls
remain. Object extents are unchanged; two const-map arguments replace vector
references without a stored view. Local evidence remains contributor-reported.

Main `8c3d0b93` and provisional #367 `d49e6329` (including #366 `dc0854aa`)
are preserved in normal merge `7029c078`. #366 native run 44193455273 now passes; #367 native 44203059956 remains
pending in the retained snapshot. Their integration and this head's review/CI
remain separate; GitHub CI is authoritative.
Review this implementation and reconcile provisional dependency/head gates
before integration. Further work should inspect another concrete duplicated
association through its owner/lifetime and measured cost. Capture-buffer reuse/
shrinking, indexed guards, collision policy, catalogue/mixed revisions, broader
producer adoption, full accounting and #324 remain separate; held #75/#111/#123
unchanged.

**Contributor temporary adoption-binding inspection — 2026-11-17 (awaiting review):**
[Measured constructor cost, source facts and lifetime](../engine/docs/ADOPTION-BINDING-COST.md)
at `8972cd49` completes #366 review 5948024253's inspection-only scope.
Each selection's real adoption requests match the exact stack constructor's
complete allocation/release sequence. Per temporary: 90,460 bytes survive
constructor locals (47,180 owned maps + 43,280 capture buffers); local scratch
adds 1,189–4,070 requested bytes. All backing dies at that selection's iteration
end. Cumulative temporary setup requests are 91,649 / 378,120 / 279,009 bytes
for the one/four/three-selection fixtures, not retained savings or simultaneous
whole-owner peaks. Constructor work, full masses/handles/ledger/masks and
generation checks are measured separately from retained candidate backing.

Quick CI, four three-fixture Clang/GCC probe runs and six full changed owner
cases pass, with original refusal/allocation/work/retry/publication/tick controls
enabled. Independent native-fact, selected-domain, candidate-buffer and final
weak/bootstrap cleanup assertions pass. Production is byte-identical to
provisionally accepted #366; no runtime change or full baseline rerun.

Main `8c3d0b93` integrates #364/#365. Normal merge `266bdd8b` preserves that
main and #366 `dc0854aa`, including both current maintainer handoffs.
#366 smoke/warm passed; native run 44193455273 remains pending in the
retained handoff snapshot. This inspection's review/hosted gates are separate.
No duplicate workflow was dispatched. Local evidence remains contributor-reported; GitHub CI is authoritative.

Review the bounded proposal to feed these private validators from already copied
owner maps synchronously, keeping independent capture facts, standalone owned
adapters and every source/role/pin/work/currentness check. This inspection does
not authorize implementation. Initial snapshot prepayment, retained candidates,
indexed guards, collision policy, catalogue/mixed revisions, broader adoption,
full accounting and #324 remain separate. Held #75/#111/#123 unchanged.

**Maintainer integration of #364 and #365 and review of #366 (2026-11-17)**

This merge integrates reviewed #365 `80922b92`, including reviewed #364 `45d30de3`. Hosted native runs 44166963726 and 44177130927, smoke and warm passed on their respective heads. #364 shares the detached immutable recipe within one owner. #365 measures the persistent binding's duplicate map backing.

[Review 5948024253](https://github.com/Human-Cognome-Project/human-cognome-project/pull/366#pullrequestreview-5948024253) provisionally accepts #366 `dc0854aa`. The owner reads current associations synchronously and publishes the resolved candidate directly. Local fixtures report 47,180 fewer retained requested bytes and 562 fewer allocations per owner. Ten Markdown files separate the head from tested source `4f74ad11`. Hosted smoke and warm passed. Reconcile native run 44193455273 before integrating #366.

The next authorized work is inspection and measurement of the per-selection temporary validation binding during owner adoption. Attribute construction work, temporary peak, lifetime, source associations and captured validation facts separately from retained candidate backing before proposing any runtime change.

**Contributor direct owner-map publication — 2026-11-17 (awaiting review):**
[Implementation and source-pinned evidence](../engine/docs/EXCHANGE-OWNER-SOURCE-MAPS.md)
at `4f74ad11` implements the removal explicitly authorized by #365 review
5946869103. The private owner passes current maps synchronously by const argument
for capture/commands/precommit validation; its independent candidate publishes
directly after source access ends. No stored loan, new registry or wrapper.
Captured masses/handles/edges/masks, full typed key/pin/claim/source/ledger checks,
actual-inventory work, standalone ownership and stale-generation authority remain.
Four stores have backing; six embedded headers and object extents remain.
Actual whole-owner retained/scoped-peak reduction is 47,180 requested bytes and
562 construction allocations in each one/four/three-selection fixture. Initial
input prepayment and temporary adoption validation bindings are unchanged.

Quick CI, 16 Clang/eight GCC native CTests, all 48 owner and all 48 standalone
exchange mode runs, and both compilers' before/after request/lifetime probes pass.
Every allocation/admission/work boundary, exact/one-short retry, mixed/equal and
both-direction publication, survivors, stale/foreign/wrong-role refusal,
postclaim faults 7/8 and following ticks remain covered. Local evidence is
contributor-reported; authoritative hosted CI and implementation review remain
pending. This supersedes the historical six-store description below.

Main `068fe63a`, accepted #365 `80922b92` and its accepted #364 dependency
`45d30de3` are preserved by normal merge `bd4d1658`. GitHub reports native workflows
44166963726 (#364) and 44177130927 (#365) completed successfully. Both PRs
remain open at handoff; integration and this implementation's own hosted gates
remain separate. No duplicate workflow was dispatched.
Review this implementation and reconcile hosted/dependency gates before
integration. After review, inspect the remaining temporary adoption bindings as
a separate measured surface before proposing another removal. Indexed guards,
collision policy, catalogue/mixed revisions, broader adoption, full accounting
and #324 remain separate. Held #75/#111/#123 unchanged.

**Contributor binding-map inspection — 2026-11-17 (awaiting review):**
[Measured retained source maps and publication lifetime](../engine/docs/EXCHANGE-BINDING-MAP-COST.md)
at `120658ca` selects the private binding's map pair as an intermediate copy of
the owner's current logical/native associations. Actual backing is 47,180 requested
bytes / 562 allocations per pair in all three fixtures; embedded headers overlap
the binding object. Current source, captured participation facts and candidate
publication have distinct lifetimes. New before/after controls prove the existing
three-way rotation, complete historical values, actual current claims, coherent
generation and stale captured authority through 160 publications/following ticks.

After review, the bounded proposal is synchronous private access to the current
owner maps during capture/commands/precommit validation, followed by direct
candidate-to-owner publication. Preserve standalone owned maps, all captured
validation data, full key/pin/claim/work checks, refusal/retry and postclaim unready
semantics. Loans end before map mutation. No replacement registry/wrapper or new
native indexed guard is proposed; no runtime removal or savings is implemented.

Quick CI, four dedicated three-fixture Clang/GCC probes and six full owner cases
pass. Runtime source matches #364 exactly. Main `068fe63a` and reviewed unmerged
#364 `45d30de3` are preserved in `d2e599c1`; its native 44166963726 still has
regression shards 2/3/4 pending, with build/database/standalone/all compiler jobs
and shard 1 passed, plus smoke/warm. Review this concrete inspection/proposal and
reconcile hosted/dependency gates before runtime implementation/integration.
Local evidence remains contributor-reported. Indexed guards, catalogue/mixed
revisions, broader producers, combined accounting and #324 remain separate;
held #75/#111/#123 are unchanged.

**Maintainer #363 integration / #364 review — 2026-11-17 (supersedes older status below):** #363 `553834c620a0e45648eabd97b729b9e5f95f13d2` is integrated by this merge, preserving prior main and dependency ancestry. Review 5944572189 stands. All 12 native jobs 44149675384 and smoke 44149675364 passed; independently inspected 181 regression passes and database addressed_reads=24/private_reads=0. Main c63a1c24 combined smoke/native 44151992799/44151992824 passed. This merge differs from qualified #363 only in these two reconciled handoffs; combined main CI is separate.

#364 `45d30de3063724925953e88b2f87efe2b03c3e12` is source-accepted in review 5945881346, not integrated. Explicit private OwnerSpare construction shares one detached immutable owner recipe; public/domain copies, including equal-domain copies, remain independent. Copy assignment stages a full replacement in the destination domain, moves transfer ownership through noexcept construction, and moved-from recipe access refuses. Live exposure/occurrence/input/parent state, semantic pins, native claims/generation/candidate/publication ownership remain separate and unchanged. Initial snapshot representation, spare copy/inspection work and census follow actual sharing. Named-member staging repairs in public projection creation and v1 warm validation preserve values/rules while repairing qualification-discovered unwind failures.

Independent visitors and added public/domain construction/assignment failure sweeps cover partial-copy cleanup, destination preservation, same-domain/self/move operations, source death and shared/weak/domain/bootstrap lifetime. Reported whole-owner retained savings 26,191/28,515/26,963 requested bytes include changed projection extent and shared payload/control block; body/capacity/request figures overlap and are not additive. Local historical binaries, failed/partial evidence and final compiler/worker matrix remain contributor-reported. Tested 6be856c7 differs from head only in eight Markdown files.

#364 smoke 44166963681, warm toolbox 44166963600 and hosted standalone four-test projection suite passed; native build/matrix 44166963726 remains pending. Reconcile hosted gates before integration; no duplicate workflow dispatch. Next bounded inspection may identify another concrete duplicated association or structural responsibility, establish owner/lifetime and native overlap, and measure a simplification. Taichi handles structure; HCP owns meaning. Indexed guards, catalogue/mixed revisions, broader producer adoption, full accounting and #324 remain separate. Held #75/#111/#123 unchanged.

**Contributor owner-local recipe sharing — 2026-11-17 (awaiting review):**
[Implementation and source-pinned evidence](../engine/docs/EXCHANGE-RECIPE-SHARING.md)
at `6be856c7` implements the explicit private owner-spare path authorized by
#363 review 5944572189. One detached complete const Bundle now serves both
views; public/domain copies and assignment retain independent values and
allocator selection. Live exposures/activity, input state, parent pools, maps,
claims, membership, generation and publication retain their separate ownership.
Snapshot, spare-copy work, census and independent request visitors are coordinated.
Measured whole-owner retained reductions are 26,191 / 28,515 / 26,963 bytes,
including headers/coallocation, with complete strong/weak/domain teardown.

Quick CI, 16 Clang/eight GCC CTests, both standalone four-test suites, all 48
owner mode runs, eight standalone exchange cases and both six-test warm
compatibility suites pass. v1/v2 construction/copy/assignment/move, all C++
allocation failures, every reservation boundary,
exact/one-short retry, source death, equal/mixed alternatives, repeated forward/
back publication and following ticks are covered. GCC partial-initialization
and equal-domain move-accounting failures found during development are fixed
and retained with the local evidence; local qualification is contributor-reported.

Main `c63a1c24` (integrated #362) and reviewed unmerged #363 `553834c6` are
preserved in normal merge `7550839e`. Review this implementation and reconcile
its authoritative hosted gates before integration. #363 now passes all 12
native jobs (44149675384) and smoke (44149675364); its integration is separate.
Further work should select another concrete duplicated association through its
actual owner/lifetime and native overlap; indexed guards, catalogue/mixed
revisions, broader producers, combined accounting and #324 remain separate.
Held #75/#111/#123 are unchanged.

**Maintainer #362 integration / #363 review — 2026-11-17 (supersedes older status below):** #362 `2cdf2ea8072f775b246e25fe18a6723329441b5c` is integrated by this merge, preserving prior main and dependency ancestry. Review 5943526107 stands. All 12 native jobs in 44137874103 and smoke 44137874131 passed; independently inspected 181 regression passes and database addressed_reads=24/private_reads=0. Main ad38b6cd combined smoke/native 44139457522/44139457378 passed. This merge differs from qualified #362 only in these two reconciled handoffs; combined main CI is separate.

#363 `553834c620a0e45648eabd97b729b9e5f95f13d2` is source-accepted in review 5944572189, not integrated. Production is unchanged relative to #362; six test and six Markdown files differ. Tested ac4ab9cf differs only in six Markdown files. Actual owner-adoption inspection attributes separate equal recipe families in committed/spare views, verifies full values after caller-source death, independent live exposures, no-allocation reads/staging and final domain/bootstrap release. Default owner paths retain original guards. The 25,735–28,059 requested bytes per recipe family are candidate costs, not implemented savings; embedded headers overlap projection allocation. Local archives remain contributor-reported.

Next bounded implementation is authorized without another planning round: share one owner-owned immutable Bundle between that owner's two views through an explicit private spare-construction path. Initial adoption detaches from caller storage; public value and explicit domain copies retain independent values, allocator selection, source-death behavior and exception cleanup. Equal domains/outer pins do not authorize sharing. Preserve const access and complete semantic contents; keep live exposures, occurrence activity, parent pools, handoff state, maps, claims, generations and publication independently owned. No cross-owner/revision deduplication, global registry or generic wrapper. Coordinate constructors/copy/move/assignment, admission inspection/snapshot/copy-work accounting, retained census and independent visitors. Count shared identity once; remove only eliminated operations/backing and retain full-pin/association/live-state validation. Measure whole-owner before/after including projection extent, payload/control block, domain/weak lifetime and temporary peak. Qualify v1/v2 public/selected-domain copies and assignment/move, every allocation-failure/partial-copy unwind boundary, exact/one-short work/bytes, source/owner death, retry, mixed/equal alternatives, forward/back publication and following ticks across compiler/worker paths.

#363 smoke 44149675364 and native build/database/standalone four-test suite passed; remaining matrix 44149675384 is pending. Reconcile hosted gates before integration; no duplicate CI dispatch. Taichi handles structure; HCP owns meaning. Indexed guards, catalogue/mixed revisions, broader producer adoption, full accounting and #324 remain separate. Held #75/#111/#123 unchanged.

**Maintainer #361 integration / #362 review — 2026-11-17 (supersedes older status below):** #361 `71d0c80ded11181645037f8d9b4f38524aaee556` is integrated by this merge, preserving prior main and dependency ancestry. Review 5942373407 stands. All 12 native jobs in 44124840860 and smoke 44124840948 passed; independently inspected 181 regression passes and database addressed_reads=24/private_reads=0. Main 3fd1936e combined smoke/native 44126195388/44126195333 passed. This merge differs from qualified #361 only in these two reconciled handoffs; its combined main CI is separate.

#362 `2cdf2ea8072f775b246e25fe18a6723329441b5c` is source-accepted in review 5943526107, not integrated. One complete immutable payload per exact selected owner replaces separate forward/reverse graphs. The existing binding carries explicit target, used coherently by capture and incoming commands. Full owner/target/current exposure, pins/ordered parents, native claims, candidate maps, membership, generation/readiness and atomic publication remain; standalone one-way semantics remain intact. Capture prepays its added current-exposure lookup. Failed preparation invalidates pending authority. Census and charges track actual removed storage/copy/table work. No cross-owner/revision sharing or new registry/wrapper.

Equal-row/equal-mass native controls exercise 16 forward/back publications, explicit-role refusal, one-short/exact retry and following ticks; shared/weak/domain/bootstrap lifetime and distinct-owner identity remain checked. Contributor-reported whole-owner retained reductions of 2,998/11,992 requested bytes include table/coallocation effects; capacity measurements are distinct. Local historical binaries, 48-run compiler/worker/path/unroll matrix and archives remain contributor-reported. Tested faa7fc8e differs from final head only in eight Markdown files and one historical test comment.

#362 smoke 44137874131 and native build/database/standalone four-test suite passed; remaining regression/compiler matrix 44137874103 is pending. Reconcile hosted gates before integration; no duplicate workflow dispatch. Next bounded inspection may select another concrete duplicated association or structural responsibility, establish owner/lifetime and actual native overlap, and measure a simplification. Taichi handles structure; HCP owns meaning. Indexed guards, catalogue/mixed revisions, broader producer adoption, full accounting and #324 remain separately scoped. Held #75/#111/#123 unchanged.

**Maintainer #360 integration / #361 review — 2026-11-17 (supersedes older status below):** #360 `444594ed12e0910623c2a7145fa6b45dec58e6cd` is integrated by this merge, preserving prior main and its full ancestry. Review 5941694377 stands. Smoke 44109255302 and all 12 native jobs in 44109254971 passed; independently inspected the combined 181 regression passes, standalone four-test suite and database addressed_reads=24/private_reads=0. This merge differs from qualified #360 only in these two status handoffs. Prior main 45b5cf07 smoke passed; its combined native 44118550566 remains running at inspection.

#361 `71d0c80ded11181645037f8d9b4f38524aaee556` is source-accepted in review 5942373407, not integrated. It changes only the recipe test and five Markdown files relative to #360; tested 657d0d87 differs from head only in those five Markdown files. The actual private reverse copy/shared-allocation witness attributes 2,046–6,304 requested bytes across three fixtures. Complete pins/source/parent order, distinct buffers/domains, explicit opposite roles even at equal cardinality, detached aliases and final weak/domain release are checked. Candidate costs are not realized whole-owner savings; local archives remain contributor-reported.

Next bounded implementation is authorized without another planning round: one immutable payload per exact selected owner, explicit operation target/role in the existing private binding, coordinated owner selection/capture/coordinator/census. Check full owner and current committed exposure before staging, keep both readers on the same role and invalidate pending intent on refusal/retry. Preserve standalone one-way contract semantics, full pins/revisions/ordered parents, repeated contributions, both alternatives, native claims, catalogue, generation/readiness, current/candidate maps and atomic publication. No cross-owner/revision sharing, cardinality-derived direction or generic wrapper/registry. Remove only actual reverse graph construction/copy/retention charges; retain source/pin/association/direction validation. Measure actual owner before/after including binding padding, table capacity, coallocation and shared census identity. Exercise repeated forward/back publication, mixed initial exposures, equal-sized alternatives, stale/foreign/nested/same-target refusal, exact/one-short work/bytes, allocation unwind, retry, detached/shared/weak lifetime and following ticks across worker/compiler paths.

#361 smoke 44124840948 and native build/standalone four-test projection suite passed; remaining matrix 44124840860 is pending. Reconcile hosted qualification before integration; no duplicate workflow dispatch. Taichi handles structure; HCP owns meaning. Indexed guards, catalogue/mixed revisions, broader producer adoption, full accounting and #324 remain separate. Held #75/#111/#123 unchanged.

**Maintainer integration and #360 review — 2026-11-17 (supersedes older status below):** #358 `3b570a4f09ff68239df6ea423404dcd7074a28bd` and #359 `69edf33ae128d02b066c1a96a26b6e82aec726fb` are integrated by this merge, preserving current main and dependency ancestry. Their source reviews 5939303910/5939931047 stand; all 12 native jobs passed for each (44089456571/44099141583), as did smoke 44089456736/44099141184. Independently inspected #359's combined 181 regression passes and database addressed_reads=24/private_reads=0. This merge changes only these two handoffs relative to qualified #359; combined main CI remains separate.

#360 `444594ed12e0910623c2a7145fa6b45dec58e6cd` is source-accepted in review 5941694377, not integrated. It removes the duplicate ExchangeLeaf inventory using existing byte-side paths and ordered parents, preserving aggregate/byte distinction, full pins, counts/mass/nodes/stored mass, matching/permutation/work guards, detached/shared lifetime and native publication authority. Census and actual construction/copy charges track removed storage; no replacement array/registry/wrapper. Actual contributor-reported retained savings are 1,992/3,450 bytes for repeated/mixed collection, 2,490 mixed reverse copy, and 2,072 in the native owner fixture including headers. Local archives remain contributor-reported. Tested 0750a2cd differs from head only in six Markdown files.

#360 smoke 44109255302 and hosted standalone four-test suite passed. Native 44109254971 build/database/all compiler jobs and regression shards 2/4 passed; shards 1/3 remain running. Reconcile remaining hosted qualification before integration; no duplicate workflow dispatch. Next bounded inspection may select another concrete duplicated association or structural responsibility, establish owner/lifetime and actual native overlap, and measure a proposed simplification. Taichi handles structure; HCP owns meaning. Indexed guards, catalogue/mixed revisions, public producer adoption, full accounting and #324 remain separate. Held #75/#111/#123 unchanged.

**Maintainer #359 review — 2026-11-17 (supersedes older status below):** #359 `69edf33ae128d02b066c1a96a26b6e82aec726fb` is source-accepted in review 5939931047, not integrated. Relative to source-accepted #358 `3b570a4f09ff68239df6ea423404dcd7074a28bd`, only the structural recipe test and five Markdown files differ; tested 87061d3b differs from head only in those five Markdown files. Actual public/bounded collection and owner-style reverse-copy witnesses show the flat leaf inventory duplicates canonical byte-source path/direct-parent information. Full pins, order/counts and detached lifetime are verified; native records cannot replace these meanings. Nested requested bytes of 712/890 plus separately measured vector capacity are candidate costs, not realized savings. Local archives remain contributor-reported.

Next implementation is authorized without another planning round: remove the separate leaf vector/copies and read existing const source/parent rows on the byte side selected by exposure direction. Coordinate census and tests. Preserve owner/study/recipe pins, complete revisions/stored-mass provenance, character/byte/parent order, repeated contributions, exact counts/mass, nodes, both directions, descriptor bijection/permutation and stale/foreign/duplicate refusal. Retain comparison work, detached/shared lifetime and native claim/candidate/publication state. No replacement owning leaf array, registry, generic range wrapper or compatibility fallback. Remove only actual leaf construction/relocation/copy/census charges; keep source/traversal/association validation. Measure actual public/bounded/reverse producer before/after including object/header/capacity effects, and run native owner/exchange/lifetime plus exact-budget/unwind controls.

#359 smoke 44099141184 and projection-values passed; native 44099141583 is running. #358 native 44089456571 has all compiler jobs and three regression shards passed, with regression shard 1 still pending at review; build/projection/database and smoke passed. Both remain unmerged pending hosted/dependency qualification. No duplicate CI dispatch. Taichi handles structure; HCP owns meaning. Direct indexed guards, catalogue/mixed revisions, public producer adoption, full accounting and #324 remain separately scoped. Held #75/#111/#123 unchanged.

**Maintainer #358 review — 2026-11-17 (supersedes older status below):** #358 `3b570a4f09ff68239df6ea423404dcd7074a28bd` is source-accepted in review 5939303910, not integrated. The authorized membership duplicate-key removal keeps explicit kind, full occurrence/target pins and count; collector/bind/exchange/plan/census readers use target.object directly. Short group addresses, context/revision/dedup validation, detached/shared-catalogue lifetime and native claim/candidate state remain. Storage/relocation/census reflect actual smaller rows; validation work remains charged. Qualification-driven audit range-lifetime and projection-copy unwind repairs were reviewed separately; original guards/quotas remain and allocation-refusal controls cover v1/v2/reserved copies. Local historical binaries, sanitizer probes and Clang/GCC archives remain contributor-reported. Scoped retained reductions of 1,084/2,168 requested bytes include vector extent and nested storage.

Tested 4f27d26d differs from head only in six Markdown files. Smoke 44089456736 passed; native 44089456571 build/projection/database passed, with the remaining regression/compiler matrix pending. Inspected standalone four-test suite and database addressed_reads=24/private_reads=0. Main fd0817f6 combined smoke/native 44000323894/44000324524 passed. Reconcile this head's remaining qualification before integration; no duplicate CI dispatch.

Project-owner clarification: **Taichi handles the structure; HCP owns what it means.** Use native machinery for structural responsibilities; retain HCP semantic identity, provenance and composition rules. Next bounded inspection may select a concrete remaining duplicated association or structural responsibility, establish owner/lifetime and actual native overlap, and measure a proposed simplification. Avoid a parallel structural registry or generic wrapper layer. Direct indexed guards, catalogue/mixed-revision adoption, public producer migration, full accounting and #324 mathematics remain separately scoped. Held #75/#111/#123 unchanged.

**Maintainer #357 review and stack integration — 2026-11-16 (supersedes older status below):** #355 `93dcd711f9c6b601b0b669ffa4639888355d944f`, #356 `c9c414a2bf9fbf768caa1f0bdb9c633e97355c22` and #357 `8d3d6d03bd331ddb1292eea3bf3f3aa23c5a27b9` are integrated by this merge, preserving all dependency and main ancestry. Reviews 5929836328, 5930271128 and 5931480140 accepted their scope. All 12 native jobs passed for each (43978139830, 43984329173, 43989759360), and their smoke gates passed; #356 optional viewport also passed. Independently inspected #357's combined 181 regression passes, membership value/native tests, builder, all four owner/observer profiles, standalone projection suite and database addressed_reads=24/private_reads=0. Main 0bd4db55 combined smoke/native 43985601638/43985601612 also passed. This merge changes only these two status handoffs relative to qualified #357; its normal combined CI is separate.

#356 implements the already accepted plan-header study authority. #357 is a production-unchanged membership field-key comparison, not its removal. Actual public/bounded live and alternative-catalogue rows duplicate the target pin's ObjectKey; 380/760 nested requested bytes for eight/sixteen rows identify candidate cost, with member extent already inside vector allocation. Full contexts, pins, counts, short group addresses and detached ownership remain. Local archives and historical before/after executions remain contributor-reported.

Next authorized implementation, without another planning round: reuse target.object as membership field-object authority, retaining explicit membership kind, full target ToolRef, complete occurrence identity and exact count. Coordinate collector, bind/exchange/plan readers, retained census and tests; use borrowed kind/object directly without an owning FieldKey temporary. Preserve shorter valid group addresses, field-kind distinctions, memoized pin validation, missing/cyclic-source refusal, per-occurrence dedup, English/French context, exposure alternatives and detached/shared-catalogue lifetime. Reject inconsistent legacy duplicates where a transition still accepts them; add no fallback solely for migration. Recalculate actual construction/relocation/census costs, preserve traversal/association validation work and exact/one-short/unwind controls, and measure actual public/bounded/catalogue producer before/after request, retained and peak effects. Native claims, candidate/committed and publication state remain required. Direct indexed guards, catalogue/mixed revisions, public producer migration and #324 mathematics remain separate. Held #75/#111/#123 unchanged.

**Contributor next comparison — 2026-11-16 (awaiting review):**
[membership field-key attribution](../engine/docs/MEMBERSHIP-FIELD-KEY-COST.md)
at `ec21b153` identifies duplicate ObjectKeys inside returned membership rows,
already owned by their complete target pins. Actual legacy/structural live and
alternative-catalogue factories retain 380/760 nested requested bytes in these
copies for eight/sixteen rows. Pin-member comparison allocates nothing; complete
contexts/counts/revisions survive collector-source teardown. The scoped proposal
retains the explicit kind, coordinates all consumers/census and preserves short
group addresses. It is not implemented.

Local quick CI, both focused value/native CTests and fresh standalone Clang/GCC
four-test suites passed, including all 3,808 membership value controls. Main
`0bd4db55` and explicit source-accepted #356/#355 dependencies are preserved by
merge `2697fb36`; production is unchanged relative to #356. #355 native run now
reports success, integration remains separate and #356 qualification is pending.
Review this candidate before removal; preserve native claims, candidate/committed
state and all separately scoped indexed/catalogue/producer/#324 boundaries.

**Maintainer #356 review — 2026-11-16 (supersedes older status below):** #354 at `eff64deb977839d8f9d719c93e6645fc99bfe3e0` is integrated by this merge after reconciled smoke 43976006107, viewport 43976006191 and all 12 native jobs in 43976006049 passed. Inspected 181 regression passes (46/45/45/45), origin provenance, all four owner/observer profiles and database addressed_reads=24/private_reads=0. Its code/tests remain identical to reviewed eddd4f35; #353 history and historical comparison are preserved. Main 1337bbcc smoke/native also passed. This merge's combined CI is separate qualification.

#355 `93dcd711f9c6b601b0b669ffa4639888355d944f` remains source-accepted (5929836328), unmerged; native 43978139830 has regression shard 2 pending at review, all other existing jobs passed. #356 `c9c414a2bf9fbf768caa1f0bdb9c633e97355c22` is source-accepted in review 5930271128, unmerged. It implements the accepted plan study cleanup: header-owned study plus numeric rows/full definition pins, full supplied-key validation and charged header equality, existing renderer reused without an owning temporary, detached complete identities preserved. Work/reservation charges follow actual smaller storage while validation charges remain. Separate-study, lifetime, refusal and allocation-unwind controls were reviewed. Reported two/24-row producer savings of 170/2,040 requested bytes include vector extent and nested contents; local historical binaries/archives remain contributor-reported. Tested 57615368 differs only in five Markdown files. Smoke 43984329102/viewport 43984329040 passed; native 43984329173 build/projection passed, remaining qualification pending.

Next bounded work may identify one concrete remaining duplicate immutable association against existing/native accessors, with actual ownership/lifetime/cost before removal. No generic registry, wrapper or accounting layer is implied. Preserve full claims, candidate/committed state, authorization and detached identity. Direct indexed guards, catalogue/mixed revisions, public producer migration and #324 mathematics remain separate. Reconcile completed hosted results before integrating the remaining stack; do not dispatch duplicate CI. Held #75/#111/#123 unchanged.

**Contributor implementation — 2026-11-16 (awaiting review):**
[plan study authority](../engine/docs/PLAN-STUDY-AUTHORITY.md) at `57615368`
implements the removal accepted in #355 review 5929836328. One existing owned
header study scopes numeric-only rows; producers/readers and rendering migrate
together while full source validation, detached output, standalone lifetime,
roles/units and native claims remain intact. Actual before/after producer
measurements show 170/2,040-byte reductions for two/24 rows. Local quick CI,
12 focused native tests, five fresh GCC tests and four standalone tests passed,
including 4,708 builder controls and all 162 C++ allocation-failure points.

Current main `a06362be` is preserved with explicit source-accepted #355/#354
dependencies in merge `52a10bd0`; neither dependency is labelled integrated.
Main `1337bbcc` native CI now reports success. Review this implementation and
reconcile its own authoritative hosted checks before integration; no native
execution policy, public producer, catalogue or #324 mathematical change follows.

**Maintainer #355 review — 2026-11-16 (supersedes older status below):** #355 `93dcd711f9c6b601b0b669ffa4639888355d944f` is source-accepted in review 5929836328, not integrated. It is stacked on source-accepted #354 `eff64deb977839d8f9d719c93e6645fc99bfe3e0`. The actual builder witness attributes per-row study UUID copies equal to the already owned plan source header, proves allocation-free header comparison and standalone lifetime, and distinguishes nested requests from in-vector member extent. Production is unchanged relative to #354; measured 74/888 nested requested bytes for two/24 rows are candidate costs, not realized savings. Tested 52be505c differs only in five Markdown files; local archives remain contributor-reported.

The bounded removal is authorized without another planning round: use existing plan.source().study as sole per-plan study authority, retain numeric occurrence identity and full definition pins in each row, and update producers/readers together. Keep full foreign-study/source validation before numeric-only emission, separate-study identity, ordering/mixed exposure, domain/lifetime, checked owner authorization/stale-view refusal, command/native-claim alignment, exact versus physical mass and explicit units. Render header plus numeric identity without an owning temporary; detached reports retain complete owned identity. Recalculate legitimate reservation/copy-work charges, preserve validation work and exact/one-short/allocation-unwind controls, and measure actual before/after producer cost. No new registry, owner or accounting layer. Direct indexed guards, catalogue/mixed revisions, public producer migration and #324 remain separate.

#354 reconciliation was inspected: relative to reviewed eddd4f35 only Markdown differs, preserving #353 history and superseding its obsolete test correctly. Original smoke/viewport and all 12 native jobs in 43970206467 passed; inspected 181 regression passes including provenance/snapshot and all four owner/observer profiles, database addressed_reads=24/private_reads=0. Reconciled smoke 43976006107/viewport 43976006191 passed; native 43976006049 matrix is pending. #355 smoke 43978139744 passed; native 43978139830 build/projection/database passed, matrix pending. Main 1337bbcc smoke passed; native 43972037837 still has its final regression shard pending at review. Do not equate source acceptance with integration or dispatch duplicate CI. Held #75/#111/#123 unchanged.

**Contributor next comparison — 2026-11-16 (awaiting review):**
[plan study-identity attribution](../engine/docs/PLAN-STUDY-IDENTITY-COST.md)
at public `52be505c` measures one remaining duplicate immutable association:
per-occurrence study UUIDs equal the plan's existing owned source header.
Actual two/24-row producer fixtures, selected-domain ownership, allocation-free
header comparison, caller teardown and complete release passed with all 4,465
builder checks under Clang/fresh GCC and local quick CI. The proposed removal
reuses that header and retains numeric paths/full definition pins; it is not
implemented. Review the bounded proposal before changing representation.

This branch explicitly depends on source-accepted, unmerged #354 at `eff64deb`,
reconciled with main `1337bbcc` per maintainer instructions. #353 history and
historical comparison are retained; #354's reviewed runtime/tests are exact.
Hosted qualification remains separate. No native maps, candidate state,
authorization, producer adoption or #324 mathematics change in this comparison.

**Maintainer #354 review — 2026-11-16 (supersedes older status below):** #353 at `9bf2b956e6d9dc21d3bb239a5d31f0ebfa1495fd` is integrated by this merge after smoke 43958409053, viewport 43958409063 and all 12 native jobs in 43958409039 passed. Inspected logs confirm 180 regression passes (45 per shard), all four owner/observer profiles and database addressed_reads=24/private_reads=0. Main 5f45f566 combined smoke/native 43962490566/43962490573 also passed. This merge's combined qualification remains separate.

#354 at `eddd4f3507dc6484bd9d72d37af12be58c592ade` is source-accepted in review 5929111772, not integrated. It removes Origin's duplicate ObjectKey, using exactly one complete shared/local provenance pin as definition authority. All alternatives, full pins and detached lifetime remain; every origin is validated and exposed encoded-key disagreements refuse. Production authorization, native claims, candidate state, JSON schema and mathematics are unchanged. Shared/local controls and accounting distinguish vector extent, nested requests and scoped peak; local archives and the independent historical execution remain contributor-reported. Smoke 43970206393 and viewport 43970206514 passed; native 43970206467 build/projection/database passed, matrix pending at review. No duplicate CI requested.

Integration must preserve #353 ancestry and its historical comparison, while superseding its duplicate-member observer witness with #354's reviewed observer and new explicit legacy-reference/provenance controls. Do not restore the removed member or lose maintainer notes. Once qualified, the next bounded comparison may inspect one concrete remaining duplicate immutable association against existing/native accessors, with measured ownership/cost and a scoped removal proposal. Direct indexed guards, catalogue/schema work, producer migration and #324 mathematics remain separate. Held #75/#111/#123 unchanged.

**Contributor origin-pin authority — 2026-11-16 (awaiting review):** public
`417aed199079050d40db67967e4cf06b06ce13a1` implements #353's accepted removal
directly on integrated main `5f45f566`. One checked complete shared/local pin
owns each Origin definition; snapshots retain exact pins, labels and detached
lifetime and refuse malformed provenance or encoded definition disagreement.
[Evidence and integration notes](../engine/docs/ORIGIN-PIN-AUTHORITY.md) record
local quick CI, 16 focused Clang tests, five fresh GCC tests and matching actual
historical-producer measurements. #353's hosted native run now reports all 12
jobs successful; its comparison remains unmerged and is an inspection dependency,
not an imported runtime dependency. Review this removal and reconcile the old
duplicate-member witness before integration. Hosted CI remains authoritative;
direct indexed adoption, catalogue/schema work, producer migration and #324
mathematics remain separately scoped.

**Maintainer #353 review — 2026-11-16 (supersedes older status below):** #352 at `9a86962e46735a2ae6c80dc0f928f703cfb5ff32` is integrated by this merge after smoke 43949822858, viewport 43949822810 and all 12 native jobs in 43949823568 passed. Independently inspected 180 regression passes (45 per shard), all four owner and observer profiles, and database addressed_reads=24/private_reads=0. Combined postmerge CI remains a separate check.

#353 at `9bf2b956e6d9dc21d3bb239a5d31f0ebfa1495fd` is source-accepted in review 5928222116, not integrated. Relative to #352 it changes only the observer test and five Markdown files. Actual origins() producer allocation attribution identifies the duplicate definition ObjectKey inside each row beside the same key in its full provenance pin; all alternatives and repeated occurrences remain intact. Reported eight allocations/208 retained requested bytes are a candidate cost, not a realized removal saving or total-memory claim. Local archives remain contributor-reported. Smoke 43958409053 and viewport 43958409063 passed; native 43958409039 build/projection/database passed, matrix pending at review. No duplicate CI requested.

Next accepted implementation: make exactly one complete shared/local provenance pin the definition authority, use a small checked accessor to its owned object, remove the redundant Origin ObjectKey, and update all producers/readers together. Preserve full revision/owner/version, occurrence identity, hidden alternatives, privacy and detached lifetime. Prove shared/local snapshot and label equivalence, no/dual-pin refusal, and reject mismatched legacy duplicate keys wherever a transition boundary still accepts them. Measure actual producer before/after request, retained and peak effects. This scoped removal needs no further planning layer or new registry/cache/owner. Direct indexed guards, catalogue/schema work, producer migration and #324 mathematics remain separate. Held #75/#111/#123 unchanged.

**Contributor origin-cost comparison — 2026-11-16 (awaiting review):**
the [comparison/evidence](../engine/docs/ORIGIN-ASSOCIATION-COST.md) at `fcef214c`
uses main `9518d043` plus source-accepted unmerged #352 `9a86962e`, preserving
both histories. One test-only witness attributes duplicate `Origin.definition`
key storage to eight allocations / 208 retained requested bytes across four
origin alternatives and two exposed bodies. Quick CI, five focused Clang CTests
and two fresh GCC checks passed. No production field or map is removed; a
reviewed pin-object accessor/removal must coordinate current consumers and
define invalid provenance refusal before changing which key they read. Keep
full source pins, native claims, candidate state and all #352 qualification
limits explicit; direct indexed/provenance/schema/producer/#324 work is separate.

**Maintainer #352 review — 2026-11-16:** head `9a86962e46735a2ae6c80dc0f928f703cfb5ff32` is source-accepted in review 5927235088, not integrated. Checked associations borrow the existing immutable source/plan/scales and actual claim arrays; generation/tick/full-handle validation precedes row loans, whose lifetime ends before mutation or owner teardown. The prepared observer consumes temporary detached metadata through shared validation, avoiding a redundant deep copy while preserving native readback and complete snapshot/source-pin equivalence. No new owning allocation, source owner, claim ledger, numerical policy or native indexed guard protocol is introduced.

Tested `33cffcb3` differs from head only in five Markdown files. Reported local savings (39 new/new[] requests and 3,847 requested bytes per two-instance fixture observation) concern metadata transfer, not total memory or latency; raw Clang/GCC evidence remains contributor-reported. Main 677d151f combined smoke/native 43936858958/43936859174 passed all gates. #352 smoke 43949822858 and optional viewport 43949822810 passed; native 43949823568 build/projection/database passed, with regression/compiler matrix still pending at review. Reconcile final hosted results before integration; no duplicate CI requested.

Next bounded comparison: identify a specific remaining duplicate immutable association, establish its actual lifetime/ownership and measured cost, then propose removal using the checked boundary and existing accessors. Preserve candidate/committed transaction state and full native claims; avoid growing wrappers without a concrete eliminated responsibility or cost. Direct indexed guard protocol, mixed-revision provenance, producer migration and #324 coherence mathematics remain separately scoped. Held #75/#111/#123 unchanged.

**Contributor checked-association slice — 2026-11-16 (awaiting review):**
the [implementation and evidence](../engine/docs/PREPARED-ASSOCIATIONS.md) at
`33cffcb3` on main `677d151f` supply the first checked source/plan view and
prepared observer consumer. Full native handles and generation/tick stamps
guard loans; consuming detached metadata preserves complete snapshots while
avoiding 39 C++ allocations / 3,847 requested bytes in the fixture. Quick CI,
11 focused worker/path CTests and four fresh GCC checks passed locally.
Owner arrays, transaction buffers and operation sets are unchanged. Review and
authoritative hosted CI remain pending. Measure specific remaining duplicate
associations before proposing map removal; broader indexed/provenance/schema,
producer, accounting and #324 changes remain separate. Combined main `677d151f`
now passed smoke/native (43936858958/43936859174), separately from this slice.

**Maintainer integration — 2026-11-16 (supersedes older status below):** #350 `9e0307587dde72e793a4b661bc86f20ccb0cc654` and #351 `071ac31818c4a6694881c35a5f10e38e6f3596d7` are integrated by this merge. Reviews 5923994794 and 5925874274 accepted their scope. #350 smoke 43910777706 and all 12 native jobs in 43910777722 passed; inspected logs confirm 172 regression passes including both new native-instance tests. #351 smoke 43915843667 and all 12 native jobs in 43915843738 passed. Main fa7f09e4 also passed smoke/native 43913630873/43913630852. The combined merge preserves #349 production code and adds #350's exact witness/build additions plus documentation; its normal CI is separate combined qualification.

Next authorized slice: implement the private instance-binding contract in engine/docs/PRIVATE-INSTANCE-BINDING.md through one checked association view over existing PreparedStudyOwner source/plan and one observer/validator consumer. Prefer existing accessors; preserve handle arrays, candidate/committed state and both owners' operation sets. Prove exact source/role/field association, refusal/lifetime/generation equivalence and measure copy savings versus sharing overhead. Native coordinate reuse alone is not a semantic lifetime guard. Direct indexed adoption, mixed-revision provenance, heterogeneous schemas, public producer migration, full accounting and #324 mathematics remain separate. Preserve minimal catalogue disruption and Analyst/control/engine separation.

No accepted PR backlog remains after this merge; held #75/#111/#123 unchanged. Local archives remain contributor-reported; remote review does not certify local/WSL state.

**Contributor binding contract — 2026-11-16 (awaiting review):** the
[private binding proposal](../engine/docs/PRIVATE-INSTANCE-BINDING.md) is pinned
to main `fa7f09e4`, with source-accepted #350 at `9e030758` explicitly unmerged.
It separates immutable source/semantic associations from native current and
candidate claims; specifies stale/reused-coordinate guards and publication;
and compares both current owners before proposing removal of duplicate state.
Review this contract before the first checked plan/source consumer change.
Native indexed execution, mixed revisions, public producer migration, full
accounting and #324 derivation are separate; this slice changes only Markdown.

**Maintainer review — 2026-11-16 (supersedes older status below):** #349 at `da865d3cc8fbc2bbb42731957ec89cc8c055d42c` is integrated by this merge after smoke 43897644051, optional viewport 43897644060 and all 12 native jobs in 43897644203 passed. Independently inspected logs show 178 regression passes (45/45/44/44), all four prepared-owner and all four observer profiles, and database addressed_reads=24/private_reads=0. Main cf352531 also passed smoke/native (43901876229/43901876288). The Fields-address correction and contact-changing tick generation tracking are now integrated. ActiveSession/letter capture remains legacy.

#350 at `9e0307587dde72e793a4b661bc86f20ccb0cc654` is source-accepted in review 5923994794, not integrated. The bounded native witness demonstrates shared compiled nested layout with independent indexed cells, selective value/attachment updates, unrelated tree lifetime and native retirement/reuse. Synthetic revision/attachment data does not implement production adoption, D7 rollup or #324 mathematics. The inspection confirms current Bundle/projection permits only one revision per ObjectKey; native coordinate reuse lacks semantic incarnation. Tested f0b40962 differs from head only in five Markdown files. Smoke 43910777706 passed; native 43910777722 build/projection/database passed and regression/compiler matrix remained pending at review. Local execution and IR archive remain contributor-reported, not independently executed or inspected. No duplicate CI requested.

Next authorized bounded slice under #343: specify a private instance-binding contract against actual native indexed storage, comparing PreparedStudyOwner and ExchangeOwner. Cover exact source pins, semantic roles, coordinate/claim lifetime, stale/reused-coordinate rejection, shared immutable associations and staged publication before proposing map removal. Retain the mixed-revision limitation explicitly. Catalogue provenance changes, heterogeneous layouts, producer migration, full accounting and #324 coherence/degrees-of-freedom derivation remain separate. Preserve minimum-disruption catalogue/adoption boundaries and Analyst/control/engine separation. Held #75/#111/#123 unchanged; remote evidence does not certify local/WSL state.

**Maintainer review — 2026-11-16 (supersedes older status below):** #348 at `9221599ac2bd7f697e329cc72d0d698d52724f8c` is integrated by this merge after smoke 43875676457 and all 12 native jobs in 43875676396 passed. Inspected regression shards total 170 passes (43/43/42/42), including the builder, workbench and viewport; database reported addressed_reads=24/private_reads=0. #347 is already integrated. Existing main native runs 43883007836 and 43886766404 passed.

#349 at `da865d3cc8fbc2bbb42731957ec89cc8c055d42c` is source-accepted in review 5923001157, not integrated. Its private borrowed-Harness owner reserves metadata before native bootstrap, publishes actual claims, follows contact-changing tick generations and reuses completed observation. Tested `a97b6049` differs only in seven Markdown files. Smoke 43897644051 and optional viewport 43897644060 passed; native 43897644203 build/projection/database passed, regression/compiler matrix pending at review. Contributor-local evidence is reported, not independently executed. No duplicate CI requested.

Known bounded correction carried by pending #349: #348 checks field declaration addresses against Potential; native authority requires Fields. Native preflight still refuses invalid declarations safely. #349 corrects the early check and adds a named-bound control; do not claim this correction is present on main yet. Its other correction follows native generation changes on contact-changing ticks.

Next: source-pinned native nested-assembly/instance/accounting inspection before further wrappers or public producer expansion. Include catalogue publication versus explicit adoption by affected live instances; unrelated active work should continue with minimal disruption. Preserve controller/interface/engine separation and #324's coherence-frame/mathematical-degrees-of-freedom investigation. ActiveSession/letter capture remains legacy; complete accounting, general edits and GPU qualification remain separate. Held #75/#111/#123 unchanged. Remote checks do not certify local/WSL git state.

**Agent focus clarification — 2026-11-16:** read [coherence frames and Analyst control](engine-refactoring-plan.md#agent-focus-coherence-frames-and-analyst-control). Parent contributions aggregate through prior composition to establish the coherence frame; whole-particle fields act within its mathematical degrees of freedom. Inspect how the code represents/enforces this relationship under #324 rather than assuming two additive totals implement it. The Analyst occupies the player/controller role, currently exercised or supplemented by the user and LLM agents. Keep its decisions, viewport/API/harness controls and engine execution distinct. Pair the control-to-execution trace with #343's native nested-instance/accounting inspection; do not implement new mathematics or speculative Analyst policy inside a mechanical refactor.

**Inspection direction — 2026-11-16:** the [nested-assembly and live-instance inspection brief](engine-refactoring-plan.md#inspection-clarification-nested-assemblies-and-live-instances) sharpens #343's native-reuse pass. Inspect reusable structural assemblies, distinct nested runtime instances and contextual attachments, including lifecycle/resource accounting already supplied by the Taichi fork. One active tree can be the assembled result; do not assume a parallel flat occurrence/lifecycle framework is necessary. Verify actual native mechanisms and HCP-specific gaps with source evidence; this is a requirement to inspect, not a claim of an existing Taichi object/attachment API. Relate the mapping to #324's structural-intent separation without changing formulas. Coordinate with owner integration; earlier source acceptance stands. CI statements below retain their recorded observation time.

**Maintainer reconciliation — 2026-11-16 (supersedes older status below):** #347 at `13d08f37ffa6ca1be0cdba46e5aa84a5831c2992` is integrated by this merge; smoke 43864232183 and all 12 native jobs in 43864232274 passed. Earlier main native 43860820217 also passed. This is a documentation-only integration.

#348 at `9221599ac2bd7f697e329cc72d0d698d52724f8c` is source-accepted in review 5921354235, but not integrated. Its bounded private structural admission command-plan builder preserves exact source provenance, numeric occurrence order, explicit layout/comparison/focus associations and allocation/work refusal cleanup without native claims or retained execution. Tested `7bb1e670` differs from head only in five Markdown files. Hosted smoke 43875676457 passed. Native 43875676396: projection/build/database/all four compiler profiles and regression shards 1–3 passed; shard 4 and the aggregate gate are still pending. Inspected logs include the builder, workbench and viewport tests and database addressed_reads=24/private_reads=0. Contributor-local GCC/Clang evidence is reported, not independently inspected; the original GCC cleanup failure remains preserved. No duplicate CI requested.

Next authorized bounded slice under #343: prepare owner metadata before native claims, reuse existing combined native bootstrap, resolve actual claims and publish maps without fallible allocation under the exclusive owner boundary. Keep #348 explicit as a source dependency until hosted qualification and integration; preserve its supported subset and native preflight requirements. No speculative public Analyst API or scheduler; complete accounting, additional operations and #324 mathematical work remain distinct. Held #75/#111/#123 unchanged. These remote checks do not certify the local/WSL checkout.

**Maintainer #347 review — 2026-11-16:** prepared-admission seam map at `13d08f37ffa6ca1be0cdba46e5aa84a5831c2992` source-accepted in review 5920157778. Source inspection confirms combined native bootstrap and the fallible/allocating nature of postcommit ExchangeOwner adoption. The next authorized bounded slice under #343 is a private structural command-plan builder using existing native command types and reservation/work helpers, with explicit owner-supplied comparison/layout/geometry/focus bindings and no retained commit/ticking or new public API. Follow the proposal's exact-source, numeric ordering, lifetime, refusal/unwind and capacity/work acceptance controls. Do not invent comparison policy from storage depth or arbitrary memberships. Owner commit/map publication follows separately; complete accounting and #324 mathematics remain distinct.

Smoke passed; #347 native 43864232274 and main native 43860820217 remain pending. #347 is not integrated. Contributor-local quick checks/archive remain reported evidence, not independently inspected. Bounded implementation may continue with the source dependency explicit; reconcile hosted results before final integration. No duplicate CI requested. Held #75/#111/#123 unchanged.

**Start-of-day maintainer handoff — 2026-11-16 (supersedes older status below):** #342 and #346 are integrated through qualified descendant `8c429d18a2374c88d60b9339087318097185ff60`; #346 accepted in review 5919444522. Main a2f192cf, corrected #342 (43764784579), and #346 (43766773433) all passed smoke and all 12 native jobs. Personally inspected #346 logs: 169 regression passes (43/42/42/42), active_workbench_test, viewport_snapshot_test, all four corrected activity profiles, and database addressed_reads=24/private_reads=0. Earlier failed #342 runs remain recorded as failures; the corrected descendants now qualify the work. No accepted PR backlog remains. Held #75/#111/#123 are unchanged.

The first mechanical split is complete: ActiveAssembly logical implementation and native ActiveSession implementation have separate source files, retaining the public header, library/dependencies and behavior. Independent comparison verified the moved session block and helper byte-identical to #342, and logical code identical except for the relocated chrono include. Structural focus/revision/restart semantics and native test boundaries are preserved. Only handoff/progress documentation differs from the qualified descendant. Normal CI on this integration commit remains to qualify; do not duplicate it. Contributor-local archives remain independently uninspected.

**Today's next bounded work under #343:** sync current main while preserving local work; inspect the prepared-admission ownership seam and the native machinery already available before implementing another wrapper. Extend the accepted map with exact symbols, existing reservation/placement/commit mechanisms, required ownership/lifetimes, and the smallest reviewable next slice. The retained session still executes FixedStudy; a structural handoff alone does not provide retained C3 execution. Preserve exact structural input, generated placement, prospective comparison/focus identity, reject/retry semantics and commit-before-occurrence-map publication. Do not use fixture-only admission or host diagnostic approximations. No broad rewrite or final Analyst API is implied. Keep #324's composition-derived structural intent versus nonstructural influence derivation independently reviewable; no new formula or braking/activity law is selected. No accepted baseline rerun is needed just to onboard.

**Contributor Pass 2 slice — 2026-11-15 (awaiting review):** the
[ActiveSession implementation move](../engine/docs/ACTIVE-WORKBENCH.md#native-implementation-split--2026-11-15)
at public `7b998501` is stacked on #342's `9b5c1926`. Source identity and focused
local CI preserve logical focus/restart, native lifetime/reporting, public
interfaces and the standalone projection boundary. #342 remains a pending
integration dependency; the split awaits its own review/hosted qualification.
Reviewed local evidence can permit bounded follow-on work. No new Analyst API,
numerical behavior, complete reuse audit or prepared-admission owner is implied.

**Maintainer integration — 2026-11-15:** #344 responsibility map and #345 publication-cut correction are integrated from qualified heads df49cc1c and 84045373. #345 accepted in review 5913048028. Both PR smoke/native workflows passed all 12 native jobs. Personally inspected #345 run 43756584784: 169 regression passes (43/42/42/42), all four intent activity profiles, database addressed_reads=24/private_reads=0. Correction preserves exact final equality, intermediate native order controls, unchanged retained force, bounded held-input completion and pending/consumed recipient work; production mathematics/traversal are unchanged. Local archives remain contributor-reported. The original #342 failed run is retained as failed, with its exact schedule unknown.

#342 remains unmerged pending qualification with this correction incorporated. Next: combined branch qualification and the bounded mechanical ActiveSession implementation split from the accepted map, using explicit dependencies and preserving #342's focus/restart distinction. No new Analyst API, structural-intent formula, scheduler or numerical behavior is authorized by the file split. Main's resulting merge has normal push CI still to qualify; no duplicate workflow is needed. Held #75/#111/#123 unchanged.

**Contributor correction — 2026-11-15 (awaiting review):** #344's authorized
[publication-cut correction](../engine/docs/LIVE-INTENT-OBSERVATION.md#publication-cut-correction--2026-11-15)
is implemented at public source `e314eff7`, with local quick CI and ten focused
native tests passing. The native order controls and bounded completion retain
exact final equality, unchanged force and pending/consumed work. Production
ordering and mathematics are unchanged. Original hosted failure 43715143149
remains failed; #342 is not integrated. Maintainer-reviewed local evidence can
permit bounded continuation to the mechanical ActiveSession split with its
explicit #342 dependency; final integration awaits authoritative hosted checks.

**Maintainer protocol/map review — 2026-11-15:** #344 head `df49cc1c874f69341b11fa9897978310d7b10d4c` is source-accepted for bounded continuation in review 5912507243. It starts directly from main 22851781 and changes only four documentation files; no premature extraction, numerical change or merge was made. Its responsibility map and small ActiveSession implementation split follow #343. Smoke passed; native run 43753124068 had passed build/projection/database while regression/compiler jobs remained running. #344 is not yet integrated. No duplicate CI requested.

Next authorized slice: a separate test-boundary correction for #342's unresolved activity case, committing reproducible deterministic native publication-order controls. Source inspection confirms the current one-poll final-equality expectation conflicts with the contract permitting mixed complete sibling generations. Preserve exact final equality, unchanged retained force, pending parent/body work and a bounded held-input completion check; do not clear wake, loosen comparisons or serialize production traversal. Contributor reports 20 local passes and an ordered native counterexample, but the raw archive/probe and local tested commit were not independently inspected. The original hosted schedule is unknown and its failure remains recorded. #342 stays unmerged; any production defect found must be handled separately. Mechanical extraction follows qualified correction, with explicit #342 dependency. Held #75/#111/#123 unchanged.

**Next coding context — phased refactoring, 2026-11-15:** follow [the refactoring plan](engine-refactoring-plan.md) under #343. First establish/preserve the actual checkout and current refs, diagnose #342's recorded two-worker bulk failure, and submit a source-pinned responsibility/dependency map with a short sequence of bounded PRs before code moves. Map Analyst-facing operations and temporary viewport/API controls separately from execution ownership and mechanics. Plan behaviour-preserving splits and evidence-backed native Taichi reuse in focused passes; numerical changes remain separate under #324. No final Analyst API or replacement framework is prescribed. This task ordering supersedes the older instruction to proceed directly with prepared admission; coordinate admission with the ownership map rather than duplicating it.

**Current handoff — 2026-11-15, coding-agent transition (supersedes prior status):** main contains #341 plus documentation updates. Runtime merge `64fd23d02eb33fa00129ce78bd20fc5ad225f8e5` passed smoke 43713977016 and all 12 native jobs in 43713977014. Current pre-handoff main `1a5843e2e20f07477323351e2841eb1358b1c8d2` only adds review documentation. No history rewrite or source reset is needed. Fetch current main and inspect local status/uncommitted work before switching the replacement coding environment; this remote reconciliation does not inspect or certify the local/WSL checkout.

#342 remains open at `0d0adec5b1beda5db55aa8d54358b6f7d2c0bb1b`, with current main's #341 source incorporated and no source conflict. Smoke and the corrected standalone projection job passed. The moved ActiveAssembly checks passed in native active_workbench_test. However, native run 43715143149 failed: live_intent_activity_2_bulk in job 132815906747 reported `equal-force publication control changed force`. This is a distinct unresolved regression, not the repaired header dependency. All other regression tests passed (168/169 total); database and four compiler profiles passed. The aggregate gate failed. Preserve this evidence and inspect/reproduce the two-worker bulk publication case before integration; do not assume a flake, weaken checks or change mathematics to mask it. No duplicate CI or merge requested. Held #75/#111/#123 unchanged; no other new PR is open.

**Terminology update (November 24):** “centroid of intent” in the dated note below refers to the proposed structural target. The confounded target includes all participating fields. [November 24 terminology decision](https://github.com/Human-Cognome-Project/human-cognome-project/issues/324#issuecomment-7131582941).

**Mathematical direction for inspection:** Patrick proposes deriving the centroid of intent from the study's structural composition path, using the native Taichi operations on its SNode representation, while treating attached nonstructural elements as confounding fields. Record structural intent, nonstructural influence and actual endpoint/trajectory separately. Trace explicit composition roles rather than equating all storage nesting or attached membership/comparison edges with composition. Determine weighting/frame/publication semantics before choosing a formula. The existing combined candidate diagnostic must not be silently relabelled as this structural quantity. See #324's 2026-11-15 clarification, which supersedes older all-influence assumptions. No new braking/activity/stability law is selected. Preserve participating-force/whole-body-inertia accounting and reuse Taichi machinery.

After the CI failure is resolved, continue owned native prepared admission with committed occurrence mapping; retained C3 execution is still incomplete. The mathematical inspection and the execution bridge should remain separately reviewable.

**Maintainer correction review — 2026-11-15:** #342 source `cb35fa82e1d451e13e5a8161aa7b1f0445b697ed` accepted for bounded continuation in review 5910773662. The standalone structural suite and membership_fields dependency are restored; new ActiveAssembly checks now execute in native active_workbench_test. Contributor reports four standalone CTests plus the affected native test passing at 33081aaa; final delta is documentation only and raw local evidence remains independently uninspected. The old projection failure is superseded as a source finding, not relabelled passed. Main's #341 is integrated. Documentation conflicts are reconciled with main to enable fresh PR checks; final #342 integration awaits hosted qualification. Owned native prepared admission remains next, with no change to the numerical or privacy contracts.

**Current maintainer update — 2026-11-15 (supersedes older queue statuses):** #341 is integrated from qualified `faf33b81469c555e1f2a5b2072d9f314505a1e26`, accepted in review 5910700223. Native run 43620623559 passed all 12 jobs; smoke passed. Personally inspected 169 regression passes (43/42/42/42), viewport_snapshot_test, database addressed_reads=24/private_reads=0, and viewport run 43620623631 with 17 model tests/128 browser checks and no browser errors. Contributor-local retained captures/archive/screenshots remain independently uninspected. The integration preserves qualified source files and reconciles only these two handoffs. Main through #340 was already qualified overnight; the new merge has its normal push CI still to qualify.

#342 (`d2cd4f77d3af5d76dae31280b9b24534ed0088cc`) is reviewed in 5910700086 but blocked from integration: new ActiveAssembly tests in structural_recipe_test include native runtime headers, breaking the standalone no-Taichi projection job (43713732802/job 132810675002, missing taichi/ir/ir_builder.h). Move those checks into native test coverage and restore the pure structural test's membership_fields dependency; keep the standalone projection suite intact. Smoke passed and native build was still running at review; do not relabel the failed gate or duplicate running CI. Its structural binding/focus/private-input direction is coherent, but the build correction remains required. Held #75/#111/#123 unchanged.

Next bounded work remains owned native prepared admission from the v2 structural source, exact counts/intrinsic geometry, explicit comparison/focus identities and generated bootstrap placement. Publish occurrence mappings only after native commit. #341 adds honest request/unavailability to the retained flat producer; neither it nor #342 completes retained C3 execution. Keep candidates, reference proposals and accepted motion distinct, reuse Taichi machinery, and keep interpretation outside acceptance gates.

**Contributor follow-up — 2026-11-14 (awaiting review):** explicit optional requests now reach retained ActiveSession capture. Its legacy flat execution truthfully reports unavailable with null prepared generation; existing capture UUID/tick/frame/owner checks remain. Actual retained CPU files and browser display qualified locally. [Evidence and remaining bridge](../engine/docs/LIVE-INTENT-OBSERVATION.md#retained-producer-diagnostic-requests--2026-11-14). Retained-to-C3 prepared execution is still required before candidate coordinates can be supplied; no host approximation or implicit mode migration was added.


**Start-of-day reconciliation — 2026-11-15:** main through #340 passed overnight qualification; no reruns are needed. The only new open PR is #341, retained capture diagnostic requests with explicit availability, at `faf33b81469c555e1f2a5b2072d9f314505a1e26`. Its native (43620623559), smoke (43620623511), and optional viewport (43620623631) workflows passed. Source review is still pending: green CI is not source acceptance or integration. Review #341 next against the retained-producer boundary described below. Held #75/#111/#123 remain unchanged. This reconciliation edits documentation only.

**Current maintainer handoff — 2026-11-14 (supersedes historical statuses below):** #338–#340 are integrated through qualified descendant `441a1a638a8d3e87e92b2df7f2fe965e94d12fad`. All three native workflows passed all 12 jobs; their smoke checks passed, and #339/#340 hosted viewport checks passed. #340 is accepted in review 5905925883. Personally inspected #340 regression logs: 169 passes (43/42/42/42), including viewport_snapshot_test; database addressed_reads=24/private_reads=0; hosted model tests 16 passed. Integration changes only these two handoffs relative to the qualified head. Integrated main `d7f8c4568f05e356bfa11025df168e882b629f4b` is now qualified: native run 43617735251 passed all 12 jobs and smoke run 43617735320 passed. Personally inspected main logs confirm 169 regression passes (43/42/42/42), viewport_snapshot_test, and database addressed_reads=24/private_reads=0. The older main native run 43610455681 was cancelled; it is superseded by this successful descendant, not relabelled successful. Held #75/#111/#123 remain unchanged.

The bounded C3 owner now supports explicit optional intent work limits and wall-clock capture pacing. Contributor evidence reports three actual native-to-watch runs (supported, omitted and budget-refused), each applying ticks 0–4 through a read-only filesystem adapter. That local archive/screenshots remain independently uninspected; hosted viewport success is separate evidence, not qualification of the real directory picker or the new native-to-watch runs. The documented bounded CPU fixture is available for live visual inspection now.

Next: connect optional diagnostic capture to the intended retained-study/ActiveSession producer using its existing completed-boundary ownership and validated occurrence mapping. Keep this separate from optional candidate overlays and browser picker qualification. Preserve explicit generation/tick/frame/gravity/budget/status semantics, state neutrality, and the distinction between native candidate observations, test-only reference proposals and accepted motion. Review correctness and separation of concerns; interpretation is not an acceptance gate. No new brake/sleep/stability law is selected. Full B/accounting follow-up and the later Taichi reuse audit retain their existing scope.

**Contributor follow-up — 2026-11-14 (awaiting review):** the bounded C3 owning run now accepts explicit optional intent work budgets and capture pacing. Three real native runs fed the browser watch reader through a read-only filesystem adapter: omitted, supported and refused observations each applied ticks 0–4. See [configuration and evidence](../engine/docs/LIVE-INTENT-OBSERVATION.md#owning-run-capture-configuration--2026-11-14). Legacy retained/ActiveSession integration and real picker qualification remain separate; candidate overlays are optional.


**Maintainer integration/update — 2026-11-14:** #337 is integrated from qualified `7ea19bef319b3f438a29abea653cc36101c94bff`. Smoke and all 12 native jobs passed. Personally inspected run 43601732045: 165 regression passes (42/41/41/41), all four geometric controls, database addressed_reads=24/private_reads=0. Only handoff documentation differs from the qualified source tree.

**#339 source acceptance:** `bc82e7f2d4203a0bf1dd1c52570768dab00148e5` accepted in review 5905404011 for optional read-only viewport candidate capture/validation/inspection. Personally inspected hosted viewport run 43609125946: bundle rebuilt, 16 model tests and 127 offline browser checks passed, direct file navigation passed and no browser errors. Real directory handles were unavailable in that environment. Native contributor captures/screenshots/archive remain separately reported evidence, not independently inspected. Smoke passed; native 43609125966 and parent #338 remain pending. #338/#339 are not integrated. Held #75/#111/#123 unchanged.

Next concrete step toward live inspection: connect the owning run's explicit optional intent capture configuration and exercise its actual capture-to-watch path. Reuse completed-boundary ownership, validated occurrence mapping and status/tick/frame/budget semantics. The ActiveSession/letter producer does not yet request this diagnostic automatically; candidate overlays are optional presentation work. Native candidate observations, test-only reference proposals and accepted motion remain separate, with no interpretation/brake/sleep gate. These notes supersede older status/next-step text below.

**Contributor follow-up — 2026-11-14 (awaiting review):** optional candidate observations now flow through the validated completed-state Harness observer, strict capture schema and browser object inspector. Refusal/unavailability remain distinct from absent intent; supported coordinates retain f64 fidelity. See [viewport integration evidence](../engine/docs/LIVE-INTENT-OBSERVATION.md#viewport-candidate-integration--2026-11-14). Captures are read-only and engine mechanics are unchanged.


**Maintainer integration/update — 2026-11-14:** #334–#336 are integrated from qualified `9ff2a2781413eff7582b6c40a71a697c67a565a5`. All three PR native runs passed all 12 jobs; their smoke checks passed. Personally inspected #336 run 43600623148: 161 regression passes (41/40/40/40), all trajectory/control/activity profiles, database addressed_reads=24/private_reads=0. Combined-main baseline `a504af8e9d639483b1002da5ed279fcb04a9e78d` also passed all 12 native jobs. Integration preserves qualified runtime/test files; only the two handoffs are reconciled.

**#338 source acceptance:** `ff28feab8e81043a0fd1781583950cb68e91e45d` accepted in review 5905114842 for positive-duration geometric observations. Contributor reports ten focused CPU CTests/256 positive-duration ticks at `1ac2838974a6db41e4bf11a3bdfab698e226b72f`; final delta is three Markdown files and raw local archive remains independently uninspected. Smoke passed; native 43606442675 and parent #337 remain pending. #337/#338 are not integrated. Held #75/#111/#123 unchanged.

Next: bounded viewport observation integration through existing CompletedState/HarnessBinding and native observer. Preserve validated occurrence mapping, frame/generation/tick consistency, explicit optional gravity/work/status metadata, and coordinated schema/browser validation/display. Candidate availability, observation failure, reference proposals and native accepted motion must remain distinct; observation stays read-only. For textual geometric traces, use max_digits10 and restore stream precision when preserving f64 distinctions matters. No production brake/sleep law or interpretation gate is added. These notes supersede earlier statuses below.

**Contributor follow-up — 2026-11-14 (awaiting review):** unchanged-mass geometric activity controls continue #336, separating analytical/native force equality, changed intent, publication wake, copied-report freshness and dt=0 accepted motion. See [geometric controls](../engine/docs/LIVE-INTENT-OBSERVATION.md#unchanged-mass-geometric-activity--2026-11-14). Production behavior remains unchanged; viewport integration and positive-duration geometric studies remain separate.


**Contributor follow-up — 2026-11-14 (awaiting review):** positive-duration geometric observations extend #337 through 32 ticks per staged geometry, preserving distinct candidate/reference-proposal/accepted-motion/activity records. See [motion observations](../engine/docs/LIVE-INTENT-OBSERVATION.md#positive-duration-geometric-observations--2026-11-14), including the existing completed-state route identified for subsequent viewport integration. Production behavior and viewport interfaces are unchanged.



**Maintainer update — #337, 2026-11-14:** `7ea19bef319b3f438a29abea653cc36101c94bff` source-accepted in review 5904746631 for unchanged-mass geometric activity controls. Body/packet masses, diagnostic force equality, native force readback, changed intent, publication wake, copied-report freshness and dt=0 motion are kept separate. Ordinary parent propagation is retained; wake is not attributed to an intent-aware predicate. The #336 packet-mass comment is corrected. Contributor reports ten focused CPU CTests at `2952fa5dace693b0ad0887fdaa9c5f9df726de3b`; final delta is three Markdown files and raw local archive is not independently inspected. Smoke passed; native 43601732045 is queued. #334–#336 and combined-main native runs remain incomplete; #334–#337 are not integrated. No duplicate CI requested. Held #75/#111/#123 unchanged.

Next: viewport observation integration and bounded positive-duration geometric observations, reusing existing inspection data. Keep candidate status/coordinates, reference proposals, accepted motion and activity metadata distinct. Correctness and separation of concerns remain the review focus; interpretation is not an extra gate. Production braking/activity/accounting remain unchanged. This supersedes older next-step/status notes below where they conflict.

**Contributor follow-up — 2026-11-14 (awaiting review):** unchanged-mass geometric activity controls continue #336, separating analytical/native force equality, changed intent, publication wake, copied-report freshness and dt=0 accepted motion. See [geometric controls](../engine/docs/LIVE-INTENT-OBSERVATION.md#unchanged-mass-geometric-activity--2026-11-14). Production behavior remains unchanged; viewport integration and positive-duration geometric studies remain separate.



**Maintainer update — #336, 2026-11-14:** `9ff2a2781413eff7582b6c40a71a697c67a565a5` source-accepted in review 5904575854 for bounded equal-force/different-intent mass-publication and freshness controls. Shared-root local/inherited responses preserve force 3/8 while candidate intent changes from 162/499 to 324/499. The observed wake is the existing mass-publication behavior, not an intent-aware predicate. Unchanged reports also become stale after a tick; dt=0 separates activity from motion. Production behavior/accounting remain unchanged. Contributor reports ten focused CPU CTests at `a2706e3a7f560234e2f5120e53c739fb78949d02`; final delta is three Markdown files and raw local archive is not independently inspected. Native 43600623148 is pending; smoke was queued at inspection. #334/#335 and combined-main native gates remain incomplete. #334–#336 are not integrated; no duplicate CI requested. Held #75/#111/#123 unchanged.

Next: geometric equal-force/different-intent controls with unchanged source mass, retaining separate freshness/activity/accepted-motion evidence and viewport-usable observations. Interpretation remains outside acceptance gates. Clarify the fixture comment that fourfold mass growth describes published field packets, not every edited body. This supersedes older next-step/status notes below where they conflict.

**Contributor follow-up — 2026-11-14 (awaiting review):** integrated equal-force/different-intent controls exercise current mass-publication wake behavior, an unchanged-input negative control, copied-observation freshness and following body-phase consumption. No production predicate changes. See [activity controls](../engine/docs/LIVE-INTENT-OBSERVATION.md#equal-force-intent-publication-and-activity--2026-11-14); geometric equal-force changes with unchanged mass remain outside this slice.






**Maintainer update — #335, 2026-11-14:** `d5d5d8a4f38915202c135da9c1c9386ab2cf8e3d` source-accepted in review 5904523468 for seven bounded approach/crossing-proposal, tangential, contact and focal-damping controls. Candidate, field/combined forces, host-reference proposals and accepted motion remain distinct; production behavior/accounting are unchanged. Contributor reports ten focused CPU CTests at `7cf12be4a415728763e4d7335ee8ea78d7a3ee51`; final delta is three Markdown files, local raw archive not independently inspected. Smoke passed; #335 native 43599723433 and parent #334 native 43599026919 remain pending. Combined-main native 43597732642 has passed build/projection/database and is running regression/compiler checks. #334/#335 are not integrated; no duplicate CI needed. Held #75/#111/#123 unchanged.

Next bounded work: equal-force/different-intent activity invalidation under #324. Keep observation freshness, activity decisions and motion behavior separate; establish current behavior before selecting changes. Continue prioritizing correctness and viewport-usable observations without an interpretation gate. This supersedes older next-step/status notes below where they conflict.

**Contributor follow-up — 2026-11-14 (awaiting review):** bounded approach/crossing-proposal, tangential, contact and focal-damping controls continue #334's separation-of-concerns direction. Candidate, force, reference proposals and accepted motion are checked separately; production behavior is unchanged. See [independent motion controls](../engine/docs/LIVE-INTENT-OBSERVATION.md#independent-motion-controls--2026-11-14). Equal-force/different-intent activity invalidation remains next.



**Maintainer update — #334, 2026-11-14:** `784a5751120fb55204071bdadad3d8e6092ad6c1` has bounded source acceptance in review 5904501254 for test-only many-tick dt/Q observations. Candidate, host-reference proposed endpoints and accepted particle motion remain distinct; production mechanics/accounting are unchanged. Contributor reports ten focused CPU CTests and 1,536 trajectory ticks at `0bf93258f0c2e8dee9580a1ae3215248a43f57e7`; final delta is three Markdown files, and the local raw archive has not been independently inspected. Smoke passed; PR native 43599026919 and combined-main native 43597732642 remain pending. #334 is not integrated. Held #75/#111/#123 remain unchanged.

**Review focus clarified by Patrick:** prioritize correctness, separation of concerns and observations usable by the viewport. Defer interpretation of movement counters; the viewport will help clarify behavior. Do not make conceptual interpretation an extra acceptance gate. Continue bounded approach/crossing, contact/focal-damping and equal-force/different-intent activity controls with candidate, proposal and accepted motion kept separate. Moving intent remains legitimate; no new brake/sleep law follows from these counters. This update supersedes older next-step/status wording below where it conflicts.


**Contributor follow-up — 2026-11-14 (awaiting review):** many-tick dt/Q observations now exercise 64 production ticks at two durations and three body/field precisions, recording candidate motion separately from reference proposals and accepted particle trajectories. Production braking remains unchanged. See the [candidate observation record](../engine/docs/LIVE-INTENT-OBSERVATION.md#many-tick-dtq-observations--2026-11-14) for scope, evidence and remaining controls.


**Current maintainer handoff — 2026-11-14 (supersedes historical status below)**

The accepted queue is integrated through #333, including the previously separate #322/#323/#325 native host-storage stack and #332/#333 live-candidate diagnostics/lifecycle. All five PR heads passed hosted smoke and native qualification. Previous main `3b42465499d06a61e86eaa465e5e8fa76d7caac8` also passed both overnight workflows. Held #75/#111/#123 remain unchanged; there is no remaining accepted PR backlog.

Personally inspected #333 run 43530432584: all 12 jobs passed; 149 regression passes (38/37/37/37), all four live-candidate and all four candidate-lifecycle tests, database addressed_reads=24/private_reads=0. #332 run 43524802657 also passed all 12 jobs. Personally inspected #325 run 43462806479: all 12 jobs passed; 119 regression passes (30/30/30/29), including owner_backing_test, database addressed_reads=24/private_reads=0. #322/#323 workflow results are also successful. Contributor-local archives remain separate evidence and have not been independently inspected.

Integration preserves the exact reviewed #333 files and the exact reviewed #325 storage-stack files; their source changes are disjoint. Only the two handoffs required editorial reconciliation. Main's Minecraft/composition introduction is preserved. The combined main revision has its normal push CI still to qualify; successful component runs are not a claim that the combined run has finished. Do not duplicate that run.

**Start-of-day work:** update the coding checkout from main and proceed with many-tick dt/Q observations under #324. Track combined intent, proposed/accepted endpoint trajectories, carried/tangential motion and quantization separately; changing intent and continued motion are legitimate. Preserve participating-mass force generation followed by whole-body inertia. Diagnostic extraction/reduction/lifecycle are built; no new production braking law, sleep gate or orbital-stability classifier has been selected. Keep equal-force/different-intent activity coverage in the numerical follow-up.

**Remaining accounting work:** nested/shared ownership and mixed ABI/provenance/string coverage, then trusted required-family/lifetime aggregation, canonical/domain deduplication and prepaid traversal/validation. Full B/combined admission remain unaccepted and compiler exclusions remain conditional. Retain the later audit for functions already supplied by Taichi; reuse its compilation, dispatch, ownership and threading machinery.

**Maintainer integration / source acceptance — 2026-11-13:** #330 and #331 are integrated together from qualified descendant `1e079091291b3c07d59ccdcba4ca3caa48eec118`. #331 smoke and all 12 native jobs passed; personally inspected logs show 141 regression passes (36/35/35/35), all response validity/lifecycle/range/reuse configurations, and database addressed_reads=24/private_reads=0. #330's older native run was cancelled with one regression shard incomplete and its aggregate gate failed; it is not relabelled successful. The descendant includes #330 and provides complete combined qualification. Documentation conflicts were resolved without changing the qualified runtime/test tree.

**#333 source acceptance:** `8854c34b3b4c0befa4b4075aba699e3a72edaba9` accepted in review 5899774502 for candidate-specific refresh, rebase, exact-count, retirement/reincarnation and stale-copy coverage. Contributor reports ten focused CPU CTests at `64a505af9825f65a400028e515d066f5c91509c1`; final delta is three Markdown files. Raw local archive has not been independently inspected. Smoke passed; native 43530432584 remains pending. #332 also remains source-accepted awaiting native qualification. Older #322/#323/#325 remain open. Next: many-tick dt/Q observations, keeping candidate motion distinct from endpoint trajectories and allowing moving intent. No production braking or stability gate changes. Earlier notes below are historical where they conflict.

**Candidate lifecycle follow-up (awaiting review):** #332 source acceptance
5899338489 is continued on main24c1438b. Test-only work independently recomputes
source-derived long-double candidates through alias/precision/count refresh,
rebase/inverse rebase, and forced reincarnation/retirement with sparse absent slots.
Copied-report metadata is checked separately from arithmetic. No production or
accounting changes; many-tick dt/Q comparisons remain next. See the candidate
boundary below for the qualification limits.


**Maintainer source acceptance — #332, 2026-11-13:** `4d518294dd4f1edadadd3305bd866de8d0a9d2c7` accepted in review 5899338489 for live native coefficient-candidate diagnostics. Existing extracted responses and committed per-body ranges feed the shared strict arithmetic helper; native/host output and six new parameters and the seventh live context are prepaid. Production force, integration, braking and activity are unchanged. Contributor reports 38 scoped CPU passes at `25fdae23ccab17db239d8aab1d86c2c5c9b40ec5`; final delta is three Markdown files, and the local archive has not been independently inspected. Smoke passed; native run 43524802657 remains pending. #330/#331 native runs also remain pending, so all three await integration; main runtime remains qualified through #329. Older #322/#323/#325 remain open. Next source work: candidate-specific refresh/rebase/reincarnation and stale-copy coverage, then many-tick dt/Q observations. Changing intent and continued motion remain legitimate; no stability classifier or braking law is selected. Earlier notes below are historical where they conflict.

**Live native candidate observation (awaiting review):** follows #331 acceptance
5899185239 with mainc11db82d integrated. Existing live-owner response extraction now
feeds a native per-body coefficient diagnostic with prepaid output/context/work.
The packet probe shares its strict arithmetic helper. Production mechanics are
unchanged; candidate-specific lifecycle and many-tick dt/Q evidence remain next.
See the [candidate boundary](../engine/docs/LIVE-INTENT-OBSERVATION.md).


**Maintainer source acceptance — #331, 2026-11-13:** `1e079091291b3c07d59ccdcba4ca3caa48eec118` accepted in review 5899185239 for test-only retirement/reuse, same-owner copied-snapshot rejection and local/inherited subtraction limits. Four slots force reincarnation; the 70-slot profile retains native allocation freedom. Contributor reports 18 focused CPU passes at `ea428fa0b7e18bf0fe10a6fd89eb51e568b14783`; the final delta is Markdown only, and the local archive has not been independently inspected. Smoke passed; native run 43522355506 remains pending. Parent #330 is source-accepted with smoke passed and native run 43515101357 pending. Neither is integrated. Main runtime remains qualified through #329; older #322/#323/#325 remain open. Next source work: owner-accounted native candidate observations, then many-tick dt/Q comparisons. Changing intent and continued motion are legitimate; production braking/activity and general identity/lease policy remain unchanged. Earlier pending-review notes below are historical where they conflict.

**Response reuse/range follow-up (awaiting review):** accepted #330 review5898902458
is continued on qualified main2e758a57. Test-only work uses the initial reuse snapshot
for insertion/retirement/handle-incarnation checks, copied-snapshot freshness across
ticks and retirement, and local/inherited overflow/subnormal-subtraction controls.
This is same-owner consumer evidence, not a production freshness or lease API.
Native candidate reduction and many-tick dt/Q observations remain next. See the
live extraction boundary below for precise scope and evidence.


**Maintainer acceptance — #329, 2026-11-13:** corrected source `24b0227938b734cead8cec49d04163b8f4044391` accepted in review 5898430428 and merged at `c567a13db6b5c9008ce54c0d48996b14202dd2fd`. Smoke and all 12 native jobs passed. Personally inspected logs confirm all four live-response tests and 125 regression passes (32/31/31/31), database addressed_reads=24/private_reads=0. The observer's 32 arguments and sixth live context are now prepaid. #330 `cf0a965a2f0c6896f02b11858a86a710ecd8376f` has bounded source acceptance in review 5898902458; smoke passed and native CI remains pending. Next: retirement/reuse and stale-consumer coverage, range/subtraction controls, integrated candidate reduction and many-tick dt/Q observations. Changing intent and continued motion remain valid. Production braking/activity are unchanged. Prior pending-review notes below are historical where they conflict.

**Response validity/lifecycle follow-up (awaiting review):** #329 source correction
accepted in review 5898430428 at 24b02279; hosted integration remains pending.
The next stacked slice tests invalid recipient and selected/inactive packet data,
exact coincidence retention, alias/reorder refresh identity and generation, and
exact rebase snapshot translation. Production code is unchanged. General canonical
identity/reuse, downstream reduction and many-tick dt/Q remain pending. See the
live extraction boundary below for the precise tested scope.


**PR #329 correction (awaiting re-review):** review 5897775574 identified a missing
prepaid binding allowance. The live-enabled reservation now includes the response
observer's 32 arguments and sixth context, including CUDA arithmetic; live-disabled
reservation is unchanged. Focused fixtures check the inventory and actual prepared
bindings against the reserve. See the live extraction boundary linked below.


**Live response extraction (awaiting review, 2026-11-13):** follows accepted #328
on main 98eb37cf. The existing live owner now offers budgeted native response
inspection with actual sparse body/source records, exact fractions, current packet
geometry and frame/tick metadata. Storage and prepared-context costs enter the owner
manifest; short budgets reject before dispatch/readback. This extracts sources only;
combined candidate reduction, refresh/rebase/dedup/invalidation and many-tick dt/Q
qualification remain pending. Production braking/activity are unchanged. See the
[live extraction boundary](../engine/docs/LIVE-RESPONSE-OBSERVATION.md).


**Maintainer acceptance — #327/#328, 2026-11-13:** domain reference and native packet diagnostic accepted and merged through `2e89d4b908d3d8c35b33afbf5081b20ce589c9da`; #328 review 5897445910. Both PRs' hosted workflows passed. Personally inspected #328 logs confirm both intent_native cases and 121 regression passes (31/30/30/30), database addressed_reads=24/private_reads=0. This qualifies supplied-packet diagnostics only; production braking/activity remain unchanged. Next under #324: live-owner extraction and resource/work accounting, canonical/frame/rebase/validity fixtures, followed by many-tick dt/Q comparisons. Changing intent and continued motion are legitimate states, not failures to converge. A persistent intent centre is an observable signal, not a universal requirement. Unresolved exact coincidence is a formula-validity state distinct from a supported moving intent. No stability classifier or new sleep gate is authorized. Storage PRs #322/#323/#325 and the later Taichi-reuse audit remain separate. Earlier pending-review/qualification notes below are historical where they conflict.

**Native intent packet diagnostic (awaiting review, 2026-11-13):** follows #327
review5896078321. A bounded test-owned Taichi f64 probe observes coefficient intent,
gated field force and contact force separately, with complete packet validation and
Unsupported > UnresolvedCoincidence > Supported > Absent precedence. Production
braking/activity remain unchanged. This is supplied-packet evidence, not live hierarchy
extraction, resource admission, sleeping wake or trajectory qualification. See the
[native diagnostic boundary](../engine/docs/INTENT-NATIVE-DIAGNOSTIC.md). Next: owner
integration/accounting and native rebase/dedup/invalidation, then many-tick dt/Q evidence.

**Intent domain follow-up (awaiting review, 2026-11-13):** follows #326 review
5895998111 from main bf363f92. Reference comparisons now reject nonfinite operands
and assert angled coupling intent. Exact-coincidence alternatives, negative-contact
normalizer failure, and changing local/inherited intent are independently compared.
Recommend explicit unresolved coincidence for bounded diagnostics; no production law
or brake is selected. Native diagnostics, wake and many-tick dt/Q evidence remain next.
See the [intent proposal](../engine/docs/INTENT-DERIVATION.md). Storage work and
Taichi-reuse follow-up remain separate.

**Maintainer acceptance — #326, 2026-11-13:** comparison proposal and independent algebra reference accepted in review 5895998111 and merged at `f08ad43a476a1c09abd925b6fab884db682bfec8`. Hosted smoke and all 12 native jobs passed; the new standalone reference is outside that native filter. Reviewer independently compiled and ran it with GCC 14.2.0/C++17 and strict warnings: PASS. This accepts the analysis, not a production intent/braking law. #324 remains open: resolve exact coincidence/domain/contact choices and develop bounded native diagnostics and trajectory/activity fixtures before selecting the correction. Coefficient weighting remains a candidate. Next reference revision should reject nonfinite comparisons explicitly and check the documented angled coupling target. Storage work #322/#323/#325 and the later Taichi-reuse audit remain separate.

**Intent correction analysis (#324, comparison accepted in #326, 2026-11-13):** accepted scope
6859051253 authorizes the [comparison proposal](../engine/docs/INTENT-DERIVATION.md)
and independent algebra fixtures before selecting a kernel correction. The proposal
compares three target normalizations and constructs equal-force/different-intent under
the leading coefficient-weighted candidate. Exact source coincidence remains unresolved;
no braking law or production dynamics changed. Native trajectory/activity/quantization
qualification remains pending. #325 storage work and the later Taichi-reuse audit stay
separate; preserve main's composition orientation at647c6484.

**Maintainer integration — 2026-11-13:** #321 is accepted and integrated by this merge, preserving reviewed `8d77ff2e81d0e72f23ff7d3b73a5ee90064cb055`. Native run 43446605556 passed all 12 jobs and smoke 43446605870 passed. Personally inspected regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #321. #322–#323 have bounded source acceptance and passing smoke; native qualification remains pending. #323 review 5894203678 accepts fixed-work SNodeTree/SNode host inspection with strings/gradient/nested coverage incomplete. Next: remaining nested ownership and mixed ABI/provenance/string coverage before trusted lifetime/required-family aggregation, canonical/domain deduplication and prepaid work. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Held #75/#111/#123 remain unchanged. Earlier status paragraphs below are historical where they conflict.

**Follow-up direction — 2026-11-13:** Finish the current work, then review earlier implementation for functions already supplied by Taichi. Reuse existing optimized native compilation, dispatch, ownership and thread facilities. That later review should identify concrete duplication or unnecessary integration paths; do not divert the current bounded work into speculative engine replacement or optimization. Ownership clarity and avoiding duplicate work matter to performance; measured speedups remain separate evidence.

**Maintainer integration — 2026-11-13:** #319–#320 are accepted and integrated by this merge, preserving reviewed `4c7b7beeda7d3e39fe8ab07ed019f7d3b3e2047b`. Native runs 43439246063 and 43442561844 passed all 12 jobs each; both smoke workflows passed. Personally inspected #320 regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #320. #321–#322 have bounded source acceptance and passing smoke; native qualification remains pending. #322 review 5893720324 accepts Ndarray host object/shape-capacity inspection, separate from backing identity and with debug/shared-type coverage incomplete. Next: remaining nested owners and mixed ABI/provenance/string coverage before trusted required-family/lifetime aggregation, canonical/domain deduplication and prepaid work. Reuse Taichi compilation, dispatch and thread machinery. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Held #75/#111/#123 remain unchanged. Earlier status paragraphs below are historical where they conflict.

**Field/accessor map requests (awaiting review, 2026-11-13):** follows #320
review5892748763 and integrates qualified main dc7705eb through #318. Existing native
field-expression/accessor maps now reuse shared request counters; Program forwards the
bank's same domain report. All five direct map reports govern map availability, while
pointee/full coverage remains false. Tree retirement removes accessor rows but retains
field rows/kernel objects; no new cleanup policy. Next: nested ownership and mixed ABI/
provenance/string coverage before trusted aggregation. Compiler exclusions remain
conditional. #319–#320 await integration; held #75/#111/#123 unchanged.

**Maintainer integration — 2026-11-13:** #318 is accepted and integrated by this merge, preserving reviewed `7b1242be177283c39b9b5ea38a4590b34804f79d`. Native run 43432471080 passed all 12 jobs and smoke 43432471126 passed. Personally inspected regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #318. #319–#320 have bounded source acceptance and passing smoke; native qualification remains pending. #320 review 5892748763 accepts native free-ID deque request inspection and its scoped allocation/failure controls, retaining native LIFO behavior. Next: existing field-expression/accessor maps, then nested ownership and mixed ABI/provenance/string coverage before trusted aggregation. Reuse Taichi compilation, dispatch and thread machinery. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Held #75/#111/#123 remain unchanged. Earlier status paragraphs below are historical where they conflict.

**Free-ID deque requests (awaiting review, 2026-11-13):** follows #319
review5892365537 and integrates qualified main5733255c through #317. The native free-ID
stack retains std::deque/LIFO behavior while its shared allocator exposes element and
internal pointer-map requests. Fixed metadata inspection does not copy/pop the stack.
Container availability is explicit; field/accessor maps, pointees and full coverage remain
incomplete. Next: those maps, then nested ownership and mixed ABI/string coverage before
trusted aggregation. Compiler exclusions remain conditional. #318–#319 remain source
accepted pending integration; held #75/#111/#123 unchanged.

**Maintainer integration — 2026-11-13:** #316–#317 are accepted and integrated by this merge, preserving reviewed `31cd23abb0f07ab23520ac8c09a7025f7417566e`. Native runs 43427530304 and 43429268947 passed all 12 jobs each; both smoke workflows passed. Personally inspected #317 regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #317. #318–#319 have bounded source acceptance and passing smoke; native qualification remains pending. #319 review 5892365537 accepts request observation for three existing Program registries, explicitly including added counter/control-block costs and excluding pointees/external key strings from those map reports. Next: existing field/accessor maps and free-ID container, then nested ownership and mixed ABI/provenance/string coverage before trusted aggregation. Reuse Taichi compilation, dispatch and thread machinery. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Held #75/#111/#123 remain unchanged. Earlier status paragraphs below are historical where they conflict.

**Maintainer integration — 2026-11-13:** #315 is accepted and integrated by this merge, preserving reviewed `891f6141b3c849de3a5ae5f587649d7bcc4e1c22`. Native run 43422882717 passed all 12 jobs and smoke 43422882727 passed. Personally inspected regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #315. #316–#318 have bounded source acceptance and passing smoke; native qualification remains pending. #318 review 5891877028 accepts native Program object/vector inspection with map/free-ID/pointee coverage explicitly incomplete. Next: map/free-ID request observation at existing native owners, then nested ownership and mixed ABI/provenance/string coverage before trusted aggregation. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Reuse Taichi compilation, dispatch and thread machinery. Held #75/#111/#123 remain unchanged. Earlier pending/status paragraphs below are historical where they conflict.



**Program registry requests (awaiting review, 2026-11-13):** follows #318
review5891877028 and integrates qualified main ed9c153d through #315. Program function,
ndarray and argpack maps now reuse native shared request counters; existing owner
inspection reports nodes/buckets and counter/control-block requests. Retained empty
buckets remain observable. Pointees/external strings are separate; field/accessor maps
and the free-ID deque remain incomplete. No parallel registry or execution mechanism.
Next: those remaining containers, nested ownership and mixed ABI/string coverage before
trusted aggregation. Compiler exclusion remains conditional; full B is not established.
#316–#318 remain source accepted pending integration; held #75/#111/#123 unchanged.

**Maintainer integration — 2026-11-13:** #315 is accepted and integrated by this merge, preserving reviewed `891f6141b3c849de3a5ae5f587649d7bcc4e1c22`. Native run 43422882717 passed all 12 jobs and smoke 43422882727 passed. Personally inspected regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #315. #316–#318 have bounded source acceptance and passing smoke; native qualification remains pending. #318 review 5891877028 accepts native Program object/vector inspection with map/free-ID/pointee coverage explicitly incomplete. Next: map/free-ID request observation at existing native owners, then nested ownership and mixed ABI/provenance/string coverage before trusted aggregation. Compiler exclusions remain conditional; full B and combined admission remain unaccepted. Reuse Taichi compilation, dispatch and thread machinery. Held #75/#111/#123 remain unchanged. Earlier pending/status paragraphs below are historical where they conflict.

**Maintainer integration — 2026-11-13:** #313–#314 are accepted and integrated by this merge, preserving reviewed `f850a38f71cad0b1f4c4cc951a477a3b7e62ff94`. Native runs 43417067391 and 43419927538 passed all 12 jobs each; both smoke runs passed. Personally inspected #314 regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #314. #315–#316 have bounded source acceptance and passing smoke; native qualification remains pending. #316 observes the existing Taichi thread-pool object and handle-vector capacity without changing execution machinery. Remaining work: native Program ownership visibility and concrete string/compiler/JIT scope decisions, then trusted lifetime/required-family aggregation with canonical/domain deduplication and prepaid work. Full B and combined admission remain unaccepted; held #75/#111/#123 are unchanged. Earlier pending/status paragraphs below are historical where they conflict.


**Program lifecycle vectors (awaiting review, 2026-11-13):** follows #317
review5891422350 at31cd23ab. Native Program inspection reports its object and existing
kernel/function/tree/texture vector capacity with per-family overflow/availability.
Retained tree slots are distinct from retired backing and recycled slots. No lazy
creation or native execution changes. Map/free-ID/pointee coverage remains unavailable,
full B false. Required mixed metadata/string-contract direction is accepted; compiler
exclusion remains conditional. Next: map/free-ID request observation and remaining
nested ownership, then qualified string/ABI coverage before trusted aggregation.
Main remains qualified through #314; #315–#317 are source accepted pending integration.

**Program/compiler scope audit (awaiting review, 2026-11-13):** follows #316
review5891228994 after integrating qualified main e8b503d7 through #314. The new
[Program accounting audit](../engine/docs/PROGRAM-ACCOUNTING-SCOPE.md) traces retained Program containers, separately HCP-owned
kernels, compiler provenance/ABI metadata and copied launcher parameters. Serialized
cache-file sizes are not memory evidence. It proposes a narrow compiler-payload exclusion
and a disjoint string-storage contract; neither is accepted or implemented here.
Next bounded code: read-only Program lifecycle object/vector inspection, then map/free-ID
requests and nested ownership, preserving native compilation/dispatch. Full B/combined
admission remain open. #315–#316 remain pending native integration; held PRs unchanged.

**Maintainer integration — 2026-11-13:** #313–#314 are accepted and integrated by this merge, preserving reviewed `f850a38f71cad0b1f4c4cc951a477a3b7e62ff94`. Native runs 43417067391 and 43419927538 passed all 12 jobs each; both smoke runs passed. Personally inspected #314 regression logs show 119 passes (30/30/30/29), with database addressed_reads=24/private_reads=0. Main is qualified through #314. #315–#316 have bounded source acceptance and passing smoke; native qualification remains pending. #316 observes the existing Taichi thread-pool object and handle-vector capacity without changing execution machinery. Remaining work: native Program ownership visibility and concrete string/compiler/JIT scope decisions, then trusted lifetime/required-family aggregation with canonical/domain deduplication and prepaid work. Full B and combined admission remain unaccepted; held #75/#111/#123 are unchanged. Earlier pending/status paragraphs below are historical where they conflict.

**Existing thread-pool storage (awaiting review, 2026-11-13):** follows #315
review5890749492 and integrates current main d262bc4d through qualified #312.
The common runtime_bookkeeping report observes Taichi's already-owned thread pool:
object bytes, constructed handle count and checked handle-vector capacity. No worker
creation, scheduling, dispatch or compiler behavior changes. Full coverage stays false;
OS stacks/hidden thread resources are unmeasured. Next: remaining Program ownership and
concrete string/compiler/JIT scope decisions, then trusted required-family/lifetime
aggregation, canonical/domain deduplication and prepaid work before C+B+H+D.
#313–#315 remain pending integration; held #75/#111/#123 are unchanged.

**Maintainer handoff — 2026-11-13:** #312 is accepted and merged at `176d964a4e1084faa6d470a94bf41a04aad42e57`, preserving reviewed `9d459141c854e923e5eefd6bac776713cd5bb08d`. Native run 43415723155 passed all 12 jobs; smoke 43415723848 passed. Personally inspected regression logs show 119 passes (30/30/30/29), and database evidence reports addressed_reads=24/private_reads=0. Main is qualified through #312. #313–#315 have bounded source acceptance and passing smoke; their native CI remains pending. #315 review 5890749492 accepts inspection of the existing launcher registry, with incomplete coverage and separate potentially-inline name capacity. Contributor-local raw archives have not been independently inspected. Held #75/#111/#123 remain unchanged. Earlier status paragraphs below are historical where they conflict.

**Current direction:** reuse Taichi's existing optimized compilation, registration, dispatch and thread machinery. Inspect those facilities before adding any remaining Program/thread ownership integration. Ownership visibility does not authorize a parallel scheduler, compiler or thread-specific execution mechanism. New machinery requires a demonstrated missing function. Resolve string accounting and compiler/JIT scope before trusted required-family/lifetime aggregation, canonical/domain deduplication and prepaid work for C+B+H+D. Full B and combined admission are not yet accepted.




**Shared launcher registry capacity (awaiting review, 2026-11-13):** follows #314
review5890456367 atf850a38f. Common native inspection reports existing CPU launcher/
context/task/parameter/path/shape capacities, with parameter work checked before traversal.
Absent inspection never creates a launcher. Name capacity is a separate conservative
charge that can overlap inline parameter storage; actual-request/full coverage remains
incomplete. Taichi compilation/registration/dispatch is unchanged. Next: Program/thread
ownership and concrete scope/string-policy decisions, then trusted Harness aggregation
and prepaid work. GPU inspection is deferred, not a detected GPU failure.

**Runtime-global requests (awaiting review, 2026-11-13):** follows accepted #313
implementation direction/review5890147678. Native/common reservation queries now expose
a ten-entry runtime-global catalog, including the existing ambient metadata once.
CPU canonical pool bridges preserve shared backing identity; unsupported GPU/preallocation
inspection remains unavailable. No allocation layout or owner-field changes. #312/#313
remain pending integration; main is qualified through #311. Next: shared launch registry,
Program/thread coverage or reviewed scope decisions, then trusted Harness lifetime/
required-family/canonical-domain deduplication and prepaid work before C+B+H+D.

**Runtime coverage policy audit (awaiting review, 2026-11-13):** follows #312
review5890043642 at9d459141. [Coverage matrix](../engine/docs/RUNTIME-COVERAGE.md)
separates required-family blockers, metric exclusions and proposed compiler/JIT scope.
No exclusion or admission behavior is implemented. Next bounded code work: native
runtime-global object/table/temporary/random/result request exports, then shared launch
registry and remaining ownership coverage or reviewed scope decisions. Trusted Harness
lifetime/deduplication/prepaid work still precede C+B+H+D. #312 remains provisional;
main is qualified through #311. No new runtime/GPU qualification.

**Runtime bookkeeping tables (awaiting review, 2026-11-13):** starts from main
c5645a28 after qualified #309–#311 integration. Common ProgramImpl inspection now
reports executor/root-manager objects and actual retained storage for three allocation
tables, including counter ownership. Descriptor entries can outlive native backing;
counts describe bookkeeping, not live payload. Constant-time reads preserve explicit
unsupported/empty states; full runtime metadata remains incomplete. Next: remaining
shared surfaces/scoped exclusions, then trusted Harness lifetime/coverage and canonical/
domain deduplication with prepaid work before C+B+H+D. No full B or GPU/Windows claim.

**Maintainer integration and morning handoff — 2026-11-13:** #310–#311 are accepted and integrated by the merge containing this record, preserving reviewed `ec463bdfddbb17d5f78b5cca6fd395e92e565846`. #310 native 43332423596 passed all 12 jobs and smoke 43332423712 passed; #311 native 43337937696 passed all 12 jobs and smoke 43337938428 passed. Personally inspected #311's 119 passing regressions (30/30/30/29), including expanded prepared_backing_test; database job 131603715402 reports addressed_reads=24/private_reads=0. Main is qualified through #311. No active contribution remains awaiting review/integration; only deliberately held #75/#111/#123 remain open. Historical failures remain preserved; contributor-local archives were not independently inspected. No unchanged CI rerun was requested. Earlier pending/next labels below are historical where they conflict.

**Next bounded task for the contributing agent:** start from current main, retaining the qualified #311 implementation. Complete the remaining native runtime/shared metadata surfaces and explicitly enumerate any remaining coverage exclusions. Then construct the trusted lifetime-valid required-family Harness snapshot, deduplicating canonical backing and shared allocator domains with prepaid enumeration/lookup before checked C+B+H+D admission. Keep one charge per shared domain under domain-wide quiescence; map payload is a subset of map requests, and key buffers remain separate. Preserve retained-versus-peak distinctions, native authority and independent work gates. Additional setup cost is acceptable for long-running focal models. Full B and combined admission remain unfinished; GPU/native-Windows execution qualification is not implied. Projection-copy audit stays closed; #75/#111/#123 remain held.

**Maintainer integration — 2026-11-12:** #309 pool container metadata is accepted and integrated by the merge containing this record, preserving reviewed `6b3180b542e1628b13284923e6f98a0f3e3e9f1b`. Native 43328682126 passed all 12 jobs; smoke 43328681937 passed. Personally inspected 119 passing regressions (30/30/30/29), including native_pool_test; database job 131574683251 reports addressed_reads=24/private_reads=0. Main already includes qualified #302–#308. #310 budgeted prepared metadata and #311 shared map allocation domains remain provisionally source-accepted, with smoke passed and native qualification active. Local archives were not independently inspected; historical failures remain preserved. Older pending/next labels below are historical where they conflict.

**Next bounded task:** remaining runtime/shared metadata on reviewed #311, then trusted lifetime-valid required-family Harness coverage and canonical backing/domain deduplication with prepaid enumeration/lookup before checked C+B+H+D admission. Shared allocator domains require quiescence across aliases and one charge per domain. Preserve retained-versus-peak distinctions, native authority and independent work gates; setup cost is acceptable for long-running focal models. No full B or GPU qualification; projection-copy audit stays closed and #75/#111/#123 remain held.

**Prepared map requests (awaiting review, 2026-11-12):** continues reviewed #310
75025c10/review5883920961. Four binding maps now report actual retained node/bucket
allocation requests and their stable shared counter/control-block requests. Map value
payload remains a subset; key buffers are separate. Moves/allocator copies can share
a domain, so domain lifetime/deduplication is explicit; ordinary container copies get
independent domains. Existing inspection preflight remains. Main cee73d53 is already
included through #308; #309/#310 remain provisional pending hosted integration. Next:
remaining runtime/shared metadata, trusted Harness coverage/lifetime/deduplication and
prepaid work before combined C+B+H+D. No full B or GPU/Windows-execution claim.

**Prepared host metadata (awaiting review, 2026-11-12):** continues reviewed #309
6b3180b5/review5883627408. Reports prepared scalar capacity and binding-map key
capacities/value payload via a separate entry-budgeted inspection. Refusal precedes
traversal; exact retry is allocation-free. Node/bucket request storage remains
unmeasured, so full host metadata/B coverage remains incomplete. Main cee73d53's
qualified #308 integration is included through normal merge992d54a0; #309 remains
provisional pending native qualification. Next: remaining prepared/runtime/shared
metadata, trusted Harness lifetime/required-family coverage/deduplication and prepaid
work before combined C+B+H+D. No GPU/Windows execution claim; held items unchanged.

**Maintainer integration — 2026-11-12:** #308 rounded host-pool virtual extents are accepted and integrated by the merge containing this record, preserving reviewed `10b3ed7f6f0401148716311cfe0181e0d75362d9`. Native 43321294234 passed all 12 jobs; smoke 43321294253 passed. Personally inspected 119 passing regressions (30/30/30/29), including native_pool_test, allocation_record_test, prepared_backing_test and reservation_request_test; database job 131549865939 reports addressed_reads=24/private_reads=0. Main already includes qualified #302–#307. #309 pool container metadata is provisionally source-accepted at `6b3180b5`; smoke 43328681937 passed and native 43328682126 remains active. Local archives were not independently inspected; historical failures remain preserved. Older status/next labels below are historical where they conflict.

**Next bounded task:** remaining prepared/runtime/shared metadata on reviewed #309, then trusted lifetime-valid required-family Harness coverage and canonical backing deduplication with prepaid lookup/enumeration before checked C+B+H+D admission. Retained requested storage is distinct from transient peak, heap rounding and physical residency. Preserve native authority and separate work gates; setup cost remains acceptable for long-running focal models. No full B or GPU qualification; projection-copy audit stays closed and #75/#111/#123 remain held.

**Pool container metadata (awaiting review, 2026-11-12):** continues #308
review5883275400 at10b3ed7f. Native map allocator requests and retained allocator
object/vector storage are now reported separately; value/incremental payload remains
a subset, never an extra charge. Actual node allocation requests replace guessed
node overhead. Empty-map storage and reset-copy counter lifetime are explicit; global/
heap overhead and full metadata coverage remain incomplete. Main e62924fd integrates
qualified #306–#307; normal merge488a17bd preserves maintainer handoff and history.
#308 remains provisional with native qualification pending. Next: remaining metadata,
trusted Harness lifetime/coverage/deduplication/prepaid work, then checked C+B+H+D.
No full B or GPU claim; held #75/#111/#123 remain unchanged.

**Maintainer integration — 2026-11-12:** #306–#307 are accepted and integrated by the merge containing this record, preserving reviewed `88aa2cd0ce6360b2cc2d9d1f446294bb50203309`. #306 native 43305748693/smoke 43305748766 passed; #307 native 43310337611 passed all 12 jobs and smoke 43310337168 passed. Personally inspected #307's 119 passing regressions (30/30/30/29), including native_pool_test, allocation_record_test, prepared_backing_test and reservation_request_test; database job 131512684418 reports addressed_reads=24/private_reads=0. Main already includes qualified #302–#305; the original #302 initialization failure remains preserved. #308 rounded virtual mapping extents are provisionally source-accepted at `10b3ed7f` in review 5883275400; smoke passed, native qualification remains active. Contributor-local archives were not independently inspected. Older pending/next labels below are historical where they conflict.

**Next bounded task:** remaining prepared/runtime/pool metadata on reviewed #308, then lifetime-valid required-family Harness coverage and canonical backing deduplication with prepaid lookup/enumeration work before checked C+B+H+D admission. Rounded mapping extents are not physical residency; shared chunks and contained requests are not disjoint charges. Preserve native authority and separate work gates; setup cost is acceptable for long-running focal models. No full B or GPU qualification is claimed. Projection-copy audit stays closed; #75/#111/#123 remain held.

**Rounded host-pool extents (awaiting review, 2026-11-12):** continues #307
review5882509096 at88aa2cd0. Native setup captures OS page size; checked rounding is
passed to the OS and retained separately from raw request sizes. Live pool records
report virtual rounded extents; request/view bounds remain unchanged, so padding does
not enlarge valid views. Added metadata is included once by existing sizeof reports.
Main a139c21b integrates qualified #302–#305; normal merge ba723dd0 reconciles the
handoff without discarding prior contribution history. #306/#307 native and smoke
runs now pass; maintainer integration remains pending. Next: remaining metadata, Harness lifetime/
coverage/deduplication/work, then checked C+B+H+D. Linux CPU scope; no full B/GPU claim.

**Maintainer integration — 2026-11-12:** #302–#305 are accepted and integrated by the merge containing this record, preserving reviewed `44c890b78c973be21a5b2e705ac79c334da3ae4e`. Corrected #304 native 43299289153 and smoke 43299289118 passed; #305 native 43302942903 passed all 12 jobs and smoke 43302942605 passed. Personally inspected 119 passing regression tests (30/30/30/29), including allocation_record_test, owner_backing_test, prepared_backing_test and reservation_request_test; database job 131487117070 reports addressed_reads=24/private_reads=0. The original #302 initialization failure remains preserved, not reclassified as green. Contributor-local archives were not independently inspected. #306 prepared canonical import adoption and #307 host-pool identity remain provisionally source-accepted, with native qualification pending; their smoke runs passed. This supersedes older pending/status labels below.

**Next bounded task:** authoritative rounded extents and remaining prepared/runtime/pool metadata on the reviewed #307 stack, followed by trusted Harness required-family coverage, lifetime validity, canonical backing deduplication and prepaid lookup/enumeration work before checked C+B+H+D admission. Shared raw chunks and contained requests are not disjoint charges. Preserve independent work gates and native authority; setup cost is acceptable for long-running focal models. No complete B or GPU qualification is claimed. Projection-copy audit stays closed; #75/#111/#123 remain held.

**Host-pool backing identity (awaiting review, 2026-11-12):** continues #306
review5881942652 at52696f12. Native raw allocation identities survive chunk-index
movement and reject stale tokens after release/reset/reuse. Common Device/Program
queries resolve proven live owner/request ranges; raw imports remain unresolved.
Raw request sizes are exported, rounded OS extents remain unavailable. Shared pool
metadata is reported once by pool identity with explicit exclusions, not per owner.
Lookup work is logarithmic and remains to be metered with Harness enumeration.
Main e11525a0 is already an ancestor; #302–#306 integration awaits hosted qualification.
Next: rounded extents/remaining metadata, trusted Harness coverage/deduplication/work,
then combined C+B+H+D. No full B or GPU claim; held #75/#111/#123 remain unchanged.

**Prepared owned-import adoption (awaiting review, 2026-11-12):** continues #305
review5881732238 at44c890b7. Separate canonical backing queries preserve captured
registration identity, validate bound byte extent against the registration, and
accept only live explicitly proven owned backing for array coverage. Raw imports
remain unresolved; full host metadata remains incomplete. No new retained metadata.
Summary traversal remains input-sized work requiring future metering. Main e11525a0
is already in this stack; #302–#305 remain unmerged pending corrected parent/hosted
qualification. Next: underlying pool identity/rounded extents and remaining metadata,
then trusted Harness lifetime/deduplication/work accounting and combined C+B+H+D.
No full B or GPU claim; held #75/#111/#123 remain unchanged.

**Explicit owned-import backing (awaiting review, 2026-11-12):** continues #304
review5881459672 at d40daac0. Common Device captures same-device Owned provenance at
import creation and resolves canonical live backing with bounded indexed queries.
Raw imports remain unresolved; registrations, backing ownership and lifetime remain
distinct. Embedded metadata is included once in existing sizeof-based row capacity.
Main e11525a0 is already in this stack. #304's source blocker is corrected, but
#302–#304 integration still awaits corrected combined hosted qualification. Next:
underlying pool identity, remaining prepared/runtime metadata and binding adoption,
then a lifetime-valid work-metered Harness snapshot and combined C+B+H+D admission.
No full B or GPU claim; held #75/#111/#123 and projection-copy closure are unchanged.

**CTest qualification correction (awaiting review, 2026-11-12):** #304 review
5881347735 blocks integration on missing runtime environment for three tests.
#302 native run43287680849/job131433550369 failed owner_backing_test during
initialization; its assertions were not reached. Earlier local runs inherited
TI_LIB_DIR and did not detect the configuration omission. Corrected combined head
e0cc9e72 adds owner_backing_test, prepared_backing_test and reservation_request_test
to the existing explicit runtime environment/900-second timeout group. All three
pass with TI_LIB_DIR unset in the parent shell, as does the combined nine-test
backing/reservation subset. Original failures and earlier evidence remain preserved;
#302 is not represented as green. The fix is carried at the combined #304 head,
not by rerunning unchanged parents. Await corrected hosted qualification/review
before integration; pool/alias/metadata work remains next.

**Native reservation exports (awaiting review, 2026-11-12):** continues #303 review
5880964608. Common ProgramImpl exposes bounded CPU node/list/ambient request views,
with Present/Absent/Invalid/Unavailable states and explicit unresolved pool identity/
rounded extents. Ambient request metadata is reported once per runtime; enumeration
remains caller-metered work, not a hidden scan. Main e11525a0 (#301 integrated) is
reconciled by normal merge b86533e5; #302/#303 remain provisional and unmerged.
Next: pool/import alias resolution, remaining metadata and a trusted lifetime-valid,
work-metered Harness snapshot before combined C+B+H+D. No full B or GPU claim.

**Maintainer integration — 2026-11-12:** #301 common/CPU allocation records are accepted and integrated by the merge containing this record, preserving reviewed `63a46aab6db261d2b8ecf189d06999d87f2f2dd2`. Native 43282494612 passed all 12 jobs and smoke 43282494900 passed. Personally inspected 116 passing regression tests (29/29/29/29), including allocation_record_test, and database job 131415289289 with addressed_reads=24/private_reads=0. #302 array/root exports remain provisionally accepted at `aa48a2e4` (review 5880581671); #303 prepared CPU exports at `bb0dfd28` are provisionally accepted in [review 5880964608](https://github.com/Human-Cognome-Project/human-cognome-project/pull/303#pullrequestreview-5880964608). Both remain unmerged with native qualification active; their smoke checks passed. Contributor-local artifacts were not independently inspected. This does not establish full B, combined admission or GPU qualification.

**Next bounded task:** native node/list/ambient request exports on reviewed #303, then remaining prepared metadata and imported-to-owner alias resolution. Preserve explicit required-family coverage and account retained metadata once at its actual owner. The trusted Harness snapshot must establish lifetime/backing validity, deduplicate actual backing rather than registrations, and meter input-sized enumeration/validation before checked C+B+H+D enforcement. Retain separate work gates and native authority; remaining operation/control integration follows. Projection-copy audit stays closed and additional setup cost is acceptable for long-running focal models. #75/#111/#123 remain deliberately held. Earlier pending/next labels below are historical where they conflict.

**Prepared CPU backing exports (awaiting review, 2026-11-12):** continues #302
review 5880581671. Common launch-context queries expose actual host buffers and
captured array identities, with separate family coverage and explicit incomplete
host metadata. Imports/external/raw bindings cannot certify complete owned backing.
Records are embedded in existing binding rows and included by existing sizeof-based
capacity accounting. Main 0e82ebe0 (#300 integrated) is reconciled by normal merge
f0e1e4b8; #301/#302 remain provisionally accepted and unmerged. Next: node/list/ambient
exports, remaining metadata and alias resolution, trusted Harness lifetime/coverage,
then combined admission. No full B or GPU qualification is claimed.

**Maintainer integration — 2026-11-12:** #300's borrowed-resource audit is accepted and integrated by the merge containing this record, preserving `e540a8712c176c06d2f5729da2aa6602d67ec4cb`. Native 43276619607 passed all 12 jobs; smoke 43276619735 passed. Personally inspected 115 passing regression tests (29/29/29/28) and database job 131388302021 with addressed_reads=24/private_reads=0. Main includes #299 owner bootstrap admission and now the [borrowed-resource audit](../engine/docs/BORROWED-RESOURCES.md). #301 CPU record interface remains provisionally accepted at `63a46aab` (review 5880096613), and #302 array/root exports at `aa48a2e4` in [review 5880581671](https://github.com/Human-Cognome-Project/human-cognome-project/pull/302#pullrequestreview-5880581671). Both remain unmerged with native qualification running; their smoke checks passed. Local archives remain contributor-reported, not independently inspected. Neither a complete B ledger nor combined admission is built.

**Next bounded task:** prepared-invocation backing exports and node/list/ambient reservations on reviewed #302. Preserve explicit required-family coverage, owner lifetime and request/rounded extent distinctions. Resolve imported registrations to actual backing owners before deduplication; account runtime metadata once. Missing coverage or unresolved ownership keeps the complete ledger unavailable. Then assemble the trusted lifetime-valid Harness snapshot, enforce checked C+B+H+D with separate work gates and complete remaining operation/control integration. The projection-copy audit stays closed; additional setup cost is acceptable for long-running focal models. #75/#111/#123 remain deliberately held. Earlier pending and next-task labels below are historical where they conflict.

**Array/root owner exports (awaiting review, 2026-11-12):** continues #301 review
5880096613 with captured Ndarray identities and native tree-root exports through
common ProgramImpl. Released/reset/foreign records remain explicit; imports are
unresolved registrations, not certified backing. Incremental root-record metadata
is reported once per runtime. Prepared invocation and node/list coverage remain
unavailable; no complete B ledger or combined admission is claimed. Main b2eb86c7
(#299 integrated) is reconciled by normal merge ca24735f; #300/#301 remain unmerged.
Next: prepared invocation and node/list exports, alias resolution and trusted
Harness coverage/lifetime, then combined admission. The projection-copy audit stays closed.

**Maintainer integration — 2026-11-12:** #299 is accepted and integrated by the merge containing this record, preserving reviewed head `5771326e4992889c3b9c16b8b98ee752ae4d0d1a`. Native 43274126767 passed all 12 jobs; smoke 43274126747 and warm 43274126853 passed. Personally inspected regression logs total 115 passing tests (29/29/29/28); database job 131379495998 reports addressed_reads=24/private_reads=0. #298 is already merged at `319f892a`. #300 audit is source-accepted at `e540a871` under review 5879635043 and #301 common/CPU allocation interface is provisionally accepted at `63a46aab` under [review 5880096613](https://github.com/Human-Cognome-Project/human-cognome-project/pull/301#pullrequestreview-5880096613); both remain unmerged with native qualification active. Local archives remain contributor-reported, not independently inspected. Main now includes owner bootstrap admission, not the pending native record interface or complete B ledger.

**Next bounded task:** actual native owner backing exports on reviewed #301, including array/tree-root, node/list and prepared-launch families. Resolve imported registrations to actual owners before deduplication; record identity alone is not backing identity. Preserve explicit coverage and unavailable status, lifetime validity and retained metadata accounting. Then assemble the trusted Harness snapshot, enforce checked disjoint C+B+H+D admission and complete remaining operation/control integration. HCP model code remains backend-independent. Initial-projection copy audit stays closed; additional setup cost is acceptable for long-running focal models. #75/#111/#123 remain deliberately held. Earlier pending and next labels below are historical where they conflict.

**Previous disposition (historical):**

**Maintainer disposition — 2026-11-12:** #298 is accepted and merged at `319f892a1aa35e29597e89e461c0512eba233e33`. Native 43268613665 passed all 12 jobs; smoke 43268613606 and warm 43268613622 passed. Personally inspected regression logs: 115 passing tests (29/29/29/28); database job 131360157711 reports addressed_reads=24/private_reads=0. #299 owner integration is provisionally source-accepted at `5771326e` (review 5879484896), but native qualification remains active and it is unmerged. #300's five-file documentation audit is accepted at `e540a871` in [review 5879635043](https://github.com/Human-Cognome-Project/human-cognome-project/pull/300#pullrequestreview-5879635043); smoke passed, native is active, and it remains unmerged. Local probe archives are contributor-reported, not independently inspected.

**Next bounded task:** implement the common native allocation-record contract and CPU implementation/tests authorized by #300: original request versus rounded extent, live/retired/unknown status, explicit import ownership and validity across device lifetime/reset/reuse. Unsupported coverage is unavailable, never zero; HCP model code consumes one interface. Then export actual owner backing (including tree/node/list and prepared-launch families), assemble the trusted Harness ledger and enforce checked combined C+B+H+D admission. Resolve aliases and pool/suballocation overlap at the owning boundary; include new ledger storage in the policy and keep backing validity distinct from publication generation. Do not query dead device pointers to test expiry. This is scoped accounted-byte work, not a process-wide profiler. Remaining operation/control integration follows. The projection-copy audit stays closed; additional setup cost is acceptable for long-running focal models. #75/#111/#123 remain deliberately held. Earlier pending and next-task labels below are historical where they conflict.

**Maintainer integration — 2026-11-12:** #295–#297 are accepted and integrated by the merge containing this record, preserving original commits through `272e160d56201fd1f93353c5ba22efd88f0ef69d`. #297 review [5878815959](https://github.com/Human-Cognome-Project/human-cognome-project/pull/297#pullrequestreview-5878815959) found no blocking source defect. Native 43252923816 passed all 12 jobs; smoke 43252923333 passed. Personally inspected regression logs total 115 passing tests (29/29/29/28); database job 131305209894 reports addressed_reads=24/private_reads=0. #295 native 43245334785/smoke 43245334673 and #296 native 43249326537/smoke 43249326530 also passed. Local archives remain contributor-reported, not independently inspected. This accepts binding setup, the accounting inventory and checked initial-map work prepayment, not complete owner-resource, GPU or performance qualification.

**Next bounded task:** track actual domain bootstrap request bytes with an outer tracker whose lifetime safely covers domain/control-block destruction, and establish a trusted disjoint borrowed-resource ledger. Then enforce combined accounted-byte admission using those disjoint components and selected live requests; do not sum overlapping snapshot, retained, peak or cumulative-work counters. Preserve checked arithmetic, pre-allocation refusal, reclamation, native state and exact retry controls. Remaining operation/control integration follows. The projection copy audit is closed. Additional setup work remains acceptable for long-running focal models; reducing setup totals is not an acceptance gate. #75/#111/#123 remain deliberately held/deferred.

**Native allocation records (awaiting review, 2026-11-12):** #300 review 5879635043
accepts a CPU-first common native contract. This contribution adds explicit record
status/ownership and separate original-request/extent fields, with device-instance
and reset-epoch value tokens checked only through a known-live owner. CPU supplies
the records and retained metadata; unsupported backends report Unavailable. Tests
cover alias/import/retirement/reset/address reuse and registration-failure retry.
See [native record contract](../engine/docs/BORROWED-RESOURCES.md#cpu-allocation-records-awaiting-review-2026-11-12). Main `9025c301` (#298 integrated) is reconciled by normal merge `2a919e22`;
#299/#300 remain reviewed but unmerged. Next owner backing exports, trusted Harness
coverage/lifetime, then combined admission; no complete B/GPU acceptance is claimed.
**Borrowed backing audit (historical contribution, 2026-11-12):** #299 review 5879484896
accepts owner bootstrap provisionally and authorizes the trusted native B ledger.
The source audit identifies missing common allocation extent/lifecycle queries,
private SNode/node-pool and prepared-launch backing, and incomplete per-harness
coverage. A focused CPU probe confirms alias overcount, cross-device numeric-ID
collision and retained size metadata after release. See [borrowed resources](../engine/docs/BORROWED-RESOURCES.md) for source pointers,
explicit exclusions, validity requirements and the bounded native-hook sequence.
No B ledger or combined gate is implemented by this audit. Next implement native
request/lifecycle observation and owner backing exports before assembling trusted B;
then enforce combined admission. #298/#299 remain open with native CI active.
**Owner bootstrap integration (historical contribution, 2026-11-12):** continues from
#298 review 5879152987 on `386be0a0`; #298 remains open while hosted qualification
finishes. Owner admission now gates actual outer tracker/domain control-block
requests and reports them separately from selected owner requests. Both bootstrap
boundaries precede owner construction/native mutation. Later constructor refusals
and allocation exceptions release bootstrap storage while preserving prepaid work;
selected weak references retain the tracker through final release. See [adoption accounting](../engine/docs/ADOPTION-ACCOUNTING.md#owner-bootstrap-integration-awaiting-review).
Next: the trusted disjoint borrowed-resource ledger, then combined accounted-byte
admission and remaining operation/control integration. Both builds and all 47 scoped CPU checks passed without warnings; this new
integration evidence is recorded separately from the accepted helper evidence.
**Bootstrap tracker prerequisite (historical contribution, 2026-11-12):** a new shared
native helper accounts for its own outer allocation and the actual rebound
reservation-domain/control-block request, with lifetime through the final weak
release. It keeps bootstrap and selected requests disjoint. See
[shared support](../common/README.md#domain-bootstrap-tracker-awaiting-review) for the contract and standalone refusal/unwind/lifetime coverage.
This contribution starts from integrated main `f20acbb8`; owner adoption still
uses its existing factory. Next wire the helper into owner admission with native
unchanged-state/retry evidence, establish the trusted borrowed-resource ledger,
then enforce combined accounted bytes. No complete owner-resource claim is made.
**Historical handoff records below:** earlier pending, awaiting-review and next-task statements are source-pinned history, superseded by the disposition above.

**Maintainer integration — 2026-11-12:** reviewed #290–#294 are integrated by the merge containing this record, preserving original commits through `32fe9928cdbed11b5092724d81f3bfbff07f0b9d`. #290's retry 43225419105 and smoke passed. #291/#292 native/smoke passed. Corrected #294 native 43240639938 passed all 12 jobs and smoke 43240639817 passed. Personally inspected #294 logs: 115 regression tests (29/29/29/28), and database job 131262194888 reports addressed_reads=24/private_reads=0. #293's original GCC 11 cleanup failure and #290's original unavailable-log failure remain historical; corrected/retried evidence does not relabel them.

#295 remains provisionally source-accepted at `c118e6ef` under [review 5877025531](https://github.com/Human-Cognome-Project/human-cognome-project/pull/295#pullrequestreview-5877025531); its native qualification is still running. #296's documentation inventory at `c43de241` is source-accepted in [review 5877302279](https://github.com/Human-Cognome-Project/human-cognome-project/pull/296#pullrequestreview-5877302279); its smoke passed and native run is active. Neither is integrated here. This does not establish complete owner-resource, GPU or performance acceptance.

**Next bounded task:** implement the reviewed work-component correction in #296: preserve the input byte census, replace only the two initial map work components with checked fresh-map demand, and prepay the projection copy once. Expose the breakdown and define the bounded fixed-construction policy explicitly. Extend existing zero/one-short/exact and overflow/refusal/reclamation/native-state/retry controls. Then establish domain bootstrap tracking and a trusted disjoint borrowed-resource ledger before enforcing combined accounted-byte admission. Do not sum overlapping snapshot, retained, peak and cumulative-work counters. Remaining operation/control integration follows.

Additional setup work is acceptable where it benefits long-running focal models; lower setup totals are not an acceptance gate. The initial-projection copy audit is closed. #75/#111/#123 remain held/deferred. Earlier dated pending, integrated and “next” labels below are historical and superseded by this record where they conflict.

**Map copy-work contribution (awaiting review, 2026-11-12):** implements #296
review 5877302279's checked component replacement. Projection work is retained
once; fresh occurrence/field map work is prepaid separately and exposed in the
result. The byte census and selected request/allocation-work limits are unchanged.
Fixed units explicitly cover bounded header/scalar/control initialization. Empty,
unequal-input, overflow and pre-allocation refusal/retry controls accompany the
change. Both builds, 47 scoped CPU checks and six standalone compiler CTests passed
without warnings; see admission for source-pinned evidence. Main through #294 is
included by normal merge `9acdd5fb`. Next: domain bootstrap tracking and a trusted
disjoint borrowed ledger before combined admission; operation integration follows.

**Binding setup contribution (awaiting review, 2026-11-12):** continues from #294
review 5876572990 at `32fe9928`, including current main `7bf08034` by normal merge
`cdcf28e0`. The shared owner setup meter now covers binding/coordinator buffer
reserves, map construction/reservation, staging and adoption capture under a
Bindings phase. Later operational staging/capture/matching allowances remain
separate; standalone unrestricted wrappers stay explicit. Expanded map/owner
refusal controls passed with both builds and all 47 scoped CPU checks, without
warnings. Source-pinned qualification is recorded in admission.
Next after review: complete the remaining setup/resource inventory and combined
caller/owner/borrowed accounting, then remaining operation/control integration.
This is not complete owner-resource acceptance; projection copy cleanup stays closed.

**Accounting inventory contribution (awaiting review, 2026-11-12):**
[The source audit](../engine/docs/ADOPTION-ACCOUNTING.md) maps all adoption operations after #295 and
resolves the initial-map distinction: input prepayment covers one logical row copy,
while the metered map constructor additionally counts reservation and nil-slot
initialization. Selected allocations are already gated. The proposed next change
replaces only map work components, retaining projection prepayment once and leaving
the input byte census distinct. Fixed-construction policy, domain bootstrap tracking
and a trusted disjoint borrowed-resource ledger must be explicit before a combined
limit; the inventory specifies that finite implementation boundary. Runtime code is
unchanged and accepted native baselines are not rerun for this documentation slice.

**Historical records below:** earlier pending, integrated and “next” statements are source-pinned history and are superseded by this disposition where they conflict. #75, #111 and #123 remain deliberately held/deferred. CPU acceptance does not qualify the full GPU path.


**Maintainer acceptance — 2026-11-12:** #285 and #286 are integrated into main at `087b6aff14d454c9ebafcda28c9e9243f596e4d2`, reviewed tip `49643f2a22bbb0076584e01d990a32ff7fe0acda`. Exact-head #286 native 43130677310 and smoke 43130677322 passed; #285 native 43121173964 and smoke 43121173792 also passed. All 12 #286 native jobs succeeded. Personally inspected regression logs total 115 passing tests (29/29/29/28); database job 130894721312 reports addressed_reads=24/private_reads=0. At that integration the active review queue was clear; #75, #111 and #123 remain deliberately held. Earlier provisional/pending labels below are historical and superseded by this acceptance. No GPU or performance qualification is implied.

**Earlier next task (superseded):** declaration and binding setup now have scoped source reviews through #295. Follow the current #296 accounting task above.


**Maintainer integration — 2026-11-11:** Reviewed #275–#277 and #279–#284 are integrated into main at `5beeb2cacf28c75cbecef385a0de1e877154bbc0`, preserving original commits through reviewed tip `09bafe48869ddf239e6e245d766c0c0e41a43364`. #279's fresh native 43115507493, viewport 43115507480 and smoke 43115507510 succeeded; #280–#284 completed their applicable hosted checks, including #284 native 43116769390 and smoke 43116769371. Original failed and stuck queued attempts remain historical, not relabeled. Earlier pending/integration labels below are superseded by this record. #285 is provisionally source-accepted at `7105c22e866af7c3cf5c1b2e452a8bf8bef643f8` (review 5866915489), targets main and awaits native qualification; its smoke passed. Next: initial tool/occurrence indexes and publication/setup costs, then membership callable/recursion, declaration/binding budgets, combined resource accounting and operation integration. No blanket GPU or performance acceptance.


**Maintainer reconciliation — 2026-11-11:** #278 is accepted and merged at `3cadbff286b0c4553808595f624f8a98add36682`, reviewed head `07f2d66763631afe8d62438351bfd7ece1f149c8`. Native 43087248989, smoke 43087248327 and viewport 43087248550 passed. Inspected native and viewport installation logs confirm the mirror-list rewrite and archive.ubuntu.com traffic. The earlier pending labels are historical. #279 identity/reference input text is source-reviewed and provisionally accepted at `11a4813759c1e384fa6b077499c9f06998c66f58` (review 5864859891); smoke/viewport are green and native matrix qualification is pending. #275–#277 and #279 remain unmerged. Current main at 6067c641 is brought into this stack by a normal merge; the combined head a75e3408 passed 45 scoped local CPU checks plus mirror/CI contract checks. Updated-head hosted qualification and maintainer integration remain pending. Next bounded work: remaining identity/comparison-formatting and membership traversal/callable audit, then complete setup, combined accounting and operation/control integration.


Status: maintainer implementation sequencing, updated 2026-11-10. This organizes the
accepted #194/#197 hierarchy and #170 operation contracts. The status table
distinguishes completed CPU slices from remaining work. Owners: #172/#177 (hierarchy/numerics), #156 (operations),
#145 (hardware qualification).

**Queue reconciliation — 2026-11-11:** Reviewed #268–#274 are integrated into main at `b05db31c2e591f8fbcd5c14dc7ddff14ef46b2e9`, reviewed tip `ce3642ee463beb76948a2497c9aeb50172c3267d`. Every head in that stack has successful native and smoke workflows; #272 warm also passed. #274 native 43030713058 passed all 12 jobs; inspected regression logs total 115 tests and database reports addressed_reads=24/private_reads=0. Earlier provisional/pending labels below are historical and superseded by this acceptance.

**Earlier review queue (preserved history):** #275 parent-value text, #276 contact/membership/focus text and #277 selection text are source-reviewed and provisionally accepted, but remain unmerged. Inspected native jobs 130564239034 (#275), 130638929459 (#276 retry) and 130648619590 (#277) failed during toolchain installation because azure.archive.ubuntu.com could not resolve, before product compilation. #276 viewport retry job 130638930090 was cancelled during dependency installation with the same DNS failures. Preserve these attempts; complete successful hosted qualification before integration. The active contribution attaches definition/occurrence identities and references to owner reservations, per #277 review 5863228338. Other identities/comparison formatting, complete setup, combined accounting and operation/control integration remain open. #75, #111 and #123 remain deliberately held.

## Reviewed baseline and limits

C3-2 is accepted and merged in #198 at `5ea9c76`, reviewed head `f4c5ba9`.
Final hosted run 41123391538/job 124295521781 at `904f2bc` passed 101/101 CPU
suites in 3355.27 seconds, both extra four-mode no-unroll matrices, compiler
collection/audit, 180 PostgreSQL-to-active checks and actual CPU-only backend
verification; all nine checks passed. Its [retained evidence](../engine/tests/live_hierarchy/refresh-v1/README.md)
keeps the earlier initialization failure and job-budget cancellation. Slice A
is complete for CPU structural refresh. CPU B1/B2 and private ordinary/bootstrap admission are accepted through #210;
focus/rebase and existing-field D7 atomic exchange are accepted through #219.
Field lifecycle, persistent exchange ownership and reserved projection reuse are accepted
through #259 with scoped resource/preparation gates; broader owner integration remains active. No manual
rerun of the accepted baseline is requested. CUDA refresh remains unqualified.

#195 is merged. Review of #196 at
`1af1cacef98d34928d8b0bbbbb5753c6790c61fa` found no new blocking source defect
in its scoped corrections. Its tested code pin is
`758ad053629a6ca9beea5422de659aa38ba15e48`; final documentation is separate.
All nine hosted checks subsequently passed. The maintainer independently
inspected native job 123743238316: 97/97 CPU-only tests in 1482.34 seconds,
all four extra no-unroll modes, 180 integration checks and actual CPU-backend
verification. #196 is accepted and merged at `68e4104`. Do not rerun this
baseline merely to obtain a second result.

The [contributor evidence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1af1cacef98d34928d8b0bbbbb5753c6790c61fa/engine/tests/cuda_local/README.md)
records 100/100 CPU tests on a CUDA-enabled substrate, 4/4 CUDA suites,
ten requested C3 GPU case selections, 180 NAS integration checks and 89 browser
checks. These are inspected local records, not reviewer-executed GPU tests or
hosted results. Full C3 logs and compiler artifacts remain local; committed
summaries/hashes identify them. Historical PTX audits are not final-source
reruns. The actual GPU scope is the explicitly enabled GTX 1070/sm_61 path;
normal builds retain the C3 CUDA guard.

The authorized wide-profile motion rule retains accepted displacement/dt for
positive dt and incoming velocity for zero dt. It intentionally discards
unpublished momentum. Preserve that rule in new references from accepted #196;
do not silently restore the earlier untrimmed-velocity policy. Force aggregation,
one integration, body publication precision and native activity remain coherent.
Exact stillness/crystallization is not required of every moving fixture.

The existing f32-to-f64 conversion probe still loses `0x1p-149` on CUDA.
No mixed-precision parity claim is accepted. The f64 hierarchy and this failing
conversion path must remain separately described.

## Delivery order

| Slice | Deliverable | Dependency and execution |
|---|---|---|
| A | C3-2 combined source/hierarchy refresh | Accepted in #198 with complete hosted CPU evidence; new-body starts remain private fixtures. |
| B | Native admission and candidate contact/tick transaction | Private CPU ticks, placement, admission/bootstrap, focus/rebase and existing-field atomic exchange are accepted through #219. Field lifecycle is accepted in #221. |
| C | Enduring operational owner and letter commands | Private exchange owner and scoped resource/preparation gates accepted through #259. Complete remaining constructor/setup limits and combined resources, then remaining-operation integration. |
| D | Observable same-execution study | Attach-before-start, step/run/pause and optional pacing; fixed-study controls may develop earlier, but live Add depends on C. |
| P | CUDA mixed-precision conversion repair | Independent narrow backend work; local GPU evidence required. |
| E | Integrated operation and hardware evidence | Exercise completed core slices on CPU, then the same path on GTX 1070. Docker release follows separately. |

Each slice has a focused PR and retained source-pinned evidence. Do not fold
Docker, a new GUI, new data population or a new numerical policy into A.
No routine permission step is added to the accepted implementation scope.

## Next agent task — 2026-11-05

Updated **2026-11-10**. Integrated main is accepted through #259,
reviewed source `a2636cad6e85b9582f7e37aa1dd537bbd7b5c430`.
Native 42874078745 and smoke 42874078677 passed. Inspected regression logs cover
115 tests; database records 180 checks with zero private reads; all compiler
jobs passed. [Acceptance record](../engine/tests/admission/README.md#maintainer-integrated-acceptance--247-through-259-2026-11-10)
preserves source/run pins and local/hosted distinctions.
Do not rerun the accepted baseline merely to continue.

Preparation gates cover hierarchy sealing, capture, commands and staging.
Adoption input admission and selected actual allocation limits cover binding/
coordinator buffers, map outer stores and setup copies, declaration-table backing
and shared declaration/catalogue object/control-block requests. Shared allocators
retain accounting through final weak release; detached table backing does not
borrow the source owner's quota. These are not complete constructor limits.

**Accepted continuation:** #242's five unique-object gates and #243's retained projection-table gates are integrated. Both projections explicitly attach occurrence, exposure and active/spare parent backing; ordinary snapshots detach accounting and moves retain the domain lifetime. These completed gates need not be reimplemented.

**Combined acceptance:** #245's projection setup work gate and #246's membership contribution-table/temporary graph-node allocation limits are integrated on #246's full green stack. The parent #245 workflow remains recorded as failed with all 11 listed jobs passing and no final aggregate job; cause is unestablished. Do not relabel it green or rerun its baseline merely to continue.

**Completed scope:** retained contribution backing and temporary map/set node requests are admitted before allocation. Nested payload, traversal/callable/stack costs and other setup work remain open.

**Integrated acceptance — 2026-11-10:** Integrated at `d85213d2744a9ad4bb7cb733d7ad61dfef7e1ea9` through #259, reviewed head `a2636cad6e85b9582f7e37aa1dd537bbd7b5c430`. Native 42874078745 and smoke 42874078677 passed; all 12 native jobs succeeded. Inspected regression shards passed 29 + 29 + 29 + 28 = 115 tests; database log reports addressed_reads=24/private_reads=0. This accepts the reviewed #247/#250/#252–#259 allocation stack together. Earlier provisional reviews and source-pinned local evidence remain in the PRs and admission record. No GPU qualification is inferred.

**Provisional dependency:** #261 at `942c93aaa5f4487bd7abcecd0b6f9fb4cca64c9e` is accepted for bounded continuation by [review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/261#pullrequestreview-5849608177), with no blocking findings. Temporary catalogue graph addresses need not be repeated. Smoke 42903689287 passed; native 42903689200 remains running at review inspection. The earlier missing-focus fixture failure remains preserved. Integrated acceptance remains through #259.

**Provisional dependency:** #262 at `3e04a02b07a4aa2872e2d974c39cc0d98b01a7da` is accepted for bounded continuation by [review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/262#pullrequestreview-5850532407), with no blocking findings. Retained recipe addresses need not be repeated. Smoke 42912109232 passed; native 42912109277 remains running at review inspection. Integrated acceptance remains through #259; #261's earlier fixture failure remains preserved.

**Provisional dependency:** #263 at `8647cfc77fd00f9cb2cf7ac0a8b3d9619c06dfdf` is accepted for bounded continuation by [review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/263#pullrequestreview-5851136271), with no blocking source findings. Smoke 42917037200 passed; native 42917037269 was in progress at review inspection and is now confirmed passed, alongside smoke. That review confirms #262 native 42912109277 passed; earlier pending observations remain historical. Preserve #263's post-PASS cache-lock warning and #261's fixture failure. Integrated implementation acceptance remains through #259 pending stack integration.

**Continuation dependency:** #263 is now maintainer-approved in the local continuation instruction, but still open/unmerged at inspection. #264 at `f52506c2f4a4e3ee5a683f1624651330763ec650` supplies top-level recipe tables and awaits review; do not label it accepted. Its smoke 42925890864 and warm 42925891058 passed, while native 42925891067 was running at inspection. Its 40 local CPU checks and two preserved compiler failures remain source-pinned in admission evidence. Continuing work is stacked and does not merge these dependencies.

**Provisional dependency (2026-11-11):** #265 at `21ae236fe19f8c4721ef46fbc602004014e730cb` is accepted for bounded continuation by [review 5851571884](https://github.com/Human-Cognome-Project/human-cognome-project/pull/265#pullrequestreview-5851571884), with no blocking findings. #264 is also provisionally accepted by [review 5851571748](https://github.com/Human-Cognome-Project/human-cognome-project/pull/264#pullrequestreview-5851571748); earlier awaiting-review statements are historical. #265 smoke 42928854772 and warm 42928854774 passed; native 42928854860 was running at review inspection. Integrated acceptance remains through #259 pending dependency integration. Preserve earlier compilation failures and cache warnings separately.

**Provisional dependency:** #266 at `97ab2aafd4406f4d049397509de1ca4ccf54d4e1` is accepted by [review 5851957425](https://github.com/Human-Cognome-Project/human-cognome-project/pull/266#pullrequestreview-5851957425), with no blocking findings and explicit permission for retained recipe UUID work. Smoke 42935015351 and replacement viewport 42935016359 passed; warm 42935015340 is now confirmed passed. Native 42935015396 remains running at continuation inspection. The earlier unsupported-runner failure is preserved, with replacement-browser acceptance superseding its pending status. Integrated implementation acceptance remains through #259 pending stack reconciliation.

**Accepted contribution (#267):** retained recipe UUIDs select the destination allocation domain before payload copying. Uuid stores an engine-independent allocator-aware string; str() returns its const reference and construction accepts string_view with immediate copying/normalization. Explicit ordinary-string conversions preserve SQL, key formatting and viewport encoding. Recipe-only attachment covers publication/owner/creator, tool refs/epochs/authors, parent/member refs, geometry and occurrence/focal-field scopes. Ordinary copies detach and moves retain lifetime. The shared Uuid type/layout changes affect all containing rows; other UUID payload remains unattached and separately scoped. Independent request, complete recipe/encoding and v1/v2 refusal/reclamation/exact retry/lifetime checks cover the selected recipe scope. See [scope](../engine/docs/OWNER-RESOURCES.md#recipe-uuid-allocation-domain-contribution-awaiting-review).

**Integration update (2026-11-11):** Reviewed #261–#267 are integrated into main at `4c0c3c56ea83c7868a62c7dd41de10d183053ec5`, preserving #260. #267 review 5858105951 found no blockers. All four hosted workflows at reviewed head `7d9a7e484d923d17edc223d95007171b273c2680` passed: native 42937702239 (12 jobs), warm 42937702260, viewport 42937702136 and smoke 42937702124. This supersedes earlier provisional/pending status observations below; their failures and source-pinned evidence remain historical. Continue from current main with the remaining projection UUID slice below.

**Provisionally accepted (#268):** remaining retained projection UUID fields: study_, occurrence/provenance owner-study IDs, occurrence/byte/complete-character ToolRefs, and active/spare parent contribution study/field scopes. Reuse explicit pre-allocation Uuid copies, preserve already attached recipe/address/path/text stores and detached snapshots/moves, and extend independent request and refusal/reclamation/exact-retry/lifetime controls. Declaration, catalogue, map, other owner UUIDs and input payload remain separate after this slice, ahead of complete setup, combined accounting and operation/control integration.

**Remaining sequence:** finish the inventoried map/recipe/input and UUID/address payload, preceding catalogue/declaration construction, graph temporaries and complete setup-work limits; then combined caller/borrowed accounting; then remaining-operation integration and same-execution controls (C/D below). Each handoff must name the next concrete slice and the remaining inventory. Do not reimplement accepted gates or add their overlapping domain report to the retained census. Gate before allocation/work and preserve cleanup, retry and exclusive synchronous access. Shared counters are not thread-safe; keep domain overhead and allocator/exception costs separate. See [OWNER-RESOURCES](../engine/docs/OWNER-RESOURCES.md).

**GPU sequencing:** the complete observable PoC still needs C/D integration before the same operation path is qualified on GTX 1070 in E. Existing bounded GPU experiments and the independent conversion repair in P remain separately available. A declared f64-only study does not depend on mixed-precision repair. Transfer/pinning qualification remains under #145; the mini-release's supported-operation/backend list must be explicit. No new GPU task replaces the bounded allocation work above. Awake/asleep/state-on-demand research (#248/#251) remains deferred.

The harness remains borrowed. #229 stays open for further factoring; its first
kernel extraction is complete. Layered onboarding is integrated in #236.

Remaining work is **slice C: finish resource gates and operation integration**:

1. Maintain one prepared execution with trusted logical occurrence/field bindings
   derived from actual admission claims. Publish projection exposure and mappings
   coherently after successful native edits; rejected edits retain the old owner.
2. Make preparation reusable across admission, explicit exchange, removal/reuse,
   focus/rebase and controlled restart under D1–D7. Preserve survivors, dirty
   history, pending work and generation semantics.
3. Account for complete owner resources, including host commands, alternate maps,
   projection data and hierarchy preparation alongside native storage. Private
   transaction vectors outside the scratch manifest are not complete accounting.
4. Qualify repeated operations and rejection/retry on the same execution, then wire
   same-execution controls in slice D. Do not use legacy FixedStudy reconstruction
   as operational Add.

The accepted [declaration](../engine/docs/EXCHANGE-CONTRACT.md),
[source binding](../engine/docs/EXCHANGE-BINDINGS.md),
[native accounting](../engine/docs/EXCHANGE-ACCOUNTING.md) and
[atomic coordinator](../engine/docs/ATOMIC-EXCHANGE.md) are the existing primitives.
Do not reimplement their completed D7 checks. #221 adds field lifecycle but does
not itself create an enduring owner or qualify complete owner resources. The
owner increment adds the repeated-exchange projection lifecycle. Projection reuse
and its capacity census do not account for all remaining owner resources.

The contracts below retain required behavior for each slice; imperative wording
in an accepted slice does not reopen its completed implementation. Local evidence
permits scoped provisional continuation; hosted findings must be reconciled before
final acceptance. Actual GPU qualification and Docker release remain later work.

**Dependency review (2026-11-11):** #268 review 5858272490 accepts head
`864eabe731f3238302ac6505516fa6cad4bd4e8e` for bounded continuation, with no
blocking findings. Smoke 43015222103 passed; native 43015222274 remains running
at inspection. Its post-PASS cache warning is preserved. Integrated acceptance
remains through #267; this contribution is stacked on #268 without merging it.
**Provisionally accepted (#269):** retained declaration UUID
payload in LetterExchangeContract owner/recipe identity, outgoing/incoming source
occurrences and references, parent references and leaf references. Audit both
collect and explicit domain-copy paths before allocation; preserve ordinary
snapshot detachment, moves, exact declaration/matching behavior and independent
request/refusal/reclamation/retry/lifetime controls. Catalogue/map/other owner
UUIDs and input payload remain separate; no complete setup or combined resource
claim follows from this contribution.

**Dependency review (2026-11-11):** #269 review 5858547912 accepts head
`f6830b9d404126cb14ee3a2a07db9896cee47936` for bounded continuation with no
blocking findings. Smoke 43017931238 passed; native 43017931472 remains running
at inspection. #268 remains provisional. Integrated acceptance is through #267.

**Provisionally accepted (#270):** retained catalogue UUID payload in
MembershipFields: study/recipe identities and contribution occurrence/group
scope/revision references. Construct identities directly with the destination
domain and select it before contribution payload allocation. Preserve ordinary
detached snapshots, moved lifetime, exact graph outputs, address/table attachment,
independent requests, refusal/reclamation/retry and cycle/deduplication controls.
Temporary graph-key UUIDs deliberately remain detached in this bounded slice.

**Dependency review (2026-11-11):** #270 review 5858692092 accepts head
`065958cb068f453ecc17693850693275aede3b21` for bounded continuation with no blockers.
Smoke 43020338422 passed; native 43020338513 remains running at inspection.
#268/#269 also remain provisional; integrated acceptance remains through #267.
**Provisionally accepted (#271):** temporary catalogue graph-key UUIDs in tools, state,
reached and ancestor-target sets. Extend the independent graph witness to count
UUID requests separately from addresses, distinguish temporary/retained overlap,
and prove prepayment, diamond deduplication, duplicate insertion, cycle rejection,
all allocation-failure cleanup and exact retry. Map/other owner UUIDs and input
payload remain separate before full setup, combined accounting and operation/
control integration.
**Dependency review (2026-11-11):** #271 review 5859029648 accepts head
`768d530b4e140c9fc96bfc7ce13fe7a57c4b739c` for bounded continuation with no blockers.
Smoke 43022851916 passed; native 43022851847 remains running at inspection.
The graph witness combines allocation observations with domain telemetry; only
its expected structural counts are independent of that telemetry. Its initial
failure and comparison-formatting gap remain preserved. Integration is through #267.
**Provisionally accepted (#272):** ExchangeMap retained slot UUIDs
for occurrence study and field scope across owner/coordinator maps. Audit default
slot construction, explicit setup copies, reservation growth and assignment
before attaching payload; attachment after detached resize would be too late.
Preserve inactive-slot backing, allocation-free reuse/erase/swap, domain lifetime,
detached snapshots, refusal cleanup and exact retry. Other owner identities, comparison-formatting temporaries and
input payload remain separate before complete setup, combined resources and
operation/control integration.

**Provisionally accepted (#273):** retained projection input top-level
tables in StudyInput and StructuralStudyInput (nodes, definitions, occurrences,
selections, contacts, memberships and focal fields). Audit shared interfaces and
consumers before adopting allocator-aware storage; select the destination domain
before explicit owner copies. Preserve detached public snapshots, exact v1/v2
values and native handoff. Nested input arrays/text, comparison-formatting and
other setup payload remain separate before combined resources and operations.

**Dependency review (2026-11-11):** #272 review 5859234213 accepts head
`5ea60585234fbdea12a6f4441103d82884eb9417` for bounded continuation with no blockers.
Smoke 43026470580 and warm 43026470847 passed; native 43026470568 remains running
at inspection. Integrated acceptance remains through #267.
**Provisionally accepted (#274):** nested retained input arrays:
Definition components/parents and Selection parts. Preserve complete values,
detached public snapshots, domain lifetime and native handoff; attach storage
before explicit owner copies. Input text, other identities/comparison formatting,
full setup and combined resources remain separate before operation integration.

**Dependency review (2026-11-11):** #273 review 5859431800 accepts head
`8c142c3056736ba6a1a683b14ced8c79163a08ab` for bounded continuation with no blockers.
Smoke 43028610415 passed; native 43028610546 remains running at inspection.
Integrated acceptance remains through #267.
**Authorized text workstream after nested-input review:** retained input text in definition
IDs/parent values, occurrence IDs/definitions, selection aggregates/parts, contacts,
memberships and focal fields. Audit shared consumers; attach before copying, cover
inline/heap strings and terminators, preserve complete values and detached snapshots.
Other identities/comparison formatting, full setup and combined accounting remain
separate before operation/control integration.

**Dependency review (2026-11-11):** #274 review 5859635152 accepts head
`ce3642ee463beb76948a2497c9aeb50172c3267d` for bounded continuation with no blockers.
Smoke 43030712985 passed; native 43030713058 remains pending at inspection.
Integrated acceptance remains through #267.
**Provisionally accepted (#275):** retained input parent-value text.
The shared-consumer audit splits the text workstream into reviewable slices:
parent values first, preserving prepared public string outputs through explicit
conversions. Other input identifiers cross additional lookup/serialization paths.
**Authorized remaining text workstream:** remaining retained input text (definition and occurrence
IDs/references, selection aggregates/parts, contacts, membership and focal fields).
Audit the shared lookup and serialization consumers before adopting allocator-aware
strings; preserve exact values, detached snapshots and native handoff. Other
identities/comparison formatting, full setup and combined accounting remain separate.

**Dependency review (2026-11-11):** #275 review 5859805974 accepts head
`6bbae550f6e63a53f832a34449cf14008192e966` for bounded continuation with no blockers.
Smoke 43032906551 passed; native 43032906525 remains pending at review inspection.
Integrated acceptance remains through #267.
**Provisionally accepted (#276):** retained contact, membership and focal
field text, grouped by their shared preparation lookup boundary. Preserve public
lookup/output strings through explicit conversions and audit viewport callers.
**Authorized remaining work:** definition/occurrence IDs and references plus selection
aggregate/parts text. Audit public identity and serialization paths before adopting
allocator-aware strings. Other identities/comparison formatting, full setup,
combined accounting and operation integration remain separately inventoried.

**Dependency review (2026-11-11):** #276 review 5861623800 accepts head
`755595b21b3193c5a236c2c3c5c5fb5a30be1cf7` provisionally with no source blockers.
Smoke and native projection-values passed. Native 43034799670 failed before
product compilation on apt DNS resolution; viewport 43034798156 had the same
failure during Playwright dependencies and was cancelled before browser tests.
Maintainer requested retries successfully; preserve these failed/cancelled attempts.
Integrated acceptance remains through #267.
**Provisionally accepted (#277):** selection aggregate/parts input text,
plus requested membership.group.empty() cleanup avoiding an unnecessary copy.
**Active contribution (awaiting review):** definition/occurrence identity and reference text, with explicit preparation/public-output/viewport conversions. All 45 scoped local CPU checks passed; one post-PASS cache warning and both corrected initial failures remain in the admission evidence. This completes retained input text attachment, not all owner resources. Next: audit remaining owner identities/comparison formatting and setup work, then combined accounting and operation/control integration.


**CI dependency (2026-11-11):** #278 review 5864410183 accepts the source
correction at `07f2d66763631afe8d62438351bfd7ece1f149c8`; the maintainer inspected
native and viewport logs using archive.ubuntu.com after the mirror-list rewrite.
The full required hosted run and integration remain pending at inspection. After
integration, carry the repair into the #275–#277 stack and qualify the updated
code before merging. The identity contribution is based on #277 and does not
silently include the independent repair. Preserve earlier failed/cancelled runs.


**Combined-head audit (2026-11-11):** main `6067c641` is merged normally into
#279 at `a75e34084bed5fcfc24280b54111081d6440d58d`. The remaining-cost audit in
[OWNER-RESOURCES](../engine/docs/OWNER-RESOURCES.md#remaining-identitycomparison-and-setup-cost-audit-2026-11-11)
identifies comparison rendering, nil/temporary identity copies, by-value setup
arguments, graph recursion/callable costs and unmetered declaration/binding work.
Next concrete implementation: allocation-free ObjectKey ordering preserving
encoded ordering and invalid-address rejection, with an independent rendering
oracle and no-allocation controls. This audit does not change production behavior
or establish complete constructor/combined accounting.


**Ordering contribution (awaiting review):** #279 updated-head review 5865153858
accepts combined head `5f1ca0c3a6fdf3d4316ff861c521e92e15907dc1` provisionally
and authorizes allocation-free ObjectKey ordering. #279 is retargeted to main as
the integration PR; #275–#277 remain pending reconciliation after integration.
All 46 scoped local CPU checks passed, with one preserved post-PASS cache warning.
The ordering contribution preserves the rendered-key oracle and both-address
validation, with zero-allocation and malformed-input controls. Nil/containment,
temporary copies and traversal/setup accounting remain separate subsequent work.


**Validation contribution (awaiting review):** #280 review 5865274115 accepts
head `5e37be82a547dd4e88371cb927bea3effa3bb6e4` provisionally and authorizes
nonallocating nil/containment validation. The contribution removes their temporary
UUID/key rendering, preserving malformed-address rejection and containment
semantics with independent allocation and rendered-prefix controls. Both builds,
47 scoped CPU checks and two prior-source negative controls passed without warnings. Subsequent
scope remains detached identity/argument copies, membership callable/recursion
and declaration/binding setup work before combined accounting and operations.
#279 remains the main-targeted text-stack integration PR; queued hosted jobs do
not qualify integration and dependent PRs stay open until disposition.


**Adoption-copy contribution (awaiting review):** #281 review 5865407113 accepts
head `15db4b816456fb9ff299801daac42e1624b50ead` provisionally and authorizes
detached temporary identity/argument-copy work. Owner/binding constructors now
borrow row/field inputs during construction, retaining independent selected maps;
the temporary aggregate declaration UUID is explicitly reserved. Caller
preservation/source-death and existing refusal/retry/lifetime controls cover the
boundary. Remaining temporary identities and callable/recursive traversal plus
declaration/binding setup budgets follow before combined resources and operations.

**Projection temporary-identity contribution (awaiting review):** #282 review
5865626048 provisionally accepts `29b82129` with no blocking findings. Private
byte-expansion rows now borrow pinned character/byte references while source tools
remain stable; published outputs retain independent ownership. The direct probe
rejects prior-source UUID copies. Remaining initial projection indexes/provenance
and rendering temporaries need audit before claiming this boundary complete;
membership callable/recursion and declaration/binding setup budgets remain next.
No stack merge is inferred from provisional review or local evidence.

**Remediation and rendering continuation (2026-11-11):** #283 review 5866277807
reports no source blocker and green exact-head native/smoke; #280–#282 are also
green. #279's old runs were stuck queued; cancel/force-cancel returned 409 and
rerun 403. Close/reopen preserved its reviewed head and triggered native
43115507493, viewport 43115507480 and smoke 43115507510. Old attempts remain
preserved. Integration still requires new qualification and maintainer disposition.
The next bounded change removes temporary OccurrenceKey construction from initial
projection rendering, sharing unchanged validation with the public formatter.
Remaining indexes/provenance/equivalence and traversal/setup budgets remain open.

**Provenance/equivalence continuation (awaiting review):** #284 review 5866703067
provisionally accepts `09bafe48` with no blocker. Temporary initial-projection
lookup values now borrow pinned ToolRefs from stable input tools and retain only
owner entry/ordinals; published records still copy owned identities. Source-death
checks compare full references/revisions. Initial tool/occurrence indexes and
publication copies/setup remain separate; membership callable/recursion and
declaration/binding setup budgets precede combined resource/operation integration.
#279 fresh native qualification remains in progress; smoke/viewport are green.
No pending stack merge is inferred.

**Tool-index continuation (awaiting review):** #285 review 5866915489 accepts its
source provisionally at `7105c22e`; hosted native remains separate. Current main
`c2c168b3` is included by normal merge `9f88ce31`, preserving the integration-through-
#284 record and #285 evidence. Only four Markdown files differ in that merge.
The initial Tools index now borrows stable source ObjectKey values with the same
value comparator; separately copied lookup keys and duplicate source orders are
checked. Initial occurrence indexes/publication setup and membership callable/
recursion plus declaration/binding budgets remain before combined operations.

**Occurrence-index value continuation (awaiting review, 2026-11-12):** starts from
main `35814207` after accepted integration through #286. The ordered index keeps
its owned key but replaces duplicated StructuralOccurrence identity values with
stable source definition references and node metadata. Both recipe-version source-
death tests check complete published definitions/revisions and nodes. Owned index
keys, legacy/used-definition lookups and publication/setup costs remain separate,
followed by membership callable/recursion and declaration/binding budgets before
combined resources/operations. No prior accepted baseline is rerun merely to onboard.

**Legacy lookup continuation (awaiting review, 2026-11-12):** #287 review 5874475520
provisionally accepts `291e721b` with no blocker. The temporary ordered occurrence
value now carries the legacy source-row pointer directly, eliminating the second
legacy map and its duplicate keys. V1 source-death handoff checks distinct exact
positions/velocities and occurrence association; structural output remains independent.
Remaining owned occurrence/used-definition keys and publication/setup costs precede
membership callable/recursion, declaration/binding budgets and combined operations.
Main remains `35814207`; #287 is unmerged pending full hosted qualification.

**Used-definition lookup continuation (awaiting review, 2026-11-12):** #288 review
5874675639 permits bounded continuation at `8772552d`. The temporary set now borrows
stable definition keys from const input occurrence rows using value ordering;
publication still creates independent definitions. V1/v2 source-death tests compare
published IDs with an independent encoded-key set, covering deduplication/order.
The local source comparison removes 12 UUID-sized requests and 24 total allocation
calls for 12 distinct used definitions; public layouts are unchanged. See admission
for source-pinned qualification and limits. Main remains `35814207`; #287/#288 are
unmerged, with #288 smoke passed and native running at inspection. Remaining owned
occurrence-index keys and publication/setup costs precede membership callable/
recursion, declaration/binding budgets and combined resources/operation integration.

**Stable occurrence-key continuation (awaiting review, 2026-11-12):** #289 review
5874861380 permits bounded continuation at `34db84f1`. Ordered-occurrence keys
borrow IDs in source occurrence rows; provenance keys borrow selection part IDs.
The comparator preserves value order and lookup across distinct equal objects.
Synthesized aggregates are lookup arguments only in the changed ordered map;
active/equivalence indexes still own their keys. V1/v2 source-death controls reverse
input rows and verify published occurrence order. The local source comparison
removes 26 path-sized allocations over 13 byte rows, with unchanged public layouts.
See admission for qualification. Main remains `35814207`; #287–#289 are unmerged.
Next: active/equivalence synthetic-key lifetime and publication/setup costs, then
membership callable/recursion, declaration/binding budgets and combined resources/
operation integration.

**Selection-metadata continuation (awaiting review, 2026-11-12):** #290 review
5875081581 directs consolidation into the existing ordered metadata. Each row starts
inactive with no complete-character pointer; selection processing resolves aggregate/
part IDs by value, sets activity and attaches the stable single-parent ToolRef even
for inactive aggregates. Publication copies it into owned optional output. The
active/equivalence containers are removed; provenance remains unchanged. Local
source comparison records 8/28 fewer calls for aggregate/mixed exposures, while
ordered nodes grow 64→72 bytes. See admission for complete qualification and limits.

The remaining initial-publication audit is bounded: inspect the local
ProjectedOccurrence record copied into occurrences_ and the reusable OccurrenceKey
k; distinguish redundant staging copies from independently owned output identities.
Definition/Selection staging already moves. Retained recipe_, structural input,
legacy handoff and parent records have independent ownership requirements and must
not silently become views. Stop expanding initial-projection cleanup once this
boundary is explicit. Then membership callable/recursion and declaration/binding
setup budgets precede combined resources and operation/control integration;
projection allocation reductions do not complete the owner setup gate.

**Publication-copy boundary (awaiting review, 2026-11-12):** #291 review 5875329810
permits continuation at `f340c720` and confirms #287/#288 integrated at `b234514d`.
Normal merge `7cb31173` includes main without changing the tree. The occurrence
record constructs its owned key directly; a const reference to that local key serves
input text and parent construction before the completed record moves into output.
No moved-from read or output-vector reference crosses reallocation. V1/v2 source-
death tests check every parent key, field, ordinal and count. Source comparisons
remove 177 calls in both exposure modes; public and ordered-node layouts are unchanged.
See admission for qualification. #289–#291 remain unmerged; review/hosted checks apply.

**Initial-projection audit stop:** Definition and Selection staging already moves;
occurrence staging now moves after all consumers. Recipe, occurrence/provenance,
parent and v1/v2 public inputs require independent ownership; those stores and
remaining temporary lookup machinery are not reopened as a new cleanup sequence.
The next concrete owner-setup task is MembershipFields::collect's type-erased
recursive follow callable and traversal/stack budget. Preserve pinned-reference
checks, cycle detection, memoized reached sets, diamonds/repeated references and
exact contribution ordering/ownership. Its existing allocation domains are not a
complete traversal/setup limit. Then finish declaration/binding construction budgets,
combined resources and remaining-operation/control integration. Do not label these
initial-projection allocation reductions as completion of the owner setup gate.

**Bounded membership traversal (awaiting review, 2026-11-12):** #292 review
5875540117 authorizes callable storage and traversal limits together. Accepted main
`a4de248e` through #289 is included by normal merge `7be5b888`, with no file delta.
MembershipFields::collect now uses explicit DFS frames allocated through the existing
domain, bounded by tool inventory and the domain's byte/allocation-work allowance.
Owner adoption supplies its PreparationWork meter and reports a Membership phase.
Comparisons charge key payloads first; visits, memoized pin validation, insertion,
ancestor merging, owner lookup and output/relocation work are admitted before execution.
Cycle/memoization state and deterministic target order are retained. Standalone
collection and standalone bindings retain unrestricted work allowances; their paths
are not claimed as owner admission. Existing allocation domains remain attached.

Focused tests sweep all work and allocation refusal boundaries, teardown and exact
retry, check stale memoized pins/cycles, and traverse a 192-level chain with repeated
terminal reachability. The initial deep fixture used invalid private dependencies;
that failure is preserved and only fixture identities were corrected. The owner
setup sweep now covers Membership alongside the existing phases. See admission
for source pins, actual resource changes and qualification; this is not a timing or
physical-memory guarantee. Next: declaration collection and ExchangeBindings setup
work, then combined accounting and operation/control integration. The projection
copy audit remains closed and the complete owner setup gate remains outstanding.

**Declaration setup admission (awaiting review, 2026-11-12):** #293 review 5875958258
permits this bounded continuation. LetterExchangeContract::collect receives the
owner's setup meter, admitting scalar selection scans, occurrence-path/tool-reference
comparisons, source/parent/leaf copies, growth/relocation and match-work accumulation.
Exposure lookup is conservatively prepaid for the full selection count, and its
current owner-local value is reused. Reverse declaration copying and retained
declaration-table publication are metered as well. Declarations is a distinct owner
setup phase. Standalone collection/copies remain unrestricted and existing later
matches/capture allowances are not repurposed. See admission for qualification.

The declaration continuation also repairs #293 hosted projection-values job
131239777540 (native run 43234968384): GCC 11 exposed partial-allocation cleanup
failures hidden by the local Clang build. Named lifetime owners now precede nested
aggregate publication. Initial failure evidence is retained, and standalone GCC 11
and GCC 13 checks accompany the combined native CPU qualification. See admission
for final pins/results; this correction does not reopen the projection copy audit.

Next concrete slice: ExchangeBindings construction (buffer reservation, trusted/staged
maps and reserve_exchange_maps), then stage/capture under the shared owner setup
allowance. Replace owner-path UINT64_MAX gaps while keeping separately budgeted
operational capture and matching behavior intact. Exact refusal, cleanup, retry and
unchanged caller/native state controls remain mandatory. Declaration and membership
admission are scoped gates, not complete constructor or combined-resource acceptance.
Projection cleanup remains closed; operation/control integration follows the budgets.

## A. Coherent source/hierarchy refresh

The [C3-2 implementation plan](live-hierarchy-refresh-plan.md) is accepted in
#197 at merge `0eea42a`. It maps this slice onto prospective source references,
stable comparison identity, native repair/commit phases and executable acceptance.
The implementation is accepted in #198 at merge `5ea9c76`; the contract below
remains the boundary of that accepted numerical-fixture refresh foundation.

Owning contract: [production plan, section 4](production-hierarchy-response-plan.md#4-initialization-structural-changes-and-failure).
Start at `engine/src/field/prepared_update.cpp`, `live_hierarchy.cpp` and
their prepared storage/binding interfaces. The nonempty-update guard stays until
the combined operation is complete; removing it or uninstalling/reinstalling
around an ordinary update is not the implementation.

Provide one bounded owner-exclusive operation taking expected generation,
structural commands and a complete replacement hierarchy specification.
Refactor validation/staging so source and hierarchy inspect the same prospective
ledger before claims. Resolve pending command references there; derive exact
counts/coverage from the ledger. Account for simultaneous committed/prospective
surfaces and old-plus-new claims before any live mutation.

Match surviving comparisons by full identity, not row index. Preserve their
slots, selectors, old XYZ/mass history and pending work when unchanged.
Repair changed leaves and affected ancestors once from complete current or
prospective packets; do not globally reseed or erase unaffected lag.
Commit source, topology, ownership, history, adjacency, generation and required
invalidation together. Preserve surviving physical state. Ordinary rejection
leaves the old execution healthy; unexpected failure after live writes makes
it unready.

Acceptance: count-only changes above f32 distinguishability, mass changes,
reorder, contact edits, insertion/retirement/reuse, changed comparison/root
coverage, stale references, capacity/work exhaustion and injected late failure.
Exercise two/three levels, both CPU host paths and one/two workers, 32 reuse
rounds, no lost input, preserved survivors/history and stable prepared resources.
Fixture starts remain explicitly test-only here. This slice does not claim
nearest-free operational admission.

## B. Native admission and contact-safe ticks

The [accepted #199 implementation plan](native-admission-contact-transaction-plan.md)
maps this released slice to B1 candidate ticks, B2 certified placement and B3
combined bootstrap/admission. B1 is accepted in #200/#201; see
[contact-safe ticks](../engine/docs/CONTACT-SAFE-TICKS.md). B2 is accepted in
[#203](https://github.com/Human-Cognome-Project/human-cognome-project/pull/203),
superseding #202. B3 implementation is now released; candidate placement and
private generated-row staging alone are not structural admission. The accepted
#170 requirements below remain authoritative.

Owning contract: [core operation plan, sections 2–3](core-operation-readiness-plan.md#2-native-engine-admission-and-occupancy).
Reuse #175 current geometry/contact queries and the native numerical kernels.

Implement D1–D4 bootstrap, canonical batch order and nearest-unoccupied placement
using actual extents and current awake/sleeping occupants. New bodies start with
zero motion and an awake bit. Ordinary source recipes provide no world starts.
Use the accepted bounded nearest-distance certificate and explicit work budget;
a first-free ray or guessed radius does not satisfy the contract. Reject an
uncertified or over-budget result before native claims.

Stage candidate motion, contact coverage and consume/wake effects without
changing committed numerical state. Discover the explicit/derived contact union
against candidate positions, including sleeping peers; validate both adjacency
directions and all work/capacity limits before publishing the completed tick.
Reuse engine equations; no CPU replay, host rollback or second persistent
activity scheduler. Dynamic contact discovery feeds the following particle phase.

Acceptance includes empty/occupied focus, tangency, overlapping exclusion
surfaces, incomplete extents, batch occupancy, source-empty contact lists,
new contacts during motion and both index/block sides. Force candidate motion
to exceed contact capacity and separately exhaust discovery work: the operation
must reject with committed state, history, activity, generation and last report
unchanged, then permit a valid retry. Charge all candidate/live peak storage.
A/B must compose as one coherent admission boundary before operational Add ships.

## C. Enduring owner and source-to-live operation

Owning contract: [core operation plan, section 4](core-operation-readiness-plan.md#4-enduring-ownerworkbench-integration).
The current `assembly::ActiveSession` still owns a legacy `FixedStudy`;
its refresh replaces the assembly generation before validation. Do not wire
interactive Add to that rebuilding/republication path.

Maintain one prepared execution and bounded owner-local source/occurrence/native
bindings. Build a prospective diff and publish owner mappings only after the
engine commit succeeds. Two instances of one letter remain distinct; adding or
removing a third must not reset either survivor. Rejection retains the healthy
old owner handle and last completed report; successful changes invalidate stale
references coherently.

Wire retained coordinate-free letter recipes through native admission. Implement
the accepted removal/reuse, supported explicit aggregate/parts exchange, focus/
rebase and controlled restart operations as reviewable portions of this slice.
D7 exchanges target the outgoing logical centre, not study focus; genuinely new
occurrences target focus. Apply current-profile history/numerical requirements
rather than restoring obsolete discarded-residue behavior.

A fresh run requires no prior model state. Optional restart positions are
validated owner-bound hints under D5, not a general checkpoint implementation.
Preserve the manager's reject-before-lookup privacy boundary and existing stores.

## D. Observable study and command-line control

Use one active run owner and the existing completed-state capture interface.
A command-line operator or coding agent is the intended audience; a polished
launcher or new GUI is not an acceptance requirement.

Provide attach-before-start plus explicit start/pause/step/stop, bounded Add
through C, and optional wall-clock pacing independent of simulation dt.
Define when owner commands take effect at completed boundaries. Pacing must not
alter physical parameters, numerical tick order or activity predicates.
Expose actual backend, completed tick/generation and source identity.
Atomic `latest.json` updates must come from that same execution.

Test paced/unpaced equivalence for the same explicit tick/command sequence,
pause/step accounting, invalid commands, orderly stop and coherent captures
across successful/rejected edits. Keep native observation neutral.
Locally verify actual folder attachment and visible changes after Add; automated
fixture imports are not evidence that a person observed the running GPU flow.

## P. Mixed-precision CUDA repair

Start with `engine/tests/precision_test.cpp`, native precision lowering and
CUDA JIT FTZ/function attributes. Preserve the failing sign/boundary witnesses.
Isolate conversion from storage/transport and significand clearing; inspect
actual LLVM/PTX to establish where the subnormal input is lost. The blanket f32
FTZ setting is a diagnostic lead, not a proven final correction.

Implement the smallest backend correction that satisfies the existing
conversion contract. Do not alter the oracle, flush expected results, redefine
the domain or change all fast/strict math behavior merely to green the test.
Test both signs, signed zero, subnormal/normal boundaries, all supported
conversion directions, invalid/domain outcomes and mixed strict/default kernels.
Run CPU regression and actual GTX 1070 tests; retain final-source emitted-code
evidence. Keep mixed precision unqualified until this passes. This work need
not hold up CPU implementation of A–D or a declared f64-only study.

## E. Full operation evidence and separate release

For #156 completion, exercise every accepted operation row in #170 or record an
explicitly reviewed unsupported disposition; a static three-body capture does
not complete that matrix. Carry the same insertion, contact rejection,
survivor/history, owner, restart and resource cases to the actual GTX 1070.
Retain final-source LLVM/PTX, ordering negative controls, packet/reuse checks,
actual backend and no-fallback checks. Distinguish C++ allocation counters from
driver/residency observations. Pageable versus genuinely pinned transfer and
lifetime/cleanup remain explicit #145 work; no speed claim follows from
functional success. The GTX 750 Ti remains a separate investigation under the
[legacy CUDA image target](onboarding/RELEASE.md#ubuntu-image-targets).

Development and visual studies use the local native build and NAS PostgreSQL.
Use RAM-backed transient work within a measured memory budget, avoiding swap
pressure on the old disks. Keep credentials and NAS endpoints out of artifacts.

Deliver a [complete Docker download with a setup script](onboarding/RELEASE.md#downloadable-poc-and-setup)
for resource selection, configuration and first launch. Include the prebuilt
application, separate PostgreSQL service initialized from the retained paired
snapshots, notation and commands, source/image/fixture hashes and optional
prior-model inputs.

Ship binaries for [all standard GPU build paths](onboarding/RELEASE.md#gpu-binaries-and-local-tests).
Label untested builds **Untested** and let setup offer tests on every available
device and path. Include the two integrated-GPU laptops in the test plan.
Confirm the hardware and record the backend that runs on each.

File bundles under `docker/snapshots/<date>-<source-revision>/` using appropriate
large-artifact handling. Verify clean load/restore/run without rebuilding or
requiring a previous model state. Application/build/Docker work stays in a
separate PR.

Before publication, refresh applicable security fixes in builder/runtime and
PostgreSQL images, record base digests/package inventories and scan findings,
and validate the patched artifacts under the [release security requirement](onboarding/RELEASE.md#security-updates-before-publication).

The bounded mini-release gate is reproducible letter physics and observable
active execution with an honest supported-operation/backend list. It does not
require completion of analyst implementation/calibration or all deferred LoD work,
nor automatically close #156/#145. Analyst functions are conceptually designed;
their implementation structure must be engineered and calibrated against engine
results on real data structures, as clarified in
[architecture](../engine/ARCHITECTURE.md#analyst-design-and-engineering-status).
Any unsupported #156 operation remains explicitly tracked. Do not publish a
release merely because this plan exists.


## Documentation factoring after the engine PoC

**Superseded sequencing, 2026-11-08:** Patrick authorized layered onboarding while
the coding agent continues. The [onboarding plan](onboarding/ONBOARDING-PLAN.md)
moves status and detailed contracts into focused files, keeps universal rules in
root AGENTS and preserves existing anchors and history. This changes documentation
sequencing, not the engine task or qualification. The earlier decision follows
as historical context.

Reviewed 2026-11-07: defer broad AGENTS.md restructuring until after the engine
PoC release; correct misleading guidance as it is found. Keep the current queue,
authority/reading order and repository-wide invariants in AGENTS.md. Consolidate
detailed numerical, placement and model requirements into their owning contracts,
with explicit required-reading links for affected work. Preserve dated decisions,
acceptance evidence and existing link anchors; historical records explain the
development journey and are not disposable onboarding material. Verify that the
shortened entry point still leads new contributors to every applicable constraint.
This documentation work does not block the PoC or replace engine qualification.

### Hosted infrastructure follow-up — 2026-11-11

Review #277/5863228338 authorizes a separate bounded investigation of repeated
package-mirror DNS failures. Main `05635f07` reconciles accepted #268–#274; #275–#277
remain provisional and unmerged. The active CI-only repair replaces exact Azure
Ubuntu archive URLs with the primary archive before existing native/viewport
package installation, preserving signing configuration, toolchain versions and
acceptance gates. Local mirror and orchestration checks pass; hosted qualification
remains required. See [evidence and limits](../engine/docs/HOSTED-CI.md#ubuntu-archive-resolution-repair-2026-11-11-awaiting-review).
Definition/occurrence identity text remains queued after this independent repair;
no allocation implementation is changed by the infrastructure contribution.

</details>
