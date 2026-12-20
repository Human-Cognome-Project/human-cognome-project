#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "assembly/prepared_study_owner.h"
#include "engine/snode_tree_owner.h"
#include "field/prepared_storage.h"
#include "json.hpp"
#include "letter_projection_fixture.h"
#include "prepared_letter_profile.h"

namespace {
using Json = nlohmann::json;
using XYZ = field::FrameAnchor;
using warm::OccurrenceId;
constexpr int group_count = 2, byte_count = 256, slot_count = 2, value_count = 16;
constexpr std::uint64_t root_entry = 1;
constexpr std::size_t body_count = 1 + group_count + group_count * byte_count * (1 + slot_count);

void require(bool valid, const char *message) {
  if (!valid) throw std::runtime_error(message);
}

std::string byte_hex(int byte) {
  constexpr std::string_view digits = "0123456789ABCDEF";
  return {digits[byte >> 4],digits[byte & 15]};
}

struct Scope {
  int slot, value, per_group;
  const char *label;
};

struct Fixture {
  warm::Bundle recipe;
  std::map<std::string,Scope> exposed;
  std::map<warm::ObjectKey,double> radii;
};

Fixture make_fixture() {
  using namespace warm;
  Fixture out;
  auto &b = out.recipe;
  b.ref = {new_uuid(),new_uuid()};
  b.owner = b.creator = new_uuid();
  b.recipe_version = 3;
  b.nodes = {{-1,ScaleRole::Root,1024.},{0,ScaleRole::PrimaryStep,512.},
             {1,ScaleRole::PrimaryStep,2.},{2,ScaleRole::PrimaryStep,1.}};
  const auto epoch = new_uuid();
  const auto tool = [&](std::uint64_t mass, std::string notation = {}) {
    const auto number = 3400+b.tools.size();
    const auto object = letter_fixture::object(letter_fixture::floor_address(number));
    std::ostringstream revision;
    revision << "00000000-0000-4000-8000-" << std::hex << std::setw(12) << std::setfill('0') << number;
    std::optional<RecipeText> literal;
    if (!notation.empty()) literal.emplace(notation);
    b.tools.push_back({{object,Uuid(revision.str())},epoch,"two-group-byte-study",
                       std::move(literal),mass,{},{},b.creator});
    return b.tools.back().ref;
  };
  std::array<ToolRef,value_count> values;
  for (int value = 0; value < value_count; ++value) {
    values[value] = tool(1);
    out.exposed.emplace(key(values[value].object),Scope{-1,value,32,"value"});
  }
  std::array<std::array<ToolRef,value_count>,slot_count> nibble;
  for (int slot = 0; slot < slot_count; ++slot) {
    const auto ordinal = tool(1);
    out.exposed.emplace(key(ordinal.object),Scope{slot,-1,256,"slot"});
    for (int value = 0; value < value_count; ++value) {
      auto &pin = nibble[slot][value];
      pin = tool(1,byte_hex(value).substr(1));
      b.tools.back().member_of = {values[value],ordinal};
      b.geometry.push_back({pin.object,{},{{{},0.5}}});
      out.radii.emplace(pin.object,0.5);
      // The sibling-definition field is the slot/value intersection.
      out.exposed.emplace(key(pin.object),Scope{slot,value,16,"slot_value"});
    }
  }
  std::array<ToolRef,byte_count> bytes;
  for (int byte = 0; byte < byte_count; ++byte) {
    auto &pin = bytes[byte];
    pin = tool(2,byte_hex(byte));
    b.tools.back().parents = {{nibble[0][byte >> 4],0,{},1},{nibble[1][byte & 15],1,{},1}};
    b.geometry.push_back({pin.object,{},{{{},0.5}}});
    out.radii.emplace(pin.object,1.);
  }
  std::array<ToolRef,group_count> groups;
  for (auto &group : groups) {
    group = tool(512);
    for (std::uint32_t byte = 0; byte < byte_count; ++byte)
      b.tools.back().parents.push_back({bytes[byte],byte,{},2});
  }
  const auto root = tool(1024);
  b.tools.back().parents = {{groups[0],0,{},512},{groups[1],1,{},512}};
  auto &selection = b.selections.emplace_back();
  selection.entry = root_entry;
  selection.exposure = Exposure::Parts;
  const auto expose = [&](OccurrenceId id, const ToolRef &pin, int level) {
    b.structural_occurrences.push_back({id,pin.object,level});
    selection.parts.push_back(std::move(id));
  };
  expose({root_entry,{}},root,0);
  for (std::uint32_t group = 0; group < group_count; ++group) {
    expose({root_entry,{group}},groups[group],1);
    for (std::uint32_t byte = 0; byte < byte_count; ++byte) {
      expose({root_entry,{group,byte}},bytes[byte],2);
      expose({root_entry,{group,byte,0}},nibble[0][byte >> 4],3);
      expose({root_entry,{group,byte,1}},nibble[1][byte & 15],3);
    }
  }
  return out;
}

void bind_layout(engine::Runtime &runtime, engine::SNodeTreeOwner &tree,
                 assembly::detail::AdmissionBindings &bindings) {
  using namespace taichi::lang;
  auto root = std::make_unique<SNode>(0,SNodeType::root);
  auto &layout = bindings.layout;
  std::vector<SNode *> nodes{root.get()};
  layout.front().node.layout = root.get();
  for (std::size_t i = 1; i < layout.size(); ++i) {
    auto *node = &nodes.at(layout[i].node.parent)->dense(Axis(0),1);
    nodes.push_back(node);
    layout[i].node.layout = node;
  }
  for (auto *node : nodes)
    if (node->ch.empty()) node->insert_children(SNodeType::place).dt = PrimitiveType::i32;
  tree.program = &runtime.program();
  tree.node = tree.program->add_snode_tree(std::move(root),false);
}

struct Body {
  OccurrenceId id;
  int record, address;
  double units, radius;
  std::uint64_t mass;
  warm::ToolRef definition;
};

struct Packet {
  int slot, record;
  std::uint64_t comparison;
  assembly::FieldKey key;
  const Scope *scope{};
  std::vector<std::array<std::uint64_t,3>> sources{};
  std::vector<std::array<std::uint64_t,4>> receivers{};
  std::uint64_t mass{}, published_tick{};
  std::int64_t publications{};
  std::array<float,4> selected{};
};

struct Roster {
  std::vector<Body> bodies;
  std::vector<Packet> packets;
  std::map<OccurrenceId,std::size_t> indices;
  std::size_t rows{};
};

Roster read_roster(field::Harness &h, assembly::detail::PreparedStudyOwner &owner,
                   const warm::Uuid &authorization, const assembly::ExecutionHandle &handle,
                   const Fixture &fixture) {
  Roster out;
  const auto &storage = h.prepared_storage();
  const auto association = owner.associations(authorization,handle).read();
  std::vector<int> bodies(h.particle_capacity(),-1), fields(h.field_capacity(),-1);
  for (std::size_t i = 0; i < association.bodies.size(); ++i) {
    const auto body = association.body(i);
    const auto radius = fixture.radii.find(body.source.definition.object);
    bodies.at(body.claim.record) = i;
    out.indices.emplace(body.source.occurrence,i);
    out.bodies.push_back({body.source.occurrence,body.claim.record,body.claim.address,
        body.source.units,radius == fixture.radii.end() ? 0 : radius->second,
        body.exact_mass,body.source.definition});
  }
  require(out.bodies.size() == body_count && out.indices.size() == body_count,
          "native admission lost or duplicated a composed occurrence");
  const auto &tree = h.inspect_live_hierarchy();
  std::vector<int> packet_indices(tree.nodes.size(),-1);
  for (std::size_t i = 0; i < association.fields.size(); ++i)
    fields.at(association.field(i).claim.record) = i;
  std::map<std::string,std::size_t> exposed_count;
  for (std::size_t i = 0; i < tree.node_count; ++i) {
    const int slot = tree.order.at(i);
    const auto &node = tree.nodes.at(slot);
    const auto &key = association.field(fields.at(node.field.record)).source.field;
    const auto name = warm::key(key.object);
    const auto scope = fixture.exposed.find(name);
    packet_indices.at(slot) = out.packets.size();
    Packet packet{slot,node.field.record,node.comparison,key};
    if (scope != fixture.exposed.end() && key.level_node == 3 &&
        key.kind == (scope->second.slot >= 0 && scope->second.value >= 0
            ? assembly::GroupKind::SiblingDefinition : assembly::GroupKind::Membership)) {
      require(++exposed_count[name] == 1, "shared nibble field was divided into multiple scopes");
      packet.scope = &scope->second;
    }
    out.packets.push_back(std::move(packet));
  }
  require(exposed_count.size() == fixture.exposed.size(), "native admission omitted a shared nibble field");
  std::vector<int> packet_by_record(h.field_capacity(),-1);
  for (std::size_t i = 0; i < out.packets.size(); ++i)
    packet_by_record.at(out.packets[i].record) = i;
  for (std::size_t row = 0; row < storage.live.edges; ++row) {
    const auto &edge = storage.edges.at(row);
    auto &packet = out.packets.at(packet_by_record.at(edge.second.record));
    const auto count = storage.source_counts.at(row);
    packet.sources.push_back({std::uint64_t(bodies.at(edge.first.record)),edge.ordinal,count});
    packet.mass += count;
  }
  const auto &responses = h.inspect_live_responses(UINT64_MAX);
  require(responses.status == field::CascadeStatus::Ok && responses.completed_ticks == 0,
          "native receiver roster did not come from the admitted pose");
  for (std::size_t row = 0; row < responses.responses; ++row) {
    const auto n = responses.capacity;
    auto &packet = out.packets.at(packet_indices.at(responses.identities.at(n+row)));
    packet.receivers.push_back({std::uint64_t(bodies.at(responses.identities.at(row))),
        responses.fractions.at(row),responses.fractions.at(n+row),
        std::uint64_t(responses.identities.at(3*n+row))});
  }
  out.rows = responses.responses;
  for (auto &packet : out.packets) {
    std::sort(packet.sources.begin(),packet.sources.end());
    std::sort(packet.receivers.begin(),packet.receivers.end());
    if (!packet.scope) continue;
    const auto &scope = *packet.scope;
    std::set<std::uint64_t> contributors, receivers;
    std::array<int,group_count> groups{};
    for (const auto &[index,ordinal,count] : packet.sources) {
      const auto &path = out.bodies.at(index).id.path;
      require(path.size() == 3 && count == 1 && contributors.insert(index).second,
              "shared field included a non-nibble, repeated or reweighted source");
      const int slot = path[2], value = slot == 0 ? path[1] >> 4 : path[1] & 15;
      require((scope.slot < 0 || scope.slot == slot) && (scope.value < 0 || scope.value == value),
              "shared field included an ineligible value or ordinal");
      ++groups.at(path.front());
    }
    for (const auto &[index,numerator,denominator,kind] : packet.receivers)
      require(numerator == 1 && denominator == 1 && receivers.insert(index).second,
              "shared field receiver did not keep its one exact share");
    require(groups == std::array{scope.per_group,scope.per_group} && contributors == receivers,
            "shared packet did not cover and serve both groups");
  }
  return out;
}

Json describe(const Roster &roster) {
  Json particles = Json::array(), fields = Json::array();
  for (const auto &body : roster.bodies) {
    Json row{{"entry",body.id.entry},{"path",body.id.path},
        {"record",body.record},{"address",body.address},{"scale_in_common_units",body.units},
        {"mass",body.mass},{"declared_radius",body.radius > 0 ? Json(body.radius) : Json()},
        {"definition",warm::key(body.definition.object)},{"revision",body.definition.revision.str()}};
    const auto &path = body.id.path;
    if (!path.empty()) row["group_id"] = path[0]+1;
    if (!path.empty()) {
      auto parent = body.id;
      parent.path.pop_back();
      row["parent_index"] = roster.indices.at(parent);
    }
    if (path.size() >= 2) row["byte_hex"] = byte_hex(path[1]);
    if (path.size() == 3) {
      row["slot"] = path[2];
      row["nibble_value"] = path[2] == 0 ? path[1] >> 4 : path[1] & 15;
    }
    particles.push_back(std::move(row));
  }
  for (const auto &packet : roster.packets) {
    Json row{{"comparison",packet.comparison},{"packet_slot",packet.slot},{"record",packet.record},
        {"field",warm::key(packet.key.object)},{"field_kind",int(packet.key.kind)},{"level",packet.key.level_node},
        {"sources",packet.sources},{"receivers",packet.receivers}};
    if (packet.scope)
      row["scope"] = {{"kind",packet.scope->label},{"slot",packet.scope->slot},
                     {"value",packet.scope->value},{"per_group",packet.scope->per_group}};
    fields.push_back(std::move(row));
  }
  return {{"bodies",particles},{"fields",fields},
      {"source_columns",{"body_index","ordinal","exact_count"}},
      {"receiver_columns",{"body_index","exact_count","denominator","native_kind"}},
      {"native_kinds",{{"0","local"},{"1","inherited"},{"2","scoped_inherited"},
                       {"3","preferred_point"},{"4","contextual_target"}}}};
}

std::vector<std::array<double,4>> read_packets(field::Harness &h,Roster &roster,std::uint64_t tick) {
  const auto &tree = h.inspect_live_hierarchy();
  const auto pitch = tree.nodes.size();
  require(tree.node_count == roster.packets.size(), "live field roster changed during measurement");
  std::vector<std::array<double,4>> out;
  out.reserve(roster.packets.size());
  for (auto &packet : roster.packets) {
    const auto selection = std::size_t(4*tree.selectors.at(packet.slot));
    std::array<float,4> value{};
    for (int word = 0; word < 4; ++word)
      value[word] = tree.slots32.at((selection+word)*pitch+packet.slot);
    require(value[3] == packet.mass, "selected packet mass disagrees with its exact native source rows");
    const auto publications = tree.visits.at(pitch+packet.slot);
    if (tick == 0 || publications != packet.publications) {
      packet.published_tick = tick;
      packet.publications = publications;
      packet.selected = value;
    } else {
      require(value == packet.selected, "selected packet changed without a native publication");
    }
    const auto &frame = h.frame_anchor();
    out.push_back({frame[0]+value[0],frame[1]+value[1],frame[2]+value[2],value[3]});
  }
  return out;
}

double distance2(const XYZ &a,const XYZ &b) {
  const double x = a[0]-b[0], y = a[1]-b[1], z = a[2]-b[2];
  return x*x + y*y + z*z;
}

struct ContactHistory {
  std::vector<std::array<std::uint64_t,2>> episodes;
  std::uint64_t exact_contact_ticks{}, overlap_ticks{};
  bool starts_coincident{};

