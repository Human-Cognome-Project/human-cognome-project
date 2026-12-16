#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "engine/transfer.h"
#include "field/cascade_source.h"
#include "field/field.h"
#include "field/numeric_ir.h"
#include "field/prepared_storage.h"
#include "field/tick_execution.h"
#ifdef HCP_HAS_VIEWPORT
#include "snapshot.h"
#endif

namespace field::testing {
struct LiveHierarchyAccess {
  static auto peers(const detail::LiveHierarchy &tree) { return tree.peer_returns(); }
};
struct TickExecutionAccess {
  static std::unique_ptr<Harness> grow(const Harness &h, const PreparedCapacity &capacity) {
    return h.prepare_retained_growth(capacity);
  }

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

  static std::vector<float> peer_points(const Harness &h) {
    auto *const points=LiveHierarchyAccess::peers(*h.live_hierarchy_);
    if (!points) return {};
    std::vector<float> xyz(points->get_nelement());
    engine::readback(*points,xyz.data(),xyz.size()*sizeof(float));
    return xyz;
  }
};
}  // namespace field::testing

namespace {
using namespace field;
using engine::numeric::Real;

void check(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}

enum class Control { Independent, Carried, Contextual, Rounding, Sleeping, Nested, FrameAllocation };

PreparedCapacity capacity(int fields, bool framed, int particles = 5,
                          std::uint64_t installed_scratch = 0) {
  BudgetDemand limits;
  limits[Budget::Potential] = std::max(8, particles);
  limits[Budget::Particles] = particles;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = fields + 3;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] = fields + 4;
  limits[Budget::CascadeLinks] = framed ? 2 : 0;
  limits[Budget::References] = 96;
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::Batch] = 3;
  limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] = 2 * fields + 7;
  limits[Budget::PlacementWork] = limits[Budget::TickWork] = limits[Budget::CascadeWork] = 1 << 20;
  const auto profile = NumericalProfile::retained();
  constexpr auto hierarchy = PreparedHierarchyMode::IndependentFields;
  constexpr auto motion = PreparedMotion::DirectTarget;
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, false, profile, hierarchy, motion, true) + 32 * 1024 * 1024 + installed_scratch;
  return PreparedCapacity(limits, profile, hierarchy, motion, true);
}

struct Trace {
  std::array<FrameAnchor, 4> positions;
  std::array<FrameAnchor, 4> centres;
  std::array<std::int64_t, 4> publications;
  std::array<bool, 4> evaluated;
  bool operator==(const Trace &other) const {
    return positions == other.positions && centres == other.centres &&
           publications == other.publications && evaluated == other.evaluated;
  }
};

std::array<std::size_t, 2> link_payload(const detail::PreparedStorage &storage) {
  std::array<std::size_t, 2> bytes{};
  for (const auto &extent : storage.manifest) {
    const std::string_view name(extent.name);
    if (name == "live-children" || name == "refresh-children" || name == "live-member-frames") {
      bytes[0] += extent.bytes / 2;
      bytes[1] += extent.bytes / 2;
    } else if (name == "refresh-member-frames") {
      bytes[0] += extent.bytes;
    }
  }
  return bytes;
}

#ifdef HCP_HAS_VIEWPORT
void check_preferred_capture(Harness &h, int organizer) {
  assembly::ActiveReport mapping;
  const warm::Uuid id("cebaf071-3865-4684-aa02-512ae31c3447");
  mapping.handle = {id, id, id};
  mapping.owner = mapping.instance = id;
  mapping.direct_targets = true;
  mapping.prepared.capacity = h.particle_capacity();
  mapping.prepared.groups.resize(h.field_capacity());
  const auto &storage = h.prepared_storage();
  for (const auto &body : storage.particle_headers) {
    if (body.record < 0) continue;
    auto &particle = mapping.prepared.particles.emplace_back();
    particle.occurrence.slot = body.record;
    particle.exact_mass = storage.source_masses[body.record];
  }
  const auto completed = viewport::observe(h, viewport::bind(h, std::move(mapping)),
      std::nullopt, viewport::ResponseRequest{UINT64_MAX});
  const auto &trace = completed.response_trace;
  check(trace.at("status") == "ok" && trace.at("tick") == "1", "preferred point capture is unavailable");
  std::size_t preferred = 0;
  for (const auto &row : trace.at("rows")) {
    if (row.at("kind") != "preferred_point") continue;
    ++preferred;
    check(row.at("body").at("record") == organizer && row.at("child") == row.at("parent") &&
              row.at("numerator") == "2" && row.at("denominator") == "2" &&
              row.at("source_mass") == 4 && row.at("delta").at(0) == 0 &&
              row.at("production_eligible") == true && row.at("extraction_valid") == true,
          "capture changed the native preferred point or its exact receiving share");
  }
  check(preferred == 1, "capture must identify the organizer's preferred-point row once");
}
#endif

