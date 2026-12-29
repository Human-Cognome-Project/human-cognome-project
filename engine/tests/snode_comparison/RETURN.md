# Can a child keep its existing claim for one tick?

**Yes, in the six-body example.** With all six bodies exposed the native
solver reproduced the [scalar result](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8067568439)
in one pass. The next tick moved the child. The
[#626 control](https://github.com/Human-Cognome-Project/human-cognome-project/commit/0c910c66415a2dec80180d15c70e62b30b9b0a61)
remains the default. This is a Phase 4 comparison for review.

## What changes

With `HCP_SPAN_RETAIN=1` in the span study, [try_return](span_native.inc)
runs only when a child currently holding a reservation would lose it
during a tick. It temporarily removes that one claim in solve scratch.
The same `reserve` search tests the revised request against every other
established span, including the continuous contact and rounded publication.
The trial has its own failure flag. It restores the reservation and its
original centre before any other body can search.

Only a successful first fit at the original published XYZ keeps the
child stationary. A miss or failure triggers the existing reclassification
and rebuild. The pass limit stays at 48. The solve starts each tick
with a new classification. There is no retention bit in the study
or checkpoint. The two diagnostic counts include searches in passes
that are subsequently discarded.

## Two exposed ticks

The [starting state](SPAN.md#alternating-claims-and-recovery) has fresh
history, zero Y and Z, and X values 0, 1, −19, 7, −30.5 and 80 for
7, 7/0, 7/0/1, 9, 11 and 13. See the last section of the
[native trace](span-claims.txt) for both ticks. Claims print in
priority order. The blocker shown is the last one encountered.

| Body | Tick 1 raw X | Accepted X | Obstruction | Tick 2 accepted X |
|---|---:|---:|---|---:|
| 7 | 1 | 0.75 | 7/0 | 0.399326622 |
| 7/0 | 0.75 | 1 | 7 | 3.4665823 |
| 7/0/1 | −4.39999962 | −4.39999962 | none | 1.46324921 |
| 9 | 0.523809433 | 1.25 | 7 then 7/0 | 0.649326682 |
| 11 | −3.5 | −3.5 | none | 0.098484993 |
| 13 | 80 | 80 | none | 80 |

7/0 receives the fitted +0.75 once. Its raw request is
`1 + (−1 + 0.75) = 0.75`. Toward the carried start at 1.75, the
first clear point against 7 is exactly 1. The child passes zero net
motion to 7/0/1. Body 9 first encounters 7 at its request, then 7/0
at X = 1. Both contacts in the final chain have zero surface gap.
All 15 pair gaps are nonnegative. There were zero self-hits.

The first tick commits once. Six bodies were evaluated and all except
13 remain pending. The accepted relative change for 7/0's self row
(weight 2/2) is `(−4.39999962 − 1) − (−19 − 1) = 14.6000004`.
[check_tick](cover_study.inc) reconstructs the next raw request from
the prior weighted rows and one parent shift. It also checks history,
dispatch, dirty fields and wakes. The retreat adds no separate term.

Tick 2 needs no trial. With carry −0.350673378 the child's free raw
request 3.46658254 publishes at 3.4665823. Its child receives
+2.4665823. Body 9 registers two hits against 7. The minimum gap is
5.96046448e−8. Five bodies remain pending. Selective dispatch visits
five and all-loaded visits six. The two ticks record 29 then 31 wake
attempts, three queued lanes and two history updates apiece.

## Paired checks

[span-study.sh](span-study.sh) pairs stable and local layouts with
selective and all-loaded scheduling on bulk and direct CPU with one
and two workers and actual CUDA with two host workers. Each of the
20 configurations uses fresh processes for the two rules.

* The control still refuses twice after 48 passes each, with an
  observation between attempts. Both refusals and the observation
  preserve tick 0, generation 1, all six pending bodies, nine field
  claims, history and four queued lanes. Folding 7 permits one tick.
  The candidate folds from the same initial state in a separate run.
* The four paired cases agree on poses and field centres in all 80
  comparisons. In `moves` the extra search finds a free request at
  1.75. The child gives up X = 2 and moves in the rebuilt pass.
  `holds` also takes two passes. Neither `holds`, `nearby` nor the
  folded case needs an extra search. The latter two take one pass.
* In each configuration the exposed case adds one matching search
  and `moves` adds one miss. No other trials occurred. The 17/23
  ordering checks passed in both directions. The 70 layout and 70
  scheduling comparisons agreed on poses and centres. All 40 ordinary
  V5 boundaries and eight operator boundaries passed. Subsequent
  motion after restoring fresh local history can still diverge.
* In each [uninterrupted run](span-continue.sh) the two rules agreed
  through 38 ticks, including the 215 hits by 9 against 7/0/1 on tick
  22. The separate `plain` run disables placement.

## Cost

First solve after a tick request, median milliseconds over the four
layout and scheduling combinations per backend. The first two
columns time different outcomes of the same exposed request. The
last two time the same successful movement with and without a trial.
They include solve synchronization and diagnostic transport.

| Backend | Refuse (48 passes) | Retain (1 pass) | moves control | moves with trial |
|---|---:|---:|---:|---:|
| bulk1 | 0.0683 | 0.0641 | 0.0669 | 0.0859 |
| bulk2 | 0.0872 | 0.0663 | 0.0687 | 0.0708 |
| direct1 | 0.0432 | 0.0424 | 0.0373 | 0.0419 |
| direct2 | 0.0563 | 0.0463 | 0.0332 | 0.0314 |
| cuda2 | 0.9052 | 0.2438 | 0.2947 | 0.2460 |

[Matched 38-tick runs](return-costs.csv) use local layout and selective
scheduling. Each pair below gives control / candidate. Tick medians
exclude the first tick. Solve medians cover all ticks. Common kernel
compilation is per process. RSS includes the runtime and compiler.

| Backend | Tick ms | Solve ms | Common compile ms | Peak RSS KiB |
|---|---:|---:|---:|---:|
| bulk1 | 0.2187 / 0.2187 | 0.0409 / 0.0405 | 560.2 / 639.7 | 108236 / 109360 |
| bulk2 | 0.2010 / 0.1863 | 0.0435 / 0.0405 | 565.1 / 645.2 | 108408 / 110936 |
| direct1 | 0.1941 / 0.1998 | 0.0278 / 0.0285 | 561.5 / 641.3 | 107360 / 109260 |
| direct2 | 0.1801 / 0.1771 | 0.0212 / 0.0179 | 556.9 / 631.6 | 106468 / 108824 |
| cuda2 | 0.6314 / 0.5931 | 0.3147 / 0.2997 | 435.0 / 507.2 | 265300 / 267432 |

In these pairs the proposal added 72–80 ms to common compilation and
1,124–2,528 KiB to process peak RSS. There were no extra launches,
synchronizations or persistent cells. Local cells still occupy 18,424
bytes and stable cells 20,728. Two counters add eight diagnostic
bytes per solve. Bulk and CUDA read back 1,744 instead of 1,736 bytes
per ordinary tick, or 3,280 instead of 3,272 with the alternating
pass trace. Direct uses external arrays. VRAM was not measured.

No trial fired in these 38-tick pairs. Each run had 342 claims, 196
retreats and 1,802 wake attempts. Tick time includes host verification,
logging and acceptance. These short samples on one host include
timing noise. Some early bulk1 cases overlapped scoped CPU checks.
The differences do not establish a speedup.

## Reproduce

Use the [same builds, source pins and seeded private fixture](SPAN.md#reproduce).
Export `HCP_SPAN_RETAIN=1` before running that matrix in a fresh directory.
The scripts unset the switch for the paired controls. Run these additional
checks from the matrix directory.

```bash
awk -F, '$3!=-1 || $4!=-1 {exit 1} END{if(NR!=80) exit 1}' {bulk1,bulk2,direct1,direct2,cuda2}/*.pair
gawk -f "$comparison/span-costs.awk" {bulk1,bulk2,direct1,direct2,cuda2}/local-selective.{control,live}
gawk '
BEGINFILE {split(FILENAME,part,"/"); step=0}
/^request tick$/ {step=1}
step && /^fit / {
  kind=substr(part[2],index(part[2],".")+1)
  key=part[1] " " kind
  sample[key][FILENAME]=substr($2,4)+0
  nextfile
}
END {
  for (key in sample) {
    if (asort(sample[key],a)!=4) exit 1
    print key,(a[2]+a[3])/2
  }
}' {bulk1,bulk2,direct1,direct2,cuda2}/{stable,local}-{selective,all}.{control.alternate,return,control.moves,moves} | sort
```

For just the two exposed attempts and their control, use the seeded
environment and a fresh process per rule.

```bash
(
  source "$CPU/engine-env.sh"
  export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
  export HCP_PUBLICATION=local HCP_SPAN=1 HCP_SPAN_CHILD=alternate
  unset HCP_SPAN_RETAIN HCP_CONTINUITY HCP_STUDY HCP_REVERSE_SOURCES
  unset HCP_SHARED_FIELD HCP_NESTED_START HCP_RESPONSE_CASE HCP_SPAN_PROBES HCP_RIGID_CONTROL
  run=("$CPU/snode_cost" 1 exchange bulk selective save unused full)
  printf '%s\n' tick observe tick 'select 7' tick | "${run[@]}"
  printf '%s\n' tick tick | HCP_SPAN_RETAIN=1 "${run[@]}"
)
```

No counterexample appeared in this matrix. The test covers the declared
spheres and recorded exposures only. It does not establish convergence
for other arrangements. No GPU worker sweep, extended shapes, production
population or changes to shared APIs, Warm or ordinary V5 were attempted.
