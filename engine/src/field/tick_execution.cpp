#include "field/tick_execution.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string_view>
#include "engine/transfer.h"
#include "field/activity.h"
#include "field/prepared_storage.h"
#include "taichi/jit/jit_module.h"
#include "taichi/runtime/program_impls/llvm/llvm_program.h"

namespace field::detail {
namespace {
using namespace taichi::lang;
using Kernel = engine::CompiledKernel;
using Param = engine::Param;
enum GeometryArray {
  Rows,
  Temporary,
  Pairs,
  PairFlags,
  SourceOrder,
  GroupEnd,
  SourceMap,
  Permutation,
  Offsets,
  Cursors,
  Orders,
  Stats,
  Focal,
  GeometryArrayCount
};
enum GeometryCount {
  Present,
  Awake,
  Sources,
  PairCount,
  Derived,
  Invalid,
  FocusState,
  ExplicitPairs,
  PresenceEntries,
  CompactionSlots
};
ArgLoadStmt *array(IRBuilder &b, int id, DataType type, int rank = 1) {
  return b.create_ndarray_arg_load({id}, type, rank, 0);
}
std::vector<Stmt *> at(IRBuilder &b, int field, Stmt *row) {
  return {b.get_int32(field), row};
}
Stmt *read(IRBuilder &b, ArgLoadStmt *a, const std::vector<Stmt *> &index) {
  return b.create_global_load(b.create_external_ptr(a, index));
}
void write(IRBuilder &b,
           ArgLoadStmt *a,
           const std::vector<Stmt *> &index,
           Stmt *value) {
  b.create_global_store(b.create_external_ptr(a, index), value);
}
void increment(IRBuilder &b, ArgLoadStmt *a, int field) {
  b.create_atomic_add(b.create_external_ptr(a, {b.get_int32(field)}),
                      b.get_int64(1));
}
std::unique_ptr<Ndarray> allocate(engine::Runtime &r,
                                  DataType t,
                                  int rank,
                                  int rows,
                                  int stride) {
  auto a = std::make_unique<Ndarray>(
      &r.program(), t,
      rank == 1 ? std::vector<int>{stride} : std::vector<int>{rows, stride});
  r.program().fill_ndarray_fast_u32(a.get(), 0);
  return a;
}
std::uint64_t native_requested(engine::Runtime &r) {
  r.synchronize();
  auto *impl = static_cast<LlvmProgramImpl *>(r.program().get_program_impl());
  auto *executor = impl->get_runtime_executor();
  executor->get_runtime_jit_module()->call<void *>(
      "runtime_LLVMRuntime_get_total_requested_memory",
      executor->get_llvm_runtime(), executor->get_llvm_runtime());
  return impl->fetch_result<std::uint64_t>(
      taichi_result_buffer_runtime_query_id, r.program().result_buffer);
}
}  // namespace

struct TickExecution::Geometry {
  TickExecution &owner;
  std::array<std::unique_ptr<Ndarray>, GeometryArrayCount> arrays;
  std::array<Kernel, 4> kernels;
  Kernel reset;
  std::array<std::int64_t, 16> counts{};
  std::array<double, 4> focal{};
  explicit Geometry(TickExecution &o, bool complete) : owner(o) {
    auto &h = o.h_;
    const int p = std::max(h.particles_, 1), c = std::max(h.contacts_, 1);
    const auto add = [&](int id, DataType type, int rank, int rows,
                         int stride) {
      arrays[id] = allocate(*h.runtime_, type, rank, rows, stride);
    };
    add(Pairs, PrimitiveType::i32, 2, 2, c);
    add(PairFlags, PrimitiveType::i32, 1, 1, c);
    add(SourceMap, PrimitiveType::i32, 1, 1, c);
    add(Offsets, PrimitiveType::i32, 2, 4, p);
    add(Orders, PrimitiveType::i32, 2, 2, c);
    add(Stats, PrimitiveType::i64, 1, 1, 16);
    if (!complete)
      return;
    add(Rows, PrimitiveType::i32, 1, 1, p);
    add(Temporary, PrimitiveType::i32, 2, 4, c);
    add(SourceOrder, PrimitiveType::i32, 1, 1, c);
    add(GroupEnd, PrimitiveType::i32, 1, 1, c);
    add(Permutation, PrimitiveType::i32, 1, 1, c);
    add(Cursors, PrimitiveType::i32, 2, 2, p);
    add(Focal, h.real_type(), 1, 1, 4);
    kernels = h.build_geometry_kernels(o.selection_.particles());
    IRBuilder b;
    std::vector<Param> params;
    for (int id = 0; id < GeometryArrayCount; ++id) {
      const auto &a = *arrays[id];
      const int rank = int(a.shape.size());
      auto *out = array(b, id, a.dtype, rank);
      params.push_back(Param::array(a.dtype, rank));
      for (int field = 0; field < (rank == 1 ? 1 : a.shape[0]); ++field) {
        auto *loop =
            b.create_range_for(b.get_int32(0), b.get_int32(a.shape.back()),
                               false, h.runtime_->cpu_threads());
        auto guard = b.get_loop_guard(loop);
        auto *row = b.get_loop_index(loop);
        Stmt *zero = a.dtype == PrimitiveType::f32 ? static_cast<Stmt *>(b.get_float32(0))
                     : a.dtype == PrimitiveType::f64   ? b.get_float64(0)
                     : a.dtype == PrimitiveType::i64 ? b.get_int64(0)
                                                     : b.get_int32(0);
        write(b, out, rank == 1 ? std::vector<Stmt *>{row} : at(b, field, row),
              zero);
      }
    }
    reset = Kernel(*h.runtime_,
                   "tick_geometry_reset_" +
                       std::to_string(o.selection_.particles().cells->id),
                   b.extract_ir(), params, engine::MathMode::Strict);
  }
  void bind(LaunchContextBuilder &ctx, int argument, int id) {
    ctx.set_arg_ndarray({argument}, *arrays[id]);
  }
  void source(LaunchContextBuilder &ctx, int argument) {
    auto &h = owner.h_;
    h.bind(ctx, argument, h.contact_int_array_.get(), h.contact_int_data,
           {kContactIntFieldCount, std::max(h.contacts_, 1)});
  }
  void launch(int phase) {
    auto &h = owner.h_;
    auto call = kernels[phase].invocation(true);
    auto &ctx = call.get();
    if (!ctx.prepared) {
      switch (phase) {
        case 0:
          ctx.set_arg_ndarray({0}, *owner.values_[Bodies]);
          ctx.set_arg_ndarray({1}, *owner.values_[Groups]);
          source(ctx, 2);
          bind(ctx, 3, Rows);
          bind(ctx, 4, Stats);
          bind(ctx, 5, Focal);
          ctx.set_arg_ndarray({6}, *owner.values_[Focus]);
          ctx.set_arg_ndarray({7}, h.activity_->selected_slots());
          break;
        case 1:
          source(ctx, 0);
          bind(ctx, 1, SourceOrder);
          bind(ctx, 2, GroupEnd);
          break;
        case 2:
          ctx.set_arg_ndarray({0}, *owner.values_[Bodies]);
          source(ctx, 1);
          bind(ctx, 2, Rows);
          bind(ctx, 3, SourceOrder);
          bind(ctx, 4, GroupEnd);
          bind(ctx, 5, Temporary);
          bind(ctx, 6, SourceMap);
          bind(ctx, 7, Stats);
          break;
        case 3:
          bind(ctx, 0, Temporary);
          bind(ctx, 1, Pairs);
          bind(ctx, 2, PairFlags);
          bind(ctx, 3, Permutation);
          bind(ctx, 4, SourceMap);
          bind(ctx, 5, Offsets);
          bind(ctx, 6, Cursors);
          bind(ctx, 7, Orders);
          bind(ctx, 8, Stats);
          break;
      }
    }
    if (phase == 0) {
      engine::argument_int(ctx, 8, h.prepared_->live.focus);
      engine::argument_int(ctx, 9, h.prepared_->live.contacts);
    } else
      engine::argument_int(ctx,
                           phase == 1   ? 3
                           : phase == 2 ? 8
                                        : 9,
                           h.prepared_->live.contacts);
    kernels[phase].launch(ctx);
  }
  GeometryResult discover(std::uint64_t remaining) {
    auto &h = owner.h_;
    auto &s = *h.prepared_;
    const auto &limits = s.capacity.limits();
    GeometryResult q;
    q.numerical_profile = h.profile_;
    q.context = s.particles.context();
    q.generation = s.generation;
    q.completed_ticks = s.completed_ticks;
    q.frame_anchor = h.frame_anchor_;
    const auto exhausted = [&](Budget budget, std::uint64_t required,
                               std::uint64_t capacity) {
      q.status = GeometryStatus::CapacityExhausted;
      q.failure = {budget, required, capacity};
      return q;
    };
    {
      auto call = reset.invocation(true);
      auto &ctx = call.get();
      if (!ctx.prepared)
        for (int id = 0; id < GeometryArrayCount; ++id)
          ctx.set_arg_ndarray({id}, *arrays[id]);
      reset.launch(ctx);
    }
    launch(0);
    h.runtime_->synchronize();
    ++q.synchronizations;
    engine::readback(*arrays[Stats], counts.data(), sizeof(counts));
    q.readback_bytes += sizeof(counts);
    if (h.profile_.wide()) {
      engine::readback(*arrays[Focal], focal.data(), sizeof(focal));
      q.readback_bytes += sizeof(focal);
    } else {
      std::array<float, 4> narrow{};
      engine::readback(*arrays[Focal], narrow.data(), sizeof(narrow));
      std::copy(narrow.begin(), narrow.end(), focal.begin());
      q.readback_bytes += sizeof(narrow);
    }
    q.present = counts[Present];
    q.awake = counts[Awake];
    q.source_contacts = counts[Sources];
    q.presence_entries = counts[PresenceEntries];
    q.compaction_slots = counts[CompactionSlots];
    q.focus = GeometryFocus(counts[FocusState]);
    q.focal_mass = focal[3];
    std::copy_n(focal.begin(), 3, q.focal_point.begin());
    if (counts[Invalid] || q.present != s.live.particles) {
      q.status = GeometryStatus::InvalidNumerics;
      return q;
    }
    q.required_work = q.present * (q.present ? q.present - 1 : 0) / 2 +
                      q.source_contacts * q.source_contacts;
    if (q.required_work > remaining)
      return exhausted(Budget::GeometryWork, q.required_work, remaining);
    launch(1);
    launch(2);
    h.runtime_->synchronize();
    ++q.synchronizations;
    engine::readback(*arrays[Stats], counts.data(), sizeof(counts));
    q.readback_bytes += sizeof(counts);
    q.pair_tests = q.present * (q.present ? q.present - 1 : 0) / 2;
    q.source_order_tests = q.source_contacts * q.source_contacts;
    q.contacts = counts[PairCount];
    q.derived = counts[Derived];
    if (counts[Invalid]) {
      q.status = GeometryStatus::InvalidNumerics;
      return q;
    }
    if (q.contacts > limits[Budget::Contacts])
      return exhausted(Budget::Contacts, q.contacts, limits[Budget::Contacts]);
    q.required_work += q.contacts * q.contacts;
    if (q.required_work > remaining)
      return exhausted(Budget::GeometryWork, q.required_work, remaining);
    launch(3);
    h.runtime_->synchronize();
    ++q.synchronizations;
    q.union_order_tests = q.contacts * q.contacts;
    q.status = GeometryStatus::Ok;
    return q;
  }
};

std::uint64_t TickExecution::installed_contact_count() const {
  return installed_ ? installed_->counts[PairCount] : 0;
}
Ndarray &TickExecution::admission_array(int id) const {
  const std::array<int, 6> ids{Pairs, PairFlags, SourceMap, Offsets, Orders, Stats};
  return *installed_->arrays[ids.at(id)];
}
void TickExecution::finish_admission(const std::array<std::int64_t, 16> &counts) {
  installed_->counts = counts;
}

void TickExecution::append_layout(const PreparedCapacity &capacity,
                                  std::vector<StorageExtent> &out, bool cuda) {
  const auto &l = capacity.limits();
  const auto &profile = capacity.profile();
  if (!l[Budget::TickWork])
    return;
  const auto p = std::max<std::uint64_t>(l[Budget::Particles], 1),
             g = std::max<std::uint64_t>(l[Budget::Fields], 1),
             c = std::max<std::uint64_t>(l[Budget::Contacts], 1),
             n = std::max<std::uint64_t>(l[Budget::CascadeNodes], 1);
  const bool live = l[Budget::LiveResponses] != 0;
  const bool point = capacity.direct_targets();
  const bool peers = capacity.separates_peers();
  const bool composed = capacity.composed_objects();
  const auto add = [&](const char *name, std::uint64_t count,
                       std::size_t bytes) {
    if (count > SIZE_MAX / bytes)
      throw std::overflow_error("tick workspace overflow");
    out.push_back(
        {name, std::size_t(count), bytes, 1, std::size_t(count) * bytes});
  };
  add("tick-candidate-real",
      (point ? (composed ? kComposedPositionComponents : kPositionComponents) * p :
          (kParticleFieldCount + 1 + 3) * p + 1) +
          (kGroupFieldCount + 6) * g + 11 +
          (live ? (composed ? 28 : 12) * n : 0),
      profile.bytes());
  add("tick-candidate-flags",
      (point ? 0 : ParticleStateCount * p) + GroupStateCount * g + (live ? n : 0),
      sizeof(int));
  add("tick-candidate-counters", TrialCounterCount + (live ? 10 + 2 * n : 0),
      sizeof(std::int64_t));
  if (!capacity.direct_targets()) {
    add("tick-private-contact-views", 22 * p + 34 * c, sizeof(int));
    add("tick-private-geometry-counters", 48, sizeof(std::int64_t));
    add("tick-private-geometry-focus", 8, profile.bytes());
    add("tick-geometry-control", 3, sizeof(Geometry));
  }
  if (peers)
    add("tick-peer-candidate",live_peer_rows(composed)*l[Budget::LiveResponses],sizeof(float));
  add("tick-validation", 2, sizeof(std::int64_t));
  if (capacity.owned_positions()) {
    add("tick-position-output", p, sizeof(std::array<std::int32_t,4>));
    add("tick-position-work",p,2*sizeof(std::int32_t));
    add("tick-position-work-descriptor",1,sizeof(Ndarray)+4*sizeof(int));
    if (cuda) {
      add("tick-device-position-output", p, sizeof(std::array<std::int32_t,4>));
      add("tick-device-position-counts", 3, sizeof(std::int32_t));
      add("tick-device-position-descriptors", 3, sizeof(Ndarray)+4*sizeof(int));
    }
  }
  add("tick-fixed-owner-control", 1, sizeof(TickExecution));
  add("tick-copy-binding-descriptors", (point ? 11 : 21) + peers, sizeof(CopySlot));
  add("tick-native-array-control", (live ? 52 : 47) -
      (point ? 2*GeometryArrayCount + 14 : 0) + peers,
      sizeof(Ndarray) + 4 * sizeof(int));
}

void TickExecution::add(Surface id,
                        Ndarray *source,
                        RealBuffer *host,
                        DataType type,
                        int rank,
                        int rows,
                        int stride) {
  values_[id] = allocate(*h_.runtime_, type, rank, rows, stride);
  copies_.push_back(
      {source, values_[id].get(), host, type, rank, rows, stride, true});
  copy_values_ += std::uint64_t(rows) * stride;
}

engine::Runtime &TickExecution::checked_runtime(Harness &h) {
  if (!h.prepared_ || !h.activity_ || !h.profile_.transactional() ||
      !h.prepared_->capacity.limits()[Budget::TickWork] ||
      (!h.prepared_->capacity.independent_fields() &&
       !h.prepared_->capacity.limits()[Budget::GeometryWork]) ||
      !h.prepared_->capacity.supports_backend(h.runtime_->arch()) ||
      &h.activity_->runtime_ != h.runtime_ || h.activity_->p_ != h.particles_ ||
      h.activity_->g_ != h.groups_ ||
      h.prepared_->capacity.limits()[Budget::Particles] !=
          std::uint64_t(h.particles_) ||
      h.prepared_->capacity.limits()[Budget::Fields] !=
          std::uint64_t(h.groups_))
    throw std::invalid_argument("candidate owner Runtime/capacity mismatch");
  h.validate_prepared_bindings();
  return *h.runtime_;
}
Ndarray &TickExecution::installed_array(int id) const {
  if (!installed_ || id < 0 || id >= GeometryArrayCount || !installed_->arrays[id])
    throw std::out_of_range("installed contact array");
  return *installed_->arrays[id];
}

TickExecution::TickExecution(Harness &h)
    : h_(h),
      native_before_(native_requested(checked_runtime(h))),
      selection_(*h.runtime_,
                 h.activity_->particle_activity,
                 h.particles_,
                 h.activity_->centroids,
                 h.groups_,
                 h.profile_.retained_float()) {
  auto &r = *h.runtime_;
  const int p = std::max(h.particles_, 1), g = std::max(h.groups_, 1);
  const bool point = h.prepared_->capacity.direct_targets();
  copies_.reserve((point ? 11 : 21) + h.prepared_->capacity.separates_peers());
  const auto f = h.real_type(), i = PrimitiveType::i32;
  if (h.prepared_->capacity.owned_positions()) {
    values_[Bodies] = allocate(r,f,2,h.particle_components(),p);
    position_work_ = allocate(r,i,2,2,p);
    position_output_.resize(p);
    if (r.on_cuda()) {
      device_position_output_ = allocate(r,i,2,p,4);
      device_position_counts_ = allocate(r,i,1,1,2);
      device_position_evaluated_ = allocate(r,i,1,1,1);
    }
    compile_positions();
  } else {
    add(Bodies, h.particle_array_.get(), &h.particle_values_, f, 2,
        h.particle_components(), p);
  }
  const auto enabled = [](const char *setting) {
    const auto *value = std::getenv(setting);
    return value && std::string_view(value)=="1";
  };
  nibble_project_=enabled("HCP_NIBBLE_OCCUPANCY_EXPERIMENT");
  nibble_trace_=enabled("HCP_ORDERED_BYTE_TRACE");
  if (nibble_project_ || nibble_trace_) {
    if (!point || !h.prepared_->capacity.composed_objects() ||
        !h.profile_.retained_float() || !position_work_ || p % 3)
      throw std::invalid_argument("nibble trial requires a prepared batch of complete byte cases");
    nibble_pairs_ = allocate(r, i, 2, 2, p / 3);
    nibble_readback_.resize(4 + (nibble_trace_ ? 6 * std::size_t(p / 3) : 0));
    nibble_counts_ = allocate(r, i, 1, 1, nibble_readback_.size());
    compile_nibble_occupancy();
  }
  add(Groups, h.group_array_.get(), &h.group_values_, f, 2, kGroupFieldCount,
      g);
  if (!point) {
    add(Universal, h.universal_array_.get(), &h.universal_values_, f, 1, 1, 1);
    add(Speed, h.determined_array_.get(),
        h.particles_ ? &h.determined_values_ : &h.empty_determined_values_, f, 1, 1, p);
    add(ParticleFlags, h.activity_->particle_flags.get(), nullptr, i, 2, 2, p);
    add(ParticleDelta, h.activity_->particle_delta.get(), nullptr, f, 2, 3, p);
  }
  add(GroupFlags, h.activity_->group_flags.get(), nullptr, i, 2, 2, g);
  add(GroupDelta, h.activity_->group_delta.get(), nullptr, f, 2, 6, g);
  add(Counters, h.activity_->counters.get(), nullptr, PrimitiveType::i64, 1, 1,
      TrialCounterCount);
  add(Focus, h.activity_->focus.get(), nullptr, f, 1, 1, 11);
  if (!point)
    numerical_ = h.build_numerical_kernels(selection_.particles(), selection_.centroids());
  activity_ = h.activity_->build_kernels(selection_.particles(),
                                         selection_.centroids());
  if (h.live_hierarchy_) {
    auto &tree = *h.live_hierarchy_;
    const int n = std::max<std::uint64_t>(
        h.prepared_->capacity.limits()[Budget::CascadeNodes], 1);
    for (const auto &item :
         std::array<std::array<int, 4>, 5>{{{{Packets, 0, 2, 8}},
                                            {{Selectors, 1, 1, 1}},
                                            {{Previous, 13, 2, 4}},
                                            {{HierarchyCounters, 14, 1, 1}},
                                            {{Visits, 28, 2, 2}}}}) {
      const auto id = Surface(item[0]);
      auto *input = tree.input_array(item[1]);
      const auto type = id == Selectors ? DataType(i)
                        : id == Visits || id == HierarchyCounters
                            ? DataType(PrimitiveType::i64)
                            : DataType(f);
      add(id, input, nullptr, type, item[2], id==Packets ? input->shape.at(0) : item[3],
          id == HierarchyCounters ? 10 : n);
    }
    if (auto *peers=tree.peer_returns())
      add(Peers,peers,nullptr,PrimitiveType::f32,2,peers->shape.at(0),peers->shape.at(1));
    hierarchy_ =
        tree.build_kernels(selection_.particles(), selection_.centroids(),
                           bool(position_work_));
  }
  const bool contacts = !h.prepared_->capacity.independent_fields();
  if (!h.prepared_->capacity.direct_targets()) {
    current_ = std::make_unique<Geometry>(*this, true);
    candidate_ = std::make_unique<Geometry>(*this, true);
    installed_ = std::make_unique<Geometry>(*this, false);
    for (int side = 0; side < 4; ++side)
      contact_csr_[side] = allocate(r, i, side < 2 ? 2 : 1, side < 2 ? 2 : 1,
                                    side < 2 ? p : std::max(h.contacts_, 1));
  }
  if (contacts) {
    for (int id : {Pairs, PairFlags, SourceMap, Offsets, Orders, Stats}) {
      auto &a = candidate_->arrays[id];
      const auto &shape = a->shape;
      const int rank = int(shape.size());
      copies_.push_back({installed_->arrays[id].get(), a.get(), nullptr, a->dtype,
                         rank, rank == 1 ? 1 : shape[0], shape.back(), false});
    }
  }
  status_ = allocate(r, PrimitiveType::i64, 1, 1, 2);
  compile_copies();
  if (contacts)
    compile_coverage();
  compile_validation();
  // Warm every enabled binding on the empty owner. Publication runs with its
  // writes disabled; neither numerical values nor committed bits change.
  copy(false);
  selection_.stage();
  if (contacts) {
    current_->discover(h.prepared_->capacity.limits()[Budget::GeometryWork]);
    split_contacts();
  }
  run_physics({});
  if (!point)
    h.launch_determine(this);
  if (h.live_hierarchy_)
    for (int phase = 0; phase < 3; ++phase)
      run_hierarchy(phase, {});
  if (contacts) {
    candidate_->discover(h.prepared_->capacity.limits()[Budget::GeometryWork]);
    coverage(*current_, *installed_, before_, false);
    coverage(*candidate_, *current_, after_, false);
    coverage(*candidate_, *installed_, compare_, false);
  }
  check_numerics();
  copy(true, false);
  if (!position_output_.empty())
    publish_positions(false);
  selection_.abandon();
  r.synchronize();
  native_bytes_ = native_requested(r) - native_before_;
}
TickExecution::~TickExecution() = default;

engine::CompiledKernel &TickExecution::kernel(TickKernel kind) {
  const auto n = std::size_t(kind);
  if (n < 7)
    return numerical_[n];
  return activity_[n - 7];
}
void TickExecution::redirect(TickKernel kind, LaunchContextBuilder &ctx) {
  const auto bind = [&](int arg, Surface id) {
    ctx.set_arg_ndarray({arg}, *values_[id]);
  };
  const auto contact = [&](int arg) {
    ctx.set_arg_ndarray({arg}, *current_->arrays[Pairs]);
  };
  const auto csr = [&](int arg, int index) {
    ctx.set_arg_ndarray({arg}, *contact_csr_[index]);
  };
  switch (kind) {
    case TickKernel::Clear:
      bind(0, Bodies);
      bind(1, Groups);
      bind(4, Universal);
      bind(6, ParticleFlags);
      break;
    case TickKernel::Force:
      bind(2, Bodies);
      bind(3, Groups);
      bind(8, ParticleFlags);
      bind(9, Counters);
      break;
    case TickKernel::Contact:
      contact(0);
      bind(1, Bodies);
      bind(4, ParticleFlags);
      bind(5, Counters);
      csr(6, 0);
      csr(7, 2);
      csr(8, 1);
      csr(9, 3);
      break;
    case TickKernel::Integrate:
      bind(0, Bodies);
      bind(3, Universal);
      bind(5, ParticleFlags);
      bind(6, ParticleDelta);
      bind(7, Focus);
      bind(8, Counters);
      bind(12, Speed);
      break;
    case TickKernel::Determine:
      bind(0, Bodies);
      bind(1, Speed);
      bind(3, Counters);
      break;
    case TickKernel::Centroid:
      bind(2, Bodies);
      bind(3, Groups);
      bind(7, GroupDelta);
      bind(8, Counters);
      break;
    case TickKernel::Finalize:
      bind(0, Groups);
      bind(2, GroupFlags);
      bind(3, GroupDelta);
      bind(4, Counters);
      break;
    case TickKernel::Begin:
      if (h_.prepared_->capacity.direct_targets()) {
        bind(0, Groups);
        bind(1, Counters);
        bind(2, Focus);
        break;
      }
      bind(0, Bodies);
      bind(1, Groups);
      bind(2, ParticleFlags);
      bind(3, ParticleDelta);
      bind(4, GroupFlags);
      bind(5, Counters);
      bind(6, Focus);
      break;
    case TickKernel::Touch:
      bind(0, Bodies);
      bind(1, Groups);
      bind(4, GroupFlags);
      bind(5, GroupDelta);
      bind(6, Counters);
      break;
    case TickKernel::ContactTouch:
      bind(0, ParticleFlags);
      bind(1, Counters);
      csr(2, 0);
      csr(3, 2);
      csr(4, 1);
      csr(5, 3);
      contact(6);
      break;
    case TickKernel::Mark:
      bind(0, Bodies);
      bind(1, Groups);
      bind(4, ParticleFlags);
      bind(5, ParticleDelta);
      bind(6, GroupFlags);
      bind(7, GroupDelta);
      bind(8, Counters);
      break;
  }
}

void TickExecution::compile_copies() {
  const auto suffix = std::to_string(selection_.particles().cells->id);
  for (int publication = 0; publication < 2; ++publication) {
    IRBuilder b;
    std::vector<Param> params;
    const int enabled_id = 2 * int(copies_.size());
    for (std::size_t n = 0; n < copies_.size(); ++n) {
      const auto &s = copies_[n];
      auto *from = array(b, 2 * n, s.type, s.rank);
      auto *to = array(b, 2 * n + 1, s.type, s.rank);
      params.push_back(Param::array(s.type, s.rank));
      params.push_back(Param::array(s.type, s.rank));
      if (!publication && !s.staged)
        continue;
      for (int row = 0; row < s.rows; ++row) {
        auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(s.stride),
                                        false, h_.runtime_->cpu_threads());
        auto guard = b.get_loop_guard(loop);
        // Read the invocation scalar in its own offload, rather than carrying
        // it between offloads through a shared runtime temporary.
        auto *enabled =
            b.create_arg_load({enabled_id}, PrimitiveType::i32, false, 0);
        auto active = b.get_if_guard(b.create_if(enabled), true);
        auto *index = b.get_loop_index(loop);
        const auto cell =
            s.rank == 1 ? std::vector<Stmt *>{index} : at(b, row, index);
        write(b, to, cell, read(b, from, cell));
      }
    }
    params.push_back(Param::scalar(PrimitiveType::i32));
    auto result = Kernel(
        *h_.runtime_,
        std::string(publication ? "tick_publish_" : "tick_stage_") + suffix,
        b.extract_ir(), params, engine::MathMode::Strict);
    (publication ? publish_ : stage_) = std::move(result);
  }
}
void TickExecution::copy(bool publication, bool enabled) {
  auto &k = publication ? publish_ : stage_;
  auto call = k.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared)
    for (std::size_t n = 0; n < copies_.size(); ++n) {
      auto &s = copies_[n];
      const int live_arg = 2 * n + int(publication),
                scratch_arg = 2 * n + !publication;
      if (s.host)
        h_.bind(ctx, live_arg, s.source, *s.host,
                s.rank == 1 ? std::vector<int>{s.stride}
                            : std::vector<int>{s.rows, s.stride});
      else
        ctx.set_arg_ndarray({live_arg}, *s.source);
      ctx.set_arg_ndarray({scratch_arg}, *s.destination);
    }
  engine::argument_int(ctx, 2 * copies_.size(), enabled);
  k.launch(ctx);
}