std::vector<Trace> control(engine::Runtime &runtime, Control mode, double enclosure, bool split = false) {
  constexpr int left_member = 0, right_member = 1, organizer = 2, anchor = 3;
  constexpr int member_field = 0, enclosing_field = 1;
  const bool framed = mode != Control::Independent;
  const bool contextual = mode == Control::Contextual || mode == Control::Rounding;
  const bool sleeping = mode == Control::Sleeping;
  const bool nested = mode == Control::Nested;
  const bool allocation = mode == Control::FrameAllocation;
  const int fields = contextual ? 4 : 2;
  Harness h(runtime, capacity(fields, framed && !allocation, allocation ? 2263 : 5));
  std::vector<UpdateCommand> commands(4 + fields);
  std::array<PlacementIntrinsic, 4> bodies;
  double component = sleeping ? 0 : 2;
  if (mode == Control::Rounding) component = std::nextafter(2.f, 3.f);
  const std::array<FrameAnchor, 4> starts{{{-component, 0, 0}, {component, 0, 0},
                                            {0, 0, 0}, {2 * enclosure, 0, 0}}};
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    commands[i].operation = UpdateOp::DefineParticle;
    commands[i].address = int(i);
    commands[i].exact_mass = 2;
    bodies[i] = {i, i, 2, 0, {}};
  }
  for (int i = 0; i < fields; ++i) {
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
  const auto anchor_row = shares.size();
  give_share(anchor, enclosing_field, 0, 2);
  const auto context_begin = shares.size();
  if (contextual) {
    give_share(left_member, 2, 0, 2);
    give_share(right_member, 3, 0, 2);
  }

  std::vector<LiveRefreshNode> nodes(fields);
  for (int i = 0; i < fields; ++i) {
    auto &node = nodes[i];
    node.field_command = 4 + i;
    node.comparison = i + 1;
    node.level = i == enclosing_field ? 1 : 0;
    node.retained_fraction_bits = 23;
    node.calculation = node.storage = Real::F32;
  }
  nodes[member_field].cohort_count = member_shares;
  nodes[enclosing_field].cohort_begin = member_shares;
  nodes[enclosing_field].cohort_count = context_begin - member_shares;
  for (int i = 2; i < fields; ++i) {
    nodes[i].cohort_begin = context_begin + i - 2;
    nodes[i].cohort_count = 1;
  }
  std::array<LiveRefreshOrganizer, 2> bindings{{
      {member_field, UpdateRef::pending(organizer), 2},
      {enclosing_field, UpdateRef::pending(left_member), 2}}};
  const std::array<LiveRefreshFrame, 3> frames{{
      nested ? LiveRefreshFrame{enclosing_field, member_shares} : LiveRefreshFrame{member_field, 0},
      {member_field, member_shares - 1}, {member_field, split ? 1u : 0u}}};
  const LiveRefreshSpec hierarchy{nodes.data(), nodes.size(), nullptr, 0, shares.data(), shares.size(),
                                  false, bindings.data(), nested ? 2u : 1u,
                                  frames.data(), framed && !allocation ? (split ? 3u : 2u) : 0u};
  if (split) {
    bindings[0].particle = UpdateRef::pending(left_member);
    const auto rejected = testing::TickExecutionAccess::admit(h, commands, bodies, starts, hierarchy, true);
    check(rejected.status == UpdateStatus::InvalidInput && !h.present_particles() &&
              !h.live_hierarchy_installed(), "a preferred-point recipient also supplied a source share");
    bindings[0].particle = UpdateRef::pending(organizer);
    const std::array<LiveRefreshFrame, 2> cycle{{frames[0], {enclosing_field, member_shares}}};
    auto cyclic = hierarchy;
    cyclic.organizer_count = bindings.size();
    cyclic.frames = cycle.data();
    cyclic.frame_count = cycle.size();
    const auto bad_cycle = testing::TickExecutionAccess::admit(h, commands, bodies, starts, cyclic, true);
    check(bad_cycle.status == UpdateStatus::InvalidInput && !h.present_particles() &&
              !h.live_hierarchy_installed(), "a cyclic moving frame reached native admission");
  }
  const auto opened = testing::TickExecutionAccess::admit(h, commands, bodies, starts, hierarchy, true);
  if (opened.status != UpdateStatus::Ok)
    throw std::runtime_error("centroid control bootstrap failed, status " +
        std::to_string(int(opened.status)) + ", budget " + budget_name(opened.failure.budget));
  check(opened.responses == shares.size() + hierarchy.organizer_count,
        "each preferred point must supply exactly one response");
  const auto &storage = h.prepared_storage();
  check(storage.live.edges == shares.size(), "target binding added a participation row");
  for (std::size_t i = 0; i < shares.size(); ++i)
    check(storage.source_counts[i] == *commands[shares[i].source_command].exact_count,
          "native ledger changed exact counts");
  std::array<int, 4> records{};
  for (const auto &handle : storage.particle_headers)
    if (handle.record >= 0) records.at(handle.address) = handle.record;

  const auto use_committed_source = [&] {
    for (auto &node : nodes) {
      node.field = storage.edges[node.cohort_begin].second;
      node.field_command = -1;
    }
    bindings[0].particle = UpdateRef::existing(storage.particle_headers[records[organizer]]);
    for (std::size_t i = 0; i < shares.size(); ++i)
      shares[i] = {UpdateRef::existing(storage.edges[i].first),
                   {opened.generation, i, storage.edges[i].ordinal}, -1};
  };
  if (allocation) {
    const auto slots = h.particle_capacity();
    const auto zero = link_payload(storage);
    use_committed_source();
    auto framed_branch = hierarchy;
    framed_branch.frame_count = 2;
    const auto refused = h.refresh_live_hierarchy(opened.generation, nullptr, 0, framed_branch);
    check(refused.status == UpdateStatus::CapacityExhausted &&
              refused.failure.budget == Budget::CascadeLinks && storage.generation == opened.generation,
          "a frame request without link capacity changed the installed study");
    auto expanded = testing::TickExecutionAccess::grow(h, capacity(fields, true, slots,
        storage.capacity.limits()[Budget::ScratchBytes]));
    const auto edit = expanded->refresh_live_hierarchy(opened.generation, nullptr, 0, framed_branch);
    check(edit.status == UpdateStatus::Ok && edit.responses == opened.responses,
          "frame-only expansion should preserve the ordinary responses");
    const auto links = link_payload(expanded->prepared_storage());
    const auto child_bytes = 2 * sizeof(int);
    // Two frame rows store member, parent, packet, depth and pinned status.
    const auto frame_bytes = 2 * 5 * sizeof(int);
    check(zero == std::array<std::size_t, 2>{child_bytes, child_bytes} &&
              links == std::array<std::size_t, 2>{child_bytes + 2 * frame_bytes, child_bytes + frame_bytes},
          "frame or child storage scaled with particle capacity");
    std::cout << "fixed_particle_capacity=" << slots
              << " zero_host=" << zero[0] << " zero_native=" << zero[1]
              << " branch_host=" << links[0] << " branch_native=" << links[1]
              << " overlap_host=" << zero[0] + links[0] << " overlap_native=" << zero[1] + links[1] << '\n';
    const auto tick = expanded->tick_prepared(edit.generation, {});
    check(tick.status == TickStatus::Ok && tick.completed_ticks == 1, "the expanded frame did not tick");
    expanded->inspect_prepared();
    check(expanded->supplied_position(0, records[left_member]) == 4 &&
              expanded->supplied_position(0, records[right_member]) == 4 &&
              h.prepared_storage().generation == opened.generation && !h.prepared_storage().completed_ticks,
          "frame expansion failed to move the staged recipients or changed the installed study");
#ifdef HCP_HAS_VIEWPORT
    check_preferred_capture(*expanded, records[organizer]);
#endif
    framed_branch.frame_count = 0;
    for (auto &share : shares) share.source.generation = edit.generation;
    const auto folded = expanded->refresh_live_hierarchy(edit.generation, nullptr, 0, framed_branch);
    check(folded.status == UpdateStatus::Ok, "frame removal did not invalidate the installed rows");
    const auto refolded = expanded->tick_prepared(folded.generation, {});
    expanded->inspect_prepared();
    check(refolded.status == TickStatus::Ok && expanded->supplied_position(0, records[organizer]) == 5 &&
              expanded->supplied_position(0, records[left_member]) == 4 &&
              expanded->supplied_position(0, records[right_member]) == 4,
          "retired frame rows affected the next tick");
    return {};
  }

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
      const auto field = node.comparison - 1;
      const auto pitch = packets.nodes.size();
      const auto selected = 4 * packets.selectors[slot];
      for (int axis = 0; axis < 3; ++axis)
        trace.centres.at(field)[axis] = packets.slots32[(selected + axis) * pitch + slot];
      check(packets.slots32[(selected + 3) * pitch + slot] == (field < 2 ? 4 : 2),
            "preferred-point recipient changed represented mass");
      trace.publications.at(field) = packets.visits[pitch + slot];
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

  const auto advance = [&](std::uint64_t generation, std::uint64_t tick) {
    const auto result = h.tick_prepared(generation, {});
    check(result.status == TickStatus::Ok && result.completed_ticks == tick && result.positions &&
              !result.positions->invalid, "centroid control tick failed");
    auto next = read();
    for (const auto record : testing::TickExecutionAccess::evaluated(h, *result.positions))
      for (std::size_t i = 0; i < records.size(); ++i)
        if (records[i] == record) {
          check(!next.evaluated[i], "recipient was evaluated in two frame passes");
          next.evaluated[i] = true;
        }
    return next;
  };
  const auto report = [&](std::uint64_t tick, const Trace &last, const Trace &next) {
    const auto accepted = next.positions[organizer][0];
    const auto left = next.positions[left_member][0], right = next.positions[right_member][0];
    std::cout << "initial_enclosing=" << enclosure << " split=" << split
              << " framed=" << framed << " contextual=" << contextual
              << " tick=" << tick << " organizer=(" << accepted << ",0,0) preferred=" << next.centres[member_field][0]
              << " members_absolute=(" << left << ',' << right << ')'
              << " members_relative_to_organizer=(" << left - accepted << ',' << right - accepted << ')'
              << " frame_displacement=" << (framed ? accepted - last.positions[organizer][0] : 0)
              << " organizer_read=(" << last.centres[member_field][0] << ',' << last.centres[enclosing_field][0] << ')'
              << " members_read=" << (next.evaluated[left_member] ? "preferred" : "none");
    if (contextual)
      std::cout << " context_read=(" << last.centres[2][0] << ',' << last.centres[3][0] << ')';
    std::cout << " enclosing_published=" << next.centres[enclosing_field][0] << " tick_ms=" << h.demand().tick_ms << '\n';
  };

  std::vector<Trace> trace{read()};
  check(trace.front().positions == starts && trace.front().centres[member_field][0] == 0 &&
        trace.front().centres[enclosing_field][0] == enclosure, "unexpected initial centres or positions");
  if (nested) {
    const auto next = advance(opened.generation, 1);
    check(next.positions[left_member] == FrameAnchor{4, 0, 0} &&
              next.positions[organizer] == FrameAnchor{10, 0, 0} &&
              next.positions[right_member] == FrameAnchor{10, 0, 0} &&
              next.centres[member_field] == FrameAnchor{7, 0, 0} &&
              next.centres[enclosing_field] == FrameAnchor{9, 0, 0} &&
              next.evaluated == std::array<bool, 4>{true, true, true, true},
          "nested member received the ancestor displacement more than once or missed its parent");
    std::cout << "nested_outer=4 nested_organizer=10 leaf_absolute=10 leaf_local=0\n";
    return {next};
  }
  if (mode == Control::Rounding) {
    const auto next = advance(opened.generation, 1);
    const float ulp_at_one = std::ldexp(1.f, -23);
    check(next.positions[organizer] == FrameAnchor{0.5 + ulp_at_one, 0, 0} &&
              next.positions[right_member] == FrameAnchor{1.5 + 2 * ulp_at_one, 0, 0} &&
              next.positions[left_member] == FrameAnchor{-0.5, 0, 0},
          "a member target was rounded before adding the accepted displacement");
    std::cout << std::hexfloat << "rounded_world_x=" << next.positions[right_member][0] << std::defaultfloat << '\n';
    return {next};
  }
  const std::uint64_t ticks = sleeping ? 2 : 3;
  for (std::uint64_t tick = 1; tick <= ticks; ++tick) {
    const auto last = trace.back();
    const auto next = advance(opened.generation, tick);
    const bool read_all = !sleeping || tick == 1;
    const bool reads_members = framed ? read_all : tick <= 2;
    check(next.evaluated == std::array<bool, 4>{reads_members, reads_members, read_all, read_all},
          "a field publication or frame change woke the wrong recipients");
    const auto accepted = (last.centres[member_field][0] + last.centres[enclosing_field][0]) / 2;
    check(next.positions[organizer] == FrameAnchor{accepted, 0, 0}, "incorrect accepted organizer target");
    const auto separation = contextual ? std::ldexp(component, -int(tick)) : 0;
    const auto centre = framed ? accepted : 0;
    check(next.positions[left_member] == FrameAnchor{centre - separation, 0, 0} &&
              next.positions[right_member] == FrameAnchor{centre + separation, 0, 0},
          "a member lost its local target or accepted the wrong number of frame displacements");
    check(next.centres[member_field] == FrameAnchor{centre, 0, 0} &&
              next.publications[member_field] == last.publications[member_field] + (framed && !sleeping),
          "preferred point was not reduced from the completed member positions");
    const auto enclosing_next = (accepted + last.centres[enclosing_field][0]) / 2;
    check(next.centres[enclosing_field] == FrameAnchor{enclosing_next, 0, 0} &&
              next.publications[enclosing_field] == last.publications[enclosing_field] + !sleeping,
          "enclosing field missed the accepted organizer position");
    if (read_all) report(tick, last, next);
    trace.push_back(next);
  }
  if (enclosure >= 0 && !split && !contextual) {
    // Replace one source and retain the other three claims. In the sleeping
    // control only the anchor moves, so members require a same-tick wake.
    const auto changed_body = sleeping ? anchor : left_member;
    const auto changed_row = sleeping ? anchor_row : 0;
    const auto original = storage.particle_headers;
    std::vector<UpdateCommand> edit(3);
    edit[0].operation = UpdateOp::DefineParticle;
    edit[0].address = 4;
    edit[0].exact_mass = 2;
    edit[1].operation = UpdateOp::RetireParticle;
    edit[1].first = UpdateRef::existing(original[records[changed_body]]);
    edit[2] = commands[shares[changed_row].source_command];
    edit[2].operation = UpdateOp::ReplaceParticipation;
    edit[2].first = UpdateRef::pending(0);
    edit[2].row = changed_row;
    edit[2].generation = opened.generation;
    edit[2].second = UpdateRef::existing(storage.edges[changed_row].second);
    use_committed_source();
    shares[changed_row] = {UpdateRef::pending(0), {}, 2};
    const std::array<PlacementIntrinsic, 1> incoming{{{0, 0, 2, 0, {}}}};
    const double position = sleeping ? 16 : framed ? 9.25 : 4;
    const std::array<FrameAnchor, 1> start{{{position, 0, 0}}};
    const auto updated = testing::TickExecutionAccess::admit(h, edit, incoming, start, hierarchy, false);
    if (updated.status != UpdateStatus::Ok)
      throw std::runtime_error("source replacement failed, status " + std::to_string(int(updated.status)));
    for (const auto &handle : storage.particle_headers)
      if (handle.address == 4) records[changed_body] = handle.record;
    const auto refreshed = read();
    check(refreshed.positions[changed_body] == start[0] &&
              refreshed.centres[member_field][0] == (sleeping ? 0 : framed ? 7.25 : 2) &&
              refreshed.centres[enclosing_field][0] == (sleeping ? 8 : framed ? 5.375 : 3.375),
          "edit did not publish the expected repaired field packet");
    for (const auto i : {left_member, right_member, organizer, anchor})
      if (i != changed_body)
        check(detail::same_handle(storage.particle_headers[records[i]], original[records[i]]) &&
                  refreshed.positions[i] == trace.back().positions[i], "edit changed a surviving claim or position");
    const auto moved = advance(updated.generation, ticks + 1);
    const auto organizer_x = sleeping ? 4 : framed ? 6.3125 : 2.6875;
    const auto members_x = sleeping ? 4 : framed ? 8.3125 : 2;
    const auto enclosing_x = sleeping ? 6 : framed ? 5.84375 : 3.03125;
    check(moved.positions[organizer] == FrameAnchor{organizer_x, 0, 0} &&
              moved.centres[enclosing_field] == FrameAnchor{enclosing_x, 0, 0} &&
              moved.positions[left_member] == FrameAnchor{members_x, 0, 0} &&
              moved.positions[right_member] == FrameAnchor{members_x, 0, 0} &&
              moved.evaluated == std::array<bool, 4>{true, true, true, true},
          "the repaired packet or the resulting displacement missed a recipient");
    report(ticks + 1, refreshed, moved);
    if (mode == Control::Carried) {
      auto grown = testing::TickExecutionAccess::grow(h, capacity(fields, framed, 6,
          storage.capacity.limits()[Budget::ScratchBytes]));
      const auto result = grown->tick_prepared(updated.generation, {});
      check(result.status == TickStatus::Ok && result.completed_ticks == 5,
            "frame topology could not tick after retained growth");
      grown->inspect_prepared();
      check(grown->supplied_position(0, records[organizer]) == 7.078125 &&
                grown->supplied_position(0, records[left_member]) == 9.078125 &&
                grown->supplied_position(0, records[right_member]) == 9.078125,
            "retained growth lost a frame or its completed parent position");
      check(h.prepared_storage().completed_ticks == 4, "staged growth advanced the installed study");
      std::cout << "grown_tick=5 organizer=7.078125 members_absolute=(9.078125,9.078125)\n";
    }
  }
  return trace;
}