  void observe(std::uint64_t tick, double distance, double gap) {
    if (tick == 0) starts_coincident = distance == 0;
    if (gap > 0) return;
    if (episodes.empty() || episodes.back()[1] + 1 != tick) episodes.push_back({tick,tick});
    else episodes.back()[1] = tick;
    exact_contact_ticks += gap == 0;
    overlap_ticks += gap < 0;
  }
  Json report() const {
    return {{"starts_coincident",starts_coincident},{"contact_or_overlap_intervals",episodes},
            {"exact_contact_ticks",exact_contact_ticks},{"overlap_ticks",overlap_ticks}};
  }
};

struct Nearest {
  double distance{std::numeric_limits<double>::infinity()};
  int count{};

  void observe(double candidate) {
    if (candidate < distance) {
      distance = candidate;
      count = 1;
    } else if (candidate == distance) {
      ++count;
    }
  }
};

class PairTrace {
 public:
  explicit PairTrace(const Roster &roster) : roster_(roster) {
    for (std::uint32_t byte = 0; byte < byte_count; ++byte) {
      for (std::uint32_t group = 0; group < group_count; ++group) {
        bytes_[group][byte] = roster.indices.at({root_entry,{group,byte}});
        const auto i = group*byte_count+byte;
        for (std::uint32_t slot = 0; slot < slot_count; ++slot)
          nibbles_[i][slot] = roster.indices.at({root_entry,{group,byte,slot}});
      }
    }
  }

