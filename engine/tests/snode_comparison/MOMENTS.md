# Phase 4 · One weighted vector per occurrence and field

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7961539929) · [#606 control](INVARIANTS.md) ·
[Native comparison at #607](https://github.com/Human-Cognome-Project/human-cognome-project/blob/35318c75bb8e66948826ea5a0b692af5bdb18e38/engine/tests/snode_comparison/composition.inc) · [IR and CUDA resources](moment-resources.csv) ·
[Audited stages](moment-stages.csv) · [Serial comparisons](moment-paired.csv)

See the [selective comparison](DELTAS.md) for the follow-up with
the fully loaded walk as the control.

The full large case still evaluates 3,254,983 source vectors. It publishes
108,731 combined vectors, or **326,193 shared scalar additions per tick**
against 9,764,949 in #606. All 10,240 occurrences keep independent poses
and sums. The counts refer to the fully exposed Warm experiment.

## Where the sum lives

On definition arrival, `Walk::advance` uses the exact credit list to
allocate three zeroed FP32 scalars per contributing field **inside**
the outer occurrence loop. A generator-side map connects each emitted
source site to those locals. There is no field lookup in the generated
loop. Grouped bodies still use #606's direct tree and row reads, compact
repeated offsets and compiled response totals.

For each contributing ordinal, the worker reads the original unsigned
share, converts it to FP32 and adds the share times the completed trial
position on each axis. The Warm binding already accounts for overlapping
paths. Contextual reads alone have no deposit. After the last body group,
`Walk::publish` adds each local triple to the shared moment, including
zero triples. The same code runs on initialization and moving ticks.
All walks consume the preceding centres. Only the final helper divides
by persistent field mass and clears the moments. No local normalization
or new position rounding is involved.

| Population | Bodies | Source vectors | Combined vectors | Scalar adds, #606 → local |
|---|---:|---:|---:|---:|
| One mixed 65-child occurrence | 102 | 332 | 11 | 996 → 33 |
| Full mixed | 13,284 | 42,151 | 3,179 | 126,453 → 9,537 |
| Full large | 1,000,180 | 3,254,983 | 108,731 | 9,764,949 → 326,193 |
| Full deep | 493 | 1,557 | 340 | 4,671 → 1,020 |
| After adding 120 parents of 65 E | 39,321 | 125,545 | 1,397 | 376,635 → 4,191 |
| After adding 16 parents of 513 E | 41,073 | 131,389 | 209 | 394,167 → 627 |

The 9,800 mixed parents alone supply 107,800 of the large run's
publications. The initial seven leaves, two E, four smaller parents
and 427 additional A supply 15 + 18 + 44 + 854. The 10,683 pairs
with a single source in that full run also publish once.

## Generated sites and actual executions

The mixed 65-child walk has 24 source sites in loops. In the generated
Taichi IR the 72 shared XYZ atomic sites became 33, all outside those
inner loops. Each receives a local load. The 24 guarded source counter
sites remain. For example, in the CUDA input IR for field 0, the local
X sum at `$59810` receives updates from two sites. The same value
supplies the shared add and the diagnostic record.

```text
$61127 = local load [$59810]
$61129 = global load $61128
$61130 = mul $61103 $61129
$61131 = add $61127 $61130
$61132 : local store [$59810 <- $61131]
...
$64739 = local load [$59810]
<i32> $64740 = const 0
<f32> $64741 = global ptr [S29place<f32>], index [$64740] activate=true
$64742 = atomic add($64741, $64739)
...
$64783 = reinterpret_cast_bits<u32> $64739
```

These are static sites before backend optimization. For dynamic counts
the checked walk increments one private counter per compact member and
destination and records its lane, field and actual XYZ operands. The
source counters still count original visits. Scalar counts are three
times witnessed vector publications. None of these are hardware
instruction counts.

### Independent checks

After each edit the driver times the original initialization protocol
with source counts enabled. It then replays initialization on the same
poses and audits the replay and two consecutive moving ticks. No pair
records, source counts, tracing or transfers run during the 15 timed
advances. Each audited pair uses five 64-bit words in the diagnostic
buffer. At large full occupancy this adds 4,349,240 host bytes across
all definitions, plus one definition's device audit buffer at a time.
Host records are released before timing.

The checker reads the compact member list and verifies live IDs and
unique lanes. From observed published positions it independently
groups the original expanded source rows by field for each occurrence.
Every expected pair must have exactly one record with the right lane
and field. Each axis is compared with a double-precision sum within
`(visits + 2) × FP32 epsilon × sum(abs(weighted terms))`. The global
check still recomputes masses, visits and centres from all original
rows. Motion, parent carry, local means, self history and final position
rounding are checked using the actual preceding centres. Regrouping
FP32 additions can change low bits. Exact identity across schedules
is not assumed.

* In the 16-E control, 255 source vectors give 159 publications,
  including 95 single-source pairs. In lane 16, B and C contribute
  3 × (−2) and 1 × 6 to G on Y. The four exactly cancelled axes in
  this stage count only sums of nonzero opposing terms.
* The second control admits 14 copies of [A, 17 C, A]. Lane 20 puts
  its two A bodies at (4, −5, −14) and (−4, 5, 14). Their shares of
  two cancel on all three axes for both the A definition and F.
  The stage has 827 visits, 113 publications and 12 cancelled axes.
  The zero sums pass the same one-publication check as every other pair.

### Live controls

In the full mixed population, E → B → E at lane 7 produced
3,179 → 3,173 → 3,179 publications. F mass went
22,064 → 22,059 → 22,064 and G went 13,568 → 13,567 → 13,568.
D retained mass 5 until its own last exit. It left a zero centre
and no publication, then returned with a fresh ID. Every stage checks
for stale contributions and mass writes between edits. Failed body
and lane claims, stale retirement and refused definitions preserved
the previous live state.

At 8,192 IDs and 256 trees the 200th definition joined the existing
Program. Its handle had 21 launches after admission and the first
four had 3,745 each. This includes one extra audit replay per active
stage compared with #606. D's handle held at 3,802 while D was absent
and advanced to 3,821 on re-entry. There were still 204 compiler calls
including four helpers. The default ID budget stopped at 197 definitions.
The separate 66-ID and six-tree runs stopped at six and five respectively.

## Storage and CUDA kernel resources

A worker logically holds 12 bytes of FP32 sums per distinct destination.
The field budget, number of copies, and number of ordinals sharing
that destination do not multiply this per-worker storage. There is
no persistent moment table for the occurrences. The large arena still
uses 73,978,880 bytes and the seven mixed trees use 3,232 bytes.
The compiler map exists only while generating a walk. The host
definition gains an audit vector header, with no payload across timed
windows. Serialized code includes the guarded diagnostics.

| Walk | Sources | Fields | Local sums, bytes | Registers/thread, #606 → local | Local bytes/thread, #606 → local |
|---|---:|---:|---:|---:|---:|
| E | 15 | 9 | 108 | 72 → 80 | 0 → 0 |
| Mixed 17 | 121 | 11 | 132 | 165 → 165 | 32 → 32 |
| Mixed 65 | 332 | 11 | 132 | 88 → 128 | 0 → 32 |
| Deep | 268 | 13 | 156 | 167 → 213 | 32 → 32 |
| 9 E | 145 | 11 | 132 | 80 → 124 | 0 → 0 |
| 65 E | 1,041 | 11 | 132 | 88 → 126 | 0 → 0 |
| 513 E | 8,209 | 11 | 132 | 80 → 126 | 0 → 0 |

The CUDA driver reports resources for the complete range task with
128 threads per block. Register demand rose most on the deep and
513-E walks. Local memory includes any compiler stack allocation.
These attributes cannot isolate spills or measure executed spill
loads and stores. CPU register allocation was not measured.

## Matched costs

The primary matrix ran alongside local checks. The following timings
come from a separate serial pass after those checks finished. Each
backend ran one pair of processes per input, #606 first. All times are
local milliseconds. A tick is the median of three five-tick means
with one synchronization per tick. Both versions launched one walk
per occupied definition plus finish. The repeated cases use the stage
immediately after adding their parent. Compare within each row because
the number and size of copies differ.

| Population | CPU 1 worker | CPU 2 workers | RTX 3060 |
|---|---:|---:|---:|
| Full large | 60.582 → 18.613 | 80.364 → 12.473 | 9.237 → 3.274 |
| Full mixed | 1.055 → 0.469 | 1.043 → 0.463 | 1.084 → 0.724 |
| Full deep | 0.283 → 0.262 | 0.218 → 0.217 | 3.746 → 1.871 |
| 9 E | 0.231 → 0.220 | 0.216 → 0.164 | 0.309 → 0.247 |
| 65 E | 2.586 → 0.869 | 2.536 → 0.789 | 2.523 → 6.515 |
| 513 E | 2.628 → 0.849 | 2.522 → 0.760 | 11.539 → 6.055 |

The large tick took 69% less time on one CPU worker, 84% less on
two workers and 65% less on CUDA. The small deep CPU case barely
changed with two workers. The largest repeated parent improved on
all three backends. The 65-E CUDA case regressed immediately after
admission.

### CUDA follow-up on 65 E

The [first comparison and two additional pairs](moment-repeat.csv)
preserve this regression. Repeat the CUDA `repeat` input with the
local version first for pair 2 and #606 first for pair 3. Take the
same measurements at each stage without selecting the fastest
interval.

| Pair | After admission, #606 → local | After filling lanes | After E → B |
|---|---:|---:|---:|
| 1 | 2.523 → 6.515 | 2.609 → 5.477 | 2.600 → 1.550 |
| 2 | 2.513 → 8.598 | 2.513 → 1.538 | 2.600 → 1.513 |
| 3 | 2.648 → 9.583 | 2.656 → 1.627 | 2.705 → 1.594 |

The separate [100-tick check](moment-windows.csv) asks whether a
slow interval ends without a membership change. For this diagnostic
only, use detached copies of each ordinary source. In `StudyOwner::stage`
after the original three five-tick samples and before reading the end
events, insert the following code. Change the expected launch multiplier
and synchronization count from 15 to 100 for pin6 alone. Keep `times`
unchanged for the original median.

```cpp
    if (label=="pin6") {
      std::vector<double> windows(times.begin(),times.end());
      for (int n=0;n<17;++n)
        windows.push_back(milliseconds([&]{for (int j=0;j<5;++j) tick(false,false);})/5);
      std::cerr<<"windows";
      for (auto t:windows) std::cerr<<" "<<t;
      std::cerr<<"\n";
    }
```

Run the same CUDA repeat input on the diagnostic #606 binary, the
diagnostic local binary twice, the ordinary local binary and then
the diagnostic local binary again. Each starts a new process.
The CSV lists consecutive five-tick means for the 133 live copies
at pin6, before any further edits.

The first two local diagnostics had initial medians of 1.51 and
1.54 ms. The intervening ordinary binary measured
6.89 ms. The third diagnostic started at 6.74 ms. In that run
the first four windows averaged 6.51–6.83 ms per tick, windows
5–14 took 4.24–5.27 ms and the last four took 1.52–1.57 ms.
The #606 diagnostic ranged from 2.30 to 2.72 ms. These runs
show the slowdown can clear without another edit. They do not
establish its cause or guarantee that it clears on a schedule.

### One-time compilation and installation

The seven walks in the large input have the following cumulative costs.
Build includes generation and compilation. Install includes registration,
transfers and readback. Separate Warm binding, routing and tree setup
times are in the CSV. These totals exclude the four shared helpers and
serialization time.

| Backend | Build | Install | Serialized bytes |
|---|---:|---:|---:|
| CPU 1 | 9781 → 11439 | 333 → 359 | 698000 → 786277 |
| CPU 2 | 9747 → 11436 | 318 → 365 | 699319 → 787538 |
| RTX 3060 | 10235 → 12566 | 775 → 811 | 1435833 → 1568603 |

As an estimate, divide the extra build and install time by the
full large tick saving. This gives about 40 full ticks on one CPU
worker, 26 on two and 397 on the RTX 3060. This projection assumes
the same population and timings throughout. It omits the different
costs of edits, initialization, diagnostics and earlier smaller stages.

### Admission and initialization

This edit adds 9,800 mixed parents before the final fill. Both versions
change 11 masses in one 88-byte upload. The initial pass still counts
each original source with an audit-only atomic and computes moving
moments. Its cost includes that counter overhead. The subsequent
diagnostic replay is excluded.

| Backend | Edit | Mass publication | Compact | Initialize |
|---|---:|---:|---:|---:|
| CPU 1 | 8.393 → 8.538 | 0.079 → 0.079 | 0.097 → 0.101 | 66.555 → 22.463 |
| CPU 2 | 5.479 → 6.067 | 0.074 → 0.152 | 0.249 → 0.209 | 65.092 → 35.758 |
| RTX 3060 | 19.733 → 18.480 | 0.243 → 0.136 | 0.200 → 0.180 | 76.343 → 28.397 |

The [serial CSV](moment-paired.csv) gives each selected stage's costs.
`invariant` denotes #606 and `local` denotes this change. In #606
the number of publications equals the source count. The build columns
describe the most recently installed definition through that stage,
and the columns starting with `sum_` cover the roster through that
definition. Timings include guarded diagnostic code in both versions.
One pair per input cannot resolve small differences or establish a
general throughput guarantee.

## Reproduce

Start at #606 `a9b8bf06f5bf9563ca01b9ad0116a7911b88f505` and build
that comparison and this one in separate clean directories. Use
the [#606 commands and inputs](INVARIANTS.md#reproduce), including
#586 geometry at `b689eb9f7526761b42d061f950d49244d478551f`,
Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`,
Release Clang/LLVM 15 and FP contraction off. The experiment uses
Linux x64 with the WSL CUDA driver on the library path. The GPU runs
must print `arena cuda=1`. A fallback to x64 fails the backend check.

Add these inputs after creating `$out` and run the two comparisons
inside the per-configuration subshell after defining `run_comparison`.

```bash
printf '16 0 4 0 1 0 2\n' > "$out/cancel"
{
  printf '14 -1 19 0'
  for ((j=0;j<17;j++)); do printf ' 2'; done
  printf ' 0\n'
} > "$out/zero"
for case_name in cancel zero; do
  run_comparison compose 64 4096 128 < "$out/$case_name" > "$out/$config-$case_name.txt"
  grep '^stage pin4 ' "$out/$config-$case_name.txt"
done
```

For the serial pairs run large, mix, deep, repeat and extended in
that order for CPU 1, CPU 2 and CUDA 2. For each input run #606 then
the local-sum variant. Use the matching binary and environment for
each invocation. Compare the following lines with `cmp` for each
shared input, leaving the timing lines out.

```bash
grep -E '^(trace|use|extra|loads|mass|divisors) ' "$out/$config-$case_name.txt"
```

### IR and driver checks

Only for separate diagnostic runs, use the
[IR dump in Writer::build](INVARIANTS.md#reproduce) on both
versions. Keep `reuse.cpp`, `traversal.inc` and `composition.inc`
together in each copy. In `compose_walk_<pin>.tir` follow each
`atomic add` pointer to S29, S30 or S31 for XYZ and S35 for the
source counter. Count the XYZ operands supplied by a local load.

With the static CUDA build, find the launch symbol in the unstripped
executable with `nm "$GPU_BUILD/snode_cost" | awk '/CUDAContext6launch/{print $3}'`.
In the snippet below replace SYMBOL with that mangled name and append
the result to the diagnostic copy of `reuse.cpp`. Use the same compile
and link commands as `ninja -C "$GPU_BUILD" -t commands snode_cost`,
adding `-Wl,--wrap=SYMBOL` with the same substitution to the final
link. Run mix, deep, repeat and extended in separate directories.
Keep the first resource line for each `compose_walk` range task.
Exclude the serial setup task.

```cpp
#include "taichi/rhi/cuda/cuda_context.h"
using namespace taichi::lang;
using LaunchArgs=const std::vector<void *> &;
using LaunchSizes=const std::vector<int> &;
extern "C" void __real_SYMBOL(
  CUDAContext *,void *,const std::string &,LaunchArgs,LaunchSizes,unsigned,unsigned,std::size_t);
extern "C" void __wrap_SYMBOL(
  CUDAContext *self,void *fn,const std::string &name,LaunchArgs args,LaunchSizes sizes,
  unsigned grid,unsigned block,std::size_t shared) {
  static std::set<std::string> seen;
  if (seen.insert(name).second) {
    auto &driver=CUDADriver::get_instance();
    int regs=0,local_bytes=0;
    driver.kernel_get_attribute(&regs,CUfunction_attribute::CU_FUNC_ATTRIBUTE_NUM_REGS,fn);
    driver.kernel_get_attribute(&local_bytes,CUfunction_attribute::CU_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES,fn);
    std::cerr<<"resource "<<name<<" "<<regs<<" "<<local_bytes<<" "<<block<<std::endl;
  }
  __real_SYMBOL(self,fn,name,args,sizes,grid,block,shared);
}
```

The diagnostic builds reproduced the same read, mass and divisor
traces. Timings use the ordinary binaries without the wrapper or IR dump.

## Validation scope

All 36 primary runs passed, covering 1,374 definition builds and 1,446
stages. Across the three audited passes per stage, 8,680,158 individual
occurrence and field records were verified. The [stage CSV](moment-stages.csv)
retains 99 selected stages. `xyz` counts original source vectors,
`vectors` counts checked publications per pass and `singles` counts
those with one source. The three handle columns contain the handle
and cumulative launches for A, D and the newest definition. The driver
checks every handle. The CSVs use driver print precision. Validation
uses the native data before printing.

The constituent read, share, divisor and mass-change traces matched
#606 byte for byte on the ten shared inputs. All twelve inputs agreed
across CPU 1, CPU 2 and actual CUDA on those traces. The pool controls
and 65 paired CUDA frames per mode passed, as did the ten repository
smoke programs and targeted CPU engine checks for startup, capacity,
strict math, placement math and live hierarchy placement capacity.
Taichi reported offline cache lock warnings. The initial sandbox GPU
probe failed the backend check. All CUDA results above use the WSL
driver on the RTX 3060.

This remains a fully exposed synthetic comparison. It changes no
production path or restart policy. Phase 5 remains on hold.