std::uint32_t word(float value) {
  std::uint32_t bits{};
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

float coordinate(std::uint32_t bits) {
  float value;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

float retained(float value) {
  const auto bits = word(value);
  return coordinate((bits + ((bits >> 1) & 1U)) & 0xfffffffeU);
}

void rounding_control(engine::Runtime &runtime) {
  using namespace taichi::lang;
  using engine::Param;
  struct Case {
    std::string name;
    std::uint32_t start, request, ordinary, directed;
  };
  const std::array<Case,12> positive{{
      {"absorbed_up", 0x3f800002U, 0x33000000U, 0x3f800002U, 0x3f800004U},
      {"absorbed_down", 0x3f800002U, 0xb3000000U, 0x3f800002U, 0x3f800000U},
      {"odd_up", 0x3f800002U, 0x34000000U, 0x3f800003U, 0x3f800004U},
      {"odd_down", 0x3f800002U, 0xb4000000U, 0x3f800001U, 0x3f800000U},
      {"exact_up", 0x3f800002U, 0x34800000U, 0x3f800004U, 0x3f800004U},
      {"exact_down", 0x3f800002U, 0xb4800000U, 0x3f800000U, 0x3f800000U},
      {"zero", 0x3f800002U, 0, 0x3f800002U, 0x3f800002U},
      {"past_ordinary", 0x33800000U, 0x3f800000U, 0x3f800000U, 0x3f800002U},
      {"ordinary_ahead", 0x34600000U, 0x3f800000U, 0x3f800002U, 0x3f800002U},
      {"binade", 0x3f800000U, 0xb2800000U, 0x3f800000U, 0x3f7ffffeU},
      {"subnormal", 0, 1, 0, 2},
      {"subnormal_addend", 0x00800000U, 7, 0x00800007U, 0x00800008U},
  }};
  std::vector<Case> cases;
  for (const auto &c : positive) {
    cases.push_back(c);
    constexpr auto sign = 0x80000000U;
    cases.push_back({c.name + "_mirrored", c.start ^ sign, c.request ^ sign,
                     c.ordinary ^ sign, c.directed ^ sign});
  }
  cases.insert(cases.end(), {
      {"cancel_to_zero", 0x3f800000U, 0xbf800000U, 0, 0},
      {"subnormal_difference", 0x80800000U, 0x00800002U, 0, 2},
      {"across_zero", 0xbf800000U, 0x3fc00000U, 0x3f000000U, 0x3f000000U},
      {"negative_zero_hold", 0x80000000U, 0, 0, 0x80000000U},
      // Exact recorded tick-313 inputs for Bulgarian З, occurrence 1047.
      {"bulgarian_x", 0xc633b2a4U, 0x27f68c4cU, 0xc633b2a4U, 0xc633b2a2U},
      {"bulgarian_y", 0x450a3a92U, 0xa6bd9c50U, 0x450a3a92U, 0x450a3a90U},
      {"bulgarian_z", 0x4744ce70U, 0xa90703e4U, 0x4744ce70U, 0x4744ce6eU},
  });
  const auto count = int(cases.size());
  std::vector<std::array<std::uint32_t,2>> input;
  for (const auto &c : cases)
    input.push_back({c.start,c.request});
  std::vector<std::array<std::uint32_t,3>> result(count);
  Ndarray source(&runtime.program(), PrimitiveType::u32, {count,2});
  Ndarray output(&runtime.program(), PrimitiveType::u32, {count,3});
  engine::upload(source, input.data(), input.size()*sizeof(input[0]));
  IRBuilder b;
  auto *a = b.create_ndarray_arg_load({0}, PrimitiveType::u32, 2, 0);
  auto *o = b.create_ndarray_arg_load({1}, PrimitiveType::u32, 2, 0);
  auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(count), false, 1);
  {
    auto scope = b.get_loop_guard(loop);
    auto *i = b.get_loop_index(loop);
    const auto arg = [&](int col) {
      return b.create_bit_cast(b.create_global_load(b.create_external_ptr(a,{i,b.get_int32(col)})),
                               PrimitiveType::f32);
    };
    auto *start = arg(0), *request = arg(1);
    auto *ordinary = b.create_add(start,request);
    const auto write = [&](int col, Stmt *v) {
      b.create_global_store(b.create_external_ptr(o,{i,b.get_int32(col)}),
                            b.create_bit_cast(v,PrimitiveType::u32));
    };
    write(0,ordinary);
    write(1,detail::publish_retained_float(b,ordinary));
    write(2,detail::publish_retained_directional(b,start,request,ordinary));
  }
  engine::CompiledKernel kernel(runtime,"retained_directional_rounding_control",b.extract_ir(),
      {Param::array(PrimitiveType::u32,2),Param::array(PrimitiveType::u32,2)},engine::MathMode::Strict);
  auto call = kernel.invocation(false);
  auto &ctx = call.get();
  ctx.set_arg_ndarray({0},source);
  ctx.set_arg_ndarray({1},output);
  kernel.launch(ctx);
  runtime.synchronize();
  engine::readback(output,result.data(),result.size()*sizeof(result[0]));
  for (int i=0; i<count; ++i) {
    const auto &c = cases[i];
    const auto &bits = result[i];
    std::cout << "rounding_case=" << c.name << std::hex << " start=" << c.start
              << " request=" << c.request << " ordinary=" << bits[0]
              << " nearest_even=" << bits[1] << " directional=" << bits[2] << std::dec << '\n';
    // CUDA flushes this input before ordinary addition. The CPU sum is normal.
    const auto ordinary = runtime.on_cuda() && c.name.find("subnormal_addend") == 0
        ? c.start : c.ordinary;
    check(bits[0] == ordinary && bits[1] == word(retained(coordinate(ordinary))) &&
          bits[2] == c.directed, "signed coordinate publication differed from the control");
  }
}

void weak_movement_control(engine::Runtime &runtime, RetainedRounding rounding) {
  constexpr auto mode=PreparedHierarchyMode::IndependentFields;
  constexpr auto motion=PreparedMotion::DirectTarget;
  // A symmetric inclusive field keeps its centre fixed. Accepted particle
  // movement must keep both receivers active across subsequent weak ticks.
  constexpr auto response=RetainedResponse::Cohesion;
  const auto profile=NumericalProfile::retained(rounding);
  auto limits=capacity(1,false,2).limits();
  limits[Budget::ScratchBytes]=detail::PreparedStorage::required_scratch(
      limits,runtime.on_cuda(),profile,mode,motion,true,response)+32*1024*1024;
  Harness h(runtime,PreparedCapacity(limits,profile,mode,motion,true,response));
  const std::array<FrameAnchor,2> starts{{{50382.4375,0,0},{-50382.4375,0,0}}};
  const std::array<PlacementIntrinsic,2> intrinsic{{{0,0,1,0,{}},{1,1,1,0,{}}}};
  std::vector<UpdateCommand> commands(5);
  std::array<LiveRefreshContribution,2> rows;
  for (int i=0; i<2; ++i) {
    commands[i].operation=UpdateOp::DefineParticle;
    commands[i].address=i;
    commands[i].exact_mass=1;
    auto &edge=commands[3+i];
    edge.operation=UpdateOp::InsertParticipation;
    edge.first=UpdateRef::pending(i);
    edge.second=UpdateRef::pending(2);
    edge.position=edge.ordinal=i;
    edge.exact_count=1;
    edge.share=1;
    rows[i]={edge.first,{},3+i};
  }
  commands[2].operation=UpdateOp::DefineField;
  commands[2].address=0;
  LiveRefreshNode field;
  field.field_command=2;
  field.comparison=1;
  field.calculation=field.storage=Real::F32;
  field.retained_fraction_bits=23;
  field.units=2;
  field.cohort_count=rows.size();
  const LiveRefreshSpec hierarchy{&field,1,nullptr,0,rows.data(),rows.size()};
  const auto opened=testing::TickExecutionAccess::admit(h,commands,intrinsic,starts,hierarchy,true);
  check(opened.status==UpdateStatus::Ok,"weak mirrored field failed to open");
  const bool directed=rounding==RetainedRounding::Directional;
  for (int i=1; i<=4; ++i) {
    const auto advanced=h.tick_prepared(opened.generation,{});
    check(advanced.status==TickStatus::Ok && advanced.positions &&
          advanced.completed_ticks==std::uint64_t(i),"weak mirrored tick failed");
    check(advanced.positions->changed==(directed ? 2U : 0U) &&
          h.demand().particles_moved==(directed ? 2U : 0U),"weak movement activity differed");
    if (directed)
      check(h.demand().particles_evaluated==2,"a weak receiver stopped evaluating");
    h.inspect_prepared();
    std::array<float,2> x{};
    for (const auto &body : h.prepared_storage().particle_headers)
      if (body.record>=0) x.at(body.address)=h.supplied_position(0,body.record);
    const auto expected=50382.4375f-(directed ? i*0.0078125f : 0.f);
    check(x[0]==expected && x[1]==-expected,"mirrored weak movement drifted or skipped a retained step");
    std::cout << "weak_rounding=" << (directed ? "directional" : "nearest-even") << " tick=" << i
              << " positive=" << std::hexfloat << x[0] << " negative=" << x[1] << std::defaultfloat
              << " evaluated=" << h.demand().particles_evaluated << '\n';
  }
}

void base_distance_control(engine::Runtime &runtime) {
  using namespace taichi::lang;
  IRBuilder b;
  auto *output = b.create_ndarray_arg_load({0}, PrimitiveType::f32, 2, 0);
  auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(4), false, 1);
  {
    auto row = b.get_loop_guard(loop);
    auto *i = b.get_loop_index(loop);
    auto *d = b.create_cast(i, PrimitiveType::f32);
    auto *zero = b.get_float32(0);
    const auto inclusive = detail::centroid_distance_response(b, {d,zero,zero}, b.get_float32(2),
                                                               centroid_stream_strength, false);
    const auto peer = detail::centroid_distance_response(
        b, {b.create_mul(d,b.get_float32(2)),zero,zero}, b.get_float32(1), centroid_stream_strength, false);
    auto *outward = b.create_sub(zero, peer[0]);
    // The moving field and a settled field each have one receiving share.
    auto *weighted = b.create_div(b.create_add(inclusive[0], outward), b.get_float32(2));
    // Comparison 2603's final peer word is finite in units of 16.
    auto *far = b.create_cmp_eq(i, b.get_int32(3));
    auto *delta = b.create_select(far, b.get_float32(-0x1.000f06p+124f), b.create_div(d, b.get_float32(8)));
    auto *mass = b.create_select(far, b.get_float32(4), b.get_float32(1));
    const auto scoped = detail::centroid_distance_response(
        b, {delta,zero,zero}, mass, centroid_stream_strength, false, b.get_float32(16));
    const std::array<Stmt *,4> values{inclusive[0],outward,weighted,b.create_sub(zero, scoped[0])};
    for (int k=0; k<4; ++k)
      b.create_global_store(b.create_external_ptr(output,{i,b.get_int32(k)}),values[k]);
  }
  engine::CompiledKernel kernel(runtime,"fixed_pose_base_distance",b.extract_ir(),
      {engine::Param::array(PrimitiveType::f32,2)},engine::MathMode::Strict);
  Ndarray raw(&runtime.program(),PrimitiveType::f32,{4,4});
  auto call=kernel.invocation(false);
  auto &ctx=call.get();
  ctx.set_arg_ndarray({0},raw);
  kernel.launch(ctx);
  runtime.synchronize();
  std::array<std::array<float,4>,4> result{};
  engine::readback(raw,result.data(),sizeof(result));
  constexpr float k=centroid_stream_strength;
  const std::array<std::array<float,4>,3> expected{{{0,0,0,0},{2*k,-k/4,7*k/8,-k/4},{k/2,-k/16,7*k/32,-k/16}}};
  check(std::equal(expected.begin(), expected.end(), result.begin()),
        "the binary peer unit changed an ordinary inverse-square response");
  check(result.back()[3] == 0, "the far peer should have a finite underflowed response");
  for (std::size_t i=0; i<expected.size(); ++i)
    std::cout << "base_distance=" << i << " inclusive=" << std::hexfloat << result[i][0]
              << " peer=" << result[i][1] << " weighted=" << result[i][2] << std::defaultfloat << '\n';
}

