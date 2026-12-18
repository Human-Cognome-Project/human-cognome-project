#pragma once

#include "projection.h"

namespace ordered_codes {

struct OrderedSlot {
  int record;
  std::uint64_t weight;
};

struct ResponseReading {
  float mass;
  Point centre;
  Point toward;
};

struct SlotReading {
  ResponseReading group, before, after;
  Point displacement;
};

class OrderedOpposition {
 public:
  OrderedOpposition(engine::Runtime &, const std::array<OrderedSlot,3> &, int field);
  void apply(taichi::lang::Ndarray &accepted, taichi::lang::Ndarray &candidate,
             taichi::lang::Ndarray &work, taichi::lang::Ndarray &group, float sideways);
  SlotReading reading(int ordinal) const;
  static constexpr std::uint64_t work_bound = 3*4096;

 private:
  static constexpr int row_words = 3*7+3;
  std::array<std::array<float,row_words>,3> readings_{};
  taichi::lang::Ndarray trace_;
  engine::CompiledKernel kernel_;
};
}
