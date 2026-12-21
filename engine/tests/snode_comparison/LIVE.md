# Live exposure comparison

This is the [Phase 3](https://github.com/Human-Cognome-Project/human-cognome-project/blob/a590f0961dff7f8f40c4e815b1faa5de00e2e66d/docs/snode-realignment-plan.md#3-change-exposure-refuse-edits-and-reuse-storage)
native CPU test on [#592](https://github.com/Human-Cognome-Project/human-cognome-project/commit/3345496573762bf5313de9538a064e839e995847).
[The scripts](live.cpp) supply the inputs on both sides. The [candidate](live_tree.inc)
uses one Runtime, tree and owner per complete script. No prepared projection,
observation, address or claim supplies its calculations. The separate
[prepared owner](reference.cpp) uses its own projection, bodies and packets.

## Reproduce

Use the [ordinary build and contact checks](README.md#reproduction). The
normal target includes `snode_live_1` and `snode_live_2`. Both run selective
and all-loaded. The six prepared geometry comparisons use the separate
[#586 checkout](https://github.com/Human-Cognome-Project/human-cognome-project/commit/b689eb9f7526761b42d061f950d49244d478551f).
Configure both Release builds with the same LLVM 15 CPU settings, viewport
enabled and Taichi tree `a94a9eb350c94dfa2eb586bee49c53e0ee886648`.
Use an independent build directory for each checkout.

```sh
comparison="$PWD/engine/tests/snode_comparison"
cmake -S "$GEOMETRY_SOURCE/engine" -B "$GEOMETRY_BUILD" \
  -DCMAKE_PROJECT_INCLUDE="$comparison/geometry-reference.cmake"
cmake --build "$GEOMETRY_BUILD" --target snode_geometry_reference viewport_prepared_retained_profile_test
ctest --test-dir "$GEOMETRY_BUILD" -V --no-tests=error \
  -R '^(snode_geometry_reference_[12]|viewport_composed_(geometry|siblings|restart_cover))$'
```

## What to look for

Each publication prints completed tick and generation, XYZ, pending bits,
organizer changes, saved offsets, centres and exact sources in order. A suffix
`@n` on a direct coordinate gives its incarnation (generation at acquisition).
The prepared body suffix is its record. The prepared observer checks full
native handles separately across consecutive appearances.

* In the [#553 sequence](https://github.com/Human-Cognome-Project/human-cognome-project/issues/553#issuecomment-7914113401),
  #586 starts from fresh placement. The candidate pins the nine tick-zero
  FP32 components. Tick 1 leaves 7/0 at (0.599766612, 0.549807787,
  −0.469945550) with its initial claim. The identical request and incomplete
  cover leave generation 1 intact. Children alone give generation 2.
  At generation 3 the returning root takes the two mass-two children's
  mean (0.545961559, 0.468386739, −0.459486067). Its new cohort starts
  with zero self change. The previous self X was −0.00896751881.
  The group now gets two each from the root and 7/0, giving X 0.572864056.
  At generation 4 the group gets two each from 7/0 and 7/1 again. The
  returning 7/1 is (0.492156506, 0.386965692, −0.449026585) immediately.
  The centre returns to X 0.545961559. Generation 5 refolds to one
  mass-four source. Tick 2 publishes (0.545961618, 0.468386769,
  −0.459486067). The edits never advance the clock.
* Hide C at 16 with P at 14, B at 19 and entry 9 at 30. Fold B to close F.
  The native valid offsets are +2 and +3. Supply P = 16 as a test pose at
  reopening. B returns at 21 through hidden C. B and 9 supply one each to F
  at 25.5. Exposing C at 18 preserves B and its claim. The next advancing
  tick gives P, C, B and 9 at 16, 20.25, 26.5499992 and 25.
* Repeat with a declared two-unit step at the children. Omitting the
  crossing parent refuses before publication. Folding and restoring B
  retains the +3 in study units. The next tick gives 14, 19.8888893,
  26.5555573 and 23.4285736.
* The sibling test restores an exact zero. It then saves A at
  `0x1.fp127f` relative to C. Folding B with C at `0x1p124f` never resolves
  A. Opening A overflows and leaves both offsets intact. Retrying at zero
  restores A and subsequently B at `0x1p122f`. This extreme pose control
  ends at the edit barrier.
* **First reference difference** occurs at the first artificial sibling
  overwrite, generation 5, tick 0. The #586 fixture directly overwrites C
  without invalidating its unchanged one-source packet under the root.
  Its centre stays at 12 through frames 4–8. The candidate stages the
  overwrite with the edit and refreshes the centre to 0, 2¹²⁴, 2¹²⁴, 0, 0.
  The first differing X bit is 30. The test pins the prepared centre and
  dependent child response, then checks the candidate against the exact
  one-source expectation derived separately from the prepared pose. The
  captured traces are preserved. Ordinary edits require exact agreement.
* The direct roster control adds entry 2, removes it and adds it again at
  the same X = 7. Definition F at 2 survives when membership F closes.
  The new M has incarnation 4 instead of 2. The stale ticket fails before
  payload lookup. The selective survivor stays asleep across reuse.

## Work and storage

The bounded admission menu owns one Warm input and shape for each distinct
valid exposure. This pays the two full pin walks from [Phase 2](README.md)
up front per alternative and retains host copies, including seed poses and
source and response vectors. Invalid covers have no executable selection.
The menu cannot accept arbitrary unplanned paths. In Phase 3 the largest
initial selection supplied the axes and local depths. [Phase 4](COST.md)
reserves every listed ordinal, even for a folded start, and takes the union
of organizer depths and shared keys across the menu. No migration occurs.

An edit scans the two active binding sets. Continuing packets retain their
response rank. New ones take the first free ranks. Source rows outside the
edited branch precede reinserted rows on surviving packets. A newly opened
packet starts in occurrence order. The host rank map and ordered vectors
are needed because a rebuilt selection alone gave the wrong first operand
at generation 3 of #553. A changed order invalidates the inactive compiled
specialization. No active selection is modified during staging.

The generated edit loads only required origins, stages new offsets,
positions and changed packet reductions in kernel temporaries and returns
one four-byte status. The log counts distinct origins, refreshed packets
and ordered source rows. The following counts exclude diagnostic reads.

| Transition | Origins | Refreshed packets | Source rows |
|---|---:|---:|---:|
| #553 children only | 0 | 0 | 0 |
| #553 residual, then redisclosure, each | 3 | 3 | 5 |
| #553 refold | 3 | 2 | 2 |
| Hide C | 4 | 4 | 8 |
| Fold B | 4 | 1 | 2 |
| Move P and reopen B | 4 | 4 | 8 |
| Show C | 4 | 6 | 12 |
| Fold sibling while A sleeps | 3 | 4 | 6 |
| Add or re-add M | 1 | 2 | 2 |
| Remove M | 0 | 0 | 0 |

* In addition to [the fixed layout](README.md#cost-and-lifetime), a live
  coordinate reserves three FP32 values and one validity word (16 bytes)
  outside the bitmasked traversal cell. That is 48 logical bytes in #553,
  128 in the two-entry connector layout and 64 in the sibling case.
  Only complete entry removal deactivates a pointer. The roster control
  reserves two root lanes. The native allocation counter reads 1, 2, 2, 2
  at start, addition, removal and equal-value reuse. The second root adds
  72 logical cell bytes and 16 lane bytes. Three shared packets are
  reserved up front. The counter includes recycled backing.
* Each selection caches a reader and a four-byte status array. First tick
  use generates descent, reduction/validation and commit. Each staged edit
  requests one kernel, including a numeric refusal. A deliberate discard
  and its retry share that kernel. Counts include initialization and
  observation. #553 requests 16 kernels and the roster requests 9. These
  count native kernel constructions, independent of compiler cache hits.
* A host claim map per body and field binds each path or key to a 64-bit
  incarnation. A proposed copy exists through the edit barrier. A weak
  owner identity, path, pin, units and incarnation guard reads without
  extending the tree lifetime. The last detached publication is separate
  from trial diagnostics. Precommit faults discard staged edits and
  advancing ticks, compare committed state, and retry against a clean
  replay. A fault after native stores leaves the owner unreadable.
* The diagnostic reader adds 16 bytes per listed non-root occurrence to
  each fixed readback. It scans dormant offsets as well. Each runner holds
  one output array of the printed width. The host copies that width for
  decoding, retaining detached maps and ordered rows per frame for
  comparison. None of this is a backing, RSS or throughput qualification.

This test leaves production execution, V5 pose restoration and checkpoint
format unchanged. Dormant geometry persists only for the live study.
