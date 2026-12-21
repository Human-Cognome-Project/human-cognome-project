#include <algorithm>
#include <array>
#include <cmath>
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
#ifdef HCP_HAS_VIEWPORT
#include "snapshot.h"
#endif

namespace field::testing {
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
};
}  // namespace field::testing

namespace {
using namespace field;
using engine::numeric::Real;

void check(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}

enum class Control {
  Independent, Carried, Contextual, Rounding, Sleeping, Nested, FrameAllocation, MemberSelf, SparseSelf
};

PreparedCapacity capacity(int fields, bool framed, int particles = 5,
                          std::uint64_t installed_scratch = 0,
                          PreparedMotion motion = PreparedMotion::DirectTarget) {
  BudgetDemand limits;
  limits[Budget::Potential] = std::max(8, particles);
  limits[Budget::Particles] = particles;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = fields + 3;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] = fields + 4 +
      (motion==PreparedMotion::ComposedNeighbourTargets);
  limits[Budget::CascadeLinks] = framed ? 2 : 0;
  limits[Budget::References] = 96;
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::Batch] = 3;
  limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] = 2 * fields + 7;
  limits[Budget::PlacementWork] = limits[Budget::TickWork] = limits[Budget::CascadeWork] = 1 << 20;
  const auto profile = NumericalProfile::retained();
  constexpr auto hierarchy = PreparedHierarchyMode::IndependentFields;
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, false, profile, hierarchy, motion, true) + 32 * 1024 * 1024 + installed_scratch;
  return PreparedCapacity(limits, profile, hierarchy, motion, true);
}

