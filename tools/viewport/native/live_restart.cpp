#include "live_restart.h"
#include "capture_options.h"
#include "prepared_letter_profile.h"

#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/SHA256.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <limits>
#include <map>
#include <unistd.h>
#include <utility>

namespace viewport {
namespace {
constexpr auto schema = "hcp.retained.cpu-position-restart";
constexpr std::size_t maximum_bytes = 8 * 1024 * 1024;
constexpr auto position_order = "unsigned-entry-then-path-v1";

Json revisions(const warm::Bundle &recipe) {
  auto pins=Json::object();
  for (const auto &tool : recipe.tools)
    pins[warm::key(tool.ref.object)]=tool.ref.revision.str();
  return pins;
}
Json point(const warm::Point &p) { return Json::array({p.x,p.y,p.z}); }
std::vector<std::string> catalogue_letters(const warm::Bundle &recipe) {
  std::vector<std::string> letters;
  for (const auto &row : recipe.structural_occurrences)
    if (row.id.path.empty()) letters.push_back(warm::address_text(row.definition.address));
  return letters;
}
std::vector<warm::ObjectKey> object_selectors(const warm::Bundle &recipe) {
  std::map<std::uint64_t, warm::ObjectKey> roots;
  for (const auto &row : recipe.structural_occurrences)
    if (row.id.path.empty() && !roots.emplace(row.id.entry, row.definition).second)
      throw UsageError("duplicate checkpoint template root");
  std::vector<warm::ObjectKey> selectors;
  selectors.reserve(recipe.selections.size());
  for (const auto &selection : recipe.selections) {
    const auto root = roots.find(selection.entry);
    if (root == roots.end()) throw UsageError("checkpoint template root is missing");
    selectors.push_back(root->second);
  }
  return selectors;
}
std::string selector_key(const warm::ObjectKey &selector) {
  if (!selector.scope.nil()) throw UsageError("checkpoint selectors must be public objects");
  return warm::address_text(selector.address);
}
Json selector_keys(const std::vector<warm::ObjectKey> &selectors) {
  auto keys = Json::array();
  for (const auto &selector : selectors) keys.push_back(selector_key(selector));
  return keys;
}
std::optional<std::string> catalogue_focus_byte(const warm::Bundle &recipe,bool population) {
  if (population) {
    if (!recipe.focal_fields.empty()) throw UsageError("retained population restart requires empty focus");
    return std::nullopt;
  }
  if (recipe.focal_fields.size()!=1) throw UsageError("restart requires one catalogue focus");
  const auto &focus=recipe.focal_fields.front();
  if (focus.kind==warm::FieldKind::SiblingDefinition) return warm::address_text(focus.object.address);
  return std::nullopt;
}
Json structure(const warm::Bundle &recipe) {
  auto tools=Json::object(), geometry=Json::object();
  auto occurrences=Json::array(), focus=Json::array(), nodes=Json::array();
  for (const auto &tool : recipe.tools) {
    auto parents=Json::array();
    std::vector<std::string> memberships;
    for (const auto &p : tool.parents)
      parents.push_back({{"object",warm::key(p.target.object)},{"ordinal",p.ordinal},
          {"stored_mass",p.stored_mass ? Json(*p.stored_mass) : Json(nullptr)},{"count",p.contribution}});
    for (const auto &m : tool.member_of) memberships.push_back(warm::key(m.object));
    std::sort(memberships.begin(),memberships.end());
    tools[warm::key(tool.ref.object)]={{"notation",tool.notation ? Json(std::string(*tool.notation)) : Json(nullptr)},
        {"mass",tool.mass ? Json(*tool.mass) : Json(nullptr)},{"parents",std::move(parents)},
        {"member_of",std::move(memberships)}};
  }
  for (const auto &g : recipe.geometry) {
    auto spheres=Json::array();
    for (const auto &s : g.spheres) spheres.push_back({point(s.centre),s.radius});
    geometry[warm::key(g.object)]={{"centre",point(g.centroid)},{"spheres",std::move(spheres)}};
  }
  for (const auto &row : recipe.structural_occurrences)
    occurrences.push_back({row.id.entry,row.id.path,row.node,warm::key(row.definition)});
  for (const auto &row : recipe.focal_fields) focus.push_back({int(row.kind),warm::key(row.object)});
  const bool composed=recipe.recipe_version==3;
  for (const auto &row : recipe.nodes) {
    auto item=Json::array({row.parent,int(row.role)});
    if (composed) item.push_back(*row.units);
    nodes.push_back(std::move(item));
  }
  Json result={{"tools",std::move(tools)},{"geometry",std::move(geometry)},
               {"occurrences",std::move(occurrences)},{"focus",std::move(focus)},{"nodes",std::move(nodes)}};
  if (composed) {
    auto frames=Json::array();
    for (const auto &row : recipe.structural_occurrences)
      if (row.frame)
        frames.push_back({row.id.entry,row.frame->parent ? Json(*row.frame->parent) : Json(nullptr),
            row.frame->exact_mass});
    if (!frames.empty()) result["organizing_frames"]=std::move(frames);
    auto &selections=result["selections"]=Json::array();
    for (const auto &selection : recipe.selections) {
      auto paths=Json::array();
      for (const auto &part : selection.parts) paths.push_back(part.path);
      selections.push_back({selection.entry,int(selection.exposure),std::move(paths)});
    }
  }
  return result;
}
void verify_selectors(const RetainedRestart &saved,const warm::Bundle &recipe) {
  if (saved.letters!=catalogue_letters(recipe) ||
      saved.focus_byte!=catalogue_focus_byte(recipe,saved.population.has_value()))
    throw UsageError("saved catalogue selectors differ from the pinned recipe");
}
warm::Uuid uuid(const Json &value) {
  warm::Uuid id(value.get<std::string>());
  if (id.nil()) throw UsageError("restart identity is empty");
  return id;
}
warm::BundleRef pin(const Json &value) { return {uuid(value.at("selection")),uuid(value.at("revision"))}; }
Json pin(const warm::BundleRef &value) {
  return {{"selection",value.selection.str()},{"revision",value.revision.str()}};
}
warm::ObjectKey public_object(const Json &value) {
  const auto text=value.get<std::string>();
  const auto slash=text.find('/');
  if (slash==std::string::npos || !warm::Uuid(text.substr(0,slash)).nil())
    throw UsageError("restart requires public definitions");
  const auto decoded=codec::decode_token_id(text.substr(slash+1));
  if (!decoded) throw UsageError("invalid restart definition address");
  return {{},*decoded};
}
field::FrameAnchor coordinates(const Json &value) {
  if (!value.is_array() || value.size()!=3) throw UsageError("restart coordinates require three components");
  return value.get<field::FrameAnchor>();
}

// The letter projection's formatter also enforces its current two-ordinal
// path shape. The packed adapter names the same IDs for arbitrary paths.
std::string packed_occurrence_text(const assembly::OccurrenceKey &key) {
  auto text = std::string(key.study.str()) + "/" + std::to_string(key.source.entry);
  for (auto ordinal : key.source.path) text += "/" + std::to_string(ordinal);
  return text;
}

Json recovery(const RetainedRestart &saved) {
  return {{"catalogue",pin(saved.catalogue)},{"recipe",pin(saved.recipe)},
          {"letters",saved.letters},{"revisions",saved.revisions}};
}

Json compact_manifest(const RetainedRestart &saved) {
  auto clones=Json::array();
  for (const auto &clone : saved.population->clones)
    clones.push_back({{"entry",clone.entry},{"template_entry",clone.template_entry}});
  return {{"study",saved.study.str()},{"frame",saved.state.frame},
      {"exposure",saved.exposure==warm::Exposure::Parts ? "parts" : "aggregate"},
      {"focus_byte",nullptr},{"position_order",position_order},{"recovery",recovery(saved)},
      {"population",{{"insertion_slots",saved.population->insertion_slots},{"clones",std::move(clones)}}}};
}

using RevisionPins = std::map<warm::ObjectKey,warm::Uuid>;
RevisionPins saved_pins(const Json &revisions, const warm::Bundle &recipe) {
  if (!revisions.is_object() || revisions.size()!=recipe.tools.size())
    throw UsageError("saved catalogue differs from the retained sources");
  RevisionPins pins;
  for (const auto &tool : recipe.tools) {
    const auto at=revisions.find(warm::key(tool.ref.object));
    if (at==revisions.end()) throw UsageError("saved catalogue pin is missing");
    pins.emplace(tool.ref.object,uuid(*at));
  }
  return pins;
}

std::vector<assembly::PreparedRestartPosition> population_bindings(const RetainedRestart &saved,
    const warm::Bundle &recipe, const RevisionPins &pins, std::size_t expected) {
  using Paths = std::vector<const warm::StructuralOccurrence *>;
  std::map<std::uint64_t,Paths> declared;
  for (const auto &selection : recipe.selections) declared.try_emplace(selection.entry);
  for (const auto &row : recipe.structural_occurrences)
    if (row.id.path.empty()==(saved.exposure==warm::Exposure::Aggregate))
      declared.at(row.id.entry).push_back(&row);
  std::map<std::uint64_t,const Paths *> live;
  for (auto &[entry,paths] : declared) {
    std::sort(paths.begin(),paths.end(),[](auto *a,auto *b) { return a->id<b->id; });
    if (paths.empty()) throw UsageError("saved exposure has an incomplete declared occurrence");
    live.emplace(entry,&paths);
  }
  if (saved.population->clones.size()>saved.population->insertion_slots)
    throw UsageError("restart clone reserve exceeded");
  for (const auto &clone : saved.population->clones) {
    const auto original=declared.find(clone.template_entry);
    if (original==declared.end() || !live.emplace(clone.entry,&original->second).second)
      throw UsageError("invalid restart clone binding");
  }
  std::size_t count=0;
  for (const auto &[entry,paths] : live) {
    if (paths->size()>expected-count) throw UsageError("saved position count differs from the restart bindings");
    count+=paths->size();
  }
  if (count!=expected) throw UsageError("saved position count differs from the restart bindings");
  std::vector<assembly::PreparedRestartPosition> rows;
  rows.reserve(count);
  for (const auto &[entry,paths] : live) for (const auto *row : *paths)
    rows.push_back({{entry,row->id.path},{row->definition,pins.at(row->definition)},
                    retained_population_units(recipe.nodes.at(row->node)),{}});
  return rows;
}

// The packed selection addresses actual rows, including paths that coexist
// with their construction ancestors. Space bindings define exposed levels.
class PackedBindings {
 public:
  PackedBindings(const RetainedRestart &saved, const warm::Bundle &recipe)
      : packed_(*saved.packed) {
    for (const auto &root : recipe.selections)
      if (!live_.emplace(root.entry, root.entry).second)
        throw UsageError("duplicate packed checkpoint declaration");
    for (const auto &row : recipe.structural_occurrences)
      if (!live_.count(row.id.entry) || !rows_.emplace(row.id, &row).second)
        throw UsageError("invalid packed checkpoint declaration");
    for (const auto &clone : saved.population->clones) {
      if (!rows_.count({clone.template_entry,{}}) ||
          !live_.emplace(clone.entry, clone.template_entry).second)
        throw UsageError("invalid restart clone binding");
    }
  }