  Json sample(std::uint64_t tick,const std::vector<XYZ> &positions) {
    std::array<Nearest,byte_count> first{}, second{};
    for (int i = 0; i < byte_count; ++i) {
      for (int j = 0; j < byte_count; ++j) {
        const auto d = distance2(positions[bytes_[0][i]],positions[bytes_[1][j]]);
        first[i].observe(d);
        second[j].observe(d);
      }
    }
    Json bytes = Json::array(), nibbles = Json::array();
    unsigned unique = 0, tied = 0;
    for (int i = 0; i < byte_count; ++i) {
      const auto a = bytes_[0][i], b = bytes_[1][i];
      const auto squared = distance2(positions[a],positions[b]);
      const auto distance = std::sqrt(squared);
      const auto gap = distance - (roster_.bodies[a].radius + roster_.bodies[b].radius);
      byte_history_[i].observe(tick,distance,gap);
      const bool first_match = squared == first[i].distance, second_match = squared == second[i].distance;
      unique += first_match && second_match && first[i].count == 1 && second[i].count == 1;
      tied += (first_match && first[i].count > 1) || (second_match && second[i].count > 1);
      bytes.push_back({distance,gap,first_match,first[i].count,std::sqrt(first[i].distance),
          second_match,second[i].count,std::sqrt(second[i].distance)});
    }
    for (std::size_t i = 0; i < nibbles_.size(); ++i) {
      const auto [a,b] = nibbles_[i];
      const auto distance = std::sqrt(distance2(positions[a],positions[b]));
      const auto gap = distance - (roster_.bodies[a].radius + roster_.bodies[b].radius);
      nibble_history_[i].observe(tick,distance,gap);
      nibbles.push_back({distance,gap});
    }
    return {{"byte_pairs",bytes},{"nibble_pairs",nibbles},
            {"mutual_unique_like_byte_pairs",unique},{"like_byte_pairs_with_nearest_ties",tied}};
  }

