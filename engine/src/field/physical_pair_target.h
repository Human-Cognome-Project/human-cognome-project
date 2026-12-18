#pragma once

#include "field/numeric_ir.h"

namespace field::detail {
struct PhysicalPairTarget {
  std::array<taichi::lang::Stmt *, 3> first, second;
  taichi::lang::Stmt *valid;
};

inline PhysicalPairTarget physical_pair_target(taichi::lang::IRBuilder &b,
    const std::array<taichi::lang::Stmt *, 3> &a,
    const std::array<taichi::lang::Stmt *, 3> &c,
    taichi::lang::Stmt *ma, taichi::lang::Stmt *mc, taichi::lang::Stmt *span) {
  using namespace taichi::lang;
  const auto f = PrimitiveType::f32;
  std::array<Stmt *, 3> delta{};
  Stmt *squared = b.get_float32(0);
  for (int axis = 0; axis < 3; ++axis) {
    delta[axis] = b.create_sub(c[axis], a[axis]);
    squared = b.create_add(squared, b.create_mul(delta[axis], delta[axis]));
  }
  auto *distance = b.create_sqrt(squared);
  auto *defined = b.create_logical_and(b.create_cmp_gt(squared, b.get_float32(0)),
      supported_real(b, distance, false));
  auto *denominator = b.create_select(defined, distance, b.get_float32(1));
  auto *gap = b.create_sub(distance, span);
  auto *total = b.create_cast(b.create_add(ma, mc), f);
  auto *step_a = b.create_mul(b.create_div(b.create_cast(mc, f), total), gap);
  auto *step_c = b.create_mul(b.create_div(b.create_cast(ma, f), total), gap);
  PhysicalPairTarget targets{{}, {}, defined};
  for (int axis = 0; axis < 3; ++axis) {
    auto *direction = b.create_div(delta[axis], denominator);
    targets.first[axis] = b.create_add(a[axis], b.create_mul(step_a, direction));
    targets.second[axis] = b.create_sub(c[axis], b.create_mul(step_c, direction));
    targets.valid = b.create_logical_and(targets.valid, supported_real(b, targets.first[axis], false));
    targets.valid = b.create_logical_and(targets.valid, supported_real(b, targets.second[axis], false));
  }
  return targets;
}
}  // namespace field::detail
