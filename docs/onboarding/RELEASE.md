# Local study and release intent

The [positive retained CPU preset](../../engine/docs/RETAINED-POSITIVE-CAPTURE.md) is an executable example for a release manifest. Record source pins, backend, chosen comparisons and store identities for that run.

Read for study design, observation or packaging work. [Choose another path](README.md).

## Intended local study and release

The purpose is to observe mathematically derived organization and its changes
when new language material is added. Small letter universes need not crystallize
or reach exact stillness. Report motion and shapes separately from invariant
failures; do not inject language-family clustering as an expected answer.
Earlier max-tick observations do not establish a runtime timeout or large-scale
performance. More bodies/fields may amortize overhead; measure before claiming it.

Local development uses the native build and NAS PostgreSQL; secrets stay outside
Git. The release snapshot means a **ready-to-load-and-run Docker setup**:
application image(s), separate retained-fixture PostgreSQL service, commands,
notation and source/image/fixture identities. Prior model states are optional.
Choose CPU/GPU image separation during packaging. Use
`docker/snapshots/<date>-<source-revision>/` for release bundles with appropriate
large-artifact handling. A command-line operator or coding agent can drive it;
a new GUI is not required. The bounded letter-physics mini-release must state
supported operations and backends and does not imply completion of #156/#145.

## Downloadable PoC and setup

**Release goal · 30 December 2026.** A user downloads a complete, prebuilt Docker
bundle, runs the supplied setup script and starts the PoC. Include the application,
the separate PostgreSQL service, the study data and the launch configuration.
The first run should require no source checkout, compilation, manual database
restore, hand editing of configuration or prior study state.

The setup script should check prerequisites and available resources, offer
defaults and let the user adjust them. Examples include CPU workers, memory,
storage and GPU selection. Offer [local GPU tests](#gpu-binaries-and-local-tests).
Show the selected backend and
resource allocation, save the configuration, initialize the supplied study on
first use and provide a simple way to launch it again. If a prerequisite is
missing, explain the next step. Preserve existing study data on a repeat run.

**Release check.** Starting on a clean machine with the documented prerequisites,
use only the download and setup script. Confirm that the study runs, shows the
active backend and can be stopped and relaunched with the saved configuration.
Repeat with an adjusted resource selection. The current multilingual runs test
assembly and execution. The choice of what the PoC presents and how it presents
it remains open.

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

**[Integrated-GPU release question](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8229537313).** For the first Ubuntu bundle I recommend shipping every standard build and offering a local device test wherever possible. If HCP cannot select that backend for the study, say **Study unavailable** and explain why. Keep **Untested** for builds without hardware evidence. A device test alone cannot establish that HCP executed a study tick. Record the actual device and backend for that separately. CPU fallback counts as CPU. Keep packaging separate from the current data work.

The [Taichi build options](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/taichi/cmake/TaichiCore.cmake#L1-L10)
include AMDGPU, Vulkan and OpenGL. At [#654](https://github.com/Human-Cognome-Project/human-cognome-project/pull/654) the [HCP selector](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/src/engine/runtime.cpp#L44-L46)
chooses x64 or CUDA. The [ordinary composed operator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/letter_capture.cpp#L183-L186)
and [owner](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/src/assembly/composed_snode.cpp#L203-L206) both exclude CUDA.
The [frame writer](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/tools/viewport/native/composed_study.cpp#L53-L58) currently assigns
`native_cpu` directly. For a new execution path, report the [runtime architecture](https://github.com/Human-Cognome-Project/human-cognome-project/blob/8e20932e119e7face30f828bff4d76b7de548d4d/engine/src/engine/runtime.h#L47-L59) and actual device.

Record the binary target and build result, host and container visibility,
device probe result and completed study tick separately. For example, a laptop
may expose a GPU to a container and pass its device test while the selected
study runs on CPU. Show both results. Keep missing hardware, failed tests
and a missing HCP execution path distinct.

### Ubuntu image targets

Ship at least one runnable application image. Prefer two Ubuntu builds.

| Ubuntu target | Intended use | Evidence to collect |
| --- | --- | --- |
| 24.04.4 | General release | Verify setup, launch and restart on each backend listed as supported. |
| 22.04.4 | Legacy CUDA compatibility, targeting the GTX 1070 and older GPUs | Test the GTX 1070 on the packaged path. Investigate the GTX 750 Ti separately and record any card-specific limits. |

The older build is intended to extend hardware coverage. List support by tested
GPU, host driver, applicable runtime version and actual execution backend. The [earlier GTX
1070 tests](https://github.com/Human-Cognome-Project/human-cognome-project/pull/196) cover a different path. The [current composed
operator](https://github.com/Human-Cognome-Project/human-cognome-project/blob/df030eb828df97e1c89f60c6bd50dc1c06645b2e/tools/viewport/native/letter_capture.cpp#L183-L187)
requires CPU for eligible studies. CUDA support on the packaged PoC remains to
be demonstrated. Apply the [publication update requirements](#security-updates-before-publication)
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

