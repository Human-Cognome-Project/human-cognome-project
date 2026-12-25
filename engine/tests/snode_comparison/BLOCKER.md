# Can a parent keep its first fit when its child moves?

**In the second-blocker example, yes.** Replacing the child's span and
replaying the parent gives the same first clear X = 0.5. All six bodies
stay exposed. The tick commits on pass three and the next tick advances
without replacement. This is a [Phase 4 comparison](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8068292852)
from [#627](https://github.com/Human-Cognome-Project/human-cognome-project/commit/c0a2043cb31fd1e25e8d4e1017ba173352c1188e).
The priority decision remains open. The [changed-fit refusal test](REPLAY.md)
exercises the same guard with one and two earlier movers.

## Three rules

* With both switches unset the [default](SPAN.md) rebuilds whenever
  a stationary classification changes.
* `HCP_SPAN_RETAIN=1` runs the [#627 trial](RETURN.md). Only a first
  fit back at the original published XYZ keeps the reservation.
* `HCP_SPAN_REPLACE=1` includes that trial. On a repeated cycle it
  also tests a different first fit in place of the old reservation.

[Native detection and replay](span_native.inc) use solve-local state.
One flip ends each rebuilding pass. Two consecutive flips of the same
slot restore the full starting classification, since every other
classification is unchanged. On the next held pass, the same child
must again request a move with the same raw XYZ as on the first held
pass. A successful trial at a different centre can now stand provisionally.
The rule uses no body names, fixture slots or test coordinates.

The trial excludes only the child's own reservation. It already has
the ordinary first clear published result against all other stationary
claims and earlier fits. Leave that result in scratch and replay the
earlier movers in slot order against it. Hide their mover claims until
their respective turns. Stationary bodies, including sleeping bodies
later in the roster, stay reserved. If an earlier child had itself
fitted back to its original position, replay that search as well.
A failed replay or a change in any earlier published XYZ refuses the
tick before acceptance. Only a validated replacement reaches later
movers. The 48-pass bound and the existing publication rule still apply.
No cycle history survives the solve.

## Boundary and adjacent centres

Fresh base rows, zero history and Y = Z = 0. In order 7, 7/0, 7/0/1,
9, 11 and 13 the initial X values are 0, 1.125, −14.625, 6.5,
−30.875 and the value in the first column. Only 13 varies. The first
three results describe the first held pass. The last three columns
count passes on the first attempted tick. Refusal occurs at 48.

| X of 13 | Parent fit | Child raw X | Trial X | Default | Retain | Replace |
|---:|---:|---:|---:|---:|---:|---:|
| 0.75 − 2⁻²³ | 0.499999881 | 0.624999881 | 0.999999881 | refuse | refuse | 3 |
| 0.75 | 0.5 | 0.625 | 1 | refuse | refuse | 3 |
| 0.75 + 2⁻²³ | 0.500000119 | 0.625000119 | 1.00000024 | 2 | 2 | 2 |
| 0.8125 | 0.5625 | 0.6875 | 1.0625 | 2 | 2 | 2 |
| 0.875 | 0.625 | 0.75 | 1.125 | 2 | 1 | 1 |

At 0.75 the child holds 1.125. The parent requests 1, encounters
the child and then 13, and fits at 0.5. The child requests
`1.125 + (−1 + 0.5) = 0.625`. Its ray toward 1.625 clears 7 and
13 at 1. The retention rule discards that trial. On pass two, without
the child's claim, 7 can reach 1 exactly at contact with 13. The
child requests 1.125, restoring the original classification.

At the next published value above 0.75, 13 alone blocks 7's request.
The parent therefore fits at 0.500000119 even with the child released.
The child's contact point would publish inside 13. The search advances
to 1.00000024 on the third hit. At 0.875 it returns exactly to 1.125
on the first trial.

## Refusal and commit

See the [paired trace excerpts](blocker-claims.txt). Each fresh run
issues `tick`, `observe`, `tick`. At and just below 0.75, both controls
refuse twice. Each retention attempt makes 24 searches with zero
matches. The [audit](cover_study.inc) compares the full committed
frame byte for byte after both refusals and the observation, including
history and queue contents. Tick 0, generation 1, six pending bodies,
nine field claims and four queued lanes survive unchanged.

At 0.75 the candidate makes two return searches and replays one earlier
fit. On pass three the new claim at 1 blocks 7's request. The path
toward 0 again encounters 13, leaving the first fit at 0.5. Body 9
now encounters 7, 13 and the new child span. Its raw 0.699404716
fits at 1.25. All 15 surface gaps are nonnegative, with minimum zero.
There are no self-hits.

| Body | Tick 1 X | Tick 2 X |
|---|---:|---:|
| 7 | 0.5 | 0.345833302 |
| 7/0 | 1 | 3.04409695 |
| 7/0/1 | −3.03750038 | 1.52972174 |
| 9 | 1.25 | 1 |
| 11 | −3.75 | 0 |
| 13 | 0.75 | 0.75 |

The child gets +0.5 once and passes −0.125 down. The accepted
relative motion for its self row (2/2) is
`(−3.03750038 − 1) − (−14.625 − 1.125) = 11.7124996`.
Tick 2 has no trial. With carry −0.154166698 the child's raw
3.04409719 publishes freely. The next level receives +2.04409695.
The independent tick check uses only prior weighted rows and one
fitted parent shift. Retreat contributes no separate term.

Each request commits exactly one tick in this run. Both ticks have
31 wake attempts, three queued lanes, two history updates and five
pending bodies including 7/0. Six bodies are evaluated initially.
On tick 2 selective visits five while all-loaded visits six.

## Coverage

Both layouts and work policies ran on CPU bulk and direct with one
and two workers and actual RTX 3060 CUDA with two host workers.
The five positions and three rules used 300 fresh runs in total.
All outcomes matched the table. The controls had 160 refusals and
240 preserved observations at tick zero, including the retries.
The other attempts committed 440 ticks. Across the 40 replacements
the first fit of the earlier mover always survived replay.

In the [regression runs](span-study.sh), the two #627 ticks, the
four paired child cases and the 17/23 ordering checks all passed.
The comparison with 330 saved #627 traces agreed on poses and
field centres. All 140 layout and scheduling comparisons, 40 ordinary
V5 boundaries and eight operator boundaries passed. The five
uninterrupted runs retained the 215-hit search at tick 22. No earlier
case triggered replacement.

## Cost

The first solve at X = 0.75 took the following median times in
milliseconds across the four layout and policy combinations.
The two controls refused and the candidate committed. These times
cover the solve, synchronization and diagnostic transport only.

| Backend | Default | Retain | Replace |
|---|---:|---:|---:|
| bulk1 | 0.0684 | 0.0687 | 0.0636 |
| bulk2 | 0.0723 | 0.1007 | 0.0704 |
| direct1 | 0.0463 | 0.0796 | 0.0406 |
| direct2 | 0.0417 | 0.0468 | 0.0382 |
| cuda2 | 0.9773 | 1.1859 | 0.3642 |

[Matched 38-tick runs](blocker-costs.csv) use local layout and selective
scheduling. Each pair below gives retention / replacement. Tick medians
exclude the first tick. Solve medians cover all ticks. Common kernel
compilation is per process. RSS includes the runtime and compiler.

| Backend | Tick ms | Solve ms | Common compile ms | Peak RSS KiB |
|---|---:|---:|---:|---:|
| bulk1 | 0.2216 / 0.2193 | 0.0420 / 0.0407 | 716.1 / 936.8 | 108696 / 113096 |
| bulk2 | 0.1961 / 0.2067 | 0.0334 / 0.0456 | 732.2 / 1012.3 | 109372 / 113020 |
| direct1 | 0.2149 / 0.1907 | 0.0306 / 0.0274 | 728.6 / 999.8 | 108668 / 112416 |
| direct2 | 0.1915 / 0.1867 | 0.0213 / 0.0191 | 713.0 / 1002.6 | 108844 / 114284 |
| cuda2 | 0.6638 / 0.6188 | 0.3348 / 0.3076 | 605.7 / 851.7 | 266356 / 269420 |

These matched trajectories used no replacements. Each had 342 claims,
196 retreats and 1,802 wake attempts. Median tick times exclude edits
and subsequent observations and include host verification. A single
short pair per backend gives no reliable speed ranking. Some early
bulk1 regression checks overlapped local CPU tests.

Common compilation increased by 221–290 ms and process peak RSS rose
by 3,064–5,440 KiB in these pairs. No extra persistent cells, launches
or synchronizations were required. VRAM was not measured.
Two counters add eight bytes per solve over retention. Bulk and CUDA
read back 1,752 bytes per ordinary tick with replacement enabled.
Only the second-blocker fixtures add 11 words per possible pass
(2,112 bytes) for the pass trace. Direct uses external arrays.

## Reproduce

Use the [build pins and public fixture setup](SPAN.md#reproduce).
Leave both switches unset outside this comparison. With absolute build
paths and the seeded environment, run serially from a fresh private
directory. The [five cases](span-blocker.sh) select their own rules.
The [checks](span-blocker.awk) inspect both attempts, including every
discarded trial in the two refusal cases.

```bash
set -euo pipefail
umask 077
unset HCP_CONTINUITY HCP_REVERSE_SOURCES HCP_SPAN HCP_SPAN_RETAIN HCP_SPAN_REPLACE
g++ -std=c++17 -O2 -Wall -Wextra -Werror "$comparison/frontier_trace.cpp" -o compare
mkdir replaced blockers
(
  cd replaced
  export HCP_SPAN_REPLACE=1
  for test in span-study span-continue; do
    for spec in bulk1 cuda2 direct2 bulk2 direct1; do
      build=$CPU
      if [[ $spec == cuda2 ]]; then build=$GPU; fi
      "$comparison/$test.sh" "$build" "${spec: -1}" "${spec%?}" "$spec" ../compare
    done
  done
  WORKERS=1 BACKEND=bulk "$comparison/span-operator.sh" "$CPU" operator-bulk1 ../compare
  WORKERS=2 BACKEND=cuda "$comparison/span-operator.sh" "$GPU" operator-cuda2 ../compare
  awk -F, '$3!=-1 || $4!=-1 {exit 1} END{if(NR!=140) exit 1}' {bulk1,bulk2,direct1,direct2,cuda2}/*.{layout,work}
  gawk -f "$comparison/span-costs.awk" {bulk1,bulk2,direct1,direct2,cuda2}/local-selective.{control,live}
)
cd blockers
for spec in bulk1 cuda2 direct2 bulk2 direct1; do
  build=$CPU
  if [[ $spec == cuda2 ]]; then build=$GPU; fi
  "$comparison/span-blocker.sh" "$build" "${spec: -1}" "${spec%?}" "$spec" ../compare
  psql -X -Atc 'select count(*) from warm_toolbox.bundle_lease'
done
gawk '
BEGINFILE {split(FILENAME,part,"/"); step=0}
/^request tick$/ {step=1}
step && /^fit / {
  kind=gensub(/.*\./,"",1,part[2])
  key=part[1] " " kind
  sample[key][FILENAME]=substr($2,4)+0
  nextfile
}
END {
  for (key in sample) {
    if (asort(sample[key],a)!=4) exit 1
    print key,(a[2]+a[3])/2
  }
}' {bulk1,bulk2,direct1,direct2,cuda2}/{stable,local}-{selective,all}.second.{default,retain,replace} | sort
```

For a single run, use the same seeded environment and the following
commands. Unset `HCP_SPAN_REPLACE` for the default or set only
`HCP_SPAN_RETAIN=1` for the retention control.

```bash
(
  source "$CPU/engine-env.sh"
  unset HCP_CONTINUITY HCP_STUDY HCP_SPAN_RETAIN HCP_SPAN_PROBES HCP_RIGID_CONTROL
  export HCP_DEMAND=1 HCP_FRONTIER=1 HCP_WIDE_ROWS=1 HCP_COVER_SLOTS=6
  export HCP_PUBLICATION=local HCP_SPAN=1 HCP_SPAN_CHILD=second HCP_SPAN_REPLACE=1
  printf '%s\n' tick observe tick | "$CPU/snode_cost" 1 exchange bulk selective save unused full
)
```

## Limits

No failing replay occurred in these cases. Each replacement had one
earlier mover. The runs do not establish the result with several
earlier movers, a changed first fit, longer cycles or extended shapes.
The decision concerns retaining a validated earlier fit in this
specific two-state cycle. Defaults, production, shared APIs, Warm and
ordinary V5 remain unchanged.
