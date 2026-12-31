# Shared AS identities and Cold continuations

[30 December assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c6f246b77edb79e08fcc2886e05c31ad5c16736a/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent) · [Pinned preview and five missing links](https://github.com/Human-Cognome-Project/human-cognome-project/blob/c6f246b77edb79e08fcc2886e05c31ad5c16736a/docs/glyph-function-seed-review.md) · [Original #657 rows and locale counts](as-trace.txt) · [Scalar class correction](#scalar-class-correction-after-657)

The base is #656 at `5cb60c93f58e1405221268ae94613ff1110cfd41`. The
[bulk script](as_trial.py) builds two fresh offline pairs from the October
exports. The first corrects the [#655 shared study](DECIMAL-FUNCTIONS.md).
The second repeats that correction before adding coverage. Both checked
the original pair on fresh read-only connections, matched the six-file
letter and digit preview (1,477 remaining IDs), then applied the wider
correction. All trial addresses remain experimental. No retained writes,
runtime classifier, stream assembler, placement or solver changes.

## Scalar class correction after #657

[Assignment and independent reproduction](https://github.com/Human-Cognome-Project/human-cognome-project/blob/1abebe2fed6d4223f0219cb38179073e15bb7f94/docs/glyph-function-seed-review.md#number-field-correction) · [Fresh database and replay evidence](as-class-trace.txt)

In [#657 at 3ffc4654](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3ffc46546f595eed796d94cc900604440746c6db)
only newly allocated roles acquired a scalar class during extension.
I reproduced the 20 missing Number links in both directions. They affect
200 Latin and 20 extended Arabic-Indic presentations. The [extension](as_coverage.py)
now applies the pinned scalar metadata to the completed role directory.
All 33 sequences keep their ordered inputs without inheriting a class.
The Number declaration moves later in the additions list. Its ID stays
`02.ZZ.ZZ.01.0K`. All IDs, role assignments, selected uses, child links
and ordered constructions match the reviewed study.

| Extended seed or folded catalogue | #657 | Corrected extension |
| --- | ---: | ---: |
| AS to scalar class pairs | 991 | 1,011 |
| Linguistic memberships in each direction | 11,300 | 11,320 |
| Number sources / weight | 15 / 60 | 235 / 540 |
| Decimal-digit sources / weight | 233 / 532 | 233 / 532 |
| Fields | 4,285 | 4,285 |
| Sources / reads | 22,114 / 22,114 | 22,334 / 22,334 |

Only Number gained rows in the 11 catalogue states. Opening English,
French and Persian sevens moved their shares to `2764/0`, `2794/0` and
`2784/0` with weights 2, 2 and 4. The three parents retained contextual
reads, giving Number 238 reads and still 235 sources. Arabic ٧ already
contributed 4. French ² and ³ each contributed 4 to Number and zero to
decimal digit. All 19 selected-use states matched #657 exactly.

The [checker](check_as.py) reconstructs each scalar from its presentation
key, verifies the ordered Core addresses and looks up Unicode 17 directly.
It checks both directions of class membership, then compares source and
read rows including paths, ordinals, contextual flags and unreduced shares.
The native frame checks compare ordinary and guarded CPU execution to
those declarations. Both studies restored expanded V5 saves in fresh
processes, advanced on the same Warm references and refolded. This
qualifies CPU relationships only. See the [matched placement comparison](NUMBER-PLACEMENT.md).
The [primary space trace](PRIMARY-SPACE.md) follows four literal constructions
through their AS roles without projecting those roles out.

### Repeat the correction

Keep the private [#657 replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3ffc46546f595eed796d94cc900604440746c6db/tools/linguistics/SHARED-AS.md#reproduce)
as `prior`. Use the same source cache, build, database templates, socket,
decimal directory `d` and `out`. The unchanged correction-only studies
are reused as the normalized #655 control. Use a fresh destination for
the extended pair and captures.

```bash
set -euo pipefail
umask 077
t=tools/linguistics
a="$out/classes"
mkdir "$a"
for name in corrected as-letter as-alternatives as-catalogue; do
  ln -s "$prior/$name" "$a/$name"
done
python3 "$t/as_trial.py" "$d/shared" "$out/seed/manifest.json" "$prior/preview" "$a/covered" --coverage
bash "$t/check-endpoints.sh" "$build" "$a/covered" "$a/covered-catalogue" as-catalogue
bash "$t/check-endpoints.sh" "$build" "$a/covered/selected" "$a/as-choices" as-choices
python3 "$t/check_as.py" "$d" "$a" --previous "$prior"
python3 -m unittest discover -s "$t/tests" -v
```

## Identity correction

The [registry](as-registry.tsv) fixes the complete ordered input and
defining function. The first ID survives. Every other listed ID maps to
that survivor and stays reserved. The initial selection follows the
preview convention once. Imports use explicit IDs. The [second ledger](as-extension.tsv)
also binds each new key to its own ID, starting on page 01. The [tests](tests/test_as_seed.py)
reverse the input directory, observations and extension ledger, insert a
synthetic earlier-sorting use and reject stale or missing bindings.

[Identity rules](as_seed.py) use the October alphabet and punctuation
positions, reviewed hyphen-minus uses and pinned decimal evidence. A
singleton L in an alphabet is a letter. Other alphabet entries keep the
alphabet position, including sequences and Hebrew U+05F4. No sequence
inherits its first scalar's class. Local memberships move off the shared
function. The presentation retains its language and inventories. Each of
the five existing higher uses also gets its own language and inventory.
The 2,907 presentation IDs, ordered inputs and masses remain fixed.

| Stored rows | #655 | Corrected | With coverage |
| --- | ---: | ---: | ---: |
| Presentations | 2,907 | 2,907 | 3,165 |
| AS tokens | 2,910 | 937 | 1,037 |
| Presentation to AS pairs | 2,910 | 2,910 | 3,359 |
| Linguistic tokens | 5,910 | 3,937 | 4,669 |
| Ordered parents | 5,864 | 3,884 | 4,433 |
| Linguistic child pairs | 2,918 | 2,923 | 3,744 |
| Core to AS pairs | 2,944 | 964 | 1,064 |
| Alternative inputs | 0 | 5 | 377 |
| Memberships, each direction | 14,389 | 9,543 | 11,320 |

## Decision for review at the Cold boundary

The [five-table schema](../../kernels/database/schema/schema.sql) defines
`token_parent` as ordered constituents and `token_child` as their inverse.
English `02.00.00.00.2G` illustrates the conflict. The hyphen AS
`02.ZZ.ZZ.00.CG` listed selected use `02.ZZ.ZZ.00.CJ` but omitted the
presentation. Inserting all three roles as literal parents would require
mass 6 for a symbol of mass 2. A reverse row alone lacks an inverse.

**Trial representation accepted for isolated PoC use.** On the isolated linguistic clone only,
[trial_as_input](as_links.py) stores one unordered (glyph, role) pair per
alternative, with a foreign key to its reciprocal `token_child` row.
The trial extends the child relation to cover both types of input.
A single role still uses the ordinary unary literal. A multi-role glyph
has zero additive parents. Its alternatives carry neither ordinal nor
mass. The ordinary reader continues to load ordered literals and
memberships. The seed checks the new relation independently. This is an
experimental departure from the five-table inverse contract and needs
a maintainer decision before any retained adoption. Existing schema,
reader and mass validation stay intact.

The first attempt with only the original representation preserved the
five omissions. After the updated handoff we restarted the isolated
server and built fresh pairs for the typed inverse. Both now include
`CG CH CI` to `02.00.00.00.2G` and `MQ MR` to `02.10.10.00.0l` in
addition to their selected uses. When 174 existing glyphs gain another
role, the previous unary input changes type and its child link stays.
No linguistic child row disappears in the coverage increment.

On each read, the walk checks only stored child lists for linguistic
next IDs. It starts separately at each endpoint and AS. All 2,944
corrected and 3,393 extended triples completed. Direct glyph shortcuts
and an unlisted ID followed by a valid one stopped at the first miss.
An unloaded list raises an error. Inverse checks recover ordered inputs,
including repeats, verify both membership directions, and distinguish
selected uses. Unrelated Core row counts and digest sums matched. A modified
#655 input was rejected before creating output. Both pairs wrote zero
rows on the second pass. The two stores are disposable isolated copies with
separate commits. This script is unsuitable for retained migration.

The [offline nibble check](https://github.com/Human-Cognome-Project/human-cognome-project/blob/6dff9b1a708e737b46d63d37255dbeebc7463e8e/docs/glyph-function-seed-review.md#sixteen-starting-values)
reproduced all 256 bytes and 910 corrected endpoints under shuffled
input. The 953 extended endpoints passed using the additional source
forms. For Hebrew U+05F4, D → D7 → D7B → D7B4 narrowed the corrected set
through 322, 32, 2, 1 and the extended set through 336, 32, 2, 1. This
checks ordered data only. Cold child pairs remain unordered.

## Coverage and open source decisions

[CLDR 48.2, ICU4J 78.1 and Unicode 17](sources.lock.json) drive the
[audit](as_coverage.py). The private evidence file includes resolved XML
paths, aliases and inheritance, number systems, raw patterns, ordinals,
categories and the deferred observations. CLDR revision
`11299982335beb974c1c63c45265184e759c0f41` reproduced all 575
punctuation pairs (540 ordinary, 45 auxiliary, 10 overlapping).

* Person punctuation added 9 missing pairs, delimiters 8 and visible
  numeric exemplars 131, with 145 in the union. Default and native
  symbol components added 65 more. The 210 comprise 160 punctuation or
  symbol pairs across 25 marks, 33 digits and 17 other numeric exemplars.
  Native Arabic and Urdu supply ten digits each. Persian adds ten Latin
  digits and three further Arabic digits from the exemplars.
* Explicit local currency symbols added 45 primary and 3 alternate pairs
  across 18 signs. English `$` has the explicit USD use. The inherited
  narrow ARS and AUD signs are separate evidence. The audit preserves
  2,233 inherited results, 483 local multi-character values and 13
  local single characters outside P/S for separate interpretation.
* The last two columns of [the locale table](as-trace.txt) count new
  presentation-to-function links. 184 attach to 174 existing glyphs and
  265 attach to 258 new glyphs. This adds 100 AS definitions. Numeric
  exemplar alone states list inclusion. Where a specific symbol use is
  available we use that evidence. French superscripts and Russian Latin
  letters gain no inferred operator or numeral value.
* The caret in `×۱۰^` retains its component position and raw expression.
  There is no standalone power claim. Exponent text (such as Arabic
  `أس`), NaN strings, spacing and directional controls remain in the audit.
  French U+202F grouping survives verbatim. Czech index `CH` needs an
  index decision. English `=` needs an additional source. No Core input
  was missing for the admitted set.

## Native checks

The [readback](function_readback.cpp) checks both glyphs, all selected
uses and combined constructions against Cold records. The English
three-use object sent and received (2,2,2), changing to (0,4,2) when
the first slot repeated the second. Hebrew gave (4,4) and (0,8).
Sibling weights stayed fixed. Additive alternatives failed validation.

The ordinary and guarded Release CPU operators used the same direct
two-thread FP32 path as #656. The prepared positive control exited 97.
[Frame checks](../viewport/tests/check-selected-symbols.mjs) compared all
live fields, sources and reads, checked expanded paths, contextual parent
reads, centres, poses, V5 recovery in a fresh process using the same Warm
references and template, advancement and refold. Each study released all
four leases and left Warm unchanged. [Independent checks](check_as.py)
compare the folded multiset and check local inventories, roles, languages
and digit groups per path. The catalogue exposes available roles. The
separate occurrence replay chooses one per use.

| Replay | Roots | Folded fields | Sources and reads each | Frames per binary |
| --- | ---: | ---: | ---: | ---: |
| A control | 5 | 21 | 41 | 17 |
| Both multi-use signs, uses and controls | 12 | 36 | 107 | 17 |
| Corrected catalogue | 2,907 | 3,925 | 20,320 | 32 |
| Extended catalogue | 3,165 | 4,285 | 22,334 | 32 |
| Selected occurrences | 377 | 501 | 2,444 | 52 |

* After ID substitution and merging duplicate field declarations, all
  44,565 folded rows matched #655. The nine A presentations contributed
  18 to `02.ZZ.ZZ.00.3N`. Opening English and French moved 2 each to
  `762/0` and `1175/0`. The five-root control had just these two A votes
  of 2 each. B, Cyrillic А and bare U+0041 gave zero. The broader L
  relationship and distinct languages remained.
* English and French 7 share `02.ZZ.ZZ.00.iB`. Persian and Urdu ۷
  share `02.ZZ.ZZ.00.kR`. Arabic ٧ uses `02.ZZ.ZZ.01.0Z`.
  Decimal contributions rose from 200 with mass 420 to 233 with mass 532.
* English and German comma share `02.ZZ.ZZ.00.1V` as punctuation.
  English grouping uses `02.ZZ.ZZ.01.05` and German decimal separation
  uses `02.ZZ.ZZ.01.11`. Each selected use contributed 2 only to its
  own role among these three. In the 12-root study, signs opened to
  one endpoint each at `2/0` and `3/0` with masses 2 and 4. All five
  AS fields remained. The selected English uses each contributed 2 to
  one role, and the Hebrew uses gave (4,0) and (0,4). Bare endpoints had
  zero AS weight.

## Reproduce

Follow the [decimal replay](DECIMAL-FUNCTIONS.md#replay) through
`shared-run` with the pinned tools, private PostgreSQL 16 socket,
validated October templates and Release build. The CPU executable here
had SHA-256 `a99f2c89fde2e2329d12642f2a392163ae8606c676b615fcd5d62dfaf0be4bae`.
Keep the previous absolute `out`, `build` and `d`. Fetch the linked
review revision first. Keep database identifiers, captures and saves
private. Allow space for two more fresh pairs.

```bash
set -euo pipefail
umask 077
t=tools/linguistics
a="$out/as"
mkdir "$a"
export PYTHONPATH="$PWD/$t"
git show c6f246b77edb79e08fcc2886e05c31ad5c16736a:docs/glyph-function-seed-review.md \
  | sed -n '/^"""Preview/,/^PY$/p' | sed '$d' > "$a/preview.py"
python3 "$a/preview.py" "$d/shared" "$a/preview"
python3 "$t/as_trial.py" "$d/shared" "$out/seed/manifest.json" "$a/preview" "$a/corrected"
python3 "$t/as_trial.py" "$d/shared" "$out/seed/manifest.json" "$a/preview" "$a/covered" --coverage
clang++-15 -std=c++17 -O2 -Wall -Wextra -Werror \
  -Ikernels/database -Iengine/tests/snode_comparison -Itools/viewport/vendor \
  -I"$(pg_config --includedir)" "$t/function_readback.cpp" \
  "$build/libwarm_toolbox.a" "$build/libwarm_values.a" -lpq -o "$a/readback"
for stage in corrected covered; do
  trial=$(cat "$a/$stage/trial")
  [[ $trial =~ ^trial_[0-9a-f]{12}$ ]]
  createdb "${trial}_warm"
  "$a/readback" "$a/$stage/study.json" "$trial" "${trial}_warm" \
    data/linguistics/letter-seed-ledger.json
done
for profile in as-letter as-alternatives as-catalogue; do
  bash "$t/check-endpoints.sh" "$build" "$a/corrected" "$a/$profile" "$profile"
done
bash "$t/check-endpoints.sh" "$build" "$a/covered" "$a/covered-catalogue" as-catalogue
bash "$t/check-endpoints.sh" "$build" "$a/covered/selected" "$a/as-choices" as-choices
python3 "$t/check_as.py" "$d" "$a"
git show 6dff9b1a708e737b46d63d37255dbeebc7463e8e:docs/glyph-function-seed-review.md \
  | sed -n '/Reproduce the offline nibble check/,/^<\/details>/p' \
  | sed -n '/^import json$/,/^PY$/p' | sed '$d' > "$a/nibbles.py"
python3 "$a/nibbles.py" "$a/corrected/study.json"
sed 's/inv\["values"\] +/inv["values"] + json.loads(Path(sys.argv[2]).read_text())["uses"] +/' \
  "$a/nibbles.py" > "$a/extended-nibbles.py"
python3 "$a/extended-nibbles.py" "$a/covered/study.json" "$a/covered/evidence.json"
python3 -m unittest discover -s "$t/tests" -v
```