// P carries C. G pulls C, and T pulls both P and G. The second tick's
// member displacement cancels T exactly while P's absolute inputs hold.
using ExpirationTrace = std::array<std::array<double, 4>, 3>;
template<bool linked=false>
ExpirationTrace self_expiration(engine::Runtime &runtime, TickMode mode) {
  constexpr int P = 0, C = 1, G = 2, T = 3;
  // In the linked variant P and the fifth particle reach contact on
  // tick one. Neither endpoint moves on tick two. The expiring self
  // input must still wake P on tick three.
  constexpr int n = linked ? 5 : 4;
  Harness h(runtime, capacity(4, true, 5, 0, linked ? PreparedMotion::ComposedNeighbourTargets
                                                   : PreparedMotion::DirectTarget));
  h.set_tick_mode(mode);
  std::array<FrameAnchor, n> starts{};
  if constexpr (linked) starts={{{0,0,0},{-126,0,0},{-234,0,0},{63,0,0},{54,0,0}}};
  else starts={{{0,0,0},{3,0,0},{-9,0,0},{9,0,0}}};
  std::array<PlacementIntrinsic, n> bodies{};
  std::array<LiveRefreshNode, 4> nodes{};
  std::array<LiveRefreshContribution, n> shares{};
  std::vector<UpdateCommand> commands(2*n+4);
  for (int i = 0; i < n; ++i) {
    commands[i].operation = UpdateOp::DefineParticle;
    commands[i].address = i;
    commands[i].exact_mass = 2;
    bodies[i] = {std::size_t(i), std::size_t(i), 2, 0, {}};
  }
  for (int i = 0; i < n; ++i) {
    const int body = linked && i==1 ? 4 : i-int(linked && i>1);
    const int field = body==4 ? P : body;
    auto &edge = commands[n+4+i];
    edge.operation = UpdateOp::InsertParticipation;
    edge.first = UpdateRef::pending(body);
    edge.second = UpdateRef::pending(n+field);
    edge.position = i;
    edge.exact_count = 2;
    edge.share = 1;
    shares[i] = {edge.first, {}, n+4+i};
  }
  for (int i = 0; i < 4; ++i) {
    commands[n+i].operation = UpdateOp::DefineField;
    commands[n+i].address = i;
    auto &node = nodes[i];
    node.field_command = n+i;
    node.comparison = i+1;
    node.cohort_begin = i+int(linked && i>0);
    node.cohort_count = 1+int(linked && i==P);
    if (linked && i==P) node.contact_span=18;
    node.retained_fraction_bits = 23;
    node.calculation = node.storage = Real::F32;
  }
  const LiveRefreshOrganizer organizer{C, UpdateRef::pending(P), 2, true};
  const LiveRefreshFrame frame{C, C+int(linked)};
  const LiveRefreshRecipient recipients[] = {
      {G, UpdateRef::pending(C), 2}, {T, UpdateRef::pending(P), 2}, {T, UpdateRef::pending(G), 2}};
  const LiveRefreshSpec hierarchy{nodes.data(), nodes.size(), nullptr, 0, shares.data(), shares.size(),
                                  false, &organizer, 1, &frame, 1, recipients, 3};
  const auto opened = testing::TickExecutionAccess::admit(h, commands, bodies, starts, hierarchy, true);
  if (opened.status!=UpdateStatus::Ok)
    throw std::runtime_error("self expiration admission failed, status " + std::to_string(int(opened.status)) +
                             ", budget " + budget_name(opened.failure.budget));
  check(opened.responses == 8+linked, "self expiration response count changed");
  std::array<int, n> records{};
  for (const auto &handle : h.prepared_storage().particle_headers)
    if (handle.record >= 0) records.at(handle.address) = handle.record;

  ExpirationTrace trace{};
  const std::array<double, 3> expected_self{0, linked ? -36. : -6., 0};
  const std::array<double, 3> expected_target{linked ? 63. : 9., linked ? 36. : 6., linked ? 36. : 6.};
  for (std::size_t step = 0; step < trace.size(); ++step) {
    const auto &inputs = h.inspect_live_responses(UINT64_MAX);
    check(inputs.status == CascadeStatus::Ok, "missing expiration inputs");
    int local = 0, self = 0, context = 0;
    for (std::size_t i = 0; i < inputs.responses; ++i) {
      if (inputs.identities[i] != records[P]) continue;
      check(inputs.fractions[i] == 2 && inputs.fractions[inputs.capacity+i] == 2,
            "unexpected organizer weight during cancellation");
      const auto kind = LiveResponseKind(inputs.identities[3*inputs.capacity+i]);
      if (kind == LiveResponseKind::Local && inputs.values[i] == (linked && step==0 ? 18 : 0)) ++local;
      if (kind == LiveResponseKind::PreferredPoint && inputs.values[i] == expected_self[step]) ++self;
      if (kind == LiveResponseKind::ContextualTarget && inputs.values[i] == expected_target[step]) ++context;
    }
    check(local == 1 && self == 1 && context == 1, "unexpected offsets before organizer tick");
    const auto tick = h.tick_prepared(opened.generation, {});
    check(tick.status == TickStatus::Ok && tick.completed_ticks == step+1 && tick.positions &&
              !tick.positions->invalid, "self expiration tick failed");
    h.inspect_prepared();
    auto &x = trace[step];
    if (linked) check(h.supplied_position(0,records[4])==45,"link endpoint left contact early");
    for (std::size_t i = 0; i < x.size(); ++i)
      x[i] = h.supplied_position(0, records[i]);
    std::cout << "expiration_mode=" << (mode == TickMode::Selective ? "selective" : "all_loaded")
              << " tick=" << step+1 << " x=(" << x[P] << ',' << x[C] << ',' << x[G] << ',' << x[T] << ")\n";
  }
  return trace;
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
  const bool sparse = mode == Control::SparseSelf;
  const bool member_self = mode == Control::MemberSelf || sparse;
  const int fields = sparse ? 3 : contextual ? 4 : 2;
  Harness h(runtime, capacity(fields, framed && !allocation, allocation ? 2263 : 5));
  std::vector<UpdateCommand> commands(4 + fields);
  std::array<PlacementIntrinsic, 4> bodies;
  double component = sleeping ? 0 : 2;
  if (mode == Control::Rounding) component = std::nextafter(2.f, 3.f);
  const std::array<FrameAnchor, 4> starts{{{member_self ? component : -component, 0, 0}, {component, 0, 0},
                                            {sparse ? enclosure : 0, 0, 0},
                                            {sparse ? component : 2 * enclosure, 0, 0}}};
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
  if (!sparse) give_share(anchor, enclosing_field, 0, 2);
  const auto context_begin = shares.size();
  if (sparse) {
    give_share(left_member, 2, 0, 2);
    give_share(anchor, 2, 0, 2);
  }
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
    nodes[i].cohort_count = sparse ? 2 : 1;
  }
  std::array<LiveRefreshOrganizer, 2> bindings{{
      {member_field, UpdateRef::pending(organizer), 2, member_self},
      {enclosing_field, UpdateRef::pending(left_member), 2}}};
  const std::array<LiveRefreshFrame, 3> frames{{
      nested ? LiveRefreshFrame{enclosing_field, member_shares} : LiveRefreshFrame{member_field, 0},
      {member_field, member_shares - 1}, {member_field, split ? 1u : 0u}}};
  const LiveRefreshRecipient extra{enclosing_field, UpdateRef::pending(anchor), 2};
  const LiveRefreshSpec hierarchy{nodes.data(), nodes.size(), nullptr, 0, shares.data(), shares.size(),
                                  false, bindings.data(), nested ? 2u : 1u,
                                  frames.data(), framed && !allocation ? (split ? 3u : 2u) : 0u,
                                  sparse ? &extra : nullptr, sparse ? 1u : 0u};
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
  check(opened.responses == shares.size() + hierarchy.organizer_count + hierarchy.recipient_count,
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
    const auto word = sizeof(int);
    check(zero == std::array<std::size_t, 2>{2 * word, 2 * word} &&
              links == std::array<std::size_t, 2>{18 * word, 10 * word},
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
      const auto expected_mass = sparse ? (field == enclosing_field ? 2 : 4) : (field < 2 ? 4 : 2);
      check(packets.slots32[(selected + 3) * pitch + slot] == expected_mass,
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
    const bool eligible = !sparse || kind == LiveResponseKind::PreferredPoint;
    check(inputs.fractions[i] == 2 && inputs.fractions[inputs.capacity + i] == 2 &&
        inputs.values[8 * inputs.capacity + i] == eligible, "organizer input has the wrong weight or eligibility");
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
  check(trace.front().positions == starts && trace.front().centres[member_field][0] == (member_self ? 2 : 0) &&
        trace.front().centres[enclosing_field][0] == enclosure, "unexpected initial centres or positions");
  if (sparse) {
    // Only the anchor moves at first. Its field wakes the left member while
    // the organizer and right member sleep. Growth gives fresh tick scratch.
    const auto first = advance(opened.generation, 1);
    check(first.positions[anchor][0] == 3 && first.centres[2][0] == 2.5,
          "the context field did not wake the left member");
    auto grown = testing::TickExecutionAccess::grow(h, capacity(fields, true, 6,
        storage.capacity.limits()[Budget::ScratchBytes]));
    const auto tick = grown->tick_prepared(opened.generation, {});
    check(tick.status == TickStatus::Ok && tick.completed_ticks == 2 && tick.positions,
          "partly sleeping cohort failed to tick after growth");
    auto evaluated = testing::TickExecutionAccess::evaluated(*grown, *tick.positions);
    std::sort(evaluated.begin(), evaluated.end());
    std::vector<int> expected{records[left_member], records[anchor]};
    std::sort(expected.begin(), expected.end());
    check(evaluated == expected, "sparse control evaluated a sleeping body");
    const auto &response = grown->inspect_live_responses(UINT64_MAX);
    check(response.status == CascadeStatus::Ok, "missing sparse self readback");
    for (std::size_t i = 0; i < response.responses; ++i) {
      if (LiveResponseKind(response.identities[3 * response.capacity + i]) != LiveResponseKind::PreferredPoint)
        continue;
      check(response.identities[i] == records[organizer] && response.values[i] == 0.125,
            "the member displacement lost the sleeping organizer or sibling after growth");
      return {first};
    }
    throw std::runtime_error("missing sparse organizer response");
  }
  if (member_self) {
    for (const auto x : {4., 5., 5.25}) {
      const auto &response = h.inspect_live_responses(UINT64_MAX);
      check(response.status == CascadeStatus::Ok, "could not observe the held member input");
      for (std::size_t i = 0; i < response.responses; ++i)
        if (LiveResponseKind(response.identities[3 * response.capacity + i]) == LiveResponseKind::PreferredPoint)
          check(response.values[i] == 0., "unchanged local barycentre supplied a nonzero displacement");
      const auto next = advance(opened.generation, trace.size());
      check(next.positions[organizer] == FrameAnchor{x, 0, 0} &&
                next.positions[left_member] == FrameAnchor{x+2, 0, 0} &&
                next.positions[right_member] == FrameAnchor{x+2, 0, 0} &&
                next.centres[member_field] == FrameAnchor{x+2, 0, 0},
            "the rigid member cohort fed an absolute point into the organizer's average");
      std::cout << "member_self_tick=" << trace.size() << " organizer_x=" << x
                << " member_local_x=2 self_offset=0 self_weight=2 divisor=4\n";
      trace.push_back(next);
    }
    return trace;
  }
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
}  // namespace

int main(int argc, char **argv) {
  try {
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    const bool linked_only = argc >= 2 && std::string_view(argv[1]) == "--linked-expiration";
    const int backend = linked_only ? 2 : 1;
    settings.cuda = argc == backend+1 && std::string_view(argv[backend]) == "--cuda";
    check(argc == backend || settings.cuda, "expected [--linked-expiration] [--cuda]");
    engine::Runtime runtime(settings);
    check(runtime.on_cuda() == settings.cuda, "requested native backend is unavailable");
    if (linked_only) {
      const auto linked = self_expiration<true>(runtime, TickMode::AllLoaded);
      check(linked == ExpirationTrace{{{27,-135,-135,63},{27,-135,-69,63},{39,-101,-25,63}}},
            "unexpected linked cancellation trajectory");
      check(self_expiration<true>(runtime, TickMode::Selective) == linked,
            "a stationary link masked an expired self input");
      return 0;
    }
    const auto reference = self_expiration(runtime, TickMode::AllLoaded);
    check(reference == ExpirationTrace{{{3, 0, 0, 9}, {3, 0, 4.5, 9}, {5, 4.25, 6.75, 9}}},
          "unexpected all-loaded cancellation trajectory");
    check(self_expiration(runtime, TickMode::Selective) == reference,
          "selective execution missed the expiration of a cancelling self input");
    control(runtime, Control::SparseSelf, 4);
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
    control(runtime, Control::MemberSelf, 8);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
