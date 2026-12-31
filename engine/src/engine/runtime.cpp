#include "engine/runtime.h"

#include "taichi/program/compile_config.h"
#include "taichi/runtime/llvm/kernel_launcher.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace engine {

using namespace taichi::lang;

Runtime::Runtime(const InstanceSettings &settings) : settings_(settings) {
#if !defined(TI_WITH_CUDA)
  if (settings_.cuda) {
    throw std::runtime_error(
        "CUDA requested, but the matched Taichi build was compiled without "
        "CUDA");
  }
#endif
  // A Program copies the global default configuration when it is constructed,
  // so any setting has to be in place before that call. The global is saved
  // and restored around it, so one instance settings do not leak into the
  // next one in the same process.
  const CompileConfig saved = default_compile_config;
  if (settings_.read_environment) {
    // Only the C API calls this for itself; a native caller has to.
    default_compile_config.apply_llvm_runtime_environment();
  }
  if (settings_.snode_capacity) {
    default_compile_config.llvm_snode_capacity = *settings_.snode_capacity;
  }
  if (settings_.snode_tree_capacity) {
    default_compile_config.llvm_snode_tree_capacity =
        *settings_.snode_tree_capacity;
  }
  if (settings_.device_memory_gb) {
    default_compile_config.device_memory_GB = *settings_.device_memory_gb;
  }
  if (settings_.cpu_threads) {
    default_compile_config.cpu_max_num_threads = *settings_.cpu_threads;
  }
  try {
    program_ = std::make_unique<Program>(settings_.cuda ? taichi::Arch::cuda
                                                        : taichi::Arch::x64);
  } catch (const std::string &error) {
    // The fork reports fatal errors (for example a CUDA driver that refuses
    // to initialize because no device is visible) by throwing a bare string.
    default_compile_config = saved;
    throw std::runtime_error("engine initialization failed: " + error);
  } catch (...) {
    default_compile_config = saved;
    throw;
  }
  default_compile_config = saved;
  try {
    program_->materialize_runtime();
  } catch (const std::string &error) {
    // Same bare-string convention as above.
    throw std::runtime_error("engine initialization failed: " + error);
  }
}

Runtime::~Runtime() {
  if (program_) {
    program_->finalize();
  }
}

void Runtime::synchronize() {
  program_->synchronize();
}

int Runtime::cpu_threads() const {
  return program_->compile_config().cpu_max_num_threads;
}

int Runtime::issued_snode_ids() const {
  return SNode::counter;
}

CompiledKernel::CompiledKernel(Runtime &runtime,
                               const std::string &name,
                               std::unique_ptr<Block> body,
                               const std::vector<Param> &params,
                               MathMode math,
                               Optimization optimization,
                               std::vector<SNode *> no_activate)
    : runtime_(&runtime) {
  Program &program = runtime.program();
  kernel_ = std::make_unique<Kernel>(program, std::move(body), name);
  kernel_->no_activate = std::move(no_activate);
  for (const Param &param : params) {
    if (param.is_array) {
      kernel_->insert_ndarray_param(param.dt, param.total_dim);
    } else {
      kernel_->insert_scalar_param(param.dt);
    }
  }
  kernel_->finalize_params();
  kernel_->finalize_rets();
  auto config = program.compile_config();
  if (math == MathMode::Strict)
    config.fast_math = false;
  // Native local simplification remains enabled. Large interval-search graphs
  // can omit optional whole-kernel CSE/CFG passes without changing LLVM's
  // external optimization level or other kernels' Program configuration.
  if (optimization == Optimization::Local) {
    config.opt_level = 0;
    config.cfg_optimization = false;
  }
  if (runtime.arch() == taichi::Arch::x64) {
    borrow_ = program.compile_kernel_borrow(config, program.get_device_caps(), *kernel_);
    compiled_ = &borrow_.get();
  } else {
    compiled_ = &program.compile_kernel(config, program.get_device_caps(), *kernel_);
  }
}

CompiledKernel::CompiledKernel(CompiledKernel &&other) noexcept {
  *this = std::move(other);
}

CompiledKernel &CompiledKernel::operator=(CompiledKernel &&other) noexcept {
  if (this != &other) {
    bound_context_.reset();
    kernel_.reset();
    borrow_ = std::move(other.borrow_);
    runtime_ = std::exchange(other.runtime_, nullptr);
    compiled_ = std::exchange(other.compiled_, nullptr);
    kernel_ = std::move(other.kernel_);
    bound_context_ = std::move(other.bound_context_);
  }
  return *this;
}

const CompiledKernelData &CompiledKernel::compiled_data() const {
  if (borrow_.has_record()) return borrow_.get();
  if (!compiled_) throw std::logic_error("compiled kernel is empty");
  return *compiled_;
}

LaunchContextBuilder CompiledKernel::make_context() {
  (void)compiled_data();
  if (!kernel_) throw std::logic_error("compiled kernel is empty");
  return kernel_->make_launch_context();
}

void CompiledKernel::launch(LaunchContextBuilder &ctx) {
  if (&ctx == bound_context_.get() && !ctx.prepared)
    prepare(ctx);
  const auto &data = compiled_data();
  runtime_->program().launch_kernel(data, ctx);
}

CompiledKernel::Invocation CompiledKernel::invocation(bool reusable) {
  if (!reusable)
    return Invocation(make_context());
  if (!bound_context_)
    bound_context_ = std::make_unique<LaunchContextBuilder>(make_context());
  return Invocation(bound_context_.get());
}

std::size_t CompiledKernel::prepared_bytes() const {
  if (!bound_context_ || !bound_context_->prepared)
    return 0;
  const auto &c = *bound_context_;
  return c.arg_buffer_size + c.result_buffer_size + c.prepared->device_bytes +
         c.prepared->host_bytes +
         c.array_bindings.capacity() *
             sizeof(LaunchContextBuilder::ArrayBinding) +
         c.prepared->scalars.capacity() *
             sizeof(LaunchContextBuilder::Prepared::Scalar);
}

void CompiledKernel::prepare(LaunchContextBuilder &ctx) {
  const auto &data = compiled_data();
  // Native preparation verifies the original Kernel/Program and target ABI;
  // wrappers cannot stamp a foreign context with this kernel's launch ID.
  auto &launcher =
      runtime_->program().get_program_impl()->get_kernel_launcher();
  dynamic_cast<taichi::lang::LLVM::KernelLauncher &>(launcher).prepare_kernel(
      data, ctx);
}

}  // namespace engine