  Json histories() const {
    Json bytes = Json::array(), nibbles = Json::array();
    for (const auto &row : byte_history_) bytes.push_back(row.report());
    for (const auto &row : nibble_history_) nibbles.push_back(row.report());
    return {{"byte_pair_histories",bytes},{"nibble_pair_histories",nibbles}};
  }

 private:
  const Roster &roster_;
  std::array<std::array<std::size_t,byte_count>,group_count> bytes_{};
  std::array<std::array<std::size_t,slot_count>,group_count*byte_count> nibbles_{};
  std::array<ContactHistory,byte_count> byte_history_{};
  std::array<ContactHistory,group_count*byte_count> nibble_history_{};
};

void emit(const Json &row) {
  std::cout << row.dump() << '\n' << std::flush;
  require(bool(std::cout),"could not write the complete trace record");
}

int run(bool cuda,std::uint64_t limit) {
  auto fixture = make_fixture();
  const auto authorization = fixture.recipe.owner;
  const auto source = std::make_shared<const assembly::ActiveAssembly>(
      assembly::ActiveAssembly::assemble(std::move(fixture.recipe),authorization,false));
  source->require_complete_composed_cover();
  auto request = viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
  request.bindings.composed_member_self = false;  // Preserve the measured point-target control.
  engine::InstanceSettings settings;
  settings.read_environment = false;
  settings.cpu_threads = 2;
  settings.cuda = cuda;
  engine::Runtime runtime(settings);
  require(runtime.on_cuda() == cuda,"requested native backend is unavailable");
  engine::SNodeTreeOwner layout;
  bind_layout(runtime,layout,request.bindings);
  // The prepared session enables owned positions for retained FP32 submissions.
  const field::PreparedCapacity capacity(request.capacity.limits(),request.capacity.profile(),
      request.capacity.hierarchy_mode(),request.capacity.motion(),true);
  field::Harness h(runtime,capacity,request.path);
  h.set_tick_mode(field::TickMode::AllLoaded);
  auto prepared = assembly::detail::PreparedStudyOwner::prepare(h,source,warm::new_uuid(),request.bindings,
      request.resources,request.plan_work,request.metadata_work);
  if (!prepared.owner)
    throw std::runtime_error("two-group owner preparation refused, status " +
        std::to_string(int(prepared.status)) + ", budget " + field::budget_name(prepared.failure.budget));
  auto &owner = *prepared.owner;
  const auto handle = owner.handle();
  const auto opened = owner.bootstrap(authorization,handle,request.placement_work,
                                     request.placement_cells,request.hierarchy_work);
  if (opened.status != field::UpdateStatus::Ok)
    throw std::runtime_error("two-group normal placement refused, status " +
        std::to_string(int(opened.status)) + ", budget " + field::budget_name(opened.failure.budget));
  auto roster = read_roster(h,owner,authorization,handle,fixture);
  PairTrace pairs(roster);
  auto header = describe(roster);
  header["kind"] = "roster";
  header["backend"] = cuda ? "native_cuda" : "native_cpu";
  header["tick_limit"] = limit;
  header["generation"] = opened.generation;
  header["mode"] = "all_loaded";
  header["dt"] = 1e-6;
  header["byte_pair_order"] = "ascending byte value";
  header["nibble_pair_order"] = "ascending group ID, then ascending byte value";
  header["byte_pair_columns"] = {"centre_separation","signed_gap","g1_like_is_nearest",
      "g1_nearest_count","g1_nearest_separation","g2_like_is_nearest","g2_nearest_count","g2_nearest_separation"};
  header["nibble_pair_columns"] = {"centre_separation","signed_gap"};
  header["field_columns"] = {"x","y","z","mass"};
  emit(header);
  field::Parameters64 params;
  params.dt = 1e-6;
  Json consumed = nullptr;
  std::uint64_t invalid = 0, evaluated = 0, reads = 0;
  for (std::uint64_t tick = 0;; ++tick) {
    h.inspect_prepared();
    std::vector<XYZ> positions;
    positions.reserve(roster.bodies.size());
    for (const auto &body : roster.bodies)
      positions.push_back({h.supplied_position(0,body.record),h.supplied_position(1,body.record),
                           h.supplied_position(2,body.record)});
    auto row = pairs.sample(tick,positions);
    const auto published = read_packets(h,roster,tick);
    std::vector<std::uint64_t> stamps;
    stamps.reserve(roster.packets.size());
    for (const auto &packet : roster.packets) stamps.push_back(packet.published_tick);
    row.update(Json{{"kind","tick"},{"tick",tick},{"frame",h.frame_anchor()},{"positions",positions},
        {"field_packets",published},{"field_publication_ticks",stamps},
        {"consumed_field_publication_ticks",consumed},{"evaluated_bodies",evaluated},
        {"read_response_rows",reads},{"invalid_position_proposals",invalid}});
    emit(row);
    const bool complete_reads = tick == 0 || (evaluated == body_count && reads == roster.rows);
    if (tick == limit || !complete_reads) {
      auto final = pairs.histories();
      final.update(Json{{"kind","histories"},{"tick",tick}});
      emit(final);
      emit({{"kind","stop"},{"tick",tick},
            {"reason",complete_reads ? "scripted_tick_limit" : "incomplete_native_read_coverage"}});
      return complete_reads ? 0 : 1;
    }
    consumed = std::move(stamps);
    const auto next = owner.tick(authorization,handle,params);
    if (next.status != field::TickStatus::Ok) {
      auto final = pairs.histories();
      final.update(Json{{"kind","histories"},{"tick",tick}});
      emit(final);
      emit({{"kind","stop"},{"tick",tick},{"reason","native_tick_refused"},
          {"native_status",int(next.status)},{"budget",field::budget_name(next.failure.budget)}});
      return 1;
    }
    require(next.completed_ticks == tick+1 && next.generation == opened.generation && next.positions,
            "the native study changed its generation or did not complete the requested tick");
    evaluated = next.positions->validated_xyz_bytes/(3*sizeof(float));
    reads = h.demand().target_rows;
    invalid = next.positions->invalid;
  }
}
}  // namespace

int main(int argc,char **argv) {
  try {
    require(argc == 3, "usage: viewport_two_group_bytes cpu|cuda TICKS");
    const std::string_view backend = argv[1], ticks = argv[2];
    require(backend == "cpu" || backend == "cuda","expected native cpu or cuda");
    std::uint64_t limit{};
    const auto result = std::from_chars(ticks.data(),ticks.data()+ticks.size(),limit);
    require(result.ec == std::errc{} && result.ptr == ticks.data()+ticks.size() && limit > 0,
            "TICKS must be a positive integer");
    return run(backend == "cuda",limit);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
