#pragma once

#include <cstdint>
#include <limits>
#include "field/prepared_geometry.h"
#include "field/prepared_update.h"

namespace field {
enum class TickStatus {
  Ok,
  Unsupported,
  Stale,
  Unready,
  InvalidInput,
  InvalidNumerics,
  CapacityExhausted
};
struct TickPositionCounts {
  std::uint64_t generation{}, validated_xyz_bytes{}, published_xyz_bytes{},
      delivered_bytes{};
  std::size_t changed{}, invalid{};
};
struct TickPositionUpdate {
  engine::RecordHandle body;
  // An absent position identifies an evaluated but invalid triple.
  std::optional<std::array<float,3>> xyz;
};
class TickPositionView {
 public:
  std::size_t size() const { return size_; }
  TickPositionUpdate at(std::size_t) const;

 private:
  friend class Harness;
  const std::array<std::int32_t,4> *rows_{};
  const engine::RecordHandle *headers_{};
  std::size_t size_{};
};
// Attempt diagnostics are separate from Harness::demand(), which always
// describes the last successfully published tick.
struct TickResult {
  NumericalProfile numerical_profile{};
  TickStatus status{TickStatus::Unready};
  BudgetFailure failure{};
  std::uint64_t context{}, generation{}, completed_ticks{};
  std::uint64_t required_work{}, copy_values{}, numerical_work_bound{},
      selection_work_bound{}, geometry_work{}, synchronizations{},
      readback_bytes{};
  bool coverage_changed{};
  // Attempt diagnostics only: query remains zero and is not an inspection
  // token.
  GeometryResult current, candidate;
  // An insertion publication after the completed numerical phase of this tick.
  std::optional<UpdateResult> insertion;
  double insertion_publication_ms{};
  // Only present for a completed tick with owned FP32 position results.
  std::optional<TickPositionCounts> positions;
};
}  // namespace field
