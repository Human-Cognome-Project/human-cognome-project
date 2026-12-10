#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "engine/transfer.h"
#include "field/cascade_source.h"
#include "field/field.h"
#include "field/prepared_storage.h"
#include "field/tick_execution.h"

namespace field::testing {
struct TickExecutionAccess {
  template <std::size_t N>
  static UpdateResult admit(Harness &h, const std::vector<UpdateCommand> &commands,
                            const std::array<PlacementIntrinsic, N> &bodies,
                            const std::array<FrameAnchor, N> &starts,
                            const LiveRefreshSpec &hierarchy, bool opening) {
    return h.stage_current_admission(h.prepared_storage().generation, commands.data(),
        commands.size(), bodies.data(), bodies.size(), hierarchy, UINT64_MAX, 1,
        UINT64_MAX, true, opening, nullptr, 0, nullptr, 0, nullptr, 0, starts.data());
  }

  static std::vector<int> evaluated(Harness &h, const TickPositionCounts &positions) {
    const auto count = positions.validated_xyz_bytes / (3 * sizeof(float));
    const auto stride = h.particle_capacity();
    if (count > std::size_t(stride)) throw std::runtime_error("too many target evaluations");
    std::vector<std::int32_t> rows(2 * stride);
    engine::readback(*h.tick_execution_->position_work_, rows.data(), rows.size() * sizeof(rows[0]));
    return {rows.begin() + stride, rows.begin() + stride + count};
  }
};
}  // namespace field::testing

namespace {
using namespace field;
using engine::numeric::Real;

void check(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}

PreparedCapacity capacity() {
  BudgetDemand limits;
  limits[Budget::Potential] = 8;
  limits[Budget::Particles] = 5;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = 2;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = 5;
  limits[Budget::CascadeCoverage] = 5;
  limits[Budget::LiveResponses] = 6;
  limits[Budget::References] = 64;
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::Batch] = 3;
  limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] = 11;
  limits[Budget::PlacementWork] = limits[Budget::TickWork] = limits[Budget::CascadeWork] = 1 << 15;
  const auto profile = NumericalProfile::retained();
  constexpr auto hierarchy = PreparedHierarchyMode::IndependentFields;
  constexpr auto motion = PreparedMotion::DirectTarget;
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, false, profile, hierarchy, motion, true) + 32 * 1024 * 1024;
  return PreparedCapacity(limits, profile, hierarchy, motion, true);
}

struct Trace {
  std::array<FrameAnchor, 4> positions;
  std::array<FrameAnchor, 2> centres;
  std::array<std::int64_t, 2> publications;
  std::array<bool, 4> evaluated;
  bool operator==(const Trace &other) const {
    return positions == other.positions && centres == other.centres &&
           publications == other.publications && evaluated == other.evaluated;
  }
};

