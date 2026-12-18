#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "engine/device.h"
#include "field/field.h"
#include "field/prepared_storage.h"
#include "json.hpp"

namespace field::testing {
struct TickExecutionAccess {
  static UpdateResult admit(Harness &h, const std::vector<UpdateCommand> &commands,
      const std::vector<PlacementIntrinsic> &bodies, const std::vector<FrameAnchor> &starts,
      const LiveRefreshSpec &spec) {
    return h.stage_current_admission(h.prepared_storage().generation, commands.data(), commands.size(),
        bodies.data(), bodies.size(), spec, UINT64_MAX, 1, UINT64_MAX, true, true,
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

PreparedCapacity capacity(engine::Runtime &runtime, int bodies, int fields) {
  BudgetDemand limits;
  const auto edges = 2 * fields;
  limits[Budget::Potential] = limits[Budget::Particles] = bodies;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = edges;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] = edges;
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::References] = 16 * (bodies + fields + edges);
  limits[Budget::Batch] = limits[Budget::OpeningCommands] = limits[Budget::BootstrapCommands] =
      bodies + fields + edges;
  limits[Budget::PlacementWork] = limits[Budget::TickWork] = limits[Budget::CascadeWork] = 1 << 20;
  constexpr auto hierarchy = PreparedHierarchyMode::IndependentFields;
  constexpr auto motion = PreparedMotion::DirectTarget;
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

Json native_tick(engine::Runtime &runtime, const Positions &start, const Masses &masses,
                 const Links &links) {
  const int count = start.size(), fields = links.size();
  Harness harness(runtime, capacity(runtime, count, fields));
  harness.set_tick_mode(TickMode::AllLoaded);
  std::vector<PlacementIntrinsic> intrinsics(count);
  std::vector<UpdateCommand> commands(count + fields);
  std::vector<LiveRefreshNode> nodes(fields);
  std::vector<LiveRefreshContribution> sources;
  for (int i = 0; i < count; ++i) {
    commands[i].operation = UpdateOp::DefineParticle;
    commands[i].address = i;
    commands[i].exact_mass = masses.at(i);
    intrinsics[i] = {std::uint64_t(i), std::uint64_t(i), double(masses[i]), radius, {}};
  }
  for (int f = 0; f < fields; ++f) {
    commands[count+f].operation = UpdateOp::DefineField;
    commands[count+f].address = f;
    auto &node = nodes[f];
    node.field_command = count+f;
    node.comparison = f+1;
    node.calculation = node.storage = engine::numeric::Real::F32;
    node.retained_fraction_bits = 23;
    node.cohort_begin = sources.size();
    node.cohort_count = 2;
    for (int body : links[f]) {
      const int action = commands.size();
      auto &edge = commands.emplace_back();
      edge.operation = UpdateOp::InsertParticipation;
      edge.first = UpdateRef::pending(body);
      edge.second = UpdateRef::pending(count+f);
      edge.position = sources.size();
      edge.ordinal = body;
      edge.exact_count = masses[body];
      edge.share = 1;
      sources.push_back({edge.first, {}, action});
    }
  }
  const LiveRefreshSpec spec{nodes.data(), nodes.size(), nullptr, 0, sources.data(), sources.size()};
  const auto opened = testing::TickExecutionAccess::admit(harness, commands, intrinsics, start, spec);
  if (opened.status != UpdateStatus::Ok)
    throw std::runtime_error("ordinary pair admission refused, status " +
        std::to_string(int(opened.status)) + ", budget " + budget_name(opened.failure.budget));
  const auto &storage = harness.prepared_storage();
  std::vector<int> records(count, -1);
  for (const auto &body : storage.particle_headers)
    if (body.record >= 0) records.at(body.address) = body.record;
  const auto read_positions = [&] {
    harness.inspect_prepared();
    Positions out(count);
    for (int i = 0; i < count; ++i)
      for (int axis = 0; axis < 3; ++axis) out[i][axis] = harness.supplied_position(axis, records[i]);
    return out;
  };
  check(read_positions() == start, "ordinary admission changed the replay pose");
  const auto &tree = harness.inspect_live_hierarchy();
  std::vector<int> comparisons;
  std::vector<Point> centres;
  for (std::size_t node = 0; node < tree.nodes.size(); ++node) {
    comparisons.push_back(int(tree.nodes[node].comparison)-1);
    Point centre{};
    for (int k = 0; k < 3; ++k)
      centre[k] = tree.slots32.at((4 * tree.selectors.at(node) + k) * tree.nodes.size() + node);
    centres.push_back(centre);
  }
  const auto &rows = harness.inspect_live_responses(UINT64_MAX);
  check(rows.status == CascadeStatus::Ok && rows.responses == 2 * links.size(),
      "ordinary native response readback has the wrong count");
  std::vector<std::uint64_t> weights(count);
  std::vector<FP32> sums(count);
  Json ledger = Json::array();
  for (std::size_t i = 0; i < rows.responses; ++i) {
    const int body = storage.particle_headers.at(rows.identities[i]).address;
    const int node = rows.identities[rows.capacity+i];
    const int field = comparisons.at(node);
    const auto [a,b] = links.at(field);
    check(body == a || body == b, "unexpected slot read an adjacent field");
    const int other = body == a ? b : a;
    const auto weight = rows.fractions[i];
    const auto source_mass = rows.values[7 * rows.capacity+i];
    check(weight == masses[body] && rows.fractions[rows.capacity+i] == masses[body] &&
        source_mass == double(masses[body]+masses[other]), "ordinary native row lost exact masses");
    weights[body] += weight;
    FP32 delta{};
    for (int k = 0; k < 3; ++k) {
      delta[k] = rows.values[k * rows.capacity+i];
      check(start[body][k] == rows.values[(3+k) * rows.capacity+i], "ordinary packet read a different pose");
      check(delta[k] == float(centres.at(node)[k])-float(start[body][k]),
          "ordinary row differs from its selected native centre");
      sums[body][k] += float(weight) * delta[k];
    }
    ledger.push_back({{"slot",body}, {"comparison",field}, {"link",links[field]},
        {"level",nodes.at(field).level}, {"receiving_weight",weight},
        {"inclusive_mass",source_mass}, {"target",centres.at(node)}, {"offset",delta}});
  }
  Parameters64 parameters;
  parameters.dt = 1e-6;
  const auto frame = rows.frame_anchor;
  const auto tick = harness.tick_prepared(opened.generation, parameters);
  check(tick.status == TickStatus::Ok && tick.completed_ticks == 1, "ordinary one-tick replay was refused");
  const auto published = read_positions();
  Positions request = start, rounded = start, occupancy_offsets(count);
  for (int i = 0; i < count; ++i) {
    for (int k = 0; k < 3; ++k) {
      const float value = float(start[i][k]) + sums[i][k] / float(weights[i]);
      request[i][k] = value;
      rounded[i][k] = retained(value);
      check(rounded[i][k] == published[i][k], "reconstructed FP32 request did not reproduce native publication");
      occupancy_offsets[i][k] = published[i][k] - rounded[i][k];
    }
  }
  return {{"profile","retained_fp32_direct_centre_targets"},
      {"frame_anchor",frame}, {"receiving_rows",ledger}, {"denominators",weights}, {"self_rows",0},
      {"requested_from_readback",request}, {"rounded_request_from_readback",rounded},
      {"native_records",records}, {"published",published}, {"published_shape",shape(published)},
      {"published_barycentre",barycentre(published,masses)}, {"occupancy_offsets",occupancy_offsets},
      {"stop","one_tick_complete"}};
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
    check(argc == 2 || argc == 4, "usage: viewport_direct_placement cpu|cuda [BENT_JSONL STRAIGHT_JSONL]");
    const std::string_view backend = argv[1];
    check(backend == "cpu" || backend == "cuda", "expected cpu or cuda");
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    settings.cuda = backend == "cuda";
    engine::Runtime runtime(settings);
    check(runtime.on_cuda() == settings.cuda, "requested native backend is unavailable");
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
