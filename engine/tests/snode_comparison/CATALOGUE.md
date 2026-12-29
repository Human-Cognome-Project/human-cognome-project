# Full multilingual catalogue at the live comparison boundary

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8120769856)
from [#639 at d96457c8](https://github.com/Human-Cognome-Project/human-cognome-project/commit/d96457c803b9e0971ad96f250e4ebcf4b8470981)
· [Runnable check](check-catalogue.sh) · [Trace](catalogue-trace.txt)

**Historical result at #640.** See the [live retained entry](LIVE-CATALOGUE.md)
for the subsequent implementation. The checker now compares a successful
two-node merge with a full rewalk. The trace below records the earlier
single-level refusal.

**The first failure was acquisition.** The retained operator can
save, restore and refold the complete study. The detached comparison
[Shape](bindings.h) agrees with that operator on every field, source
and receiver in 12 frames. The live SNode comparison cannot yet
admit the publication. No candidate placement, tick or save occurred.

## Reproduce

Use a dedicated Warm store and the trusted manager context for the
[full v3 publication](../../docs/ACTIVE-WORKBENCH.md) with a Release
engine build configured for Warm integration and viewport. Install the
locked viewport dependencies and use Node 24, Clang 15 and PostgreSQL 16.
From the repository root run

```bash
cmake --build "$BUILD" -j2 --target viewport_live_study
engine/tests/snode_comparison/check-catalogue.sh "$BUILD" "$new_directory"
```

The driver requires `HCP_WARM_TEST_CONNINFO` and
`HCP_RETAINED_WARM_CONTEXT`. It disables Cold access. It keeps the
private captures and publication references in the new directory.
It runs the retained operator on direct CPU with two workers,
FP32 and a timestep of 0.000001. It reads the actual response
packets and checks the starting exposure, each edit and each tick.
A separate producer saves after tick three. A fresh receiver gets
only the V5 file and shared manifest. The checker compares the first
observation before input, then checks tick, refold and tick again.

### Source and publication

The original #521 publication was unavailable locally. I followed
the [fresh catalogue procedure](../../../docs/onboarding/OPERATOR.md#run-the-multilingual-population-on-cpu)
with new manager and revision IDs. Both October 13 seed exports
matched their Git LFS SHA-256 pins. I restored them in a separate
socket-only cluster and set both Cold databases read-only.

| Input | SHA-256 |
|---|---|
| Core | `f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121` |
| Linguistics | `9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296` |
| Ordered 2,133 letters | `d7899e5626611fb99729983d9bbd54a37164ab97be76aecf7ed50e96ed1e80bb` |

After v2 publication and migration 003, the [v3 probe](../composed_retained_catalogue_probe.cpp)
verified the 3,103 existing definition pins and bodies, 7,977 paths
and 2,133 folded roots. Both v2 publications remained. This run
used the two recorded space nodes with units 1 and 64. The Taichi
tree was `a94a9eb350c94dfa2eb586bee49c53e0ee886648`.

## Live failure and required change

Use the [#639 comparison build](QUIET-FIELDS.md#reproduce) with its
prepared dependency at `b689eb9f7526761b42d061f950d49244d478551f`.
In the private run directory, `context.json` is the v3 probe result
and `v2.jsonl` is the original v2 producer capture. The diagnostic
registers the trusted source tickets from those publications.
It takes no authority from the checkpoint.

```bash
umask 077
export HCP_SPAN=1 HCP_AUTO_WALKS=1 HCP_QUIET_ROSTER=observe
export HCP_COVER_PINS="$PWD/pins"
jq -r '[.instance,.composed_recipe.selection,.composed_recipe.revision]|join(" ")' context.json > "$HCP_COVER_PINS"
jq -r 'select(.command=="catalogue_available")|[.selection,.revision]|join(" ")' v2.jsonl >> "$HCP_COVER_PINS"
"$comparison/study.sh" "$CPU" resume "$new_directory/warm-only/expanded.v5" </dev/null
```

1. The [fixture authority](roster.inc#L32-L46) requires at least two
   tickets. The v3 ticket alone exited 1 with `public sources`.
   With its actual v2 source registered too, [acquisition](roster.inc#L92-L103)
   exited 1 with `outside shared source authority`. The comparison
   configures only Core (`00`). The [manager](../../../kernels/database/warm/shared_manager.cpp#L101-L115)
   checked the complete bundle, including Linguistics (`02`), and
   released the lease. Neither attempt reached reconstruction or a
   study prompt. Both left zero leases.
2. Independently, the diagnostic read the same v3 ticket through a
   manager configured for both public prefixes. The original
   [fragment merge](cover_fragments.inc#L60-L64) reported
   `single-level comparison` before projecting any entry.
   [Reconstruction and save](live_pin.inc#L169-L211) also assume unit
   scale and node zero. [Declarations](roster.inc#L5-L15) omit node
   identities. Preserving only the pin and path would lose the binding.
3. The longest entry had eight declarations, so the [path width](cover_study.inc#L148-L166)
   happened to fit. The [live layout](cover_native.inc#L4-L23) has
   five walk records, at most 128 lanes, 10-bit body addresses,
   11-bit row offsets and 32 field ranks with the high tag bit used
   for [last send](cover_frontier.inc#L112-L113). The folded set alone
   has 2,133 root pins and 2,176 shared fields. Moving local centres
   out of the shared bank cannot address this case by itself.

**For review.** Give the comparison a retained entry point using
the configured composed ticket and both public prefixes. Preserve
node, units and exposure through edits and the existing restart adapter.
Derive backing for the current occurrences, paths, shared keys,
sources and receivers before publishing a replacement. Keep prior
claims and the committed tree on refusal. Reuse the [large traversal's
separation](composition.inc#L60-L77) of parent centres from shared
fields. Its full exposure in common units cannot represent this
partial cover as written. Keep organizer responses and context even
when there is no self contribution. Replace [fixture observations](quiet_roster.inc#L101-L110)
with checks against the actual admitted identities. No change to
Warm, ordinary V5, shared APIs or production is required by this probe.

## Exposure evidence

The [detached reader](catalogue_check.cpp) uses the trusted
publication and the same exposure commands independently of the
observed rows. The declarations give an upper inventory of 3,039
definition keys, 906 child definitions with ordinal routes, 3,827
potential parent occurrences and 47 reachable membership keys.
These counts describe possible roles at declared paths. They do
not imply simultaneous exposure or include separate live bindings
below terminal paths.

| Exposure | Bodies | Definition | Shared ordinal | Local parent | Membership | Sources | Receivers | Packed rows needed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Folded | 2133 | 2133 | 0 | 0 | 43 | 6656 | 6656 | 19968 |
| One byte of í | 2135 | 2134 | 1 | 2 | 46 | 13292 | 13296 | 39882 |
| Both bytes | 2136 | 2135 | 2 | 2 | 46 | 13363 | 13369 | 40099 |
| Refolded | 2133 | 2133 | 0 | 0 | 43 | 6656 | 6656 | 19968 |

The last column applies [#639's row formula](cover_study.inc#L19-L31)
to the complete shape. It gives demand before allocation. The
[trace](catalogue-trace.txt) reports count / missing / unexpected /
duplicate for candidate fields, sources and reads against each native
observation. Across 12 frames all differences were zero for 26,162
field observations, 119,972 contributions and 120,004 responses.

- Comparisons key on role, object, use and organizer. Contributions
  additionally retain occurrence, ordinal and exact count. The reader
  joins packet slots back to field identities and compares recipient,
  preferred or contextual role, numerator and denominator. It retains
  singleton and zero-displacement rows.
- The first byte opened a shared ordinal field with mass 980. The
  second opened another with mass 70. Both include folded suppliers.
  The [operator check](../../../tools/viewport/tests/check-composed-retained-catalogue.mjs)
  tracked four French alphabet units from the root to character and
  byte (2 + 2), to the two bytes (2 + 2), then back to the root.
  Both local parent fields disappeared on refold. The folded ledger
  matched the initial one.
- The [centre audit](coherence.h#L16-L34) used the candidate's exact
  source lists with the operator's observed FP32 positions. All native
  masses matched. The largest absolute component error against a fresh
  double-precision mean was 1.72 × 10⁻⁷. Separate altered captures
  failed for a changed ordinal, a duplicate contribution,
  a changed receiving weight, a changed field role and a displaced centre.

### Historical count check

The [V5 reader](../../../tools/viewport/tests/check-composed-v5-replay.mjs)
verified all 2,136 FP32 positions, four disclosure paths, pins,
participation and the next tick. The file and manifest occupied
60,582 and 708 bytes. The [historical final assertion](../../scripts/check_composed_catalogue_restart.sh#L39-L48)
returned 1 on this receiver. It still expects 2,135 bodies, 3,010
fields and 8,840 participation rows. The [organizer change](https://github.com/Human-Cognome-Project/human-cognome-project/commit/c7247eb5)
and [cross-zoom change](https://github.com/Human-Cognome-Project/human-cognome-project/commit/1b1b519f)
postdate #522. The current owner retains the zero-residual letter
as a receiver and resolves shared fields across exposures.
The historical check remains unchanged.

Only the retained CPU operator executed motion. The detached check
cannot qualify SNode admission, full spans, first claims, live roster
changes, resource recovery, CUDA or candidate restart. Those await
the representation decision.
