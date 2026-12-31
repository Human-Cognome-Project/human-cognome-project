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

**31 December 2026 · [#660 reviewed](#folded-study-review-for-660).** The [isolated #658 seed](glyph-function-seed-review.md#review-of-658) supplies both the [simple control and the two complex PoC levels](core-local-study-continuation-plan.md#matched-native-tests). The retained seed is unchanged.

### Endpoint participation in the isolated seed

**[#650 at `6f352662`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/6f352662b680431f5b5af65bbbb013e07040e19f) · Partial result.** The [isolated trial](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8224432976) demonstrates the reciprocal changes and full weight of a chosen function. The [host projection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function_readback.cpp#L279-L330) ends before Warm publication or a live tick. [Hosted Linguistics inventory](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52772613534) passed.

The [agent's trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function-trace.txt#L5-L17) reports 2,772 existing identities preserved, 2,710 function identities for 2,707 presentations, 35,336 changes on the first pass and zero on repeat. The proposed IDs are local to this trial. The two examples with several roles come from explicit seed evidence. They do not establish coverage of every language or numeral system.

I reproduced the three new seed tests, both [change digests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function-trace.txt#L5-L13), the 22,893 ordered occurrences and the selected role weights from reconstructed inputs. In a second C++ check, I exposed the underlying Core definitions alongside the glyphs. The bare `-` and Hebrew `״` contributed **0 instead of 2 and 4** to their respective endpoint fields. Their selected uses still contributed correctly. Giving each bare glyph one copy of its common ordered construction in memory restored those weights while all 19 non-Core membership fields stayed identical. This is a host check, with no new database restore or device run.

**Reproduction at [`6f352662`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/6f352662b680431f5b5af65bbbb013e07040e19f).** Keep the six Core group definitions and use the same native [projection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/engine/tests/snode_comparison/bindings.h#L97-L168). Select the four folded glyphs below, the five separate use records `02.ZZ.ZZ.00.CJ`, `02.ZZ.ZZ.00.CK`, `02.ZZ.ZZ.00.CL`, `02.ZZ.ZZ.00.MS`, `02.ZZ.ZZ.00.MT` and the three distinct Core definitions in the table. Inspect the glyph's own source and receiver entries in each open `SiblingDefinition` field. Exclude the endpoint's own contribution from this measurement.

| Presentation | Glyph ID | Core definition | Observed weight each way | With one shared construction |
|---|---|---|---:|---:|
| English A | `02.00.00.00.03` | `00.00.00.00.23` | 2 | 2 |
| French A | `02.01.00.00.03` | `00.00.00.00.23` | 2 | 2 |
| English `-` | `02.00.00.00.2G` | `00.00.00.00.1j` | 0 | 2 |
| Hebrew `״` U+05F4 | `02.10.10.00.0l` | `00.00.00.01.MW` | 0 | 4 |

**Why the original check passed.** The [seed](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function_seed.py#L116-L152) gives a multi-role presentation memberships in its functions. Only a selected use has an ordered path through one of them. The [reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function_readback.cpp#L37-L77) fetches records through both kinds of link but constructs occurrences only from ordered inputs. The unqualified glyph therefore reaches its function fields while the projection misses the endpoint and applicable byte memberships. The two A presentations reach their common endpoint through separate single roles.

**What to preserve.** Verify the common ordered input across the alternatives from the records. Account for that structure once per occurrence without choosing a function. Preserve any repeated positions and the entire chain to the next defined object. Keep every applicable role available at the presentation. In a higher construction each use carries its full mass through its own function once. The in-memory control tested this distinction only. It gives no authority to add a permanent shortcut around the function layer.

### Two object scopes on the ordinary operator

**Admission control before #653.** The [#650 host read-back](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/tools/linguistics/function_readback.cpp#L55-L76) has one scale node and no spans. In my reconstruction of 2,717 roots, 6,493 tools and 22,893 paths, [#652’s predicate](https://github.com/Human-Cognome-Project/human-cognome-project/blob/913f4d372d309566062f1b06efaca4bcecaf55a2/engine/src/assembly/composed_snode.cpp#L160-L177) declined it as supplied and accepted it with temporary centred spheres. Those spheres isolate the admission check. They supply no physical default for a study. Use [available physical inputs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6f352662b680431f5b5af65bbbb013e07040e19f/engine/tests/snode_comparison/retained.inc#L86-L111) and declared units. Identify a missing derivation explicitly.

**Two-scope host check.** In the 12-root control, take entry 0, English A. Its ordered path is presentation `02.00.00.00.03` at `.`, function `02.ZZ.ZZ.00.CU` at `0`, Core `00.00.00.00.23` at `0/0`. Use temporary centred spheres of radius 1/8 and primary units 64 for the symbol and 1 for the endpoint. Keep all other roots folded. Warm validation passed in each case. These results come from C++ logical selection and the host field comparison before a native tick.

| Function path placed with | Selection | Observed result |
|---|---|---|
| Symbol | `expand 0 . 0/0` | [Selection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/913f4d372d309566062f1b06efaca4bcecaf55a2/engine/src/assembly/letter_projection.cpp#L417-L440) refuses the hidden cross-level parent with `composed exposure omits a parent from another level`. |
| Symbol | `expand 0 . 0 0/0` | Three active bodies. The symbol, function and endpoint represent 0, 2 and 2 at their respective levels. |
| Endpoint | `expand 0 . 0/0` | Two active bodies with mass 2 at each level. The member fields for the function and direct language now receive their source weight of 2 from the exposed endpoint. |

The last case changes which body supplies the contribution. These placements are diagnostic controls. The study calls for a language-independent endpoint and a linguistic symbol that incorporates the function and direct language. The [study projection on #653](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint_study.cpp#L98-L141) retains the function references and publishes the shared ordered input once on a distinct Warm revision. The original Cold chain and the cross-level guard are intact.

### Membership on an exposed endpoint

**[Review of #653](https://github.com/Human-Cognome-Project/human-cognome-project/pull/653) · Continue the CPU PoC.** The [agent’s replay](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8227464314) restored the missing send and read weights of 2 for `-` and 4 for Hebrew `״` in the revised Warm study. The five chosen uses kept their full weights. The [ordinary and guarded CPU runs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint-trace.txt) stayed on `composed_snode` through exposure, fresh V5 recovery and a further tick. I reproduced both seed change digests and all six field, source and receiver row digests with reconstructed records and C++ host checks. The database and native replay evidence comes from the agent.

**How to read the result.** The [reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/function_assembly.h#L105-L144) requires the alternatives to agree on every ordered input, including its revision, mass and ordinal. The [study producer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint_study.cpp#L98-L141) projects those inputs once in Warm. Only the four symbol revisions changed. A folded English or French A still sends and reads 2. The two bare signs now send and read 2 and 4 in their open Core fields. The seven additional sources and seven reads were confined to Core. Each selected use keeps its own role and the 19 non-Core membership fields match across folded controls.

**Keep the [existing membership rule](https://github.com/Human-Cognome-Project/human-cognome-project/blob/a6494f9d4610cbeb57d3b1d53217b19bc08d46ec/docs/snode-realignment-plan.md#L181-L185) for the PoC.** The linguistic symbol retains its function and direct language. When its endpoint opens, that particular occurrence supplies its covered share once and the symbol reads the field in context. Refolding returns the contribution to the symbol. The shared Core definition remains language-independent. With English and French A open together, my host check kept their languages separate and the independent Core A contributed to neither.

**Independent controls.** I reconstructed the seed from the pinned [inventory](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/data/linguistics/previews/bootstrap-20/inventories.json) and [ledger](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/data/linguistics/letter-seed-ledger.json). All three function seed tests passed. Using GCC 14.2 and the [host declaration walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/engine/tests/snode_comparison/bindings.h), I reproduced the six [published digests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint-trace.txt#L21-L26), including exact fractions, ordinals and contextual reads. A conflicting function revision was refused. With both A occurrences open, each child supplied 2 only to its own language and role. Both supplied 2 to the common Letter field. Their separate Core A control supplied neither language nor Letter. The [agent’s native checks](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/viewport/tests/check-function-endpoints.mjs#L100-L160) cover one presentation open at a time, fresh V5 recovery and advance. See the [replay instructions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/ENDPOINTS.md#replay).

### Selected symbols and shared endpoints

The [trial profile](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint-study.json) mounts endpoint roots for comparison. They deliberately contribute in that study. Making them compulsory changes the population in any study that asks for symbols alone. Before #654 these refusals occurred in the [trial assembly](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint_study.cpp#L86-L141) before execution.

| Change to the request | Observed refusal | Diagnostic with the same Cold records |
|---|---|---|
| Select only English `-` with no independent Core root | `unmounted endpoint` | Include its derived endpoint span and child path in Warm. One folded body becomes two on exposure. |
| Request English A twice and its endpoint once | `chosen role disagrees with literal` | Project one revision from the original pin. Keep two distinct occurrence paths. |
| Request the English sign twice with its endpoint | `additive alternatives` | The second occurrence can reuse the first revision and retain all three roles. |
| Request the same selected use twice | `invalid geometry owner/layout` | Reuse one geometry record for the same definition at the same scale. |

In each diagnostic the unchanged Warm validator, logical assembly, composed selection, coverage and SNode route checks passed. The original rejection of genuinely inconsistent inputs remains useful. For Bulgarian `U+0430 U+0300`, opening only the first part gave a membership share of 4 to the child and 4 to the symbol. The corresponding reads were 4/4 and 4/8. The symbol had no additional contextual read for that membership.

**Full roster prediction.** I used the [profile’s](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/linguistics/endpoint-study.json) trial scale, projected each definition once and included geometry for the reachable endpoints without inserting endpoint roots. The 2,707 presentation roots have 2,741 ordered inputs across 890 distinct endpoint definitions. This yields 5,448 declared paths and 3,597 geometry records. The 33 multi-scalar forms are included. The second input adds only [#545’s group links](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df06212ae381088764f08a618c57fe0e8f4c6892/tools/linguistics/bootstrap-groups.json) and [addresses](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df06212ae381088764f08a618c57fe0e8f4c6892/data/linguistics/letter-seed-ledger.json) to the isolated function candidate. These are host comparisons before database publication and native execution.

| Same presentation roster | Fields | Sources | Reads |
|---|---:|---:|---:|
| Function layer, folded | 5,484 | 13,826 | 13,826 |
| With ancestry, folded | 5,495 | 18,920 | 18,920 |
| Function layer, Arabic inventory U+0021 opened | 5,489 | 19,279 | 19,284 |
| With ancestry, same exposure | 5,500 | 24,373 | 24,380 |

The ancestry change added 11 group identities and 27 reciprocal membership pairs. Every prior field, source and receiver row remained. Each of 2,547 presentations outside English gained two sources, adding 5,094 across the roster. Opening that one entry also gave the symbol two additional contextual reads in the ancestry comparison. The [earlier 4,010 prediction](snode-realignment-plan.md#run-the-cold-hierarchy-through-the-live-study) applies to the 2,133 alphabet entries alone. Derive the comparisons from the records. The counts here are checks on these particular inputs.

### Selected catalogue review

**[#654](https://github.com/Human-Cognome-Project/human-cognome-project/pull/654) · Provisional acceptance for the demonstrated CPU study.** The [coding agent](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8229380771) ran all 2,707 presentations, including punctuation and 33 multi-scalar forms. Their 2,741 ordered inputs share 890 Core endpoints. No separate endpoint roots were needed. Repeated occurrences keep independent claims. The [ordinary and guarded runs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/SELECTED-SYMBOLS.md#live-checks) report `composed_snode` through exposure, V5 restore in a fresh process and another tick, with unchanged Warm references and no leases left.

**Independent review.** I used the [producer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/endpoint_study.cpp#L122-L201) with reconstructed records in a C++ host test. All four catalogue row digests matched, as did the six #653 controls. The [hierarchy comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/tests/compare-function-hierarchy.mjs) preserved every existing field, source and receiver row. The 11 groups and 27 reciprocal membership pairs added 5,094 sources. The [native runs and database evidence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/symbol-trace.txt) are the contributor’s.

**What changed.** The [producer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/endpoint_study.cpp#L134-L201) prepares each shared definition and its geometry once and keeps occurrence paths independent. My checks used GCC 14.2 with a substitute in-memory reader for the isolated data. I exercised the projection and edit sequence, Warm validation, logical assembly and the host declaration walk. I also ran the three function seed tests. All six edited studies returned to their original rows on refold. In the [copy and standalone controls](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/symbol-studies.json), the standalone Core A supplied no linguistic vote. In the Bulgarian partial opening the two shares were 4 and 4 with reads 4/4 and 4/8. These checks do not exercise native Taichi execution or the PostgreSQL publication and lease path.

**What the hierarchy adds.** The [isolated hierarchy pass](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/function_hierarchy.py#L23-L64) changed 65 rows and then zero on a repeat, according to the [report](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/symbol-trace.txt#L99-L133). The 2,547 affected presentations each gained two sources. All 13 affected fields matched the expected per-field differences in both views. Eleven were new. Germanic and Indo-European already existed. Opening the Arabic inventory entry added two contextual reads, one each in Semitic and Afro-Asiatic. The fixed #653 control still matches. [Reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/SELECTED-SYMBOLS.md#replay).

### Shared decimal-digit functions

**What to look for.** English and French `7` share an endpoint and a numbering system. Persian `۷` has a different endpoint and numbering system. All three participate in the decimal-digit field while retaining their own language links. French `A` shares the language of French `7` and stays outside the digit field. These are examples of [overlapping comparisons](onboarding/UNDERSTAND.md#an-n-dimensional-scatter-plot). Derive participation from the records and let the solver determine placement.

**Original risk, addressed for this extension by [#655](#decimal-study-review).** The [trial allocator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/function_seed.py#L100-L110) assigns addresses in sorted input order. In an isolated generator check I inserted a single Arabic-locale U+0030 presentation with a new numeral group. Regenerating from scratch changed the function IDs associated with 2,700 of 2,707 existing presentations. English A moved from function `CU` to `CW`. This is an extension risk. The #654 run and retained data are unchanged. Keep the prior mapping and extend it. The [original inventory validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/manifest.py#L99-L104) limits the October input to its evidenced groupings. Preserve that check on its original inputs and validate the new relationships separately.

**Host prediction before #655.** I supplied temporary records for the 200 default digit uses identified on [#138](https://github.com/Human-Cognome-Project/human-cognome-project/issues/138#shared-numeral-functions-across-languages) alongside the 2,707 presentations with ancestry. With the same 2,907 roots in every comparison, the [host declaration walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/tests/snode_comparison/bindings.h) retained every earlier row as each new field was added. The system fields received 190 sources of total weight 380 for `latn` and 10 of weight 40 for `arabext`. The shared decimal-digit field received all 200 with weight 420. The isolated study below matched these predictions.

I reused the locale defaults and digit sequences from the earlier [#138 source check](https://github.com/Human-Cognome-Project/human-cognome-project/issues/138#shared-numeral-functions-across-languages). These temporary inputs used a separate address range and explicit records for the presentation, function, language and ordered Core input. No additional endpoints were mounted as roots.

| Folded diagnostic with the same 2,907 presentations | Fields | Sources | Reads |
|---|---:|---:|---:|
| With ancestry and distinct digit uses | 5,895 | 19,920 | 19,920 |
| Add the two numbering systems | 5,897 | 20,120 | 20,120 |
| Add a shared decimal-digit function | 5,898 | 20,320 | 20,320 |

The diagnostic used no extra classification fields. Use differences for the specified memberships when the seed supplies additional relationships. Opening one `latn` digit moved its contribution to the exposed endpoint, with one additional contextual read on the symbol in each of the system and decimal fields. Refolding restored the original rows. Membership leaves literal mass unchanged. A common field for decimal use implies no equality of digit values.

### Decimal study review

**[#655](https://github.com/Human-Cognome-Project/human-cognome-project/pull/655) · Provisional acceptance for the isolated CPU study.** The [extension](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/decimal_seed.py#L62-L106) kept all 2,710 existing function IDs across 2,707 presentations. The first Arabic-locale `0` and the full 200-use addition reassigned none. The [agent](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8232330368) reports fresh database reads, reciprocal links, zero removals and zero changes on repeat. The [Linguistics workflow](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52824522670) passed for [`385c5adc`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/385c5adce5ccd0f75588129dd71fe4eafbdb2d96).

**Source and identities.** The [pinned defaults](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/decimal-trace.txt#L4-L44) produced 190 uses of `latn` and ten of `arabext`. Native alternatives remain separate. The isolated extension starts from the verified hierarchy. It appends new IDs to its existing directory and preserves every previous presentation and role, including all the roles of the two multi-use signs. This evidence covers that extension. Feeding the enlarged set to the original sorted allocator from scratch would still risk changing identities.

| Addition | Rows added | Earlier function IDs reassigned |
| --- | ---: | ---: |
| Arabic-locale U+0030 | 10 | 0 |
| Remaining 199 digit uses | 1,990 | 0 |
| Two numbering systems | 402 | 0 |
| Common decimal function | 401 | 0 |

**What the extra field does.** The same 2,907 roots ran in all three studies. English and French `7` share an endpoint. Persian `۷` uses another. All three contribute to the [shared decimal field](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/DECIMAL-FUNCTIONS.md#native-results). When opened, the endpoints carry weights 2, 2 and 4. The symbols gain three contextual reads and no second vote. The field keeps 200 sources with a combined weight of 420. French `A` shares a language and stays outside the digit fields.

**Independent checks.** I used the 23 XML files from the pinned CLDR commit and reconstructed the isolated hierarchy. Six focused tests passed. The [source evidence and four change digests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/decimal-trace.txt#L4-L61) matched. A C++ host replay with in-memory records matched all [six published row hashes](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/decimal-trace.txt#L142-L147). I checked the 21 sets of fields, contributions and reads across the three studies. The comparison rejected a digit contribution reassigned to French `A`. The native and database runs are the contributor’s evidence.

The source check used the [CLDR pin](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/sources.lock.json#L1-L10) with the 20 locale files, root, parent-locale metadata and numbering systems supplied directly to the parser. The C++ check exercised the [producer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/endpoint_study.cpp#L98-L201) and [declaration walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/engine/tests/snode_comparison/bindings.h) with in-memory input and output. All three studies refolded to their original rows. The [profile selector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/check-endpoints.sh#L28-L39) rejected both a missing English `7` key and a duplicate. The five earlier profiles stayed unchanged.

**[Native evidence](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/decimal-trace.txt#L64-L140).** The contributor reports three ordinary and three guarded CPU runs on `composed_snode`, 22 frames each. The expanded V5 saves reopened in fresh processes, advanced and refolded. The minimum surface gap was zero, Warm references stayed unchanged and all 12 leases closed.

The [#656 round trip](snode-realignment-plan.md#shared-study-and-portability-check) preserved these relationships on the tested CPU and CUDA path. Category membership conveys no arithmetic equivalence.

### Folded study review for #660

**30 December 2026 · [#660 at `911faea9`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/660) passes the folded CPU comparison.** The engine used every declared contribution and preserved full spans. The two valid starts produced similar average distances for the 220 new Number readers. Individual pairs took different paths and retained different separations. The order in which objects claimed space had a larger effect on the average distance than the change of start in these runs.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/559342371bba58018c5d7d45dee48ec5d8918e88/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Contributor’s return](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8241816222) · [Report and command](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/FOLDED-WINDOWS.md#repeat) · [Measured trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/window-trace.txt#L15-L117) · [Hosted inventory](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52886355983)

The [fixture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/folded-windows.cpp#L43-L128) called the native SNode owner directly for 1,000 uninterrupted ticks per run. The alternate start exchanged positions among equal-radius objects. Reverse and shuffle kept the original positions by occurrence. Each run retained 3,165 bodies, 4,285 fields and 22,334 source links with matching reads. The table gives means over ticks 981–1,000 in endpoint units. The first two columns use the [same 235 weighted contributors as #659](#placement-review-for-659), with the centre recalculated for requests and fits separately.

| Run | New readers, requested | New readers, placed | Same AS, placed | Different AS, placed |
| --- | ---: | ---: | ---: | ---: |
| Catalogue | 3.640 | 25.506 | 33.831 | 33.621 |
| Alternate start | 3.871 | 25.178 | 32.450 | 33.204 |
| Reverse claims | 1.996 | 13.484 | 18.655 | 18.805 |
| Shuffled claims | 3.152 | 21.709 | 29.541 | 29.507 |

For Latin digits the last two columns compare 1,900 same-role pairs with 17,100 different-role pairs within the same 190 language pairs. Shared roles averaged closer in the **requests** in all four runs and in the **placements** in two. The two starts gave a correlation of −0.047 between corresponding late shared-role distances. A prescribed neighbour or a common separation is unwarranted. The data determines a contribution to the combined response.

Of 12,660,000 requests, [12,654,757 met an occupied span](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/FOLDED-WINDOWS.md#L105-L108). From tick 100 to tick 1,000 the largest net displacement of any object in any of these runs was under 0.013 endpoint units. At tick 1,000 the mean distance from request to fit was still 21.92–22.37 units. Little visible movement can coexist with substantial field responses. This gives no general time to telos.

#### Independent reconstruction

I rebuilt the [#657](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as-trace.txt#L103) and [#658](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as-class-trace.txt#L55) folded rows from the seed, [#545 hierarchy](https://github.com/Human-Cognome-Project/human-cognome-project/commit/df06212ae381088764f08a618c57fe0e8f4c6892), role directory and locked CLDR files. The local ICU4C 76.1 expansion matched the recorded evidence digest. Both folded row hashes matched. The only additional rows were 220 Number sources and their 220 reads.

I used a separate offline C++ calculation with GCC 14.2 and floating-point contraction disabled. Start with the [ordinary initial draw](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/assembly/composed_snode.cpp#L268-L301), the [study spans](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L20-L43) and the [four input variants](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/FOLDED-WINDOWS.md#L112-L138). For each folded occurrence, use its definition and the sorted closure of its memberships. Follow the [weighted requests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/field/composed_kernels.cpp#L447-L513) and [full-span reservations](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/engine/src/field/composed_kernels.cpp#L135-L284), feeding the achieved poses forward. The offline calculation used a spatial index to narrow the contact candidates. It changed no engine code.

All four slot and frame hashes matched the published trace, covering 4,004 frames. The [PR checker](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/check-folded-fit.cpp) reproduced the independently calculated requests. The [statistical summary](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/compare-windows.mjs) reproduced every reported measurement. The matches verify the reconstruction. Future runs can take other valid paths. The native processes, private Warm acquisitions and lease checks remain the contributor’s evidence. The [hosted job](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52886355983) passed 75 tests and the inventory checks. It did not run the private study.

Changing root order also changed FP32 accumulation on the native path. In a separate offline control I kept field accumulation in catalogue order and varied only the moving claims. All initial requests then matched exactly. The late means for the 220 readers were 13.48368 in reverse and 21.70905 shuffled, within 0.00011 of the respective native results. Claim order alone reproduced the large difference in this measurement.

#### When the Number relationship is introduced

I also compared the earlier #657 declarations with the corrected #658 declarations offline. In each row the first comparison starts both calculations from the same fresh arrangement. For the second, run #657 for 1,000 ticks and use its achieved poses as the common input to two independent calculations. Continue one with #657 and one with #658. Preserve the order, masses, radii and other memberships. Advance each pair for 1,000 ticks from its common input. This tests the timing of a declaration change in the reconstruction. No live revision swap or V5 transfer was performed.

| Run | Number correction from the start | Number correction after 1,000 ticks |
| --- | ---: | ---: |
| Catalogue | 60 | 1 |
| Alternate start | 48 | 7 |
| Reverse claims | 44 | 1 |
| Shuffled claims | 59 | 1 |

Each count is out of 220. It compares corresponding final positions in the corrected and earlier calculations and counts differences of at least the occurrence’s own diameter. This is a descriptive scale only. In every comparison all 220 first requests shifted toward the new Number centre. With the late change, the median final difference was below 0.001 diameter in each run. The placement history matters when judging what an observer can see.

**PoC decision.** Keep the [existing placement rule](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7913664941). The [next demonstration](core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) uses a supported live exposure change in the corrected study. Show which contributions move to the exposed endpoints and how much of the response reaches the display. A weak spatial response is a useful result. The comparison supplies no reason to tune the data, weights or priority for a preferred picture.

### Placement review for #659

**30 December 2026 · [#659 at `385e03e1`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/659) passes the matched comparison.** The added Number relationship changed every new participant’s requested position. All 235 Number participants encountered occupied space. Show the request and the achieved position together. Use English `7` and Persian `۷` to illustrate two different scripts sharing Number and decimal digit. French `²` shares only Number of those two fields. French `A` reads neither. These are examples selected from the data. The display design remains open.

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/126ff21941bedcc05fa4894f113f98e1755bf22d/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Agent response](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8235694613) · [Report and commands](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/NUMBER-PLACEMENT.md) · [Measured trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/placement-trace.txt#L24-L77) · [Hosted inventory, 75 tests passed](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52846693531)

The comparison uses the same 235 contributors and their weights in each study. For each frame the centre follows those contributors. The request column uses their reconstructed targets. The placement column uses their achieved positions. Each entry is the mean distance of the listed group to that frame’s centre, in endpoint units.

| Number participation | Count | Requested, #657 → #658 | Placed at tick 1, #657 → #658 |
| --- | ---: | ---: | ---: |
| Gained a read | 220 | 5.266 → 4.601 | 25.113 → 25.157 |
| Read the previous centre | 15 | 10.604 → 10.171 | 38.948 → 40.094 |
| No direct read | 2,930 | 6.983 → 6.986 | 27.765 → 27.775 |

All 220 new readers requested a point closer to the matched centre. Of those, 116 landed closer. The median difference between each new reader’s two achieved positions was 0.064. All 2,930 outside requests were unchanged. Fourteen landed differently because earlier claims changed. French `A` kept its first position in both studies, yet its distance changed as the reference centre moved.

The [separate #655 control](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/placement-trace.txt#L92-L139) kept 2,907 presentations fixed. The 200 digits’ first placed mean distance was 26.168 with distinct uses, 25.300 with numbering systems and 24.975 with the common decimal function. The two systems behaved differently. Keep the results within that roster.

**Independent review.** I reconstructed the five folded inventories from the published seed, AS registry, [ancestry](https://github.com/Human-Cognome-Project/human-cognome-project/commit/df06212ae381088764f08a618c57fe0e8f4c6892) and pinned CLDR inputs. Local ICU4C 76.1 expansion matched the source evidence digest. All five folded row hashes matched. A separate C++ calculation with GCC 14.2 and floating-point contraction off reproduced the first-tick group means to six decimals, the reported examples and blocked counts. I used the [comparison functions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/compare-placement.mjs) on these reconstructed inputs to check the requests and contact steps for all 235 direct participants and the 14 indirect changes in both extended runs.

The [130 native frames](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/placement-trace.txt#L6-L21), including the openings, separate V5 recoveries, advance and refolding, are the contributor’s local evidence. I did not have those private captures. The original comparison uses the first tick before exposure changes. The later branches have different histories. The hosted inventory tests cover the seed.

#### How much does claim order matter?

All 235 Number participants follow the first 2,707 entries. The [publisher](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/tools/linguistics/endpoint_study.cpp#L123-L153) visits the inventory in order. The [native owner](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/engine/src/assembly/composed_snode.cpp#L57-L63) assigns slots from the selections. After stationary claims, moving objects [reserve available spans in slot order](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/engine/src/field/composed_kernels.cpp#L244-L284). This can make catalogue order visible even when the field inputs are correct.

I tested that possibility offline. In the corrected study, the first requested mean distance of the 220 new readers was **4.601** in every order. The following are host calculations with the catalogue kept folded for ten ticks. They are separate from the native replay that opens objects.

| Order of moving claims | #657 tick 1 | #658 tick 1 | #658 tick 10 |
| --- | ---: | ---: | ---: |
| Catalogue order | 25.113 | 25.157 | 25.506 |
| Reverse | 11.699 | 11.639 | 13.483 |
| Fixed shuffle, seed 17 | 20.810 | 20.698 | 21.709 |
| Fixed shuffle, seed 41 | 19.475 | 19.239 | 19.808 |

**Reproduction.** Begin with the same [initial poses](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/engine/src/assembly/composed_snode.cpp#L274-L301) by occurrence after admission. Keep the [field traversal, centres and weighted requests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/engine/src/field/composed_kernels.cpp#L450-L513) in their original order. Reserve stationary spans first. Vary only the visit order of movers in the [full-span fit](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385e03e1ab6eeb65a4f81cb54f726ff05f2f03fa/engine/src/field/composed_kernels.cpp#L135-L220). For each shuffled run, shuffle ascending entry indices once with libstdc++ 14 `std::shuffle` and `std::mt19937` using the listed seed. Hold that order fixed. Feed each achieved frame into the next tick. Recompute the mass-weighted centre of the same 235 contributors each time. All eight folded runs maintained full clearance.

**What the first ten ticks establish.** Changing who claimed space first changed the early distance to the group centre. Both arrangements respected the [occupancy rule](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7913664941). These observations do not establish a lasting effect on relationships. The [1,000-tick follow-up](#folded-study-review-for-660) reports how the same occurrences developed over time. Different distances to a centre can coexist with [equivalent relationships](onboarding/RELEASE.md#judging-relative-positions-over-time). Keep the placement rule unchanged.

### From field membership to relative placement

**Inputs from [#658](glyph-function-seed-review.md#review-of-658).** The two [extended studies](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/SHARED-AS.md#scalar-class-correction-after-657) use the same 3,165 presentations. Only the Number field membership changed. I paired every folded receiver by path and checked its weight and source membership. The field grew from 15 to 235 sources with total weight increasing from 60 to 540. The decimal-digit field remained at 233 sources of weight 532. The same constituent can participate in both fields without gaining structural mass.

| Number participation | Presentations | Example | Total folded read weight, #657 → #658 |
| --- | ---: | --- | ---: |
| Gained Number | 200 | English and French `7` | 14 → 16 |
| Gained Number | 20 | Persian `۷` | 28 → 32 |
| Already participating, decimal | 13 | Arabic `٧` | 32 → 32 |
| Already participating, other | 2 | French `²` and `³` | 24 → 24 |
| No Number read | 2,930 | French `A` | 14 → 14 for this example |

In the folded declarations each of the 220 newly participating digits gains one of eight equally weighted reads. At a common starting pose the extra read shifts its [weighted request](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/engine/src/field/composed_kernels.cpp#L494-L513) one eighth of the way from its old target to the new Number centre. The 15 prior members keep their read counts and can respond to the changed centre. The other 2,930 may move indirectly through occupancy and later changes to shared fields.

Those fractions describe the first request. [Full-span placement](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/engine/src/field/composed_kernels.cpp#L220-L289) and subsequent ticks determine the result. The [placement review](#placement-review-for-659) reports both results. Derive all participants and shares from each study. No result depends on reproducing a particular orientation or trajectory.

#### Original #655 comparison

**What to measure.** I checked the folded [declarations](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/DECIMAL-FUNCTIONS.md#native-results) for all 2,907 roots. Each of the 200 digit uses has five equally weighted reads at first, six with its numbering system and seven with the common decimal function. The other 2,707 keep their original reads. On this input the shared field gets one seventh of a digit’s total response weight before span placement. The distance actually moved depends on the other fields and the available space.

| Folded example | Total read weight with distinct uses | With systems | With systems and shared function |
| --- | ---: | ---: | ---: |
| English `7` | 10 | 12 | 14 |
| French `7` | 10 | 12 | 14 |
| Persian `۷` | 20 | 24 | 28 |
| French `A` | 14 | 14 | 14 |

These are sums of receiver weights for each occurrence. Its structural mass stays fixed. I matched the added source sets by occurrence, comparing the three reconstructed `after.rows` files against the [published hashes](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/decimal-trace.txt#L142-L147). The shared decimal field combines the two systems’ contributors with weights 380 and 40. Its centre can be derived from their centres in the same frame. Giving the combined group a relationship of its own changes which centre each digit reads. The PoC question is how that affects the arrangement.

**How to read the folded comparison.** In a common starting frame, let T be a digit’s weighted target before the extra read and C the centre it gains. The new target shifts from T towards C by the new read’s share of the total weight. The [motion kernel](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/field/composed_kernels.cpp#L494-L513) gives the numbering system one sixth in the second study and the common function one seventh in the third for these data. Both shares follow from the [receiver rows](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/compare-decimals.mjs#L83-L116). They describe the request before rounding and [full-span placement](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/field/composed_kernels.cpp#L220-L289).

The [earlier design](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c042bbcf431cb4354eb8a7837a4f9b6e58586c5c/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) isolates systems and the shared decimal field on the original 2,907 roots. Keep those comparisons within their original roster. The extended catalogue above also has new roles and presentations.

### One presentation and several functions

| Level | What the data identifies |
| --- | --- |
| Structural endpoint | The exact ordered construction. A Core endpoint has no direct linguistic affiliation. Preserve the bytes, nibbles, order, repetitions and mass. |
| Function | The same ordered input in the same defining role references one Cold `AS` token across languages. Its ID identifies the field. A distinct use gets a distinct ID. |
| Linguistic glyph | Reconnect the existing presentation above the applicable function tokens. Keep its identity and direct language. Preserve the association between each function and its context. |
| Higher construction | Its relationship at a particular position identifies the current function. Different occurrences can use the same glyph differently at the same time. |

**The AS token ID defines the field.** A neutral endpoint enters linguistic space through its use. English and French A share that specific role and retain separate presentations. A broad Letter category also includes B. Subsuming the role into a linguistic symbol carries its field and contribution forward without another body. A constituent contributes its full mass once to its selected role, which can be a partial share of a larger object.

See [the field and host controls](glyph-function-seed-review.md#shared-as-field) for the difference between the original provisional addresses and the intended shared identity.

A token can identify a grouping for which there is no convenient word.
`notation` helps people and LLMs inspect it. Use identity and relationships
for assembly. Changing the gloss must leave the relationships intact.
Reuse the same definition when the same position recurs. Distinct positions
may have identical glosses. Preserve common category relationships across
different forms without making their languages interchangeable.

### Reconnect both directions

**[Cold and engine direction](glyph-function-seed-review.md#reciprocal-cold-links).** In Cold the parent is a constituent definition. Its child list identifies everything made directly from it. Each endpoint lists the applicable AS tokens. Each AS lists the linguistic children made from that role. For [stream assembly](glyph-function-seed-review.md#stream-assembly-from-any-token), start at any token. Its child list determines whether the next ID continues this level. An unlisted ID ends it. In the engine, the containing occurrence is the parent and the exposed constituents are its children. The two-scope construction carries the AS field on the symbol. Verify Cold navigation independently of the assembled mass. The [#657 trial](glyph-function-seed-review.md#cold-continuations-and-the-assembled-study) restored the five missing child links for English `-` and Hebrew `״` using separate mass-free alternatives on the isolated copy.

In storage, `token_parent` points from the whole **down** to its ordered
constituent. `token_child` on that constituent points **up** to the whole.

| Change in the candidate | Reciprocal check |
| --- | --- |
| Place a function above its structural input. | Follow each function down to the exact Core construction and back from every affected Core child list to the function. Preserve ordinals and repeated inputs. |
| Place the existing linguistic glyph above its functions. | From the glyph recover every applicable function. From each function recover the correct glyphs and contexts. Retire each superseded direct Core–glyph edge on both sides in the candidate. Preserve unrelated children and all retained identities. |
| Reconnect classification and grouping. | Keep `member_of` and `members` in agreement for each association added, moved or removed. Keep direct language on the linguistic side. Verify common categories and language ancestry separately. |
| Use a function inside a larger construction. | Follow the actual occurrence to its function and back. Keep one presentation with all its uses at glyph level. Verify no old shortcut contributes a second time or brings along unrelated roles. |

Use [ordered construction, reverse navigation and reciprocal membership](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/schema/schema.sql#L139-L269) according to their meanings.
An ordered input repeated at two ordinals still has one reverse listing
for the pair. A reverse listing never creates another occurrence. A grouping never adds
literal mass. The [existing reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/warm/cold_reader.cpp#L26-L54) follows parents and upward
memberships. The [producer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/viewport/native/letter_capture.cpp#L402-L429) recursively follows those references.
An index that can only be followed in reverse will need a visible forward
route for assembly.

**First representation check.** The [v3 validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/warm/values.cpp#L224-L250) sums the
mass of every literal constituent at every ordinal. Attaching all possible
functions as simultaneous full-mass parents would multiply the mass.
Demonstrate how the candidate records alternative uses and how a containing
construction binds one. Prefer the existing relationships wherever they
express this faithfully. If a direction or choice cannot be represented,
show the smallest failing rows and the precise missing relationship.
Keep the valid part of the candidate and bring that decision back for review.
Do not split a single glyph into separate presentations to route its uses.

### One contributor can account for the full response

An element with mass *m* contributes all *m* through its current role,
even when that role is subsumed. A partial response with one contributor can carry 100% of
that element’s mass. In a larger object of mass *M*, the contribution
still weighs *m* and represents *m/M* of the object’s structural mass. Count a given contribution once per applicable exposed
field. Other relationships such as language, order and family can remain
active independently. The number of possible roles supplies no divisor.

| Presentation | Available at glyph level | One occurrence in a higher construction |
| --- | --- | --- |
| [Hebrew `״` U+05F4](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L50413-L50431) | Two distinct `AS` tokens. The [two source lists](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L21374-L21401) are evidence of the overlap. | Mass 4. With both fields open, check weights (4, 0) and (0, 4) for the two uses. Keep [U+0022](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L49233-L49251) separate. |
| [`-` U+002D](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L37953-L37971) | Hyphen, minus sign and spacing object on one presentation. | Mass 2. Check (2, 0, 0), (0, 2, 0) and (0, 0, 2). Each choice comes from the containing definition. |

Use the three functions of `-` as supplied examples. The seed lists
[English `-` in punctuation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/previews/bootstrap-20/inventories.json#L20863-L20874). I found it in 19 language
inventories, all under punctuation. That evidence alone cannot establish
the functions of every use in every language. Retain provenance. Keep the
literal `-` distinct from an empty gap or a different encoded sign.

### What the host check established

I tested the unmodified [#649](https://github.com/Human-Cognome-Project/human-cognome-project/commit/9de34fb335c433f6614a6c81dd701c6cc756322a) C++ [Warm validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/kernels/database/warm/values.cpp#L224-L250)
and [field projection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/engine/tests/snode_comparison/bindings.h#L97-L131) with small, hand-built v3 inputs
(GCC 14.2, C++17). I used the two seed masses above, no notation, no
contacts, a common endpoint per sign and separate test references for
the selected paths. In each test I kept the unqualified glyph, all
single-role constructions and one folded aggregate available together.
The test used a structural input at the endpoint, a single function
on each selected path and a shared language reached from the glyph.
These temporary references leave the stored representation open.

- The [membership walk](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/engine/tests/snode_comparison/bindings.h#L65-L74) reached every directly attached role on
  the unqualified presentation. This is useful at glyph level. Reusing
  that complete membership set for a specified use would also activate
  the other roles there.
- With the chosen path supplied, source and [receiver weights](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/engine/tests/snode_comparison/bindings.h#L176-L211)
  matched every vector above. The aggregate with the two Hebrew uses
  had mass 8 and weights (4, 4). The aggregate with three occurrences
  of `-` had mass 6 and weights (2, 2, 2). The common language received
  8 and 6 respectively. Each single-role construction kept its full
  language weight. Two full parents for a single occurrence failed with
  `construction mass mismatch`.
- This checks the host calculation **after** a path has been supplied.
  It leaves the Cold representation, reciprocal rewrite, cache-manager
  choice of that path and live execution to demonstrate. No retained
  database, Taichi tick or GPU was used in this check.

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
Preserve these observations with their provenance. Follow each language
presentation through the inserted function layer to the same ordered Core
input. Verify the same specific A-as-letter ID, the broader Letter
classification and each presentation’s own language. Use [#545](https://github.com/Human-Cognome-Project/human-cognome-project/pull/545) as a separate ancestry check.

### What to trace through the cache manager

An object is the cache manager’s summary of the raw data for a particular
working scope. The summary can serve as one data point while preserving
the exact composition. Follow its references to recover each constituent,
including repeated occurrences, order, roles and shares. One point can
respond to several fields. A different scope can use a different grouping
of those same inputs.

Cold keeps the available distinctions at fine granularity. An object
boundary belongs to a study composition. On **every** branch include the
entire definition down to the next defined object, including every
intervening function and field contribution. The branches may differ in
depth. Token IDs can identify those positions without adding independently
positioned objects.

| Complex PoC object | Included in that scope |
| --- | --- |
| Endpoint | Nibbles through bytes and the endpoint, including sub-linguistic glyph determination. |
| Linguistic symbol | The endpoint reference, applicable function and direct language. |

**Simple control.** Give each analytical level its own object in the working frame. Trace the exact inputs, including the AS role and linguistic presentation. Distinguish the [ordered construction and alternatives](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as_links.py#L55-L74) from memberships. A role can be a separate object in the control and supply a field inside the complex symbol. Language, branch and family count as additional scale steps only where the study makes them separate object levels. Count transitions along each path. The [Core definitions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/validate_core.py#L44-L68) reuse the byte for ASCII and construct a multibyte endpoint from ordered bytes. Do not add a second physical level for an alias.

**PoC with two complex levels.** Apply the table above. The cache manager composes each interior and the primary frame treats each object as one [Markov marble](https://github.com/Human-Cognome-Project/human-cognome-project/issues/511#composition-scale-and-the-construct-origin). Crossing from the endpoint level to the linguistic symbol level doubles the linear scale once. Opening either object directly moves focus to its local space. Track the local origin, units, memberships and exact mass there and on return. The internal levels stay inside their owning frame.

**Earlier trial.** The [1 and 64 profile](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint-study.json#L5-L7) supplies one primary step. The [projection](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/endpoint_study.cpp#L147-L199) retains AS membership while placing the common input directly under the presentation. The [same-frame disclosure](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/viewport/native/composed_study.cpp#L206-L222) verifies a change of participation. It leaves both the complete simple path and focused complex operation to be tested. The [older language study](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7636214028) reached 64 from a nibble at 1 in six measured steps ending at the family. Record both endpoints of every ratio.

Both scopes belong in the primary composition. Warm can also hold finer
alternatives and coarser objects that subsume letter functions. The cache
manager can assemble the same reference ahead of demand or on a miss.
Keep unmounted alternatives available without changing live contributions.
The Analyst selects what to mount in Hot. Exposure determines which fields
resolve. Preserve every exposed relationship, including partial responses
from subsumed levels.

The structure determines the flow. The calculation follows the resulting
participants and receivers. Share immutable definitions and reusable
traversals where possible. Keep live positions, claims and edits in Hot.
A prediction algorithm, performance tuning and [geometry storage](../engine/docs/REUSABLE-STARTING-GEOMETRY.md#derive-the-start)
are separate work.

### Checking the ordered inputs

**31 December 2026 · Offline check of the AS definitions.** I combined the active ID from each [registry row](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as-registry.tsv) with the function rows in the [extension](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/as-extension.tsv). For each role I decoded its ordered Core IDs using the [address rules](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/unicode_values.py#L19-L41) and verified the IDs on re-encoding. A direct traversal of the UTF-8 bytes and a traversal through reusable endpoint definitions gave the same ordered occurrences. The comparison key was role ID, endpoint ordinal and ID, byte ordinal and ID, nibble ordinal and ID, and unit share.

| Input to the AS definition | Definitions |
| --- | ---: |
| One ASCII endpoint sharing a byte ID | 121 |
| One multibyte endpoint | 890 |
| Multiple ordered endpoints | 26 |
| Total | 1,037 |

There were 1,064 endpoint occurrences over 953 distinct endpoint IDs, 2,341 byte occurrences and 4,682 nibble occurrences. The check visits each AS definition once. It covers the structural data available for reuse. The [native comparison](core-local-study-continuation-plan.md#matched-native-tests) still needs to verify the two study representations, language-specific contributions, scale and focus.

The [published examples](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/SHARED-AS.md#L215-L230) include English and French `7` with the same role, Persian `۷` with a different role and comma with several uses. The [trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/911faea90cfb82bddb8a67ccfca1bbc94fc6d58c/tools/linguistics/SHARED-AS.md#L37-L51) gives the three sevens shares of 2, 2 and 4. These are controls for the tested data. Derive the expected path and shares from the inputs for each study.

### First modification and return for review

The [original assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193563125) below is the baseline for [#650](https://github.com/Human-Cognome-Project/human-cognome-project/pull/650). For the current follow-up see [the Cold role correction](glyph-function-seed-review.md).

This is bulk data seeding. Python or another suitable script may inspect, transform, populate and validate the isolated data, including both sides of every changed relationship. Operational cache lookup, assembly and field resolution remain native C++. Keep the script out of the runtime path. The existing [bulk seed tools](../tools/linguistics/README.md) are a starting point.

1. **Inventory.** Start from [#649 at `9de34fb3`](https://github.com/Human-Cognome-Project/human-cognome-project/commit/9de34fb335c433f6614a6c81dd701c6cc756322a).
   Compare the source, [ledger](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/data/linguistics/letter-seed-ledger.json) and exports. Account for
   each retained identity, proposed function, changed link and missing
   fact. Include the ordinary cases. Keep observed source roles, supplied
   examples and unresolved classifications distinguishable.
2. **Build the candidate.** Extend the bulk preparation and validation
   path in a review branch. Use an isolated copy and provisional IDs.
   Produce the modified records and the forward and reverse differences.
   Check the existing [manifest restrictions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/manifest.py#L94-L104) and
   [writer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/populate.py#L169-L189). The current [rerun guard](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/tools/linguistics/populate.py#L543-L552) refuses
   a differing batch over existing rows. Preserve that protection.
3. **Read back.** Use the modified records to reconstruct each affected
   definition and verify both directions, exact ordered inputs, mass,
   unique reciprocal rows and stability on a second pass. Reject stale
   reciprocals and extra contributing routes. Include a multi-scalar
   form, a repeated constituent and a changed or absent gloss.
4. **Trace the uses.** Show the single glyph and its different uses
   together, then the folded composite. Check the chosen mass and every
   other applicable field through the existing reader and host projection.
   Change only the association on one occurrence and check its siblings.
   Distinguish supplied test inputs from records actually read and assembled.
   Keep glyphs, locale names, class counts and expected weights out of
   the calculation.
5. **Return the PR on #476.** Include the source revision, before/after
   rows, reciprocal and mass checks, commands and results. If the existing
   data path cannot carry a choice, show the first reproducible failure
   and the smallest decision needed. Keep retained stores, permanent
   allocations, replacement dumps, geometry schema, merges and Phase 5
   outside this change.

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
Preserve each applicable share once per exposed field. Keep the retained
ledger and schema intact during the isolated comparison.

## Intended result

**Retained seed baseline.** The direct Core links described below record the October implementation. The [function layer](#glyph-classification-by-use) is the next candidate revision. Compare both structures before changing any retained data.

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

The following examples describe the original seed. Apply the [reciprocal checks](#reconnect-both-directions) to each link that changes in the candidate.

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
