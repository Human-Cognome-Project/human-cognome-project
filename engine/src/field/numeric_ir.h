#pragma once
#include <array>
#include <limits>

#include "engine/precision.h"
#include "field/numerical_profile.h"
namespace field::detail {
inline taichi::lang::DataType real_type(bool wide) {
  return wide ? taichi::lang::PrimitiveType::f64
              : taichi::lang::PrimitiveType::f32;
}
inline taichi::lang::Stmt *real_constant(taichi::lang::IRBuilder &b, bool wide,
                                         double value) {
  return wide ? static_cast<taichi::lang::Stmt *>(b.get_float64(value))
              : b.get_float32(float(value));
}
inline std::array<taichi::lang::Stmt *, 3> centroid_distance_response(
    taichi::lang::IRBuilder &b, const std::array<taichi::lang::Stmt *, 3> &delta,
    taichi::lang::Stmt *mass, double coefficient, bool wide,
    taichi::lang::Stmt *unit = nullptr) {
  using namespace taichi::lang;
  auto *zero = real_constant(b, wide, 0);
  Stmt *largest = zero;
  std::array<AllocaStmt *, 3> displacement{};
  for (int k = 0; k < 3; ++k) {
    displacement[k] = b.create_local_var(real_type(wide));
    b.create_local_store(displacement[k], zero);
    auto *magnitude = b.create_abs(delta[k]);
    largest = b.create_select(b.create_cmp_gt(magnitude, largest), magnitude, largest);
  }
  {
    auto separated = b.get_if_guard(b.create_if(b.create_logical_and(
        b.create_cmp_gt(largest, zero), b.create_cmp_gt(mass, zero))), true);
    std::array<Stmt *, 3> direction{};
    Stmt *sum = zero;
    for (int k = 0; k < 3; ++k) {
      direction[k] = b.create_div(delta[k], largest);
      sum = b.create_add(sum, b.create_mul(direction[k], direction[k]));
    }
    auto *length = b.create_sqrt(sum);
    auto *strength = b.create_mul(real_constant(b, wide, coefficient), mass);
    const auto inverse_square = [&](Stmt *distance) {
      return b.create_div(b.create_div(strength, distance), distance);
    };
    Stmt *scale;
    if (!unit) {
      scale = inverse_square(b.create_mul(largest, length));
    } else {
      auto *response = b.create_local_var(real_type(wide));
      // The direction has length at most sqrt(3). Half the base range
      // leaves room for the final norm without overflowing the conversion.
      auto *safe = b.create_div(real_constant(b, wide, std::numeric_limits<float>::max() / 2), unit);
      auto *project = b.create_if(b.create_cmp_le(largest, safe));
      {
        auto ordinary = b.get_if_guard(project, true);
        auto *distance = b.create_mul(b.create_mul(largest, unit), length);
        b.create_local_store(response, inverse_square(distance));
      }
      {
        auto scoped = b.get_if_guard(project, false);
        const auto divide_by_distance = [&](Stmt *value) {
          return b.create_div(b.create_div(b.create_div(value, unit), largest), length);
        };
        b.create_local_store(response, divide_by_distance(divide_by_distance(strength)));
      }
      scale = b.create_local_load(response);
    }
    for (int k = 0; k < 3; ++k)
      b.create_local_store(displacement[k], b.create_mul(scale, b.create_div(direction[k], length)));
  }
  return {b.create_local_load(displacement[0]), b.create_local_load(displacement[1]),
          b.create_local_load(displacement[2])};
}
inline taichi::lang::Stmt *source_ratio(taichi::lang::IRBuilder &b,
                                        taichi::lang::ArgLoadStmt *ratios,
                                        taichi::lang::Stmt *row, int stride,
                                        taichi::lang::DataType d = taichi::lang::PrimitiveType::f64) {
  const auto load = [&](int column) {
    return b.create_cast(
        b.create_global_load(b.create_external_ptr(
            ratios, {b.create_add(row, b.get_int32(column * stride))})),
        d);
  };
  return b.create_div(load(0), load(1));
}
inline taichi::lang::Stmt *publish_position(taichi::lang::IRBuilder &b,
                                            taichi::lang::Stmt *x, int bits) {
  return engine::numeric::truncate_position(
             b, x,
             {engine::numeric::Real::F64, engine::numeric::Real::F64, bits})
      .value;
}
inline taichi::lang::Stmt *publish_retained_float(taichi::lang::IRBuilder &b,
                                                  taichi::lang::Stmt *x) {
  using namespace taichi::lang;
  auto *bits = b.create_bit_cast(x, PrimitiveType::u32);
  // An odd FP32 significand is exactly halfway between the retained values.
  // Add the parity of the retained bit before clearing the discarded bit.
  auto *parity = b.create_and(b.create_shr(bits, b.get_uint32(1)), b.get_uint32(1));
  auto *rounded = b.create_and(b.create_add(bits, parity), b.get_uint32(0xfffffffeU));
  return b.create_bit_cast(rounded, PrimitiveType::f32);
}
inline taichi::lang::Stmt *publish_retained_directional(
    taichi::lang::IRBuilder &b, taichi::lang::Stmt *position,
    taichi::lang::Stmt *displacement, taichi::lang::Stmt *ordinary_target) {
  using namespace taichi::lang;
  auto *current = b.create_bit_cast(position, PrimitiveType::u32);
  auto *request = b.create_bit_cast(displacement, PrimitiveType::u32);
  auto *zero = b.get_uint32(0);
  auto *one = b.get_uint32(1);
  auto *two = b.get_uint32(2);
  auto *sign = b.get_uint32(0x80000000U);
  auto *magnitude = b.get_uint32(0x7fffffffU);
  auto *current_magnitude = b.create_and(current, magnitude);
  auto *request_magnitude = b.create_and(request, magnitude);
  auto *positive = b.create_cmp_eq(b.create_and(request, sign), zero);

  // At 2^-102 or above, a nonzero FastTwoSum increment is normal. Below
  // that boundary, the operands fit exactly in i64 units of 2^-149, so
  // publication can recover a subnormal sum even on a flush-to-zero backend.
  auto *target_bits = b.create_local_var(PrimitiveType::u32);
  auto *past_target = b.create_local_var(PrimitiveType::i32);
  auto *small = b.create_if(b.create_logical_and(
      b.create_cmp_lt(current_magnitude, b.get_uint32(25U << 23)),
      b.create_cmp_lt(request_magnitude, b.get_uint32(25U << 23))));
  {
    auto exact = b.get_if_guard(small, true);
    const auto units = [&](Stmt *bits) -> Stmt * {
      auto *exponent = b.create_and(b.create_shr(bits, b.get_uint32(23)), b.get_uint32(0xffU));
      auto *normal = b.create_cmp_ne(exponent, zero);
      auto *fraction = b.create_and(bits, b.get_uint32(0x007fffffU));
      auto *significand = b.create_select(normal, b.create_or(fraction, b.get_uint32(1U << 23)), fraction);
      auto *places = b.create_sub(b.create_select(normal, exponent, one), one);
      auto *absolute = b.create_shl(b.create_cast(significand, PrimitiveType::i64),
                                    b.create_cast(places, PrimitiveType::i64));
      return b.create_select(b.create_cmp_eq(b.create_and(bits, sign), zero),
                             absolute, b.create_sub(b.get_int64(0), absolute));
    };
    auto *sum = b.create_add(units(current), units(request));
    auto *scaled = b.create_cast(sum, PrimitiveType::f32);
    auto *nearest = b.create_cast(scaled, PrimitiveType::i64);
    auto *scaled_bits = b.create_bit_cast(scaled, PrimitiveType::u32);
    auto *absolute = b.create_abs(sum);
    auto *subnormal = b.create_or(b.create_and(scaled_bits, sign), b.create_cast(absolute, PrimitiveType::u32));
    b.create_local_store(target_bits, b.create_select(b.create_cmp_lt(absolute, b.get_int64(1 << 23)),
        subnormal, b.create_sub(scaled_bits, b.get_uint32(149U << 23))));
    b.create_local_store(past_target, b.create_select(positive, b.create_cmp_gt(sum, nearest),
                                                               b.create_cmp_lt(sum, nearest)));
  }
  {
    auto ordinary = b.get_if_guard(small, false);
    auto *current_larger = b.create_cmp_ge(current_magnitude, request_magnitude);
    auto *larger = b.create_select(current_larger, position, displacement);
    auto *smaller = b.create_select(current_larger, displacement, position);
    auto *smaller_bits = b.create_select(current_larger, request, current);
    auto *increment = b.create_sub(ordinary_target, larger);
    auto *increment_is_zero = b.create_cmp_eq(b.create_and(b.create_bit_cast(increment, PrimitiveType::u32), magnitude), zero);
    // Compare the operands of the last FastTwoSum subtraction for its sign.
    // With a zero increment the smaller operand itself is the remainder.
    auto *small_in_direction = b.create_logical_and(
        b.create_cmp_ne(b.create_and(smaller_bits, magnitude), zero),
        b.create_cmp_eq(b.create_and(b.create_xor(smaller_bits, request), sign), zero));
    b.create_local_store(past_target, b.create_select(increment_is_zero, small_in_direction,
        b.create_select(positive, b.create_cmp_gt(smaller, increment), b.create_cmp_lt(smaller, increment))));
    b.create_local_store(target_bits, b.create_bit_cast(ordinary_target, PrimitiveType::u32));
  }
  auto *target = b.create_local_load(target_bits);

  // At an odd target the next retained value is one ordinary FP32 step away.
  // At an even target it is two steps away and only needed past that target.
  auto *discarded = b.create_and(target, one);
  auto *step = b.create_sub(two, discarded);
  auto *outward = b.create_cmp_eq(b.create_and(b.create_xor(target, request), sign), zero);
  auto *adjacent = b.create_select(outward, b.create_add(target, step), b.create_sub(target, step));
  adjacent = b.create_select(b.create_cmp_eq(b.create_and(target, magnitude), zero),
                             b.create_or(b.create_and(request, sign), two), adjacent);
  auto *rounds = b.create_logical_or(b.create_cmp_ne(discarded, zero), b.create_local_load(past_target));
  auto *published = b.create_select(rounds, adjacent, target);
  return b.create_bit_cast(b.create_select(b.create_cmp_eq(request_magnitude, zero),
                                         current, published), PrimitiveType::f32);
}
inline std::vector<engine::Param> ratio_parameters(
    std::initializer_list<engine::Param> p, bool exact) {
  std::vector<engine::Param> out(p);
  if (exact)
    out.push_back(engine::Param::array(taichi::lang::PrimitiveType::u64));
  return out;
}
inline taichi::lang::Stmt *supported_real(taichi::lang::IRBuilder &b,
                                          taichi::lang::Stmt *x,
                                          bool wide = true) {
  if (!wide) {
    auto *bits = b.create_and(b.create_bit_cast(x, taichi::lang::PrimitiveType::u32),
                              b.get_uint32(0x7fffffffU));
    return b.create_cmp_lt(bits, b.get_uint32(0x7f800000U));
  }
  auto *bits =
      b.create_and(b.create_bit_cast(x, taichi::lang::PrimitiveType::u64),
                   b.get_uint64(0x7fffffffffffffffULL));
  auto *exponent = b.create_and(bits, b.get_uint64(0x7ff0000000000000ULL));
  return b.create_logical_or(
      b.create_cmp_eq(bits, b.get_uint64(0)),
      b.create_logical_and(
          b.create_cmp_ne(exponent, b.get_uint64(0)),
          b.create_cmp_ne(exponent, b.get_uint64(0x7ff0000000000000ULL))));
}
inline void mark_nonfinite(taichi::lang::IRBuilder &b,
                           taichi::lang::ArgLoadStmt *c, taichi::lang::Stmt *x,
                           int index, bool wide = true) {
  auto guard = b.get_if_guard(
      b.create_if(b.create_logical_not(supported_real(b, x, wide))), true);
  b.create_atomic_add(b.create_external_ptr(c, {b.get_int32(index)}),
                      b.get_int64(1));
}
// Transient integrated motion may underflow before position publication. NaN
// and infinity remain errors; retained state is checked normal-or-zero below.
inline void mark_nonfinite_motion(taichi::lang::IRBuilder &b,
                                  taichi::lang::ArgLoadStmt *c,
                                  taichi::lang::Stmt *x, int index) {
  auto *exponent = b.create_and(
      b.create_bit_cast(x, taichi::lang::PrimitiveType::u64),
      b.get_uint64(0x7ff0000000000000ULL));
  auto guard = b.get_if_guard(b.create_if(b.create_cmp_eq(
      exponent, b.get_uint64(0x7ff0000000000000ULL))), true);
  b.create_atomic_add(b.create_external_ptr(c, {b.get_int32(index)}),
                      b.get_int64(1));
}
}  // namespace field::detail