auto stream_control(engine::Runtime &runtime, float units, RetainedResponse response) {
  constexpr int organizer=0, opposite=1, left=2, right=3, anchor=4;
  constexpr int singleton=5, coincident_a=6, coincident_b=7;
  constexpr int bodies=8, fields=5;
  const bool peers=response==RetainedResponse::CohesionAndSeparation;
  auto limits=capacity(fields,true,bodies).limits();
  limits[Budget::Participation]=limits[Budget::CascadeReferences]=10;
  limits[Budget::CascadeCoverage]=limits[Budget::LiveResponses]=12;
  limits[Budget::OpeningCommands]=limits[Budget::BootstrapCommands]=bodies+fields+10;
  const auto profile=NumericalProfile::retained();
  constexpr auto mode=PreparedHierarchyMode::IndependentFields;
  constexpr auto motion=PreparedMotion::DirectTarget;
  limits[Budget::ScratchBytes]=detail::PreparedStorage::required_scratch(
      limits,runtime.on_cuda(),profile,mode,motion,true,response)+32*1024*1024;
  Harness h(runtime,PreparedCapacity(limits,profile,mode,motion,true,response));
  const std::array<FrameAnchor,bodies> starts{{{-1,0,0},{2,0,0},{-1,0,-.5},{-1,0,.5},
                                              {-1,3,0},{-5,0,0},{5,0,0},{5,0,0}}};
  std::array<PlacementIntrinsic,bodies> intrinsic;
  std::vector<UpdateCommand> commands(bodies+fields);
  for (int i=0;i<bodies;++i) {
    const auto mass=i==organizer ? 2 : 1;
    commands[i].operation=UpdateOp::DefineParticle;
    commands[i].address=i;
    commands[i].exact_mass=mass;
    intrinsic[i]={std::uint64_t(i),std::uint64_t(i),double(mass),0,{}};
  }
  std::array<LiveRefreshNode,fields> nodes;
  std::vector<LiveRefreshContribution> rows;
  const auto add_field=[&](int field,float scale,std::initializer_list<int> contributors) {
    auto &command=commands[bodies+field];
    command.operation=UpdateOp::DefineField;
    command.address=field;
    auto &node=nodes[field];
    node.field_command=bodies+field;
    node.comparison=field+1;
    node.calculation=node.storage=Real::F32;
    node.retained_fraction_bits=23;
    node.units=scale;
    node.cohort_begin=rows.size();
    node.cohort_count=contributors.size();
    for (const auto body : contributors) {
      const auto action=int(commands.size());
      auto &edge=commands.emplace_back();
      edge.operation=UpdateOp::InsertParticipation;
      edge.first=UpdateRef::pending(body);
      edge.second=UpdateRef::pending(bodies+field);
      edge.position=rows.size();
      edge.ordinal=rows.size()-node.cohort_begin;
      edge.exact_count=1;
      edge.share=body==organizer ? .5f : 1.f;
      rows.push_back({edge.first,{},action});
    }
  };
  // Two ordered shares of the organizer form one receiving weight and one
  // exclusion from the family packet. The other field excludes just one.
  add_field(0,units,{organizer,organizer,opposite});
  add_field(1,units,{organizer,anchor});
  add_field(2,1,{left,right});
  add_field(3,1,{singleton});
  add_field(4,1,{coincident_a,coincident_b});
  const LiveRefreshOrganizer preferred{2,UpdateRef::pending(organizer),2};
  const std::array<LiveRefreshFrame,2> frames{{{2,nodes[2].cohort_begin},{2,nodes[2].cohort_begin+1}}};
  const LiveRefreshSpec hierarchy{nodes.data(),nodes.size(),nullptr,0,rows.data(),rows.size(),
                                  false,&preferred,1,frames.data(),frames.size()};
  const auto opened=testing::TickExecutionAccess::admit(h,commands,intrinsic,starts,hierarchy,true);
  check(opened.status==UpdateStatus::Ok && opened.responses==10,"stream control admission failed");
  std::array<int,bodies> records{};
  for (const auto &handle : h.prepared_storage().particle_headers)
    if (handle.record>=0) records.at(handle.address)=handle.record;
  const auto positions=[&] {
    h.inspect_prepared();
    std::array<FrameAnchor,bodies> result{};
    for (int body=0;body<bodies;++body)
      for (int k=0;k<3;++k) result[body][k]=h.supplied_position(k,records[body]);
    return result;
  };
  struct FamilyInput { FrameAnchor centre{}, peer{}; };
  const auto read_family=[&](int body) {
    const auto &packet=h.inspect_live_responses(UINT64_MAX);
    check(packet.status==CascadeStatus::Ok,"stream packet inspection failed");
    auto returned=testing::TickExecutionAccess::peer_points(h);
    check(returned.empty()==!peers,"peer return storage differs from selected mode");
    FamilyInput out;
    int found=0;
    std::uint64_t receiving=0;
    for (std::size_t i=0;i<packet.responses;++i) {
      if (packet.identities[i]!=records[body]) continue;
      receiving+=packet.fractions[i];
      if (packet.values[7*packet.capacity+i]!=3) continue;
      ++found;
      check(packet.fractions[i]==(body==organizer ? 2U : 1U),"family receiving count differed");
      for (int k=0;k<3;++k) {
        out.centre[k]=packet.values[k*packet.capacity+i]+packet.values[(3+k)*packet.capacity+i];
        if (peers) out.peer[k]=returned[k*packet.capacity+i];
      }
    }
    check(found==1 && receiving==(body==organizer ? 5U : 1U),"wrong field count or receiving divisor");
    return out;
  };
  const auto initial_left=read_family(organizer),initial_right=read_family(opposite);
  check(initial_left.centre==FrameAnchor{} && initial_right.centre==FrameAnchor{},"family centre must be zero");
  if (peers) check(initial_left.peer==starts[opposite] && initial_right.peer==starts[organizer],
                   "incorrect tick-zero peer return");
  constexpr float strength=centroid_stream_strength;
  const auto close=[](double value,double expected) {
    const auto rounded=retained(float(expected));
    const auto ulp=std::abs(std::nextafter(rounded,std::numeric_limits<float>::infinity())-rounded);
    return std::abs(value-rounded)<=4*ulp;
  };
  auto prior=starts;
  auto input=initial_right;
  std::array<std::array<FrameAnchor,bodies>,4> steps;
  for (int tick=1;tick<=4;++tick) {
    Parameters64 parameters;
    parameters.dt=tick%2 ? 1e-6 : 1.;
    const auto advanced=h.tick_prepared(opened.generation,parameters);
    check(advanced.status==TickStatus::Ok && advanced.completed_ticks==std::uint64_t(tick),
          "centroid-stream tick failed");
    const auto next=positions();
    steps[tick-1]=next;
    if (tick==1) {
      const auto x=-1.+strength*(peers ? 52./45 : 6./5);
      const auto y=strength*(peers ? 7./45 : 8./45);
      check(close(next[organizer][0],x) && close(next[organizer][1],y),"hand-calculated organizer target differed");
      for (int member : {left,right})
        check(next[member][0]==next[organizer][0] && next[member][1]==next[organizer][1],
              "organizer accepted shift was applied incorrectly");
    }
    const auto pull=[&](const FrameAnchor &centre,double mass) {
      const auto dx=centre[0]-prior[opposite][0],dy=centre[1]-prior[opposite][1];
      const auto distance=std::hypot(dx,dy);
      return distance ? FrameAnchor{strength*mass*dx/(distance*distance*distance),
          strength*mass*dy/(distance*distance*distance),0} : FrameAnchor{};
    };
    const auto inward=pull(input.centre,3),outward=peers ? pull(input.peer,2) : FrameAnchor{};
    for (int k=0;k<2;++k)
      check(close(next[opposite][k],prior[opposite][k]+inward[k]-outward[k]),
            "next target did not match its completed packet and peer return");
    for (int body : {singleton,coincident_a,coincident_b})
      check(next[body]==starts[body],"singleton or coincidence acquired directional motion");
    const auto left_input=read_family(organizer),right_input=read_family(opposite);
    if (peers) for (int k=0;k<3;++k) {
      // Subtracting a share from the anchored FP32 sum can cancel its leading
      // bits. Bound that error by the operands' scale on this axis.
      const double scale=std::max({std::abs(next[organizer][k]),std::abs(next[opposite][k]),
                                   std::abs(next[organizer][k]-next[opposite][k])});
      const double error=4*std::numeric_limits<float>::epsilon()*scale;
      check(std::abs(left_input.peer[k]-next[opposite][k])<=error &&
            std::abs(right_input.peer[k]-next[organizer][k])<=error,
            "peer return differs from the other branch's accepted point");
    }
    std::cout << std::setprecision(9) << "streams=" << (peers ? "both" : "cohesion")
              << " units=" << units << " tick=" << tick << " centre=(" << input.centre[0]
              << ',' << input.centre[1] << ") peer_read=(" << input.peer[0] << ',' << input.peer[1]
              << ") opposite_in=(" << inward[0] << ',' << inward[1] << ") opposite_out=("
              << -outward[0] << ',' << -outward[1] << ") organizer=(" << next[organizer][0] << ','
              << next[organizer][1] << ") shift=(" << next[organizer][0]-prior[organizer][0]
              << ',' << next[organizer][1]-prior[organizer][1] << ") member_local_z="
              << next[left][2]-next[organizer][2] << " opposite=(" << next[opposite][0] << ','
              << next[opposite][1] << ") returned_peers=(" << left_input.peer[0] << ','
              << right_input.peer[0] << ")\n";
    input=right_input;
    prior=next;
  }
  return steps;
}
// Captured folded-language candidate positions on either side of the
// 685be87d tick 19,786 refusal (#476). The original source order is retained.
void parent_centroid_range(engine::Runtime &runtime) {
  constexpr int members = 4, organizer = members, bodies = members + 1;
  constexpr int field = bodies;
  constexpr auto mode = PreparedHierarchyMode::ComposedObjects;
  constexpr auto motion = PreparedMotion::DirectTarget;
  constexpr auto response = RetainedResponse::CohesionAndSeparation;
  const auto profile = NumericalProfile::retained();
  const std::array<std::uint64_t,bodies> shares{6440, 452, 436, 972, 8300};
  using Words = std::array<std::uint32_t,3>;
  const std::array<std::array<Words,members>,2> position_words{{
      {{{0x78fbc8e0,0x765e8fc2,0xf892299a}, {0xf9e1d79c,0x75e3b290,0xf9946efc},
        {0xf9c9ce0a,0x793f73ae,0x79bf1128}, {0xf9dd8326,0xf8db9826,0x79e16cf4}}},
      {{{0x78fcabc6,0x765f5260,0xf892ad6c}, {0xf9e2a310,0x75e479f8,0xf994f466},
        {0xf9ca83ee,0x794020b8,0x79bfbd56}, {0xf9de4ad8,0xf8dc5d36,0x79e2381e}}}
  }};
  // Inclusive centre followed by the four self-excluded centres, in base units.
  const std::array<std::array<Words,bodies>,2> expected{{
      {{{0xf0850000,0xf1c76800,0x70a70000}, {0xf9d9f1e6,0xf74114f4,0x797d0a2b},
        {0x77d01b60,0xf3df01a0,0x7788cb28}, {0x77b30230,0xf729ef9c,0xf7a97b24},
        {0x786b0cc8,0x7768e8b6,0xf86f3387}}},
      {{{0xf08c0000,0xf1c81000,0x70a80000}, {0xf9dab654,0xf741bdc8,0x797dee62},
        {0x77d0d6c4,0xf3dfc480,0x77894620}, {0x77b3a36c,0xf72a8931,0xf7aa13de},
        {0x786be0a0,0x7769b9bb,0xf8700b1a}}}
  }};

  auto limits = capacity(1, true, bodies).limits();
  limits[Budget::CascadeLinks] = members;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] = bodies;
  limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] = bodies + 1 + members;
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, runtime.on_cuda(), profile, mode, motion, true, response) + 32 * 1024 * 1024;
  for (std::size_t pose = 0; pose < position_words.size(); ++pose) {
    Harness h(runtime, PreparedCapacity(limits, profile, mode, motion, true, response));
    std::array<FrameAnchor,bodies> starts{};
    std::array<PlacementIntrinsic,bodies> intrinsic{};
    std::vector<UpdateCommand> commands(bodies + 1 + members);
    for (int i = 0; i < bodies; ++i) {
      commands[i].operation = UpdateOp::DefineParticle;
      commands[i].address = i;
      commands[i].exact_mass = shares[i];
      intrinsic[i] = {std::uint64_t(i), std::uint64_t(i), double(shares[i]), 0, {}, i == organizer};
      if (i == organizer) continue;
      for (int k = 0; k < 3; ++k) starts[i][k] = coordinate(position_words[pose][i][k]);
    }
    commands[field].operation = UpdateOp::DefineField;
    commands[field].address = 0;
    LiveRefreshNode node;
    node.field_command = field;
    node.comparison = 1;
    node.units = 128;
    node.calculation = node.storage = Real::F32;
    node.retained_fraction_bits = 23;
    node.cohort_count = members;
    std::array<LiveRefreshFrame,members> frames{};
    std::array<LiveRefreshContribution,members> contributions{};
    const LiveRefreshOrganizer pinned{0, UpdateRef::pending(organizer), shares[organizer], true};
    for (int i = 0; i < members; ++i) {
      const auto command = field + 1 + i;
      auto &edge = commands[command];
      edge.operation = UpdateOp::InsertParticipation;
      edge.first = UpdateRef::pending(i);
      edge.second = UpdateRef::pending(field);
      edge.position = edge.ordinal = i;
      edge.exact_count = shares[i];
      edge.share = 1;
      contributions[i] = {edge.first, {}, command};
      frames[i] = {0, std::size_t(i)};
    }
    const LiveRefreshSpec spec{&node, 1, nullptr, 0, contributions.data(), contributions.size(),
                              false, &pinned, 1, frames.data(), frames.size()};
    const auto admitted = testing::TickExecutionAccess::admit(h, commands, intrinsic, starts, spec, true);
    if (admitted.status != UpdateStatus::Ok) {
      std::cerr << "admission pose=" << pose << " status=" << int(admitted.status)
                << " budget=" << budget_name(admitted.failure.budget) << " required="
                << admitted.failure.required << " capacity=" << admitted.failure.capacity
                << " visits=" << admitted.structural_visits << " bytes=" << admitted.upload_bytes << '\n';
      throw std::runtime_error("four-family composed admission failed");
    }
    std::array<int,bodies> address_by_record{};
    for (const auto &handle : h.prepared_storage().particle_headers)
      if (handle.record >= 0) address_by_record.at(handle.record) = int(handle.address);

    const auto check_centres = [&] {
      const auto spatial = h.inspect_spatial_addresses();
      check(spatial.outer.size() == bodies && spatial.local.empty(),
            "the pinned construct and four family anchors need five sparse rows");
      for (const auto &anchor : spatial.outer) {
        const int i = address_by_record.at(anchor.record);
        if (i == organizer) check(anchor.key == 0, "spatial construct origin moved");
        for (int axis = 0; axis < 3; ++axis)
          check(word(anchor.position(axis, spatial.outer_cell_exponent)) ==
                    (i == organizer ? 0 : position_words[pose][i][axis]),
                "outer placement lost an FP32 coordinate through packing");
      }
      const auto &packets = h.inspect_live_hierarchy();
      const auto pitch = packets.nodes.size(), row = std::size_t(packets.order.at(0));
      const auto bank = 4 * packets.selectors[row];
      check(packets.slots32[(bank + 3) * pitch + row] == shares[organizer],
            "four-family inclusive mass changed");
      for (int k = 0; k < 3; ++k) {
        const auto position = packets.slots32[(bank + k) * pitch + row] +
                              packets.slots32[(bank + 8 + k) * pitch + row];
        check(word(position) == expected[pose][0][k], "four-family inclusive centre word differed");
      }
      const auto &responses = h.inspect_live_responses(UINT64_MAX);
      check(responses.status == CascadeStatus::Ok && responses.responses == bodies,
            "four-family response inspection failed");
      const auto peer_points = testing::TickExecutionAccess::peer_points(h);
      for (std::size_t ref = 0; ref < responses.responses; ++ref) {
        const auto i = address_by_record.at(responses.identities[ref]);
        check(responses.fractions[ref] == shares[i], "four-family receiving share changed");
        for (int k = 0; k < 3; ++k) {
          const auto unit = peer_points[kPeerUnit * responses.capacity + ref];
          const auto relative = peer_points[(kPeerRelative + k) * responses.capacity + ref] * unit;
          const auto position = peer_points[k * responses.capacity + ref] +
                                (peer_points[(3 + k) * responses.capacity + ref] + relative);
          const auto expected_word = i == organizer ? 0 : expected[pose][1 + i][k];
          check(word(position) == expected_word, "four-family peer centre word differed");
        }
      }
    };
    check_centres();
    Parameters64 parameters;
    parameters.dt = 0;
    const auto tick = h.tick_prepared(h.prepared_storage().generation, parameters);
    check(tick.status == TickStatus::Ok && tick.completed_ticks == 1 &&
          h.demand().centroids_recomputed == 1, "four-family native reduction tick failed");
    check_centres();
    std::cout << "four-family position words at " << (19785 + pose)
              << " preserved the inclusive and peer centres through admission and tick\n";
  }
}
}  // namespace