void TickExecution::compile_positions() {
  IRBuilder b;
  const auto f = PrimitiveType::f32, i = PrimitiveType::i32;
  auto *accepted = array(b,0,f,2), *candidate = array(b,1,f,2);
  auto *rows = array(b,2,i,2), *counts = array(b,3,i), *work = array(b,4,i,2);
  auto *evaluated = b.create_arg_load({5},i,false,0);
  const bool composed=h_.prepared_->capacity.composed_objects();
  auto *loop = b.create_range_for(b.get_int32(0),evaluated,false,h_.runtime_->cpu_threads());
  {
    auto loop_guard = b.get_loop_guard(loop);
    auto *body = read(b,work,at(b,1,b.get_loop_index(loop)));
    auto *state = read(b,work,at(b,0,body));
    write(b,work,at(b,0,body),b.get_int32(0));
    auto *enabled = b.create_arg_load({6},i,false,0);
    auto enabled_guard = b.get_if_guard(b.create_if(enabled),true);
    auto *fault = b.create_cmp_lt(state,b.get_int32(0));
    auto *claim = b.create_add(body,b.get_int32(1));
    auto append = [&] {
      return b.create_atomic_add(b.create_external_ptr(counts,{b.get_int32(0)}),
                                 b.get_int32(1));
    };
    auto *invalid_branch = b.create_if(fault);
    {
      auto guard = b.get_if_guard(invalid_branch,true);
      auto *row = append();
      write(b,rows,{row,b.get_int32(0)},b.create_sub(b.get_int32(0),claim));
      b.create_atomic_add(b.create_external_ptr(counts,{b.get_int32(1)}),b.get_int32(1));
    }
    {
      auto guard = b.get_if_guard(invalid_branch,false);
      std::array<Stmt *,3> next{};
      std::array<Stmt *,3> local{};
      Stmt *changed = b.get_int32(0);
      for (int axis=0;axis<3;++axis) {
        const auto index = at(b,axis,body);
        next[axis] = read(b,candidate,index);
        changed = b.create_logical_or(changed,b.create_cmp_ne(
            b.create_bit_cast(next[axis],i),b.create_bit_cast(read(b,accepted,index),i)));
        if (composed) {
          const auto fine=at(b,kLocalX+axis,body);
          local[axis]=read(b,candidate,fine);
          changed=b.create_logical_or(changed,b.create_cmp_ne(
              b.create_bit_cast(local[axis],i),b.create_bit_cast(read(b,accepted,fine),i)));
        }
      }
      auto publish = b.get_if_guard(b.create_if(changed),true);
      auto *row = append();
      write(b,rows,{row,b.get_int32(0)},claim);
      for (int axis=0;axis<3;++axis) {
        write(b,accepted,at(b,axis,body),next[axis]);
        Stmt *position=next[axis];
        if (composed) {
          write(b,accepted,at(b,kLocalX+axis,body),local[axis]);
          position=b.create_select(b.create_cmp_ne(local[axis],b.get_float32(0)),
              b.create_add(position,local[axis]),position);
        }
        write(b,rows,{row,b.get_int32(axis+1)},b.create_bit_cast(position,i));
      }
    }
  }
  publish_positions_ = Kernel(*h_.runtime_,"tick_publish_positions_"+
      std::to_string(selection_.particles().cells->id),b.extract_ir(),
      {Param::array(f,2),Param::array(f,2),Param::array(i,2),Param::array(i),
       Param::array(i,2),Param::scalar(i),Param::scalar(i)},engine::MathMode::Strict);
}

