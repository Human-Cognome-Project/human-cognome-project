// CPU reproducer for #476. Each invocation owns a fresh runtime.
#include "engine/runtime.h"
#include "taichi/program/compile_config.h"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace taichi::lang;

int main(int argc, char **argv) {
  const std::string mode = argc == 2 ? argv[1] : "";
  if (mode != "local" && mode != "program" && mode != "no-cfg") {
    std::fprintf(stderr, "usage: pointer_lookup_probe local|program|no-cfg\n");
    return 2;
  }
  const char *dir = std::getenv("TI_LIB_DIR");
  if (!dir || !*dir) {
    std::fprintf(stderr, "Source the build's engine-env.sh before running the probe.\n");
    return 2;
  }
  engine::InstanceSettings settings;
  settings.cpu_threads = 2;
  settings.read_environment = false;
  if (mode == "no-cfg") default_compile_config.cfg_optimization = false;
  engine::Runtime runtime(settings);
  auto root = std::make_unique<SNode>(0, SNodeType::root);
  auto &branch = root->pointer(Axis(0), 2);
  auto &mask = branch.bitmasked(Axis(0), 32);
  auto &claim = mask.insert_children(SNodeType::place);
  claim.dt = PrimitiveType::i32;
  runtime.program().add_snode_tree(std::move(root), false);

  // Keep the readback in a second kernel so it cannot reuse the probe.
  int out[3]{};
  for (bool read : {false, true}) {
    IRBuilder b;
    auto dst = b.create_ndarray_arg_load({0}, PrimitiveType::i32, 1, 0);
    auto save = [&](int j, Stmt *v) {
      b.create_global_store(b.create_external_ptr(dst, {b.get_int32(j)}), v);
    };
    if (!read) {
      auto op = [&](SNode &node, SNodeOpType type) {
        auto ptr = b.create_global_ptr(&node, {b.get_int32(0)});
        ptr->is_cell_access = true;
        return b.insert(Stmt::make_typed<SNodeOpStmt>(type, &node, ptr));
      };
      save(0, op(mask, SNodeOpType::active_word));
      op(branch, SNodeOpType::activate);
      op(mask, SNodeOpType::activate);
      b.create_global_store(b.create_global_ptr(&claim, {b.get_int32(0)}), b.get_int32(17));
    } else {
      for (int j : {0, 1})
        save(j + 1, b.create_global_load(b.create_global_ptr(&claim, {b.get_int32(32 * j)})));
    }
    auto optimization = read || mode == "local" ? engine::Optimization::Local
                                                : engine::Optimization::Program;
    engine::CompiledKernel kernel(runtime, read ? "read_claim" : "write_claim", b.extract_ir(),
        {engine::Param::array(PrimitiveType::i32)}, engine::MathMode::Strict,
        optimization, {&branch, &mask});
    auto ctx = kernel.make_context();
    ctx.set_arg_external_array_with_shape({0}, reinterpret_cast<uintptr_t>(out), sizeof out, {3});
    kernel.launch(ctx);
    runtime.synchronize();
  }
  std::printf("before=%d live=%d absent=%d\n", out[0], out[1], out[2]);
  return out[0] != 0 || out[1] != 17 || out[2] != 0;
}
