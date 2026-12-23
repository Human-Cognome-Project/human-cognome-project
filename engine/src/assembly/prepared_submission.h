#pragma once
#include "assembly/prepared_occurrence_edit.h"
#include "assembly/structural_admission_plan.h"

namespace assembly {
enum class IndependentLodEdits { InsertOnly, RemoveOnly, InsertAndRemove };

struct PreparedLodAlternative {
  std::shared_ptr<const ActiveAssembly> source;
  detail::AdmissionBindings bindings;
  // A supplied live set activates only those declared roots at bootstrap.
  // Both exposure bindings still describe the complete editable catalogue.
  std::vector<std::uint64_t> initially_live{};
  warm::Exposure initial_exposure{warm::Exposure::Aggregate};
  std::vector<PreparedRootClone> initial_clones{};
  // Applies to editable independent-field submissions.
  IndependentLodEdits independent_edits{IndependentLodEdits::InsertOnly};
};
struct PreparedRestartPosition {
  warm::OccurrenceId occurrence;
  warm::ToolRef definition;
  double units{};
  field::FrameAnchor position{};
};
struct PreparedRestart {
  field::FrameAnchor frame{};
  std::vector<PreparedRestartPosition> positions;
};
struct PreparedResidentExtent {
  std::uint64_t particles, fields, participation;
};
// Explicit setup for shared prepared studies. Layout roles, units and
// model/resource choices are supplied. The session creates the native layout
// from the declared nodes and owns its pointers.
// Passed by value so the session can consume these temporary binding tables.
struct PreparedStudySubmission {
  std::shared_ptr<const ActiveAssembly> source;
  detail::AdmissionBindings bindings;
  field::PreparedCapacity capacity;
  std::shared_ptr<detail::ReservationDomain> resources;
  field::HostPath path{field::HostPath::BulkCopy};
  // Reserve an owner-local edit workspace before readiness. The source's
  // declared definitions stay immutable; declared presence and bounded root
  // copies of those definitions can change in the live study.
  bool editable_occurrences{false};
  // Explicit setup of the other whole-field exposure on the same immutable
  // recipe/study. Native roles/geometry/fields are validated before readiness.
  // With presence edits disabled, each root keeps its own replacement cohort.
  std::optional<PreparedLodAlternative> lod_alternative{};
  std::uint64_t plan_work{UINT64_MAX}, metadata_work{UINT64_MAX};
  std::uint64_t placement_work{UINT64_MAX}, placement_cells{UINT64_MAX}, hierarchy_work{UINT64_MAX};
  std::optional<PreparedRestart> restart{};
  // Physical backing for the initial retained exposure. Capacity still bounds
  // the catalogue templates and the logical edit workspace.
  std::optional<PreparedResidentExtent> opening_extent{};
  field::TickMode tick_mode{field::TickMode::Selective};
};
struct PreparedSubmissionResult {
  // Present only after native publication and active-session publication succeed.
  std::optional<ExecutionHandle> handle;
  detail::AdmissionPlanStatus preparation_status{detail::AdmissionPlanStatus::InvalidInput};
  detail::PreparationResult plan_work, metadata_work;
  field::BudgetFailure failure;
  detail::ReservationResult reservation;
  field::UpdateResult publication;
  std::uint64_t address_selection_work{}, descriptor_index_bytes{};
};
}  // namespace assembly