std::size_t TickExecution::publish_positions(bool enabled) {
  if (enabled) {
    position_counts_.fill(0);
    if (device_position_counts_)
      h_.runtime_->program().fill_ndarray_fast_u32(device_position_counts_.get(),0);
  }
  auto call = publish_positions_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    const int p = int(position_output_.size());
    h_.bind(ctx,0,h_.particle_array_.get(),h_.particle_values_,{h_.particle_components(),p});
    ctx.set_arg_ndarray({1},*values_[Bodies]);
    if (device_position_output_) {
      ctx.set_arg_ndarray({2},*device_position_output_);
      ctx.set_arg_ndarray({3},*device_position_counts_);
    } else {
      ctx.set_arg_external_array_with_shape({2},reinterpret_cast<std::uintptr_t>(position_output_.data()),
          p*sizeof(position_output_[0]),{p,4});
      ctx.set_arg_external_array_with_shape({3},reinterpret_cast<std::uintptr_t>(position_counts_.data()),
          sizeof(position_counts_),{2});
    }
    ctx.set_arg_ndarray({4},*position_work_);
  }
  engine::argument_int(ctx,5,position_evaluated_);
  engine::argument_int(ctx,6,enabled);
  publish_positions_.launch(ctx);
  position_evaluated_=0;
  if (!enabled || !device_position_output_)
    return 0;
  engine::readback(*device_position_counts_,position_counts_.data(),sizeof(position_counts_));
  const auto rows = std::size_t(position_counts_[0]);
  if (rows > position_output_.size())
    throw std::logic_error("inconsistent device position count");
  const auto bytes = rows * sizeof(position_output_[0]);
  if (bytes)
    engine::readback(*device_position_output_,position_output_.data(),bytes);
  return sizeof(position_counts_)+bytes;
}