  std::vector<PackedOccurrence> uniform(warm::Exposure exposure,
                                        const std::vector<std::uint64_t> *entries = nullptr) const {
    std::vector<PackedOccurrence> selected;
    for (const auto &[entry, original] : live_) {
      if (entries && !std::binary_search(entries->begin(),entries->end(),entry)) continue;
      const auto start = selected.size();
      for (auto row = rows_.lower_bound({original,{}});
           row != rows_.end() && row->first.entry == original; ++row) {
        if (row->first.path.empty() == (exposure == warm::Exposure::Aggregate))
          selected.push_back({{entry,row->first.path},std::uint32_t(row->second->node)});
      }
      if (selected.size() == start) return {};
    }
    return selected;
  }

  std::vector<assembly::PreparedRestartPosition> resolve(
      const std::vector<PackedOccurrence> &selection, const RevisionPins &pins) const {
    std::vector<assembly::PreparedRestartPosition> positions;
    positions.reserve(selection.size());
    for (const auto &selected : selection) {
      const auto original = live_.find(selected.id.entry);
      if (original == live_.end() || selected.node >= packed_.space.size() ||
          (!positions.empty() && !(positions.back().occurrence < selected.id)))
        throw UsageError("invalid packed checkpoint occurrence selection");
      const auto row = rows_.find({original->second,selected.id.path});
      if (row == rows_.end()) throw UsageError("packed checkpoint occurrence path is undeclared");
      if (packed_.disclosed && selected.node!=std::uint32_t(row->second->node))
        throw UsageError("packed checkpoint occurrence node differs from the declaration");
      const auto &object = row->second->definition;
      positions.push_back({selected.id,{object,pins.at(object)},packed_.space[selected.node].units,{}});
    }
    return positions;
  }

