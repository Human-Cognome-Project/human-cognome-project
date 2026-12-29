# A folded entry and an absent entry in the same catalogue

[Phase 4 assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8124259311)
from [#641 at 306c0f39](https://github.com/Human-Cognome-Project/human-cognome-project/commit/306c0f39ef8087a87a7ad94e7c844d8f84482a0a)
· [Runnable check](check-hot.sh) · [CPU trace](hot-roster-trace.txt)

**Ordinary composed V5 cannot round-trip the reduced roster.** Entry 1
was folded in the control, then removed while 2 stayed folded and 465
stayed expanded. Both files have the same manifest and the same four
disclosures. The 2,135 remaining active positions retain their bindings
and coordinates. The ordinary receiver correctly rejects the incomplete
file. Inferring absence from those rows would also accept a lost pose.

## First failing operations

1. The existing [comparison save](live_pin.inc) refused `checkpoint roster`
   before writing a file. The [diagnostic](live_pin.inc#L267) also tried
   the actual 2,132-entry live selection in reference order.
   [ActiveAssembly::select_composed](../../src/assembly/active_workbench.cpp#L116-L133)
   requires the original entry sequence. It refused `invalid or incomplete active input`.
2. To isolate the format, the diagnostic passed the full control
   disclosure projection and the reduced physical observation to
   [save_retained_restart](../../../tools/viewport/native/live_restart.cpp#L479-L525).
   The full projection passed its ordinary coverage check. The writer
   emitted the 2,135 active rows, exactly as it could for an incomplete
   capture. This file is a negative test only. The test decoded both
   files and compared manifests, disclosures, occurrence IDs, definition
   revisions, units and surviving positions.
3. The [binding checks](../../../tools/viewport/native/live_restart.cpp#L297-L311)
   passed. The [ordinary submission builder](../../../tools/viewport/native/live_restart.cpp#L655-L704)
   starts with all entries folded and overlays disclosures. Both its
   current and legacy organizer checks failed with
   `saved positions differ from the composed disclosure`. The receiver
   stopped before input. The two complete V5 files passed this same
   submission builder and reopened on the experimental CPU owner.

## Proposed checkpoint change for review

The [subsequent experiment](STUDY-CHECKPOINT.md) exercises a private
bitmap through `checkpoint`. This historical control uses `checkpoint-v5`.

Add an explicit, versioned **membership bitmap** to the study checkpoint,
indexed by the exact reference selection order. For this catalogue it
takes 267 bytes before framing. Bind its length and contents to the
existing position and disclosure integrity check. Keep the standard
shared manifest unchanged. Existing V5 retains its all-present meaning.

Build a Hot selection from the present entries before projecting
disclosures. Validate complete coverage for each present object,
including the existing organizer rules. Reject rows for absent entries,
a missing required pose, a missing or malformed bitmap, nonzero unused
bits and any reference mismatch. Both the live selection interface
and ordinary receiver need to distinguish that explicit subset from
a truncated input. This proposal has no implementation in V5 here.

## Independent Hot reconstruction

[The comparison witness](hot_roster.inc) is a separate test file.
It records the configured reference identity, saved tick and one
explicit absent, folded or parts record per reference entry. Parts
use declaration addresses. Each pose carries its occurrence, pinned
definition and revision, space node, unit bits and FP32 words. The
reader acquires the trusted reference first and checks every record
against it. Missing membership, missing pose, wrong reference and
checksum damage each refused before input. A checksum detects accidental
damage. It conveys no authority.

The fresh directory contained only that witness before starting the
receiver. The comparison rebuilt the current relationships and first
claims. It read no commands until the initial observation and audit
completed. A full path rewalk checked ordered contributions, contextual
and organizer roles and exact shares against the cached merge. The
driver compared these and the native ordered reads, references and
poses bytewise. Centres passed the FP32 bound against the candidate's
positions. All survivor poses held during removal and re-admission.

| Observation | Entries | Bodies | Shared | Local | Sources | Reads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Expanded control | 2,133 | 2,136 | 2,183 | 2 | 13,363 | 13,369 |
| Removed, reopened and ticked | 2,132 | 2,135 | 2,182 | 2 | 13,356 | 13,362 |
| Re-admitted and reopened | 2,133 | 2,136 | 2,183 | 2 | 13,363 | 13,369 |

All 2,278,045 pairs were clear on reduced restart. The first restored
tick verified 2,135 raw FP32 targets. The re-admitted root needed a
new fit. The complete returned study and original control each reopened
with zero blocked requests across 2,280,180 pairs. The original V5
remained byte-identical.

The witness exercises reconstruction at the observation boundary.
Like the prior comparison it starts a local clock and rebuilds claims.
It does not serialize hidden offsets, previous local motion, generator
state or claim ages. No claim of identical future motion, production
durability, GPU behavior or point import follows.

## Reproduce

Use the [#641 comparison build and fixture](LIVE-CATALOGUE.md#reproduce)
with these sources, a dedicated idle PostgreSQL 16 database with
`track_counts` on, Bash and jq. Export the private
`HCP_WARM_TEST_CONNINFO` and trusted `HCP_RETAINED_WARM_CONTEXT`.
Use an absolute build path and a new private output directory.

```bash
cmake --build "$CPU" -j2 --target snode_cost
engine/tests/snode_comparison/check-hot.sh "$CPU" "$private/hot"
```

The driver samples every Warm reference table in a read-only transaction
before and after. It checks ordered row digests, counts and PostgreSQL
insert, update and delete counters. All 26 reference tables matched.
There were zero publications. The separate lease counts were nine
inserts, the same number of releases and zero remaining. Keep raw
files, identifiers and database parameters private.