void TickExecution::compile_coverage() {
  auto &r = *h_.runtime_;
  const auto suffix = std::to_string(selection_.particles().cells->id);
  const int c = h_.contacts_, p = std::max(h_.particles_, 1);
  const auto i = PrimitiveType::i32, wide = PrimitiveType::i64;
  for (int mode = 0; mode < 3; ++mode) {
    IRBuilder b;
    auto *next = array(b, 0, i, 2), *flags = array(b, 1, i),
         *mapping = array(b, 2, i), *counts = array(b, 3, wide),
         *old = array(b, 4, i, 2), *old_flags = array(b, 5, i),
         *old_mapping = array(b, 6, i), *old_counts = array(b, 7, wide),
         *status = array(b, 8, wide);
    auto *wake = b.create_arg_load({9}, i, false, 0);
    write(b, status, {b.get_int32(0)}, b.get_int64(0));
    const auto get = [&](ArgLoadStmt *a, int field) {
      return read(b, a, {b.get_int32(field)});
    };
    const auto activate = [&](ArgLoadStmt *pairs, Stmt *row) {
      for (int side = 0; side < 2; ++side) {
        auto *body = read(b, pairs, at(b, side, row));
        auto valid = b.get_if_guard(
            b.create_if(b.create_logical_and(
                b.create_cmp_ge(body, b.get_int32(0)),
                b.create_cmp_lt(body, b.get_int32(h_.particles_)))),
            true);
        auto present = b.get_if_guard(
            b.create_if(
                NativeSet{h_.prepared_->particles.bindings().presence}.active(
                    b, body)),
            true);
        selection_.particles().activate(b, body);
      }
    };
    {
      auto change =
          b.get_if_guard(b.create_if(b.create_cmp_ne(get(counts, Sources),
                                                     get(old_counts, Sources))),
                         true);
      increment(b, status, 0);
    }
    {
      auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(c), false,
                                      r.cpu_threads());
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      auto *has_new =
          b.create_cmp_lt(b.create_cast(row, wide), get(counts, PairCount));
      auto *has_old =
          b.create_cmp_lt(b.create_cast(row, wide), get(old_counts, PairCount));
      Stmt *different =
          b.create_cmp_ne(read(b, flags, {row}), read(b, old_flags, {row}));
      for (int side = 0; side < 2; ++side)
        different = b.create_logical_or(
            different, b.create_cmp_ne(read(b, next, at(b, side, row)),
                                       read(b, old, at(b, side, row))));
      different = b.create_logical_or(
          b.create_cmp_ne(has_new, has_old),
          b.create_logical_and(b.create_logical_and(has_new, has_old),
                               different));
      auto changed = b.get_if_guard(b.create_if(different), true);
      increment(b, status, 0);
      auto do_wake = b.get_if_guard(b.create_if(wake), true);
      {
        auto active = b.get_if_guard(b.create_if(has_new), true);
        activate(next, row);
      }
      {
        auto active = b.get_if_guard(b.create_if(has_old), true);
        activate(old, row);
      }
    }
    {
      auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(c), false,
                                      r.cpu_threads());
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      auto *has_new =
          b.create_cmp_lt(b.create_cast(row, wide), get(counts, Sources));
      auto *has_old =
          b.create_cmp_lt(b.create_cast(row, wide), get(old_counts, Sources));
      auto *different = b.create_logical_or(
          b.create_cmp_ne(has_new, has_old),
          b.create_logical_and(b.create_logical_and(has_new, has_old),
                               b.create_cmp_ne(read(b, mapping, {row}),
                                               read(b, old_mapping, {row}))));
      auto changed = b.get_if_guard(b.create_if(different), true);
      increment(b, status, 0);
      auto do_wake = b.get_if_guard(b.create_if(wake), true);
      {
        auto active = b.get_if_guard(b.create_if(has_new), true);
        activate(next, read(b, mapping, {row}));
      }
      {
        auto active = b.get_if_guard(b.create_if(has_old), true);
        activate(old, read(b, old_mapping, {row}));
      }
    }
    auto k = Kernel(r, "tick_coverage_" + suffix + "_" + std::to_string(mode),
                    b.extract_ir(),
                    {Param::array(i, 2), Param::array(i), Param::array(i),
                     Param::array(wide), Param::array(i, 2), Param::array(i),
                     Param::array(i), Param::array(wide), Param::array(wide),
                     Param::scalar(i)},
                    engine::MathMode::Strict);
    (mode == 0 ? before_ : mode == 1 ? after_ : compare_) = std::move(k);
  }
  {
    IRBuilder b;
    auto *offsets = array(b, 0, i, 2), *orders = array(b, 1, i, 2);
    std::array<ArgLoadStmt *, 4> out;
    for (int n = 0; n < 4; ++n)
      out[n] = array(b, 2 + n, i, n < 2 ? 2 : 1);
    for (int side = 0; side < 2; ++side) {
      auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(p), false,
                                      r.cpu_threads());
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      for (int column = 0; column < 2; ++column)
        write(b, out[side], at(b, column, row),
              read(b, offsets, at(b, 2 * side + column, row)));
    }
    {
      auto *loop = b.create_range_for(
          b.get_int32(0), b.get_int32(std::max(c, 1)), false, r.cpu_threads());
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      for (int side = 0; side < 2; ++side)
        write(b, out[2 + side], {row}, read(b, orders, at(b, side, row)));
    }
    split_ = Kernel(r, "tick_contact_csr_" + suffix, b.extract_ir(),
                    {Param::array(i, 2), Param::array(i, 2), Param::array(i, 2),
                     Param::array(i, 2), Param::array(i), Param::array(i)},
                    engine::MathMode::Strict);
  }
}
void TickExecution::compile_validation() {
  auto &r = *h_.runtime_;
  const auto suffix = std::to_string(selection_.particles().cells->id);
  const auto wide = PrimitiveType::i64;
  {
    IRBuilder b;
    std::vector<Param> params;
    int count = 0;
    for (const auto &slot : copies_)
      if (slot.staged && slot.type == h_.real_type())
        ++count;
    auto *status = array(b, count, wide);
    write(b, status, {b.get_int32(1)}, b.get_int64(0));
    int arg = 0;
    for (const auto &slot : copies_) {
      if (!slot.staged || slot.type != h_.real_type())
        continue;
      auto *a = array(b, arg++, slot.type, slot.rank);
      params.push_back(Param::array(slot.type, slot.rank));
      for (int field = 0; field < slot.rows; ++field) {
        auto *loop = b.create_range_for(
            b.get_int32(0), b.get_int32(slot.stride), false, r.cpu_threads());
        auto guard = b.get_loop_guard(loop);
        auto *row = b.get_loop_index(loop);
        const auto cell =
            slot.rank == 1 ? std::vector<Stmt *>{row} : at(b, field, row);
        auto invalid = b.get_if_guard(b.create_if(b.create_logical_not(
                                          supported_real(b, read(b, a, cell), h_.profile_.wide()))),
                                      true);
        increment(b, status, 1);
      }
    }
    params.push_back(Param::array(wide));
    validate_ = Kernel(r, "tick_numeric_check_" + suffix, b.extract_ir(),
                       params, engine::MathMode::Strict);
  }
}
void TickExecution::coverage(Geometry &next,
                             Geometry &old,
                             Kernel &k,
                             bool wake) {
  auto call = k.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    for (int side = 0; side < 2; ++side) {
      auto &g = side ? old : next;
      int argument = 4 * side;
      for (int id : {Pairs, PairFlags, SourceMap, Stats})
        ctx.set_arg_ndarray({argument++}, *g.arrays[id]);
    }
    ctx.set_arg_ndarray({8}, *status_);
  }
  engine::argument_int(ctx, 9, wake);
  k.launch(ctx);
}
void TickExecution::split_contacts() {
  auto call = split_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    ctx.set_arg_ndarray({0}, *current_->arrays[Offsets]);
    ctx.set_arg_ndarray({1}, *current_->arrays[Orders]);
    for (int n = 0; n < 4; ++n)
      ctx.set_arg_ndarray({n + 2}, *contact_csr_[n]);
  }
  split_.launch(ctx);
}
void TickExecution::check_numerics() {
  auto call = validate_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    int arg = 0;
    for (const auto &slot : copies_)
      if (slot.staged && slot.type == h_.real_type())
        ctx.set_arg_ndarray({arg++}, *slot.destination);
    ctx.set_arg_ndarray({arg}, *status_);
  }
  validate_.launch(ctx);
}
void TickExecution::run_hierarchy(int phase, const Parameters64 &p) {
  auto &tree = *h_.live_hierarchy_;
  auto &k = hierarchy_[phase];
  const bool spatial = phase != 2 && tree.has_spatial_addresses();
  auto call = k.invocation(!spatial);
  auto &ctx = call.get();
  const bool point = h_.prepared_->capacity.direct_targets();
  const auto *frames = phase == 0 ? tree.frame_bindings() : nullptr;
  const auto *poll_frames = phase == 1 && position_work_ &&
      h_.prepared_->capacity.composed_objects() ? tree.frame_bindings() : nullptr;
  if (!ctx.prepared) {
    for (int input = 0; input < (point ? 19 : 24); ++input)
      tree.bind_input(ctx, input, input);
    for (const auto &entry :
         std::array<std::array<int, 2>, 10>{{{{0, Packets}},
                                             {{1, Selectors}},
                                             {{7, Bodies}},
                                             {{8, Groups}},
                                             {{13, Previous}},
                                             {{14, HierarchyCounters}},
                                             {{15, Counters}},
                                             {{16, GroupDelta}},
                                             {{point ? 21 : 28, Visits}},
                                             {{point ? 22 : 29, GroupFlags}}}})
      ctx.set_arg_ndarray({entry[0]}, *values_[entry[1]]);
    if (phase != 2 && position_work_) {
      h_.bind(ctx,23,h_.particle_array_.get(),h_.particle_values_,
              {h_.particle_components(),int(position_output_.size())});
      ctx.set_arg_ndarray({24},*position_work_);
      if (phase == 0) {
        if (device_position_evaluated_)
          ctx.set_arg_ndarray({25},*device_position_evaluated_);
        else
          ctx.set_arg_external_array_with_shape({25},reinterpret_cast<std::uintptr_t>(&position_evaluated_),
              sizeof(position_evaluated_),{1});
      }
    }
    if (frames)
      ctx.set_arg_ndarray({26}, *frames);
    if (poll_frames)
      ctx.set_arg_ndarray({25+int(bool(values_[Peers]))},*poll_frames);
    if (values_[Peers] && phase!=2) {
      const int peer_argument=phase==1 ? (position_work_ ? 25 : 23)
                                     : (frames ? 29 : position_work_ ? 26 : 23);
      ctx.set_arg_ndarray({peer_argument},*values_[Peers]);
    }
    if (current_) {
      ctx.set_arg_ndarray({19}, *current_->arrays[Pairs]);
      ctx.set_arg_ndarray({20}, *contact_csr_[0]);
      ctx.set_arg_ndarray({21}, *contact_csr_[2]);
      ctx.set_arg_ndarray({22}, *contact_csr_[1]);
      ctx.set_arg_ndarray({23}, *contact_csr_[3]);
    }
  }
  engine::argument_int(ctx, point ? 19 : 24, tree.node_count());
  engine::argument_int(ctx, point ? 20 : 26, phase == 2 ? 0 : point && phase == 0 ? p.dt > 0 : -1);
  if (!point) {
    engine::argument_float(ctx,25,p.gravity);
    engine::argument_float(ctx,27,p.contact_stiffness);
  }
  if (poll_frames)
    engine::argument_int(ctx,26+int(bool(values_[Peers])),tree.frame_count());
  if (spatial)
    tree.bind_spatial(ctx, (phase == 0 ? 29 : 27) + int(bool(values_[Peers])), phase == 1);
  const bool device_target = phase == 0 && device_position_evaluated_;
  if (device_target)
    h_.runtime_->program().fill_ndarray_fast_u32(device_position_evaluated_.get(),0);
  if (frames) {
    // Every pass reads the same completed field packets. Processing frames
    // first makes the parent's accepted motion available to its members.
    engine::argument_int(ctx, 28, tree.frame_count());
    for (int depth = 0; depth <= tree.frame_depth(); ++depth) {
      engine::argument_int(ctx, 27, depth);
      k.launch(ctx);
    }
  } else {
    k.launch(ctx);
  }
  if (device_target)
    engine::readback(*device_position_evaluated_,&position_evaluated_,sizeof(position_evaluated_));
}
// The collinear fixture has two equal-mass leaves at symmetric offsets in
// every byte. Preserve the accepted left/right order and project a penetrating
// proposal to the two touching centres. Both positions are exactly encodable
// in the retained FP32 publication format.
void TickExecution::compile_nibble_occupancy() {
  IRBuilder b;
  const auto f = PrimitiveType::f32, i = PrimitiveType::i32;
  auto *accepted = array(b, 0, f, 2);
  auto *candidate = array(b, 1, f, 2);
  auto *work = array(b, 2, i, 2);
  auto *pairs = array(b, 3, i, 2);
  auto *counts = array(b, 4, i);
  const auto counter = [&](int index) { return b.create_external_ptr(counts, {b.get_int32(index)}); };
  auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(nibble_pairs_->shape.back()),
                                  false, h_.runtime_->cpu_threads());
  {
    auto pair_scope = b.get_loop_guard(loop);
    const auto pair = b.get_loop_index(loop);
    const std::array<Stmt *,2> members{read(b, pairs, at(b, 0, pair)),
                                       read(b, pairs, at(b, 1, pair))};
    std::array<Stmt *,2> old_x{}, next_x{}, states{};
    auto *zero = b.get_float32(0);
    auto *one = b.get_float32(1);
    Stmt *valid = b.get_int32(1);
    for (std::size_t n = 0; n < members.size(); ++n) {
      auto *member = members[n];
      auto *state = read(b, work, at(b, 0, member));
      states[n] = state;
      auto *has_candidate = b.create_cmp_gt(state, b.get_int32(0));
      valid = b.create_logical_and(valid, b.create_cmp_ge(state, b.get_int32(0)));
      for (int axis = 0; axis < 3; ++axis) {
        const auto position = at(b, kLocalX + axis, member);
        auto *before = read(b, accepted, position);
        auto *after = b.create_select(has_candidate, read(b, candidate, position), before);
        if (axis == 0) {
          old_x[n] = before;
          next_x[n] = after;
        } else {
          valid = b.create_logical_and(valid, b.create_cmp_eq(after, zero));
        }
      }
    }
    valid = b.create_logical_and(valid, b.create_cmp_eq(b.create_add(old_x[0], old_x[1]), zero));
    valid = b.create_logical_and(valid, b.create_cmp_eq(b.create_add(next_x[0], next_x[1]), zero));
    const auto old_delta = b.create_sub(old_x[1], old_x[0]);
    if (nibble_project_)
      valid = b.create_logical_and(valid, b.create_cmp_ge(b.create_abs(old_delta), one));
    const auto first_left = b.create_cmp_gt(old_delta, zero);
    const auto delta = b.create_sub(next_x[1], next_x[0]);
    const auto ordered_delta = b.create_select(first_left, delta, b.create_neg(delta));
    auto *contact = nibble_project_ ? static_cast<Stmt *>(b.create_cmp_lt(ordered_delta, one))
                                    : b.get_int32(0);
    const auto both_moved = b.create_logical_and(b.create_cmp_eq(states[0], b.get_int32(2)),
                                                 b.create_cmp_eq(states[1], b.get_int32(2)));
    valid = b.create_logical_and(valid,
        b.create_logical_or(b.create_logical_not(contact), both_moved));
    std::array<Stmt *,2> touching{
      b.create_select(first_left, b.get_float32(-0.5f), b.get_float32(0.5f)),
      b.create_select(first_left, b.get_float32(0.5f), b.get_float32(-0.5f)),
    };
    const auto checked = b.create_if(valid);
    {
      auto admissible = b.get_if_guard(checked, true);
      b.create_atomic_add(counter(0), b.get_int32(1));
      auto hits = b.get_if_guard(b.create_if(contact), true);
      const auto overlap = b.create_max(zero, b.create_sub(one, b.create_abs(delta)));
      b.create_atomic_add(counter(1), b.get_int32(1));
      b.create_atomic_max(counter(2), b.create_bit_cast(overlap, i));
      for (std::size_t n = 0; n < members.size(); ++n)
        write(b, candidate, at(b, kLocalX, members[n]), touching[n]);
    }
    {
      auto invalid = b.get_if_guard(checked, false);
      b.create_atomic_add(counter(3), b.get_int32(1));
    }
    if (nibble_trace_) {
      const auto stride = nibble_pairs_->shape.back();
      for (std::size_t n = 0; n < members.size(); ++n) {
        const std::array<Stmt *,3> positions{old_x[n],next_x[n],
            b.create_select(contact,touching[n],next_x[n])};
        for (std::size_t stage=0;stage<positions.size();++stage) {
          auto *index=b.create_add(pair,b.get_int32(4+stride*(2*stage+n)));
          b.create_global_store(b.create_external_ptr(counts,{index}),b.create_bit_cast(positions[stage],i));
        }
      }
    }
  }
  nibble_occupancy_ = Kernel(*h_.runtime_, "experimental_nibble_occupancy", b.extract_ir(),
      {Param::array(f, 2), Param::array(f, 2), Param::array(i, 2),
       Param::array(i, 2), Param::array(i)}, engine::MathMode::Strict);
}

