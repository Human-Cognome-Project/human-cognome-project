#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "engine/device.h"
#include "engine/transfer.h"
#include "field/cascade_source.h"
#include "field/centroid_math.h"
#include "field/field.h"
#include "field/prepared_storage.h"
#include "json.hpp"
#include "pair_targets.h"

namespace field::testing {
struct TickExecutionAccess {
  static UpdateResult admit(Harness &h, const std::vector<UpdateCommand> &commands,
      const std::vector<PlacementIntrinsic> &bodies, const std::vector<FrameAnchor> &starts,
      const LiveRefreshSpec &spec, bool opening = true) {
    return h.stage_current_admission(h.prepared_storage().generation, commands.data(), commands.size(),
        bodies.data(), bodies.size(), spec, UINT64_MAX, 1, UINT64_MAX, true, opening,
        nullptr, 0, nullptr, 0, nullptr, 0, starts.data());
  }
};
}

namespace {
using namespace field;
using Json = nlohmann::json;
using Point = FrameAnchor;
using Positions = std::vector<Point>;
using Masses = std::vector<std::uint64_t>;
using Link = std::array<int, 2>;
using Links = std::vector<Link>;
using FP32 = std::array<float, 3>;
constexpr double radius = 1;
constexpr double span = 2 * radius;

void check(bool valid, const char *reason) {
  if (!valid) throw std::runtime_error(reason);
}

Point difference(const Point &a, const Point &b) {
  return {a[0]-b[0], a[1]-b[1], a[2]-b[2]};
}

double length(const Point &p) { return std::hypot(p[0], p[1], p[2]); }

Point barycentre(const Positions &points, const Masses &masses) {
  Point sum{};
  std::uint64_t total = 0;
  for (std::size_t i = 0; i < points.size(); ++i) {
    total += masses.at(i);
    for (int k = 0; k < 3; ++k) sum[k] += masses[i] * points[i][k];
  }
  for (auto &v : sum) v /= double(total);
  return sum;
}

Json shape(const Positions &positions) {
  Json gaps = Json::array();
  for (std::size_t i = 0; i + 1 < positions.size(); ++i)
    gaps.push_back(length(difference(positions[i+1], positions[i])) - span);
  Json result{{"gaps", gaps}};
  if (positions.size() == 3) {
    const auto a = difference(positions[0], positions[1]);
    const auto b = difference(positions[2], positions[1]);
    const Point cross{a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]};
    const double dot = a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
    result["middle_angle_degrees"] = std::atan2(length(cross), dot) * (180 / std::acos(-1.0));
    result["outer_gap"] = length(difference(positions[2], positions[0])) - span;
  }
  return result;
}

struct Average {
  Point requested;
  Positions level_targets;
  std::size_t contributions;
};

Average average(const Point &current, const Positions &whole,
                const std::vector<Positions> &parent_levels = {}) {
  Point displacement{};
  Average result{current, {}, 1 + whole.size() + parent_levels.size()};
  for (const auto &target : whole)
    for (int axis = 0; axis < 3; ++axis) displacement[axis] += target[axis] - current[axis];
  for (const auto &level : parent_levels) {
    Point sum{};
    for (const auto &partial : level)
      for (int axis = 0; axis < 3; ++axis) sum[axis] += partial[axis];
    auto target = current;
    for (int axis = 0; axis < 3; ++axis) {
      target[axis] += sum[axis];
      displacement[axis] += sum[axis];
    }
    result.level_targets.push_back(target);
  }
  for (int axis = 0; axis < 3; ++axis)
    result.requested[axis] += displacement[axis] / result.contributions;
  return result;
}

Json contact_reference(const Positions &start, const Masses &masses, const Links &links) {
  Json pairs = Json::array(), receivers = Json::array();
  std::vector<Positions> targets(start.size());
  for (const auto &[a,b] : links) {
    const auto ma = masses.at(a), mb = masses.at(b), total = ma + mb;
    const auto delta = difference(start.at(b), start.at(a));
    const double distance = length(delta);
    check(distance > 0, "the contact reference requires a defined approach axis");
    Point centre{}, ta{}, tb{};
    for (int axis = 0; axis < 3; ++axis) {
      const double u = delta[axis] / distance;
      centre[axis] = start[a][axis] + (double(mb) / total) * delta[axis];
      ta[axis] = start[a][axis] + (double(mb) / total) * (distance-span) * u;
      tb[axis] = start[b][axis] - (double(ma) / total) * (distance-span) * u;
    }
    check(std::abs(length(difference(tb,ta)) - span) < 1e-12, "raw pair targets missed contact");
    check(length(difference(barycentre({ta,tb},{ma,mb}),centre)) < 1e-12,
        "raw pair targets moved the barycentre");
    targets[a].push_back(ta);
    targets[b].push_back(tb);
    pairs.push_back({{"slots",{a,b}}, {"masses",{ma,mb}}, {"radii",{radius,radius}},
        {"span",span}, {"centre",centre}, {"initial_gap",distance-span}, {"targets",{ta,tb}}});
  }
  auto request = start;
  for (std::size_t i = 0; i < start.size(); ++i) {
    const auto combined = average(start[i], targets[i]);
    request[i] = combined.requested;
    receivers.push_back({{"slot",i}, {"self",start[i]}, {"self_mass",masses[i]},
        {"whole_targets",targets[i]}, {"parent_level_targets",combined.level_targets},
        {"contributions",combined.contributions}, {"denominator_mass",masses[i]*combined.contributions},
        {"requested",request[i]}});
  }
  bool fits = true;
  for (std::size_t a = 0; a < request.size(); ++a)
    for (std::size_t b = a + 1; b < request.size(); ++b)
      fits &= length(difference(request[a], request[b])) >= span;
  return {{"pairs",pairs}, {"receivers",receivers}, {"requested",request},
      {"requested_shape",shape(request)}, {"barycentre",barycentre(request,masses)},
      {"occupancy",fits ? "clear" : "resolution_required"},
      {"accepted",fits ? Json(request) : Json(nullptr)},
      {"occupancy_offsets",fits ? Json(Positions(request.size())) : Json(nullptr)},
      {"fallback_count",fits ? Json(0) : Json(nullptr)}};
}

struct NativeField {
  std::vector<int> sources;
  int preferred_recipient{-1};
  float contact_span{};
};

