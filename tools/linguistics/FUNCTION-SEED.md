# Cold function layer on a private copy

This records the original #650 control. See the [two-object study](ENDPOINTS.md)
for the follow-up on #652, including the missing endpoint contributions,
two Warm revisions, live CPU replay and fresh V5 recovery.

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8193563125)
· [Data review #138](https://github.com/Human-Cognome-Project/human-cognome-project/issues/138)
· [Rows and projection](function-trace.txt)

**Candidate for review.** The [bulk comparison](function_seed.py) uses
fresh clones of the [October pair](../../data/postgres/snapshots/2026-10-13-letter-seed-validation/MANIFEST.md).
All 2,772 retained addresses, surface forms, masses and original memberships
survived. The candidate adds 2,710 function tokens, five scalar class
groups, five single-use constructions and four composite test objects.
All 2,724 additions have NULL notation. Their `02.ZZ.ZZ` addresses
are trial IDs, with no permanent allocation.

## What one position means

The retained glyph joins each applicable function by `member_of`. Each
function lists the presentation in `members`. The function has the
original ordered Core parents and joins the evidenced inventory. That
inventory reaches the language. The glyph also keeps its direct language.
A single-use glyph has its function as its only literal parent.

For a glyph with alternatives the unqualified glyph is a presentation
with its original mass and all availability memberships. It has no
additive parents. A higher construction orders **uses**. Each use has
one function as its literal parent and joins that same function's field.
Its identity represents a construction at a position, with no separate
presentation or notation. A repeated use reuses the same ID. The native
test rejects disagreement between the two links. Membership adds no
literal mass.

For example, the English sign `02.00.00.00.2G` previously had Core parent
`00.00.00.00.1j`. In the candidate the sign joins functions ending in
`CG`, `CH` and `CI`. Each has that same Core parent, which lists all
three as children. The higher composite `CM` orders uses `CJ CK CL`.
Changing only its first position gives `CN` with `CK CK CL`. The
return list on `CK` includes `CN` once. See the [exact changes](function-trace.txt)
in both directions, including English and French A and Hebrew U+05F4.

**Decision for review.** A bare multi-role presentation exposes every
role through membership. Its ordered endpoint construction is available
via each function. A parent-only walk from the unqualified presentation
stops there. [ColdReader](../../kernels/database/warm/cold_reader.cpp)
can load all its functions via upward memberships and the selected path
from a use. Navigation from a function back to its presentation needs
the stored `members` list, which the bulk checks read. ColdReader itself
has no downward membership query. If a literal path on the bare glyph is
required too, the existing additive parent model cannot express that
choice. For the mass-4 Hebrew presentation, two mass-4 parents at
ordinals 0 and 1 fail v3 validation with `construction mass mismatch`.
No tie-breaker chooses a default role here.

## Evidence and limits

- The pinned inventory supplied 2,707 language presentations. Each
  inventory position receives its own ID within that presentation.
  Hebrew U+05F4 is in both the Hebrew alphabet and punctuation lists.
  U+0022 has a separate input and glyph. The hyphen, minus and spacing
  roles of English U+002D are examples from #138. The other 18 inventories
  containing it only establish a punctuation listing.
- For single scalars the pinned Unicode 17 general category supplies its
  broad class. English and French A share Letter and Core `00.00.00.00.23`
  and retain separate language paths. This class describes the scalar.
  It supplies no grammatical decision. For 33 multi-scalar forms the
  individual metadata and order remain available. Classification of the
  whole form beyond inventory evidence remains open.
- [The native check](function_readback.cpp) recursively loads each
  public dependency once per assembly through SharedManager and read-only
  ColdReader. It retains every ordered occurrence through the nibble
  inputs. The bulk report supplies the requested roots and test expectations.
  All tool bodies and edges come from PostgreSQL. The check validates a
  coordinate-free v3 bundle and uses the existing [host projection](../../engine/tests/snode_comparison/bindings.h)
  on a single comparison scale. No Warm publication, geometry, Hot tick
  or device run is claimed.
- The isolated [#545](https://github.com/Human-Cognome-Project/human-cognome-project/pull/545)
  control kept all addresses and added 11 groups and 27 reciprocal
  memberships. For 2,133 alphabet roots the native projection matched
  the expected contributor IDs and masses in each field. Membership
  shares changed from 4,523 across 43 groups to 8,533 across 54.
  The candidate uses the original hierarchy.
- The full Core check compared 4,382,976 contiguous parent positions
  with 4,333,104 distinct local reverse pairs. U+1F3C has two BC
  positions. U+1F600 is an extra four-byte Core control. The candidate
  replaced 2,741 cross-store edges with 2,744 and preserved the original
  pre-seed Core row counts and digest sums outside those links.

| Use in a higher construction | Source and receiver weights | Language weight |
|---|---|---:|
| Hebrew alphabet or punctuation | (4, 0) or (0, 4) | 4 |
| Both folded together | (4, 4) | 8 |
| Repeat punctuation at position zero | (0, 8) | 8 |
| Hyphen, minus or spacing | (2, 0, 0), (0, 2, 0) or (0, 0, 2) | 2 |
| All three folded together | (2, 2, 2) | 6 |
| Repeat minus at position zero | (0, 4, 2) | 6 |

All alternatives were open in the same projection. Expanding the
composites recovered the individual weights. Sibling weights matched
across all fields. Replacing every tool's notation left contributions
and receiving weights unchanged.

## Reproduce

Start from the PR checkout based on #649 at
`9de34fb335c433f6614a6c81dd701c6cc756322a`. Use the
[linguistics prerequisites](README.md#requirements-and-pinned-sources),
Clang 15, libpq and a private, idle PostgreSQL 16 cluster with
`PGHOST`, `PGPORT` and `PGUSER` set. Supply the actual Git LFS payloads
in `pair`. The following commands create new databases. Use a fresh
cluster for the restore. The two restored templates stay unchanged.
The output directory and trial databases are private.

```bash
set -euo pipefail
umask 077
out=$(mktemp -d)
tools=tools/linguistics
pair=data/postgres/snapshots/2026-10-13-letter-seed-validation
(
  cd "$pair"
  echo 'f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121  hcp_core.sql.gz' | sha256sum -c -
  echo '9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296  hcp_linguistics.sql.gz' | sha256sum -c -
)
createdb candidate_ling
createdb candidate_core
gzip -dc "$pair/hcp_linguistics.sql.gz" | psql -Xq -v ON_ERROR_STOP=1 -d candidate_ling
gzip -dc "$pair/hcp_core.sql.gz" | psql -Xq -v ON_ERROR_STOP=1 -d candidate_core
control=df06212ae381088764f08a618c57fe0e8f4c6892
git show "$control:$tools/bootstrap-groups.json" > "$out/groups.json"
git show "$control:data/linguistics/letter-seed-ledger.json" > "$out/ledger.json"
python3 "$tools/import_inventory.py" fetch
python3 "$tools/import_inventory.py" preview --profile "$tools/bootstrap-locales.json" --out "$out/seed"
python3 "$tools/function_seed.py" "$out/seed/manifest.json" "$out/groups.json" "$out/ledger.json" "$out/trial"
"$tools/check-function-readback.sh" "$out/trial"
python3 -m unittest discover -s "$tools/tests" -v
```

The bulk script compares the full pinned manifest, ledger, inventory and
actual baseline batch before writing. Only new randomly named clones
are opened for changes. It locks the clones, accepts only the exact
baseline or the complete candidate, compares committed rows and repeats
the operation. Separate clone commits are suitable only for this isolated
experiment. After interruption use a new output directory and new clones.
The existing [population guard and recovery protocol](populate.py) are unchanged.

`added.json` and `removed.json` contain the complete differences.
`study.json` contains the root list, provisional key map, scalar evidence
and test controls. The second pass had zero changes and a separate fresh
run reproduced both difference files byte for byte. In the first
development run the removal guard caught a reversed difference before
writing the ancestry additions. The reported runs use the corrected
comparison on fresh clones.