void TickExecution::bind_nibble_pairs() {
  const auto &s = *h_.prepared_;
  const auto count = nibble_pairs_->shape.back();
  std::vector<int> parents;
  h_.live_hierarchy_->inspect_frame_parents(parents);
  if (parents.size() != std::size_t(3 * count) || h_.live_hierarchy_->frame_count() != 2 * count)
    throw std::logic_error("nibble trial requires two member frames per byte");
  std::vector<std::array<int,2>> by_parent(parents.size(), {-1,-1});
  std::uint64_t nibble_mass=0;
  const auto checked_parent=[&](std::size_t member) {
    const auto parent=parents.at(member);
    const auto mass=s.source_masses[member];
    if (parent<0 || parents.at(parent)>=0 || !mass || mass>UINT64_MAX/2 ||
        (nibble_mass && mass!=nibble_mass) || s.source_masses[parent]!=2*mass)
      throw std::logic_error("invalid nibble trial owner or exact mass");
    nibble_mass=mass;
    return parent;
  };
  if (nibble_trace_) {
    if (s.live.edges!=std::size_t(2*count))
      throw std::logic_error("ordered trace requires just the two slot rows per pair");
    for (std::size_t i=0;i<s.live.edges;++i) {
      const auto &edge=s.edges[i];
      const auto member=edge.first.record;
      auto &pair=by_parent[checked_parent(member)];
      if (edge.ordinal>=pair.size() || s.source_counts[i]!=nibble_mass ||
          edge.share!=1 || pair[edge.ordinal]>=0)
        throw std::logic_error("ordered trace requires distinct exact slots 0 and 1");
      pair[edge.ordinal]=member;
    }
  } else {
    for (std::size_t member=0;member<parents.size();++member) {
      if (parents[member]<0) continue;
      auto &pair=by_parent[checked_parent(member)];
      if (pair[0]<0) pair[0]=int(member);
      else if (pair[1]<0) pair[1]=int(member);
      else throw std::logic_error("nibble trial owner has more than two members");
    }
  }
  std::vector<int> records(2 * std::size_t(count));
  int pair = 0;
  for (std::size_t parent = 0; parent < parents.size(); ++parent) {
    if (parents[parent] >= 0) continue;
    const auto &members = by_parent[parent];
    if (members[0] < 0 || members[1] < 0 || members[0]==members[1] || pair == count)
      throw std::logic_error("nibble trial owner lacks a complete pair");
    records[pair] = members[0];
    records[count + pair] = members[1];
    ++pair;
  }
  if (pair != count) throw std::logic_error("nibble trial pair count changed");
  if (nibble_trace_) {
    h_.live_hierarchy_->check_ordered_byte_weights(parents,nibble_mass);
    const auto mass=static_cast<unsigned long long>(nibble_mass);
    std::fprintf(stderr,"ordered-byte-ledger %d %llu %llu %llu\n",2*count,mass,2*mass,mass);
  }
  engine::upload(*nibble_pairs_, records.data(), records.size() * sizeof(int));
  h_.runtime_->synchronize();
  nibble_generation_ = s.generation;
}