PreparedCapacity capacity(engine::Runtime &runtime, int bodies, const std::vector<NativeField> &declarations,
                          PreparedMotion motion) {
  BudgetDemand limits;
  const int fields = declarations.size();
  std::uint64_t source_rows = 0, preferred_rows = 0;
  for (const auto &field : declarations) {
    source_rows += field.sources.size();
    preferred_rows += field.preferred_recipient >= 0;
  }
  const auto edges = std::max<std::uint64_t>(2 * fields, source_rows);
  limits[Budget::Potential] = limits[Budget::Particles] = bodies;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = edges;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] =
      std::max(edges, source_rows + preferred_rows);
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::References] = 16 * (bodies + fields + edges);
  limits[Budget::Batch] = limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] =
      bodies + fields + edges;
  limits[Budget::PlacementWork] = limits[Budget::TickWork] = limits[Budget::CascadeWork] = 1 << 20;
  constexpr auto hierarchy = PreparedHierarchyMode::IndependentFields;
  const auto profile = NumericalProfile::retained();
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, runtime.on_cuda(), profile, hierarchy, motion, true) + 32 * 1024 * 1024;
  return PreparedCapacity(limits, profile, hierarchy, motion, true);
}

float retained(float value) {
  std::uint32_t bits;
  std::memcpy(&bits, &value, sizeof(bits));
  bits = (bits + ((bits >> 1) & 1U)) & 0xfffffffeU;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

struct CentrePacket {
  Point xyz;
  double mass;
};

CentrePacket centre_packet(const LiveHierarchyInspection &tree, std::size_t node) {
  std::array<double,4> values{};
  for (std::size_t k = 0; k < values.size(); ++k)
    values[k] = tree.slots32.at((4 * tree.selectors.at(node) + k) * tree.nodes.size() + node);
  return {{values[0],values[1],values[2]},values[3]};
}

class RetainedPlacement {
 public:
  RetainedPlacement(engine::Runtime &, const Positions &, Masses,
                    const std::vector<double> &, std::vector<NativeField>,
                    PreparedMotion = PreparedMotion::DirectTarget, TickMode = TickMode::AllLoaded,
                    int spare_particles = 0);
  Positions read_positions();
  CentrePacket observe_single_centre();
  const Point &local_origin() const { return harness_.frame_anchor(); }
  std::uint64_t completed_tick() const { return completed_ticks_; }
  void replace_preferred_source(std::size_t field, const Point &target);
  Json advance();

 private:
  Harness harness_;
  Masses masses_;
  std::vector<NativeField> fields_;
  std::vector<LiveRefreshNode> nodes_;
  std::vector<int> records_;
  bool physical_neighbours_;
  std::uint64_t generation_{}, completed_ticks_{}, expected_rows_{};
};

RetainedPlacement::RetainedPlacement(engine::Runtime &runtime, const Positions &start,
    Masses masses, const std::vector<double> &radii, std::vector<NativeField> fields,
    PreparedMotion motion, TickMode tick_mode, int spare_particles)
    : harness_(runtime, capacity(runtime, start.size() + spare_particles, fields, motion)),
      masses_(std::move(masses)), fields_(std::move(fields)), nodes_(fields_.size()),
      records_(start.size(),-1),
      physical_neighbours_(motion == PreparedMotion::PhysicalNeighbourTargets) {
  harness_.set_tick_mode(tick_mode);
  const int count = start.size();
  std::vector<PlacementIntrinsic> intrinsics(count);
  std::vector<UpdateCommand> commands(count + fields_.size());
  std::vector<LiveRefreshContribution> sources;
  std::vector<LiveRefreshOrganizer> preferred;
  for (int i = 0; i < count; ++i) {
    commands[i].operation = UpdateOp::DefineParticle;
    commands[i].address = i;
    commands[i].exact_mass = masses_.at(i);
    intrinsics[i] = {std::uint64_t(i), std::uint64_t(i), double(masses_[i]), radii.at(i), {}};
  }
  for (std::size_t f = 0; f < fields_.size(); ++f) {
    commands[count+f].operation = UpdateOp::DefineField;
    commands[count+f].address = f;
    auto &node = nodes_[f];
    node.field_command = count+f;
    node.comparison = f+1;
    node.calculation = node.storage = engine::numeric::Real::F32;
    node.retained_fraction_bits = 23;
    node.cohort_begin = sources.size();
    const auto &field = fields_[f];
    node.cohort_count = field.sources.size();
    node.contact_span = field.contact_span;
    for (int body : field.sources) {
      const int action = commands.size();
      auto &edge = commands.emplace_back();
      edge.operation = UpdateOp::InsertParticipation;
      edge.first = UpdateRef::pending(body);
      edge.second = UpdateRef::pending(count+f);
      edge.position = sources.size();
      edge.ordinal = body;
      edge.exact_count = masses_.at(body);
      edge.share = 1;
      sources.push_back({edge.first, {}, action});
    }
    const auto recipient = field.preferred_recipient;
    if (recipient >= 0)
      preferred.push_back({f,UpdateRef::pending(recipient),masses_.at(recipient)});
  }
  const LiveRefreshSpec spec{nodes_.data(), nodes_.size(), nullptr, 0, sources.data(), sources.size(),
                              false, preferred.data(), preferred.size()};
  const auto opened = testing::TickExecutionAccess::admit(harness_, commands, intrinsics, start, spec);
  if (opened.status != UpdateStatus::Ok)
    throw std::runtime_error("retained study admission refused, status " +
        std::to_string(int(opened.status)) + ", budget " + budget_name(opened.failure.budget));
  generation_ = opened.generation;
  expected_rows_ = sources.size() + preferred.size();
  for (const auto &body : harness_.prepared_storage().particle_headers)
    if (body.record >= 0) records_.at(body.address) = body.record;
  check(read_positions() == start, "retained admission changed the supplied pose");
}

Positions RetainedPlacement::read_positions() {
  harness_.inspect_prepared();
  Positions out(records_.size());
  for (std::size_t i = 0; i < records_.size(); ++i)
    for (int axis = 0; axis < 3; ++axis) out[i][axis] = harness_.supplied_position(axis, records_[i]);
  return out;
}

CentrePacket RetainedPlacement::observe_single_centre() {
  const auto &tree = harness_.inspect_live_hierarchy();
  check(tree.node_count == 1 && harness_.frame_anchor() == Point{},
      "a member snapshot requires a single native field in its fixed local frame");
  return centre_packet(tree,tree.order.at(0));
}

void RetainedPlacement::replace_preferred_source(std::size_t field_index, const Point &target) {
  const auto &field = fields_.at(field_index);
  const int spare_address = records_.size();
  check(field.preferred_recipient >= 0 && field.sources.size() == 1 &&
            harness_.particle_capacity() == spare_address + 1,
        "the point carrier needs a preferred singleton and one spare claim");
  const int slot = field.sources.front();
  auto expected = read_positions();
  expected.at(slot) = target;
  const auto &storage = harness_.prepared_storage();
  const auto old = storage.particle_headers.at(records_.at(slot));
  const int receiver_record = records_.at(field.preferred_recipient);
  const auto receiver = storage.particle_headers.at(receiver_record);
  const auto row = nodes_.at(field_index).cohort_begin;
  const auto &edge = storage.edges.at(row);
  check(edge.first.record == old.record, "point carrier is not the committed preferred source");

  std::vector<UpdateCommand> edit(3);
  edit[0].operation = UpdateOp::DefineParticle;
  edit[0].address = old.address == slot ? spare_address : slot;
  edit[0].exact_mass = masses_.at(slot);
  edit[1].operation = UpdateOp::RetireParticle;
  edit[1].first = UpdateRef::existing(old);
  edit[2].operation = UpdateOp::ReplaceParticipation;
  edit[2].first = UpdateRef::pending(0);
  edit[2].second = UpdateRef::existing(edge.second);
  edit[2].row = row;
  edit[2].generation = generation_;
  edit[2].ordinal = edge.ordinal;
  edit[2].exact_count = storage.source_counts.at(row);
  edit[2].share = edge.share;

  const auto count = storage.live.edges;
  std::vector<LiveRefreshContribution> sources(count);
  for (std::size_t i = 0; i < count; ++i)
    sources[i] = {UpdateRef::existing(storage.edges[i].first),
                  {generation_,i,storage.edges[i].ordinal}, -1};
  sources[row] = {edit[2].first, {}, 2};
  std::vector<LiveRefreshOrganizer> preferred;
  for (std::size_t i = 0; i < nodes_.size(); ++i) {
    auto &node = nodes_[i];
    node.field = storage.edges.at(node.cohort_begin).second;
    node.field_command = -1;
    const int recipient = fields_[i].preferred_recipient;
    if (recipient >= 0)
      preferred.push_back({i,UpdateRef::existing(storage.particle_headers.at(records_.at(recipient))),
                           masses_.at(recipient)});
  }
  const LiveRefreshSpec spec{nodes_.data(), nodes_.size(), nullptr, 0, sources.data(), sources.size(),
                              false, preferred.data(), preferred.size()};
  const auto changed = testing::TickExecutionAccess::admit(
      harness_, edit, {{0,0,double(masses_.at(slot)),0,{}}}, {target}, spec, false);
  if (changed.status != UpdateStatus::Ok)
    throw std::runtime_error("point carrier refresh refused, status " +
        std::to_string(int(changed.status)) + ", budget " + budget_name(changed.failure.budget));
  generation_ = changed.generation;
  records_.at(slot) = -1;
  for (const auto &body : storage.particle_headers)
    if (body.record >= 0 && body.address == edit[0].address) records_.at(slot) = body.record;
  check(records_.at(slot) >= 0 && detail::same_handle(storage.particle_headers.at(receiver_record),receiver) &&
            read_positions() == expected && storage.completed_ticks == completed_ticks_,
        "point carrier refresh lost a claim, changed a surviving pose or changed tick provenance");
}

Json RetainedPlacement::advance() {
  const auto start = read_positions();
  const auto &tree = harness_.inspect_live_hierarchy();
  std::vector<int> comparisons;
  std::vector<Point> centres;
  for (std::size_t node = 0; node < tree.nodes.size(); ++node) {
    comparisons.push_back(int(tree.nodes[node].comparison)-1);
    centres.push_back(centre_packet(tree,node).xyz);
  }
  const auto &rows = harness_.inspect_live_responses(UINT64_MAX);
  check(rows.status == CascadeStatus::Ok && rows.responses == expected_rows_,
      "retained native response readback has the wrong count");
  const auto count = start.size();
  std::vector<std::uint64_t> weights(count);
  std::vector<FP32> sums(count);
  Json ledger = Json::array();
  for (std::size_t i = 0; i < rows.responses; ++i) {
    const auto record = std::find(records_.begin(), records_.end(), rows.identities[i]);
    check(record != records_.end(), "retained response addressed an unknown particle claim");
    const int body = record - records_.begin();
    const int node = rows.identities[rows.capacity+i];
    const int comparison = comparisons.at(node);
    const auto &field = fields_.at(comparison);
    const bool preferred = body == field.preferred_recipient;
    const auto kind = preferred ? LiveResponseKind::PreferredPoint : LiveResponseKind::Local;
    check(rows.identities[3 * rows.capacity+i] == int(kind) &&
        (preferred || std::find(field.sources.begin(),field.sources.end(),body)!=field.sources.end()),
        "a retained response did not match its declared binding");
    std::uint64_t inclusive_mass = 0;
    for (const int member : field.sources) inclusive_mass += masses_.at(member);
    const auto weight = rows.fractions[i];
    const auto source_mass = rows.values[7 * rows.capacity+i];
    check(weight == masses_.at(body) && rows.fractions[rows.capacity+i] == masses_.at(body) &&
        source_mass == double(inclusive_mass), "retained native row lost exact masses");
    weights[body] += weight;
    FP32 delta{};
    auto target = centres.at(node);
    if (physical_neighbours_)
      check(rows.values[9 * rows.capacity+i] == 1, "the native physical target lacked a defined axis");
    for (int k = 0; k < 3; ++k) {
      if (physical_neighbours_) target[k] = rows.values[(10+k) * rows.capacity+i];
      delta[k] = rows.values[k * rows.capacity+i];
      check(start[body][k] == rows.values[(3+k) * rows.capacity+i], "retained packet read a different pose");
      check(delta[k] == float(target[k])-float(start[body][k]),
          "retained row differs from its selected native target");
      sums[body][k] += float(weight) * delta[k];
    }
    ledger.push_back({{"slot",body}, {"comparison",comparison}, {"link",field.sources},
        {"level",0}, {"receiving_weight",weight},
        {"inclusive_mass",source_mass}, {"target",target}, {"offset",delta}});
  }
  Parameters64 parameters;
  parameters.dt = 1e-6;
  const auto frame = rows.frame_anchor;
  const auto tick = harness_.tick_prepared(generation_, parameters);
  check(tick.status == TickStatus::Ok && tick.completed_ticks == ++completed_ticks_, "retained tick was refused");
  const auto published = read_positions();
  Positions request = start, rounded = start, occupancy_offsets(count);
  for (std::size_t i = 0; i < count; ++i) {
    if (physical_neighbours_) weights[i] += masses_[i];
    for (int k = 0; k < 3; ++k) {
      const float value = float(start[i][k]) + sums[i][k] / float(weights[i]);
      request[i][k] = value;
      rounded[i][k] = retained(value);
      check(rounded[i][k] == published[i][k], "reconstructed FP32 request did not reproduce native publication");
      occupancy_offsets[i][k] = published[i][k] - rounded[i][k];
    }
  }
  return {{"start",start}, {"frame_anchor",frame}, {"receiving_rows",ledger}, {"denominators",weights},
      {"requested_from_readback",request}, {"rounded_request_from_readback",rounded},
      {"native_records",records_}, {"published",published}, {"occupancy_offsets",occupancy_offsets}};
}

Json native_tick(engine::Runtime &runtime, const Positions &start, const Masses &masses,
                 const Links &links) {
  std::vector<NativeField> fields;
  for (const auto &[a,b] : links) fields.push_back({{a,b}});
  RetainedPlacement study(runtime,start,masses,std::vector<double>(start.size(),radius),std::move(fields));
  auto trace = study.advance();
  trace.erase("start");
  const auto published = trace.at("published").get<Positions>();
  trace["profile"] = "retained_fp32_direct_centre_targets";
  trace["self_rows"] = 0;
  trace["published_shape"] = shape(published);
  trace["published_barycentre"] = barycentre(published,masses);
  trace["stop"] = "one_tick_complete";
  return trace;
}

Json native_pair(engine::Runtime &runtime, direct_placement::PairTargets &form_targets,
                 const direct_placement::PairPose &initial, const direct_placement::PairMasses &pair_masses) {
  const direct_placement::PairRadii radii{float(radius),float(radius)};
  const Masses masses{pair_masses[0],pair_masses[1]};
  const auto bound = form_targets.evaluate(initial,pair_masses,radii);
  // Radius-zero carriers feed the two preferred packets in this calibration.
  // Each real receiver also reads its own singleton as one full-mass self row.
  RetainedPlacement study(runtime,{initial[0],initial[1],bound[0],bound[1]},
      {masses[0],masses[1],1,1},{radii[0],radii[1],0,0},
      {{{0}},{{1}},{{2},0},{{3},1}});

  auto start = initial;
  Json observations = Json::array();
  const Point origin = barycentre({start[0],start[1]},masses);
  for (int tick = 1; tick <= 2; ++tick) {
    const auto raw = tick == 1 ? bound : form_targets.evaluate(start,pair_masses,radii);
    check(raw == bound, "the calibration's contact targets changed across ticks");
    const auto trace = study.advance();
    const auto physical = [&](const char *column) {
      return Positions{trace.at(column).at(0).get<Point>(),trace.at(column).at(1).get<Point>()};
    };
    const auto prior = physical("start");
    const auto requested = physical("requested_from_readback");
    const auto published = physical("published");
    const auto geometric = contact_reference(prior,masses,{{0,1}});
    const Positions raw_positions{raw[0],raw[1]};
    check(prior == Positions{start[0],start[1]} && geometric.at("pairs").at(0).at("targets") == raw_positions,
        "native contact targets disagree with the start and direct placement equations");
    check(geometric.at("requested") == requested && requested == published,
        "the retained self average differs from the binary reference");
    const auto denominator = trace.at("denominators").get<Masses>();
    const auto &after = trace.at("published");
    check(after.at(2) == raw[0] && after.at(3) == raw[1], "the point carriers changed the supplied targets");

    std::array<Json,4> ledger;
    for (auto row : trace.at("receiving_rows")) {
      const auto slot = row.at("slot").get<std::size_t>();
      if (slot >= start.size()) continue;
      const auto field = row.at("comparison").get<std::size_t>();
      const bool self = field < start.size();
      check(field == slot + (self ? 0 : start.size()) &&
          row.at("target") == (self ? prior.at(slot) : raw.at(slot)),
          "a physical receiver read a different self or contact target");
      auto &entry = ledger[2 * slot + (self ? 0 : 1)];
      check(entry.is_null(), "a native receiver read the same contribution twice");
      row["role"] = self ? "self" : "contact_target";
      entry = std::move(row);
    }
    for (std::size_t slot = 0; slot < start.size(); ++slot)
      check(!ledger[2 * slot].is_null() && !ledger[2 * slot+1].is_null() &&
          denominator[slot] == 2 * masses[slot],
          "a physical receiver must average one full self and one full contact target");

    const double start_gap = length(difference(prior[1],prior[0])) - span;
    const double raw_gap = length(difference(raw[1],raw[0])) - span;
    const double requested_gap = length(difference(requested[1],requested[0])) - span;
    const double published_gap = length(difference(published[1],published[0])) - span;
    const auto target_centre = barycentre(raw_positions,masses);
    const auto published_centre = barycentre(published,masses);
    check(raw_gap == 0 && published_gap == start_gap / 2 &&
        target_centre == origin && published_centre == origin,
        "the native pair changed contact or barycentre in the calibration");
    observations.push_back({{"tick",tick}, {"start",prior}, {"raw_targets",raw_positions},
        {"requested_from_readback",requested}, {"published",published}, {"receiving_rows",ledger},
        {"denominator_mass",{denominator[0],denominator[1]}},
        {"start_gap",start_gap}, {"raw_target_gap",raw_gap}, {"requested_gap",requested_gap},
        {"published_gap",published_gap}, {"raw_target_barycentre",target_centre},
        {"published_barycentre",published_centre}, {"occupancy_offsets",physical("occupancy_offsets")}});
    start = {published[0],published[1]};
  }
  return {{"masses",pair_masses}, {"radii",radii}, {"ticks",observations},
      {"stop",{{"reason","scripted_tick_limit"},{"tick",2}}}};
}

const Masses neighbour_masses{2,2,2};
const Links neighbour_links{{0,1},{1,2}};

RetainedPlacement make_neighbour_chain(engine::Runtime &runtime, TickMode mode) {
  const Positions initial{{-3,0,0},{-1,0,0},{4,0,0}};
  const std::vector<double> radii(neighbour_masses.size(), radius);
  std::vector<NativeField> fields;
  for (const auto &[a,b] : neighbour_links)
    fields.push_back({{a,b}, -1, float(radii[a] + radii[b])});
  return RetainedPlacement(runtime, initial, neighbour_masses, radii, std::move(fields),
                           PreparedMotion::PhysicalNeighbourTargets, mode);
}

Json native_neighbours(engine::Runtime &runtime, TickMode mode) {
  auto study = make_neighbour_chain(runtime, mode);
  const auto &masses = neighbour_masses;
  const auto &links = neighbour_links;
  auto start = study.read_positions();
  Json ticks = Json::array();
  std::array<Positions,2> previous_targets;
  for (int tick = 1; tick <= 2; ++tick) {
    auto trace = study.advance();
    check(trace.at("start") == start, "a neighbour row did not use the published starting pose");
    const auto expected = contact_reference(start, masses, links);
    const auto request = trace.at("requested_from_readback").get<Positions>();
    const auto reference = expected.at("requested").get<Positions>();
    const auto published = trace.at("published").get<Positions>();
    check(trace.at("denominators") == Masses{4,6,4},
        "native neighbour fields did not share a single full self contribution per body");
    for (std::size_t slot = 0; slot < start.size(); ++slot)
      check(length(difference(request[slot],reference[slot])) < 2e-7,
          "native neighbour average differed from the position reference");
    auto &received = trace.at("receiving_rows");
    Json links_read = Json::array();
    for (std::size_t f = 0; f < links.size(); ++f) {
      Positions endpoints;
      for (int slot : links[f]) {
        const auto row = std::find_if(received.begin(), received.end(), [f,slot](const Json &value) {
          return value.at("comparison") == f && value.at("slot") == slot;
        });
        check(row != received.end(), "native neighbour field missed an endpoint");
        endpoints.push_back(row->at("target").get<Point>());
      }
      check(expected.at("pairs").at(f).at("targets") == endpoints,
          "a native neighbour field did not read the contact targets for this snapshot");
      check(tick == 1 || previous_targets[f] != endpoints, "the next tick read stale contact targets");
      previous_targets[f] = endpoints;
      links_read.push_back({{"slots",links[f]}, {"targets",endpoints}});
    }
    const auto gaps = shape(published).at("gaps");
    check(gaps.at(0).get<double>() >= 0 && gaps.at(1).get<double>() >= 0,
        "the chosen physical-neighbour witness did not clear its spans");
    // Present the native relationship rows by logical link and receiver.
    std::sort(received.begin(), received.end(), [](const Json &a, const Json &b) {
      return std::pair{a.at("comparison").get<int>(),a.at("slot").get<int>()} <
             std::pair{b.at("comparison").get<int>(),b.at("slot").get<int>()};
    });
    trace.erase("native_records");
    trace["tick"] = tick;
    trace["self_positions"] = start;
    trace["self_masses"] = masses;
    trace["physical_links"] = std::move(links_read);
    trace["start_gaps"] = shape(start).at("gaps");
    trace["published_gaps"] = gaps;
    trace["published_barycentre"] = barycentre(published,masses);
    ticks.push_back(std::move(trace));
    start = published;
  }
  return {{"masses",masses}, {"radii",std::vector<double>(masses.size(), radius)}, {"ticks",ticks},
      {"stop",{{"reason","scripted_tick_limit"},{"tick",2}}}};
}

struct MemberSample {
  FP32 before, after, displacement, self;
};

class LiveMemberTargets {
 public:
  explicit LiveMemberTargets(engine::Runtime &runtime)
      : input_(&runtime.program(),taichi::lang::PrimitiveType::f32,{7,3}),
        masses_(&runtime.program(),taichi::lang::PrimitiveType::u64,{3}),
        output_(&runtime.program(),taichi::lang::PrimitiveType::f32,{4,3}) {
    using namespace taichi::lang;
    IRBuilder b;
    const auto f = PrimitiveType::f32, u = PrimitiveType::u64;
    auto *positions = b.create_ndarray_arg_load({0},f,2,0);
    auto *masses = b.create_ndarray_arg_load({1},u,1,0);
    auto *out = b.create_ndarray_arg_load({2},f,2,0);
    const auto cell = [&](ArgLoadStmt *a, int row, int axis) {
      return b.create_external_ptr(a,{b.get_int32(row),b.get_int32(axis)});
    };
    std::array<Stmt *,3> weights{};
    Stmt *total = b.get_uint64(0);
    for (int member = 0; member < 3; ++member) {
      auto *mass = b.create_global_load(b.create_external_ptr(masses,{b.get_int32(member)}));
      total = b.create_add(total,mass);
      weights[member] = b.create_cast(mass,f);
    }
    auto *mass = b.create_cast(total,f);
    const auto centre = [&](int first, int axis) {
      auto *anchor = b.create_global_load(cell(positions,first,axis));
      Stmt *sum = b.get_float32(0);
      for (int member = 0; member < 3; ++member) {
        auto *value = b.create_global_load(cell(positions,first+member,axis));
        sum = b.create_add(sum,b.create_mul(weights[member],b.create_sub(value,anchor)));
      }
      return field::detail::centroid_coordinate(b,anchor,sum,mass,NumericalProfile::retained()).value;
    };
    for (int axis = 0; axis < 3; ++axis) {
      auto *before = centre(0,axis);
      auto *after = centre(3,axis);
      auto *start = b.create_global_load(cell(positions,6,axis));
      auto *displacement = b.create_sub(after,before);
      b.create_global_store(cell(out,0,axis),before);
      b.create_global_store(cell(out,1,axis),after);
      b.create_global_store(cell(out,2,axis),displacement);
      b.create_global_store(cell(out,3,axis),b.create_add(start,displacement));
    }
    using Arg = engine::Param;
    kernel_ = engine::CompiledKernel(runtime,"live_member_targets",b.extract_ir(),
        {Arg::array(f,2),Arg::array(u,1),Arg::array(f,2)},engine::MathMode::Strict);
    engine::upload(masses_,neighbour_masses.data(),3*sizeof(std::uint64_t));
  }

  MemberSample evaluate(const Positions &before, const Positions &after, const Point &start) {
    const auto coordinates = [](const Point &p) { return FP32{float(p[0]),float(p[1]),float(p[2])}; };
    std::array<FP32,7> positions{};
    for (std::size_t i = 0; i < 3; ++i) {
      positions[i] = coordinates(before.at(i));
      positions[3+i] = coordinates(after.at(i));
    }
    positions[6] = coordinates(start);
    engine::upload(input_,positions.data(),sizeof(positions));
    auto call = kernel_.invocation(true);
    auto &ctx = call.get();
    if (!ctx.prepared) {
      ctx.set_arg_ndarray({0},input_);
      ctx.set_arg_ndarray({1},masses_);
      ctx.set_arg_ndarray({2},output_);
    }
    kernel_.launch(ctx);
    std::array<FP32,4> observed{};
    engine::readback(output_,observed.data(),sizeof(observed));
    return {observed[0],observed[1],observed[2],observed[3]};
  }

 private:
  taichi::lang::Ndarray input_, masses_, output_;
  engine::CompiledKernel kernel_;
};

Json live_centroid_self(engine::Runtime &runtime) {
  constexpr int member_ticks = 2;
  constexpr std::array<double,3> reference_dx{-1.0/12,-5.0/144,0};
  auto child = make_neighbour_chain(runtime, TickMode::AllLoaded);
  LiveMemberTargets targets(runtime);
  const Point whole{6,0,0};
  Point start{4,0,0};
  RetainedPlacement enclosing(runtime,{start,start,whole},{6,1,1},{0,0,0},
      {{{1},0},{{2},0}},PreparedMotion::DirectTarget,TickMode::AllLoaded,1);
  auto previous = child.read_positions();
  Json ticks = Json::array();
  for (int tick = 1; tick <= member_ticks + 1; ++tick) {
    const auto previous_tick = child.completed_tick();
    Positions current;
    if (tick <= member_ticks) {
      const auto child_tick = child.advance();
      check(child_tick.at("start") == previous && child_tick.at("denominators") == Masses{4,6,4},
          "child tick did not use the prior accepted pose and two live links");
      current = child_tick.at("published").get<Positions>();
      check(child.completed_tick() == previous_tick + 1, "child publication repeated or skipped a tick");
    } else {
      current = child.read_positions();
      check(current == previous && child.completed_tick() == previous_tick,
          "held child changed without an accepted tick");
    }
    check(child.local_origin() == Point{}, "enclosing motion changed the child coordinate origin");
    const auto sample = targets.evaluate(previous,current,start);
    check(std::abs(sample.displacement[0] - reference_dx.at(tick-1)) < 5e-7,
        "this enclosing tick did not receive the expected child barycentre displacement");
    const auto exact_before = barycentre(previous,neighbour_masses);
    const auto exact_after = barycentre(current,neighbour_masses);
    for (int axis = 0; axis < 3; ++axis) {
      check(std::abs(sample.before[axis] - exact_before[axis]) < 5e-7 &&
                std::abs(sample.after[axis] - exact_after[axis]) < 5e-7 &&
                std::abs(sample.displacement[axis] - (exact_after[axis] - exact_before[axis])) < 5e-7,
            "native member centre or displacement differs from the accepted child geometry");
    }
    const Point self{sample.self[0],sample.self[1],sample.self[2]};
    if (tick > member_ticks)
      check(sample.displacement == FP32{} && self == start,
          "held members supplied a second displacement after the enclosing translation");

    enclosing.replace_preferred_source(0,self);
    const auto result = enclosing.advance();
    check(result.at("start").at(0) == start && enclosing.completed_tick() == std::uint64_t(tick) &&
              result.at("denominators").at(0) == 12,
          "enclosing tick lost its prior publication or changed its receiving mass");
    std::array<Json,2> rows;
    for (const auto &row : result.at("receiving_rows")) {
      if (row.at("slot") != 0) continue;
      auto &entry = rows.at(row.at("comparison").get<std::size_t>());
      check(entry.is_null() && row.at("receiving_weight") == 6,
          "enclosing self and whole contributions must occur once at full mass");
      entry = row;
    }
    check(rows[0].at("target") == self && rows[1].at("target") == whole,
        "enclosing tick read a stale self or whole target");
    rows[0]["role"] = "self";
    rows[1]["role"] = "whole";
    const auto published = result.at("published").at(0).get<Point>();
    check(published != start, "the enclosing centroid did not translate");
    ticks.push_back({{"enclosing_tick",enclosing.completed_tick()},
        {"child_tick_before",previous_tick}, {"child_tick_after",child.completed_tick()},
        {"member_positions_before",previous}, {"member_positions_after",current},
        {"member_centre_before",sample.before}, {"member_centre_after",sample.after},
        {"member_displacement_in_enclosing",sample.displacement}, {"child_local_origin",child.local_origin()},
        {"enclosing_start",start}, {"self_target",self}, {"whole_target",whole},
        {"native_receiving_rows",rows}, {"denominator_mass",12},
        {"enclosing_request",result.at("requested_from_readback").at(0)}, {"enclosing_published",published}});
    previous = std::move(current);
    start = published;
  }
  return {{"member_masses",neighbour_masses}, {"member_scale_in_enclosing",1}, {"ticks",ticks},
      {"child_stop",{{"reason","scripted_tick_limit"},{"tick",child.completed_tick()}}},
      {"enclosing_stop",{{"reason","scripted_tick_limit"},{"tick",enclosing.completed_tick()}}}};
}

struct SelfTarget {
  Point displacement;
  Point position;
};

class BoundarySelf {
 public:
  explicit BoundarySelf(engine::Runtime &runtime)
      : input_(&runtime.program(),taichi::lang::PrimitiveType::f32,{4,3}),
        output_(&runtime.program(),taichi::lang::PrimitiveType::f32,{2,3}) {
    using namespace taichi::lang;
    IRBuilder b;
    const auto f = PrimitiveType::f32;
    auto *input = b.create_ndarray_arg_load({0},f,2,0);
    auto *out = b.create_ndarray_arg_load({1},f,2,0);
    const auto cell = [&](ArgLoadStmt *a, int row, int axis) {
      return b.create_external_ptr(a,{b.get_int32(row),b.get_int32(axis)});
    };
    auto *scale = b.create_global_load(cell(input,3,0));
    for (int axis = 0; axis < 3; ++axis) {
      auto *previous = b.create_global_load(cell(input,0,axis));
      auto *current = b.create_global_load(cell(input,1,axis));
      auto *start = b.create_global_load(cell(input,2,axis));
      auto *delta = b.create_mul(b.create_sub(current,previous),scale);
      b.create_global_store(cell(out,0,axis),delta);
      b.create_global_store(cell(out,1,axis),b.create_add(start,delta));
    }
    using Arg = engine::Param;
    kernel_ = engine::CompiledKernel(runtime,"member_displacement_self_target",b.extract_ir(),
        {Arg::array(f,2),Arg::array(f,2)},engine::MathMode::Strict);
  }

  SelfTarget evaluate(const Point &before, const Point &after, const Point &start, float scale) {
    const auto f32 = [](const Point &p) { return FP32{float(p[0]),float(p[1]),float(p[2])}; };
    const std::array<FP32,4> packet{f32(before),f32(after),f32(start),FP32{scale,0,0}};
    engine::upload(input_,packet.data(),sizeof(packet));
    auto call = kernel_.invocation(true);
    auto &ctx = call.get();
    if (!ctx.prepared) {
      ctx.set_arg_ndarray({0},input_);
      ctx.set_arg_ndarray({1},output_);
    }
    kernel_.launch(ctx);
    std::array<FP32,2> words{};
    engine::readback(output_,words.data(),sizeof(words));
    return {{words[0][0],words[0][1],words[0][2]},{words[1][0],words[1][1],words[1][2]}};
  }

 private:
  taichi::lang::Ndarray input_, output_;
  engine::CompiledKernel kernel_;
};

CentrePacket member_snapshot(engine::Runtime &runtime, const Positions &local) {
  RetainedPlacement snapshot(runtime,local,{2,2,2},{radius,radius,radius},{{{0,1,2}}});
  const auto result = snapshot.observe_single_centre();
  check(result.mass == 6 && length(difference(result.xyz,barycentre(local,{2,2,2}))) < 5e-7,
      "native member snapshot changed the direct-member mass or centre");
  return result;
}

Json enclosing_centroid(engine::Runtime &runtime, BoundarySelf &boundary,
    const Positions &member_before, const Positions &member_after,
    const Point &start, const Point &external, float scale) {
  const auto before = member_snapshot(runtime,member_before);
  const auto after = member_snapshot(runtime,member_after);
  const auto self = boundary.evaluate(before.xyz,after.xyz,start,scale);
  const auto delta = difference(barycentre(member_after,{2,2,2}),barycentre(member_before,{2,2,2}));
  for (int axis = 0; axis < 3; ++axis)
    check(std::abs(self.displacement[axis] - scale * delta[axis]) < 1e-6,
        "the self contribution did not use the direct-member change at the enclosing scale");

  // The retained fixture binds one preferred packet for the self target and
  // one for the supplied whole-particle target at this boundary.
  RetainedPlacement enclosing(runtime,{start,self.position,external},{6,1,1},{0,0,0},
                              {{{1},0},{{2},0}});
  const auto result = enclosing.advance();
  check(result.at("denominators").at(0) == 12, "enclosing placement must count self and the whole target once each");
  std::array<Json,2> rows;
  for (const auto &row : result.at("receiving_rows")) {
    if (row.at("slot") != 0) continue;
    auto &entry = rows.at(row.at("comparison").get<std::size_t>());
    check(entry.is_null() && row.at("receiving_weight") == 6,
        "the enclosing receiver lost its one full-mass contribution");
    entry = row;
  }
  check(rows[0].at("target") == self.position && rows[1].at("target") == external,
      "the native receiver read different self or whole-particle inputs");
  rows[0]["role"] = "self";
  rows[1]["role"] = "whole";
  const auto request = result.at("requested_from_readback").at(0).get<Point>();
  const auto published = result.at("published").at(0).get<Point>();
  check(length(difference(request,average(self.position,{external}).requested)) < 5e-7,
      "enclosing request differs from a single self and whole-particle average");
  const auto in_enclosing = [scale](const Positions &local, const Point &origin) {
    auto world = local;
    for (auto &point : world)
      for (int axis = 0; axis < 3; ++axis) point[axis] = origin[axis] + scale * point[axis];
    return world;
  };
  return {{"member_mass",6}, {"member_scale_in_enclosing",scale},
      {"member_positions_before",member_before}, {"member_positions_after",member_after},
      {"native_member_centre_before",before.xyz}, {"native_member_centre_after",after.xyz},
      {"member_displacement_in_enclosing",self.displacement},
      {"centroid_local_origin",Point{}}, {"enclosing_start",start},
      {"self_target",self.position}, {"whole_target",external}, {"native_receiving_rows",rows},
      {"denominator_mass",12}, {"enclosing_request",request}, {"enclosing_published",published},
      {"member_positions_in_enclosing_before",in_enclosing(member_before,start)},
      {"member_positions_in_enclosing_after",in_enclosing(member_after,published)},
      {"stop",{{"reason","scripted_tick_limit"},{"tick",1}}}};
}

Json composite_readback(engine::Runtime &runtime, const char *archive) {
  const Positions before{{-3,0,0},{-1,0,0},{4,0,0}};
  const Positions after{{-3,0,0},{-0.5,0,0},{3.25,0,0}};
  if (archive) {
    std::ifstream input(archive);
    check(bool(input), "could not open the pinned neighbour trace");
    const auto row = Json::parse(input).at("chain").at("ticks").at(0);
    check(row.at("tick") == 1 && row.at("self_masses") == Masses{2,2,2} &&
        row.at("start") == before && row.at("published") == after,
        "the neighbour trace does not contain the source-pinned member transition");
  }
  auto shifted_before = before, shifted_after = after;
  for (auto &p : shifted_before) p[0] += 1;
  for (auto &p : shifted_after) p[0] += 1;
  BoundarySelf boundary(runtime);
  return {{"measured",enclosing_centroid(runtime,boundary,before,after,{4,0,0},{6,0,0},1)},
      {"scaled",enclosing_centroid(runtime,boundary,shifted_before,shifted_after,{8,0,0},{12,0,0},2)},
      {"balanced",enclosing_centroid(runtime,boundary,shifted_before,shifted_before,{4,0,0},{6,0,0},1)}};
}

Positions bent_start() {
  constexpr float rise = 0.1875f;
  const double axial = std::sqrt(span*span - double(rise)*rise);
  float x = float(axial);
  if (x < axial) x = std::nextafter(x, float(span));
  return {{-x,-0.0625,0}, {0,0.125,0}, {x,-0.0625,0}};
}

struct Replay {
  Positions start;
  Json split;
};

std::vector<Replay> read_archive(const char *path, std::string_view pose, std::uint64_t divergence) {
  std::ifstream input(path);
  check(bool(input), "could not open the isolated trace");
  std::vector<Replay> selected;
  std::string line;
  Positions previous;
  Json header, stop;
  std::uint64_t next = 0;
  while (std::getline(input,line)) {
    const auto row = Json::parse(line);
    if (row.value("event","") == "create") {
      header = row;
    } else if (row.value("event","") == "stop") {
      stop = row;
    } else {
      const auto tick = row.at("tick").get<std::uint64_t>();
      check(tick == next++, "missing isolated trace tick");
      const auto published = row.at("published").get<Positions>();
      if (tick == 1 || tick == divergence) {
        const auto requested = row.at("proposed").get<Positions>();
        const auto &readings = row.at("readings");
        Positions offsets(published.size()), unrounded(published.size());
        for (std::size_t i = 0; i < offsets.size(); ++i) {
          offsets[i] = difference(published.at(i), requested.at(i));
          const auto shift = readings.at(i).at("displacement").get<FP32>();
          for (int axis = 0; axis < 3; ++axis)
            unrounded[i][axis] = float(previous.at(i)[axis]) + shift[axis];
        }
        selected.push_back({previous, {{"tick",tick}, {"readings",readings},
            {"requested_from_readback",unrounded},
            {"rounded_request",requested}, {"published",published}, {"projected",row.at("projected")},
            {"occupancy_offsets",offsets}, {"published_shape",shape(published)}}});
      }
      previous = published;
    }
  }
  check(header.at("pose") == pose && header.at("opposition") == "before_and_after" &&
      header.at("byte_span_base") == span && header.at("codes").at(0).at("notation") == "E182AA" &&
      header.at("codes").at(0).at("mass") == 6 && selected.size() == 2,
      "isolated trace differs from the pinned triple");
  check(stop.at("reason") == "scripted_tick_limit" && stop.at("tick") == 12000 && next == 12001,
      "isolated trace did not reach the recorded stop");
  for (auto &entry : selected) entry.split["trace_stop"] = stop;
  return selected;
}

Json calibration(engine::Runtime &runtime, const Positions &start, const Masses &masses) {
  const Links links{{0,1}};
  auto first = contact_reference(start,masses,links);
  const auto second = contact_reference(first.at("accepted").get<Positions>(),masses,links);
  const auto gap = shape(start).at("gaps").at(0).get<double>();
  check(first.at("requested_shape").at("gaps").at(0) == gap/2 &&
      second.at("requested_shape").at("gaps").at(0) == gap/4 &&
      first.at("barycentre") == Point{} && second.at("barycentre") == Point{},
      "a pair with self did not halve the gap around the study origin");
  const auto touching = first.at("pairs").at(0).at("targets").get<Positions>();
  check(contact_reference(touching,masses,links).at("requested") == touching,
      "a touching pair requested movement");
  return {{"start",start}, {"masses",masses}, {"without_self",touching},
      {"reference_tick1",first}, {"reference_tick2",second},
      {"native_tick1",native_tick(runtime,start,masses,links)}};
}

Json fixed_point_and_levels() {
  // A whole-field point witness specifies its target independently of sphere contact.
  Json fixed = Json::array();
  Point member{4,0,0};
  const Point origin{};
  for (int tick = 1; tick <= 2; ++tick) {
    const auto requested = average(member,{origin});
    const auto origin_requested = average(origin,{member});
    fixed.push_back({{"tick",tick}, {"member_start",member}, {"member_self_mass",1},
        {"member_target",origin}, {"member_requested",requested.requested},
        {"origin_requested",origin_requested.requested},
        {"origin_accepted",origin}, {"denominator_mass",requested.contributions}});
    member = requested.requested;
  }
  const std::vector<Positions> level{{{3,0,0},{-1,0,0}}};
  const auto partial = average(origin,{},level);
  check(member == Point{1,0,0} && partial.requested == Point{1,0,0} &&
      partial.contributions == 2, "fixed point or parent-level averaging differs from the handoff");
  return {{"fixed_whole_point",fixed}, {"fixed_stop","two_reference_ticks_complete"},
      {"one_parent_level",{{"current",origin}, {"already_proportioned",level.front()},
          {"level_target",partial.level_targets.front()}, {"self_mass",1}, {"level_mass",1},
          {"denominator_mass",partial.contributions}, {"requested",partial.requested}}}};
}
}

