# Two ticks on a composed tree

[Phase 1](../../../docs/snode-realignment-plan.md#1-establish-direct-execution)
compares two independent executions of the same validated single-level Warm v3
bundle. The reference uses the production projection, prepared owner, restart
and tick. The test constructs its one-space Harness directly so it can select
either tick mode on the baseline. The candidate receives only the bundle,
pose and schedule. Its supported shape is P with one C and two ordered
terminal ordinals, with one primary membership and one folded use.

With a Release engine build configured with `HCP_WITH_VIEWPORT=ON`, run the
[reference controls](../../../docs/snode-realignment-plan.md#reproduction-notes-for-the-first-comparison)
separately. For the new comparison use

```sh
cmake --build "$BUILD" --target snode_comparison
ctest --test-dir "$BUILD" --no-tests=error -V -R '^snode_comparison_[12]$'
```

The three supplied corrections check native traversal before the real targets.
For each pose, the log prints X, evaluated and pending bits, and the ordered
inputs **for the next tick** as field, exact fraction and offset. On an
evaluation it also prints the divisor, incoming carry and raw target that
produced this pose. The test compares all three axes, including a swapped
ordinal fixture with nonzero Y and Z. The reference target is reconstructed
from the observed ordered inputs and actual parent displacement. The candidate
captures it before retained rounding. The test reads evaluated IDs from the
second row of the reference position workspace immediately after publication,
before another attempt can reuse it. It reads pending bits from committed
activity. It checks the same body and field handles throughout each reference
run. Candidate coordinates are fixed under one live tree, with lane identity
and any saved connector offset checked before each commit.

## Rechecking a held child

Each direct run must match its reference, including evaluations and pending
work. All cases require identical numerical results across modes. In
[`carry-end`](https://github.com/Human-Cognome-Project/human-cognome-project/issues/589)
the selective path keeps the existing work bit when a child consumes nonzero
parent carry on an advancing tick. A held child transmits zero displacement.

Use u = 2⁻²⁰, one FP32 ulp at 10. Start P at 10, B at 10 − 22u and the folded
root at 10 − 16u, with C hidden. On tick 1 the four unit-weight B offsets are
3u, 8u, 0 and 3u. The mean is 3.5u. P supplies −4u. B holds and its fields
hold. On tick 2 P holds. B has the same inputs with zero carry. Both modes
publish B = 0x411fffee, F = 0x411fffef and P's next self change = +4u.
Folded entry 9 sleeps through selective motion and wakes on the field change.
B clears pending on tick 10 and sleeps on tick 11.

`carry-retry` refuses tick 2 with zero work budget on the prepared path and
discards a staged candidate before direct commit. Both check committed state
and pending work, then retry against the clean run. `carry-hold` inserts
a zero-duration tick after the cancellation and checks resumption against
the same clean result.
The separate `expiry` case checks consumption of a cancelling self input and
same-tick carry to a sleeping child on tick 3.

## Test storage and work

| Owner and lifetime | Job and cost |
|---|---|
| Fixture and lowering, one execution | The validated pins, two lanes, selected masses, and ordered active field sources specialize the emitted reads. Temporary maps resolve declarations and covers during construction. Rebuild on any recipe or exposure change. No occurrence projection, record lookup, frame table, frame search or depth launch loop in the candidate. |
| Native shape, one execution | One pointer axis and two dense ordinal axes. Each use has a 64-bit lane tag and one bitmasked traversal cell. Each of the four paths has accepted XYZ or a retained offset, trial XYZ, pending and evaluated words, plus carry and raw target for test readback. That is 56 logical bytes per path including 24 for diagnostics. Presence and exposure are fixed by specialization. |
| Native fields, one execution | One coordinate per active comparison. Current and trial centre/mass plus current and trial self XYZ cost 56 logical bytes per field. The uniform layout reserves the self lanes even on ordinary fields. The fixture uses six fields with C exposed and four with C hidden. |
| Motion, each tick | Rebuild entry selection from pending bits and control invalidation, clearing evaluated flags over exposed paths. One outer struct-for per shape. Serial statements and ordinal loops pass the finished displacement once. This bounded setup visits even sleeping paths to select entries. |
| Reduction and commit, each tick | After motion the test visits active field bindings to derive dirtiness. It stages unchanged values, recomputes dirty points from their ordered contributors, checks trial values and reads one 4-byte status. Only then does a serialized commit publish evaluated bodies followed by fields and wakes. The host records completion after synchronization. |
| Test observers, admission and each tick | The candidate reads 11 floats per exposed body, three per response and four per field, 440 bytes exposed or 316 hidden. The reference uses detached viewport observations, one pending word per particle slot and two workspace words per slot. These diagnostic copies and both detached traces can go away when the comparison ends. Neither observer feeds the next tick. |

These counts describe logical payloads. They exclude padding, compiler state,
runtime pools, traversal lists and container capacities. Live editing, failure
recovery, scalable scheduling, physical links, occupancy and CUDA qualification
remain outside this test.