void TickExecution::run_nibble_occupancy() {
  const auto &s = *h_.prepared_;
  if (nibble_generation_ != s.generation) bind_nibble_pairs();
  h_.runtime_->program().fill_ndarray_fast_u32(nibble_counts_.get(), 0);
  auto invocation = nibble_occupancy_.invocation(true);
  auto &ctx = invocation.get();
  if (!ctx.prepared) {
    h_.bind(ctx, 0, h_.particle_array_.get(), h_.particle_values_,
            {h_.particle_components(), h_.particles_});
    ctx.set_arg_ndarray({1}, *values_[Bodies]);
    ctx.set_arg_ndarray({2}, *position_work_);
    ctx.set_arg_ndarray({3}, *nibble_pairs_);
    ctx.set_arg_ndarray({4}, *nibble_counts_);
  }
  nibble_occupancy_.launch(ctx);
  auto &counts=nibble_readback_;
  engine::readback(*nibble_counts_, counts.data(), counts.size() * sizeof(counts.front()));
  const auto pairs=nibble_pairs_->shape.back();
  if (counts[3] || counts[0] != pairs)
    throw std::logic_error("nibble trial requires finite symmetric, collinear candidates");
  if (!nibble_trace_)
    std::fprintf(stderr, "nibble-occupancy %llu %d %d %08x\n",
        static_cast<unsigned long long>(s.completed_ticks + 1), counts[0], counts[1],
        static_cast<unsigned>(counts[2]));
}

void TickExecution::report_nibble_trace(std::uint64_t completed_tick) const {
  const auto &counts=nibble_readback_;
  const auto pairs=nibble_pairs_->shape.back();
  std::array<unsigned,12> extrema{};
  for (unsigned column=0;column<6;++column) {
    const auto start=counts.begin()+4+column*pairs;
    const auto [low,high]=std::minmax_element(start,start+pairs,[](auto a,auto b) {
      float xa{},xb{};
      std::memcpy(&xa,&a,sizeof(xa));
      std::memcpy(&xb,&b,sizeof(xb));
      return xa<xb;
    });
    extrema[2*column]=static_cast<unsigned>(*low);
    extrema[2*column+1]=static_cast<unsigned>(*high);
  }
  std::fprintf(stderr,"ordered-byte %llu %d %d %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x\n",
      static_cast<unsigned long long>(completed_tick),counts[0],counts[1],extrema[0],extrema[1],extrema[2],
      extrema[3],extrema[4],extrema[5],extrema[6],extrema[7],extrema[8],extrema[9],extrema[10],extrema[11]);
}

