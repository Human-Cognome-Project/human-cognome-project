#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace field {
enum class NumericalKind { LegacyF32, TrialF64, RetainedF32 };
enum class RetainedRounding { NearestEven, Directional };
enum class RetainedFrameTransport { Published, Requested };
struct NumericalProfile {
  NumericalKind kind{NumericalKind::LegacyF32};
  int body_fraction_bits{52}, field_fraction_bits{52};
  RetainedRounding retained_rounding{RetainedRounding::NearestEven};
  RetainedFrameTransport retained_frame_transport{RetainedFrameTransport::Published};
  static NumericalProfile trial(int body_bits = 52, int field_bits = 52) {
    NumericalProfile p{NumericalKind::TrialF64, body_bits, field_bits};
    p.validate();
    return p;
  }
  bool wide() const { return kind == NumericalKind::TrialF64; }
  // Prepared ticks and their exact source tables are independent of real width.
  bool transactional() const { return kind != NumericalKind::LegacyF32; }
  bool retained_float() const { return kind == NumericalKind::RetainedF32; }
  static NumericalProfile retained(RetainedRounding rounding = RetainedRounding::NearestEven,
      RetainedFrameTransport transport = RetainedFrameTransport::Published) {
    return {NumericalKind::RetainedF32, 22, 23, rounding, transport};
  }
  std::size_t bytes() const { return wide() ? sizeof(double) : sizeof(float); }
  static bool exact_float(double x) {
    constexpr auto limit = std::numeric_limits<float>::max();
    return x >= -limit && x <= limit && double(static_cast<float>(x)) == x;
  }
  static bool supported_real(double x) {
    std::uint64_t bits;
    std::memcpy(&bits, &x, sizeof(bits));
    bits &= 0x7fffffffffffffffULL;
    const auto exponent = bits & 0x7ff0000000000000ULL;
    return bits == 0 || (exponent && exponent != 0x7ff0000000000000ULL);
  }
  void validate() const {
    if ((kind != NumericalKind::LegacyF32 && kind != NumericalKind::TrialF64 && !retained_float()) ||
        body_fraction_bits < 0 || body_fraction_bits > 52 ||
        field_fraction_bits < 0 || field_fraction_bits > 52 ||
        (!transactional() && (body_fraction_bits != 52 || field_fraction_bits != 52)) ||
        (retained_float() && (body_fraction_bits != 22 || field_fraction_bits != 23)) ||
        (retained_rounding != RetainedRounding::NearestEven &&
         (!retained_float() || retained_rounding != RetainedRounding::Directional)) ||
        (retained_frame_transport != RetainedFrameTransport::Published &&
         (!retained_float() || retained_frame_transport != RetainedFrameTransport::Requested)))
      throw std::invalid_argument("unsupported numerical profile");
  }
};
}  // namespace field
