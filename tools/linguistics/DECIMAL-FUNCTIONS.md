# Decimal uses across the selected languages

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/blob/3d6dd0118f03b7c01f8fed6e27c736f165ec59e9/docs/core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent)
· [Source decision](https://github.com/Human-Cognome-Project/human-cognome-project/issues/138#shared-numeral-functions-across-languages)
· [Observations, row changes and run evidence](decimal-trace.txt)

The isolated CPU study kept **2,907 occurrences** fixed across three
publications. The numbering systems added two fields. The common decimal
function added one. Every earlier source and receiving fraction survived
each addition. The comparison measures participation. It makes no claim
about equal numerical values, expected positions or settling.

## Source and identity

[CLDR 48.2](sources.lock.json) at `11299982335beb974c1c63c45265184e759c0f41`
supplied the 20 locales' defaults. [The extension](decimal_seed.py)
resolves LDML inheritance and aliases, excludes alternative attributes
and joins the system ID to its ordered digits in
`common/supplemental/numberingSystems.xml`. The generated `sources.json`
records the archive and XML hashes, locale, path, trace and ordered forms
for default and native observations separately. Nineteen locales inherited
`latn` from root. Persian supplied `arabext`. Arabic's native `arab` and
Urdu's native `arabext` stayed outside the default roster.

The original validator still checks the October manifest. The extension
reconstructs the reviewed function and hierarchy rows, checks the existing
role directory and compares the cloned records before writing. Each stage
uses a new Core and Linguistics database pair. New addresses append to
the provisional directory in `02.ZZ.ZZ`. All 2,710 prior functions retained
their IDs by presentation key and role, including English A at suffix
`00.CU`. Each committed stage passed fresh read-only connections, reciprocal
and ordered mass checks, then a repeat with zero writes. The original
hierarchy matched again at the end.

| Increment | Tokens | Ordered parents | Linguistics children | Core children | Each membership direction | Changed rows |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Arabic-locale U+0030 | 2 | 2 | 1 | 1 | 2 | 10 |
| Remaining 199 uses | 398 | 398 | 199 | 199 | 398 | 1,990 |
| Two systems | 2 | 0 | 0 | 0 | 200 | 402 |
| Shared function | 1 | 0 | 0 | 0 | 200 | 401 |

No previous rows were removed. For the first digit, presentation
`02.ZZ.ZZ.00.hw` has parent `02.ZZ.ZZ.00.hx` at ordinal zero. That role
has parent `00.00.00.00.1m` at ordinal zero. Each parent lists its child.
The presentation joins the role and language `02.10.00.00.00`. The role
later joins `latn` and the shared function. Each group lists the member.
Each stage's `changes.json` gives the exact added rows, while `added.json`
and `removed.json` describe cumulative differences from the October pair
for the Warm source fingerprints.

## Native results

The [ordinary publisher and replay](check-endpoints.sh) selected every
original presentation and every new use once. No separate endpoint roots
were requested. All three acquisitions had 5,848 paths, 3,817 geometry
records and 8,161 reverse construction pairs. The 200 digit presentations
carried a combined structural mass of 420 throughout.

| Memberships | Folded fields | Sources | Reads | Fields with three open | Sources | Reads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Distinct uses with ancestry | 5,895 | 19,920 | 19,920 | 5,905 | 27,225 | 27,240 |
| Add systems | 5,897 | 20,120 | 20,120 | 5,907 | 27,425 | 27,443 |
| Add decimal digit | 5,898 | 20,320 | 20,320 | 5,908 | 27,625 | 27,646 |

| Added field (prefix `02.ZZ.ZZ.00.`) | Sources | Weight | Folded reads | Reads with three open |
| --- | ---: | ---: | ---: | ---: |
| `oO` latn | 190 | 380 | 190 | 192 |
| `oP` arabext | 10 | 40 | 10 | 11 |
| `oQ` decimal digit | 200 | 420 | 200 | 203 |

| Use | Glyph / role suffix | Open source | Core input | Source and contextual fractions |
| --- | --- | --- | --- | --- |
| English 7 | jm / jn | 2764/0 | `00.00.00.00.1t` | 2/2 |
| French 7 | kk / kl | 2794/0 | `00.00.00.00.1t` | 2/2 |
| Persian ۷ | kQ / kR | 2784/0 | `00.00.00.01.Qh` | 4/4 |

For each listed membership the endpoint took the symbol's vote during
exposure. The symbol kept a contextual read. French A at entry 1175
kept its language and ancestry and had no system or decimal share.
[The comparison](compare-decimals.mjs) checks the entire folded change
from #654 and all six edits, including the language and ancestor paths,
then compares exact row multisets after each additional dimension.

Both ordinary and guarded binaries reported `composed_snode` on
`native_cpu` in all three studies. The prepared positive control exited
97. The [frame verifier](../viewport/tests/check-selected-symbols.mjs)
matched all live rows to the declaration, checked field centres, surviving
claims and poses across edits, and found a minimum surface gap of zero.
Each run saved tick 4 expanded. A fresh process using the same Warm
reference, V5 and template recovered the poses and fields, advanced,
refolded and advanced again. Each study checked 22 frames per binary,
unchanged Warm rows and four leases acquired and released. No leases
remained. GPU execution, packaging and retained publication remain separate.

## Replay

Base #654 is `8e20932e119e7face30f828bff4d76b7de548d4d`. Use the
[matched CPU fork](../../engine/tests/snode_comparison/OPERATOR.md#reproduce),
the [isolated seed](FUNCTION-SEED.md#reproduce) and the
[#654 hierarchy and control](SELECTED-SYMBOLS.md#replay). The two #545
data files come from `df06212ae381088764f08a618c57fe0e8f4c6892`.
Keep the same private socket-only PostgreSQL 16 cluster, absolute paths,
Node 24 with locked viewport dependencies, jq and pinned source cache.
Allow space for four fresh database pairs and the private frame logs.
Keep contexts, raw logs, saves and database names private.

The run reused the matching Release binary with SHA-256
`264c600a241e6c8b0f0027a763692aa2483a0a48f127ad1df69a5c27b7c12594`.
Build and replay from the repository root with the previous `out` and
`build` variables and a fresh `d`.

```bash
set -euo pipefail
umask 077
cmake -S engine -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++-15 -DENGINE_LLVM_CONFIG="$(command -v llvm-config-15)" \
  -DENGINE_TAICHI_CUDA=OFF -DHCP_WITH_WARM_INTEGRATION=ON -DHCP_WITH_VIEWPORT=ON
cmake --build "$build" -j4 --target viewport_live_study
t=tools/linguistics
work="$out/selected"
d="$out/decimal"
(cd "$work" && sha256sum -c <(tail -4 "$OLDPWD/$t/symbol-trace.txt"))
python3 "$t/decimal_seed.py" "$work/hierarchy" "$out/seed/manifest.json" \
  "$work/groups.json" "$work/ledger.json" sources/data/linguistics "$d"
for stage in uses systems shared; do
  bash "$t/check-endpoints.sh" "$build" "$d/$stage" "$d/$stage-run" digits
done
node "$t/compare-decimals.mjs" "$work/hierarchy" "$work/ancestry" "$d"
(cd "$d" && sha256sum {uses,systems,shared}-run/{after,state-3}.rows)
```
