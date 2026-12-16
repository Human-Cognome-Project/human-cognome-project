#include "field/prepared_storage.h"

#include <algorithm>
#include <limits>
#include <new>
#include <stdexcept>
#include <string_view>
#if defined(__linux__)
#include <sys/resource.h>
#endif

#include "engine/transfer.h"
#include "field/centroid_cascade.h"
#include "field/live_hierarchy.h"
#include "field/tick_execution.h"
#include "field/placement.h"
#include "field/retained_growth.h"

namespace field::detail {
namespace {
std::size_t multiply(std::size_t a, std::size_t b) {
  if (a && b > std::numeric_limits<std::size_t>::max() / a)
    throw std::overflow_error("prepared workspace product overflow");
  return a * b;
}
void add(std::size_t &sum, std::size_t value) {
  if (value > std::numeric_limits<std::size_t>::max() - sum)
    throw std::overflow_error("prepared workspace sum overflow");
  sum += value;
}
std::size_t physical(std::size_t n) {
  return std::max(n, std::size_t{1});
}
std::uint64_t address_space_limit() {
#if defined(__linux__)
  rlimit memory{};
  if (getrlimit(RLIMIT_AS, &memory) == 0 && memory.rlim_cur != RLIM_INFINITY)
    return memory.rlim_cur;
#endif
  return UINT64_MAX;
}
PreparedCapacity checked_storage(engine::Runtime &runtime,
                                 const PreparedCapacity &capacity) {
  const auto required = PreparedStorage::required_scratch(
      capacity.limits(), runtime.on_cuda(), capacity.profile(), capacity.hierarchy_mode(),
      capacity.motion(),capacity.owned_positions(),capacity.retained_response());
  if (required > capacity.limits()[Budget::ScratchBytes])
    throw CapacityError({Budget::ScratchBytes, required,
                         capacity.limits()[Budget::ScratchBytes]});
  // An explicit process limit bounds even the minimum typed host backing.
  // The address space may contain other allocations as well.
  if (!runtime.on_cuda()) {
    const auto limit = address_space_limit();
    const auto workspace=PreparedStorage::workspace_bytes(capacity.limits(),capacity.profile(),
        capacity.hierarchy_mode(),capacity.motion(),capacity.owned_positions(),false,capacity.retained_response());
    if (workspace > limit)
      throw CapacityError({Budget::ScratchBytes, workspace, limit});
  }
  return capacity;
}
}  // namespace

std::vector<StorageExtent> PreparedStorage::workspace_layout(
    const BudgetDemand &l, NumericalProfile profile, PreparedHierarchyMode mode, PreparedMotion motion,
    bool owned_positions, bool cuda, RetainedResponse response) {
  const PreparedCapacity validate(l, profile, mode, profile.retained_float()
      ? PreparedMotion::DirectTarget : motion,owned_positions,response);
  const bool point = validate.direct_targets();
  const auto p = l[Budget::Particles], g = l[Budget::Fields],
             e = l[Budget::Participation], c = l[Budget::Contacts],
             f = l[Budget::Focus], b = validate.initial_command_capacity();
  const auto particle_batch = validate.record_batch_capacity(Budget::Particles);
  const auto field_batch = validate.record_batch_capacity(Budget::Fields);
  const auto claims = std::max(particle_batch, field_batch);
  constexpr std::uint64_t axis=INT32_MAX;
  const auto check_axis=[&](Budget budget,std::uint64_t units,std::uint64_t maximum) {
    if (units>maximum) throw CapacityError({budget,units,maximum});
  };
  // Flat allocation axes and signed offset arithmetic in the native views.
  check_axis(Budget::ScratchBytes,(2*p+g+e+c)*sizeof(int),axis*sizeof(int));
  check_axis(Budget::Fields,g,(axis-12)/14);
  if (l[Budget::LiveResponses]) {
    check_axis(Budget::CascadeNodes,l[Budget::CascadeNodes],axis/(10+validate.distance_targets()));
    check_axis(Budget::CascadeReferences,l[Budget::CascadeReferences],axis/2);
    check_axis(Budget::LiveResponses,l[Budget::LiveResponses],axis/(4+validate.separates_peers()));
    if (validate.separates_peers())
      check_axis(Budget::CascadeCoverage,l[Budget::CascadeCoverage],axis/2);
  }
  std::vector<StorageExtent> result;
  const auto extent = [&](const char *name, std::size_t n, std::size_t bytes,
                          std::size_t copies) {
    result.push_back({name, physical(n), bytes, copies,
                      multiply(multiply(physical(n), bytes), copies)});
  };
  // Headers and commands are host metadata; only actual typed kernel inputs
  // have backend copies. There is no duplicate opaque reserve.
  extent("particle-headers", p, sizeof(engine::RecordHandle), 2);
  extent("source-masses", p, sizeof(std::uint64_t), 2);
  extent("field-headers", g, sizeof(engine::RecordHandle), 2);
  extent("participation-headers", e, sizeof(RelationshipHeader), 2);
  extent("source-counts", e, sizeof(std::uint64_t), 2);
  extent("contact-headers", c, sizeof(RelationshipHeader), 2);
  extent("focal-references", f, sizeof(engine::RecordHandle), 1);
  extent("prospective-focus", f, sizeof(int), 2);
  extent("prospective-focus-control", 1,
         sizeof(taichi::lang::Ndarray) + 4 * sizeof(int), 1);
  extent("batch-commands", b, sizeof(UpdateCommand), 1);
  extent("batch-results", claims, sizeof(engine::RecordResult), 1);
  extent("retired-references", claims, sizeof(engine::RecordHandle), 1);
  extent("resolved-references", b, sizeof(engine::RecordHandle), 1);
  // Sentinels belong to each of the eight separate logical CSR arrays.
  extent("prospective-csr",
         (point ? 2 : 6) * physical(p) + 2 * physical(g) + 2 * physical(e) +
             (point ? 0 : 2 * physical(c)),
         sizeof(int), 1);
  extent("csr-counts", std::max(p, g), sizeof(int), 1);
  extent("csr-cursors", std::max(p, g), sizeof(int), 1);
  extent("validation", 2 * p + g + e + c, sizeof(int), 2);
  extent("derived-results", 14 * physical(g) + 12, profile.bytes(), 1);
  extent("candidate-edges", 2 * physical(e), sizeof(int), 2);
  extent("candidate-shares", e, sizeof(float), 2);
  if (l[Budget::LiveResponses])
    extent("refresh-source-origins", e, sizeof(int), 1);
  extent("candidate-group-offsets", 2 * physical(g), sizeof(int), 1);
  extent("candidate-group-order", e, sizeof(int), 1);
  extent("destination-records", p + g, sizeof(int), 2);
  extent("native-claim-inputs", 3 * physical(claims), sizeof(int), 1);
  if (point)
    extent("admission-positions", (validate.composed_objects() ? kComposedPositionComponents :
        kPositionComponents) * physical(p), profile.bytes(), 2);
  else
    extent("new-fixture-rows", 12 * physical(b), profile.transactional() ? sizeof(double) : sizeof(float), 2);
  extent("candidate-status", 1, sizeof(int), 2);
  extent("inspection-motion", (point ? 0 : 3 * physical(p)) + 6 * physical(g),
         profile.bytes(), 1);
  extent("inspection-state", 2 * ((point ? 0 : physical(p)) + physical(g)), sizeof(int), 1);
  extent("inspection-focus", 11, profile.bytes(), 1);
  extent("inspection-flags", p + g, sizeof(int), 2);
  extent("inspection-counts", 4, sizeof(std::int64_t), 2);
  extent("activity-reset-zeros",
         (profile.wide() ? 2 : 1) * std::max(point ? 0 : 3 * physical(p), 6 * physical(g)),
         sizeof(int), 1);
  extent("selected-focus-host", f, sizeof(int),
         2);  // slots and sorted selection, no backend blob copy
  const auto transport = engine::PreparedRecordMap::transport_rows(particle_batch) +
                         engine::PreparedRecordMap::transport_rows(field_batch);
  extent("map-batch-buffers", 6 + 10 * transport, sizeof(std::int64_t), 2);
  if (particle_batch + field_batch)
    extent("map-batch-key-validation", particle_batch + field_batch, sizeof(int), 1);
  extent("map-single-command-buffers", 10, sizeof(std::int64_t),
         2);  // two maps, backend only
  if (l[Budget::GeometryWork]) {
    extent("geometry-occupied-rows", p, sizeof(int), 2);
    extent("geometry-temporary-pairs", 4 * physical(c), sizeof(int), 1);
    extent("geometry-pairs", 2 * physical(c), sizeof(int), 2);
    extent("geometry-pair-flags", c, sizeof(int), 2);
    extent("geometry-source-order", c, sizeof(int), 1);
    extent("geometry-source-group-end", c, sizeof(int), 1);
    extent("geometry-source-map", c, sizeof(int), 2);
    extent("geometry-permutation", c, sizeof(int), 1);
    extent("geometry-offsets", 4 * physical(p), sizeof(int), 2);
    extent("geometry-cursors", 2 * physical(p), sizeof(int), 1);
    extent("geometry-orders", 2 * physical(c), sizeof(int), 2);
    extent("geometry-counters", 16, sizeof(std::int64_t), 2);
    extent("geometry-focus", 4, profile.bytes(), 2);
  }
  if (profile.transactional())
    extent("live-source-ratios-and-cohort-flags", 2 * physical(e) + physical(g),
           sizeof(std::uint64_t), 4);
  if (!point) CentroidCascade::append_layout(l, result);
  LiveHierarchy::append_layout(validate, result);
  TickExecution::append_layout(validate, result, cuda);
  Placement::append_layout(validate, result);
  return result;
}
std::size_t PreparedStorage::workspace_bytes(const BudgetDemand &l,
    NumericalProfile profile, PreparedHierarchyMode mode, PreparedMotion motion,
    bool owned_positions, bool cuda, RetainedResponse response) {
  std::size_t result = 0;
  for (const auto &entry : workspace_layout(l, profile, mode, motion,owned_positions,cuda,response))
    add(result, entry.bytes);
  return result;
}
std::size_t PreparedStorage::command_workspace_bytes(std::size_t count) {
  return multiply(count, sizeof(UpdateCommand) + sizeof(engine::RecordHandle));
}
std::size_t PreparedStorage::binding_reserve_bytes(bool cuda,
                                                   bool geometry,
                                                   bool cascade,
                                                   bool weighted,
                                                   bool wide,
                                                   bool live,
                                                   bool ticks,
                                                   bool placement, bool owned_positions) {
  // Seven Harness signatures: 8+12+11+12+3+12+5 = 63 parameters.
  // Six Activity signatures: 14+10+7+13+1+0 = 45. Two maps, each with
  // mutate/find/batch signatures: 12. Inspection: 2. Total 122, 20 contexts.
  // Candidate: 14; commit: 15. The two additional families bring the total to
  // 151 parameters/22 contexts. Flat rank <=2, no gradients: each argument is
  // at most 24 ABI bytes, plus native scalar-cache and source-array metadata
  // slots for every argument.
  // Geometry adds collect/source-order/discover/finalize: 10+4+9+10 arguments.
  // Cascade: 9+13 parameters, plus one descriptor argument per kernel when
  // weighted.
  // Trial adds six arguments, including final-speed output in integration.
  // Installed hierarchy: three 30-parameter contexts plus two integration
  // arguments. Refresh adds two 23-argument contexts and two update scalars.
  // Response observation adds one 32-argument context (output and row count).
  // Candidate reduction adds one six-argument context.
  // Numerical arrays are inventoried separately above.
  // Grouped D7 adds one flag per solve, three target-copy arguments and one
  // balance-range argument: six parameters and no additional kernel context.
  const std::size_t parameters =
                        151 + (geometry ? 33 : 0) + (cascade ? 22 : 0) +
                        (cascade && weighted ? 2 : 0) + (wide ? 6 : 0) +
                        (live ? 92 + 2 + 46 + 32 + 6 : 0) + (live && ticks ? 31 : 0) +
                        (ticks ? (live ? 531 : 417) : 0) + (placement ? 101 : 0) +
                        (placement && live ? 51 + (ticks ? 13 : 0) : 0) +
                        (owned_positions ? 12 : 0),
                    contexts = 22 + (geometry ? 4 : 0) + (cascade ? 2 : 0) +
                               (live ? 7 : 0) + (live && ticks ? 3 : 0) +
                               (ticks ? (live ? 34 : 31) : 0) +
                               (placement ? 9 : 0) +
                               (placement && live ? 6 + (ticks ? 1 : 0) : 0) +
                               (owned_positions ? 1 : 0),
                    abi_per_arg = 24;
  using Scalar = taichi::lang::LaunchContextBuilder::Prepared::Scalar;
  using Array = taichi::lang::LaunchContextBuilder::ArrayBinding;
  return parameters * (abi_per_arg + sizeof(Scalar) + sizeof(Array)) +
         (cuda ? parameters * abi_per_arg +
                     contexts * (1 + sizeof(std::uint64_t) + sizeof(void *))
               : 0);
}
std::size_t PreparedStorage::required_scratch(const BudgetDemand &l, bool cuda,
    NumericalProfile profile, PreparedHierarchyMode mode, PreparedMotion motion,
    bool owned_positions, RetainedResponse response) {
  std::size_t result = 0;
  for (const auto &entry : workspace_layout(l, profile, mode, motion,owned_positions,cuda,response)) {
    if (entry.count > (std::size_t{1} << 30))
      throw std::invalid_argument(
          "prepared typed workspace exceeds supported axis");
    add(result, entry.bytes);
  }
  add(result, binding_reserve_bytes(
                  cuda, l[Budget::GeometryWork] != 0,
                  l[Budget::CascadeNodes] != 0, l[Budget::CascadeCoverage] != 0,
                  profile.transactional(), l[Budget::LiveResponses] != 0,
                  l[Budget::TickWork] != 0, l[Budget::PlacementWork] != 0,
                  owned_positions));
  return result;
}
PreparedSourceStorage::PreparedSourceStorage(const PreparedCapacity &c, bool source_only)
    : capacity(c) {
  const auto &l = capacity.limits();
  const auto profile = capacity.profile();
  const bool point = capacity.direct_targets();
  const auto p = physical(l[Budget::Particles]), g = physical(l[Budget::Fields]),
             e = physical(l[Budget::Participation]), k = physical(l[Budget::Contacts]),
             f = physical(l[Budget::Focus]), b = physical(c.initial_command_capacity());
  resize_host(particle_headers,p,"particle-headers");
  resize_host(prospective_particles,p,"prospective-particle-headers");
  resize_host(source_masses,p,"particle-source-masses");
  resize_host(prospective_source_masses,p,"prospective-particle-source-masses");
  resize_host(field_headers,g,"field-headers");
  resize_host(prospective_fields,g,"prospective-field-headers");
  resize_host(edges,e,"participation-headers");
  resize_host(prospective_edges,e,"prospective-participation-headers");
  resize_host(source_counts,e,"participation-source-counts");
  resize_host(prospective_source_counts,e,"prospective-participation-source-counts");
  contacts.resize(k);
  prospective_contacts.resize(k);
  focal.resize(f);
  candidate_focus.resize(f);
  resize_host(commands,b,"commands");
  resize_host(resolved,b,"resolved-commands");
  prospective_csr.resize((point ? 2 : 6) * p + 2 * g + 2 * e + (point ? 0 : 2 * k));
  counts.resize(std::max(p, g));
  cursors.resize(std::max(p, g));
  validation.resize(physical(2 * l[Budget::Particles] + l[Budget::Fields] +
                             l[Budget::Participation] + l[Budget::Contacts]));
  destinations.resize(physical(l[Budget::Particles] + l[Budget::Fields]));
  resize_host(candidate_edges,2 * e,"candidate-participation-indexes");
  resize_host(candidate_shares,e,"candidate-participation-shares");
  if (l[Budget::LiveResponses])
    resize_host(refresh_origins,e,"participation-refresh-origins");
  if (!source_only) {
    new_row_values.configure(point ? profile.wide() : profile.transactional());
    new_row_values.resize(point ? (capacity.composed_objects() ? kComposedPositionComponents :
        kPositionComponents) * p : 12 * b);
  }
  if (profile.transactional()) {
    if (!source_only) live_ratios.resize(2 * e + g);
    candidate_ratios.resize(2 * e + g);
  }
}

PreparedStorage::PreparedStorage(engine::Runtime &r, const PreparedCapacity &c)
    : PreparedSourceStorage(checked_storage(r, c)),
      particles(r,
                int(c.limits()[Budget::Potential]),
                int(c.limits()[Budget::Particles]),
                int(c.record_batch_capacity(Budget::Particles))),
      fields(r,
             int(physical(c.field_potential())),
             int(c.limits()[Budget::Fields]),
             int(c.record_batch_capacity(Budget::Fields))) {
  const auto &l = capacity.limits();
  const auto profile = capacity.profile();
  const bool point = capacity.direct_targets();
  const auto p = physical(l[Budget::Particles]),
             g = physical(l[Budget::Fields]),
             e = physical(l[Budget::Participation]),
             k = physical(l[Budget::Contacts]), f = physical(l[Budget::Focus]),
             b = physical(c.initial_command_capacity());
  const auto claims = physical(std::max(c.record_batch_capacity(Budget::Particles),
                                       c.record_batch_capacity(Budget::Fields)));
  const auto required = required_scratch(l, r.on_cuda(), profile, capacity.hierarchy_mode(),
      capacity.motion(),capacity.owned_positions(),capacity.retained_response());
  if (required > l[Budget::ScratchBytes])
    throw CapacityError({Budget::ScratchBytes, required,
                         l[Budget::ScratchBytes]});
  manifest = workspace_layout(l, profile, capacity.hierarchy_mode(), capacity.motion(),
      capacity.owned_positions(),r.on_cuda(),capacity.retained_response());
  required_scratch_bytes_ = required;
  for (const auto &entry : manifest) add(typed_workspace_bytes_, entry.bytes);
  results.resize(claims);
  retired.resize(claims);
  inspection_flags.resize(physical(l[Budget::Particles] + l[Budget::Fields]));
  claim_addresses.resize(claims);
  claim_kinds.resize(claims);
  command_indexes.resize(claims);
  inspection_state.resize(2 * ((point ? 0 : p) + g));
  inspection_motion_values.configure(profile.wide());
  inspection_motion_values.resize((point ? 0 : 3 * p) + 6 * g);
  using namespace taichi::lang;
  const auto array = [&](DataType type, int rows, int n) {
    return std::make_unique<Ndarray>(
        &r.program(), type,
        rows == 1 ? std::vector<int>{n} : std::vector<int>{rows, n});
  };
  validation_array = array(PrimitiveType::i32, 1, int(validation.size()));
  derived_array =
      array(profile.wide() ? PrimitiveType::f64 : PrimitiveType::f32, 1,
            int(14 * g + 12));
  destinations_array = array(PrimitiveType::i32, 1, int(destinations.size()));
  candidate_edges_array = array(PrimitiveType::i32, 2, int(e));
  candidate_shares_array = array(PrimitiveType::f32, 1, int(e));
  // Starts have two axes even when the retained opening has one particle.
  new_rows_array = std::make_unique<Ndarray>(
      &r.program(), new_row_values.wide() ? PrimitiveType::f64 : PrimitiveType::f32,
      point ? std::vector<int>{int(p), capacity.composed_objects() ? kComposedPositionComponents :
        kPositionComponents} : std::vector<int>{12, int(b)});
  candidate_status_array = array(PrimitiveType::i32, 1, 1);
  candidate_offsets_array = array(PrimitiveType::i32, 2, int(g));
  candidate_order_array = array(PrimitiveType::i32, 1, int(e));
  candidate_focus_array = array(PrimitiveType::i32, 1, int(f));
  if (l[Budget::GeometryWork]) {
    geometry_rows = array(PrimitiveType::i32, 1, int(p));
    geometry_temporary = array(PrimitiveType::i32, 4, int(k));
    geometry_pairs = array(PrimitiveType::i32, 2, int(k));
    geometry_flags = array(PrimitiveType::i32, 1, int(k));
    geometry_source_order = array(PrimitiveType::i32, 1, int(k));
    geometry_group_end = array(PrimitiveType::i32, 1, int(k));
    geometry_source_map = array(PrimitiveType::i32, 1, int(k));
    geometry_permutation = array(PrimitiveType::i32, 1, int(k));
    geometry_offsets = array(PrimitiveType::i32, 4, int(p));
    geometry_cursors = array(PrimitiveType::i32, 2, int(p));
    geometry_orders = array(PrimitiveType::i32, 2, int(k));
    geometry_counters = array(PrimitiveType::i64, 1, 16);
    geometry_focus =
        array(profile.wide() ? PrimitiveType::f64 : PrimitiveType::f32, 1, 4);
    for (auto *a :
         {geometry_rows.get(), geometry_temporary.get(), geometry_pairs.get(),
          geometry_flags.get(), geometry_source_order.get(),
          geometry_group_end.get(), geometry_source_map.get(),
          geometry_permutation.get(), geometry_offsets.get(),
          geometry_cursors.get(), geometry_orders.get(),
          geometry_counters.get(), geometry_focus.get()})
      r.program().fill_ndarray_fast_u32(a, 0);
    geometry_inspection.occupied_rows.resize(p);
    geometry_inspection.pairs.resize(2 * k);
    geometry_inspection.pair_flags.resize(k);
    geometry_inspection.source_to_pair.resize(k);
    geometry_inspection.offsets.resize(4 * p);
    geometry_inspection.orders.resize(2 * k);
  }
  for (auto *a :
       {validation_array.get(), derived_array.get(), destinations_array.get(),
        candidate_edges_array.get(), candidate_shares_array.get(),
        new_rows_array.get(), candidate_status_array.get(),
        candidate_offsets_array.get(), candidate_order_array.get(),
        candidate_focus_array.get()})
    r.program().fill_ndarray_fast_u32(a, 0);
  if (profile.transactional()) {
    live_ratios_array = array(PrimitiveType::u64, 1, int(2 * e + g));
    candidate_ratios_array = array(PrimitiveType::u64, 1, int(2 * e + g));
    r.program().fill_ndarray_fast_u32(live_ratios_array.get(), 0);
    r.program().fill_ndarray_fast_u32(candidate_ratios_array.get(), 0);
  }
  inspection_flags_array =
      std::make_unique<Ndarray>(&r.program(), PrimitiveType::i32,
                                std::vector<int>{int(inspection_flags.size())});
  inspection_counts_array = std::make_unique<Ndarray>(
      &r.program(), PrimitiveType::i64, std::vector<int>{4});
  engine::upload(*inspection_flags_array, inspection_flags.data(),
                 inspection_flags.size() * sizeof(int));
  engine::upload(*inspection_counts_array, inspection_counts.data(),
                 sizeof(inspection_counts));
}
void PreparedStorage::charge_native_scratch(const char *name, std::size_t bytes) {
  auto required = required_scratch_bytes_;
  add(required, bytes);
  const auto scratch = capacity.limits()[Budget::ScratchBytes];
  if (required > scratch)
    throw CapacityError({Budget::ScratchBytes, required, scratch});
  manifest.push_back({name, bytes, 1, 1, bytes});
  required_scratch_bytes_ = required;
}

BudgetFailure PreparedStorage::check_workspace_overlap(std::size_t bytes, const char *name) const {
  auto required = required_scratch_bytes_;
  add(required, bytes);
  const auto scratch = capacity.limits()[Budget::ScratchBytes];
  if (required > scratch)
    return {Budget::ScratchBytes, required, scratch, name};
  auto typed = typed_workspace_bytes_;
  add(typed, bytes);
  const auto address_limit = address_space_limit();
  if (typed > address_limit)
    return {Budget::ScratchBytes, typed, address_limit, name};
  return {};
}

void PreparedStorage::grow_workspace_extent(const char *name, std::size_t count) {
  const auto extent = std::find_if(manifest.begin(), manifest.end(),
      [name](const auto &row) { return std::string_view(row.name) == name; });
  if (extent == manifest.end() || count < extent->count)
    throw std::logic_error("missing or shrinking workspace extent");
  const auto increase = (count - extent->count) * extent->element_bytes * extent->copies;
  extent->count = count;
  extent->bytes += increase;
  typed_workspace_bytes_ += increase;
  required_scratch_bytes_ += increase;
}

void PreparedStorage::check_growth_scratch(std::size_t next_bytes, std::uint64_t scratch) const {
  auto required = required_scratch_bytes_;
  add(required, next_bytes);
  if (required > scratch)
    throw CapacityError({Budget::ScratchBytes, required, scratch, "retained-growth-overlap"});
}

void PreparedStorage::check_growth_overlap(const PreparedCapacity &next, bool cuda) const {
  check_growth_scratch(required_scratch(next.limits(), cuda, next.profile(), next.hierarchy_mode(),
                                          next.motion(), next.owned_positions(),next.retained_response()),
                       next.limits()[Budget::ScratchBytes]);
  auto typed = typed_workspace_bytes_;
  add(typed, workspace_bytes(next.limits(), next.profile(), next.hierarchy_mode(),
                             next.motion(), next.owned_positions(),cuda,next.retained_response()));
  const auto address_limit = address_space_limit();
  if (typed > address_limit)
    throw CapacityError({Budget::ScratchBytes, typed, address_limit, "retained-growth-address-space"});
}

void PreparedStorage::check_growth_overlap(const PreparedStorage &next, std::size_t extra_bytes) const {
  // Construction adds measured workspaces to the estimate used at preflight.
  auto bytes = next.required_scratch_bytes_;
  add(bytes, extra_bytes);
  check_growth_scratch(bytes, next.capacity.limits()[Budget::ScratchBytes]);
}

void PreparedSourceStorage::copy_retained_ledger_from(const PreparedSourceStorage &old) {
  copy_retained_rows(old.particle_headers, particle_headers);
  copy_retained_rows(old.field_headers, field_headers);
  copy_retained_rows(old.source_masses, source_masses);
  std::copy_n(old.edges.begin(), old.live.edges, edges.begin());
  std::copy_n(old.source_counts.begin(), old.live.edges, source_counts.begin());
  std::copy_n(old.focal.begin(), old.live.focus, focal.begin());
  live = old.live;
  populated = old.populated;
  generation = old.generation;
  completed_ticks = old.completed_ticks;
}

void PreparedStorage::copy_retained_source_from(const PreparedStorage &old) {
  old.particles.copy_live_claims_to(particles);
  old.fields.copy_live_claims_to(fields);
  copy_retained_ledger_from(old);
  // The exact-ratio payload is two E-wide columns and one F-wide column.
  const auto old_e = old.edges.size(), e = edges.size();
  std::copy_n(old.live_ratios.begin(), old.live.edges, live_ratios.begin());
  std::copy_n(old.live_ratios.begin() + old_e, old.live.edges, live_ratios.begin() + e);
  std::copy_n(old.live_ratios.begin() + 2 * old_e, old.field_headers.size(),
              live_ratios.begin() + 2 * e);
  engine::upload(*live_ratios_array, live_ratios.data(), live_ratios.size() * sizeof(std::uint64_t));
}

bool PreparedStorage::prepare_commands(std::size_t count, BudgetFailure &failure) {
  if (count <= commands.size()) return true;
  // The old backing still exists until both replacements are allocated.
  const auto bytes = command_workspace_bytes(count);
  auto required = required_scratch_bytes_;
  add(required, bytes);
  if (required > capacity.limits()[Budget::ScratchBytes]) {
    failure = {Budget::ScratchBytes, required, capacity.limits()[Budget::ScratchBytes]};
    return false;
  }
  const auto address_limit = address_space_limit();
  auto workspace = typed_workspace_bytes_;
  add(workspace, bytes);
  if (workspace > address_limit) {
    failure = {Budget::ScratchBytes, workspace, address_limit};
    return false;
  }
  std::vector<UpdateCommand> next_commands;
  std::vector<engine::RecordHandle> next_resolved;
  auto allocation = "prepared-update-commands";
  auto requested = count * sizeof(UpdateCommand);
  try {
    next_commands.resize(count);
    allocation = "prepared-update-resolved-handles";
    requested = count * sizeof(engine::RecordHandle);
    next_resolved.resize(count);
  } catch (const std::bad_alloc &) {
    failure = {Budget::HostAllocationBytes, requested, 0, allocation, false};
    return false;
  }
  commands.swap(next_commands);
  resolved.swap(next_resolved);
  for (auto &extent : manifest) {
    const std::string_view name = extent.name;
    if (name != "batch-commands" && name != "resolved-references") continue;
    const auto increase = (count - extent.count) * extent.element_bytes;
    extent.count = count;
    extent.bytes += increase;
    typed_workspace_bytes_ += increase;
    required_scratch_bytes_ += increase;
  }
  return true;
}
BudgetFailure PreparedSourceStorage::check(const PreparedCounts &n,
                                     std::size_t batch, bool bootstrap) const {
  BudgetDemand demand;
  demand[Budget::Particles] = n.particles;
  demand[Budget::Fields] = n.fields;
  demand[Budget::Participation] = n.edges;
  demand[Budget::Contacts] = n.contacts;
  demand[Budget::Focus] = n.focus;
  demand[Budget::References] = n.references();
  demand[bootstrap ? Budget::BootstrapCommands : Budget::Batch] = batch;
  return capacity.check(demand);
}
bool PreparedSourceStorage::prepare_ratios(bool prospective, std::size_t count,
                                     std::uint64_t &visits) {
  const auto &rows = prospective ? prospective_edges : edges;
  const auto &counts = prospective ? prospective_source_counts : source_counts;
  const auto &masses = prospective ? prospective_source_masses : source_masses;
  auto &ratios = prospective ? candidate_ratios : live_ratios;
  if (!capacity.profile().transactional()) return true;
  const auto stride =
      std::max<std::uint64_t>(capacity.limits()[Budget::Participation], 1);
  std::fill(ratios.begin(), ratios.end(), 0);
  // Reuse candidate edge scratch before CSR packing; sorting validates only
  // integer coverage and never changes numerical source order.
  for (std::size_t row = 0; row < count; ++row) candidate_edges[row] = int(row);
  std::sort(candidate_edges.begin(), candidate_edges.begin() + count,
            [&](int a, int b) {
              ++visits;
              const auto &x = rows[a], &y = rows[b];
              if (x.second.record != y.second.record)
                return x.second.record < y.second.record;
              if (x.first.record != y.first.record)
                return x.first.record < y.first.record;
              return a < b;
            });
  int previous_body = -1, previous_field = -1;
  std::uint64_t sum = 0;
  for (std::size_t j = 0; j < count; ++j) {
    ++visits;
    const auto row = std::size_t(candidate_edges[j]);
    const auto &edge = rows[row];
    if (edge.first.record < 0 ||
        std::size_t(edge.first.record) >= masses.size())
      return false;
    const auto d = masses[edge.first.record], c = counts[row];
    if (!c || !d || c > d || edge.share != float(double(c) / double(d)))
      return false;
    if (edge.second.record == previous_field &&
        edge.first.record != previous_body)
      ratios[2 * stride + edge.second.record] = 1;
    if (edge.first.record != previous_body ||
        edge.second.record != previous_field)
      sum = 0;
    if (c > d - sum) return false;
    sum += c;
    previous_body = edge.first.record;
    previous_field = edge.second.record;
    ratios[row] = c;
    ratios[stride + row] = d;
  }
  return true;
}
}  // namespace field::detail
