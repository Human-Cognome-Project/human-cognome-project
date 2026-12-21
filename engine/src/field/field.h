#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "engine/runtime.h"
#include "field/cascade.h"
#include "field/live_hierarchy.h"
#include "field/numeric_ir.h"
#include "field/prepared_geometry.h"
#include "field/prepared_update.h"
#include "field/prepared_tick.h"
#include "field/prepared_placement.h"
#include "field/real_buffer.h"
#include "taichi/program/ndarray.h"

// A basic harness for the field model: one law, applied without exception.
//
// Field attraction is mass times mass over separation squared, evaluated
// against a group centroid rather than against another particle. A group's
// centroid always includes the subject. Parent and sibling participation are
// one edge shape: proportional participation acts at the particle centre.
//
// Nothing here decides what the data means. It moves state through one tick.
namespace assembly::detail { class ExchangeCoordinator; class ExchangeOwner; class PreparedStudyOwner; }
namespace field {

namespace detail {
class Activity;
class PreparedStorage;
struct PreparedSourceStorage;
class CentroidCascade;
class LiveHierarchy;
class TickExecution;
class Placement;
class AdmissionContacts;
struct SourceProjection;
struct NativeSet;
}  // namespace detail
class PreparedCapacity;
namespace testing {
struct PreparedFixtureAccess;
struct TickExecutionAccess;
struct PlacementAccess;
}
enum class TickMode { Selective, AllLoaded };
using FrameAnchor = std::array<double, 3>;
struct Demand {
  NumericalProfile numerical_profile{};
  std::uint64_t motion_attempts{}, numerical_errors{};
  std::uint64_t particles_loaded{0}, particles_exposed{0}, fields_loaded{0},
      fields_exposed{0}, edges_loaded{0}, edges_exposed{0};
  std::uint64_t particles_evaluated{0}, particles_skipped{0},
      particles_moved{0}, particles_woken{0};
  std::uint64_t force_requests{0}, force_evaluations{0}, force_zero_response{0},
      force_skipped{0}, contact_evaluations{0};
  std::uint64_t target_rows{0};
  std::uint64_t gate_checks{0}, gate_rejected{0}, geometry_rejected{0};
  std::uint64_t touch_adjacency_visits{0}, force_mask_visits{0},
      centroid_mask_visits{0};
  std::uint64_t centroid_gate_visits{0};
  std::uint64_t centroid_touch_edges{0}, centroid_reduction_edges{0};
  std::uint64_t centroids_flagged{0}, centroids_recomputed{0};
  std::uint64_t native_particle_entries{0}, native_centroid_entries{0};
  std::uint64_t zero_response_touches{0}, invalidation_particle_visits{0};
  std::array<double, 3> focal_origin{};
  FrameAnchor frame_anchor{};
  double tick_ms{0};
};
enum class HostPath { BulkCopy, CpuDirect };
struct PhaseTimes {
  double allocation_ms{0}, compilation_ms{0}, upload_ms{0}, seed_ms{0},
      kernel_ms{0}, report_ms{0};
  std::size_t upload_bytes{0}, download_bytes{0};
};

// Packed structure of arrays. Element f of item i lives at f * count + i, so
// every pass reads one contiguous run per field.
enum ParticleField {
  kPosX = 0,
  kPosY,
  kPosZ,
  kVelX,
  kVelY,
  kVelZ,
  kMass,
  kRadius,
  kForceX,
  kForceY,
  kForceZ,
  kParticleFieldCount
};
inline constexpr int kPositionComponents = 3;

enum GroupField {
  // Read by the force pass: the centroid as of the end of the previous tick.
  kCenX = 0,
  kCenY,
  kCenZ,
  kCenM,
  // Weighted offsets from the reduction anchor, plus inclusive mass. Legacy
  // uses the prior published centre after seed; trial uses the first member.
  kAccX,
  kAccY,
  kAccZ,
  kAccM,
  kGroupFieldCount
};

// Participation of one particle in one group.
enum EdgeFloatField {
  // Share of the particle's total mass taking part. One for whole
  // participation, a fraction for a component.
  kShare = 0,
  kEdgeFloatFieldCount
};

enum EdgeIntField { kEdgeParticle = 0, kEdgeGroup, kEdgeIntFieldCount };

// Explicit ledgered body-contact coverage; no all-pairs discovery pass.
enum ContactIntField { kContactA = 0, kContactB, kContactIntFieldCount };

struct Parameters {
  // Calibration: two unconstrained mass-1 particles at separation 1 overlap at
  // their centroid in one time unit. Because the centroid carries the total
  // group mass and includes the subject, this is pi^2/128 rather than the
  // pairwise pi^2/16.
  float gravity{0.0771063443835106f};
  // One tick is one time unit; the brake is what makes a step that coarse
  // safe.
  float dt{1.0f};
  // Finite resistance to penetration of the summed spherical radii.
  // This is not a hard non-overlap constraint. At exact coincidence the
  // direction gate gives zero force, without separating the centres.
  float contact_stiffness{1.0f};
  // Radial velocity dampening reach: the field-strength threshold M/d^2 at
  // which the reach sits. Inside the reach (M/d^2 above this threshold) the
  // dampening is inert; beyond it, outward radial velocity is bled off. A
  // trial value -- reach == sqrt(M / reach_strength), so at 1.0 the reach
  // sits at sqrt of the construct's total mass; calibrate later.
  float reach_strength{1.0f};
};
struct Parameters64 {
  double gravity{0.0771063443835106}, dt{1}, contact_stiffness{1},
      reach_strength{1};
  Parameters64() = default;
  Parameters64(const Parameters &p)
      : gravity(p.gravity),
        dt(p.dt),
        contact_stiffness(p.contact_stiffness),
        reach_strength(p.reach_strength) {}
  Parameters legacy() const {
    Parameters p;
    p.gravity = float(gravity);
    p.dt = float(dt);
    p.contact_stiffness = float(contact_stiffness);
    p.reach_strength = float(reach_strength);
    return p;
  }
};

// One instance of the model's state on one runtime. Host vectors stage the
// same packed layout as the device arrays.
class Harness {
  detail::RealBuffer particle_values_, group_values_, universal_values_,
      determined_values_, empty_determined_values_;

