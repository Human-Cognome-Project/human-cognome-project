#pragma once

#include <array>
#include <functional>
#include <memory>
#include <vector>
#include "field/field.h"
#include "field/native_selection.h"

namespace field::detail {
enum class TickKernel {
  Clear,
  Force,
  Contact,
  Integrate,
  Determine,
  Centroid,
  Finalize,
  Begin,
  Touch,
  ContactTouch,
  Mark
};
// Exclusively owned candidate execution. Fixed arrays retain prepared
// bindings. Spatial kernels bind the compact anchor arrays of the current
// layout, which can grow at an edit. The Harness owns the source ledgers.
class TickExecution {
 public:
  static void append_layout(const PreparedCapacity &, std::vector<StorageExtent> &, bool cuda);
  ~TickExecution();
  TickResult tick(std::uint64_t,
                  const Parameters64 &,
                  std::uint64_t,
                  std::uint64_t);
  engine::CompiledKernel &kernel(TickKernel);
  void redirect(TickKernel, taichi::lang::LaunchContextBuilder &);
  std::size_t binding_bytes() const;
  std::uint64_t native_bytes() const {
    return native_bytes_;
  }

 private:
  friend class field::Harness;
  friend class AdmissionContacts;
  std::uint64_t installed_contact_count() const;
  taichi::lang::Ndarray &admission_array(int) const;
  void finish_admission(const std::array<std::int64_t, 16> &);
  void copy_completed_positions_from(const TickExecution &);
  friend struct field::testing::TickExecutionAccess;
  friend struct field::testing::PlacementAccess;
  explicit TickExecution(Harness &);
  static engine::Runtime &checked_runtime(Harness &);
  taichi::lang::Ndarray &installed_array(int) const;
  // Cold qualification access only; never part of attempt dispatch.
  std::array<const engine::CompiledKernel *, 31> qualification_kernels() const;
  std::array<const taichi::lang::Ndarray *, 47> qualification_surfaces() const;
  enum Surface {
    Bodies,
    Groups,
    Universal,
    Speed,
    ParticleFlags,
    ParticleDelta,
    GroupFlags,
    GroupDelta,
    Counters,
    Focus,
    Packets,
    Selectors,
    Previous,
    HierarchyCounters,
    Visits,
    Peers,
    SurfaceCount
  };
  struct CopySlot {
    taichi::lang::Ndarray *source{}, *destination{};
    RealBuffer *host{};
    taichi::lang::DataType type;
    int rank{}, rows{}, stride{};
    bool staged{};
  };
  struct Geometry;
  Harness &h_;
  std::uint64_t native_before_{};
  NativeSelectionWorkspace selection_;
  std::array<std::unique_ptr<taichi::lang::Ndarray>, SurfaceCount> values_;
  std::unique_ptr<Geometry> current_, candidate_, installed_;
  std::array<std::unique_ptr<taichi::lang::Ndarray>, 4> contact_csr_;
  std::unique_ptr<taichi::lang::Ndarray> status_;
  std::vector<CopySlot> copies_;
  std::array<std::int64_t, 2> status_values_{};
  // Compact host output: one signed record ID and three FP32 bit patterns.
  // Negative IDs identify invalid results and carry no position.
  std::vector<std::array<std::int32_t,4>> position_output_;
  // Native status by working record, followed by the compact evaluated list.
  std::unique_ptr<taichi::lang::Ndarray> position_work_;
  std::unique_ptr<taichi::lang::Ndarray> device_position_output_, device_position_counts_,
      device_position_evaluated_;
  std::int32_t position_evaluated_{};
  std::array<std::int32_t,2> position_counts_{};
  std::array<engine::CompiledKernel, 7> numerical_;
  std::array<engine::CompiledKernel, 6> activity_;
  std::array<engine::CompiledKernel, 3> hierarchy_;
  engine::CompiledKernel stage_, publish_, before_, after_, compare_, validate_,
      split_;
  engine::CompiledKernel publish_positions_;
  // Disposable, opt-in nibble occupancy experiment.
  engine::CompiledKernel nibble_occupancy_;
  std::unique_ptr<taichi::lang::Ndarray> nibble_pairs_, nibble_counts_;
  std::vector<std::int32_t> nibble_readback_;
  bool nibble_project_{}, nibble_trace_{};
  std::uint64_t nibble_generation_{};
  void compile_nibble_occupancy();
  void bind_nibble_pairs();
  void run_nibble_occupancy();
  void report_nibble_trace(std::uint64_t completed_tick) const;
  // Installed only by the bounded code geometry fixture's test adapter.
  std::function<void(taichi::lang::Ndarray &,taichi::lang::Ndarray &,
                     taichi::lang::Ndarray &)> code_geometry_projection_;
  std::uint64_t code_geometry_work_{};
  std::uint64_t copy_values_{}, native_bytes_{};
  void add(Surface,
           taichi::lang::Ndarray *,
           RealBuffer *,
           taichi::lang::DataType,
           int,
           int,
           int);
  void copy(bool publication, bool enabled = true);
  void run_hierarchy(int, const Parameters64 &);
  void run_physics(const Parameters64 &);
  void coverage(Geometry &, Geometry &, engine::CompiledKernel &, bool);
  void split_contacts();
  void check_numerics();
  void compile_copies();
  void compile_positions();
  std::size_t publish_positions(bool enabled);
  void compile_coverage();
  void compile_validation();
  std::uint64_t tick_work_bound(TickResult &) const;
};
}  // namespace field::detail
