# Local study and release intent

The [positive retained CPU preset](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md) is an executable example for a release manifest. Record source pins, backend, chosen comparisons and store identities for that run.

Read for study design, observation or packaging work. [Choose another path](README.md).

## Intended local study and release

**PoC purpose · 30 December 2026.** Demonstrate [n-dimensional scatter plotting](UNDERSTAND.md#an-n-dimensional-scatter-plot)
with a physics engine as the field solver. Use a study where the same written
form has several uses and different forms share a function. Let the data
supply those relationships. Show what changes as fields overlap and which
relationships persist when an object opens or folds.

The [matched CPU comparison](../language-component-unicode-plan.md#placement-review-for-659) distinguishes
the first requested positions from the positions the full spans could occupy.
For the PoC, show the shared Number and decimal relationships of English `7`
and Persian `۷` alongside French `²` and `A`. Show a request and its actual
placement together. In the [four 1,000-tick comparisons](../language-component-unicode-plan.md#folded-study-review-for-660)
shared roles averaged closer in all four sets of requests and in two sets
of placements. Include the effect of opening and refolding a symbol once
the [live comparison](../core-local-study-continuation-plan.md#current-assignment-for-the-coding-agent)
has been reviewed. The interface and visual treatment remain open.

Local development uses the native build and NAS PostgreSQL; secrets stay outside
Git. The release snapshot means a **ready-to-load-and-run Docker setup**:
application image(s), separate retained-fixture PostgreSQL service, commands,
notation and source/image/fixture identities. Prior model states are optional.
Choose CPU/GPU image separation during packaging. Use
`docker/snapshots/<date>-<source-revision>/` for release bundles with appropriate
large-artifact handling. A command-line operator or coding agent can drive it;
a new GUI is not required. The bounded letter-physics mini-release must state
supported operations and backends and does not imply completion of #156/#145.

### Judging relative positions over time

Each tick starts from the arrangement achieved on the preceding tick.
The starting geometry affects the first field centres and available space.
Each resulting adjustment changes the inputs to the next calculation.

[Derive or supply a useful start](../../engine/docs/REUSABLE-STARTING-GEOMETRY.md#derive-the-start)
to save work. For example, an ordered string can begin along any permitted
axis. The ordinal relationship matters. The chosen coordinates give it
one possible realization. The engine has no fixed grid assigning meaning
to those coordinates.

With the same elements and comparable field constraints, different paths
are expected to approach a similar balance of relationships. Test how far
the observations support that expectation. Several arrangements can
express the same balance, even while individual elements keep moving.

A short trace can verify a field contribution, a requested position or a
full-span claim. To judge spatial organization, follow the same relationships
over hundreds or thousands of ticks. Compare several intervals within and
across runs. Look for comparable relative positions within the freedom left
by the exposed fields. Matching the start isolates other influences in a
controlled comparison. A second valid start tests the effect of the initial
arrangement itself.

The intended operating pace is thousands of ticks per minute. A heavily
constrained system with strong field weights may appear to reach telos
quickly. Other systems can retain many valid arrangements. There is no
required time to settle, unique set of coordinates or requirement to stop.

Check declared participants, contributions, ordering where specified and
full spans from the first tick. A reproducible violation warrants attention
immediately. Describe variation within the allowed freedom as equivalent.
If the observation is too short or the data leaves a pattern ambiguous,
record that uncertainty. A persistent visual difference alone gives no
reason to change the solver or tune the data. An observation window
establishes neither a runtime timeout nor a performance result.

## Downloadable PoC and setup

**Release goal · 30 December 2026.** A user downloads a complete, prebuilt Docker
bundle, runs the supplied setup script and starts the PoC. Include the application,
the separate PostgreSQL service, the study data and the launch configuration.
Include the pre-composed Warm assembly for the example. The first run should
require no source checkout, manual build, manual database restore, hand editing
of configuration or prior study state. Taichi can compile kernels at runtime
for the selected device.

The setup script should check prerequisites and available resources, offer
defaults and let the user adjust them. Examples include CPU workers, memory,
storage and GPU selection. Offer [local GPU tests](#gpu-binaries-and-local-tests).
Show the selected backend and resource allocation, save the configuration,
initialize the supplied study on first use and provide a simple way to launch
it again. If a prerequisite is
missing, explain the next step. Preserve existing study data on a repeat run.

**Release check.** Starting on a clean machine with the documented prerequisites,
use only the download and setup script. Confirm that the study runs, shows the
active backend and can be stopped and relaunched with the saved configuration.
Repeat with an adjusted resource selection.

### What travels with a saved study

A save depends on the relevant part of the Warm assembly, much as a saved game
depends on a resource pack. The matching Docker bundle supplies that reference
data. Many saves can use the same assembly.

- **Resume.** Load the checkpoint and its shared template against the matching
  Warm revision. Restore the exposed occurrences, positions and values in Hot.
  Keep Warm read-only during play. A change of device alone should require no
  data conversion or reassembly from Cold.
- **Reassemble or experiment.** Provide written instructions to build the study
  from its elements, then vary the selections or the composition. The packaged
  example can run while the cache manager's build routines continue to evolve.
  If a required revision is missing, identify it. An alternative assembly may
  support a new experiment without satisfying the original save.

At [#654](https://github.com/Human-Cognome-Project/human-cognome-project/pull/654), [V5](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/live_restart_packed.inc#L518-L558)
records scale bindings, occurrence paths, exposure, positions and a template
reference. The loader requires the [shared template](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/live_restart_packed.inc#L360-L385),
the [configured Warm revision](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/letter_capture.cpp#L369-L378)
and a [matching FP32 composed frame](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/composed_study.cpp#L17-L48).
A lone checkpoint file lacks those dependencies. [#655](https://github.com/Human-Cognome-Project/human-cognome-project/blob/385c5adce5ccd0f75588129dd71fe4eafbdb2d96/tools/linguistics/DECIMAL-FUNCTIONS.md#native-results)
demonstrated fresh CPU restore with all three digit examples open.
[#656](https://github.com/Human-Cognome-Project/human-cognome-project/pull/656) then passed the [local round trip](#device-detection-and-study-execution).
Both devices could access the same Warm publication. A clean installation
from the downloadable bundle still needs its own test.

### GPU binaries and local tests

Compile and ship binaries for **every standard GPU build path**, including
paths the project has no hardware to test. List each binary and its target
in the release manifest. Mark every build without a hardware run **Untested**
in both the manifest and setup. For tested builds, give the actual result,
device, driver, runtime and operations exercised. Keep failures visible.

The setup script should identify GPUs on the host, check which devices and
runtimes the container can access, and offer a test for every available
device and build combination. Include untested builds in that choice. If a
path cannot run, show the reason. Report the requested and actual device
and backend. A CPU fallback counts as a CPU run. Show local test results
separately from the evidence shipped with the release.

**Planned laptop tests.** Two additional laptops with integrated graphics
are available for the Docker trial. Both are thought to use Intel graphics.
Confirm the vendor and model on each machine during setup. On each laptop,
compare host detection with container access, try each available GPU path
and record which device actually executes the study.

### Device detection and study execution

**Release goal following the [GPU question on #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8229537313).**
Use one study, one save format and the same [Taichi kernel definitions](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/field/composed_kernels.cpp#L532-L540)
on every capable target. Let the runtime select the device and Taichi compile
for it. A device probe diagnoses availability. To verify study execution,
load the supplied data and advance it on the selected device.

The [Taichi build options](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/taichi/cmake/TaichiCore.cmake#L1-L10)
include AMDGPU, Vulkan and OpenGL. At [#656](https://github.com/Human-Cognome-Project/human-cognome-project/pull/656) the [HCP selector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/engine/runtime.cpp#L44-L46)
chooses x64 or CUDA. For eligible studies the [composed owner](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/assembly/composed_snode.cpp#L203-L215)
checks the [runtime architecture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/src/engine/runtime.h#L47-L59) against the request.
The [operator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/tools/viewport/native/composed_study.cpp#L163-L191) reports that backend in each observed frame
and the bound CUDA device on creation.

Record the binary target and build result, host and container visibility,
device probe result and completed study tick separately. For example, a laptop
may expose a GPU to a container and pass its device test while the selected
study runs on CPU. Show both results. Keep missing hardware, failed tests
and a missing HCP execution path distinct.

**[Local result on #656](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/tests/snode_comparison/composed-roundtrip.txt#L4-L47).** The original CPU save resumed
on the RTX 3060 with driver 617.14 and compute capability 8.6. CUDA advanced
and saved the expanded study. A CPU-only build reopened that save, advanced,
refolded and advanced again. The [guarded replay](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/tests/snode_comparison/composed-roundtrip.sh#L24-L73)
verified the same path with prepared submission trapped. Hiding the GPU
caused refusal. The [review](../snode-realignment-plan.md#shared-study-and-portability-check)
separates this evidence from hosted tests and the pending Docker checks.

Report the first concrete failure with the device, backend, operation and
smallest input. For instance, the [span calculation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/src/field/composed_kernels.cpp#L135-L164)
uses double precision even with FP32 positions. On Vulkan, the fork
[checks the device feature](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/taichi/taichi/rhi/vulkan/vulkan_device_creator.cpp#L634-L637)
and [checks FP64 during compilation](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/taichi/taichi/codegen/spirv/spirv_ir_builder.cpp#L297-L300).
Check the actual device before drawing conclusions about either laptop.

### Ubuntu image targets

Ship at least one runnable application image. Prefer two Ubuntu builds.

| Ubuntu target | Intended use | Evidence to collect |
| --- | --- | --- |
| 24.04.4 | General release | Verify setup, launch and restart on each backend listed as supported. |
| 22.04.4 | Legacy CUDA compatibility, targeting the GTX 1070 and older GPUs | Test the GTX 1070 on the packaged path. Investigate the GTX 750 Ti separately and record any card-specific limits. |

The older build is intended to extend hardware coverage. List support by tested
GPU, host driver, applicable runtime version and actual execution backend. The [earlier GTX
1070 tests](https://github.com/Human-Cognome-Project/human-cognome-project/pull/196) cover a different path. The [local RTX 3060 result](https://github.com/Human-Cognome-Project/human-cognome-project/blob/5cb60c93f58e1405221268ae94613ff1110cfd41/engine/tests/snode_comparison/COMPOSED-CUDA.md)
covers an unpackaged build. Test each release image separately.
Apply the [publication update requirements](#security-updates-before-publication)
to both Ubuntu targets and the database image.

## Security updates before publication

Patrick confirmed on 2026-11-09 that published Docker images must include
available applicable security fixes, including Ubuntu 24.04 updates where that
distribution is used. Refresh builder and runtime bases and installed packages
before each release; updating the development machine alone does not update an
image. Apply the same requirement to the separate PostgreSQL service image.

Select a current patched base, then record its digest and the resulting package
inventory with the release's source/image identities. Deliberately refresh pinned
digests when fixes arrive; rebuilding an old digest or reusing stale package layers
does not establish current patch coverage. Follow [Docker's build guidance](https://docs.docker.com/build/building/best-practices/)
for refreshing bases and package layers. Check applicable vendor advisories and
scan final images; record the date, findings and fixes. Unresolved findings need
an explicit reviewed disposition, not a claim that an image is vulnerability-free.

Validate supported operations/backends on the patched release images before
publication and retain the results. Preserve PostgreSQL data and fixture identities
during service-image updates. Host/WSL kernel maintenance remains a separate
deployment responsibility; image updates do not establish host patch status.

