# Watch two contributors in the full multilingual study

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8126536876)
from [#643 at b76c2279](https://github.com/Human-Cognome-Project/human-cognome-project/commit/b76c2279344d91c89d7f884e5d38c6da1c04f6fc)
· [Operator](inspect-study.sh) · [Checked observations](inspection-trace.txt)

## Try it

Use the [full catalogue and CPU build](LIVE-CATALOGUE.md#reproduce).
Export the trusted `HCP_RETAINED_WARM_CONTEXT` and
`HCP_WARM_TEST_CONNINFO` for that dedicated Warm fixture. Use absolute
paths for `CPU` and `private`. From this checkout, start a new folded
study in a private directory.

```bash
umask 077
comparison="$PWD/engine/tests/snode_comparison"
cmake --build "$CPU" -j2 --target snode_cost
mkdir "$private/demo" && cd "$private/demo"
"$comparison/inspect-study.sh" "$CPU"
```

Enter `pair` at `ready`. Try `pair 2` for the next suggestion. Each
suggestion pairs consecutive distinct expandable contributors in a
shared field of the current frame. An out-of-range index reports how
many suggestions are available. The order can change with edits.

Paste the printed `watch` line, then the two `select` lines, one command
per prompt. This example reverses the two printed selections to open
survivor B first. The IDs below come from this publication.

```text
watch membership/02.00.00.00.00 1 2
select 2 . 0
select 1 . 0
tick
drop 1
tick
checkpoint ab.study
quit
```

Reopen in another process in the same directory. Set the watch to
the three arguments from the original suggestion. The report appears
before the first prompt. The saved poses and exposure carry over and
the local tick starts at zero.

```bash
HCP_RETAINED_WATCH='membership/02.00.00.00.00 1 2' \
  "$comparison/inspect-study.sh" "$CPU" ab.study
```

```text
add 1
select 1 . 0
tick
quit
```

`add` re-admits the same reference entry folded. Use `observe` to
repeat the current report, `audit PREFIX` for a fresh full snapshot
or `watch off` to return to totals. The watch is a display filter.
It never changes which fields run and is separate from the
[study checkpoint](STUDY-CHECKPOINT.md).

## Read the result

The header counts every source row and the total weight in the watched
field. The centre belongs to the committed frame. `share` identifies
a sender and its ordinal. A `source` read comes back to a contributor.
A `context` read lets another path respond without sending a second
share. `xyz` is the accepted position. On a tick, `requested` is the
completed FP32 request on the one-bit publication grid. `hits` counts
obstructions in placement. Requests use the previous frame and all
applicable relationships, including local fields and parent carry.
An edit or restart has no tick request to show.

With both entries expanded, A and B read the field as context.
Paths `1/0` and `2/0` each sent weight 2 and read as sources.
Dropping A removed its two reads and its child's share. All surviving
claims and poses stayed fixed during the edit. The next tick moved B.
The table rounds the [observations](inspection-trace.txt) to three decimals.

| Event | Sources / mass | Field centre | B root accepted |
|---|---:|---|---|
| First tick | 128 / 408 | −1.202, −0.808, 2.276 | 3.293, 1.961, 12.260 |
| Drop A | 127 / 406 | −1.096, −0.792, 2.172 | 3.293, 1.961, 12.260 |
| Next tick and reopen | 127 / 406 | −1.463, −1.024, 2.063 | 8.689, −2.356, 10.073 |
| Add A folded | 128 / 408 | −1.456, −4.094, 2.053 | 8.689, −2.356, 10.073 |
| Expand A | 128 / 408 | −1.456, −4.054, 2.053 | 8.689, −2.356, 10.073 |
| Tick again | 128 / 408 | −1.567, 0.474, 2.098 | 9.736, −5.517, 9.325 |

B requested (4.781, 0.426, 11.616) on the first tick and encountered
one obstruction. Its next request after removal was clear and accepted
unchanged. A returned as a single weight-2 source at `1`. Expanding it
moved that share back to `1/0` and restored the root's context read.

For another example, `pair 2000` found ц and ч in
`membership/02.02.00.00.01`. Each folded representative sent weight 4.
Opening ц split that weight between `937/0/0` and `937/0/1`.
Removing ц took the field from 77 sources and mass 336 to 75 and 332.
Both weight-2 shares of ч remained. On the next tick its root encountered
24 obstructions. The full-span placement kept it close to its previous
position. The fresh receiver found zero overlaps in 2,278,045 pairs.

## Check the display against the full audit

Run sequentially on the idle fixture with PostgreSQL 16 statistics on,
Bash and GNU awk. The optional last argument selects a suggestion.
The recorded runs used one CPU worker and the [same Release build
and source pins](LIVE-CATALOGUE.md#reproduce) with this comparison
compiled into `snode_cost`.

```bash
"$comparison/check-inspect.sh" "$CPU" "$private/ab"
"$comparison/check-inspect.sh" "$CPU" "$private/deep" 2000
```

The [driver](check-inspect.sh) starts both runs with 2,133 folded
entries, 2,176 shared fields and 6,656 source rows. It checks that
discovery and inspection preserve the complete frame. Each receiver
gets only the saved study and standard manifest in a fresh directory.
The first observation matches the saved pose words, ordered bindings
and relationship inventory. Re-admission and expansion each recover
the corresponding pre-removal inventory.

The [report check](check-inspect.awk) compares ten frames per pair.
It reads the full `.rows`, `.ordered` and `.poses` files and independently
decodes FP32 words in `.detail`. Each C row records a field's mass and
centre. Each T row records a path's hit count and raw request on a tick.
The checker applies the one-bit rule to the raw words for comparison.
The native checks still rewalk the declarations, verify every centre
and raw target, and check first claims and full-span clearance.
No motion is prescribed. The [Warm checks](roster-check.sh) found
unchanged reference digests, counts and write counters. Each run
acquired and released two leases with none remaining.
