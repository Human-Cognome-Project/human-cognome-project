# The AS token defines the field

## Review of #658

**30 December 2026 · [#658 at `ad88e6e1`](https://github.com/Human-Cognome-Project/human-cognome-project/pull/658) passes the isolated data review.** The [bulk seed](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/as_coverage.py#L232-L248) assigns classes after assembling the role directory. Reused and new AS tokens get the same treatment. It adds 20 `member_of` links and their 20 reciprocals relative to #657. The Number declaration moves in the list, with its ID unchanged. All 3,359 presentation-to-role links, 1,037 AS identities and 3,393 Cold paths are preserved. Use this catalogue for the [placement measurement](core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent).

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1abebe2fed6d4223f0219cb38179073e15bb7f94/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Agent result](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8234640450) · [Reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/SHARED-AS.md#scalar-class-correction-after-657) · [Hosted inventory, 75 tests passed](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52839442470)

### Coverage of the admitted data

I checked both directions of every AS class link against the pinned Unicode 17 data. A glyph may have several AS roles. Each distinct role has its own class link, and a shared class receives the contribution from a presentation once. The folded counts below cover the 20 selected locales.

| Broad class | Distinct AS links verified | Presentations contributing | Source weight |
| --- | ---: | ---: | ---: |
| Letter | 793 | 2,046 | 7,780 |
| Punctuation | 110 | 632 | 2,238 |
| Symbol | 38 | 151 | 632 |
| Mark | 30 | 50 | 200 |
| Other, here format characters | 8 | 18 | 100 |
| Number | 32 | 235 | 540 |
| Total | 1,011 | 3,132 | 11,490 |

The remaining 33 presentations use 26 ordered multi-scalar definitions. They keep their inputs and have no inferred scalar class. No separator occurs in this inventory. Punctuation covers all seven represented subcategories and symbols cover math, currency, modifier and other symbols. A class identifies a broad property. The particular AS token still distinguishes a comma used for grouping from a decimal separator. [Deferred source decisions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/SHARED-AS.md#coverage-and-open-source-decisions) remain open.

### What was verified

* **Independent replay.** I reconstructed the shared input at its pinned digest and used the pinned Unicode 17 files for the class check. Local CLDR expansion used ICU4C 76.1. The evidence digest and both stages’ change digests matched. The 11 AS test methods passed on the reconstructed records. The [checker](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/check_as.py#L32-L76) rejected 60 deliberately corrupted cases across the six classes, including missing and repeated links in either direction and missing, repeated or incorrectly weighted field rows.
* **C++ host assembly.** The in-memory reader matched the [five folded row digests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/as-class-trace.txt#L51-L56) and all 44,565 normalized #655 rows. I checked the declarations in 51 states. The earlier 2,907-presentation control retains its original classification. In the extended catalogue only Number gained sources or reads across 11 states. All 19 selected-use states were unchanged. Opening the three sevens kept 235 Number sources and added three parent reads. Decimal digit held at 233 sources of weight 532.
* **Contributor’s [isolated database and CPU trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/ad88e6e173dbf24eb348e4f8f955419d7733eed0/tools/linguistics/as-class-trace.txt#L16-L49).** Fresh connections checked both passes. The repeat changed zero rows. The ordinary and guarded `composed_snode` captures show V5 save, fresh-process restore, advance and refold for the catalogue and the 377 selected uses. Each retained the same Warm references and released its leases. The hosted workflow verifies the offline inventory. The native captures and PostgreSQL run are local evidence.

**Decision.** No further remapping correction is indicated for the admitted data. The [#659 comparison](language-component-unicode-plan.md#placement-review-for-659) supports showing how the shared roles influence a request alongside the resulting placement. The Cold alternative relation remains experimental. Retained publication, permanent schema and cross-device qualification of this revision remain separate. No merge or Phase 5.

## Shared AS review

**30 December 2026 · [Review of #657](https://github.com/Human-Cognome-Project/human-cognome-project/pull/657) · [Agent result](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8234061502) · [Next assignment](core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Source and replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/SHARED-AS.md) · [Hosted inventory passed](https://github.com/Human-Cognome-Project/human-cognome-project/actions/runs/52835984354)**

**[#657](https://github.com/Human-Cognome-Project/human-cognome-project/pull/657) · Keep the isolated AS representation for the PoC.** The [trial](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as_links.py#L9-L29) records the possible AS inputs of a multi-role glyph without an ordinal or mass. Each has a reciprocal child link. The five former stops now pass. The extended study completed 3,393 paths and counted each shared construction once per occurrence. The native reader follows ordered inputs and memberships. The extra table supports the Cold check. Defer permanent storage and stream ingestion.

The [registry](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-registry.tsv) maps the 2,910 old role addresses to 937 shared definitions and keeps 1,973 addresses reserved. The original 2,907 presentation IDs survive. English and French A reference the same A-as-letter ID. The nine A presentations together contribute 18. English B, Cyrillic А and bare U+0041 have zero share in that specific field. Direct language and inventory relationships stay with the appropriate presentations and uses.

The [coverage increment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-trace.txt#L105-L125) adds 258 presentations across 20 locales. It adds 184 role links to 174 existing presentations and 265 links to the new ones. The result has 3,165 presentations, 1,037 AS identities and 3,359 presentation-to-role pairs. The 258 include 160 punctuation or symbol pairs, 33 digits, 17 other numeric exemplars and 48 explicit currency pairs. [Formatting and unresolved sources](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/SHARED-AS.md#coverage-and-open-source-decisions) remain separate. Additional symbol sources remain open.

### Cold continuations and the assembled study

* **Cold.** [Fresh reads](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-trace.txt#L1-L28) completed 2,944 paths before coverage and 3,393 after. All five missing presentation links for `-` and Hebrew `״` are present. The [checks](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as_links.py#L32-L77) start at both Core and AS, stop at the first unlisted ID and preserve repeated positions. The expanded seed contains 377 unordered alternative pairs for 183 presentations. The trial records both the alternative input and its child link. A second write reported zero changes at each stage.
* **Assembly.** A Cold child describes a possible continuation. It adds no occurrence to the engine. The [reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/kernels/database/warm/cold_reader.cpp#L35-L54) still loads ordered parents and memberships. The [two-scope assembly](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/function_assembly.h#L114-L144) checks the common input and exposes applicable roles. The selected comma controls have distinct grouping and decimal separator IDs and a common punctuation role. Each chosen use contributes 2 to its own role. The hyphen-minus and Hebrew mark keep structural masses 2 and 4.
* **Decision.** Keep the trial representation on isolated copies. It demonstrates complete Cold continuations without changing the solver or counting alternatives as extra parts. The new relation is checked during seeding. The live reader does not traverse it as a stream. Before any permanent schema decision, settle how the Cold writer and reader will maintain the reciprocal alternatives alongside ordered construction. Keep the [longer-term stream design](#stream-assembly-from-any-token) outside the current task.

**Independent review.** I reconstructed the two candidates with the pinned CLDR XML. My local check used ICU4C 76.1 and Python scalar categories in place of the contributor’s pinned Java and Unicode tools. The source evidence digest, all eight change digests and all six preview files matched. The seven AS test methods passed on the reconstructed records. A C++ host run with an in-memory reader matched each of the [five folded row hashes](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-trace.txt#L99-L104), all 44,565 normalized #655 rows and all 20 per-locale summaries. The offline nibble check covered all 256 bytes and the two sets of 910 and 953 endpoints. The [fresh PostgreSQL and ordinary and guarded CPU runs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-trace.txt#L58-L97), including V5 restart, are the coding agent’s evidence. Those runs predate the correction below.

## Number field correction

**[Original #657 finding, corrected in #658](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as_coverage.py#L210-L227).** In #657 the extension added the broad Unicode class only when it created an AS token. Twenty existing digit definitions miss Number, affecting 200 Latin-digit and 20 extended Arabic-Indic presentations. The decimal-digit field still includes all 233 uses. This changes which relationships act on the symbols.

The [older digits](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/decimal_seed.py#L78-L106) already have an AS, numbering system and decimal function. The [new seed](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as_coverage.py#L210-L227) attaches scalar class inside the new-role branch. Reusing a Latin or extended Arabic-Indic digit therefore skips its class, while the newly allocated Arabic-Indic digits receive it. The [replay checker](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/check_as.py#L45-L75) tracks roles, local memberships, digit systems and decimal function. It omits broad scalar classes, which is why the reported checks can pass.

| Covered study, folded | #657 | In-memory correction |
| --- | ---: | ---: |
| Single-scalar AS to class pairs | 991 | 1,011 |
| Number sources | 15 | 235 |
| Number weight | 60 | 540 |
| Decimal-digit sources | 233 | 233 |
| Decimal-digit weight | 532 | 532 |
| Logical fields | 4,285 | 4,285 |
| Sources and reads, each | 22,114 | 22,334 |

**Why the distinction matters.** In the [digit registry](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-registry.tsv#L25), Latin `7` uses `02.ZZ.ZZ.00.iB`. Persian and Urdu `۷` use [`02.ZZ.ZZ.00.kR`](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-registry.tsv#L638). Neither links to [Number](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/as-extension.tsv#L19-L22). Newly introduced Arabic `٧` does. French superscripts `²` and `³` belong to Number without being decimal digits here. Before #658, the broader field reflected the import order.

**Bounded check.** I added the missing 20 `member_of` and 20 `members` rows in memory. Every original field row remained. Only the Number field gained rows across the 11 states of the covered catalogue. When English, French and Persian sevens were all open, Number still had 235 sources and gained three contextual parent reads. All 3,393 Cold paths passed. The folded row SHA-256 in this host experiment was `396932412b1dcdd0deaf721868c5e48e59aa6a273f3b2bf0206c89fa3d17770d`. Compare the relationships and their weights. The trajectories can vary.

<details>
<summary>Read-only reproduction on the #657 replay outputs</summary>

From the repository root, set `a` to the private directory produced by the [replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/SHARED-AS.md#reproduce). This check reads the cumulative changes and folded sources. It derives required classes from source metadata separately from the generated role memberships.

```bash
PYTHONPATH=tools/linguistics python3 - "$a" <<'PY'
import json
import sys
from pathlib import Path
from collections import Counter
from manifest import component_key

trial = Path(sys.argv[1])
def read(name):
    return json.loads((trial / "covered" / name).read_text())

study = read("study.json")
source = {component_key(r["locale"], r["form"]): r["categories"]
          for r in read("evidence.json")["uses"]}
number = study["classes"]["N"]
decimal = next(a[-1] for a in study["additions"] if a[:2] == ["shared", "decimal-digit"])
parents = set(map(tuple, read("added.json")["member_of"]))
members = set(map(tuple, read("added.json")["members"]))
required, expected = set(), Counter()
for i, r in enumerate(study["roots"]):
    if len(r["inputs"]) != 1:
        continue
    cats = source.get(r["key"])
    if cats is None:
        cats = [item["category"] for item in study["provenance"][r["key"]]]
    assert len(cats) == 1
    group = study["classes"][cats[0][0]]
    for role in r["roles"]:
        required.add((role, group))
    if group == number:
        expected[str(i), r["mass"]] += 1

missing = required - parents
assert missing == {(a, b) for a, b in required if (b, a) not in members}
print("single-scalar pairs required", len(required), "missing", len(missing))
print("missing by class", Counter(b for a, b in missing))
votes = {number: Counter(), decimal: Counter()}
for line in (trial / "covered-catalogue/after.rows").read_text().splitlines():
    tag, field, *rest = line.split()
    group = field.rsplit("/", 1)[-1]
    if tag == "S" and field.startswith("membership/") and group in votes:
        votes[group][rest[0], int(rest[2])] += 1
for name, counts in [("Number", votes[number]), ("expected", expected), ("decimal", votes[decimal])]:
    print(name, sum(counts.values()), sum(m * n for (_, m), n in counts.items()))
print("missing sources", sum((expected - votes[number]).values()),
      "unexpected sources", sum((votes[number] - expected).values()))
PY
```

</details>

**Outcome.** The [#658 review](#review-of-658) confirms this prediction on the extended catalogue. The original control remains available.

---

**Earlier evidence through #656.** The counts and omissions in the preview below describe the original trials. The [#657 review](#shared-as-review) above supersedes the earlier handoff.

## Shared AS field

The first linguistic definition above the neutral Core endpoint is its use. **The token ID allocated to that definition is the field identity carried into a composed object.** Two presentations of the same ordered input in the same defining role reference one Cold token. Another role gets its own token, even within a single language. Source evidence establishes the role. A locale, a similar shape, a Unicode class or a matching gloss alone cannot establish equivalence. The notation helps a reader.

| Level | Latin capital A in English and French |
| --- | --- |
| Structural endpoint | Both use Core `00.00.00.00.23` (U+0041). It has no language or letter role by itself. |
| Entry into linguistic space | Both reference the **same** `U+0041 AS letter` token. A membership in that ID supplies the specific field. A general Letter relationship can also connect other letters. |
| Linguistic presentation | English `02.00.00.00.03` and French `02.01.00.00.03` retain their respective alphabet, language and ancestry. |
| Higher construction | Each occurrence contributes through its selected role. An element of mass 2 in a larger mass M gives 2 to that field, a share of 2/M of the object. Possible alternatives supply no divisor and add no literal mass. |

The primary study has two working scopes. One composes nibbles through the structural endpoint. The other composes the linguistic symbol down to that boundary, including its function and direct language. Warm retains the reference to the defining token. Hot resolves its exposed share with the other fields. The ID survives when the function has no separate body. A local solver index may change between runs. A new grouping token or a third physical level is unnecessary.

### Why the original trial fell short

The [trace](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function-trace.txt#L20-L30) has English `02.ZZ.ZZ.00.CU` and French `02.ZZ.ZZ.00.J9` for the same letter. They share Core and the broader `L` class, which also includes B. The [first seed](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function_seed.py#L93-L164) keys a function by presentation and local position. The [decimal extension](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/decimal_seed.py#L49-L106) allocates a fresh role for each new local digit. Its common decimal and numbering-system relationships are useful, independent dimensions. English and French `7` also need the same U+0037 digit token. Persian `۷` has a different input and can still participate in the broader decimal field.

A shared role must not import every language in which it occurs. The [SNode owner](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/assembly/composed_snode.cpp#L38-L55) follows upward memberships transitively. Keep local links on the presentation or its use. Remove both directions of superseded role-to-local-inventory links in the candidate. Retain the common relationships. Test both English and French memberships independently. Check that any other context-specific relationship remains with the appropriate use.

### What the offline check demonstrated

I reconstructed the [seed](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function-trace.txt), ancestry and [four increments](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/decimal-trace.txt#L44-L62) against the pinned files. Both original change digests and all four incremental digests matched. I applied the preview below to the reconstructed shared records, checked both directions, and exercised the [common inputs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function_assembly.h#L116-L144), [two-scope assembly](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/endpoint_study.cpp#L149-L180), Warm validation and C++ host field enumeration with an in-memory reader. These are relationship checks. A fresh database read, ordinary SNode execution and save recovery on the revised seed still need a run.

| Frozen input | Before | Preview |
| --- | ---: | ---: |
| Presentations | 2,907 | 2,907 |
| Single-role, single-scalar alphabet letters in scope, distinct AS IDs | 2,031 | 778 |
| Default decimal digits, distinct AS IDs | 200 | 20 |
| All distinct AS IDs including unchanged cases | 2,910 | 1,477 |
| Folded fields | 5,898 | 4,465 |
| Folded sources and non-contextual reads, each | 20,320 | 20,320 |

The crosswalk accounts for the entire difference of 1,433 provisional IDs. After substituting the reviewed keys and coalescing field names, every folded source and read matched, including its path and weight. All original presentation identities, masses, language links, alternative-use examples and ordered Core inputs survived. Two runs produced six identical JSON files. A changed input delta was rejected before output.

* The Latin A field had nine sources in `cs de en es fr it nl pt tr`, each contributing 2. The total stayed 18 when opening English at entry 762 and French at 1175. The sources moved to paths `762/0` and `1175/0`. The parent reads became contextual. Refolding restored the starting rows.
* In a separate five-root control, English and French A supplied exactly 2 each. English B, Cyrillic А (U+0410) and a bare U+0041 supplied zero to this field in all five states.
* For this fixed preview only I used the lowest existing provisional ID in each equivalence set. For A that was `02.ZZ.ZZ.00.3N`. No permanent address was assigned. Persist the reviewed mapping once, reserve superseded addresses and prove stability under reorder and extension. Never reselect a minimum on each import.

## Reciprocal Cold links

**Cold and the engine use opposite directions for “child”.** In Cold the question is “what is made from this definition?” In the engine it is “which parts belong to this occurrence?” The cache manager assembles the second from the first.

| View | Parent | Children |
| --- | --- | --- |
| Cold, a structural endpoint | U+002D | All AS definitions made from this endpoint, including its hyphen, minus and spacing uses |
| Cold, one of those AS definitions | U+002D AS minus | Every linguistic construction made from that role, including the applicable glyph |
| Engine, two-scope study | One mounted linguistic symbol | The endpoint occurrence inside that symbol when exposed. The subsumed AS token ID supplies a field. |

The [Cold child list](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/kernels/database/schema/schema.sql#L187-L214) supports reverse navigation. Following it never mounts the returned definitions. In the opposite direction, the [engine](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/assembly/composed_snode.cpp#L104-L134) constructs child paths from the containing object’s ordered **constituents**. In the two-scope study the [cache assembly](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/endpoint_study.cpp#L154-L200) checks [the AS inputs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function_assembly.h#L114-L144) and carries their common ordered structure once. A different working scope may expose more of the intervening structure.

For every affected Cold definition, keep the path through the applicable AS tokens to all the linguistic children and the reciprocal path to their inputs. Preserve unrelated children, including byte uses in other structures. Store one reverse listing per pair. Preserve each genuine repeated position in the ordered construction.

**Observed on 30 December.** I checked the [original inventory](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/data/linguistics/previews/bootstrap-20/inventories.json), reconstructed [#655 shared trial](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/DECIMAL-FUNCTIONS.md) and the [offline preview](#offline-bulk-preview). Both candidates remove every one of the 2,741 direct Core-to-glyph pairs on both sides. The retained October data still describes that original path. These comparisons do not establish a migration of a retained database.

| Cold relationship in the isolated candidates | Shared trial | Shared-ID preview |
| --- | ---: | ---: |
| Distinct Core inputs with linguistic links | 910 | 910 |
| Endpoint child links to AS tokens | 2,944 | 1,511 |
| Endpoint child links directly to these glyphs | 0 | 0 |
| Distinct AS tokens | 2,910 | 1,477 |
| AS-to-presentation pairs in reciprocal membership | 2,910 | 2,910 |
| AS-to-presentation pairs in structural child lists | 2,905 | 2,905 |
| AS-to-selected-use pairs in structural child lists | 5 | 5 |

The preview gives Core U+0041 one A-as-letter child, which lists all nine linguistic A presentations. The gap is confined to **five links across two presentations** in this input. The [child rows](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function-trace.txt#L103-L124) for English U+002D and Hebrew U+05F4 lead to selected uses. Only the [membership rows](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function-trace.txt#L165-L176) point back to the original presentations for all five functions. A successful fold or restart alone cannot certify the stored reverse path.

| Presentation | AS suffixes | Existing structural children, respectively | Required presentation ID |
| --- | --- | --- | --- |
| English `-` | `CG`, `CH`, `CI` | `CJ`, `CK`, `CL` | `02.00.00.00.2G` |
| Hebrew `״` | `MQ`, `MR` | `MS`, `MT` | `02.10.10.00.0l` |

Suffixes belong to the provisional `02.ZZ.ZZ.00` block. **Correction to the earlier interpretation.** The reported 6 and 8 came from encoding three or two alternative roles as simultaneous literal constituents and summing them in the [bulk validator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function_seed.py#L70-L85). They were never observed engine masses. A reverse list carries no mass. An unmatched reverse row fails reciprocity, and the [Warm mass check](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/kernels/database/warm/values.cpp#L226-L243) applies to the actual assembly. Keep both checks. The issue is how the source records distinguish possible uses from ordered occurrences at assembly.

**Independent host check.** I used the shared-ID preview with the [12-root control](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/endpoint-study.json), opening entries 2 and 3 in order at ordinal 0, then refolding each. In all five states U+002D supplied one endpoint contribution of 2, U+05F4 one of 4. The unqualified signs exposed all three and both role fields respectively. Each of the five selected uses supplied its full weight only to its own role among the alternatives. The bare endpoints supplied no AS weight. Refolding restored the original rows. This C++ check used reconstructed records and the existing projection. It tests assembly separately from the missing Cold child entries.

### Stream assembly from any token

**Longer-term ingestion.** The cache manager starts with nibbles and assembles each piece of the incoming stream into the largest structure it can recognize through the child lists. Each recognized piece becomes a compute unit at that size. Neighbouring pieces may reach different levels. An absent legitimate continuation cuts recognition short. A spurious continuation lets it run past a valid boundary. The current PoC task is to verify the data that makes these decisions possible.

**The Cold child list is the curated continuation list for its `token_id`.** A walk may start at any token. Compare the next stream ID with the current token’s stored child list. If listed, advance to that ID and use its list for the next step. If absent, the current level ends there. No lookup through membership, search for a later match or inferred shortcut can extend it. Distinguish a valid list that excludes the next token from a list that could not be loaded.

For example, starting at U+0041 in the shared-ID preview, the A-as-letter ID is a valid next step. From that AS token the French A presentation is valid. Trying the French presentation directly from U+0041 ends the level at the endpoint. Starting at the AS ID works independently of any prior walk. This is why the old direct links must disappear as well as the new links appearing.

**Offline check of the seed.** I used only the stored child pairs for each decision. Of 2,944 distinct endpoint, role and presentation paths derived from the inventory, 2,939 completed in both candidates. The same five attempts ended at the AS token whether starting at Core or directly at AS. The old direct glyph shortcuts all stopped, even with a valid next step later in the test stream. In a separate what-if check, supplying the five missing continuations in memory brought the count to 2,944 without changing any mass. That models reachability only. The five rows still need a reciprocal representation and verification on the isolated stores.

The [Cold reader](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/kernels/database/warm/cold_reader.cpp#L35-L54) currently fetches parents and upward memberships. The longer-term stream assembler will need the stored child lists. For the current seed work, test these continuations directly on fresh isolated reads, including starts at intermediate tokens and the first unlisted ID. Keep full stream assembly for later.

#### Sixteen starting values

Every raw data point enters through one of the sixteen nibble values `0` through `F`. The next value narrows the possibilities left by the previous ones. Organize the curated continuations in natural order so that the next input can address the relevant part directly. The same process continues from the recognized token at the next level. The sixteen values describe the input alphabet. They impose no limit on the number of higher definitions or fields.

**Offline example from the study.** Using the [ordered Core definitions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/validate_core.py#L44-L68) for the 910 different endpoint IDs in this study, I followed the nibbles of U+05F4. The counts below are specific to this inventory.

| Input so far | Compatible endpoints | What the next input distinguishes |
| --- | ---: | --- |
| `D` | 322 | The low nibble of the first byte |
| `D7` | 32 | The high nibble of the next byte |
| `D7 B` | 2 | U+05F3 or U+05F4 |
| `D7 B4` | 1 | Hebrew `״` at `00.00.00.01.MW` |

The input selects a path without scanning the remaining candidates. The counts describe the narrowing, with no recount at ingestion. An endpoint can have multiple AS roles. Identifying the endpoint alone leaves the choice of role to the containing definition.

**Implementation boundary.** The current [Cold child table](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/kernels/database/schema/schema.sql#L187-L214) records unordered pairs. The [ordered inputs](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/kernels/database/schema/schema.sql#L139-L178) preserve positions, including both occurrences in byte `44`. A reverse link alone cannot distinguish `41` from `14` when starting with nibble `4`. The experiment prepared directly addressable continuations from ordered inputs in advance. It verified all 256 byte values and both sets of 910 study endpoints, including shuffled input rows. It demonstrates the refinement rule on known encodings. It does not establish that the native reader implements the planned stream walk. The physical layout for larger structures remains open.

<details>
<summary>Reproduce the offline nibble check</summary>

From the same repository root and decimal output directory as the [preview](#offline-bulk-preview), run the check on `shared` or `as-preview`. The short Python example uses a table per observed prefix solely to test the data. A prefix is temporary state in this example, with no new Cold token allocation.

```bash
PYTHONPATH=tools/linguistics python3 - "$d/shared/study.json" <<'PY'
import json
import sys
from pathlib import Path
from random import Random
from validate_core import expected_definitions
from unicode_values import byte_address, nibble_address, character_address

roots = json.loads(Path(sys.argv[1]).read_text())["roots"]
inv = json.loads(Path("data/linguistics/previews/bootstrap-20/inventories.json").read_text())
core = expected_definitions(dict(values=inv["values"] + [r["digit"] for r in roots if "digit" in r]))
keys = sorted({p for r in roots for p in r["inputs"]})
n = {nibble_address(i): i for i in range(16)}

def stream(k):
    if k in n:
        return (n[k],)
    return tuple(i for part in core[k]["parents"] for i in stream(part))

def prepare(keys):
    step, count, complete = {}, {}, {}
    for key in sorted(keys, key=stream):
        path = ()
        for i in stream(key):
            nxt = path + (i,)
            step.setdefault(path, [None] * 16)[i] = nxt
            count[nxt] = count.get(nxt, 0) + 1
            path = nxt
        assert path not in complete
        complete[path] = key
    return step, count, complete

def check(keys):
    step, count, complete = prepare(keys)
    shuffled = keys.copy()
    Random(86).shuffle(shuffled)
    assert prepare(shuffled) == (step, count, complete)
    for key in keys:
        path = ()
        for i in stream(key):
            path = step[path][i]
            assert path is not None
        assert complete[path] == key
    return count

check([byte_address(b) for b in range(256)])
counts = check(keys)
p = stream(character_address(0x05F4))
print(len(keys), p, [counts[p[:i]] for i in range(1, len(p) + 1)])
PY
```

</details>

**Check assigned before #657.** In a fresh isolated read, start at a Core endpoint, follow the stored AS and linguistic child lists, then recover the reciprocal defining inputs. Verify the five presentation links separately from selected uses and memberships, including a glyph acquiring a second use. Then start at one mounted symbol and trace its engine children and AS fields. Show the common input once per occurrence, every applicable field and the full selected share. Keep real repetitions. If the writer or reader still conflates the two directions, show the first conflicting records and the smallest correction at that boundary. No solver change follows from this distinction.

<details>
<summary>Reproduce the child, membership and continuation checks</summary>

After running the [preview](#offline-bulk-preview) below, use the same repository root and `d`. This audit compares cumulative differences against the October input, whose linguistic child lists initially contained only direct Core-to-glyph pairs. It prints the two directories' observed counts and each missing structural link.

```bash
python3 - "$d/shared" "$d/as-preview" <<'PY'
from pathlib import Path
import json
import sys

def read(p):
    return json.loads(p.read_text(encoding="utf-8"))

seed = Path("data/linguistics")
ids = read(seed / "letter-seed-ledger.json")["entries"]
inv = read(seed / "previews/bootstrap-20/inventories.json")
old = {(x["address"], ids[c["key"]]) for x in inv["core_child_updates"]
       for c in x["children"]}
assert old == {(p["address"], ids[v["key"]]) for v in inv["values"] for p in v["parents"]}
for name in sys.argv[1:]:
    src = Path(name)
    roots = read(src / "study.json")["roots"]
    added = read(src / "added.json")
    removed = read(src / "removed.json")
    assert old == set(map(tuple, removed["cross"]))
    assert old == {(e, g) for g, _, e, _ in removed["token_parent"]}
    keys = {r["glyph"]: r["key"] for r in roots}
    expected = {(a, r["glyph"]) for r in roots for a in r["roles"]}
    roles = {a for a, g in expected}
    cross = set(map(tuple, added["cross"]))
    children = set(map(tuple, added["token_child"]))
    assert not (roles & keys.keys() or old & cross)
    assert cross == {(p, a) for r in roots for p in r["inputs"] for a in r["roles"]}
    assert cross | children == {(p, g) for g, _, p, _ in added["token_parent"]}
    members = {(a, g) for a, g in added["members"] if a in roles and g in keys}
    assert members == expected == {(a, g) for g, a in added["member_of"]
                                  if a in roles and g in keys}
    direct = {(a, g) for a, g in children if a in roles and g in keys}
    assert direct <= expected
    missing = sorted((keys[g], a) for a, g in expected - direct)
    print(src.name, len(cross), len(roles), len(direct), len(members), missing)

    # Use only the stored child pairs in this slice to decide each step.
    follows = {}
    for parent, child in cross | children:
        follows.setdefault(parent, set()).add(child)

    def walk(start, *stream):
        here = start
        for n, token in enumerate(stream):
            if token not in follows.get(here, ()):
                return here, n
            here = token
        return here, len(stream)

    paths = {(p, a, r["glyph"]) for r in roots for p in r["inputs"] for a in r["roles"]}
    stops = set()
    for p, a, g in paths:
        assert walk(p, a) == (a, 1)
        assert walk(p, g, a) == (p, 0)  # A later match cannot repair a miss.
        if walk(p, a, g) != (g, 2):
            assert walk(p, a, g) == (a, 1) and walk(a, g) == (a, 0)
            stops.add((a, g))
        else:
            assert walk(a, g) == (g, 1)
    assert stops == expected - direct
    print("complete", len(paths) - sum((a, g) in stops for p, a, g in paths),
          "of", len(paths), "stopped role/glyph pairs", len(stops))
PY
```

</details>

## Coverage by language

The baseline is the [20 locales](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/bootstrap-locales.json), [October inventory](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/data/linguistics/previews/bootstrap-20/inventories.json) and the 200 default digit presentations in [#655](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/DECIMAL-FUNCTIONS.md). Of 2,707 original presentations, 2,133 are in alphabets and 575 in punctuation. Hebrew U+05F4 is in both. All 575 locale/form pairs in ordinary and auxiliary punctuation matched the [pinned CLDR 48.2 files](https://github.com/unicode-org/cldr/tree/11299982335beb974c1c63c45265184e759c0f41/common/main) (540 + 45 with 10 overlaps). Main and auxiliary alphabet forms matched too.

The [original selector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/cldr.py#L5-L8) omits several other sources. Against the 2,907 presentations, I found **160 additional punctuation or symbol pairs covering 25 distinct marks**, 33 additional decimal digit pairs and 17 other visible numeric exemplar pairs. A separate check found **48 more currency pairs** covering 18 signs. These counts measure absent local presentations. They do not count missing functions on existing forms or imply missing Core definitions.

| Locale | Additional punctuation and symbols | Other digits | Other numeric exemplars | Currency check |
| --- | --- | --- | --- | --- |
| `ar` | `% + , / ; ~ × ؉ ٪ ٫ ٬ ‘ ’ “ ” ‰ ∞` | `٠ ١ ٢ ٣ ٤ ٥ ٦ ٧ ٨ ٩` | — | `฿` |
| `bg` | `% + ~ × ‰ ∞` | — | — | — |
| `cs` | `% + ~ × ‰ ∞` | — | — | — |
| `de` | `% + · ‰ − ∞ ≈` | — | — | `$ ¥ ฿ ₵` |
| `el` | `% + ~ × “ ” ‰ − ∞` | — | — | `$ ฿` |
| `en` | `% + ~ × ‰ − ∞` | — | — | `$ £ ¥ ₩ ₪ ₫ € ₱ ₹` |
| `es` | `% + ~ × ‰ − ∞` | — | — | `฿ ₧` |
| `fa` | `% + , ^ ~ × ؉ ٪ ‰ − ∞` | `0 1 2 3 4 5 6 7 8 9 ٤ ٥ ٦` | — | `$ ¥ ؋ ฿ ₽` |
| `fr` | `% + × ‰ − ∞ ≃` | — | `² ³ ʳ ˢ ᵈ ᵉ` | — |
| `he` | `% + ~ × ’ ” ‰ ∞` | — | — | `$ ¥ ฿ ₽` |
| `hy` | `% + - / ; ~ × ‐ ‑ ‰ ∞` | — | — | `$ ֏ ฿` |
| `it` | `% + ~ × ‐ ‰ − ∞` | — | — | `฿` |
| `ka` | `% + × ‰ ∞ ≈` | — | — | `₾` |
| `nl` | `% + ~ × ‰ − ∞` | — | — | `฿` |
| `pt` | `% + ~ × ‰ − ∞` | — | — | `฿` |
| `ru` | `% × ’ ‰ ∞ ≈` | — | `A B C D E F I L M V X` | `$ ¥ ฿ ₴ ₽` |
| `sr` | `% + ~ × ‰ − ∞` | — | — | `¥` |
| `tr` | `% + ~ × ‰ − ∞` | — | — | `$ ¥ ฿ ₺` |
| `uk` | `% + ~ × ‐ ‰ ∞` | — | — | `¥ ₴` |
| `ur` | `% + , ; ^ ~ × ‰ ∞` | `۰ ۱ ۲ ۳ ۴ ۵ ۶ ۷ ۸ ۹` | — | `$ ฿` |

### How to reproduce and extend the inventory

1. Resolve locale inheritance and aliases with the project reader and preserve the source path, number system, role, ordered form and provenance. I checked 23 XML files at the [locked commit](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/sources.lock.json). My UnicodeSet cross-check used local ICU4C 76.1. Repeat with the locked ICU4J 78.1 and Unicode 17 data before publishing a seed.
2. Add `punctuation-person` (9 missing pairs), the four quotation delimiters (8) and visible `numbers` and `numbers-auxiliary` exemplars (131). The union is 145. Compare both native and default systems. Inspect decimal, grouping, list, percent, plus, minus, approximately, exponent, superscripting exponent, per mille, infinity, NaN, time and currency separators. Their punctuation and symbol components add 65 pairs, bringing the union to 210. Preserve the whole context of composite expressions. A caret inside a sequence alone does not establish an independent operation.
3. The last column counts explicit single-scalar punctuation or symbol values in each locale’s `numbers/currencies/currency/symbol`, with 45 primary and 3 additional alternate pairs outside that union. Resolve inheritance and multi-character signs separately. A sign such as `$` can have several uses. Avoid inferring a particular currency from shape alone.
4. Defer unspecified formatting and preserve evidence for spaces and directional controls. Keep sequences and repeated components intact. The Czech index string `CH` needs a separate index check. An index entry alone does not establish a missing single glyph. [Exemplars](https://cldr.unicode.org/translation/core-data/exemplars) do not provide a complete mathematical inventory. Report gaps such as English `=` outside this pass for a separate source decision.

**Already present can still mean incomplete.** English and German U+002C currently have only punctuation roles. Their `latn` data identifies grouping in English and decimal separation in German. Add the evidenced positions to the existing presentations, retaining the punctuation use. Verify the ordinary shared role where evidenced, different numeric roles, and one selected contribution per occurrence. Preserve the [three hyphen-minus uses and two Hebrew uses](language-component-unicode-plan.md#one-presentation-and-several-functions). U+002D and U+2212 remain distinct.

## Offline bulk preview

Use the `shared` directory from the [decimal replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/DECIMAL-FUNCTIONS.md#replay) on [the reviewed revision](https://github.com/Human-Cognome-Project/human-cognome-project/commit/5cb60c93f58e1405221268ae94613ff1110cfd41). From the repository root, with `d` set to the decimal output directory and a fresh output path, run the block below. It reads JSON and writes a **candidate only**. The guards identify the particular reconstructed inputs used for this comparison. If a digest differs, compare the source evidence and directory first.

The output contains the candidate directory, an identity crosswalk, cumulative changes against October and separate changes against the shared trial. The preview only groups the specified letter and decimal rows. Existing alternatives, punctuation and sequences remain available for the next pass. No SQL runs and no missing presentation is invented.

<details>
<summary>Run the guarded preview with Python 3</summary>

```bash
PYTHONPATH=tools/linguistics python3 - "$d/shared" "$d/as-preview" <<'PY'
"""Preview shared AS definitions in the #655 shared seed. No database writes."""
from collections import defaultdict
from pathlib import Path
import argparse

from decimal_seed import role_map
from function_seed import SEED, check, diff, load, validate
from manifest import write_json
from populate import digest
from validate_core import expected_definitions


def preview(src, out):
    study = load(src / 'study.json')
    delta = load(src / 'added.json')
    removed = load(src / 'removed.json')
    # Limit this demonstration to the reviewed source, before further extensions.
    check(digest({k: study[k] for k in ('roots', 'additions')}) ==
          '66aa998e38935ddce34bfdbe385ac2fae1eddb46f6dbf4a4ef6b265890b05d26',
          'Unrecognized role directory')
    check(digest(delta) == 'f6bd957f962bea44b17a9b7ba68acfad38ce716e640e1604d3f78b51368b802f'
          and digest(removed) == '36109bbec2cb16f30da5c8374adb3c14aa36279cac6e8a07d256414d20db80a3',
          'Unrecognized input changes')
    old = {k: {tuple(v) for v in vv} for k, vv in delta.items()}
    entries = load(SEED / 'letter-seed-ledger.json')['entries']
    inv = load(SEED / 'previews/bootstrap-20/inventories.json')
    roots = {r['key']: r for r in study['roots']}
    alphabets = {key: 'alphabet:' + x['locale'] for x in inv['inventories']
                 for key in x['alphabet']}
    core = expected_definitions(dict(values=inv['values'] +
        [r['digit'] for r in roots.values() if 'digit' in r]))
    interpretations = defaultdict(list)
    local = set()
    for (key, position), role in role_map(study).items():
        row = roots[key]
        if len(row['roles']) != 1:
            continue
        if (position == alphabets.get(key) and row.get('class') == study['classes']['L']
                and len(row['inputs']) == 1):
            purpose = 'letter'
            local.add((role, entries[position]))
        elif position == 'decimal' and 'digit' in row:
            purpose = 'decimal-digit'
        else:
            continue
        interpretations[tuple(row['inputs']), purpose].append(role)
    check(local <= old['member_of'], 'Missing local inventory membership')
    # The original language glyph already belongs to its own alphabet.
    for row in roots.values():
        if row['key'] in alphabets:
            check(row['key'] in entries and entries[row['key']] == row['glyph'],
                  'Unexpected glyph address')
    # Choose a representative once for this frozen input. Reserve the old IDs.
    refs, mapping = [], {}
    for (inputs, purpose), roles in sorted(interpretations.items()):
        target = min(roles)
        for role in roles:
            check(role not in mapping, 'Contradictory role')
            mapping[role] = target
        refs.append(dict(inputs=inputs, purpose=purpose, token=target, prior=sorted(roles)))
    def ref(x):
        return mapping.get(x, x)
    after = dict(old)
    after['token'] = {v for v in old['token'] if v[0] == ref(v[0])}
    after['token_parent'] = {(ref(a), i, ref(b), w) for a, i, b, w in old['token_parent']}
    after['token_child'] = {(ref(a), ref(b)) for a, b in old['token_child']}
    after['cross'] = {(a, ref(b)) for a, b in old['cross']}
    after['member_of'] = {(ref(a), ref(b)) for a, b in old['member_of'] - local}
    after['members'] = {(g, a) for a, g in after['member_of']}
    for row in roots.values():
        row['roles'] = [ref(a) for a in row['roles']]
        for a in row['roles']:
            check((row['glyph'], a) in after['member_of'], 'Missing availability')
            for i, part in enumerate(row['inputs']):
                check((a, i, part, None) in after['token_parent'], 'Changed structural input')
    for addition in study['additions']:
        if addition[0] == 'function':
            addition[-1] = ref(addition[-1])
    role_map(study)
    # Reattach unchanged presentation masses for validation of the cumulative delta.
    retained = {(entries[v['key']], entries[v['key']], v['form'],
                 v['structural_mass_derived']) for v in inv['values']}
    for state in (old, after):
        validate(dict(state, token=state['token'] | retained), core)
    out.mkdir(mode=0o700)
    for name, value in [('study', study), ('identities', refs), ('removed', removed),
                        ('added', {k: sorted(v) for k, v in after.items()}),
                        ('from-shared-add', diff(old, after)),
                        ('from-shared-remove', diff(after, old))]:
        write_json(out / (name + '.json'), value)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('shared', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    preview(args.shared, args.out)
PY
```

</details>

## Next implementation and review

**Historical assignment for [#657](https://github.com/Human-Cognome-Project/human-cognome-project/pull/657).** See the [current placement assignment](core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent).

Package a bulk seed script with tests in the coding branch. Use a reviewed registry of ordered inputs and defining functions, including the evidence for each use. The preview's two example purposes and its input digests are test fixtures. Keep them out of the general importer and engine.

* Rebuild the adjusted candidate on a fresh isolated pair from the validated October base, with the original ancestry and digit evidence. Show the crosswalk against #655. The [append-only extension](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/decimal_seed.py#L175-L190) rejects changed roles and the [existing writer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/linguistics/function_seed.py#L196-L217) restricts removals. Preserve those guards. Compare both sides of each ordered, reciprocal Core and membership change, including reverse listings and unrelated children. Reject stale data. Read back from fresh connections and require zero changes on repeat.
* Separately record the additions and corrections from the coverage audit. Reuse existing glyphs first and add missing supported presentations. Keep source distinctions where evidence is incomplete. Report remaining gaps and distinguish a missing glyph from a missing role, a missing Core dependency or an undecided interpretation.
* Run the ordinary composed operator through fold, open, save, fresh-process restore against the same Warm references and refold. Check field IDs, selected weights and no foreign language links. Include the smallest conflicting records if a contract cannot represent a case. Keep the [placement comparison](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c042bbcf431cb4354eb8a7837a4f9b6e58586c5c/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) for the corrected data.

Return the evidence on [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-coding-agent-investigation). The review covers isolated data and the existing native path. Retained publication, geometry, main, merge and Phase 5 remain outside scope.
