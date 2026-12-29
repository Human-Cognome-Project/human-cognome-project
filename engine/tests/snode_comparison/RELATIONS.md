# Phase 4 · Do shared moment errors affect relationships?

[Assignment](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7992879662) ·
[Parent #612 at 1896c54a](https://github.com/Human-Cognome-Project/human-cognome-project/commit/1896c54abbc56c5bcbabc91adf543562a6b2724e) ·
[Native fixture](relation_study.inc) · [Release comparison](RELEASES.md)

**The five isolated bodies translate together. With overlap, small
errors can also change their separation.** In the unshifted early
case the first difference from a fresh one-step response is
2.98 × 10⁻⁸ on tick 2. On tick 46 one group even takes a small step
opposite its exact weighted response. A residual discrepancy remains
after motion ends. The error did not grow without bound during
these observations.

Keeping weight-five product remainders on motion removed the early
discrepancy. Some late cases also needed the remainder on **edit**
products. With both controls all observed pair separations matched
the fresh FP32 one-step calculation. This does not imply exact
real arithmetic or translation-invariant rounding.

## How to read the comparison

[CPU 1, CPU 2 and actual RTX 3060 runs](relation-backends.csv) each
covered 44 series per mode. All three gave the same recorded frames,
scratch and edit moments within a mode. The checksums identify these
records after removing timing and setup output. Native traversal order
was unconstrained. The devices had separate Programs. Each Program
held one compiled traversal per definition and sent one combined
nonzero displacement vector per occurrence and field.

Every advance uses that run's accepted input positions. After the
native step the observer independently sums actual source shares
in double, then compares two quantities.

- For each source the fresh vector is centre minus position. Its
  weighted mean over incident fields gives the exact-arithmetic
  reference response. Compare with FP32 differences and ordered
  weighted responses from the published packets. The test also
  verifies evaluated targets, actual publication, pending reasons,
  mass and deposits against the original recipe.
- To isolate retained moment error, round each fresh moment to its
  FP32 high word, divide by mass, then use the ordinary FP32 response
  order and one-bit publication. Compare **signed gaps** for every
  pair in the observed next pose with that prediction. The largest
  absolute gap difference is the one-step discrepancy below. Common
  translation cancels. This is a local comparison, with no evolving
  reference trajectory or observer feedback.

The diagnostic also asks what the packets imply for sleeping bodies.
A discrepancy on a quiet frame describes a missed response under
fresh inputs. It counts neither an evaluation nor another movement.
The reference has no convergence threshold, preferred origin or
target sleep time.

## Five equal D

Each D contributes 5 to field 0. All Y and Z coordinates are zero.
The fixture tries all ten ways to place two low values among five
lanes, then repeats after translating everything by +2. With fixed
membership and no further input, every order gave the same result.

| #612 start | X on tick 1 | X on tick 1,001 | Evaluations | Wakes | Deposits | Final pending |
|---|---:|---:|---:|---:|---:|---:|
| −2, −2, 1, 1, 1 | −0.20000004768 | −0.19994044304 | 5,005 | 5,000 | 5,005 | 5 |
| 0, 0, 3, 3, 3 | 1.79999995232 | 1.79999995232 | 10 | 0 | 5 | 0 |

After tick 1 all gaps are zero. In the first run the two +9 and
three −6 FP32 products sum to zero with zero shared correction.
The retained moment stays at −5. The accepted coordinates imply
−5.0000011920928955. The motion product probe deposited the missing
−1.1920928955078125 × 10⁻⁶ in scratch. The first X then held for
the full study with ten evaluations, five wakes and five deposits.

## Two overlapping memberships

The Warm binder gives every body its whole-definition field and a
share in each declared membership. Each row below contributes
weight 5 to every listed field and reads those same fields. The
labels in parentheses are the diagnostic field numbers.

| Lanes | Group | Fields | X at early admission |
|---|---|---|---:|
| 0–2 | U | U (1), A (2) | 1 |
| 3–4 | J | J (3), A (2), B (4) | −2 |
| 5 | E | E (5), B (4) | 4 |

Only J belongs to both A and B. Initially A = −0.2 and B = 0.
The group fields are at each group's own X. Thus U moves left by
0.6, J moves right by (1.8 + 2)/3 and E moves left by 2. The first
positions are approximately 0.4, −0.73333335 and 2. That large
separation is the declared response. In the symmetric case U and J
start at 0, with E at −3 and +3. Both E participants move to 0 on
tick 1 and leave U and J fixed. All inputs, including E, shift by
+2 for each paired run.

On unshifted early tick 2 the observed J−U gap is −0.3762963414.
A fresh calculation gives −0.3762963116. By tick 45 the gaps J−U
and E−J are +2.38418579 × 10⁻⁷ and +4.76837158 × 10⁻⁷.
The implied J response on tick 46 is
`(−3(J−U)/5 + (E−J)/3)/3`, about +5.30 × 10⁻⁹.
All six bodies evaluated and J moved −2.98 × 10⁻⁸. At tick 1,001
E−U is +5.96 × 10⁻⁸ where the fresh step would give +2.98 × 10⁻⁸.
Evaluations ended on tick 55.

## Late coupling and the edit boundary

- **Reset** replaces isolated D after one tick, at the fixed common
  tick-one X specified by the fixture. No readback drives the edit.
  Rebuilding field 0 alone changes its unshifted moment from −5 to
  −5.0000011920928955. Motion ends even without coupling.
- **Late** and **equal** replace the five isolated occupations with
  U and J at that same position and add E. This clears D and builds
  fields 1–5. It preserves positions under new IDs. Equal puts E
  at the same X and keeps coincidence. Late puts E at 4. On the first
  unshifted advance U stays at −0.20000005, J moves to +0.26666665
  and E to 2.6. U follows to −0.10666671 on the second tick through A.
- **Attach** and **near** first run U and J alone for 32 ticks.
  Both share A, and only J belongs to B at this point. E then
  joins at 4 or −0.5 respectively. Only B and E rebuild. U, J
  and A retain their prior high and low words, checked bitwise.
  For example, unshifted #612 A stays at −12.499989211559296.
  B changes from −4.999997615814209 to 15.000002384185791 on attach.
  This experiment preserves the earlier accumulation history of A.

Each edit starts a new tick count. No other input follows in that
series. In near, the small real offset to E survives. Its first
unshifted movement is +5.96 × 10⁻⁸ under #612.

| #612 case | X shift | First different tick | Peak one-step discrepancy | Tick 1,001 | Evaluations / wakes / deposits |
|---|---:|---:|---:|---:|---:|
| Early | 0 | 2 | 1.19e−7 | 2.98e−8 | 316 / 310 / 702 |
| Early | +2 | 2 | 4.77e−7 | 0 | 258 / 252 / 564 |
| Late | 0 | 29 | 5.96e−8 | 0 | 318 / 312 / 698 |
| Late | +2 | 2 | 4.77e−7 | 0 | 274 / 268 / 596 |
| Attach | 0 | 3 | 1.49e−7 | 2.98e−8 | 367 / 361 / 756 |
| Attach | +2 | none | 0 | 0 | 277 / 274 / 604 |
| Near | 0 | 2 | 5.96e−8 | 5.96e−8 | 13 / 7 / 10 |
| Near | +2 | none | 0 | 0 | 1 / 0 / 0 |

### Isolating the arithmetic

All modes use #612's shared TwoSum correction. The three probes
are diagnostic only. Each source here has exactly one weight-five
row for a given field. For these inputs, scaling d by 4 is exact.
FastTwoSum on 4d and d recovers the rounding of 5d as
`d − (fl(5d) − 4d)`. The low contribution goes to existing correction
scratch, consumed once. No additional vector or traversal is emitted.

| Mode | Extra terms recovered | Result |
|---|---|---|
| `correct` | None | #612 comparison above |
| `product` | Motion product | Early agrees with fresh throughout. Differences remain in translated late and unshifted attach and near. |
| `difference` | Motion product and subtraction | Same recorded results as product alone |
| `products` | Motion and edit products | No observed one-step pair discrepancy in any series |

For translated late the starting X of the five is 1.7999999523162842.
Each rounded edit product is 9. A starts at 45 instead of
44.999998807907104. This discrepancy can outlast the edit even
when motion products are corrected. Recovering the edit remainder
as well removed the observed gap error. Direction changes in the
unshifted early run disappeared with motion product recovery alone.

Even in `products`, the final early J−U gap is +5.96 × 10⁻⁸ at
shift 0 and +9.54 × 10⁻⁷ at shift 2. Both agree with the fresh step
at their respective accepted positions. FP32 response and publication
can leave different small separations. These probes establish neither
a general error bound nor a correction for arbitrary weights or
multi-row local sums.

## Evidence and reproduction

[Series results](relation-summary.csv) give advance totals, maximum
absolute vector and response errors and the first, peak, last and
final pair discrepancy. First and last are tick numbers, with zero
for no occurrence. The `opposite` column gives the largest magnitude
of an exact response with opposite packet-implied sign. The
`rebuild` digits are field IDs, including exits from the preceding
trial. Wakes count bodies with changed inputs. Pending includes the
displacement recheck. [Selected steps](relation-steps.csv) include
admission, offsets J−U and E−J, work and the pair with the largest
gap error. Pair 3 denotes lanes 0 and 3. For isolated D the columns
x0 and x3 are lane positions and D is the published centre. D3 is
the representative low-lane bitmask 3. The other nine orders have
the same totals and common X after tick 1. Difference duplicates
product and the two 32-tick prefixes coincide within each mode.

Follow [the parent build and inputs](MOTION.md#reproduction-and-scope)
using this revision's comparison files. The same builds serve the
[retirement measurements](RELEASES.md). Use Release, Clang/LLVM 15,
contraction disabled, geometry reference
`b689eb9f7526761b42d061f950d49244d478551f` and Taichi tree
`a94a9eb350c94dfa2eb586bee49c53e0ee886648`.

```bash
set -e
for cfg in cpu1 cpu2 cuda2; do
  backend=${cfg%?}
  dir=$GEOMETRY_BUILD
  if [[ $backend == cuda ]]; then dir=$GPU_BUILD; fi
  (
    source "$dir/engine-env.sh"
    unset TI_LLVM_SNODE_CAPACITY TI_LLVM_SNODE_TREE_CAPACITY
    run_study() { "$dir/snode_cost" "${cfg: -1}" traversal "$backend" "$@"; }
    for mode in products correct product difference; do
      log="$out/$cfg-$mode.txt"
      run_study "$mode" relations 11 32 16 > "$log"
      grep -E '^(frame |ledger |scratch )' "$log" | sha256sum
    done
    for mode in ordered correct; do
      for slots in 10240 65536; do
        run_study "$mode" releases "$slots" 65536 16 > "$out/$cfg-$mode-$slots.txt"
      done
      run_study "$mode" release 11 128 32 > "$out/$cfg-$mode-release.txt"
    done
    run_study ordered trim 10240 1024000 128 < "$out/large" > "$out/$cfg-trim.txt"
  )
done
```

The comparison, repository boundary checks, ten smoke programs and
targeted CPU checks for startup, capacity, strict math, placement math
and live hierarchy placement capacity passed locally. Taichi emitted
cache lock warnings. Hosted CI remains authoritative for its scope.
Production is unchanged. Phase 5 remains on hold.
