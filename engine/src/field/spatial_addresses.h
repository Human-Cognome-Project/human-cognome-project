#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace field {

inline constexpr int outer_address_bits = 21;
inline constexpr int local_address_bits = 10;

inline int spatial_cell_exponent(std::uint32_t extent, int bits) {
  if (!extent) return 0;
  return std::max(-126, int(extent >> 23) - 127 - (bits - 2));
}

struct OuterAddress {
  int record{};
  std::uint64_t key{};
  std::array<float, 3> residual{};

  float position(int axis, int exponent) const {
    constexpr int sign = 1 << (outer_address_bits - 1);
    constexpr int mask = 2 * sign - 1;
    const auto lane = int((key >> (axis * outer_address_bits)) & mask);
    const int cell = (lane ^ sign) - sign;
    return cell ? std::ldexp(float(cell), exponent) + residual[axis] : residual[axis];
  }
};

struct LocalAddress {
  int owner{}, record{};
  std::uint32_t key{};
  int cell_exponent{};
};

struct SpatialAddresses {
  int outer_cell_exponent{};
  std::size_t host_bytes{}, backend_bytes{}, readback_bytes{};
  std::vector<OuterAddress> outer;
  std::vector<LocalAddress> local;

  const OuterAddress *anchor(int record) const {
    const auto found = std::lower_bound(outer.begin(), outer.end(), record,
        [](const OuterAddress &row, int slot) { return row.record < slot; });
    return found != outer.end() && found->record == record ? &*found : nullptr;
  }

  std::vector<int> members(int owner, std::uint32_t key) const {
    std::vector<int> records;
    for (const auto &row : local)
      if (row.owner == owner && row.key == key) records.push_back(row.record);
    return records;
  }
};

}  // namespace field