 public:
  Harness(engine::Runtime &runtime,
          int particle_count,
          int group_count,
          int edge_count,
          int contact_count = 0,
          HostPath path = HostPath::BulkCopy);
  Harness(engine::Runtime &runtime,
          const PreparedCapacity &capacity,
          HostPath path = HostPath::BulkCopy);
  ~Harness();

  int particle_count() const {
    return particles_;
  }
  int particle_components() const { return particle_components_; }
  int group_count() const {
    return groups_;
  }
  int edge_count() const {
    return edges_;
  }
  int contact_count() const {
    return contacts_;
  }
  bool ready() const {
    return ready_;
  }
  taichi::Arch actual_arch() const {
    return runtime_->arch();
  }
  bool prepared() const {
    return bool(prepared_);
  }
  const NumericalProfile &numerical_profile() const { return profile_; }
  double &particle64(int f, int i) {
    require_wide();
    return particle_values_.doubles()[offset(f, particles_, i)];
  }
  double particle64(int f, int i) const {
    require_wide();
    return particle_values_.doubles()[offset(f, particles_, i)];
  }
  double &group64(int f, int i) {
    require_wide();
    return group_values_.doubles()[offset(f, groups_, i)];
  }
  double group64(int f, int i) const {
    require_wide();
    return group_values_.doubles()[offset(f, groups_, i)];
  }
  const std::vector<double> &particles64() const {
    require_wide();
    return particle_values_.doubles();
  }
  const std::vector<double> &groups64() const {
    require_wide();
    return group_values_.doubles();
  }
  const std::vector<double> &determined64() const {
    require_wide();
    return determined_values_.doubles();
  }
  double universal64() const {
    require_wide();
    return universal_values_[0];
  }
  int particle_capacity() const {
    return particles_;
  }
  int field_capacity() const {
    return groups_;
  }
  int participation_capacity() const {
    return edges_;
  }
  int contact_capacity() const {
    return contacts_;
  }
  std::size_t present_particles() const;
  std::size_t present_fields() const;
  // Borrowed diagnostics, valid until destruction or the next synchronized
  // operation. Numerical readback uses existing reserved host arrays.
  const detail::PreparedStorage &prepared_storage() const;
  void inspect_prepared();
  // Read-only current-backend preflight, enabled by a nonzero setup
  // GeometryWork reservation. Does not install contacts or advance a tick.
  GeometryResult query_prepared_geometry(
      std::uint64_t expected_generation,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  const GeometryInspection &inspect_prepared_geometry(
      const GeometryResult &query);
  TickResult tick_prepared(std::uint64_t expected_generation,
                           const Parameters64 &,
                           std::uint64_t tick_work = UINT64_MAX,
                           std::uint64_t geometry_work = UINT64_MAX);
  // Borrowed completed output, valid until the next mutation of the execution.
  TickPositionView position_updates(const TickResult &) const;
  PlacementResult query_prepared_placement(std::uint64_t expected_generation,
                                           const UpdateCommand *proposal,
                                           std::size_t command_count,
                                           const PlacementIntrinsic *intrinsics,
                                           std::size_t body_count,
                                           std::uint64_t work = UINT64_MAX,
                                           std::uint64_t cells = UINT64_MAX);
  const PlacementInspection &inspect_prepared_placement(
      const PlacementResult &);
  UpdateResult update_prepared(std::uint64_t expected_generation,
                               const UpdateCommand *commands,
                               std::size_t count);
  UpdateResult refresh_live_hierarchy(
      std::uint64_t expected_generation,
      const UpdateCommand *commands,
      std::size_t count,
      const LiveRefreshSpec &replacement,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  // Every bind attempt invalidates the previous candidate binding. Installed
  // hierarchy ownership is separate; ordinary candidate failure leaves it
  // healthy.
  CascadeBinding bind_centroid_cascade(
      std::uint64_t expected_generation,
      const CascadeSpec &spec,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  CascadeResult query_centroid_cascade(
      std::uint64_t expected_generation,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  CascadeBinding bind_weighted_centroid_cascade(
      std::uint64_t expected_generation,
      const WeightedCascadeSpec &spec,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  const CascadeInspection &inspect_centroid_cascade(const CascadeResult &);
  LiveHierarchyResult install_live_hierarchy(
      std::uint64_t expected_generation,
      const WeightedCascadeSpec &,
      std::uint64_t work_limit = std::numeric_limits<std::uint64_t>::max());
  bool live_hierarchy_installed() const;
  const LiveHierarchyInspection &inspect_live_hierarchy();
  const LiveResponseInspection &inspect_live_responses(std::uint64_t work_limit);
  const LiveIntentInspection &inspect_live_intent(double gravity, std::uint64_t work_limit);
  void set_tick_mode(TickMode mode);
  // Explicit prepared group slots, not automatic focal-field selection.
  // An empty selection retains the legacy fixed coordinate origin.
  void set_focus(const std::vector<int> &groups);
  const Demand &demand() const {
    return demand_;
  }
  const FrameAnchor &frame_anchor() const {
    return frame_anchor_;
  }
  // Positions are local numerical values. Add this reference in double only
  // when interpreting an explicitly downloaded result in supplied coordinates.
  double supplied_position(int axis, int slot) const {
    return frame_anchor_.at(axis) +
           particle_values_[offset(kPosX + axis, particles_, slot)];
  }
  const PhaseTimes &timings() const {
    return timings_;
  }

  // Host staging, in the packed layout above.
  std::vector<float> &particle_data{particle_values_.legacy()};
  std::vector<float> &group_data{group_values_.legacy()};
  std::vector<float> edge_float_data;
  std::vector<int> edge_int_data;
  std::vector<int> contact_int_data;
  // The universal mass: the total mass of the construct, each particle
  // counted exactly once, used by radial velocity damping.
  // Rebuilt on-device at publication and reused until the next publication;
  // not staged from the host.
  std::vector<float> &universal_data{universal_values_.legacy()};

  // Offsets are computed in size_t: f * count overflows int once the item
  // count passes ~2^31 / field count.
  float &particle(int f, int i) {
    require_legacy();
    return particle_data[offset(f, particles_, i)];
  }
  float particle(int f, int i) const {
    require_legacy();
    return particle_data[offset(f, particles_, i)];
  }
  float &group(int f, int i) {
    require_legacy();
    return group_data[offset(f, groups_, i)];
  }
  float group(int f, int i) const {
    require_legacy();
    return group_data[offset(f, groups_, i)];
  }
  float &edge_float(int f, int i) {
    return edge_float_data[offset(f, edges_, i)];
  }
  int &edge_int(int f, int i) {
    return edge_int_data[offset(f, edges_, i)];
  }
  int &contact_int(int f, int i) {
    return contact_int_data[offset(f, contacts_, i)];
  }

  // Throws std::out_of_range, before transferring anything, if a staged
  // edge or contact names a particle or group outside this harness's counts.
  // Malformed numerical staging and references to mass-zero free slots are
  // also refused. Upload invalidates readiness until centroids are seeded.
  void upload();
  // Diagnostic scalar bit comparison before seeding; not a reporting/refresh
  // path and not included in timed payload transfer measurements.
  bool uploaded_payload_matches();
  void download();
  void invalidate();
  void publish(const Parameters &p);
  void publish(const Parameters &p, const FrameAnchor &anchor);

  // Build the centroids once from the staged state, so the first tick reads a
  // consistent field rather than zeros.
  void seed_centroids(const Parameters &p);

  // Force, integrate, determiners, then the consolidation that builds the
  // centroids the next tick will read.
  void tick(const Parameters &p);
  void tick64(const Parameters64 &p);

  // Products of the primary pass, one per particle, written by the determiner
  // stage. Speed for now: the stage exists to hold the shape.
  const std::vector<float> &determined() const {
    require_legacy();
    return determined_values_.legacy();
  }

 private:
  friend class detail::TickExecution;
  friend class assembly::detail::ExchangeCoordinator;
  friend class assembly::detail::ExchangeOwner;
  friend class assembly::detail::PreparedStudyOwner;
  friend class detail::Placement;
  friend class detail::AdmissionContacts;
  friend class detail::Activity;
  friend class detail::CentroidCascade;
  friend class detail::LiveHierarchy;
  friend struct testing::PreparedFixtureAccess;
  friend struct testing::TickExecutionAccess;
  friend struct testing::PlacementAccess;
  friend struct testing::LiveHierarchyAccess;
  Harness(engine::Runtime &runtime,
          int particle_count,
          int group_count,
          int edge_count,
          int contact_count,
          HostPath path,
          const PreparedCapacity *capacity);
  void initialize_prepared_fixture(const Parameters64 &parameters);
  void tick_values(const Parameters64 &p);
  void validate_tick_parameters(const Parameters64 &) const;
  void require_wide() const {
    if (!profile_.wide())
      throw std::logic_error("f64 view requires trial profile");
  }
  void require_legacy() const {
    if (profile_.wide())
      throw std::logic_error("f32 view requires legacy profile");
  }
  taichi::lang::DataType real_type() const {
    return detail::real_type(profile_.wide());
  }
  taichi::lang::Stmt *real(taichi::lang::IRBuilder &b, double x) const {
    return detail::real_constant(b, profile_.wide(), x);
  }
  std::array<engine::CompiledKernel, 7> build_numerical_kernels(
      detail::NativeSet,
      detail::NativeSet);
  std::array<engine::CompiledKernel, 4> build_geometry_kernels(
      detail::NativeSet, bool canonical_endpoints = false);
  engine::CompiledKernel build_geometry_collect_kernel(detail::NativeSet,
                                                       bool placement = false);
  void prepare_empty_execution();
  void prepare_update_execution();
  void prepare_rebase_execution();
  void launch_rebase(const FrameAnchor &, int mode);
  UpdateResult rebase_current(std::uint64_t, const FrameAnchor &,
                              std::uint64_t work = UINT64_MAX);
  void prepare_geometry_execution();
  void launch_geometry_collect();
  void launch_geometry_source_order();
  void launch_geometry_discover();
  void launch_geometry_finalize();
  void launch_update_candidate(bool hierarchy = false);
  void launch_update_commit(bool hierarchy = false);
  void launch_focus_commit(bool enabled);
  UpdateResult replace_current_focus(std::uint64_t,
                                      const engine::RecordHandle *, std::size_t,
                                      std::uint64_t work = UINT64_MAX);
  enum class PreparedUpdateMode {
    FixtureCommit, GeneratedPreflight, GeneratedCommit, ComposedCommit, InsertionPreflight,
    BootstrapProjection, BootstrapPreflight, BootstrapCommit
  };
  // Private admission boundary. Initial admission requires an explicit selection
  // against the same prospective source and publishes it with the first hierarchy.
  UpdateResult check_insertion_request(const PreparedCapacity &,
      const UpdateCommand *, std::size_t, const PlacementIntrinsic *, std::size_t,
      const FrameAnchor *, const LiveRefreshSpec &, std::uint64_t placement_work,
      std::uint64_t hierarchy_work);
  // Edit-local, in construction order. A record is an accepted position,
  // a command is a native donor reduction. An absent intermediate can
  // still carry its saved offset to a descendant.
  struct ComposedPoint {
    int parent{-1}, record{-1}, command{-1};
    const std::array<float,3> *restore{};
    std::array<float,3> *save{};
    std::array<float,3> position{};
    bool needed{}, anchored{};
  };
  bool stage_composed_points(ComposedPoint *, std::size_t, std::size_t, PlacementResult &);
  UpdateResult stage_current_admission(std::uint64_t,
                                        const UpdateCommand *, std::size_t,
                                        const PlacementIntrinsic *, std::size_t,
                                        const LiveRefreshSpec &,
                                        std::uint64_t, std::uint64_t,
                                        std::uint64_t, bool commit = false,
                                        bool bootstrap = false,
                                        const UpdateRef *focus = nullptr,
                                        std::size_t focus_count = 0,
                                        const engine::RecordHandle *outgoing = nullptr,
                                        std::size_t outgoing_count = 0,
                                        const PlacementExchangeGroup *exchange_groups = nullptr,
                                        std::size_t exchange_group_count = 0,
                                        const FrameAnchor *starts = nullptr,
                                        bool branch_anchor = false,
                                        const std::uint64_t *transfer_counts = nullptr,
                                        ComposedPoint *points = nullptr, std::size_t point_count = 0);
  UpdateResult update_prepared_impl(std::uint64_t,
                                    const UpdateCommand *,
                                    std::size_t,
                                    const LiveRefreshSpec *,
                                    std::uint64_t,
                                    detail::SourceProjection * = nullptr,
                                    PreparedUpdateMode = PreparedUpdateMode::FixtureCommit,
                                    const UpdateRef *focus = nullptr,
                                    std::size_t focus_count = 0,
                                    detail::PreparedSourceStorage *detached_source = nullptr);
  void validate_prepared_bindings() const;
  // Stage resized retained bindings with the current committed state. The
  // caller owns publication and must keep the source alive until then.
  std::unique_ptr<Harness> prepare_retained_growth(const PreparedCapacity &) const;
  static std::size_t offset(int f, int count, int i) {
    return std::size_t(f) * std::size_t(count) + std::size_t(i);
  }
  void validate_staging() const;
  template <class T>
  void bind(taichi::lang::LaunchContextBuilder &ctx,
            int argument,
            const taichi::lang::Ndarray *array,
            std::vector<T> &values,
            std::vector<int> shape);
  void bind(taichi::lang::LaunchContextBuilder &ctx, int argument,
            const taichi::lang::Ndarray *array, detail::RealBuffer &values,
            std::vector<int> shape);

  void launch_clear(bool seed, detail::TickExecution *target = nullptr);
  void launch_force(const Parameters64 &p,
                    detail::TickExecution *target = nullptr);
  void launch_contact(const Parameters64 &p,
                      detail::TickExecution *target = nullptr);
  void launch_integrate(const Parameters64 &p,
                        detail::TickExecution *target = nullptr);
  void launch_determine(detail::TickExecution *target = nullptr);
  void launch_centroid(const Parameters64 &p,
                       bool seed,
                       detail::TickExecution *target = nullptr);

  engine::Runtime *runtime_;
  NumericalProfile profile_;
  int particles_;
  int particle_components_;
  int groups_;
  int edges_;
  int contacts_;
  bool uploaded_{false};
  bool ready_{false};
  TickMode mode_{TickMode::Selective};
  bool invalidated_{true};
  Parameters64 previous_parameters_;
  std::uint64_t exposed_{0};
  std::uint64_t exposed_fields_{0};
  Demand demand_;
  FrameAnchor frame_anchor_{};
  std::unique_ptr<detail::PreparedStorage> prepared_;
  HostPath path_;
  std::uint64_t generation_{0};
  PhaseTimes timings_;

  std::unique_ptr<taichi::lang::Ndarray> particle_array_;
  std::unique_ptr<taichi::lang::Ndarray> group_array_;
  std::unique_ptr<taichi::lang::Ndarray> edge_float_array_;
  std::unique_ptr<taichi::lang::Ndarray> edge_int_array_;
  std::unique_ptr<taichi::lang::Ndarray> contact_int_array_;
  std::unique_ptr<taichi::lang::Ndarray> determined_array_;
  std::unique_ptr<taichi::lang::Ndarray> universal_array_;

  // Numerical and cascade bindings complete before Activity and borrowed
  // source payload arrays, including during partial construction.
  std::unique_ptr<detail::Activity> activity_;
  std::unique_ptr<detail::CentroidCascade> centroid_cascade_;
  std::unique_ptr<detail::LiveHierarchy> live_hierarchy_;
  std::unique_ptr<detail::TickExecution> tick_execution_;
  std::unique_ptr<detail::Placement> placement_;
  engine::CompiledKernel clear_;
  engine::CompiledKernel force_;
  engine::CompiledKernel contact_;
  engine::CompiledKernel integrate_;
  engine::CompiledKernel determine_;
  engine::CompiledKernel centroid_;
  engine::CompiledKernel finalize_;
  engine::CompiledKernel inspection_;
  engine::CompiledKernel update_candidate_, update_commit_, focus_commit_;
  engine::CompiledKernel rebase_, rebase_check_;
  engine::CompiledKernel geometry_collect_, geometry_source_order_,
      geometry_discover_, geometry_finalize_;
  std::array<const void *, 7> prepared_host_addresses_{};
  std::array<std::size_t, 7> prepared_host_sizes_{};
};

}  // namespace field