int main(int argc, char **argv) {
  try {
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    int argument = 1;
    settings.cuda = argc > argument && std::string_view(argv[argument]) == "--cuda";
    argument += settings.cuda;
    const bool parent_range = argc > argument &&
        std::string_view(argv[argument]) == "--parent-centroid-range";
    argument += parent_range;
    check(argc == argument, "expected [--cuda] [--parent-centroid-range]");
    engine::Runtime runtime(settings);
    check(runtime.on_cuda() == settings.cuda, "requested native backend is unavailable");
    if (parent_range) {
      parent_centroid_range(runtime);
      return 0;
    }
    rounding_control(runtime);
    weak_movement_control(runtime,RetainedRounding::NearestEven);
    weak_movement_control(runtime,RetainedRounding::Directional);
    control(runtime, Control::Independent, 8);
    const auto positive = control(runtime, Control::Carried, 8);
    check(positive == control(runtime, Control::Carried, 8, true),
          "splitting a source share changed the completed trajectory");
    control(runtime, Control::Carried, -8);
    control(runtime, Control::Contextual, 8);
    control(runtime, Control::Sleeping, 0);
    control(runtime, Control::Rounding, 1 + std::ldexp(1.f, -22));
    control(runtime, Control::Nested, 8);
    control(runtime, Control::FrameAllocation, 8);
    base_distance_control(runtime);
    for (auto response : {RetainedResponse::Cohesion, RetainedResponse::CohesionAndSeparation}) {
      const auto two=stream_control(runtime,2.f,response);
      check(two==stream_control(runtime,4.f,response),"a rung-unit change altered the fixed-pose trajectory");
    }
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