std::vector<Trace> control(engine::Runtime &runtime, double enclosure, bool split) {
  constexpr int left_member = 0, right_member = 1, organizer = 2, anchor = 3;
  constexpr int member_field = 0, enclosing_field = 1;
  Harness h(runtime, capacity());
  std::vector<UpdateCommand> commands(6);
  std::array<PlacementIntrinsic, 4> bodies;
  const std::array<FrameAnchor, 4> starts{{{-2, 0, 0}, {2, 0, 0},
                                           {0, 0, 0}, {2 * enclosure, 0, 0}}};
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    commands[i].operation = UpdateOp::DefineParticle;
    commands[i].address = int(i);
    commands[i].exact_mass = 2;
    bodies[i] = {i, i, 2, 0, {}};
  }
  for (int i = 0; i < 2; ++i) {
    commands[4 + i].operation = UpdateOp::DefineField;
    commands[4 + i].address = i;
  }
  std::vector<LiveRefreshContribution> shares;
  const auto give_share = [&](int particle, int field, int ordinal, std::uint64_t count) {
    const auto source_command = int(commands.size());
    auto &command = commands.emplace_back();
    command.operation = UpdateOp::InsertParticipation;
    command.first = UpdateRef::pending(particle);
    command.second = UpdateRef::pending(4 + field);
    command.position = shares.size();
    command.ordinal = ordinal;
    command.exact_count = count;
    command.share = float(count) / 2;
    shares.push_back({command.first, {}, source_command});
  };
  give_share(left_member, member_field, 0, split ? 1 : 2);
  if (split) give_share(left_member, member_field, 1, 1);
  give_share(right_member, member_field, 0, 2);
  const auto member_shares = shares.size();
  give_share(organizer, enclosing_field, 0, 2);
  give_share(anchor, enclosing_field, 0, 2);

  std::array<LiveRefreshNode, 2> nodes;
  for (int i = 0; i < 2; ++i) {
    auto &node = nodes[i];
    node.field_command = 4 + i;
    node.comparison = i + 1;
    node.level = i;
    node.retained_fraction_bits = 23;
    node.calculation = node.storage = Real::F32;
  }
  nodes[member_field].cohort_count = member_shares;
  nodes[enclosing_field].cohort_begin = member_shares;
  nodes[enclosing_field].cohort_count = shares.size() - member_shares;
  LiveRefreshOrganizer binding{member_field, UpdateRef::pending(organizer), 2};
  const LiveRefreshSpec hierarchy{nodes.data(), nodes.size(), nullptr, 0, shares.data(), shares.size(),
                                  false, &binding, 1};
  if (split) {
    binding.particle = UpdateRef::pending(left_member);
    const auto rejected = testing::TickExecutionAccess::admit(h, commands, bodies, starts, hierarchy, true);
    check(rejected.status == UpdateStatus::InvalidInput && !h.present_particles() &&
              !h.live_hierarchy_installed(), "a preferred-point recipient also supplied a source share");
  }
  binding.particle = UpdateRef::pending(organizer);
  const auto opened = testing::TickExecutionAccess::admit(h, commands, bodies, starts, hierarchy, true);
  if (opened.status != UpdateStatus::Ok)
    throw std::runtime_error("centroid control bootstrap failed, status " +
        std::to_string(int(opened.status)) + ", budget " + budget_name(opened.failure.budget));
  check(opened.responses == shares.size() + 1, "preferred point must supply exactly one response");
  const auto &storage = h.prepared_storage();
  check(storage.live.edges == shares.size(), "target binding added a participation row");
  for (std::size_t i = 0; i < shares.size(); ++i)
    check(storage.source_counts[i] == *commands[shares[i].source_command].exact_count,
          "native ledger changed exact counts");
  std::array<int, 4> records{};
  for (const auto &handle : storage.particle_headers)
    if (handle.record >= 0) records.at(handle.address) = handle.record;

  const auto read = [&] {
    Trace trace{};
    h.inspect_prepared();
    for (std::size_t i = 0; i < records.size(); ++i)
      for (int axis = 0; axis < 3; ++axis)
        trace.positions[i][axis] = h.supplied_position(axis, records[i]);
    const auto &packets = h.inspect_live_hierarchy();
    for (std::size_t i = 0; i < packets.node_count; ++i) {
      const auto slot = packets.order[i];
      const auto &node = packets.nodes[slot];
      const auto pitch = packets.nodes.size();
      const auto selected = 4 * packets.selectors[slot];
      for (int axis = 0; axis < 3; ++axis)
        trace.centres[node.level][axis] = packets.slots32[(selected + axis) * pitch + slot];
      check(packets.slots32[(selected + 3) * pitch + slot] == 4,
            "preferred-point recipient changed represented mass");
      trace.publications[node.level] = packets.visits[pitch + slot];
    }
    return trace;
  };

  const auto &inputs = h.inspect_live_responses(UINT64_MAX);
  check(inputs.status == CascadeStatus::Ok, "could not observe exact organizer inputs");
  std::size_t preferred_inputs = 0, enclosing_inputs = 0;
  for (std::size_t i = 0; i < inputs.responses; ++i) {
    if (inputs.identities[i] != records[organizer]) continue;
    const auto kind = LiveResponseKind(inputs.identities[3 * inputs.capacity + i]);
    check(inputs.fractions[i] == 2 && inputs.fractions[inputs.capacity + i] == 2 &&
        inputs.values[8 * inputs.capacity + i] == 1, "organizer input has the wrong weight or eligibility");
    if (kind == LiveResponseKind::PreferredPoint) ++preferred_inputs;
    if (kind == LiveResponseKind::Local) ++enclosing_inputs;
  }
  check(preferred_inputs == 1 && enclosing_inputs == 1, "organizer must read the two declared packets");

  std::vector<Trace> trace{read()};
  constexpr double preferred = 0;
  check(trace.front().positions == starts && trace.front().centres[member_field][0] == preferred &&
        trace.front().centres[enclosing_field][0] == enclosure, "unexpected initial centres or positions");
  for (std::uint64_t tick = 1; tick <= 3; ++tick) {
    const auto last = trace.back();
    const auto result = h.tick_prepared(opened.generation, {});
    check(result.status == TickStatus::Ok && result.completed_ticks == tick && result.positions &&
              !result.positions->invalid, "centroid control tick failed");
    trace.push_back(read());
    auto &next = trace.back();
    for (const auto record : testing::TickExecutionAccess::evaluated(h, *result.positions))
      for (std::size_t i = 0; i < records.size(); ++i)
        if (records[i] == record) next.evaluated[i] = true;
    const bool reads_members = tick <= 2;
    check(next.evaluated == std::array<bool, 4>{reads_members, reads_members, true, true},
          "a field publication woke the wrong recipients");
    const auto outer = last.centres[enclosing_field][0];
    const auto accepted = (preferred + outer) / 2;
    check(next.positions[organizer] == FrameAnchor{accepted, 0, 0}, "incorrect accepted organizer target");
    for (int i : {left_member, right_member})
      check(next.positions[i] == FrameAnchor{preferred, 0, 0}, "member missed its field target");
    check(next.centres[member_field] == FrameAnchor{preferred, 0, 0} &&
              next.publications[member_field] == last.publications[member_field],
          "member packet changed with organizer-only motion");
    const auto enclosing_next = (accepted + outer) / 2;
    check(next.centres[enclosing_field] == FrameAnchor{enclosing_next, 0, 0} &&
              next.publications[enclosing_field] == last.publications[enclosing_field] + 1,
          "enclosing field missed the accepted organizer position");
    std::cout << "initial_enclosing=" << enclosure << " split=" << split
              << " tick=" << tick << " organizer=(" << accepted << ",0,0) preferred=" << preferred
              << " members_absolute=(" << preferred << ',' << preferred << ')'
              << " members_relative_to_organizer=(" << preferred - accepted << ',' << preferred - accepted << ')'
              << " organizer_read=(" << preferred << ',' << outer << ") members_read="
              << (reads_members ? "preferred" : "none") << " anchor_read=" << outer << " enclosing_published="
              << enclosing_next << " tick_ms=" << h.demand().tick_ms << '\n';
  }
  if (enclosure > 0 && !split) {
    // Replace one member at the boundary, retaining the other three claims.
    const auto original = storage.particle_headers;
    std::vector<UpdateCommand> edit(3);
    edit[0].operation = UpdateOp::DefineParticle;
    edit[0].address = 4;
    edit[0].exact_mass = 2;
    edit[1].operation = UpdateOp::RetireParticle;
    edit[1].first = UpdateRef::existing(original[records[left_member]]);
    edit[2] = commands[shares[0].source_command];
    edit[2].operation = UpdateOp::ReplaceParticipation;
    edit[2].row = 0;
    edit[2].generation = opened.generation;
    edit[2].second = UpdateRef::existing(storage.edges[0].second);
    for (auto &node : nodes) {
      node.field = storage.edges[node.cohort_begin].second;
      node.field_command = -1;
    }
    binding.particle = UpdateRef::existing(original[records[organizer]]);
    shares[0] = {UpdateRef::pending(0), {}, 2};
    for (std::size_t i = 1; i < shares.size(); ++i)
      shares[i] = {UpdateRef::existing(storage.edges[i].first),
                   {opened.generation, i, storage.edges[i].ordinal}, -1};
    const std::array<PlacementIntrinsic, 1> incoming{{{0, 0, 2, 0, {}}}};
    const std::array<FrameAnchor, 1> start{{{4, 0, 0}}};
    const auto updated = testing::TickExecutionAccess::admit(h, edit, incoming, start, hierarchy, false);
    if (updated.status != UpdateStatus::Ok)
      throw std::runtime_error("member replacement failed, status " + std::to_string(int(updated.status)));
    for (const auto &handle : storage.particle_headers)
      if (handle.address == 4) records[left_member] = handle.record;
    const auto refreshed = read();
    check(refreshed.positions[left_member] == start[0] &&
              refreshed.centres[member_field] == FrameAnchor{2, 0, 0} &&
              refreshed.centres[enclosing_field] == trace.back().centres[enclosing_field],
          "edit did not publish only the repaired member packet");
    for (const auto i : {right_member, organizer, anchor})
      check(detail::same_handle(storage.particle_headers[records[i]], original[records[i]]) &&
                refreshed.positions[i] == trace.back().positions[i], "edit changed a surviving claim or position");
    const auto result = h.tick_prepared(updated.generation, {});
    check(result.status == TickStatus::Ok && result.completed_ticks == 4, "tick after the perturbation failed");
    const auto moved = read();
    check(moved.positions[organizer] == FrameAnchor{2.6875, 0, 0} &&
              moved.centres[enclosing_field] == FrameAnchor{3.03125, 0, 0} &&
              moved.positions[left_member] == FrameAnchor{2, 0, 0} &&
              moved.positions[right_member] == FrameAnchor{2, 0, 0},
          "member perturbation did not reach the enclosing field through the organizer");
    std::cout << "edit_left=4 tick=4 organizer=(2.6875,0,0) preferred=2 members_absolute=(2,2)"
              << " members_relative_to_organizer=(-0.6875,-0.6875) organizer_read=(2,3.375)"
              << " members_read=preferred anchor_read=3.375 enclosing_published=3.03125\n";
  }
  return trace;
}
}  // namespace

int main(int argc, char **argv) {
  try {
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    settings.cuda = argc == 2 && std::string_view(argv[1]) == "--cuda";
    check(argc == 1 || settings.cuda, "expected --cuda or no arguments");
    engine::Runtime runtime(settings);
    check(runtime.on_cuda() == settings.cuda, "requested native backend is unavailable");
    const auto positive = control(runtime, 8, false);
    check(positive == control(runtime, 8, true), "splitting a share changed completed positions or packets");
    control(runtime, -8, false);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
