# Offline study viewport

For the shortest route to the supplied captures, or the status of live operator controls, see [Examine a study](../../docs/onboarding/OPERATOR.md).

The fixture-only native `viewport_live_study --whole-field` command adds live
`lod parts` / `lod aggregate` exchange for the first English A profile. It keeps
one prepared study, transfers each logical occurrence's own native motion and
retains its inherited membership focus. [Commands, raw captures, bounds and
qualification](../../engine/docs/WHOLE-FIELD-LOD.md) cover ordinary fine edits,
whole-field exchange and healthy capacity refusal. This operator uses in-memory
fixture definitions and requires no warm-store acquisition.

Select `viewport_live_study --unicode-i` to expand the fixed `í` profile into
`C3 AD`, tick it and compress it on the same study handle. The CLI emits a
completed JSON record after each command. [Operator commands](../../docs/onboarding/OPERATOR.md#change-the-live-í-studys-level-of-detail)

Capture v1 now accepts optional `numerics` metadata. Absent metadata retains
legacy f32 validation; explicitly tagged `trial_f64` report values preserve
double precision through native JSON and browser validation, including sub-f32
detail. The tag records storage width and configured body/field fraction bits.
The default ActiveSession/FixedStudy capture constructs legacy execution.
An explicit `--study prepared-english-pair` profile now uses the existing native
prepared owner through `submit_prepared`, with supplied comparisons, geometry,
focus and resources. See the [input trace, usage and acquisition blocker](../../engine/docs/RETAINED-PREPARED-CAPTURE.md).
Its synthetic-source CPU tests do not qualify actual retained acquisition.
The [actual retained-source attempt](../../engine/docs/RETAINED-PREPARED-QUALIFICATION.md)
now identifies the preset's precise blocker: English A has English/Alphabet (en)
memberships that require an explicit comparison decision. The native executable
refuses before warm recipe acquisition or a completed tick; source records remain
intact. Database CI separately verifies that refusal.
The separate `--study prepared-retained-english-pair` preset now applies the
provisionally reviewed six-comparison choice, four deduplicated memberships and
ParentValue focus. Its [source-pinned local CPU qualification](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md)
acquires the actual warm pins, records both full native claims/all six comparison
identities, completes a tick and verifies lease release. The original prepared
profile's refusal remains a separate executable case. Authoritative hosted CI
and maintainer review remain pending; this equal-cohort study leaves #324 open.
Every capture profile requires a fresh, dedicated qualification warm store per
invocation: the producer configures new persistent 00/02 binding policy each
time. Ownership alone does not make a populated store suitable. Prepared capture
also requires explicit migration 002; it never migrates a store automatically.
WebGL rendering is not authoritative numerical precision. See the bounded
[C1 value implementation](../../engine/docs/LIVE-NUMERICAL-PROFILE.md).

This optional human observation tool makes the native study's data shape
accessible and supports visual pattern recognition and intuitive spatial or
quantitative judgments. Inspect a pattern by navigating around it and selecting
its objects. The page shows captured model evidence; interpretation stays with
the person using it. [Accepted purpose and plan](../../docs/viewport-purpose-and-plan.md).

## Open a capture

Open [index.html](index.html) in a WebGL2-capable desktop browser and choose
**Open snapshot**. Select [examples/letter-study.json](examples/letter-study.json)
or an exported snapshot. All browser code and dependencies are already bundled
locally. Viewing needs no server, npm installation, database access or network.
On a machine whose browser disallows local pages, use a browser/environment
permitted to open the page; this tool does not change browser policies.

- Drag to orbit, right-drag to pan, scroll to zoom. **Frame all** fits the
  filter-matched objects; **Frame selection** fits one selected object.
  Wheel zoom eases between camera distances while retaining the wheel's
  zoom gain and destination.
  **Study focus** centres the camera on the capture-time focal centroid.
  Camera actions never change the study's selected focal fields or LoD.
- Click a marker or use the searchable object list to inspect an occurrence,
  scoped definition, local position, actual radius, both masses and its explicit
  conceptual/exposure binding. The list also reaches occluded and zero-radius
  objects. Capture metadata has its own scroll area.
- Mass colours use a linear minimum-to-maximum spectrum independently per
  captured conceptual level. Filtering preserves the original ranges and
  legends. Equal masses use the midpoint colour. Unavailable mass is grey and
  excluded from the range; zero mass is a known value.
- Each camera-facing square is centred at the captured position and its side
  equals the model diameter. Missing and zero radii use the adjustable fallback
  marker. Marks are unlit and depth tested. Clicking overlapping markers selects
  the visible one, and the outline follows its displayed square.
- Counts distinguish total, filter-matched and drawable objects, missing
  extent and zero radius. Camera clipping/occlusion is separate. There is no
  subsampling or imposed particle-count cap; capacity has only been tested at
  the counts in the evidence below.
- Every opened file is a static capture, labelled **STATIC**. A new valid file
  replaces the displayed generation and clears selection/filters (and ends any
  folder watch). Invalid or unsupported files show an error and leave the
  previous capture identified. A watched folder is the only way captures change
  without a new file choice; see below. No browser action controls
  the engine, alters its inputs or looks up labels externally.

The two examples contain the same **16 exposed occurrences** at publication
and after eight native CPU ticks: repeated English and French A and Dutch
multi-scalar letter constructions, in aggregate and byte exposures. Other
recipe alternatives and inert capacity slots are not drawn. Every exposed
occurrence remains represented regardless of native activity. The test geometry
is explicitly supplied: centred spheres with node-local radius 0.25 for Dutch
aggregates, 0.125 otherwise. The native preparation performs its existing unit
conversion; the viewer uses the resulting radii. The example establishes real
report integration, not a claim about natural language coherence or settling.

### Open a live capture at a localhost URL

Build the standalone loopback viewer with CMake on Linux or in WSL.
Pass the output directory of a running or paused `viewport_live_study`
started with `--watch-dir`.

```sh
cmake -S tools/viewport -B /tmp/hcp-viewport-serve -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/hcp-viewport-serve
/tmp/hcp-viewport-serve/viewport_serve /path/to/capture-folder
```

Paste the printed `http://127.0.0.1:PORT/?live` URL into a WebGL2-capable
browser on the same desktop. The server chooses the port when it starts.
The page opens the latest completed snapshot immediately and keeps following
updates at the configured interval. It preserves the camera, filters and
selected occurrence on updates from the same session and study.

The server reads the bundled viewer and the directory's `latest.json` over
loopback. In WSL, use the printed URL in Windows through localhost forwarding.
**Open snapshot** still opens a saved capture. Use **Watch live feed** to return
to HTTP polling. Stop the server with Ctrl+C in its terminal. The study has
its own controls and lifecycle.

### Inspect a retained exposure

Issue `inspect` to a paused composed `viewport_live_study`. Its event contains
the completed observation, native comparison and participation rows, the
declared occurrence inventory, and exposed parent-local offsets. Take one
event per pose you want to review and save each as a JSON file. Use the saved
checkpoint's study tick as the offset when the native session starts at zero.

```sh
node tools/viewport/export-review.mjs /path/to/review/latest.json 19785 \
  pose-0.json pose-0.json pose-1.json pose-8.json pose-32.json
/tmp/hcp-viewport-serve/viewport_serve /path/to/review
```

The first input supplies the declared inventory. Each following input
supplies one accepted pose in ascending tick order. Use `-` for the inventory
input when only older native event files are available. Connector offsets
come from their own pose. The browser joins field records and exact shares
within the same completed capture. Standalone snapshots can still be opened.

- Click a stack of marks and open its organizer branches to narrow the hit
  list. Each branch counts distinct hits. Click an occurrence to inspect it
  and use **Add to stack** to keep it in the selection. An occurrence on
  several paths has one stack entry. Use **Remove** to clear it. Choose
  **Selection stack** under **Details for** to inspect the set's common
  paths, fields and contents.
- Choose **Participant spread** under **Marker colour** to sample the palette
  evenly across the displayable occurrences of each level in capture order.
  The colours stay with that cohort while filtering and advancing ticks.
  Field highlights and selection outlines remain available over the base colours.
- Choose membership fields to see their captured participants and inclusive
  centres. A diamond marks a field centre and a square marks a pinned
  organizer. **Go to centre** and **Go to space** move the camera. **Back**
  restores the inspection and camera with the current stack and trail choices.
- Enter a positive minimum displayed strength and choose **Frame auras**.
  Each sphere uses the captured field mass and stream coefficient. A bright
  cap pair or contained sphere marks a three-dimensional intersection.
- Use **Track trail** on an inspected occurrence or field to start recording
  its displayed poses. Advance the tick selector or let a watched capture
  update. **Show trails** controls drawing while the enabled tracks keep
  sampling. Observed poses draw in blue and the tick-spaced estimate draws
  as a dashed gold line. Length controls the sample window in completed
  ticks. **Stop trail** releases that target's samples from the Motion
  trails panel. Discontinuous timelines draw as separate segments. Leaving
  the study focus clears its tracks and histories.

### Watch a running capture

**Accepted and merged in #159 on 2026-10-21.** A running native capture can write
each coherent capture, atomically, as `latest.json` in its output directory
every K ticks (K is the native tick frequency). Choose **Watch folder** and
select that directory to see each new capture as it appears, while keeping the
same spatial frame to watch whether a coherent pattern forms.

`viewport_live_study --watch-dir DIR` uses an existing directory and writes
each completed observation atomically as `DIR/latest.json`. Select that
directory in **Watch folder** while the study runs. The live JSON line protocol
continues on stdout so the same session can be stepped or paced normally.

For ordinary retained FP32 studies, add `--cuda` to the live operator to request
device execution with bulk transfers. Use a matched [CUDA build](../../engine/README.md#local-cuda-build)
with Warm integration and the viewport enabled, and source that build's
`engine-env.sh`. The opening event reports the actual backend and CUDA device,
and each completed observation reports its backend. A CUDA request that
initializes without a usable CUDA device fails before prepared submission.

- **Browser.** Needs the File System Access API, so a Chromium-based desktop
  browser. The page asks for **read-only** access to the one folder you choose,
  for that tab only; Chromium refuses a few system folders, so pick a dedicated
  capture directory. Each check looks `latest.json` up by name again, so
  a replacement file written by rename is always read whole (a read that races
  a replacement is retried at the next check, and reported only after four consecutive failures). No server or
  network is involved and the page cannot write to the folder. Where the API
  is absent (for example Firefox), the control is disabled with an explanation;
  **Open snapshot** still works and no browser policy is changed.
  Observed locally: on a direct `file://` page in Chromium 145 (Playwright
  `chromium-1208`) `showDirectoryPicker` is a function and the page is a
  secure context. The browser test records this in its results (recorded, not
  asserted), because the pinned Playwright in CI uses `chromium-1194` and the
  API's presence depends on the build; the control follows whatever the
  browser reports. The retained evidence file below predates watch mode. The folder picker
  itself needs a person, so the test drives watching through a page-side
  source with the same `getFileHandle()`/`getFile()` shape. An origin-private
  directory handle was not usable from `file://` (`SecurityError`), so a real
  directory handle remains unverified by automation.
- **Update frequency.** **Check every (ms)** sets only how often the viewer
  looks, default 1000, minimum 100, remembered locally when the browser permits.
  It is independent of simulation tick rate and of K. A file whose modified time
  and size are unchanged is not read or parsed again, and a capture with the
  same session, study, generation and tick is not re-applied. Change detection
  uses the file's modification time and size, so on filesystems with coarse
  timestamps (for example FAT/exFAT or some NFS) two equal-length captures
  written within that granularity can show as one. **Pause** stops
  checking and applying (**Resume** catches up to the newest file) and
  **Stop watching** ends the watch, leaving the last capture as a static display.
- **Status.** The tag beside Capture reads STATIC for opened files, and LIVE,
  PAUSED, WAITING (no `latest.json` yet, still polling), ERROR or NO CHANGE
  while watching. NO CHANGE is only a display hint: no new capture for more than
  ten checks (at least ten seconds). It does not mean the engine has stopped;
  the native capture interval may exceed that threshold. The Live updates panel
  and footer show the applied tick, wall time of the last change and time since it.
- **Same study keeps your view.** The capture on display is the baseline. A
  capture with the same session and study updates positions, masses, metadata
  and the inspection panel in place, including when a watch is started or
  restarted (for example after **Open snapshot**) on that study. Camera position
  and target, level/exposure/search filters and the selection are kept; the
  selection is found again by occurrence ID and is cleared only if that ID is
  absent from the new capture or filtered out. A level filter whose level is
  absent from the new capture resets to "All captured levels". A refresh or
  rebase can change `frame.reference` (and so every local coordinate) with no
  physical motion. The camera therefore stays fixed in a display frame while
  scene content is offset by the reference difference: the display frame is
  set by the capture that last started a new display frame (**Open snapshot**,
  a first load, or a different session or study), and only the per-axis double
  difference of references is added to local positions. No large absolute
  origin enters render coordinates. The conversion itself is exact; any
  apparent drift of objects that did not move can only come from f32 rounding
  of the new capture's own local values, which grows with the reference jump
  (a probe showed up to about 2 units after a 2^27 jump with ordinary f32
  local values). A non-zero offset is listed in the capture metadata ("Display
  offset") and flagged in the footer. **Study focus** still uses the new
  capture's own camera target. Only when
  nothing is displayed, or the capture has a different session or study, does
  it behave exactly like opening a new file: the generation is replaced,
  selection and filters are cleared and the camera frames it.
- **Colour is relative within each update.** Mass ranges and legends are
  computed per capture, as for any opened file, so a marker's colour compares
  it only with the same level of that capture. Colours can shift between
  updates as the masses change; read the legend values, not the hue alone.
- **Bad or missing files.** If `latest.json` is malformed, unsupported or
  unreadable, the previous capture stays displayed and identified with the error,
  and watching continues; the next valid capture recovers automatically. A
  missing file means the run has not started and shows WAITING.

The viewer controls only its own looking. It does not start, stop or configure
the capture, and the native side does not need the page.

## Snapshot contract

[snapshot.schema.json](snapshot.schema.json) is JSON Schema 2020-12, version 1.
It records one session/study/generation/tick, phase, separate double reference,
capture-time focal fields/target, explicit conceptual bindings, particles and
supplied source metadata. Exact IDs, tick and uint64 structural masses remain
strings. Numerical mass is the reported f32 value used for colouring; exact
structural mass is separately available for inspection. Optional supplied
display labels are text, including any UTF-8 and escaped control characters.
Radius and numerical mass can be explicitly `null` for unavailable UI data;
the native exporter produces finite, known values for its exposed particles.

The browser also checks unique occurrence IDs/slots, study consistency, binding
ancestry and levels, uint64 limits, tick/phase consistency and the focal target.
Particle position/radius/mass values must preserve native f32 representation;
unsupported numerical values are refused instead of silently narrowing them.
Semantic checks complement the machine-readable schema.

Positions stay reference-local throughout rendering. The double reference is
metadata and is never added to low-precision render positions. The camera target
is the participating-mass weighted centroid of selected fields **in this same
report**, including at tick zero. With no selected fields the named target is
the engine's legacy origin, expressed as negative reference. Last-tick
`demand.focal_origin` is not exported as current focus. Explicit primary roles
advance conceptual level; compression/naming roles inherit it at 1:1. No raw
SNode depth or unit-factor logarithm determines level.

Composed focal fields carry `level_node`, the binding ID of their root or
primary node. Two sibling primary nodes can share a depth and units while
identifying distinct fields. The reader checks each focal identity using
its kind, value and level node. Legacy snapshots use kind and value.

`native/snapshot.h` exposes a value writer and an owner-checked capture entry
point. The trusted synchronous caller binds `CaptureContext` to its submitted
assembly and exact execution handle, owns the successful completed-tick count,
and calls between native operations. Refresh/restart requires a new context
and count. No concurrent snapshot acquisition or automatic engine polling is
implemented. The writer reads current downloaded scalar positions, not the
publication-time positions retained in prepared metadata. Private/local report
data stays with its active owner; no report is published through the manager.

## Build and reproduce native capture

Use the repository's [native toolchain/runtime setup](../../engine/README.md).
The exporter is **off by default**. PostgreSQL >=16 development libraries are
needed only for the retained-data capture client.

```sh
cmake -S engine -B engine/build -DHCP_WITH_VIEWPORT=ON -DHCP_WITH_WARM_INTEGRATION=ON
cmake --build engine/build --target viewport_snapshot_test viewport_options_test viewport_signal_guard_test viewport_letter_capture -j 2
ctest --test-dir engine/build -R '^viewport_(snapshot|options|signal_guard)_test$' --output-on-failure
. engine/build/engine-env.sh
```

The capture client takes one output directory and connection settings through
`HCP_WARM_TEST_CONNINFO`, `HCP_CORE_TEST_CONNINFO` and
`HCP_LING_TEST_CONNINFO`. Supply a **fresh empty warm DB with
[schema.sql](../../kernels/database/warm/schema.sql) installed** and the retained,
validated [paired cold sources](../../data/postgres/snapshots/2026-10-13-letter-seed-validation/MANIFEST.md).
The embedding owner attests those source export hashes; the client does not
infer provenance from a DB name. Its `ColdReader` connections enforce read-only
sessions. It publishes a supplied public recipe, acquires an owned warm pin,
assembles a native study, captures tick 0 and the final tick (8 by default),
then releases its own pin.

```sh
engine/build/viewport/viewport_letter_capture /tmp/hcp-view-capture [options]
```

Options are parsed natively; an unknown option or invalid value prints the usage
to stderr and exits 2 before any database or engine work. With none, the
capture is the fixed 8-tick CPU run and file names above.

| Option | Meaning |
|---|---|
| `--backend cpu\|cuda` | Engine backend (default `cpu`). `cuda` needs a matched Taichi build with CUDA, its driver and a visible device. The engine can silently fall back to the CPU when it finds no driver or device, so the client checks the Program's actual architecture right after the session starts and, before any warm write, exits non-zero on a mismatch or a startup error. `native-evidence.json` records the verified backend (`native_cpu` or `native_cuda`), not the request. |
| `--ticks N` | Total completed ticks, N >= 1 (default 8). |
| `--dt X` | Tick length, finite and > 0 (default 0.1). It is the engine parameter (a 32-bit float). The configured value is recorded in `native-evidence.json` as `dt`; the snapshot's existing `source.parameters.dt` carries the engine float. |
| `--cpu-threads N` | CPU worker threads, N >= 1 (default 1). Applies to the `cpu` backend. |
| `--every K` | Also capture every K completed ticks, K >= 1. Absent: tick 0 and the final tick only. |
| `--intent-work-limit N` | Optional uint64 diagnostic work budget. The retained legacy flat study explicitly reports `unavailable`, including at zero; omission exports no intent payload. |
| `--pace-ms M` | Minimum wall-clock milliseconds between successive captures, M >= 0 (default 0). The client sleeps before a capture if needed so a small study is watchable. The simulation is unchanged: same ticks and `dt`. |

`--ticks` stays finite but may be large. Tick 0 is written as
`letter-study-tick0.json` and the final tick as `letter-study.json`. **With
`--every`**, every capture, including those two, is also written to
`latest.json`, so a watcher can follow one fixed path; without it no
`latest.json` is written and the output files are exactly the fixed set. With
`--every`, the evidence's `export_ms` includes that extra `latest.json` write.
Intermediate `--every` captures are not kept as separate files; each is
replaced by the next. Each file is one coherent capture (one study, generation
and tick) taken between ticks. Files are written to a hidden, uniquely named
temporary in the same directory, closed, then renamed over the target, so a
reader sees the previous or the new complete file and never a partial one. The
rename gives reader atomicity, not crash durability (no `fsync`). One writer per
output directory is the supported use: a concurrent second writer leaves the
final content undefined, though readers still never see a torn file.

`SIGINT` or `SIGTERM` only sets a flag. The handlers are installed as soon as
argument parsing is over, before the engine starts and before the warm acquire,
and nothing is masked. A **first** signal at any point after that is noted: setup
(including the lease boundary, since the acquire commits its lease before it
returns) and the current tick finish, then the client writes the final capture
(a signal during setup gives the tick-0 capture) with the actual completed tick
count to `letter-study.json` (and `latest.json` with `--every`), releases its warm
pin, writes `native-evidence.json` and exits 0. The pin is also released if the
run fails after acquiring it, including on a bare-string exception from the
engine, which the client catches so the stack unwinds. A **second** signal of the
same kind, `SIGKILL`, or a signal before the handlers are installed (argument
parsing only) takes the default action and ends the process immediately without
releasing the pin or writing evidence; a lease left that way stays in the warm
database. A hang inside engine start-up or a stalled database call is not
interrupted by the first signal, so it needs a second one. A launcher that
starts the client with `SIGINT` ignored (for example `&` from a non-interactive
shell) is overridden: installing the handler replaces the ignore, so `SIGINT` is
honoured from that point.
The Docker helper copies its output only when the client exits and does not
forward signals; use a finite `--ticks` there.

`native-evidence.json` records the backend verified on the constructed engine
(`native_cpu` or `native_cuda`), `dt`, `cpu_threads`, `every` (null when absent),
`pace_ms`, `requested_ticks`, completed `ticks`, `stopped_by_signal` (the run
ended before the requested ticks) and `capture_count`. To stay bounded in long
runs, `captures` holds only the first and last captures (one entry when there
was only one), each with tick, particles, bytes and report/export milliseconds.
A CUDA run is functional execution only: it is not a GPU performance or pinning
qualification (#145).

For an existing owned Linux PostgreSQL Docker container, this helper packages
the matched executable/runtime and creates a new warm fixture itself:

```sh
bash tools/viewport/run-capture.sh engine/build OWNED_CONTAINER RETAINED_CORE_DB RETAINED_LING_DB /tmp/hcp-view-capture [client options]
```

Any arguments after the output directory pass through to the client. The
container path is CPU-only unless that container itself has GPU access and a
CUDA-enabled build is packaged; otherwise `--backend cuda` fails as above.

The helper retains that warm fixture, verifies complete cold data-only hashes
before/after even on failure, and writes captures plus evidence to the output
directory. It does not reset/drop/truncate a retained store. Run the helper
with the build's shared libraries on the loader path, as with the existing
warm acceptance helpers. New captures have fresh UUIDs; repeated generation
instructions reproduce the bounded study rather than identical file bytes.

## Rebuild and validate the browser

Node 24 and the locked dependencies are build/test tools only:

```sh
cd tools/viewport
npm ci --ignore-scripts --no-audit --no-fund
npm run build
npm test
npm run test:browser
```

The browser test uses `HCP_CHROMIUM`, system `/usr/bin/chromium`, or Playwright's
pinned browser, in that order. Install the latter with
`npx playwright install --with-deps chromium` if needed. It opens the file URL
in an offline context and selects the real native JSON through the file input.
Optional positional arguments select another capture and results directory.

Managed cloud Chromium here blocks `file://` navigation. The executed cloud
check used `HCP_VIEWPORT_IN_MEMORY=1 npm run test:browser`: it supplied the exact
retained HTML/CSS/bundle as an in-memory page and exercised the same file picker
with networking disabled. **Direct-file navigation is unverified in this cloud environment**;
the default browser test and the separate viewport CI workflow exercise it
where allowed. No browser policy was changed.

The browser checks real instance positions/radii/colours, stable legends,
filter counts, camera invariance, object-list and marker selection, generation
replacement, malformed/unsupported files and synthetic unavailable/zero/large
integer/escaped-label cases. Synthetic cases establish UI behavior only.
Watch-mode checks feed the retained tick 0 and 8 captures and clearly labelled
mutated UI fixtures through a page-side
folder source: same-study camera/filter/selection preservation, updated values
and per-capture colours, invalid/unsupported/missing files with recovery,
unchanged files not re-read, interval and its minimum, pause/resume, stop,
different-study replacement, opening a file during a watch, and the
unsupported-API fallback. They show viewer behaviour, not native evidence.

## Recorded evidence and dependencies

- [Native export measurements](evidence/native-evidence.json): 16 particles,
  tick 8 snapshot 9,579 bytes; report download 0.048 ms and export plus file
  write 0.445 ms in this small run. Tick-zero capture is recorded separately.
- [Browser evidence](evidence/browser-evidence.json) and
  [capture screenshot](evidence/letter-study.png): offline, real native capture,
  software WebGL2 in Chromium 154; 73 assertions, no network requests or page
  exceptions. Parse/validation, scene-build and render-submission costs are
  recorded separately. Browser render submission is not GPU execution time.
- [Before](evidence/cold-before.sha256) / [after](evidence/cold-after.sha256)
  complete cold-store hashes match. The retained warm fixture and native test
  status are recorded in [acceptance.json](evidence/acceptance.json).

These are single-run observations on the cloud CPU, not performance guarantees.
Native CPU integration and software browser WebGL are distinct from unexecuted
Taichi GPU execution/pinning work under #145. Fields/edges, activity overlays,
time scrubbing, dynamic LoD and engine controls remain outside this tool.
Engine operation and tests do not require the page or the optional target.

Three.js 0.180.0/OrbitControls and Ajv 8.18.0 are bundled by esbuild 0.25.10 from
the locked npm inputs. Their MIT licenses are retained in `vendor/` alongside
the generated bundle's license notices. C++ uses the vendored
[nlohmann/json v3.12.0 single header](https://github.com/nlohmann/json/releases/tag/v3.12.0),
SHA256 `aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63`,
with its MIT license. The fork's JSON code is unchanged. Browser dependencies
are isolated to this optional tool and do not link into the physics engine.

## Capture the current installed hierarchy

For-review continuation under the [maintainer direction](../../docs/coherent-dynamics-gpu-snapshots.md).
The bounded current C3 runner is separate from the retained legacy
`viewport_letter_capture` study above. It runs the native English A / Dutch
accented-i-byte fixture and exports that same execution, including sleepers.
It requires `HCP_WITH_VIEWPORT=ON` in the native build:

```sh
. engine/build/engine-env.sh
engine/build/live_hierarchy_test --backend cpu --threads 1 --case capture \
  --capture-output /tmp/hcp-current-hierarchy --ticks 1024 --every 16
```

The prepared owner observer also accepts an independent `ResponseRequest` for
exact native response operands, full recipient claims, packet/comparison paths
and fractions. The live CLI selects this with `--response-work-limit N`; zero
reports observation-budget refusal while physical commands continue. See the
[contract, source-pinned qualification and native example](../../engine/docs/COMPLETED-RESPONSE-CAPTURE.md).
The local/inherited path and production eligibility flags retain their native
meanings; semantic structural/confounding labels and target derivation follow
separately. The existing combined diagnostic keeps its recorded meaning.

The C3 run owner can opt into candidate capture with `--intent-work-limit N`.
Omitting it exports no `intent` payload; `N` is a strict unsigned decimal uint64
(including zero). The request uses the run's own gravity at each completed
capture boundary. An insufficient budget exports `budget_refused`, not absent
intent. `--pace-ms M` (0–86400000, default 0) sets a minimum wall-clock gap
between capture starts; it changes neither tick length nor the tick schedule.
For a watchable finite CPU run, add `--intent-work-limit 18446744073709551615
--pace-ms 1500 --every 1`. Stop the finite run by choosing an appropriate
`--ticks`; this test runner does not add the legacy client's signal protocol.

This configuration belongs to the existing bounded C3 fixture runner, not the
legacy flat `viewport_letter_capture` producer. The runner still performs its
independent candidate/refusal/absence regression probes even when exported intent
is omitted. Export accounting describes the configured observation, not those
test probes or total process work. No browser action requests native computation.

The separate fixture-owned `semantic_native_trace_test` follows the English/French
shared-core and Unicode/repeated-parent examples into actual native field claims,
response arithmetic and a tick. Its [worked calculation, commands and seven-case
capture](../../engine/docs/SEMANTIC-NATIVE-WORKED-TRACE.md) retain both accepted
profiles and current representation/diagnostic limits. It does not change the
live operator's presets or supply an operational solver.

### Native capture-to-watch integration check

`tests/capture-watch.mjs` starts a supplied finite native command and watches its
actual atomically replaced `latest.json` through the page's existing watch reader.
Use a fresh output directory and the same path in both arguments:

```sh
cd tools/viewport
node tests/capture-watch.mjs /tmp/hcp-watch ok \
  ../../engine/build/live_hierarchy_test --case capture --threads 1 \
  --capture-output /tmp/hcp-watch --ticks 4 --every 1 --pace-ms 1500 \
  --intent-work-limit 18446744073709551615
```

Source `engine/build/engine-env.sh` before changing directory; install the pinned
viewport dependencies and provide Playwright Chromium or `HCP_CHROMIUM` as for
the browser tests below. Use expected mode `omitted` without the intent option,
or `budget_refused` with limit `0`. Each run must observe tick zero, an intermediate
tick and the final tick, preserve selection, show the expected inspector status,
and exactly match the final native file. It retains native logs, browser evidence
and a screenshot in the output directory. The read-only filesystem bridge replaces
only the picker: it is not proof of native FileSystemDirectoryHandle support.
Rendering uses SwiftShader; this check is not physical GPU qualification.

The run owner configures/reserves/installs the hierarchy and advances it. The
shared [native interface](native/snapshot.h) only binds supplied identity/slot
metadata and reads completed state. `observe(Harness&, binding)` and the
owner-checked `observe(ActiveSession&, owner, handle)` produce the same value
interface for `snapshot`. Neither starts another Program, replays physics,
changes backend, solves candidates or modifies pending work. Calls require the
owner's exclusive synchronized observation boundary. Refresh/recycled/foreign
native mappings and stale capture ticks reject.

The finite runner writes `hierarchy-tick0.json`, `hierarchy-final.json`, atomic
`latest.json`, and `hierarchy-evidence.json` in the chosen output directory. The
last file separates engine time, observation/readback time, export time, numerical
host-copy bytes and requested readback API payloads. These are not measured PCIe
traffic or complete driver/allocator accounting. It records captured/uncaptured
same-execution state equivalence, source mapping and f64 round-trip checks. No
persistent database or warm acquisition is required by this bounded fixture.

Optional schema-v1 `execution` metadata retains actual backend, completed tick,
native prepared generation, occurrence record identities and every installed
comparison's identity and selected calculation/storage/fraction precision. It
is not a field overlay or additional physical mass. The viewer shows backend,
execution mode, default body/field Q and the comparison precisions. JSON/import/
inspection retain f64; WebGL rendering still has its ordinary display precision.
The original source/generation/frame/labels remain in the common schema.

The legacy retained client now uses this same completed-state interface, but
its `--backend cuda` still constructs a legacy flat study. It does not establish
C3 CUDA support. The C3 runner explicitly rejects a CUDA request until actual
CUDA publication/activity/f64 qualification is supported. See the
[pinned handoff](../../docs/c3-cpu-capture-handoff.md) for executed CPU/capture work,
CUDA compile preparation, remaining local work and exact commands. Full #156
completion is not a prerequisite for this bounded observation milestone.

## Optional field intent in completed captures

The native Harness observer accepts an optional `IntentRequest{gravity, work_limit}`.
It validates the existing occurrence/record binding, captures the completed state,
and copies field-only candidate observations from `inspect_live_intent` at the same
prepared generation, tick and frame. The ordinary observer call remains unchanged.
The ActiveSession/letter producer does not automatically request this diagnostic.

The optional `intent` payload records gravity, generation/tick/frame, work limit,
required/used work and requested readback bytes. Each row names a validated physical
slot already mapped to a captured occurrence. Supported rows carry relative offset
and operative local position. Absent, unresolved coincidence and unsupported rows
have null coordinates. A refused budget or unavailable hierarchy yields a distinct
observation status and no rows, rather than a fabricated absent candidate. Other
inspection exceptions fail the capture; they are not converted into absent intent.
Only the existing observer's host copies/JSON are allocated; no new engine storage,
force, integration, activity or numerical selection is introduced. Candidate
readback is included in the observer's requested-readback accounting, and copied
coordinate doubles in numeric-copy accounting; metadata/JSON overhead is not a
claim of full allocator or hardware traffic measurement.

The strict schema and browser validate matching generation, tick, frame and complete
unique slot mapping, finite supported coordinates and null unavailable coordinates.
The selected-object inspector shows the field-intent status, requested gravity,
local candidate position and relative offset. These are diagnostic observations,
not reference proposals or accepted endpoints. No candidate sphere/trajectory is
invented. No request is labelled "Not requested"; failed optional observation is
labelled separately. Watch updates also notice optional payload changes at the same
capture tick (subject to the existing filesystem stamp detection limits). Reading
captures remains offline/read-only; no browser action invokes engine work.

### Retained-study availability

Explicit intent requests now reach the retained ActiveSession producer's
owner-checked observer. Its current legacy flat execution has no installed C3
hierarchy, so requested observations are `unavailable`, with empty rows and zero
diagnostic work/readback. Prepared generation is null; the checked capture still
carries its session/study/generation UUID, completed tick and frame. The browser
shows “Observation unavailable”, distinct from omitted requests and C3 budget
refusal. The future retained-to-C3 execution bridge must supply real prepared
identities and validated occurrence bindings before candidates become available.
See [qualification and remaining scope](../../engine/docs/LIVE-INTENT-OBSERVATION.md#retained-producer-diagnostic-requests--2026-11-14).
