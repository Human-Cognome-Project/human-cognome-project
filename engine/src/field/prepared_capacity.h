#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>

#include "field/numerical_profile.h"

namespace taichi { enum class Arch : int; }

namespace field {
enum class Budget {
  Potential,
  Particles,
  Fields,
  Participation,
  Contacts,
  References,
  Focus,
  Batch,
  ScratchBytes,
  GeometryWork,  // Pair tests and deterministic source/union ordering tests.
  CascadeNodes,
  CascadeLinks,   // Hierarchy links or explicit retained member frames.
  CascadeReferences,
  CascadeLevels,  // Dependency rounds, not conceptual LoD or SNode depth.
  CascadeWork,
  CascadeCoverage,  // Unique node/occurrence coverage entries; zero disables
                    // weighted binds.
  LiveResponses,    // Explicit installed-hierarchy recipient references; zero
                    // leaves the existing execution and reservation unchanged.
  TickWork,         // Candidate copies, numerical phases and publication.
  PlacementWork,    // Validated source staging, occupancy and bounded search.
  PlacementCells,   // Simultaneously unresolved interval boxes.
  BootstrapCommands,  // Complete initial transaction, independent of Batch.
  OpeningCommands,  // Optional host backing width for the current retained exposure.
  OwnerMetadataBytes,
  OwnerAllocationWork,
  HostAllocationBytes,
  FieldPotential,  // Optional retained field address extent, independent of record slots.
  Count
};
struct BudgetDemand {
  // Potential means required address extent, not population or coordinates.
  std::array<std::uint64_t, static_cast<std::size_t>(Budget::Count)> values{};
  std::uint64_t &operator[](Budget kind) {
    return values[static_cast<std::size_t>(kind)];
  }
  std::uint64_t operator[](Budget kind) const {
    return values[static_cast<std::size_t>(kind)];
  }
};
struct BudgetFailure {
  Budget budget{Budget::Count};
  std::uint64_t required{0}, capacity{0};
  const char *allocation{};
  bool capacity_known{true};
  bool required_known{true};
  bool exhausted() const {
    return budget != Budget::Count;
  }
};
const char *budget_name(Budget budget);
class CapacityError final : public std::invalid_argument {
 public:
  explicit CapacityError(BudgetFailure failure)
      : std::invalid_argument(budget_name(failure.budget)), failure(failure) {
  }
  const BudgetFailure failure;
};
class HostAllocationError final : public std::bad_alloc {
 public:
  explicit HostAllocationError(const char *allocation) noexcept
      : failure{Budget::HostAllocationBytes,0,0,allocation,false,false} {}
  HostAllocationError(const char *allocation, std::size_t bytes) noexcept
      : failure{Budget::HostAllocationBytes,bytes,0,allocation,false} {}
  const BudgetFailure failure;
};
struct DenseShape {
  const char *name;
  std::size_t rows, stride, element_bytes, bytes;
};

enum class PreparedHierarchyMode {
  ExpressedTree, ScopedNibbleBootstrap, ScopedEndpointBootstrap, ScopedCatalogue,
  CrossLanguageCatalogue, IndependentFields, ComposedObjects
};
enum class PreparedMotion { ForceVelocity, DirectTarget };
enum class RetainedResponse { CentreOffset, Cohesion, CohesionAndSeparation };
// Local displacement for unit source mass at one local distance unit.
inline constexpr float centroid_stream_strength = 0x1p-20f;

// Checked logical limits and current numerical layout arithmetic only. Does
// not allocate backing, bind kernels, or certify scratch for a future batch.
class PreparedCapacity {
 public:
  // Owned position output assumes accepted XYZ is writable only through
  // validated tick, admission and rebase operations.
  explicit PreparedCapacity(BudgetDemand limits, NumericalProfile profile = {},
      PreparedHierarchyMode hierarchy = PreparedHierarchyMode::ExpressedTree,
      PreparedMotion motion = PreparedMotion::ForceVelocity,
      bool owned_positions = false,
      RetainedResponse response = RetainedResponse::CentreOffset);
  const NumericalProfile &profile() const { return profile_; }
  bool supports_backend(taichi::Arch arch) const;
  PreparedHierarchyMode hierarchy_mode() const { return hierarchy_; }
  PreparedMotion motion() const { return motion_; }
  RetainedResponse retained_response() const { return response_; }
  bool distance_targets() const { return response_ != RetainedResponse::CentreOffset; }
  bool separates_peers() const { return response_ == RetainedResponse::CohesionAndSeparation; }
  bool composed_objects() const { return hierarchy_ == PreparedHierarchyMode::ComposedObjects; }
  bool independent_fields() const {
    return hierarchy_ == PreparedHierarchyMode::IndependentFields || composed_objects();
  }
  bool direct_targets() const { return motion_ == PreparedMotion::DirectTarget; }
  bool owned_positions() const { return owned_positions_; }
  bool scoped_rows() const {
    return hierarchy_ != PreparedHierarchyMode::ExpressedTree && !independent_fields();
  }
  bool editable_scopes() const {
    return hierarchy_ == PreparedHierarchyMode::ScopedCatalogue || separate_membership_roots();
  }
  bool separate_membership_roots() const { return hierarchy_ == PreparedHierarchyMode::CrossLanguageCatalogue; }
  bool scoped_responses() const {
    return hierarchy_ == PreparedHierarchyMode::ScopedEndpointBootstrap || editable_scopes();
  }
  const BudgetDemand &limits() const {
    return limits_;
  }
  BudgetFailure check(const BudgetDemand &demand) const;
  // Logical width shared by bootstrap and edit transactions.
  std::uint64_t command_capacity() const;
  std::uint64_t initial_command_capacity() const;
  std::uint64_t record_batch_capacity(Budget records) const;
  std::uint64_t field_potential() const;
  PreparedCapacity with_retained_extent(std::uint64_t particles, std::uint64_t fields,
      std::uint64_t participation, std::uint64_t commands = 0) const;
  // The existing Harness/Activity array families at fixed capacity strides.
  // Native masks/map metadata, host mirrors, prospective indexes, reference
  // buffers and batch scratch require separate actual backing measurements.
  std::array<DenseShape, 22> numerical_shapes() const;
  std::size_t numerical_bytes() const;

 private:
  BudgetDemand limits_;
  NumericalProfile profile_;
  PreparedHierarchyMode hierarchy_;
  PreparedMotion motion_;
  bool owned_positions_;
  RetainedResponse response_;
};
}  // namespace field
