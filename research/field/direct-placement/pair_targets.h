#pragma once

#include <array>
#include <cstdint>

#include "engine/runtime.h"

namespace direct_placement {
using PairPose = std::array<std::array<double, 3>, 2>;
using PairMasses = std::array<std::uint64_t, 2>;
using PairRadii = std::array<float, 2>;

class PairTargets {
 public:
  explicit PairTargets(engine::Runtime &);
  PairPose evaluate(const PairPose &, const PairMasses &, const PairRadii &);

 private:
  taichi::lang::Ndarray geometry_, masses_, targets_, valid_;
  engine::CompiledKernel kernel_;
};
}
