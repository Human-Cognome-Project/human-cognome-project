#pragma once

#include <array>
#include <vector>

#include "engine/runtime.h"

namespace ordered_codes {
using Point = std::array<float,3>;

struct CodeFrame {
  int centre;
  std::vector<int> bytes;
};

// All position lanes are in base units. Bytes have equal mass and radius 1.
inline constexpr double byte_span = 2;
inline constexpr double contact_allowance = 0x1p-19;

class Projection {
 public:
  Projection(engine::Runtime &, int bodies, const std::vector<CodeFrame> &);
  void operator()(taichi::lang::Ndarray &accepted, taichi::lang::Ndarray &candidate,
                  taichi::lang::Ndarray &work);
  Point proposal(int record) const;
  const std::vector<int> &contact_masks() const { return masks_; }
  std::uint64_t work_bound() const { return work_bound_; }

 private:
  int bodies_;
  std::vector<float> proposals_;
  std::vector<int> masks_;
  taichi::lang::Ndarray proposal_words_, contact_words_;
  engine::CompiledKernel kernel_;
  std::uint64_t work_bound_{};
};
}
