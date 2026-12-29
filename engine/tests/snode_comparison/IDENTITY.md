# Remove the original while its Hot copy stays live

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8155496563)
from [#645 at d958ce8e](https://github.com/Human-Cognome-Project/human-cognome-project/commit/d958ce8eec1416c90841a30bde1e6d070ac494e4)
· [Observed commands and frames](identity-trace.txt) · [Survivor checks](check-identity.sh)

## Reproduce

Use the [dedicated multilingual CPU setup](DUPLICATE.md#try-it) and
[build pins](LIVE-CATALOGUE.md#reproduce) with this comparison. Export
the trusted context and Warm connection for the idle fixture. Run
sequentially from this checkout with fresh output directories, Bash,
GNU awk and PostgreSQL 16 statistics enabled.

```bash
set -e
comparison="$PWD/engine/tests/snode_comparison"
cmake --build "$CPU" -j2 --target snode_cost
max=18446744073709551615
"$comparison/check-duplicate.sh" "$CPU" "$private/cyrillic" 2000 "$max" original-first
"$comparison/check-duplicate.sh" "$CPU" "$private/latin" 190 "$max" original-first
"$comparison/check-duplicate.sh" "$CPU" "$private/copy-first" 190 "$max"
```

For the first case interactively, run `"$comparison/inspect-study.sh" "$CPU"`
in a new private directory. Enter the following commands one per prompt.
On this publication `pair 2000` supplies the field and paths for ц.

```text
checkpoint good.study
pair 2000
select 937 . 0 0/0 0/1
duplicate 937 18446744073709551615
watch membership/02.02.00.00.01 18446744073709551615 937
tick
drop -1
drop 937x
drop 937 938
observe
drop 937
select 18446744073709551615 . 0 0/0 0/1
tick
checkpoint survivor.study
quit
```

## Command checks

At `d958ce8e`, with both roots folded, `drop -1` removed the maximum
ID. `drop 937x` removed 937. After `add 937`, `drop 937 938` removed
937 again. Formatted extraction into an unsigned integer accepted
a sign or stopped at a numeric prefix.

The [command handler](retained.inc) and [watch](inspect.inc) parse
complete unsigned decimal tokens with `from_chars`. The original
#646 check also rejected declared zero. [Live selection](SELECTION.md)
restricts the nonzero rule to fresh Hot IDs. Fixed argument
lists must end after the last token. A selection can instead end at
its ID to fold, or continue with valid declared paths.

With the maximum ID live, the driver checks 34 malformed commands per
run. After each refusal it compares the active watch, all five audit
files, the 60,928-byte good save and the manifest byte for byte.
The valid controls include selecting parts, folding, switching off
the watch, re-admitting the original and dropping the exact maximum ID.

## What survived

Hot records the source entry alongside the new ID at admission. The
watch shows `source_entry` and each full audit includes a
`D HOT SOURCE` row in `.detail`. The audit compares even hidden paths
against the source declaration. The original can leave the live roster
while that declaration remains available.

| Watched field | Both, copy folded | Original removed | Copy expanded and advanced |
|---|---:|---:|---:|
| ц from 937, sources / mass | 77 / 340 | 75 / 336 | 76 / 336 |
| Ê from 63, sources / mass | 130 / 412 | 128 / 408 | 129 / 408 |

Only the original's two weight-2 shares left each watched field. All
surviving sources retained their order, and every remaining body
kept its claim and pose through removal. The folded copy sent and
read weight 4. On expansion, paths `0/0` and `0/1` each sent and
read weight 2. The root read weight 4 as context. The copy kept its
generation-3 root claim and gained three generation-5 part claims.

The driver compares all field, source and receiving rows against the
corresponding reference-only frames after substituting the new ID,
including local organizer identities. The copy's active paths match
the original's revision pins, nodes, units, masses and read divisors.
The watch only filters the display.

The expanded tick checked 2,136 raw targets and every full-span pair.
Minimum gaps were 1.28188304e−9 for ц and 1.08684617e−9 for Ê.
Both runs used one CPU worker. Each acquired and released one Warm
reader lease. Reference digests, counts and write counters matched
with zero leases left.

**Version 1 still refused the extra ID** even though the roster was
back to 2,133 entries. No survivor file appeared. The full live audit,
watch and good save remained unchanged. No checkpoint format changed.
