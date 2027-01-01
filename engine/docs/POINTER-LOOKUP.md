# Pointer lookup across activation

[Investigation #476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476) · [Focused study](../../tools/linguistics/FULL-PRIMARY.md) · [Native reproducer](../tests/pointer_lookup_probe.cpp)

Both initial failures on [#669 at fd81d96f](https://github.com/Human-Cognome-Project/human-cognome-project/tree/fd81d96f8f1f6137207b11006195db686300ad14)
came from whole-kernel common subexpression elimination (CSE) after access
lowering. An absent [pointer lookup](../taichi/taichi/runtime/llvm/runtime_module/node_pointer.h)
returns a shared zero-filled ambient node. Activation installs a new node.
Reusing the first result directs subsequent writes into the ambient node,
which other absent branches can also read.

## Reproduce with two branches

Use the matching Release CPU build, Clang and LLVM 15.0.7, two threads
and strict math. The fork source tree was `7e2f181d222e8ad5ddc13c27da8555013d14385b`.
No database or live capture is needed. Run the manual diagnostic in a
fresh process for each mode. Exit 1 indicates a wrong value. Both
Program variants below reproduce the defect on this revision.

```bash
ninja -C "$build" pointer_lookup_probe composed_primary_test
source "$build/engine-env.sh"
ctest --test-dir "$build" -R '^composed_primary_test$' --output-on-failure
for mode in local program no-cfg; do
  status=0
  "$build/pointer_lookup_probe" "$mode" || status=$?
  echo "$mode exit $status"
done
```

The writer reads the empty mask word, explicitly activates pointer 0
and bit 0, then stores 17 in cell 0. A separate Local kernel reads cells
0 and 32. Both use explicit activation as in the focused owner.

| Writer | opt_level | CFG | Before | Cell 0 | Absent cell 32 |
| --- | ---: | --- | ---: | ---: | ---: |
| Local | 0 | off | 0 | 17 | 0 |
| Program | 1 | on | 0 | 0 | 17 |
| Program without CFG | 1 | off | 0 | 0 | 17 |
| Program with fresh pointer lookups, private control | 1 | on | 0 | 17 | 0 |

## First wrong transformation

With CFG off, I printed Taichi IR immediately before and after
[whole_kernel_cse](../taichi/taichi/transforms/whole_kernel_cse.cpp)
and logged replacements. The [simplifier](../taichi/taichi/transforms/simplify.cpp)
runs CSE before its CFG pass. These are the relevant operations from
the first CSE invocation that merged the lowered pointer lookups.
Statement numbers are local to each dump.

```text
Before                                      After
$12 lookup pointer 0                        $12 lookup pointer 0
$13 child of $12                            $13 child of $12
$19 active_word through $13                 $19 active_word through $13
$31 activate pointer 0                      $31 activate pointer 0
$41 lookup pointer 0, $42 child of $41      $41 replaced by $12
$48 activate bit 0 through $42              $48 activate bit 0 through $13
$59 lookup pointer 0, $60 child of $59      $59 replaced by $12
$66 leaf lookup through $60                 $66 leaf lookup through $13
$68 store 17 through child of $66           $68 store 17 through child of $66
```

## Original child-focus failures

The [three-particle test](../tests/composed_primary_test.cpp) restores
distinct cells 2131755520, 2148532736 and 2165309952 with slot 1 as
focus. Both focused kernels on Local passed all 18 frames. For the
individual controls, in a private build of [Builder::build](../src/field/composed_kernels.cpp)
leave only `name=="publish"` in the Local condition to test Program fit,
or only `name=="fit"` to test Program publication. Rebuild and run the
same test for each. Disabling only `config.cfg_optimization` in the
selected kernel's [compile config](../src/engine/runtime.cpp) gave the
same failures.

| Program kernel | First incorrect mask write for slot 0 | First visible effect |
| --- | --- | --- |
| Fit | After S23 activation, CSE replaced `$7223` with `$7161`. S24 bit 0 used the ambient child `$7162` instead of `$7224`. | Slot 2 recorded previous claim 2 (slot 1) instead of 0 and fit returned −3. |
| Publish | After S14 activation, CSE replaced `$3408` with `$3346`. S15 bit 0 used the ambient child `$3347` instead of `$3409`. | The first published child word was 0 instead of 1. Focus was still slot 1, with zero visits instead of three. |

The first top bit (2033) was correct in each tree. A private runtime
check compared the next mask destination to the parent pointer's ambient
node. Both failing kernels wrote there. Local wrote there zero times.
A separate readback kernel checked the three previous claims after fit
(0, 0, 2 on failure) and the masks after publication. With Program
publication, fit had correctly staged candidates 1, 2 and 3.

## Correction tested in isolation

Skipping the entire CSE pass cleared both failures. The smallest change
tested was to skip just pointer-node lookups at the start of
`WholeKernelCSE::visit(Stmt *)` in a private compiler object.

```cpp
if (stmt->is<SNodeLookupStmt>() &&
    stmt->as<SNodeLookupStmt>()->snode->type == SNodeType::pointer)
  return;
```

With this guard alone and normal Program settings, fit alone, publication
alone and both together passed untraced. Each matched the 18 Local frame
lines byte for byte (SHA-256 `c59cc24e4961f344577cb3f2c3928367e76c77768c4b343112424a8df0da5d37`).
The guard conservatively skips reuse even for stable pointers. A more
selective rule would need to account for activation and deactivation
through aliases and control flow. The checked-in fork and focused
kernel settings remain unchanged. Evidence covers this CPU case only.