int main(int argc,char **argv) {
  try {
    const bool pair = argc == 3 && std::string_view(argv[2]) == "--native-pair";
    const bool neighbours = argc == 3 && std::string_view(argv[2]) == "--native-neighbours";
    const bool live_centroid = argc == 3 && std::string_view(argv[2]) == "--live-centroid-self";
    const bool composite = (argc == 3 || argc == 4) && std::string_view(argv[2]) == "--centroid-self";
    check(argc == 2 || argc == 4 || pair || neighbours || live_centroid || composite,
        "usage: viewport_direct_placement cpu|cuda [--native-pair | --native-neighbours | "
        "--live-centroid-self | --centroid-self [CHAIN_JSON] | BENT_JSONL STRAIGHT_JSONL]");
    const std::string_view backend = argv[1];
    check(backend == "cpu" || backend == "cuda", "expected cpu or cuda");
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    settings.cuda = backend == "cuda";
    engine::Runtime runtime(settings);
    check(runtime.on_cuda() == settings.cuda, "requested native backend is unavailable");
    if (composite) {
      Json result{{"backend",runtime.on_cuda() ? "native_cuda" : "native_cpu"},
          {"enclosing",composite_readback(runtime,argc == 4 ? argv[3] : nullptr)}};
      if (runtime.on_cuda()) result["device"] = engine::bound_cuda_device().name;
      std::cout << result.dump(2) << '\n';
      return 0;
    }
    if (live_centroid) {
      auto result = live_centroid_self(runtime);
      result["backend"] = runtime.on_cuda() ? "native_cuda" : "native_cpu";
      if (runtime.on_cuda()) result["device"] = engine::bound_cuda_device().name;
      std::cout << result.dump(2) << '\n';
      return 0;
    }
    if (neighbours) {
      auto selective = native_neighbours(runtime,TickMode::Selective);
      const auto all_loaded = native_neighbours(runtime,TickMode::AllLoaded);
      check(selective == all_loaded, "native neighbour results differ by activity mode");
      Json result{{"backend",runtime.on_cuda() ? "native_cuda" : "native_cpu"},
          {"selective_matches_all_loaded",true}, {"chain",std::move(selective)}};
      if (runtime.on_cuda()) result["device"] = engine::bound_cuda_device().name;
      std::cout << result.dump(2) << '\n';
      return 0;
    }
    if (pair) {
      direct_placement::PairTargets targets(runtime);
      Json result{{"backend",runtime.on_cuda() ? "native_cuda" : "native_cpu"},
          {"equal_pair",native_pair(runtime,targets,{{{-4,0,0},{4,0,0}}},{1,1})},
          {"three_to_one",native_pair(runtime,targets,{{{-2,0,0},{6,0,0}}},{3,1})},
          {"touching",native_pair(runtime,targets,{{{-0.5,0,0},{1.5,0,0}}},{3,1})}};
      if (runtime.on_cuda()) result["device"] = engine::bound_cuda_device().name;
      std::cout << result.dump(2) << '\n';
      return 0;
    }
    const Links links{{0,1},{1,2}};
    const Masses masses{2,2,2};
    const Positions straight{{-2,0,0},{0,0,0},{2,0,0}};
    Json result{{"backend",runtime.on_cuda() ? "native_cuda" : "native_cpu"},
        {"equal_pair",calibration(runtime,{{-4,0,0},{4,0,0}},{1,1})},
        {"three_to_one",calibration(runtime,{{-2,0,0},{6,0,0}},{3,1})},
        {"reference_checks",fixed_point_and_levels()}};
    if (runtime.on_cuda()) result["device"] = engine::bound_cuda_device().name;
    Json triples = Json::array();
    for (const bool is_bent : {true,false}) {
      const std::string name = is_bent ? "bent-split" : "straight";
      const Positions start = is_bent ? bent_start() : straight;
      const auto replay = argc == 4 ? read_archive(argv[is_bent ? 2 : 3],name,is_bent ? 177 : 2)
                                    : std::vector<Replay>{{start,{}}};
      check(replay.front().start == start, "isolated trace did not start from the control pose");
      for (const auto &entry : replay) {
        Json comparison{{"pose",name}, {"start",entry.start}, {"start_shape",shape(entry.start)},
            {"binary_neighbours",contact_reference(entry.start,masses,links)},
            {"native_neighbours",native_tick(runtime,entry.start,masses,links)},
            {"isolated_split",entry.split}};
        triples.push_back(std::move(comparison));
      }
    }
    result["triples"] = std::move(triples);
    std::cout << result.dump(2) << '\n';
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
