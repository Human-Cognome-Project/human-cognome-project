# HCP Taichi delta from upstream

The recovered fork is based on:

`taichi-dev/taichi@ba0e81dce559fb63a5958bf82feb1d00c55c02fe`
(2025-07-30).

The full recovery folder was compared path-by-path against that upstream tree.
After excluding machine-local environments/build outputs and restoring upstream
submodule gitlinks, the HCP fork differs in a bounded set of core files plus
HCP modernization records and tests.

## Modified upstream files

[Direct recycling of native pointer slots](../docs/PRIMARY-RECYCLING.md)
under [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476):

- The LLVM pointer auxiliary word in `taichi/codegen/llvm/struct_llvm.cpp`
  holds an i32 mutex and the i32 slot selected during activation.
  `taichi/runtime/llvm/runtime_module/node_pointer.h` reads that index
  under the same lock on release. Occupancy still uses the data pointer.
- `taichi/runtime/llvm/runtime_module/runtime.cpp` exposes the chosen
  NodeManager index on request and can append it directly for recycling.
  Pointer-only callers without a stored index retain the search path.
  Rebuild runtime bitcode. Use matching activation and release code
  throughout the lifetime of each tree. Verified on CPU.

[Experimental pointer pool comparison](../docs/PRIMARY-POOLS.md) under
[#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476):

- `taichi/runtime/llvm/llvm_runtime_executor.cpp` accepts a power-of-two
  allocator hint in the existing pointer SNode chunk metadata. Zero keeps
  16,384 elements. Dynamic nodes retain their payload interpretation.
- `taichi/runtime/llvm/runtime_module/runtime.cpp` takes the selected count
  in `runtime_NodeAllocator_initialize`. Rebuild the executor and matching
  runtime bitcode together. List indexing, traversal sizes and GC are unchanged.
  Only CPU has been exercised.

[Pointer lookup across activation](../docs/POINTER-LOOKUP.md) under
[#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476):

- `taichi/transforms/whole_kernel_cse.cpp` skips `SNodeLookupStmt` for
  pointer SNodes. A lookup made before activation can return the ambient
  node. Rebuild the compiler and relink the engine for this correction.

Bounded occupancy reads for [the simple particle study](../../tools/linguistics/OCCUPIED-WORDS.md)
under [#476](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476):

- `taichi/ir/stmt_op_types.{h,cpp}` and `taichi/ir/statements.cpp` add
  `SNodeOpType::active_word` for native cell access. Existing enum values
  retain their numbers.
- `taichi/codegen/llvm/codegen_llvm.cpp` and
  `taichi/runtime/llvm/runtime_module/node_bitmasked.h` read the 32-bit
  occupancy word containing the requested cell of a bitmasked node.
  The caller clips the result and serializes reads with mask writes.
  Storage layout and activation are unchanged. Rebuild the matching
  LLVM compiler and runtime bitcode before using this operation.

CPU issued-ID association and presence under #343:

- `taichi/program/cpu_jit_presence.h`, `registration_attempts.h`,
  `kernel_launcher.h`, `program_impl.h`; `taichi/runtime/cpu/kernel_launcher.{h,cpp}`
  — store only the native ID in the existing CPU registration row and expose an
  owner-local non-lazy presence query. No ID is distinct from an issued ID with
  no retained dylib. Snapshots retain no owner and never authorize cleanup/B.
- `taichi/jit/jit_session.{h,cpp}`, `taichi/runtime/cpu/jit_cpu.cpp`,
  `jit_module_id.h` and `taichi/runtime/llvm/llvm_runtime_executor.{h,cpp}` — a
  synchronous, non-retained output is assigned before formatting/creation.
  CPU presence uses the existing session counter under its mutex to prepay LLVM's
  linear name lookup; insufficient work reports no dylib result. A platform that
  can create independent dylibs leaves this bound unavailable. Other backends
  keep explicit unavailable CPU observation and their existing creation behavior.
- The original one-argument factory remains for runtime/other callers; CPU
  registration uses the output-bearing overload. Matching test interposers follow
  that overload. Rebuild matching SDK/components/clients: launcher/session virtual
  interfaces, CPU row layout and attempt snapshots change. No session/executor
  field, second registry, control allocation, cleanup or admission behavior is
  added. Runtime bitcode and serialized/AOT formats are unchanged.

CPU JIT naming under #343:

- `taichi/runtime/cpu/jit_cpu.cpp` and `jit_module_id.h` — issue a checked
  session-local naming ID before formatting/creating a dylib. Failure consumes
  that ID, so retry cannot reuse a retained partial dylib's name. The existing
  counter is reused; wrapper counts still come from wrapper storage. No new
  persistent field, registry, cleanup, retirement or admission behavior is added.
  Successful naming order, native layouts/virtual interfaces, runtime bitcode and
  serialized/AOT formats are unchanged. Rebuild the matching native CPU archive
  and relink clients. Boundary and real retry/dispatch/shutdown evidence lives in
  the surrounding HCP fixture/report; inner LLVM errors remain separately scoped.

CPU registration-attempt observation under #343:

- `taichi/program/registration_attempts.h`, `kernel_launcher.h` and
  `program_impl.h`; `taichi/runtime/cpu/kernel_launcher.{h,cpp}` — bounded,
  non-lazy observation of existing CPU registration slots and consumed-ID gaps.
  Metadata lives beside the existing row, with a launcher issuance count, stage,
  failure flag and confirmed module identity. The JIT factory boundary is marked
  incomplete before entry because earlier ORC side effects may precede a returned
  wrapper. A resize failure keeps an explicit unknown-record gap. There is no
  second registry, registered retirement, row reuse, ORC removal or admission credit.
- `taichi/program/compiled_kernel_borrow.h` and
  `taichi/codegen/compiled_kernel_data.h` — copyable metadata-only record identity
  shares existing invalidatable borrow state, without allocating state, acquiring
  a client borrow, exposing data or extending data/Program/context lifetime.
  Unmanaged identity remains unavailable. Row and caller copies can retain the
  existing control block after finalization; full backend-resource completeness
  remains false. Queries require serialized live owner access; only record
  identity observation may outlive Runtime.
- Rebuild the matching native SDK, component archives and wrapper: CPU launcher
  and row layouts and the launcher virtual interface change. Compiled-data and
  HCP wrapper layouts, runtime bitcode and serialized/AOT formats do not change
  in this slice. Focused HCP failure/dispatch/shutdown tests and before/after
  ownership-cost evidence live in the surrounding repository.

Serialized pending-memory removal under #343:

- `taichi/compilation_manager/kernel_compilation_manager.{h,cpp}` — bounded
  removal of one current-key, pending MemCache LLVM/x64 record. Positive native
  provenance and zero tracked borrowers are required. Disk-backed, unknown/raw,
  registered/partially registered and incompletely inspected records refuse
  without mutation. This is an explicit quiescent-owner operation, not automatic
  eviction or an admission credit; it does not modify rows or JIT/ORC resources.
- `taichi/codegen/compiled_kernel_data.h` and
  `taichi/runtime/cpu/kernel_launcher.cpp` — sticky registration-start marker,
  set before CPU row/JIT side effects so a failed attempt stays pinned even
  without a handle. Rebuild matching native/wrapper archives; the native C++
  object layout changes. Runtime bitcode, serialized/AOT formats and numerical
  kernels remain unchanged. Guard observations alone do not establish eligibility.

Runtime/configuration/capacity work:

- `c_api/src/taichi_llvm_impl.cpp`
- `taichi/program/compile_config.cpp`
- `taichi/program/compile_config.h`
- `taichi/runtime/llvm/llvm_runtime_executor.cpp`
- `taichi/runtime/llvm/llvm_runtime_executor.h`
- `taichi/runtime/llvm/runtime_module/runtime.cpp`
- `taichi/codegen/llvm/struct_llvm.cpp`
- `taichi/python/export_lang.cpp` — exposes the capacity settings through
  Taichi's upstream Python frontend; HCP itself does not use Python as its
  runtime interface.

Dense >2^31 indexing work:

- `taichi/codegen/llvm/codegen_llvm.cpp` — widened flattened ExternalPtr
  offset accumulation to i64 on the shared LLVM CPU/CUDA path.
- `taichi/program/ndarray.cpp` — widened shape-product accumulation feeding
  `Ndarray::nelement_` to `std::size_t`.

Prepared record mapping and reusable launch-context corrections (#162):

- `taichi/runtime/llvm/runtime_module/internal_functions.h` — bounded claim of
  existing prepared NodeManager indexes, recycling through existing serial GC;
  no competing allocator or free queue.
- `taichi/runtime/llvm/runtime_module/runtime.cpp` — initialize the existing
  allocator lock explicitly; no struct-layout/ABI change.
- `taichi/runtime/cpu/kernel_launcher.cpp` — preserve ndarray descriptor types
  across repeated launches; retain registered metadata by reference.
- `taichi/runtime/cuda/kernel_launcher.cpp` — restore host argument/result
  pointers after temporary device launch buffers; retain metadata by reference.

See [mapping evidence and limits](../docs/RECORD-MAPPING.md). CUDA execution and
driver allocations remain local qualification work. Stable native backing does
not establish zero recurring host launch-metadata or async driver allocations.

Combined prepared backing/binding work under accepted #165:

- `taichi/program/launch_context_builder.{h,cpp}` — frozen flat signatures,
  array type/rank/extent metadata and native typed scalar offsets, with owned
  backend preparation state and failure readiness.
- `taichi/runtime/llvm/kernel_launcher.{h,cpp}` — scoped preparation and
  owner/kernel validation; failed dispatch invalidates the prepared binding.
  The #166 correction checks originating Kernel/Program, the exact existing
  compilation record and actual target ABI before registering or acquiring
  launch resources. Typed context construction retains native origin metadata.
- `taichi/compilation_manager/kernel_compilation_manager.{h,cpp}` and
  `taichi/program/program_impl.h` — read-only ownership lookup in the existing
  compilation caches, without lazy compiler creation or a new registry.
- CPU/CUDA `kernel_launcher.{h,cpp}` — reuse prepared bindings. CUDA owns
  persistent argument/result buffers through the existing device allocator,
  completes launches before returning and attempts cleanup after failure.
- `taichi/rhi/cuda/cuda_context.{h,cpp}` — borrow the retained launch argument
  vectors rather than copying them per task. Driver parameter storage remains
  valid through completion.
- `taichi/runtime/llvm/runtime_module/internal_functions.h` — split native
  recycling/collection so a validated batch collects once through existing GC.

See [combined CPU evidence and GPU limits](../docs/PREPARED-EXECUTION.md). Rebuild
matched component archives: native C++ context/launcher layout and interfaces
change, while LLVM RuntimeContext/NodeManager struct layouts remain unchanged.

Runtime/AOT compatibility and cache work:

- `taichi/program/compiled_kernel_borrow.h`, `taichi/codegen/compiled_kernel_data.h`,
  `taichi/compilation_manager/kernel_compilation_manager.{h,cpp}` and
  `taichi/program/program.{h,cpp}` — move-only native borrows for LLVM/x64
  non-AST memory-cache records. Native metadata counts guards and permanently
  marks raw clients according to the returned record's actual architecture;
  tracked acquisition validates that actual architecture before issuing a guard.
  Checked access rejects expired records before dereference.
  Guards retain metadata only, not Program/LLVM contexts or executable memory.
  CompiledKernelData gains a shared metadata pointer: rebuild all matching
  native archives and HCP wrappers for this C++ class-layout change. Serialized
  compiled data, LLVM runtime bitcode/AOT layouts, launch handles and ORC
  release behavior are unchanged; no selective reclamation or byte gate.

- `taichi/program/compiler_jit_counts.h`,
  `taichi/compilation_manager/kernel_compilation_manager.{h,cpp}`,
  `taichi/program/program_impl.h`, `taichi/jit/jit_session.{h,cpp}`,
  `taichi/runtime/llvm/llvm_runtime_executor.{h,cpp}` and
  `taichi/runtime/program_impls/llvm/llvm_program.h` — non-lazy read-only
  ownership/count queries through existing native owners. Caller work limits
  bound scans; absent/present/incomplete results keep runtime modules separate
  from registered kernel modules and pending compiled objects separate from
  disk metadata/loaded objects. No eviction, byte charge, new registry, owner
  fields, virtual methods or LLVM runtime/AOT layout change is introduced.
  Rebuild matching component archives and the wrapper for the new C++ methods.

- `taichi/inc/constants.h`
- `taichi/analysis/offline_cache_util.cpp`
- `taichi/runtime/llvm/llvm_aot_module_loader.h`
- `taichi/runtime/llvm/llvm_offline_cache.cpp`
- `tests/cpp/llvm/llvm_offline_cache_test.cpp`

Build/test registration:

- `cmake/TaichiTests.cmake`

Repository hygiene:

- `.gitignore`

## Added regression tests

- `tests/cpp/program/llvm_capacity_config_test.cpp`
- `tests/python/test_snode_capacity.py` — upstream-frontend regression only;
  not part of the HCP runtime path.
- `tests/runtime/list_manager_test.cpp`

The HCP workspace also carries its separate native C++ >2^31 regression under
`../tests/index_cap_test.cpp`, which exercises the recovered wrapper and both
CPU/CUDA backends.

## Added HCP records

- `modernization/` — implementation status, install/configuration contract,
  independent review, investigation record and HCP handoff evidence.
- `benchmarks/snode_patterns.{py,md}` + results — development-time
  capacity/allocation/numerical probes. These are validation evidence, not the
  HCP production solver.
- `HCP-FORK.md` — recovery/curation status.

## Dependency provenance

The local recovery upload flattened upstream submodules into ordinary
directories. The curated tree restores the exact gitlink revisions from the
upstream base commit. Because this fork is nested inside the HCP monorepo, the
working submodule definitions are in the repository-root `/.gitmodules` with
paths prefixed by `engine/taichi/`.

## Not retained from the local working folder

- `.venv/`
- `build/`, `build-review/`
- Python/test caches
- staged `taichi_python*.so`
- generated/staged LLVM runtime bitcode
- generated `taichi/common/version.h` and `commit_hash.h`

These are reproducible machine/build products rather than source authority.

## Python boundary

The upstream Python frontend is currently retained as source because it is part
of Taichi's build/test distribution and some modernization regressions use it.
HCP bypasses it operationally: the HCP runtime path is native C++ → Taichi
IR/compiler/runtime → backend.

Further removal of upstream Python/frontend/UI source should happen only after
a clean native-only rebuild demonstrates that the files are unnecessary to
reproduce the HCP build.
