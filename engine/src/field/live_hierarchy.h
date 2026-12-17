#pragma once
#include <array>
#include <memory>
#include <vector>
#include "field/cascade.h"
#include "field/prepared_update.h"
#include "field/spatial_addresses.h"
#include "taichi/program/ndarray.h"
namespace field {
struct LiveHierarchyResult {
  CascadeStatus status{CascadeStatus::Unsupported};
  BudgetFailure failure{};
  std::uint64_t generation{}, nodes{}, responses{}, preparation_visits{},
      reference_work{}, upload_bytes{}, readback_bytes{}, synchronizations{};
};
struct LiveHierarchyInspection {
  // Borrowed until the next synchronized operation. Use order[0..node_count)
  // to address live packet slots; precision and identity are per comparison.
  std::vector<CascadeNode> nodes;
  std::vector<double> slots, previous;
  std::vector<float> slots32, previous32;
  std::vector<int> selectors, fields;
  std::vector<std::int64_t> visits;
  std::array<std::int64_t, 10> counters{};
  // Logical topological order -> stable packet slot. Slots can have holes
  // after refresh; numerical arrays/nodes remain indexed by packet slot.
  std::vector<int> order;
  std::size_t node_count{};
};
enum class LiveResponseKind { Local, Inherited, ScopedInherited, PreferredPoint, ContextualTarget, PinnedPoint };
// A scoped peer carries the first source's anchor and local offset, followed
// by the peer displacement in its binary working unit.
inline constexpr int kPeerRelative = 6;
inline constexpr int kPeerUnit = 9;
inline constexpr int live_peer_rows(bool composed) { return composed ? kPeerUnit + 1 : 3; }
// Synchronized extraction, not combined intent or a motion decision. Values
// are borrowed until the next synchronized operation on this Harness.
struct LiveResponseInspection {
  CascadeStatus status{CascadeStatus::Unready};
  BudgetFailure failure{};
  std::uint64_t generation{}, completed_ticks{}, responses{}, capacity{},
      work_required{}, work_used{}, readback_bytes{}, connector_work{};
  std::array<double, 3> frame_anchor{};
  // Column-major: delta XYZ, recipient XYZ, body mass, source field mass,
  // structural eligibility, normal-or-zero validity. Only responses rows live.
  std::vector<double> values;
  // Body, child publisher slot, parent slot, kind. A scoped inherited row
  // uses the selected singleton occurrence as its child centroid.
  std::vector<int> identities;
  // Exact participating numerator and denominator, not rounded float shares.
  std::vector<std::uint64_t> fractions;
};
// Diagnostic candidate, borrowed until the next synchronized Harness operation.
// Columns use body-record slots; absent slots have status Absent (0).
struct LiveIntentInspection {
  CascadeStatus status{CascadeStatus::Unready};
  BudgetFailure failure{};
  std::uint64_t generation{}, completed_ticks{}, capacity{}, responses{},
      work_required{}, work_used{}, readback_bytes{};
  double gravity{};
  std::array<double, 3> frame_anchor{};
  // 13 columns: status (0 absent/1 supported/2 coincidence/3 unsupported),
  // field availability, coefficient sum, coincidence count, force XYZ,
  // relative candidate XYZ, operative-frame candidate XYZ. Contacts excluded.
  std::vector<double> values;
};
struct LiveRefreshOrganizer {
  std::size_t member_node{};
  UpdateRef particle;
  // A single exact receiving share for the member field's preferred point.
  // The organizer contributes no source mass to this field.
  std::uint64_t receiving_count{};
  bool pinned{};
};
struct LiveRefreshFrame {
  std::size_t member_node{};
  // Index of a source contribution in this node's cohort. Its occurrence
  // uses the organizer as its frame. Contextual target rows retain their weights.
  std::size_t contribution{};
};
struct LiveRefreshRecipient {
  std::size_t node{};
  UpdateRef particle;
  // A contextual receiving share whose source is represented by another row.
  std::uint64_t receiving_count{};
  UpdateRef source{}; // The body representing this share in the field packet.
};
// Existing fields use CascadeNode::field. A pending owner instead names a
// DefineField command and leaves field empty.
struct LiveRefreshNode : CascadeNode {
  int field_command{-1};
  float units{1};
};
struct LiveRefreshContribution {
  UpdateRef occurrence;
  CascadeSourceRow source;
  // Insert/ReplaceParticipation command, or -1 for an untouched committed row.
  int source_command{-1};
};
struct LiveRefreshSpec {
  const LiveRefreshNode *nodes{};
  std::size_t node_count{};
  const int *children{};
  std::size_t child_count{};
  const LiveRefreshContribution *contributions{};
  std::size_t contribution_count{};
  // CPU hierarchy with branch-local coverage. A negative child encodes a singleton
  // contribution index as -1-index. The publishing field still owns all rows.
  bool scoped_nibble_rows{};
  // Retained FP32 preferred-point recipients in strictly increasing member-node order.
  const LiveRefreshOrganizer *organizers{};
  std::size_t organizer_count{};
  const LiveRefreshFrame *frames{};
  std::size_t frame_count{};
  // Independent retained fields, in nondecreasing node order.
  const LiveRefreshRecipient *recipients{};
  std::size_t recipient_count{};
  // Fresh connector offsets require conversion from the outer frame inward.
  bool relative_starts{};
};
class Harness;
namespace testing {
struct LiveHierarchyAccess;
}
namespace detail {
struct StorageExtent;
struct PreparedCounts;
struct PreparedSourceStorage;
struct NativeSet;
class LiveHierarchy {
 public:
  static void append_layout(const PreparedCapacity &, std::vector<StorageExtent> &);
  explicit LiveHierarchy(Harness &);
  ~LiveHierarchy();
  bool installed() const;
  std::uint64_t response_count() const;
  void validate() const;
  LiveHierarchyResult install(std::uint64_t,
                              const WeightedCascadeSpec &,
                              std::uint64_t);
  void force(double);
  void poll(double, double contact_stiffness);
  const LiveHierarchyInspection &inspect();
  void inspect_frame_parents(std::vector<int> &) const;
  SpatialAddresses inspect_spatial_addresses() const;
  const LiveResponseInspection &inspect_responses(std::uint64_t work_limit);
  const LiveIntentInspection &inspect_intent(double gravity, std::uint64_t work_limit);
  std::size_t binding_bytes() const;
  const taichi::lang::Ndarray &movement_fields() const;
  UpdateStatus prepare_refresh(const LiveRefreshSpec &,
                               const PreparedCounts &,
                               const int *group_begins, const int *group_ends,
                               std::size_t commands,
                               bool source_changed,
                               UpdateResult &,
                               std::uint64_t work_limit,
                               PreparedSourceStorage *detached_source = nullptr);
  UpdateStatus stage_refresh(UpdateResult &);
  void commit_refresh(UpdateResult &);
  void finish_refresh(std::uint64_t generation);