 private:
  const PackedRestartTemplate &packed_;
  std::map<std::uint64_t,std::uint64_t> live_;
  std::map<warm::OccurrenceId,const warm::StructuralOccurrence *> rows_;
};

std::string fingerprint(const RetainedRestart &saved, const warm::Bundle &recipe,
                        const std::vector<assembly::PreparedRestartPosition> &bindings) {
  auto rows=Json::array();
  for (const auto &binding : bindings)
    rows.push_back({binding.occurrence.entry,binding.occurrence.path,
        warm::key(binding.definition.object),binding.definition.revision.str(),binding.units});
  const auto canonical=Json::to_cbor(Json{{"manifest",compact_manifest(saved)},
      {"structure",structure(recipe)},{"bindings",std::move(rows)}});
  llvm::SHA256 hash;
  hash.update(llvm::StringRef("hcp.retained.checkpoint-structure-and-bindings.v1\n"));
  hash.update(llvm::ArrayRef<std::uint8_t>(canonical));
  std::string hex;
  hex.reserve(64);
  constexpr auto digits="0123456789abcdef";
  for (const auto byte : hash.final()) {
    hex.push_back(digits[byte>>4]);
    hex.push_back(digits[byte&15]);
  }
  return hex;
}

#include "live_restart_packed.inc"

std::vector<assembly::PreparedRestartPosition> verify_compact_bindings(
    const RetainedRestart &saved, const warm::Bundle &recipe, const RevisionPins &pins) {
  const auto &compact=*saved.compact;
  if (saved.packed) {
    const PackedBindings bindings(saved,recipe);
    const auto &active = saved.packed->active;
    const auto implicit = active.empty() ? bindings.uniform(saved.exposure) : std::vector<PackedOccurrence>{};
    const auto &selected = active.empty() ? implicit : active;
    if (selected.size() != compact.xyz.size())
      throw UsageError("saved position count differs from the restart bindings");
    auto rows = bindings.resolve(selected,pins);
    if (saved.packed->disclosed) bindings.resolve(*saved.packed->disclosed,pins);
    if (compact.fingerprint != packed_binding_digest(rows,selected,saved.packed->disclosed))
      throw UsageError("saved catalogue structure or occurrence bindings differ");
    return rows;
  }
  auto rows=population_bindings(saved,recipe,pins,compact.xyz.size());
  const auto expected=fingerprint(saved,recipe,rows);
  if (compact.fingerprint!=expected)
    throw UsageError("saved catalogue structure or occurrence bindings differ");
  return rows;
}

void verify_pinned_recipe(const RetainedRestart &saved, const warm::Bundle &recipe,
                          const warm::BundleRef &ref) {
  if (recipe.ref.selection!=ref.selection || recipe.ref.revision!=ref.revision)
    throw UsageError("saved recipe differs from the selected catalogue revision");
  const auto pins = revisions(recipe);
  if (saved.packed) {
    if (saved.packed->manifest != template_manifest(saved, recipe, pins))
      throw UsageError("shared checkpoint template differs from the exact warm publication");
  } else {
    verify_selectors(saved,recipe);
    if (saved.revisions!=pins)
      throw UsageError("saved recipe differs from the selected catalogue revision");
  }
}
}

RetainedRestart read_retained_restart(const std::string &path) {
  try {
    std::ifstream input(path,std::ios::binary | std::ios::ate);
    if (!input) throw UsageError("restart file is unavailable");
    const auto size=input.tellg();
    input.seekg(0);
    if (size >= std::streamoff(packed_magic.size()) && read_bytes(input, packed_magic.size()) == packed_magic)
      return read_packed_checkpoint(input, path);
    if (size<=0 || size>std::streamoff(maximum_bytes))
      throw UsageError("restart file has an unsupported size");
    std::string data(std::size_t(size),'\0');
    input.seekg(0);
    if (!input.read(data.data(),size)) throw UsageError("restart file could not be read");
    const auto file=Json::parse(data);
    const auto &version=file.at("version");
    if (file.at("schema")!=schema || (version!=1 && version!=2 && version!=3 && version!=4))
      throw UsageError("unsupported restart format");
    const auto &pins=version==4 ? file.at("recovery") : file;
    RetainedRestart out;
    if (version!=1) {
      const auto &value=file.at("dt");
      if (!value.is_number()) throw UsageError("invalid restart timestep");
      out.dt=value.get<double>();
      if (!(out.dt>0 && std::isnormal(out.dt))) throw UsageError("invalid restart timestep");
    }
    out.study=uuid(file.at("study"));
    out.catalogue=pin(pins.at("catalogue"));
    out.recipe=pin(pins.at("recipe"));
    if (!file.at("saved_tick").is_number_unsigned()) throw UsageError("invalid saved tick");
    out.tick=file.at("saved_tick").get<std::uint64_t>();
    const auto exposure=file.at("exposure");
    if (exposure!="aggregate" && exposure!="parts") throw UsageError("invalid restart exposure");
    out.exposure=exposure=="parts" ? warm::Exposure::Parts : warm::Exposure::Aggregate;
    out.letters=pins.at("letters").get<std::vector<std::string>>();
    if (out.letters.empty()) throw UsageError("restart catalogue is empty");
    if (!file.at("focus_byte").is_null()) out.focus_byte=file.at("focus_byte").get<std::string>();
    if (version==3 || version==4) {
      const auto &population=file.at("population");
      const auto &slots=population.at("insertion_slots");
      const auto &clones=population.at("clones");
      if (out.focus_byte || !slots.is_number_unsigned() || slots.get<std::uint64_t>()>(1<<20) ||
          !clones.is_array() || clones.size()>slots.get<std::uint64_t>())
        throw UsageError("invalid retained population restart");
      out.population.emplace();
      out.population->insertion_slots=slots.get<std::uint64_t>();
      for (const auto &row : clones) {
        const auto &entry=row.at("entry"), &original=row.at("template_entry");
        if (!entry.is_number_unsigned() || !original.is_number_unsigned() ||
            (!out.population->clones.empty() && out.population->clones.back().entry>=entry.get<std::uint64_t>()))
          throw UsageError("invalid restart clone mapping");
        out.population->clones.push_back({entry.get<std::uint64_t>(),original.get<std::uint64_t>()});
      }
    }
    out.revisions=pins.at("revisions");
    out.state.frame=coordinates(file.at("frame"));
    const auto &positions=file.at("positions");
    if (!positions.is_array() || positions.empty()) throw UsageError("restart positions are missing");
    if (version==4) {
      if (file.at("position_order")!=position_order) throw UsageError("unsupported restart position order");
      auto digest=file.at("structure_and_bindings_sha256").get<std::string>();
      if (digest.size()!=64 || digest.find_first_not_of("0123456789abcdef")!=std::string::npos)
        throw UsageError("invalid restart binding fingerprint");
      out.compact.emplace(CompactRestartPositions{std::move(digest),{}});
      out.compact->xyz.reserve(positions.size());
      for (const auto &row : positions) out.compact->xyz.push_back(coordinates(row));
      return out;
    }
    out.structure=file.at("structure");
    for (const auto &row : positions) {
      if (!row.at("entry").is_number_unsigned() || !row.at("path").is_array())
        throw UsageError("invalid restart occurrence");
      warm::OccurrenceId id{row.at("entry").get<std::uint64_t>(),{}};
      for (const auto &ordinal : row.at("path")) {
        if (!ordinal.is_number_unsigned() || ordinal.get<std::uint64_t>()>UINT32_MAX)
          throw UsageError("invalid restart path");
        id.path.push_back(ordinal.get<std::uint32_t>());
      }
      out.state.positions.push_back({std::move(id), {public_object(row.at("definition")),uuid(row.at("revision"))},
          row.at("units").get<double>(),coordinates(row.at("position"))});
    }
    return out;
  } catch (const Json::exception &) {
    throw UsageError("invalid restart file");
  } catch (const warm::Error &) {
    throw UsageError("invalid restart identity");
  }
}

void read_retained_recovery(RetainedRestart &saved) {
  try {
    decode_recovery(saved);
  } catch (const Json::exception &) {
    throw UsageError("invalid packed checkpoint recovery");
  } catch (const warm::Error &) {
    throw UsageError("invalid packed checkpoint recovery identity");
  }
}

void verify_retained_catalogue(const RetainedRestart &saved, const warm::Bundle &catalogue,
                               const std::vector<std::string> &requested_letters) {
  if (!saved.compact || catalogue.recipe_version!=2)
    throw UsageError("configured warm recovery requires a compact population and structural catalogue");
  if (!requested_letters.empty() && requested_letters != catalogue_letters(catalogue))
    throw UsageError("requested catalogue differs from the restart file");
  verify_pinned_recipe(saved,catalogue,saved.catalogue);
  verify_compact_bindings(saved,catalogue,saved_pins(saved.packed ? revisions(catalogue) : saved.revisions,catalogue));
}

assembly::PreparedRestart prepare_retained_restart(const RetainedRestart &saved,const warm::Bundle &recipe) {
  verify_pinned_recipe(saved,recipe,saved.recipe);
  if (saved.compact) {
    auto rows=verify_compact_bindings(saved,recipe,saved_pins(saved.packed ? revisions(recipe) : saved.revisions,recipe));
    for (std::size_t i=0; i<rows.size(); ++i) rows[i].position=saved.compact->xyz[i];
    return {saved.state.frame,std::move(rows)};
  }
  if (saved.structure!=structure(recipe))
    throw UsageError("saved catalogue structure differs from the selected recipe");
  return saved.state;
}
assembly::PreparedRestart transfer_folded_seed(const RetainedRestart &saved,
    const warm::Bundle &original,const warm::Bundle &target) {
  if (!saved.composed() || saved.tick || saved.packed->wide ||
      !saved.packed->disclosed->empty() || !saved.population || !saved.population->clones.empty() ||
      original.recipe_version!=3 || target.recipe_version!=3)
    throw UsageError("seed transfer requires a folded FP32 tick-zero checkpoint");
  auto pose=prepare_retained_restart(saved,original);
  if (std::any_of(target.structural_occurrences.begin(),target.structural_occurrences.end(),
                  [](const auto &row) { return row.frame.has_value(); })) {
    if (pose.frame!=field::FrameAnchor{})
      throw UsageError("organizing seed requires the common origin");
    std::map<warm::ObjectKey,const warm::Tool *> tools;
    for (const auto &tool : target.tools) tools.emplace(tool.ref.object,&tool);
    for (const auto &tool : original.tools) {
      const auto found=tools.find(tool.ref.object);
      if (found==tools.end() || !(found->second->ref==tool.ref) ||
          found->second->epoch!=tool.epoch || warm::tool_body(*found->second)!=warm::tool_body(tool))
        throw UsageError("organizing seed requires the original exact source definitions");
    }
    std::map<std::uint64_t,assembly::PreparedRestartPosition> original_positions;
    for (auto &position : pose.positions)
      if (!position.occurrence.path.empty() ||
          !original_positions.emplace(position.occurrence.entry,std::move(position)).second)
        throw UsageError("organizing seed requires distinct folded roots");
    std::vector<const warm::StructuralOccurrence *> roots;
    for (const auto &root : target.structural_occurrences)
      if (root.id.path.empty()) roots.push_back(&root);
    std::sort(roots.begin(),roots.end(),[](auto left,auto right) {
      return std::tie(left->node,left->id.entry)<std::tie(right->node,right->id.entry);
    });
    struct WeightedPosition {
      field::FrameAnchor sum{};
      std::uint64_t mass{};
    };
    const auto retained=[](double coordinate) {
      const auto bits=checkpoint_bits<std::uint32_t>(static_cast<float>(coordinate));
      return double(checkpoint_bits<float>((bits+((bits>>1)&1U))&0xfffffffeU));
    };
    std::map<std::uint64_t,WeightedPosition> children;
    pose.positions.clear();
    for (const auto *row : roots) {
      if (!row->frame) throw UsageError("organizing seed requires a frame for each root");
      const auto &tool=*tools.at(row->definition);
      field::FrameAnchor xyz{};
      const auto original_position=original_positions.find(row->id.entry);
      if (tool.mass) {
        if (original_position==original_positions.end() || !(original_position->second.definition==tool.ref))
          throw UsageError("organizing seed letter occurrence or definition differs");
        xyz=original_position->second.position;
        original_positions.erase(original_position);
      } else {
        const auto &members=children.at(row->id.entry);
        if (members.mass!=row->frame->exact_mass)
          throw UsageError("organizer's seeded mass differs from its children");
        if (row->frame->parent)
          for (std::size_t axis=0; axis<xyz.size(); ++axis)
            xyz[axis]=retained(members.sum[axis]/double(members.mass));
      }
      if (row->frame->parent) {
        auto &members=children[*row->frame->parent];
        members.mass+=row->frame->exact_mass;
        for (std::size_t axis=0; axis<xyz.size(); ++axis)
          members.sum[axis]+=xyz[axis]*double(row->frame->exact_mass);
      }
      pose.positions.push_back({row->id,tool.ref,*target.nodes.at(row->node).units,xyz});
    }
    if (!original_positions.empty())
      throw UsageError("organizing seed would leave an original letter unbound");
    std::sort(pose.positions.begin(),pose.positions.end(),
        [](const auto &left,const auto &right) { return left.occurrence<right.occurrence; });
    return pose;
  }
  auto baseline=structure(original);
  const auto destination=structure(target);
  auto &nodes=baseline.at("nodes");
  const auto &next=destination.at("nodes");
  if (nodes.size()!=next.size()) throw UsageError("seed transfer space topology differs");
  for (std::size_t i=0;i<nodes.size();++i) nodes[i][2]=next[i][2];
  if (baseline!=destination || revisions(original)!=revisions(target) ||
      pose.frame!=field::FrameAnchor{} || pose.positions.size()!=target.selections.size())
    throw UsageError("seed transfer requires the same folded composition and definition pins");
  std::map<std::uint64_t,int> roots;
  for (const auto &row : target.structural_occurrences)
    if (row.id.path.empty()) roots.emplace(row.id.entry,row.node);
  for (auto &row : pose.positions) {
    if (!row.occurrence.path.empty()) throw UsageError("seed transfer requires folded roots");
    row.units=*target.nodes.at(roots.at(row.occurrence.entry)).units;
  }
  return pose;
}

void rebind_retained_revisions(const RetainedRestart &saved,warm::Bundle &recipe) {
  if (!saved.packed) verify_selectors(saved,recipe);
  if (!saved.compact && saved.structure!=structure(recipe))
    throw UsageError("saved catalogue structure differs from the selected recipe");
  try {
    const auto pins=saved_pins(saved.revisions,recipe);
    if (saved.packed && saved.packed->manifest != template_manifest(saved, recipe, saved.revisions))
      throw UsageError("shared checkpoint template differs from the retained sources");
    if (saved.compact) verify_compact_bindings(saved,recipe,pins);
    const auto rebind=[&](warm::ToolRef &ref) { ref.revision=pins.at(ref.object); };
    for (auto &tool : recipe.tools) {
      rebind(tool.ref);
      for (auto &parent : tool.parents) rebind(parent.target);
      for (auto &group : tool.member_of) rebind(group);
    }
  } catch (const Json::exception &) {
    throw UsageError("invalid catalogue revision");
  } catch (const warm::Error &) {
    throw UsageError("invalid catalogue revision");
  }
  recipe.ref=saved.catalogue;
}

CheckpointSave save_retained_restart(const std::string &path,const CompletedState &state,
    const warm::Bundle &recipe,const warm::BundleRef &catalogue,double dt,
    std::optional<std::uint64_t> insertion_slots, PopulationCheckpoint format,
    const assembly::ActiveAssembly *live) {
  if (live && live->has_composed_field_formulas())
    throw UsageError("V5 cannot save an explicit composed surface");
  const auto name = std::filesystem::path(path).filename().string();
  if (name.rfind("hcp-template-", 0) == 0)
    throw UsageError("checkpoint name is reserved for shared templates");
  const auto &report=state.report;
  if (report.prepared.particles.empty()) throw UsageError("restart positions are missing");
  const bool composed=recipe.recipe_version==3;
  if (composed && (format!=PopulationCheckpoint::Packed || !live ||
      &live->shared_recipe()!=&recipe || live->study()!=report.handle.study ||
      catalogue.selection!=recipe.ref.selection || catalogue.revision!=recipe.ref.revision ||
      insertion_slots.value_or(0)))
    throw UsageError("composed checkpoint requires its live selection and exact warm publication");
  if (composed) {
    try { live->require_complete_composed_cover(); }
    catch (const warm::Error &) {
      throw UsageError("checkpoint disclosure does not cover the pinned composition");
    }
  }
  const bool packed=(insertion_slots || composed) && format==PopulationCheckpoint::Packed;
  const bool wide=report.numerical_profile.wide();
  RetainedRestart saved;
  saved.study=report.handle.study;
  saved.catalogue=catalogue;
  saved.recipe=recipe.ref;
  saved.exposure=report.prepared_exposure.value_or(warm::Exposure::Aggregate);
  if (!packed) saved.letters=catalogue_letters(recipe);
  if (!composed) saved.focus_byte=catalogue_focus_byte(recipe,insertion_slots.has_value());
  saved.revisions=revisions(recipe);
  saved.state.frame=report.frame_anchor;
  const auto pins=saved_pins(saved.revisions,recipe);
  std::vector<assembly::PreparedRestartPosition> bindings;
  std::map<warm::OccurrenceId,const warm::ObjectKey *> declarations;
  if (insertion_slots || composed) {
    saved.population=RetainedPopulationRestart{insertion_slots.value_or(0),report.prepared_clones};
    if (packed) {
      saved.packed.emplace(PackedRestartTemplate{{},{},wide,report.prepared.scales,{},object_selectors(recipe),{}});
      validate_packed_space(saved.packed->space);
      if (composed) {
        auto &disclosed=saved.packed->disclosed.emplace();
        for (std::size_t i=0;i<live->projected_occurrence_count();++i) {
          auto row=live->projected_occurrence(i);
          if (row.active && live->exposure(row.key.source.entry)==warm::Exposure::Parts)
            disclosed.push_back({std::move(row.key.source),std::uint32_t(row.node)});
        }
      }
    } else {
      bindings=population_bindings(saved,recipe,pins,report.prepared.particles.size());
    }
  } else {
    for (const auto &row : recipe.structural_occurrences)
      declarations.emplace(row.id,&row.definition);
  }

  auto positions=Json::array();
  struct CapturedRow {
    PackedOccurrence occurrence;
    const warm::ToolRef *definition;
    std::array<std::uint64_t,3> xyz;
  };
  std::vector<CapturedRow> captured;
  if (packed) captured.reserve(report.prepared.particles.size());
  std::map<std::string,const assembly::Origin *,std::less<>> origins;
  for (const auto &origin : report.origins) {
    const auto id = packed ? packed_occurrence_text(origin.occurrence)
                           : assembly::occurrence_text(origin.occurrence);
    if (!origins.emplace(id,&origin).second && packed)
      throw UsageError("duplicate packed checkpoint provenance");
  }
  for (const auto &particle : report.prepared.particles) {
    const auto &body=particle.occurrence;
    const auto at=origins.find(std::string_view(body.id));
    if (at==origins.end() || !at->second->shared)
      throw UsageError("restart requires pinned catalogue occurrences");
    const auto &origin=*at->second;
    if (packed && origin.occurrence.study != saved.study)
      throw UsageError("packed checkpoint occurrence belongs to a different study");
    const auto units=report.prepared.scales.at(body.study_node).units;
    field::FrameAnchor position;
    std::array<std::uint64_t,3> bits{};
    for (int axis=0; axis<3; ++axis)
      if (const auto index=(field::kPosX+axis)*report.prepared.capacity+body.slot; packed) {
        if (wide) {
          position[axis]=report.particles64.at(index);
          bits[axis]=checkpoint_bits<std::uint64_t>(position[axis]);
        } else {
          const auto narrow=checkpoint_bits<std::uint32_t>(report.particles.at(index));
          position[axis]=widen_checkpoint_float(narrow);
          bits[axis]=narrow;
        }
      } else {
        position[axis]=report.particle_value(index);
      }
    if (saved.population) {
      if (!std::all_of(position.begin(),position.end(),[](double value) { return std::isfinite(value); }))
        throw UsageError("completed restart position is nonfinite");
      if (packed) {
        captured.push_back({{origin.occurrence.source,std::uint32_t(body.study_node)},&*origin.shared,bits});
      } else {
        const auto &binding=bindings.at(positions.size());
        if (!(origin.occurrence.source==binding.occurrence && *origin.shared==binding.definition &&
              units==binding.units))
          throw UsageError("completed positions differ from the ordered restart bindings");
        positions.push_back(position);
      }
    } else {
      const auto declared=declarations.find(origin.occurrence.source);
      const auto revision=pins.find(origin.shared->object);
      if (declared==declarations.end() || !(*declared->second==origin.shared->object) ||
          revision==pins.end() || !(revision->second==origin.shared->revision))
        throw UsageError("restart requires pinned catalogue occurrences");
      positions.push_back({{"entry",origin.occurrence.source.entry},{"path",origin.occurrence.source.path},
          {"definition",warm::key(origin.shared->object)},{"revision",origin.shared->revision.str()},
          {"units",units},{"position",position}});
    }
  }
  try {
    if (packed) {
      std::sort(captured.begin(),captured.end(),[](const auto &a,const auto &b) {
        return a.occurrence.id < b.occurrence.id;
      });
      auto &active = saved.packed->active;
      std::vector<std::array<std::uint64_t,3>> xyz;
      active.reserve(captured.size());
      xyz.reserve(captured.size());
      for (const auto &row : captured) {
        active.push_back(row.occurrence);
        xyz.push_back(row.xyz);
      }
      const PackedBindings resolver(saved,recipe);
      bindings = resolver.resolve(active,pins);
      for (std::size_t i=0; i<captured.size(); ++i)
        if (!(bindings[i].definition == *captured[i].definition))
          throw UsageError("completed positions differ from the ordered restart bindings");
      const auto digest = packed_binding_digest(bindings,active,saved.packed->disclosed);
      if (!composed && active == resolver.uniform(saved.exposure)) active.clear();
      return write_packed_checkpoint(path,saved,recipe,digest,xyz,state.tick,dt);
    }
    auto file=saved.population ? compact_manifest(saved) : recovery(saved);
    file["schema"]=schema;
    file["version"]=saved.population ? 4 : 2;
    file["dt"]=dt;
    file["saved_tick"]=state.tick;
    file["positions"]=std::move(positions);
    if (saved.population) {
      file["structure_and_bindings_sha256"]=fingerprint(saved,recipe,bindings);
    } else {
      file["study"]=saved.study.str();
      file["exposure"]=saved.exposure==warm::Exposure::Parts ? "parts" : "aggregate";
      file["focus_byte"]=saved.focus_byte ? Json(*saved.focus_byte) : Json(nullptr);
      file["structure"]=structure(recipe);
      file["frame"]=saved.state.frame;
    }
    write_atomic(path,file,maximum_bytes,saved.population ? JsonLayout::Compact : JsonLayout::Indented);
    return CheckpointSave::Saved;
  } catch (const std::length_error &) {
    throw UsageError("restart file exceeds the " + std::to_string(maximum_bytes) + " byte limit");
  } catch (const UsageError &) {
    throw;
  } catch (const std::exception &) {
    throw UsageError("restart file could not be saved");
  }
}

assembly::PreparedStudySubmission retained_restart_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source,const RetainedRestart &saved,field::HostPath path,
    field::PreparedMotion motion, field::RetainedResponse response, field::RetainedRounding rounding,
    field::RetainedFrameTransport transport) {
  if (source->has_composed_field_formulas())
    throw UsageError("V5 cannot restore into an explicit composed surface");
  if (source->study()!=saved.study) throw UsageError("restart belongs to a different study");
  const bool composed=saved.composed();
  if (composed!=(source->shared_recipe().recipe_version==3))
    throw UsageError("checkpoint recipe version differs from the prepared study");
  auto state=prepare_retained_restart(saved,source->shared_recipe());
  bool composed_organizers=false;
  if (composed) {
    auto selections=source->shared_recipe().selections;
    std::map<std::uint64_t,warm::Selection *> entries;
    for (auto &entry : selections) {
      entry.exposure=warm::Exposure::Aggregate;
      entry.parts.clear();
      entries.emplace(entry.entry,&entry);
    }
    for (const auto &row : *saved.packed->disclosed) {
      auto &entry=*entries.at(row.id.entry);
      entry.exposure=warm::Exposure::Parts;
      entry.parts.push_back(row.id);
    }
    try {
      source=std::make_shared<const assembly::ActiveAssembly>(source->select_composed(std::move(selections)));
      source->require_complete_composed_cover();
    } catch (const warm::Error &) {
      throw UsageError("checkpoint disclosure does not cover the pinned composition");
    }
    const auto matches_positions=[&](bool include_organizers) {
      std::size_t position=0;
      for (std::size_t i=0;i<source->projected_occurrence_count();++i) {
        const auto row=source->projected_occurrence(i);
        if (!row.active || (!include_organizers && !row.composition->represented_mass)) continue;
        if (position>=state.positions.size() ||
            !(state.positions[position].occurrence==row.key.source)) return false;
        ++position;
      }
      return position==state.positions.size();
    };
    composed_organizers=motion==field::PreparedMotion::DirectTarget && !saved.packed->wide &&
        matches_positions(true);
    // Earlier V5 files can contain a disclosure without a pose for a
    // zero-residual occurrence. Keep their original particle bindings.
    if (!composed_organizers && !matches_positions(false))
      throw UsageError("saved positions differ from the composed disclosure");
  }
  if (saved.population) {
    auto exposure=saved.exposure;
    const bool subset=!composed && saved.packed && !saved.packed->active.empty();
    std::vector<std::uint64_t> declared;
    if (subset) {
      const auto &active=saved.packed->active;
      exposure=active.front().id.path.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
      for (const auto &row : active)
        if (declared.empty() || declared.back()!=row.id.entry) declared.push_back(row.id.entry);
      const PackedBindings bindings(saved,source->shared_recipe());
      if (active!=bindings.uniform(exposure,&declared))
        throw UsageError("checkpoint population requires one complete exposure for every live root");
      for (const auto &clone : saved.population->clones)
        if (!std::binary_search(declared.begin(),declared.end(),clone.entry))
          throw UsageError("checkpoint clone is missing from the live population");
      const auto &clones=saved.population->clones;
      declared.erase(std::remove_if(declared.begin(),declared.end(),[&](auto entry) {
        const auto clone=std::lower_bound(clones.begin(),clones.end(),entry,[](const auto &row,auto id) {
          return row.entry<id;
        });
        return clone!=clones.end() && clone->entry==entry;
      }),declared.end());
    }
    // Files whose coordinates require FP64 retain that backing on restart.
    const auto exact_float = [](const auto &row) {
      return std::all_of(row.position.begin(),row.position.end(),field::NumericalProfile::exact_float);
    };
    const bool fp32 = saved.packed ? !saved.packed->wide
        : std::all_of(state.positions.begin(),state.positions.end(),exact_float);
    const bool retained = motion==field::PreparedMotion::DirectTarget && fp32;
    if (!retained && rounding==field::RetainedRounding::Directional)
      throw UsageError("directional rounding requires a retained FP32 checkpoint");
    if (transport==field::RetainedFrameTransport::Requested && (!retained || !composed))
      throw UsageError("requested frame transport requires a composed retained FP32 checkpoint");
    const auto profile = retained ? field::NumericalProfile::retained(rounding,transport)
                                  : field::NumericalProfile::trial();
    auto request=retained_population_submission(std::move(source),path,saved.population->insertion_slots,
        composed ? std::nullopt : std::optional{exposure},motion,profile,
        saved.population->clones,subset ? &declared : nullptr,composed_organizers,response);
    if (saved.packed && !std::equal(saved.packed->space.begin(),saved.packed->space.end(),
          request.bindings.layout.begin(),request.bindings.layout.end(),[](const auto &a,const auto &b) {
            return a.node.parent == b.node.parent && a.node.role == b.node.role && a.units == b.units;
          }))
      throw UsageError("checkpoint space differs from the prepared catalogue space");
    request.restart=std::move(state);
    return request;
  }
  if (source->exposure(source->shared_recipe().selections.front().entry)!=warm::Exposure::Aggregate)
    source=std::make_shared<const assembly::ActiveAssembly>(source->expose_all(warm::Exposure::Aggregate));
  std::vector<std::uint64_t> entries;
  for (const auto &row : state.positions)
    if (entries.empty() || entries.back()!=row.occurrence.entry) entries.push_back(row.occurrence.entry);
  auto request=editable_retained_catalogue_submission(std::move(source),entries.front(),path);
  request.lod_alternative->initially_live=std::move(entries);
  request.lod_alternative->initial_exposure=saved.exposure;
  request.restart=std::move(state);
  return request;
}
}
