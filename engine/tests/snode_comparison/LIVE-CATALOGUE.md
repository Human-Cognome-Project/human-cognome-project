# Full retained catalogue on the live CPU owner

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8121595833)
from [#640 at 1f376639](https://github.com/Human-Cognome-Project/human-cognome-project/commit/1f376639759baacde6deb79c5b0adfdf7824ad89)
· [Driver](check-retained.sh) · [Native trace](retained-trace.txt)

The live comparison opened all 2,133 folded entries before input.
A second process opened all 2,136 expanded bodies from the comparison's
ordinary V5 before input. Every pose word matched. Both runs used the
same [rebuilt multilingual publication and source pins](CATALOGUE.md#source-and-publication).

**The earlier operator's point save cannot be restored at full spans.**
All 2,280,180 pairs overlap at those coordinates. The first pair,
entries 1 and 2, has a surface gap of −15.9946099. Their radii are
8 each. The minimum over the whole save is −15.9999231. The owner
refused before the prompt and the original file compared byte for
byte. The positive restart below uses a new save after fitting the
same catalogue at full spans. Loading the old positions would require
a separate decision about point observations or explicit re-placement.

## Reproduce

Use a dedicated Warm database with the complete v3 publication.
Export the trusted probe JSON in `HCP_RETAINED_WARM_CONTEXT` and the
connection in `HCP_WARM_TEST_CONNINFO`. Only `instance` and
`composed_recipe` supply authority. Keep those values, manifests,
captures and saves in private storage.

Use [the operator build](CATALOGUE.md#reproduce) for `BUILD` and
a separate [comparison build](SHARED.md#reproduce) for `CPU`.
The latter uses prepared source `b689eb9f7526761b42d061f950d49244d478551f`
and this checkout's [CMake include](geometry-reference.cmake).
Both use Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Clang/LLVM 15 Release, Warm integration and viewport enabled. Use
Bash, jq, PostgreSQL 16, Node 24 and the locked viewport dependencies.
From this checkout with absolute paths and two fresh output directories
under `private`, run

```bash
set -euo pipefail
umask 077
comparison="$PWD/engine/tests/snode_comparison"
cmake --build "$BUILD" -j2 --target viewport_live_study
cmake --build "$CPU" -j2 --target snode_cost
"$comparison/check-catalogue.sh" "$BUILD" "$private/reference"
"$comparison/check-retained.sh" "$CPU" "$private/reference" "$private/live"
```

This run reused #640's private operator captures with the checker rebuilt
from this change. The first driver generates those captures and builds
that checker for a new run. Neither driver needs Cold access.

For interactive use, source `"$CPU/engine-env.sh"` and run
`"$CPU/snode_cost" 1 exchange retained` in a fresh private directory.
Append the V5 path to resume with its manifest present. At `ready`,
use `observe`, `select ENTRY [PATH ...]`, `drop ENTRY`, `add ENTRY`,
`tick`, `checkpoint-v5 NEW_FILE`, `audit NEW_PREFIX` or `quit`. A dot
denotes the root, slash separates ordinals and no paths refolds.
An add re-admits a dropped entry from the ticket. A V5 save requires
the complete ticket roster. The reader cannot publish a different
roster or authorize another source. See the [changed roster experiment](HOT-ROSTER.md)
for the ordinary receiver check and separate Hot reconstruction.
The current `checkpoint` command uses the [private study format](STUDY-CHECKPOINT.md)
and supports a reduced roster.

## Observations

| Exposure | Bodies | Shared | Local | Sources | Receipts | Tree and active rows, bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Folded | 2,133 | 2,176 | 0 | 6,656 | 6,656 | 2,608,452 |
| First byte | 2,135 | 2,181 | 2 | 13,292 | 13,296 | 2,767,876 |
| Both bytes and restart | 2,136 | 2,183 | 2 | 13,363 | 13,369 | 2,769,636 |
| Refolded | 2,133 | 2,176 | 0 | 6,656 | 6,656 | 2,608,452 |

The byte column counts the SNode root cell and one active native
array. It excludes host storage, temporary proposals, allocator
rounding and runtime overhead. The run measures correctness only.

- The [checker](catalogue_check.cpp) verifies the folded two-node
  merge against a full rewalk. It checks all 12 operator frames and
  exports the operator's relationships in identity order. The driver
  compares native readbacks bytewise by key, path, ordinal, integer
  share, self/context role, response weight and receiving mass.
  Singleton, zero-effect and repeated contributions remain present.
- Native centres passed the [independent FP32 bound](coherence.h)
  using the candidate's own positions. Maximum observed component
  error was 0.0000971357028. The owner also recomputed the unrounded
  target for every moving or stationary receiver before each tick
  committed. All pair gaps were nonnegative. Touching occurred on
  both disclosures.
- The expanded tick-one save reopened at local tick zero. Its minimum
  surface gap was 1.47696966e−9 with zero blocked requests on restore.
  The next tick on one and two workers gave identical pose words.
  Refold, reopen, refold, tick, removal and re-admission succeeded.
  An incomplete disclosure preserved the clock, claims, poses and
  relationships. A missing roster entry prevented checkpoint creation.
  Wrong owner and revision each refused before input. No lease remained.

## Implementation boundary

[The retained entry](retained.inc) uses one CPU Runtime, the cover
arena and the existing [first-claim solver](span_native.inc). The
[guarded manager](live_pin.inc) accepts one configured composed ticket
under public Core and Linguistics only. A declaration address retains
its path, pin index, space node and units across edits. The two nodes
use units 1 and 64. Centred sphere radii follow the
[admission rule](../../src/assembly/structural_admission_plan.cpp#L635).
New roots start at reproducible FP32 seeds in their node's units.
Openings use their parent or a saved offset. A blocked new admission
can search on a staged signed axis. A restore has no such fallback.

The potential shared keys come from declared definitions, parent
values and membership closure. Each local centre stays with its
organizer. [Fragments](cover_fragments.inc) supply folded shares
wherever a key opens. Only current relationships populate the native
array. Half-open ranges replace the fixture's last-send bit and allow
full signed 32-bit indices. Exact integer totals must be representable
in FP32. A proposal stages its own array and uses scratch claims until
validation. Each tick walks all active paths and fields. This CPU
comparison does not qualify selective dispatch, arbitrary geometry,
GPU execution or production performance. The original fixture entry,
shared APIs, Warm and V5 format are unchanged.