 private:
  friend class field::Harness;
  friend class TickExecution;
  friend class Placement;
  friend class AdmissionContacts;
  std::uint64_t refresh_reference_peak() const;
  friend struct field::testing::LiveHierarchyAccess;
  std::uint64_t node_count() const;
  std::uint64_t reference_count() const;
  const taichi::lang::Ndarray *frame_bindings() const;
  void check_ordered_byte_weights(const std::vector<int> &parents, std::uint64_t mass) const;
  bool has_spatial_addresses() const;
  std::size_t outer_growth_bytes() const;
  std::uint64_t spatial_copy_values() const;
  std::uint64_t outer_search_steps() const;
  void bind_spatial(taichi::lang::LaunchContextBuilder &, int argument, bool candidate) const;
  void stage_spatial(const taichi::lang::Ndarray &candidate, const taichi::lang::Ndarray &work);
  void publish_spatial();
  taichi::lang::Ndarray *peer_returns() const;
  int frame_depth() const;
  int frame_count() const;
  void retag_generation(std::uint64_t);
  void copy_retained_state_from(const LiveHierarchy &);
  std::array<const engine::CompiledKernel *, 3> kernels() const;
  std::array<const engine::CompiledKernel *, 2> refresh_kernels() const;
  const std::vector<int> &child_links() const;
  void poll_target(double, int, double contact_stiffness = 0);
  std::size_t fixed_object_bytes() const;
  // Build the same numerical kernels for a qualified transaction-local native
  // selection surface. Returned kernels have no bindings until their owner
  // supplies complete, fixed-lifetime inputs.
  std::array<engine::CompiledKernel, 3> build_kernels(NativeSet, NativeSet,
      bool owned_positions = false);
  void bind_input(taichi::lang::LaunchContextBuilder &,
                  int argument,
                  int input) const;
  taichi::lang::Ndarray *input_array(int input) const;
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace detail
}  // namespace field
