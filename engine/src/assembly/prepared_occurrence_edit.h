#pragma once
#include <array>
#include <vector>
#include "assembly/letter_projection.h"
#include "assembly/preparation_work.h"
#include "field/prepared_update.h"

namespace assembly {
// A live root copied from one of the immutable declared roots.
struct PreparedRootClone {
  std::uint64_t entry{}, template_entry{};
};

// Change live presence in this study. A new root occurrence must name a
// declared root template; its exact definition, mass, geometry and field
// participation are reused. No definition or exposure replacement is implied.
// A declared destination always keeps its original template, including after
// its retired instance metadata slot has been reused for another identity.
// Select a template explicitly or by exact definition pin. A pin must match a
// known destination's template while its occurrence metadata is retained.
struct PreparedOccurrenceEdit {
  OccurrenceKey occurrence;
  bool present{};
  std::uint64_t expected_generation{};
  std::uint64_t preparation_work{UINT64_MAX};
  std::uint64_t placement_work{UINT64_MAX}, placement_cells{UINT64_MAX}, hierarchy_work{UINT64_MAX};
  std::optional<OccurrenceKey> clone_from{};
  std::optional<warm::ToolRef> definition_pin{};
  // In independent fields, stage this start for the next completed tick.
  std::optional<std::array<double,3>> insertion_point{};
};
struct PreparedOccurrenceEditResult {
  field::UpdateResult publication;
  detail::PreparationResult preparation;
  bool queued{};
  double preparation_ms{}, preflight_ms{};
};
struct PreparedLodEdit {
  warm::Exposure exposure{warm::Exposure::Aggregate};
  std::uint64_t expected_generation{};
  std::uint64_t preparation_work{UINT64_MAX}, placement_work{UINT64_MAX},
      placement_cells{UINT64_MAX}, hierarchy_work{UINT64_MAX};
};
struct PreparedComposedEdit {
  std::uint64_t entry{}, expected_generation{};
  std::vector<warm::OccurrencePath> paths; // Empty selects the folded aggregate.
  std::uint64_t preparation_work{UINT64_MAX}, placement_work{UINT64_MAX},
      hierarchy_work{UINT64_MAX};
};
}  // namespace assembly
