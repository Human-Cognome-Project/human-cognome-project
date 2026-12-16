#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "engine/record_map.h"
#include "field/prepared_capacity.h"
#include "field/prepared_geometry.h"
#include "field/prepared_update.h"
#include "field/real_buffer.h"

namespace field::detail {
struct RelationshipHeader {
  engine::RecordHandle first, second;
  std::uint64_t ordinal{};
  float share{};
};
struct PreparedCounts {
  std::size_t particles{}, fields{}, edges{}, contacts{}, focus{};
  std::size_t references() const {
    return particles + fields + 2 * edges + 2 * contacts + focus;
  }
};
struct SourceProjection {
  PreparedCounts counts;
  std::size_t particle_claims{}, field_claims{};
};
struct StorageExtent {
  const char *name;
  std::size_t count, element_bytes, copies, bytes;
};

// Host source ledger and validation scratch shared by an installed binding and
// a detached insertion preflight. No native claims or numerical arrays.
struct PreparedSourceStorage {
  explicit PreparedSourceStorage(const PreparedCapacity &, bool source_only = false);
  void copy_retained_ledger_from(const PreparedSourceStorage &);
  BudgetFailure check(const PreparedCounts &, std::size_t batch, bool bootstrap = false) const;
  bool prepare_ratios(bool prospective, std::size_t count, std::uint64_t &visits);
  const PreparedCapacity capacity;
  PreparedCounts live;
  bool populated{false};
  std::uint64_t generation{};
  std::uint64_t completed_ticks{};  // Observation provenance, never activity.
  std::vector<engine::RecordHandle> particle_headers, field_headers,
      prospective_particles, prospective_fields;
  // Structural mass provenance is independent of the resident numerical mass.
  // Zero denotes an unavailable mass.
  std::vector<std::uint64_t> source_masses, prospective_source_masses;
  std::vector<RelationshipHeader> edges, contacts, prospective_edges,
      prospective_contacts;
  // Ordered participation rows only. Contacts have no exact count payload.
  std::vector<std::uint64_t> source_counts, prospective_source_counts;
  std::vector<engine::RecordHandle> focal, resolved;
  std::vector<int> candidate_focus;
  std::size_t candidate_focus_count{};
  std::vector<UpdateCommand> commands;
  std::vector<int> prospective_csr, counts, cursors, validation, destinations;
  std::vector<int> candidate_edges;
  // Untouched committed row, or -(participation command+1).
  std::vector<int> refresh_origins;
  std::vector<float> candidate_shares;
  RealBuffer new_row_values;
  std::size_t staged_points{};
  // Two E-wide exact count columns and one F-wide cohort flag column.
  std::vector<std::uint64_t> live_ratios, candidate_ratios;
};

// Working-capacity metadata/workspace; never a payload per potential address.
// Numerical arrays and awake state remain in the existing Harness/Activity.
class PreparedStorage : public PreparedSourceStorage {
 public:
  static std::vector<StorageExtent> workspace_layout(
      const BudgetDemand &limits, NumericalProfile profile = {},
      PreparedHierarchyMode mode = PreparedHierarchyMode::ExpressedTree,
      PreparedMotion motion = PreparedMotion::ForceVelocity, bool owned_positions = false,
      bool cuda = false, RetainedResponse response = RetainedResponse::CentreOffset);
  static std::size_t workspace_bytes(const BudgetDemand &limits,
                                     NumericalProfile profile = {},
                                     PreparedHierarchyMode mode = PreparedHierarchyMode::ExpressedTree,
                                     PreparedMotion motion = PreparedMotion::ForceVelocity,
                                     bool owned_positions = false, bool cuda = false,
                                     RetainedResponse response = RetainedResponse::CentreOffset);
  static std::size_t binding_reserve_bytes(bool cuda,
                                           bool geometry = false,
                                           bool cascade = false,
                                           bool weighted = false,
                                           bool wide = false,
                                           bool live = false,
                                           bool ticks = false,
                                           bool placement = false,
                                           bool owned_positions = false);
  static std::size_t required_scratch(const BudgetDemand &limits, bool cuda,
                                      NumericalProfile profile = {},
                                      PreparedHierarchyMode mode = PreparedHierarchyMode::ExpressedTree,
                                      PreparedMotion motion = PreparedMotion::ForceVelocity,
                                      bool owned_positions = false,
                                      RetainedResponse response = RetainedResponse::CentreOffset);

  static std::size_t command_workspace_bytes(std::size_t commands);
  PreparedStorage(engine::Runtime &runtime, const PreparedCapacity &capacity);
  void charge_native_scratch(const char *name, std::size_t bytes);
  BudgetFailure check_workspace_overlap(std::size_t bytes, const char *name) const;
  void grow_workspace_extent(const char *name, std::size_t count);
  void check_growth_overlap(const PreparedCapacity &, bool cuda) const;
  void check_growth_overlap(const PreparedStorage &, std::size_t extra_bytes = 0) const;
  void copy_retained_source_from(const PreparedStorage &);
  bool prepare_commands(std::size_t count, BudgetFailure &failure);
  std::size_t typed_workspace_bytes() const { return typed_workspace_bytes_; }
  engine::PreparedRecordMap particles, fields;
  std::size_t binding_bytes{0};
  std::vector<StorageExtent> manifest;
  std::unique_ptr<taichi::lang::Ndarray> candidate_focus_array;
  std::vector<engine::RecordResult> results;
  std::vector<engine::RecordHandle> retired;
  std::vector<int> claim_addresses, claim_kinds, command_indexes;
  RealBuffer inspection_motion_values;
  std::vector<float> &new_rows{new_row_values.legacy()};
  std::unique_ptr<taichi::lang::Ndarray> live_ratios_array,
      candidate_ratios_array;
  std::array<int, 1> candidate_status{};
  std::unique_ptr<taichi::lang::Ndarray> validation_array, derived_array,
      destinations_array, candidate_edges_array, candidate_shares_array,
      new_rows_array, candidate_status_array, candidate_offsets_array,
      candidate_order_array;
  // Complete activity/history readback, reserved before readiness.
  std::vector<int> inspection_state;
  std::vector<float> &inspection_motion{inspection_motion_values.legacy()};
  const std::vector<double> &motion64() const {
    return inspection_motion_values.doubles();
  }
  std::array<float, 11> inspection_focus{};
  std::array<double, 11> inspection_focus64{};
  std::uint64_t inspected_generation{};
  // Only the private test adapter can request injected failures.
  int failure_point{};
  std::vector<int> inspection_flags;
  std::array<std::int64_t, 4> inspection_counts{};
  std::unique_ptr<taichi::lang::Ndarray> inspection_flags_array,
      inspection_counts_array;
  std::unique_ptr<taichi::lang::Ndarray> geometry_rows, geometry_temporary,
      geometry_pairs, geometry_flags, geometry_source_order, geometry_group_end,
      geometry_source_map, geometry_permutation, geometry_offsets,
      geometry_cursors, geometry_orders, geometry_counters, geometry_focus;
  std::array<std::int64_t, 16> geometry_counts{};
  std::array<float, 4> geometry_focal{};
  std::array<double, 4> geometry_focal64{};
  GeometryInspection geometry_inspection;
  GeometryResult geometry_last;
  std::uint64_t geometry_query{0};
  bool geometry_valid{false};

 private:
  void check_growth_scratch(std::size_t next_bytes, std::uint64_t scratch) const;
  std::size_t typed_workspace_bytes_{};
  std::size_t required_scratch_bytes_{};
};
}  // namespace field::detail