void TickExecution::run_physics(const Parameters64 &p) {
  const bool contacts = !h_.prepared_->capacity.independent_fields();
  const bool targets = h_.prepared_->capacity.direct_targets();
  const auto &old = h_.previous_parameters_;
  const bool changed = targets ? (p.dt == 0) != (old.dt == 0)
      : p.gravity != old.gravity || p.dt != old.dt ||
        (contacts && p.contact_stiffness != old.contact_stiffness) ||
        p.reach_strength != old.reach_strength;
  h_.activity_->begin(h_, h_.mode_ == TickMode::AllLoaded,
                      h_.invalidated_ || changed, !targets && p.reach_strength != 0, this);
  if (targets) {
    run_hierarchy(2, p);
    run_hierarchy(0, p);
    // Experimental occupancy operates on the same candidate that the
    // address bank and field reductions will consume.
    if (nibble_pairs_ && h_.live_hierarchy_->frame_count() && p.dt > 0)
      run_nibble_occupancy();
    if (h_.live_hierarchy_->has_spatial_addresses())
      h_.live_hierarchy_->stage_spatial(*values_[Bodies], *position_work_);
    run_hierarchy(1, p);
    return;
  }
  h_.launch_clear(false, this);
  if (h_.live_hierarchy_installed()) {
    run_hierarchy(2, p);
    run_hierarchy(0, p);
  } else
    h_.launch_force(p, this);
  if (contacts)
    h_.launch_contact(p, this);
  h_.launch_integrate(p, this);
  if (contacts)
    h_.activity_->touch_contacts(h_, p.contact_stiffness, this);
  if (h_.live_hierarchy_installed())
    run_hierarchy(1, p);
  else {
    h_.activity_->mark(h_, h_.mode_ == TickMode::AllLoaded, this);
    h_.launch_centroid(p, false, this);
    h_.activity_->touch(h_, p.gravity, this);
  }
}

std::uint64_t TickExecution::tick_work_bound(TickResult &q) const {
  const auto &l = h_.prepared_->capacity.limits();
  const auto p = l[Budget::Particles], g = l[Budget::Fields],
             e = l[Budget::Participation], c = l[Budget::Contacts],
             n = l[Budget::CascadeNodes];
  q.copy_values = 2 * copy_values_;
  if (!h_.prepared_->capacity.independent_fields())
    q.copy_values += 2 * (7 * std::max<std::uint64_t>(p, 1) +
                         13 * std::max<std::uint64_t>(c, 1) + 20) +
                     4 * std::max<std::uint64_t>(p, 1) +
                     2 * std::max<std::uint64_t>(c, 1);
  for (const auto &slot : copies_)
    if (!slot.staged)
      q.copy_values += std::uint64_t(slot.rows) * slot.stride;
  // Units are typed scalar-copy slots or bounded source/reference-row
  // evaluations, not FLOPs. C3 recipient checks can revisit each connected
  // response and contact for every covered occurrence; charge that product.
  const auto add = [](std::uint64_t a, std::uint64_t b) {
    return b > UINT64_MAX - a ? UINT64_MAX : a + b;
  };
  const auto mul = [](std::uint64_t a, std::uint64_t b) {
    return a && b > UINT64_MAX / a ? UINT64_MAX : a * b;
  };
  const auto references = add(add(l[Budget::LiveResponses], mul(2, c)), 1);
  q.numerical_work_bound = add(256, mul(32, add(add(p, g), add(e, c))));
  q.numerical_work_bound = add(q.numerical_work_bound, mul(64, n));
  q.numerical_work_bound = add(
      q.numerical_work_bound,
      mul(32, add(add(l[Budget::CascadeLinks], l[Budget::CascadeReferences]),
                  l[Budget::LiveResponses])));
  q.numerical_work_bound =
      add(q.numerical_work_bound,
          mul(64, mul(l[Budget::CascadeCoverage], references)));
  q.selection_work_bound = add(mul(8, add(p, g)), mul(8, c));
  if (!position_output_.empty())
    q.selection_work_bound = add(q.selection_work_bound,mul(6,p));
  if (h_.live_hierarchy_ && h_.live_hierarchy_->frame_bindings()) {
    const auto &tree = *h_.live_hierarchy_;
    const auto depth = tree.frame_depth();
    std::uint64_t search_steps = 1;
    for (auto rows = tree.frame_count(); rows; rows >>= 1) ++search_steps;
    const auto lookups = add(mul(p, depth + 1), l[Budget::CascadeCoverage]);
    q.numerical_work_bound = add(q.numerical_work_bound, mul(32, p));
    q.numerical_work_bound = add(q.numerical_work_bound, mul(8, mul(lookups, search_steps)));
    if (h_.prepared_->capacity.composed_objects()) {
      q.copy_values += tree.spatial_copy_values();
      // Spatial extent reduction and packing visit the bounded live placements
      // and clear their per-owner extent rows before the field pass.
      q.numerical_work_bound = add(q.numerical_work_bound, mul(32, add(p, tree.frame_count())));
      const auto sources = l[Budget::CascadeReferences];
      // Each field sizes its working unit before the weighted reduction.
      const auto field_differences=add(mul(2,sources),
          mul(l[Budget::LiveResponses],h_.prepared_->capacity.separates_peers() ? 2 : 1));
      q.numerical_work_bound = add(q.numerical_work_bound, mul(8, add(n, sources)));
      const auto connector_lookups=mul(mul(2,depth+1),field_differences);
      q.numerical_work_bound=add(q.numerical_work_bound,mul(8,mul(search_steps,connector_lookups)));
      q.numerical_work_bound=add(q.numerical_work_bound,
          mul(32,mul(tree.outer_search_steps(),field_differences)));
    }
    q.selection_work_bound = add(q.selection_work_bound,
        mul(8, add(mul(p, depth), l[Budget::CascadeCoverage])));
  }
  if (nibble_pairs_)
    q.numerical_work_bound = add(q.numerical_work_bound, mul(nibble_trace_ ? 96 : 64, p / 3));
  return add(add(q.copy_values, q.numerical_work_bound),
             q.selection_work_bound);
}

void TickExecution::copy_completed_positions_from(const TickExecution &old) {
  const auto rows = std::size_t(old.position_counts_[0]);
  if (rows > old.position_output_.size() || rows > position_output_.size())
    throw std::logic_error("completed positions exceed the staged output extent");
  // The publish kernel already borrows the destination vector. Preserve its
  // backing while transferring the compact rows of the completed tick.
  std::copy_n(old.position_output_.begin(), rows, position_output_.begin());
  position_counts_ = old.position_counts_;
}

