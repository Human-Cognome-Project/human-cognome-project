#include "field/prepared_capacity.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "field/activity.h"

namespace field {
namespace {
std::size_t product(std::size_t a, std::size_t b) {
  if (a && b > std::numeric_limits<std::size_t>::max() / a)
    throw std::overflow_error("prepared numerical byte product overflow");
  return a * b;
}
DenseShape shape(const char *name,
                 std::size_t rows,
                 std::uint64_t count,
                 std::size_t element_bytes = sizeof(float)) {
  const auto stride = std::max<std::size_t>(count, 1);
  return {name, rows, stride, element_bytes,
          product(product(rows, stride), element_bytes)};
}
}  // namespace
bool PreparedCapacity::supports_backend(taichi::Arch arch) const {
  return arch == taichi::Arch::x64 ||
      (arch == taichi::Arch::cuda && profile_.retained_float());
}

PreparedCapacity::PreparedCapacity(BudgetDemand limits,
                                   NumericalProfile profile,
                                   PreparedHierarchyMode hierarchy,
                                   PreparedMotion motion, bool owned_positions,
                                   RetainedResponse response)
    : limits_(limits), profile_(profile), hierarchy_(hierarchy), motion_(motion),
      owned_positions_(owned_positions), response_(response) {
  profile_.validate();
  if (owned_positions_ && !profile.retained_float())
    throw std::invalid_argument("owned position results require retained FP32");
  if (composed_objects() && !profile.retained_float())
    throw std::invalid_argument("composed coordinates require retained FP32");
  if (profile.retained_float() && (!independent_fields() || !direct_targets()))
    throw std::invalid_argument("retained FP32 requires independent direct targets");
  if (distance_targets() && !profile.retained_float())
    throw std::invalid_argument("centroid streams require retained FP32");
  if (scoped_rows() && (!profile_.wide() || !limits_[Budget::LiveResponses]))
    throw std::invalid_argument("scoped bootstrap requires a prepared f64 live hierarchy");
  if (independent_fields() && (!limits_[Budget::LiveResponses] || limits_[Budget::Contacts]))
    throw std::invalid_argument("independent fields require a live hierarchy without contact rows");
  if (direct_targets() && (!independent_fields() || !limits_[Budget::TickWork]))
    throw std::invalid_argument("direct targets require a transactional independent-field tick");
  if (limits[Budget::BootstrapCommands] > (std::uint64_t{1} << 30))
    throw CapacityError({Budget::BootstrapCommands,limits[Budget::BootstrapCommands],std::uint64_t{1}<<30});
  if (limits[Budget::OpeningCommands] &&
      (!profile_.retained_float() ||
       limits[Budget::OpeningCommands] > limits[Budget::BootstrapCommands]))
    throw std::invalid_argument("invalid retained opening command capacity");
  if (limits[Budget::FieldPotential] &&
      (!profile_.retained_float() || limits[Budget::FieldPotential] < limits[Budget::Fields] ||
       limits[Budget::FieldPotential] > (std::uint64_t{1} << 30)))
    throw std::invalid_argument("invalid retained field address extent");
  if (limits[Budget::GeometryWork] > std::uint64_t(INT64_MAX))
    throw std::invalid_argument(
        "geometry work exceeds signed native counter range");
  if (limits[Budget::CascadeWork] > std::uint64_t(INT64_MAX))
    throw std::invalid_argument(
        "cascade work exceeds signed native counter range");
  for (auto kind :
       {Budget::CascadeNodes, Budget::CascadeLinks, Budget::CascadeReferences,
        Budget::CascadeLevels, Budget::CascadeCoverage, Budget::LiveResponses})
    if (limits[kind] > (std::uint64_t{1} << 30))
      throw std::invalid_argument("cascade dimension exceeds native axis");
  for (std::size_t i = 0; i < static_cast<std::size_t>(Budget::ScratchBytes);
       ++i) {
    if (limits.values[i] > (std::uint64_t{1} << 30))
      throw CapacityError({static_cast<Budget>(i),limits.values[i],std::uint64_t{1}<<30});
  }
  if (profile_.transactional()) {
    const auto fields=std::max<std::uint64_t>(limits[Budget::Fields],1);
    const auto rows=std::max<std::uint64_t>(limits[Budget::Participation],1);
    const auto maximum=(std::uint64_t(INT32_MAX)-fields)/2;
    if (rows>maximum) throw CapacityError({Budget::Participation,rows,maximum});
  }
  if (!limits[Budget::Potential] ||
      limits[Budget::Particles] > limits[Budget::Potential] ||
      limits[Budget::Focus] > limits[Budget::Fields])
    throw std::invalid_argument("inconsistent prepared logical limits");
  if (limits[Budget::LiveResponses] &&
      (!profile.transactional() || !limits[Budget::CascadeNodes] ||
       !limits[Budget::CascadeCoverage]))
    throw std::invalid_argument(
        "live hierarchy requires prepared weighted capacity");
  if (limits[Budget::TickWork] > std::uint64_t(INT64_MAX))
    throw std::invalid_argument(
        "tick work exceeds signed native counter range");
  if (limits[Budget::TickWork] &&
      (!profile.transactional() || (!independent_fields() && !limits[Budget::GeometryWork])))
    throw std::invalid_argument(
        "prepared contact ticks require geometry capacity");
  if (limits[Budget::PlacementWork] > std::uint64_t(INT64_MAX) ||
      limits[Budget::PlacementCells] > (std::uint64_t{1} << 20) ||
      bool(limits[Budget::PlacementWork]) !=
          bool(limits[Budget::PlacementCells]) ||
      (limits[Budget::PlacementWork] &&
       (!profile.transactional() || limits[Budget::Particles] + command_capacity() >
                               (std::uint64_t{1} << 30))))
    throw std::invalid_argument("unsupported placement reservation/profile");
  const auto base = numerical_bytes();
  if (limits[Budget::ScratchBytes] >
      std::numeric_limits<std::size_t>::max() - base)
    throw std::overflow_error(
        "prepared numerical plus scratch byte sum overflow");
}
std::uint64_t PreparedCapacity::command_capacity() const {
  return std::max(limits_[Budget::Batch], limits_[Budget::BootstrapCommands]);
}
std::uint64_t PreparedCapacity::initial_command_capacity() const {
  if (!profile_.retained_float()) return command_capacity();
  const auto opening = limits_[Budget::OpeningCommands];
  return opening ? opening : limits_[Budget::BootstrapCommands];
}
std::uint64_t PreparedCapacity::record_batch_capacity(Budget records) const {
  return profile_.retained_float() ? std::min(command_capacity(), limits_[records])
                                   : command_capacity();
}
std::uint64_t PreparedCapacity::field_potential() const {
  const auto potential = limits_[Budget::FieldPotential];
  return potential ? potential : limits_[Budget::Fields];
}
PreparedCapacity PreparedCapacity::with_retained_extent(std::uint64_t particles, std::uint64_t fields,
    std::uint64_t participation, std::uint64_t commands) const {
  if (!profile_.retained_float()) throw std::invalid_argument("resident extent requires retained FP32");
  auto limits = limits_;
  limits[Budget::FieldPotential] = field_potential();
  limits[Budget::Particles] = particles;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] =
      limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] = participation;
  if (commands) {
    limits[Budget::OpeningCommands] = commands;
    limits[Budget::BootstrapCommands] = std::max(limits[Budget::BootstrapCommands],commands);
  }
  return PreparedCapacity(limits,profile_,hierarchy_,motion_,owned_positions_,response_);
}
BudgetFailure PreparedCapacity::check(const BudgetDemand &demand) const {
  for (std::size_t i = 0; i < demand.values.size(); ++i)
    if (demand.values[i] > limits_.values[i])
      return {static_cast<Budget>(i), demand.values[i], limits_.values[i]};
  return {};
}
std::array<DenseShape, 22> PreparedCapacity::numerical_shapes() const {
  const auto p = limits_[Budget::Particles], g = limits_[Budget::Fields],
             e = limits_[Budget::Participation], c = limits_[Budget::Contacts];
  return {
      {shape("particles", composed_objects() ? kComposedPositionComponents :
          direct_targets() ? kPositionComponents : kParticleFieldCount, p, profile_.bytes()),
       shape("groups", kGroupFieldCount, g, profile_.bytes()),
       shape("edge-floats", kEdgeFloatFieldCount, e),
       shape("edge-integers", kEdgeIntFieldCount, e, sizeof(int)),
       shape("contacts", direct_targets() ? 0 : kContactIntFieldCount, c, sizeof(int)),
       shape("determiners", direct_targets() ? 0 : 1, p, profile_.bytes()),
       shape("particle-flags", direct_targets() ? 0 : detail::ParticleStateCount, p, sizeof(int)),
       shape("particle-delta", direct_targets() ? 0 : 3, p, profile_.bytes()),
       shape("group-flags", detail::GroupStateCount, g, sizeof(int)),
       shape("group-delta", 6, g, profile_.bytes()),
       shape("particle-offsets", 2, p, sizeof(int)),
       shape("group-offsets", 2, g, sizeof(int)),
       shape("contact-a-offsets", direct_targets() ? 0 : 2, p, sizeof(int)),
       shape("contact-b-offsets", direct_targets() ? 0 : 2, p, sizeof(int)),
       shape("particle-edge-order", 1, e, sizeof(int)),
       shape("group-edge-order", 1, e, sizeof(int)),
       shape("contact-a-order", direct_targets() ? 0 : 1, c, sizeof(int)),
       shape("contact-b-order", direct_targets() ? 0 : 1, c, sizeof(int)),
       shape("focus", 11, 1, profile_.bytes()),
       shape("selected-focus", 1, limits_[Budget::Focus], sizeof(int)),
       shape("counters", 1,
             profile_.wide() ? detail::TrialCounterCount : detail::CounterCount,
             sizeof(std::int64_t)),
       shape("universal-mass", direct_targets() ? 0 : 1, 1, profile_.bytes())}};
}
std::size_t PreparedCapacity::numerical_bytes() const {
  std::size_t total = 0;
  for (const auto &entry : numerical_shapes()) {
    if (entry.bytes > std::numeric_limits<std::size_t>::max() - total)
      throw std::overflow_error("prepared numerical byte sum overflow");
    total += entry.bytes;
  }
  return total;
}
const char *budget_name(Budget budget) {
  static const char *names[]{"potential",
                             "particles",
                             "fields",
                             "participation",
                             "contacts",
                             "references",
                             "focus",
                             "batch",
                             "scratch-bytes",
                             "geometry-work",
                             "cascade-nodes",
                             "cascade-links",
                             "cascade-references",
                             "cascade-levels",
                             "cascade-work",
                             "cascade-coverage",
                             "live-responses",
                             "tick-work",
                             "placement-work",
                             "placement-cells",
                             "bootstrap-commands",
                             "opening-commands",
                             "owner-metadata-bytes",
                             "owner-allocation-work",
                             "host-allocation-bytes",
                             "field-potential",
                             "none"};
  const auto i = static_cast<std::size_t>(budget);
  return names[i <= static_cast<std::size_t>(Budget::Count)
                   ? i
                   : static_cast<std::size_t>(Budget::Count)];
}
}  // namespace field
