#include "pair_targets.h"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "engine/transfer.h"
#include "field/physical_pair_target.h"

namespace direct_placement {
using namespace taichi::lang;

PairTargets::PairTargets(engine::Runtime &runtime)
    : geometry_(&runtime.program(), PrimitiveType::f32, {2,4}),
      masses_(&runtime.program(), PrimitiveType::u64, {2}),
      targets_(&runtime.program(), PrimitiveType::f32, {2,3}),
      valid_(&runtime.program(), PrimitiveType::i32, {1}) {
  IRBuilder b;
  const auto f = PrimitiveType::f32, u = PrimitiveType::u64, i = PrimitiveType::i32;
  auto *geometry = b.create_ndarray_arg_load({0}, f, 2, 0);
  auto *masses = b.create_ndarray_arg_load({1}, u, 1, 0);
  auto *targets = b.create_ndarray_arg_load({2}, f, 2, 0);
  auto *valid = b.create_ndarray_arg_load({3}, i, 1, 0);
  const auto cell = [&](ArgLoadStmt *a, int body, int column) {
    return b.create_external_ptr(a, {b.get_int32(body), b.get_int32(column)});
  };
  const auto load = [&](int body, int column) {
    return b.create_global_load(cell(geometry, body, column));
  };
  const auto mass = [&](int body) {
    return b.create_global_load(b.create_external_ptr(masses, {b.get_int32(body)}));
  };
  std::array<Stmt *, 3> a{}, c{};
  for (int axis = 0; axis < 3; ++axis) {
    a[axis] = load(0, axis);
    c[axis] = load(1, axis);
  }
  auto *span = b.create_add(load(0,3), load(1,3));
  const auto contact = field::detail::physical_pair_target(b, a, c, mass(0), mass(1), span);
  for (int axis = 0; axis < 3; ++axis) {
    b.create_global_store(cell(targets,0,axis), contact.first[axis]);
    b.create_global_store(cell(targets,1,axis), contact.second[axis]);
  }
  b.create_global_store(b.create_external_ptr(valid,{b.get_int32(0)}), b.create_cast(contact.valid,i));
  using Arg = engine::Param;
  kernel_ = engine::CompiledKernel(runtime, "binary_contact_targets", b.extract_ir(),
      {Arg::array(f,2),Arg::array(u),Arg::array(f,2),Arg::array(i)}, engine::MathMode::Strict);
}

PairPose PairTargets::evaluate(const PairPose &pose, const PairMasses &masses,
                               const PairRadii &radii) {
  if (!masses[0] || !masses[1] || masses[0] > std::numeric_limits<std::uint64_t>::max() - masses[1])
    throw std::invalid_argument("binary contact targets require positive masses with a representable sum");
  std::array<std::array<float,4>,2> geometry{};
  for (int body = 0; body < 2; ++body) {
    if (!(radii[body] > 0) || !std::isfinite(radii[body]))
      throw std::invalid_argument("binary contact targets require positive occupied radii");
    for (int axis = 0; axis < 3; ++axis) geometry[body][axis] = float(pose[body][axis]);
    geometry[body][3] = radii[body];
  }
  engine::upload(geometry_, geometry.data(), sizeof(geometry));
  engine::upload(masses_, masses.data(), sizeof(masses));
  auto call = kernel_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    ctx.set_arg_ndarray({0}, geometry_);
    ctx.set_arg_ndarray({1}, masses_);
    ctx.set_arg_ndarray({2}, targets_);
    ctx.set_arg_ndarray({3}, valid_);
  }
  kernel_.launch(ctx);
  std::int32_t valid{};
  engine::readback(valid_, &valid, sizeof(valid));
  if (!valid) throw std::runtime_error("the native pair did not have a supported contact axis and targets");
  std::array<std::array<float,3>,2> target_words{};
  engine::readback(targets_, target_words.data(), sizeof(target_words));
  PairPose out{};
  for (int body = 0; body < 2; ++body)
    for (int axis = 0; axis < 3; ++axis) out[body][axis] = target_words[body][axis];
  return out;
}
}
