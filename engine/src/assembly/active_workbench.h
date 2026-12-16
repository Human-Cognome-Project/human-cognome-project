#pragma once

#include <map>
#include <optional>

#include "assembly/active_assembly.h"
#include "assembly/prepared_occurrence_edit.h"
#include "assembly/study.h"
#include "field/spatial_addresses.h"

namespace viewport { struct ActiveSessionAccess; }
namespace assembly {
namespace detail { class PreparedStudyOwner; }
struct PreparedStudySubmission;
struct PreparedSubmissionResult;
struct ExecutionHandle {
  warm::Uuid session, study, generation;
};
struct ActiveReport {
  ExecutionHandle handle;
  warm::Uuid owner, instance;
  std::vector<Origin> origins;
  std::optional<LocalInput> local_provenance;
  PreparedStudy prepared;
  std::vector<float> particles, groups, determined;
  field::FrameAnchor frame_anchor;
  field::Demand demand;
  field::NumericalProfile numerical_profile{};
  std::vector<double> particles64, groups64, determined64;
  double particle_value(std::size_t index) const {
    if (numerical_profile.wide()) return particles64.at(index);
    const auto width=std::size_t(prepared.capacity);
    if (!local_coordinates || index>=width*field::kPositionComponents)
      return particles.at(index);
    const auto axis=index/width;
    auto body=int(index%width);
    double local=0;
    if (!frame_parents.empty()) {
      while (frame_parents.at(body)>=0) {
        const auto *outer = spatial_addresses.anchor(body);
        local += outer ? outer->position(int(axis), spatial_addresses.outer_cell_exponent)
                       : particles.at((field::kLocalX+axis)*width+body);
        body=frame_parents[body];
      }
    }
    const auto *outer = spatial_addresses.anchor(body);
    const double base = outer ? outer->position(int(axis), spatial_addresses.outer_cell_exponent)
                              : particles.at(axis*width+body);
    return base +
        (double(particles.at((field::kLocalX+axis)*width+body))+local);
  }
  double group_value(std::size_t index) const {
    return numerical_profile.wide() ? groups64.at(index) : groups.at(index);
  }
  // Prepared observations are historical values after either an edit or tick.
  // Legacy reports retain their existing logical-generation contract.
  std::optional<std::uint64_t> prepared_generation{}, prepared_completed_tick{};
  std::optional<warm::Exposure> prepared_exposure{};
  std::vector<PreparedRootClone> prepared_clones{};
  int recipe_version{1};
  bool direct_targets{}, local_coordinates{};
  std::vector<int> frame_parents{};
  field::SpatialAddresses spatial_addresses{};
};
// Owns all native bindings. Destruction drains work, destroys studies/kernels
// while their Program is alive, then finalizes it. Logical assemblies/pins are
// outside this owner. No process-failure supervisor is implied.
class ActiveSession {
 public:
  explicit ActiveSession(const engine::InstanceSettings &settings);
  ~ActiveSession();
  ExecutionHandle submit(const ActiveAssembly &assembly,
                         const field::Parameters &parameters,
                         field::HostPath path = field::HostPath::BulkCopy);
  PreparedSubmissionResult submit_prepared(PreparedStudySubmission,
                                           const warm::Uuid &owner);
  PreparedSubmissionResult restore_prepared(const ExecutionHandle &, PreparedStudySubmission,
                                            const warm::Uuid &owner);
  PreparedOccurrenceEditResult edit_prepared(const ExecutionHandle &, const warm::Uuid &owner,
                                             const PreparedOccurrenceEdit &);
  PreparedOccurrenceEditResult lod_prepared(const ExecutionHandle &, const warm::Uuid &owner,
                                            const PreparedLodEdit &);
  PreparedOccurrenceEditResult exchange_composed(const ExecutionHandle &, const warm::Uuid &owner,
                                                 const PreparedComposedEdit &);
  // A view of the current selection, valid until the study's next mutation.
  const ActiveAssembly &prepared_source(const ExecutionHandle &, const warm::Uuid &owner) const;
  field::TickResult tick_prepared(const ExecutionHandle &, const warm::Uuid &owner,
      const field::Parameters64 &, std::uint64_t tick_work = UINT64_MAX,
      std::uint64_t geometry_work = UINT64_MAX);
  // The caller consumes this batch before mutating the study or ticking again.
  field::TickPositionView position_updates(const ExecutionHandle &, const warm::Uuid &owner,
                                           const field::TickResult &) const;
  ExecutionHandle refresh(const ExecutionHandle &old,
                          const ActiveAssembly &assembly,
                          const field::Parameters &parameters);
  bool ready(const ExecutionHandle &handle) const;
  std::uint64_t completed_ticks(const ExecutionHandle &handle) const;
  void tick(const ExecutionHandle &handle, const field::Parameters &parameters);
  ActiveReport report(const ExecutionHandle &handle, const warm::Uuid &owner);
  void accept(const ActiveReport &report, const warm::Uuid &owner) const;
  field::PhaseTimes timings(const ExecutionHandle &handle) const;
  field::Demand demand(const ExecutionHandle &handle, const warm::Uuid &owner) const;
  double assembly_ms() const { return assembly_ms_; }
  // The backend the session actually runs on, which can differ from the request
  // (a CUDA-enabled build without a driver or device falls back to the CPU).
  bool on_cuda() const { return runtime_->on_cuda(); }

 private:
  friend struct viewport::ActiveSessionAccess;
  detail::PreparedStudyOwner *prepared_owner(const ExecutionHandle &, const warm::Uuid &) const;
  struct Execution;
  Execution &get(const ExecutionHandle &handle) const;
  PreparedSubmissionResult submit_prepared_impl(PreparedStudySubmission, const warm::Uuid &,
                                                const ExecutionHandle *replacement);
  warm::Uuid session_{warm::new_uuid()};
  std::unique_ptr<engine::Runtime> runtime_;
  std::map<warm::Uuid, std::unique_ptr<Execution>> executions_;
  double assembly_ms_{0};
};
}  // namespace assembly
