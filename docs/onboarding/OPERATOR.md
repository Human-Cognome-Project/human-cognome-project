# Examine a study

**Which engine runs?** On main the ordinary CLI submits a prepared study. On [#656](https://github.com/Human-Cognome-Project/human-cognome-project/pull/656) the [ordinary selector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/viewport/native/letter_capture.cpp#L180-L189) uses `composed_snode` for [eligible Warm v3 studies](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/assembly/composed_snode.cpp#L160-L177), including the [folded catalogue](../snode-realignment-plan.md#folded-and-same-level-constituents). Verify the owner and `observation.execution.backend` on creation, after a completed tick and after restore.

**Replaying the multilingual study.** Start with [#654’s replay instructions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/SELECTED-SYMBOLS.md#replay) and [study requests](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/symbol-studies.json). The isolated producer mounts only selected roots. The three independent endpoint roots in the [#653 control](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/linguistics/endpoint-study.json) are optional in the new study. See the [catalogue review](../language-component-unicode-plan.md#selected-catalogue-review).

**Replaying the decimal study.** For the [#655 digit study](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/DECIMAL-FUNCTIONS.md#replay), use the hierarchy copy and the same 2,907 roots throughout. The [CPU replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/check-endpoints.sh#L68-L98) opens three digits, saves at tick 4 and restores against the same Warm revision. Keep the V5 file and its matching template together. See the [review](../language-component-unicode-plan.md#decimal-study-review).

**Replaying the same save across devices.** Follow the [build and replay instructions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/tests/snode_comparison/COMPOSED-CUDA.md#reproduce) on [#656](https://github.com/Human-Cognome-Project/human-cognome-project/pull/656). Use `--retained --direct` on CPU and `--retained --cuda` on CUDA. Keep the matching Warm revision available. Verify the [bound device and actual backend](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/viewport/native/composed_study.cpp#L163-L191). With the device hidden, a CUDA request must fail without writing a save. See the [local result](RELEASE.md#device-detection-and-study-execution).

| I want to | Route |
|---|---|
| See an actual study without building the engine | Open the [bundled viewer](../../tools/viewport/index.html) in a WebGL2 browser. Choose **Open snapshot** and load the [tick-zero](../../tools/viewport/examples/letter-study-tick0.json) or [tick-eight](../../tools/viewport/examples/letter-study.json) capture. Each contains 16 occurrences. |
| Follow the data that produced a native observation | Use the [recipe-to-report trace](INTEGRATED-PATH.md) and the [retained CPU capture instructions](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md). That preset requires read-only source connections and a fresh, dedicated warm database. |
| Drive the editable study | Use the [native CLI guide](../../engine/docs/LIVE-EDITABLE-STUDY.md) and the [example commands](../../tools/viewport/examples/live-study.commands). |
| Change the live `í` study's level of detail | Select `--unicode-i` in the native CLI and use the commands below. |
| Open the retained qualification study | Select `--retained` and open the exact recipe offered by the publishing owner. |
| Run the retained multilingual population | Follow the [CPU operator handoff](#run-the-multilingual-population-on-cpu) for the full catalogue and its saved studies. |
| Inspect a shared field during live edits in the experimental SNode study | Use the [#644 CPU comparison and its build instructions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/a01d38d881cdde68cd0e65beec9fd8fe0dadc566/engine/tests/snode_comparison/INSPECT.md#try-it) with the dedicated Warm reference and a private working directory. Enter `pair` at the prompt to find two contributors. The same guide covers restart. |
| Add and remove several live copies | Follow the [#649 CPU instructions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/9de34fb335c433f6614a6c81dd701c6cc756322a/engine/tests/snode_comparison/SELECTION.md#try-it) with a dedicated Warm reference and private output. Set `HCP_RETAINED_RESERVE=prompt` and enter one source ID per requested copy before the first tick. This sizes spare paths for that session. Choose live sources at the prompt with `duplicate SOURCE HOT`. Existing reference 0 is valid. Use fresh positive IDs. Drop an original and a middle copy and check the other claims. To save in version 1, keep or re-add a reference entry and remove extra copies first. |

From the repository root after building the native viewport target, run:

```sh
source engine/build/engine-env.sh
engine/build/viewport/viewport_live_study --threads 2 --direct --commands tools/viewport/examples/live-study.commands
```

The fixture adds entry 20, ticks, removes it and ticks again in the same session. The completed records show the surviving occurrences. [Native claim counts](../../engine/docs/EXCHANGE-CLAIM-OBSERVATION.md) show occupied records before, during and after an edit.

## Change the live `í` study's level of detail

```sh
source engine/build/engine-env.sh
engine/build/viewport/viewport_live_study --threads 2 --direct --unicode-i --response-work-limit 1000000
```

Enter `observe`, `lod parts`, `tick 3`, `observe`, `lod aggregate`, `tick 2`, `observe` and `quit`, one command per line. Choose your own tick counts to advance the same running study. The completed JSON records show `í` at mass 4 and the ordered bytes `C3` and `AD` at mass 2 each. `add 20` and `remove 2` report `unsupported` for the fixed cohort. The session accepts further commands after each refusal and exits with status 1 if a command was refused. [Live exchange evidence](../../engine/docs/LIVE-UNICODE-EXCHANGE.md)

Pass `--commands tools/viewport/examples/live-unicode.commands` to replay the [example](../../tools/viewport/examples/live-unicode.commands).

To see what an exchange can change between ticks, compress and re-expand immediately after `tick 2`. Compare the completed tick, body positions and focal field across the three records. [Worked round trip and replay](../../engine/docs/LIVE-UNICODE-EXCHANGE.md#observe-a-round-trip-without-advancing-the-tick)

## Open the retained qualification study

Build with warm integration enabled. Set `HCP_CORE_TEST_CONNINFO` and
`HCP_LING_TEST_CONNINFO` to read-only retained sources. Set
`HCP_WARM_TEST_CONNINFO` to a fresh, dedicated warm fixture database with
schema v2. [Retained fixture setup](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md)

```sh
source engine/build/engine-env.sh
engine/build/viewport/viewport_live_study --retained --threads 2 --direct
```

The publishing owner prepares the retained English pair and prints a
`recipe_available` record. Enter `open SELECTION REVISION` with both values
from that record. After `create`, enter `observe`, `tick 1`, and `quit`. The
completed records identify the same study and the selected recipe. A wrong
pin is refused before acquisition. The `recipe_release` record confirms that
the owner released the lease after the command loop finished.

The first SIGINT or SIGTERM wakes an idle command wait or stops a batch at a
completed tick. A disconnected output reader also stops a batch between ticks.
If the output pipe is full during shutdown, the owner closes the session and
releases the lease even when the final record cannot be delivered. A malformed
command produces `invalid_input` and the next command can use the same study.

`tick N` advances the field by up to `N` ticks. Its `ticks` count reports how
many committed in that command, and `completed_tick` gives the study total.
Use `tick N GEOMETRY_WORK` to request a per-tick geometry-work budget within
the study's prepared limits. A capacity refusal reports the native budget,
required amount and capacity. Earlier ticks in the batch remain committed.
The same study can accept a removal and resume ticking from that state.

Use `list` to read the catalogue’s `definition` and `revision` together.
Enter `add 27 DEFINITION REVISION` with that exact pair, then `tick 1`,
`remove 27` and `tick 1`. The definition stays in the catalogue after
removal. An unlisted pin produces `invalid_input` and leaves the study usable.

### Control the timestep and the clock

`dt` is the amount of simulated time advanced by one native tick. The clock period is the target wall-clock time between tick starts. At `dt 0.1` and a period of 250 ms, ten successful ticks advance one simulation-time unit and take about 2.5 seconds at the target rate. A slow tick can reduce the achieved rate. The browser can sample completed positions on its own schedule.

| Driver action | Live CLI |
|---|---|
| Choose the initial physical step | `--dt 0.1`. A fresh study defaults to `1`. |
| Query or change the step on an open study | `dt` reports it. `dt 0.05` applies to subsequent ticks. Both commands leave the completed tick count unchanged. |
| Run continuously | `run 250` requests one tick every 250 ms (4 Hz). `run` resumes at the configured period. |
| Pause and inspect | `pause` acknowledges the last completed tick. `observe` reads that state. |
| Single-step or advance a block while paused | `tick 1` advances one step. `tick 10` advances up to ten and emits one result. |
| Choose startup pacing | An interactive terminal starts paced at 250 ms after study creation. `--paused` starts in step mode. Pipes and command files start paused by default. `--pace-ms 250` selects paced mode for either driver. |

**Human example.** With the retained sources and warm database configured as above, start with two existing A definitions available and open the English A pin printed in `catalogue_available`.

```sh
engine/build/viewport/viewport_live_study --retained --paused --dt 0.1 \
  --letter 02.00.00.00.03 --letter 02.01.00.00.03 --focus-byte 00.00.00.00.23
```

Enter `open DEFINITION REVISION` using the values from the first catalogue row. After `create`, enter `add 2` for French A, then `run 250`. Enter `pause` when you see motion you want to examine. Enter `dt 0.05` and `tick 1` to advance one finer step. Enter `run` to continue, or `save study.json` and `quit` to close the session.

**Agent protocol.** Keep stdin open. Send one newline-terminated command and continuously drain the newline-delimited JSON on stdout. While running, automatic ticks can arrive before a command acknowledgement. Match the `command` field and use `automatic: false` to identify a requested tick. Wait for the `pause` acknowledgement before stepping. Check `status` and the count of committed `ticks` on a batch. A refused automatic tick pauses the clock. Read `completed_tick`, `dt`, `pace_ms` and `running` on state-bearing events. The embedded snapshot records the configured `source.parameters.dt` and the most recently committed `source.last_tick_dt`, which is null before the first receiver tick. Each successful batch advances `ticks × dt` units of simulation time.

A position save records the active timestep. Startup `--load FILE` uses that step unless you explicitly pass `--dt X`. Live `load FILE` restores the saved step when the replacement succeeds. Files from the original position-only format use their historical step of `1`. The local clock period and run/pause mode belong to the driver. Use `--paused` or pause before a live load when you want time to examine receiver tick zero.

A retained population opened with `--exposure aggregate` or `--exposure parts`
publishes each particle's weighted average of its acquired field targets once
per tick. The receiving weight is its represented mass in that field.
Coincident targets and distinct fields at the same centre keep their weights.
Particle positions, field centres and the weighted target calculation use
native binary32. Addresses and membership weights keep their exact integer
representation. Publication rounds the completed target to the nearest
binary32 value with its lowest significand bit zero. Ties choose an even
retained significand. Field centres use the full binary32 significand.
A positive `dt` sets the model interval. Derive motion from successive
completed positions in the same frame and their elapsed model time.
Ordinary captures carry position and exact structural mass. The viewer
sets the marker size for these points.
A direct-target restart whose saved coordinates require FP64 keeps FP64
backing so the receiver reproduces the saved positions exactly.
Population events identify the setting in `motion`. Exported observations
record it in `source.motion`.

### Open one letter from a retained catalogue

On a fresh dedicated fixture, supply the retained addresses the publishing
owner should offer. The English A and í witness uses these addresses.

```sh
engine/build/viewport/viewport_live_study --retained \
  --letter 02.00.00.00.03 --letter 02.00.00.00.1W --response-work-limit 1000000
```

Use the definition and revision from the first row of `catalogue_available`
in `open DEFINITION REVISION`. Only that root starts live, in aggregate
exposure. Use the second row's pin in `add 2 DEFINITION REVISION` to queue it
at the origin. Then run `tick 1`, `lod parts`,
`lod aggregate`, `remove 2`, and `tick 1`. `list` still includes the
removed definition. The catalogue and study pins are released when their
owner is finished with them.

With `--letter`, `add ENTRY` uses the native owner's declared or remembered
template for that entry. Retrying a live entry is a no-op. Use `add ENTRY
TEMPLATE_ENTRY` or `add ENTRY DEFINITION REVISION` for a new, undeclared
entry, even in a single-letter catalogue. A selector that conflicts with a
declared or remembered template is refused.

English A and B share nibble `4` through their bytes `41` and `42`. Use
`--letter 02.00.00.00.04` as the second address to replay the pair. In parts
exposure, the response trace shows both exact contributions to the same
nibble field. Each contributes through its own byte path. Run `tick 1` in
parts exposure to observe the shared field before rolling up.

### Open a retained English/French study

English A and French A share byte `41`. They belong to separate language and
alphabet groups. Select the shared byte explicitly when offering the two roots.

```sh
engine/build/viewport/viewport_live_study --retained \
  --letter 02.00.00.00.03 --letter 02.01.00.00.03 \
  --focus-byte 00.00.00.00.23 --response-work-limit 1000000
```

Open either root by its exact pin and `add` the other using its entry, definition
and revision. Tick, expand with `lod parts`, roll up with `lod aggregate` and
remove either entry. The `focus` and `live_fields` records identify the shared
byte and let you match response packet comparisons to each language’s fields.

The explicit byte focus currently requires every declared letter to consist of
that byte and have a complete membership path. The
[recipe-selected live work](https://github.com/Human-Cognome-Project/human-cognome-project/issues/432)
tracks wider catalogue qualification.

### Run the multilingual population on CPU

The full FP32 catalogue and V5 restart runs used these exact public Warm
publications. Both are structural recipe v2. The catalogue declares 2,133
letter roots and the selected recipe has 3,103 definition pins. The saved
study also carries a French `í` clone at entry `9007199254740993` from declaration
`465`. [FP32 run](https://github.com/Human-Cognome-Project/human-cognome-project/pull/509) · [V5 review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/512#issuecomment-7288576952)

| Publication | Selection | Revision |
|---|---|---|
| Catalogue | `bc4f805b-4848-4820-8d39-de52574dc1aa` | `cffd23cd-fa40-46a2-8ad5-c8316a05b49d` |
| Selected study recipe | `b79cb1c0-2d39-4887-88e3-2bc218fe8070` | `02803a39-b06b-465f-8bde-3874784a2626` |

For a fresh open, build with Warm integration and configure read-only Core and
Linguistics connections for the reviewed 2026-10-13 retained snapshots. Point
`HCP_WARM_TEST_CONNINFO` to a fresh, dedicated Warm database initialized
with schema v2. Run the commands from the repository root in Bash with `jq`
and `uuidgen` available. This example allocates the publishing manager's UUID
once for the new store and keeps it in the local run directory for the receiver.
Keep that directory outside version control. The query enumerates the snapshot's
direct alphabet members in address order. The recorded `letters.txt` has 2,133
lines and SHA-256 `d7899e5626611fb99729983d9bbd54a37164ab97be76aecf7ed50e96ed1e80bb`.
[Warm setup](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md#explicit-producer-preset)

```bash
mkdir multilingual-run
(
  umask 077
  uuidgen > multilingual-run/manager-instance
)
HCP_RETAINED_WARM_CONTEXT=$(jq -cn --arg instance "$(cat multilingual-run/manager-instance)" '{instance:$instance}')
export HCP_RETAINED_WARM_CONTEXT

psql -XAtq -v ON_ERROR_STOP=1 --dbname="$HCP_LING_TEST_CONNINFO" > multilingual-run/letters.txt <<'SQL'
SELECT array_to_string(m.token_id, '.') COLLATE "C" AS address
FROM public.member_of AS m
WHERE cardinality(m.group_token_id) = 5
  AND m.group_token_id[1] = '02'
  AND m.group_token_id[4] = '00'
  AND m.group_token_id[5] = '01'
  AND cardinality(m.token_id) = 5
  AND m.token_id[1:4] = m.group_token_id[1:4]
ORDER BY address;
SQL
letter_args=()
while IFS= read -r address; do letter_args+=(--letter "$address"); done < multilingual-run/letters.txt
printf '%s\n' open 'tick 1' observe 'save multilingual-run/study.v5' quit > multilingual-run/producer.commands
source engine/build/engine-env.sh
engine/build/viewport/viewport_live_study --retained --paused --threads 2 --direct \
  --dt 0.000001 --exposure aggregate --insertion-slots 2 "${letter_args[@]}" \
  --commands multilingual-run/producer.commands > multilingual-run/producer.jsonl
```

Read the successful `tick` record for `completed_tick: 1` and
`observation.numerics.profile: retained_f32`. Inspect the folded English A
branch at entry `1` in the completed observation.

```bash
jq -c 'select(.command == "observe" and .status == "ok") | .observation.particles[]
  | select(.exposure == "aggregate" and (.aggregate | endswith("/1")))
  | {id, definition, exact_mass, position}' multilingual-run/producer.jsonl
```

For a new receiver shell, set `HCP_WARM_TEST_CONNINFO` to the same Warm store.
Keep `study.v5` and its `hcp-template-DIGEST.json` together. Load the retained
manager UUID and the two exact pins from this run's manifest. The historical
pins in the table apply to the historical save and its original manager.
[Exact Warm recovery](#reuse-an-exact-warm-checkpoint-recipe)

```bash
HCP_RETAINED_WARM_CONTEXT=$(jq -cse --arg instance "$(cat multilingual-run/manager-instance)" '
  if length == 1 then .[0] | {instance:$instance,catalogue,recipe}
  else error("expected one template manifest for this run") end
' multilingual-run/hcp-template-*.json)
export HCP_RETAINED_WARM_CONTEXT
source engine/build/engine-env.sh
printf '%s\n' observe 'tick 1' quit > multilingual-run/receiver.commands
env -u HCP_CORE_TEST_CONNINFO -u HCP_LING_TEST_CONNINFO \
  engine/build/viewport/viewport_live_study --retained --paused --threads 2 --direct \
  --load multilingual-run/study.v5 --commands multilingual-run/receiver.commands \
  > multilingual-run/receiver.jsonl
```

The receiver's `create` reports `saved_tick` and `completed_tick: 0`. Its
first `tick 1` advances from the restored positions. Use
`load multilingual-run/study.v5` inside an open study with the same pins to
restore in that session.

The multilingual runs exercised uniform `lod aggregate` and `lod parts`, live
insertion, ordinary FP32 ticks at both exposures, and V5 position recovery
through startup and in-session load. The saved clone brought the counts to
2,134 aggregate bodies and 4,152 parts bodies. The small non-text recipe v3
control exercised per-entry `expand` and `refold`, mixed exposures and
explicit space. #519 demonstrated composed V5 restart on that control, with
seven positioned bodies, three additional zero-residual parents, 16 fields
and 28 exact participation rows in the expanded state. The catalogue still
needs a full v3 Warm publication carrying its pinned construction, occurrence
paths and declared space before those composed operations can be exercised on
it. [Multilingual evidence](https://github.com/Human-Cognome-Project/human-cognome-project/pull/504#issuecomment-7264842037) · [Composed restart evidence](https://github.com/Human-Cognome-Project/human-cognome-project/pull/519#issuecomment-7311220779) · [Remaining catalogue connection](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#current-assignment)

#### Edit a running study as Analyst

The driver is the agent acting as Analyst. Patrick gives it an experiment in
ordinary language. The Analyst uses the catalogue offer to identify pinned
root templates and `observe` to identify live root entries. A request for
English letters, punctuation, or several copies of each describes which
occurrences to edit. Give each added copy its own unused entry. The copy
participates in the fields defined by its existing relationships.

In the **full multilingual population**, `insert ENTRY TEMPLATE [X Y Z]`
queues one new occurrence from a declared template using prepared native
backing. `--insertion-slots N` requests extra initial backing. The prepared
study reports its potential address span and working capacities separately.
The default point is the origin. Wait for `queued: true`, run `tick 1`, and
check `insertions[].status` and the new entry in the completed result before
issuing the next insert. Presence edits while an insert is pending return
`unsupported`. Use `insert` for this path. The full catalogue insertion
tests used French `í` template `465`.
The new occurrence's aggregate body or two parts were committed on tick N and
first used the updated fields on N+1. [Aggregate replay](https://github.com/Human-Cognome-Project/human-cognome-project/pull/498#issuecomment-7258138192) · [Parts replay](https://github.com/Human-Cognome-Project/human-cognome-project/pull/503#issuecomment-7262939453)

A local replay of the historical aggregate save inserted another copy from
template `465` at entry `10000`. Both added copies kept their distinct IDs
through the next ordinary tick. [Local replay](https://github.com/Human-Cognome-Project/human-cognome-project/pull/520)

Use `remove ENTRY` with a live root ID at either uniform exposure. The edit
completes at the current tick boundary and withdraws all exposed bodies of
that root. The result shows the surviving claims and positions,
`participation` rows with exact counts, and updated `live_fields` masses.
Run `tick 1` to advance the survivors with those fields. A missing or
already removed ID returns `invalid_input` with the study intact. The last
live root must remain. The catalogue continues to offer the declared
template after an occurrence is removed.

In the **smaller editable CPU study**, `add ENTRY TEMPLATE` introduces a
distinct copy and `remove ENTRY` withdraws that live occurrence by its own
entry, keeping the template available. The English-pair control added and
removed entry `20` and continued ticking with the original entries. A
separate retained control used `add ENTRY DEFINITION REVISION` with an exact
pin, then removed that copy at parts exposure while the other native claims
survived. [Editable fixture](../../engine/docs/LIVE-EDITABLE-STUDY.md#run-one-study-and-edit-it) · [Retained parts control](../../engine/scripts/check_retained_live_study.sh)

For a selection of available templates, the Analyst can sequence one
insertion and successful tick at a time while capacity remains. On both
editable paths it can sequence single-entry removals by the requested live
IDs. The startup query qualifies the alphabet selection at open. Live
addition of a full language selection, punctuation, and repeated copies across
such a selection still need an operator replay. Punctuation entries require
a catalogue that offers those templates.
[Release scope and review](https://github.com/Human-Cognome-Project/human-cognome-project/pull/520#issuecomment-7312533240)

### Save and reload a retained CPU study

Enter `save FILE` after a completed command. A retained population save uses
packed V5 at either exposure. The instance file records the study, saved tick,
timestep, frame, exposure, initial insertion hint, and live clone-to-template
pairs. The receiver budgets for the saved clones when it prepares the study.
XYZ is stored as little-endian IEEE 754 binary32 or binary64 at the active
width, in increasing unsigned-entry and then lexicographic part-path order.
Each clone pair contains two unsigned 64-bit entries. The pinned recipe
supplies the underlying definitions and their ordered construction.
The instance records its defined space with node parents, scale roles and
units. Uniform catalogue saves use a compact exposure marker when it
matches all completed rows. An explicit selection stores each positioned
entry, path and space node. For the ordinary population this preserves
removed declared roots across restart, with one complete exposure for every
surviving root. Removed clones are absent from the live clone pairs.
Composed saves also record the declared paths
selected as parts, including zero-residual parents. The pinned recipe and
this selection reconstruct the same exposed branches on reload.

The first save in a directory publishes two shared files named
`hcp-template-DIGEST.json` and `hcp-template-DIGEST.recovery`. The digest
identifies the versioned template manifest, which records the exact public
catalogue and recipe pins, rollup basis, and digests of the normalized
structure, ordered selectors and revision pins. Later saves of either
exposure reuse the same files when they refer to the same template. For a
fresh transfer, copy the instance files and both shared files into the same
directory. A configured warm receiver needs the instance and manifest files.
It obtains the selectors and revisions from the authorized publications.

V5 verifies the bounded header and the ordered clone and XYZ payload against
SHA-256 digests before preparing the restore. The header is at most 4 KiB.
Clone and XYZ data use blocks of at most 4,096 rows. Recovery selectors and
revision pins use bounded JSON fragments of at most 256 entries. Selectors
name public objects in declared order. Shared files are committed before the
instance file is atomically replaced. A refusal before replacement preserves
the previous instance. If the directory sync fails after replacement, the
operator returns `durability_unconfirmed` with `checkpoint_visible: true`.

The loader accepts V1–V4 JSON checkpoints within their 8 MiB limit. Focused
saves use inline V2 and share that byte ceiling.

V4 checks a SHA-256 fingerprint of the normalized recipe, recovery and instance
binding manifest before handing position data to the native owner. Its
`unsigned-entry-then-path-v1` convention hashes the UTF-8 domain
`hcp.retained.checkpoint-structure-and-bindings.v1` followed by LF and the CBOR
encoding of the `manifest`, `structure` and `bindings` object. Object keys are
sorted by UTF-8 bytes, arrays retain their declared order, integer and length
fields use the shortest encoding, and finite floating values use the shortest
exact binary32 or binary64 encoding. Binding rows contain entry, path,
definition, revision and scale in that order.

Quit the producer. Configure a second fresh warm v2 database with the same
read-only retained sources and start the receiver.

```sh
engine/build/viewport/viewport_live_study --retained --load FILE
```

The startup adapter acquires and checks the recorded catalogue against the
retained sources and uses the saved pins to publish it in the receiver's warm
database. The hot owner then receives the staged bindings and positions. Its
`create` record shows `saved_tick` and a receiving `completed_tick` of zero.
The native owner restores positions and initializes motion under D3. A later
trajectory can differ from the producer’s. To inspect receiver tick zero interactively,
start with `--paused`, then enter `tick 1` to advance one step.

Saved positions give the receiver a starting pose. Even a partly formed group
carries forward the work of bringing its members together. Its members may
spend a few ticks refining their spacing under the current fields. This local
readjustment is normal after a successful load.

### Open a composed warm recipe

Set `HCP_RETAINED_WARM_CONTEXT` to an object with the trusted manager's
`instance` UUID and a `composed_recipe` object containing its exact
`selection` and `revision` UUIDs. Use the dedicated schema 3 Warm store
through `HCP_WARM_TEST_CONNINFO`. Start `viewport_live_study --retained
--paused`, enter `open`, and use `tick 1` to advance the declared selection.
Mixed exposure and the supplied space units come from the acquired recipe.
This admission route uses contact-free independent fields.
A shared field has one study-wide centre across levels. Selecting a camera
target leaves exposure unchanged. A field stays dormant until its first
primary use and drops out of focus after its last use closes.

Use `expand ENTRY PATH [PATH ...]` to select declared paths for one entry.
Use `.` for the root and slash-separated construction ordinals such as
`0/1` for its descendants. Include required parents at preceding conceptual
levels and cover the entry's full construction at its owning level. For two
same-level children, `. 0` keeps the second child's mass in the root, and
`0 1` is a complete child-only cover. An incomplete selection is refused
at the current completed tick. Use `refold ENTRY` to return that entry to
aggregate exposure.
These commands publish on the current handle at its completed tick. Other
entries keep their current exposure and native particle claims. Opening
or closing a field can change their participation and receiving rows.
Disclosure and refolding transfer position and motion from the bodies
that represented the same construction shares. A positive residual retains its native claim.
The exact Warm publication supplies the declarations throughout. Use `tick 1`
to advance the updated fields.

Each composed observation lists the active source paths, including fully represented
parents with zero residual mass. The body records and exact participation
rows show the positive represented shares admitted to native state. Each
shared field reports a declaring node for provenance. Its participating
occurrences may span several nodes.

Pass `--composed-surface FILE` to apply explicit field formulas to the acquired
study. The JSON file contains a `formulas` array. Each row names the exact
`definition` (`SCOPE/ADDRESS`), its `revision`, and the `level_node` binding ID.
The optional `use` names the role of the occurrence's own definition. The
`parents` array follows the definition's construction ordinals. A string names
the field role for that share, and `null` leaves the share folded. An omitted
formula leaves its parent shares folded. The empty role string requests the
ordinary binding. Role names are chosen by the study.

An optional `focus` array selects fields by `definition`, `revision`,
`level_node`, and a named `use`. An empty array clears the inherited focus.
With the array omitted, a recipe's focal key follows the role bound to its
declared relationship when that role is unambiguous. A folded or ambiguous
field supplies no camera target. Observations report the named role alongside
the working field and its level.

Use `save FILE` after an exchange to write the current composed selection
and its completed XYZ. In the same study, `load FILE` prepares and publishes
a replacement using the pinned recipe. A fresh receiver uses `--load FILE`
with the same configured `composed_recipe` and its instance. Place the V5
instance and its shared template manifest together. The receiver reports the
saved tick and starts at completed tick zero with initialized velocity.
V5 records ordinary bindings. Explicit composed surfaces refuse save and load,
and a refused save preserves any existing checkpoint.

#### Reproduce the multilingual composed restart

Use the exact v3 publication from the [full catalogue probe](https://github.com/Human-Cognome-Project/human-cognome-project/pull/521).
Configure its trusted `instance` and `composed_recipe` in
`HCP_RETAINED_WARM_CONTEXT` and its isolated Warm store in
`HCP_WARM_TEST_CONNINFO`. Build `viewport_live_study` with Warm integration.
Run the control from the repository with Node.js and `jq` and give it a new
evidence directory.

```bash
bash engine/scripts/check_composed_catalogue_restart.sh "$evidence_dir"
```

The producer exposes both finer bytes of French `í` at entry `465`, ticks and
saves the mixed study. A fresh process restores from the V5 instance and its
shared manifest with both Cold connection variables unset. The checker reads
the packed space and disclosure bindings and compares all saved FP32 positions
with the producer and the receiving tick-zero observation. It also compares
the exact Warm pins, source occurrences and field participation and checks the
next ordinary tick and lease release.

On the integrated CPU build, the mixed save at tick three restored 2,135
positioned bodies across two space nodes. The receiving study retained 2,136
source paths, including the zero-residual letter root, and 8,840 exact
participation rows across 3,010 fields. The instance and manifest together
occupied 61,262 bytes. The receiver completed its first FP32 tick from those
positions.

### Reuse an exact warm checkpoint recipe

To keep the same manager instance across processes, configure
`HCP_RETAINED_WARM_CONTEXT` as a JSON object with a non-nil `instance` UUID
when preparing the public catalogue in a dedicated warm store. For a V4 or V5
receiver, set the same instance and add the `catalogue` and `recipe`
objects, each with the manager's exact `selection` and `revision` UUIDs.
Take those references from the trusted warm publication record. Keep this
configuration under the cache manager's control when receiving checkpoint
files from another process.

Use `--retained --paused --load FILE` with `HCP_WARM_TEST_CONNINFO` set to the
manager's existing warm store. This route can run with both cold connection
variables unset. It acquires the configured exact publications, verifies the
checkpoint against them and holds the selected recipe's lease through study
use. A mismatch or unavailable revision stops startup and releases any leases
from the attempt. The create observation identifies `retained_warm_to_active`
and reports `acquisition_and_staging_ms` separately from `native_startup_ms`.

`load FILE` on an open study uses the already staged recipe to check and
prepare a replacement for the same study. The saved letter order and focus
must match the pinned catalogue.
A selector mismatch, stale pin or invalid position preserves the current tick
and positions. The `observation` from a completed event is the input for
the browser’s **Open snapshot** action.

[Viewer controls](../../tools/viewport/README.md) · [Build the engine](FIRST-RUN.md)
