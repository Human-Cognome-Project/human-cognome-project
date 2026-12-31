#pragma once

#include <memory>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "taichi/ir/ir_builder.h"
#include "taichi/ir/statements.h"
#include "taichi/program/program.h"

namespace engine {
namespace testing {
struct CompiledKernelAccess;
}

// Instance settings, supplied by the caller. Anything left unset keeps the
// engine's own default: this workspace declares no policy of its own.
// Capacities are read when the Program is constructed and are fixed for the
// life of the instance.
struct InstanceSettings {
  bool cuda{false};
  // Read the engine own startup environment variables first, so a caller
  // that sets nothing gets the engine documented behaviour. Explicit
  // settings below still win.
  bool read_environment{true};
  std::optional<int> snode_capacity;
  std::optional<int> snode_tree_capacity;
  std::optional<double> device_memory_gb;
  std::optional<int> cpu_threads;
};

// Owns one engine instance. Device allocations belong to it: destroying it
// finalizes the engine and releases them, and nothing built against it stays
// valid afterwards.
class Runtime {
 public:
  explicit Runtime(const InstanceSettings &settings);
  Runtime(const Runtime &) = delete;
  Runtime &operator=(const Runtime &) = delete;
  ~Runtime();

  taichi::lang::Program &program() {
    return *program_;
  }
  // The architecture the constructed Program actually runs on. It can differ
  // from settings().cuda: the Taichi LLVM executor rewrites a requested CUDA
  // architecture to the host's when the driver API or a device is absent
  // (the Program's compile config is passed to it by reference), so a
  // successful construction is not evidence of CUDA.
  taichi::Arch arch() const {
    return program_->compile_config().arch;
  }
  // True only when the Program really executes on CUDA.
  bool on_cuda() const {
    return arch() == taichi::Arch::cuda;
  }
  const InstanceSettings &settings() const {
    return settings_;
  }
  void synchronize();

  // Threads an offloaded task should be launched with. A top-level loop built
  // with IRBuilder must carry this; zero aborts the launch.
  int cpu_threads() const;

  // SNode identifiers issued so far, including those of destroyed layouts.
  int issued_snode_ids() const;

 private:
  InstanceSettings settings_;
  std::unique_ptr<taichi::lang::Program> program_;
};

// One kernel parameter. Scalars are passed by value; arrays are passed as
// engine ndarrays the host can read and write, dense over total_dim axes
// (1 by default; a caller with a multi-axis array passes its rank so the
// registered kernel-argument dimensionality matches what the kernel body's
// IR addresses it with).
struct Param {
  bool is_array{false};
  taichi::lang::DataType dt;
  int total_dim{1};

  static Param scalar(taichi::lang::DataType dt) {
    return Param{false, dt, 1};
  }
  static Param array(taichi::lang::DataType dt, int total_dim = 1) {
    return Param{true, dt, total_dim};
  }
};

// A kernel built from engine IR, compiled once and launched many times.
// Argument ids follow the declaration order of |params|.
enum class MathMode { Default, Strict };
enum class Optimization { Program, Local };
class CompiledKernel {
 public:
  class Invocation {
   public:
    explicit Invocation(taichi::lang::LaunchContextBuilder context)
        : owned_(std::move(context)) {
    }
    explicit Invocation(taichi::lang::LaunchContextBuilder *context)
        : borrowed_(context) {
    }
    taichi::lang::LaunchContextBuilder &get() {
      return owned_ ? *owned_ : *borrowed_;
    }

   private:
    std::optional<taichi::lang::LaunchContextBuilder> owned_;
    taichi::lang::LaunchContextBuilder *borrowed_{};
  };
  CompiledKernel() = default;
  CompiledKernel(CompiledKernel &&other) noexcept;
  CompiledKernel &operator=(CompiledKernel &&other) noexcept;
  CompiledKernel(Runtime &runtime,
                 const std::string &name,
                 std::unique_ptr<taichi::lang::Block> body,
                 const std::vector<Param> &params,
                 MathMode math = MathMode::Default,
                 Optimization optimization = Optimization::Program,
                 // These nodes use explicit activation, including on stores.
                 std::vector<taichi::lang::SNode *> no_activate = {});

  taichi::lang::LaunchContextBuilder make_context();
  Invocation invocation(bool prepared);
  std::size_t prepared_bytes() const;
  // Freeze a completely bound flat scalar/array context using native LLVM
  // ownership. Shapes/arrays cannot change; use native prepared scalar setters.
  void prepare(taichi::lang::LaunchContextBuilder &ctx);
  void launch(taichi::lang::LaunchContextBuilder &ctx);

 private:
  friend struct testing::CompiledKernelAccess;
  Runtime *runtime_{nullptr};
  // Declared before Kernel/context: release the native borrow after both die.
  taichi::lang::CompiledKernelBorrow borrow_;
  std::unique_ptr<taichi::lang::Kernel> kernel_;
  const taichi::lang::CompiledKernelData *compiled_{nullptr};
  std::unique_ptr<taichi::lang::LaunchContextBuilder> bound_context_;
  const taichi::lang::CompiledKernelData &compiled_data() const;
};

inline void argument_int(taichi::lang::LaunchContextBuilder &ctx,
                         int id,
                         std::int64_t value) {
  if (ctx.prepared)
    ctx.set_prepared_int(id, value);
  else
    ctx.set_arg_int({id}, value);
}
inline void argument_float(taichi::lang::LaunchContextBuilder &ctx,
                           int id,
                           double value) {
  if (ctx.prepared)
    ctx.set_prepared_float(id, value);
  else
    ctx.set_arg_float({id}, value);
}

}  // namespace engine