TickResult TickExecution::tick(std::uint64_t expected,
                               const Parameters64 &p,
                               std::uint64_t tick_limit,
                               std::uint64_t geometry_limit) {
  auto &s = *h_.prepared_;
  const auto &l = s.capacity.limits();
  const bool contacts = !s.capacity.independent_fields();
  TickResult q;
  q.numerical_profile = h_.profile_;
  q.context = s.particles.context();
  q.generation = s.generation;
  q.completed_ticks = s.completed_ticks;
  if (!h_.ready_)
    return q;
  if (expected != s.generation) {
    q.status = TickStatus::Stale;
    return q;
  }
  if (s.capacity.direct_targets() && !h_.live_hierarchy_installed()) {
    q.status = TickStatus::Unsupported;
    return q;
  }
  try {
    h_.validate_tick_parameters(p);
  } catch (const std::invalid_argument &) {
    q.status = TickStatus::InvalidInput;
    return q;
  }
  if (s.completed_ticks == UINT64_MAX) {
    q.status = TickStatus::Unsupported;
    return q;
  }
  if (tick_limit == UINT64_MAX)
    tick_limit = l[Budget::TickWork];
  if (geometry_limit == UINT64_MAX)
    geometry_limit = l[Budget::GeometryWork];
  const auto exhaust = [&](Budget b, std::uint64_t required,
                           std::uint64_t capacity) {
    q.status = TickStatus::CapacityExhausted;
    q.failure = {b, required, capacity};
    return q;
  };
  if (tick_limit > l[Budget::TickWork])
    return exhaust(Budget::TickWork, tick_limit, l[Budget::TickWork]);
  if (geometry_limit > l[Budget::GeometryWork])
    return exhaust(Budget::GeometryWork, geometry_limit,
                   l[Budget::GeometryWork]);
  q.required_work = tick_work_bound(q);
  if (q.required_work > tick_limit)
    return exhaust(Budget::TickWork, q.required_work, tick_limit);
  const auto collect_geometry = [&](Geometry &g, GeometryResult &result) {
    result = g.discover(geometry_limit - q.geometry_work);
    q.geometry_work += result.required_work;
    q.synchronizations += result.synchronizations;
    q.readback_bytes += result.readback_bytes;
    if (result.status == GeometryStatus::Ok)
      return true;
    q.status = result.status == GeometryStatus::CapacityExhausted
                   ? TickStatus::CapacityExhausted
                   : TickStatus::InvalidNumerics;
    q.failure = result.failure;
    if (q.failure.budget == Budget::GeometryWork)
      q.failure = {Budget::GeometryWork, q.geometry_work, geometry_limit};
    return false;
  };
  try {
    h_.validate_prepared_bindings();
    if (h_.live_hierarchy_)
      h_.live_hierarchy_->validate();
    const auto start = std::chrono::steady_clock::now();
    // A healthy rejection does not publish or erase the last result batch.
    // Clear only the recorded rows before using this workspace again.
    if (position_evaluated_)
      publish_positions(false);
    copy(false);
    selection_.stage();
    if (contacts && !collect_geometry(*current_, q.current))
      return q;
    const auto hierarchy_references =
        h_.live_hierarchy_ ? h_.live_hierarchy_->reference_count() : 0;
    const auto current_references =
        s.live.references() + hierarchy_references +
        2 * (installed_contact_count() + q.current.contacts);
    if (current_references > l[Budget::References])
      return exhaust(Budget::References, current_references,
                     l[Budget::References]);
    if (contacts) {
      coverage(*current_, *installed_, before_, true);
      split_contacts();
    }
    if (s.failure_point == 200)
      throw std::runtime_error("injected candidate failure");
    run_physics(p);
    const bool ran_nibble_pass=nibble_pairs_ && h_.live_hierarchy_->frame_count() && p.dt>0;
    if (ran_nibble_pass)
      q.readback_bytes+=nibble_readback_.size()*sizeof(nibble_readback_.front());
    if (device_position_evaluated_)
      q.readback_bytes += sizeof(position_evaluated_);
    if (contacts && !collect_geometry(*candidate_, q.candidate))
      return q;
    const auto references = s.live.references() + hierarchy_references +
                            2 * (installed_contact_count() +
                                 q.current.contacts + q.candidate.contacts);
    if (references > l[Budget::References])
      return exhaust(Budget::References, references, l[Budget::References]);
    if (contacts) {
      coverage(*candidate_, *current_, after_, true);
      coverage(*candidate_, *installed_, compare_, false);
    }
    check_numerics();
    h_.runtime_->synchronize();
    ++q.synchronizations;
    engine::readback(*status_, status_values_.data(), sizeof(status_values_));
    q.readback_bytes += sizeof(status_values_);
    q.coverage_changed = contacts && status_values_[0] != 0;
    Demand report =
        h_.activity_->report(h_.exposed_, h_.exposed_fields_,
                             values_[Counters].get(), values_[Focus].get());
    q.readback_bytes +=
        TrialCounterCount * sizeof(std::int64_t) + 8 * sizeof(double);
    std::array<std::int64_t, 10> tree_counts{};
    if (h_.live_hierarchy_) {
      engine::readback(*values_[HierarchyCounters], tree_counts.data(),
                       sizeof(tree_counts));
      q.readback_bytes += sizeof(tree_counts);
      if (h_.live_hierarchy_installed() && !s.capacity.direct_targets())
        report.force_skipped =
            h_.live_hierarchy_->response_count() - report.force_requests;
    }
    if (status_values_[1] || report.numerical_errors || tree_counts[0]) {
      q.status = TickStatus::InvalidNumerics;
      return q;
    }
    if (q.coverage_changed && s.generation == UINT64_MAX) {
      q.status = TickStatus::Unsupported;
      return q;
    }
    // No healthy rejection is possible beyond this point. Readers remain
    // excluded until numerical, contact and native selection copies finish.
    copy(true);
    if (h_.live_hierarchy_ && h_.live_hierarchy_->has_spatial_addresses())
      h_.live_hierarchy_->publish_spatial();
    if (!position_output_.empty())
      q.readback_bytes += publish_positions(true);
    if (s.failure_point == 201)
      throw std::runtime_error("injected publication failure");
    selection_.publish();
    h_.runtime_->synchronize();
    ++q.synchronizations;
    if (contacts)
      installed_->counts = candidate_->counts;
    if (q.coverage_changed) {
      ++s.generation;
      if (h_.live_hierarchy_)
        h_.live_hierarchy_->retag_generation(s.generation);
    }
    ++s.completed_ticks;
    if (!position_output_.empty()) {
      const auto rows = std::size_t(position_counts_[0]);
      const auto invalid = std::size_t(position_counts_[1]);
      if (rows > position_output_.size() || invalid > rows)
        throw std::logic_error("inconsistent completed position counts");
      const auto changed = rows-invalid;
      constexpr auto xyz_bytes = 3*sizeof(float);
      q.positions = TickPositionCounts{s.generation,report.particles_evaluated*xyz_bytes,
          changed*xyz_bytes,changed*sizeof(position_output_[0])+invalid*sizeof(std::int32_t),
          changed,invalid};
      q.copy_values += 3*changed;
    }
    h_.previous_parameters_ = p;
    h_.invalidated_ = false;
    report.frame_anchor = h_.frame_anchor_;
    report.tick_ms = std::chrono::duration<double, std::milli>(
                         std::chrono::steady_clock::now() - start)
                         .count();
    h_.timings_.kernel_ms += report.tick_ms;
    h_.demand_ = report;
    q.generation = s.generation;
    q.completed_ticks = s.completed_ticks;
    q.status = TickStatus::Ok;
    if (ran_nibble_pass && nibble_trace_)
      report_nibble_trace(s.completed_ticks);
    return q;
  } catch (...) {
    h_.ready_ = false;
    throw;
  }
}

std::array<const Kernel *, 31> TickExecution::qualification_kernels() const {
  std::array<const Kernel *, 31> out{};
  int n = 0;
  for (const auto &k : numerical_)
    out[n++] = &k;
  for (int i = 0; i < 4; ++i)
    out[n++] = &activity_[i];
  for (const auto &k : hierarchy_)
    out[n++] = h_.live_hierarchy_ ? &k : nullptr;
  for (const auto *geometry : {current_.get(), candidate_.get()}) {
    for (std::size_t i=0; i<4; ++i)
      out[n++] = geometry ? &geometry->kernels[i] : nullptr;
    out[n++] = geometry ? &geometry->reset : nullptr;
  }
  for (const auto *k :
       {&stage_, &publish_, &before_, &after_, &compare_, &split_, &validate_})
    out[n++] = k;
  return out;
}

std::array<const Ndarray *, 47> TickExecution::qualification_surfaces() const {
  std::array<const Ndarray *, 47> out{};
  int n = 0;
  for (const auto &value : values_)
    out[n++] = value.get();
  for (const auto *geometry : {current_.get(), candidate_.get()})
    for (int i=0; i<GeometryArrayCount; ++i)
      out[n++] = geometry ? geometry->arrays[i].get() : nullptr;
  for (const auto &value : contact_csr_)
    out[n++] = value.get();
  out[n++] = status_.get();
  return out;
}

std::size_t TickExecution::binding_bytes() const {
  std::size_t bytes = selection_.binding_bytes();
  for (const auto *group : {&numerical_})
    for (const auto &k : *group)
      bytes += k.prepared_bytes();
  for (const auto &k : activity_)
    bytes += k.prepared_bytes();
  if (h_.live_hierarchy_)
    for (const auto &k : hierarchy_)
      bytes += k.prepared_bytes();
  for (const auto *g : {current_.get(), candidate_.get()}) {
    if (!g) continue;
    for (const auto &k : g->kernels)
      bytes += k.prepared_bytes();
    bytes += g->reset.prepared_bytes();
  }
  for (const auto *k :
       {&stage_, &publish_, &before_, &after_, &compare_, &validate_, &split_,
        &publish_positions_})
    bytes += k->prepared_bytes();
  return bytes;
}
}  // namespace field::detail

namespace field {
TickPositionUpdate TickPositionView::at(std::size_t index) const {
  if (index >= size_)
    throw std::out_of_range("position result row");
  const auto &row = rows_[index];
  const auto record = (row[0] < 0 ? -row[0] : row[0])-1;
  TickPositionUpdate result{headers_[record],std::nullopt};
  if (row[0] > 0) {
    result.xyz.emplace();
    std::memcpy(result.xyz->data(),row.data()+1,3*sizeof(float));
  }
  return result;
}

TickPositionView Harness::position_updates(const TickResult &tick) const {
  if (!prepared_ || !ready_ || !tick_execution_ || !tick.positions ||
      tick.status != TickStatus::Ok || tick.context != prepared_->particles.context() ||
      tick.generation != prepared_->generation ||
      tick.completed_ticks != prepared_->completed_ticks)
    throw std::invalid_argument("position results require the current completed tick");
  // A queued insertion publishes after the tick. It adds records while
  // preserving the old claims used by the position result.
  if (tick.positions->generation != prepared_->generation &&
      (!tick.insertion || tick.insertion->status != UpdateStatus::Ok ||
       tick.positions->generation+1 != tick.generation ||
       tick.insertion->generation != tick.generation))
    throw std::invalid_argument("position results require the current completed tick");
  TickPositionView view;
  view.rows_ = tick_execution_->position_output_.data();
  view.headers_ = prepared_->particle_headers.data();
  view.size_ = std::size_t(tick_execution_->position_counts_[0]);
  return view;
}

TickResult Harness::tick_prepared(std::uint64_t generation,
                                  const Parameters64 &p,
                                  std::uint64_t tick_work,
                                  std::uint64_t geometry_work) {
  if (!tick_execution_) {
    TickResult q;
    q.numerical_profile = profile_;
    q.status = TickStatus::Unsupported;
    return q;
  }
  return tick_execution_->tick(generation, p, tick_work, geometry_work);
}
}  // namespace field
