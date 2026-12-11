#include "assembly/letter_projection.h"
#include "assembly/projection_access.h"
#include "assembly/preparation_work.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <map>
#include <new>
#include <set>

namespace assembly {
namespace {
void need(bool condition, const char *message) {
  if (!condition) throw warm::Error(message);
}
struct OccurrenceIdLess {
  using is_transparent = void;
  bool operator()(const warm::OccurrenceId &a, const warm::OccurrenceId &b) const {
    return a < b;
  }
};
struct ToolKeyLess {
  using is_transparent = void;
  bool operator()(const warm::ObjectKey &a, const warm::ObjectKey &b) const {
    return a < b;
  }
};
// The index is local to normalization/projection; neither mutates source tools.
// Keys borrow the same stable objects as the mapped Tool pointers.
using Tools = std::map<std::reference_wrapper<const warm::ObjectKey>,
                       const warm::Tool *, ToolKeyLess>;
Tools index(const warm::Bundle &b) {
  Tools tools;
  for (const auto &t : b.tools)
    need(tools.emplace(std::cref(t.ref.object), &t).second,
         "duplicate definition identity");
  return tools;
}
const warm::Tool &get(const Tools &tools, const warm::ToolRef &ref) {
  auto it = tools.find(ref.object);
  need(it != tools.end() && it->second->ref == ref,
       "missing or inconsistent projection revision");
  return *it->second;
}
void core(const warm::Tool &t) {
  need(t.ref.object.scope.nil() &&
           warm::address_text(t.ref.object.address).substr(0, 2) == "00",
       "character/byte/nibble is not a shared core definition");
}
unsigned hex(char c) {
  if (c >= '0' && c <= '9') return unsigned(c - '0');
  if (c >= 'A' && c <= 'F') return unsigned(c - 'A' + 10);
  throw warm::Error("core notation is not canonical uppercase hex");
}
std::string bytes(const warm::Tool &t) {
  core(t);
  need(t.notation && !t.notation->empty() && t.notation->size() % 2 == 0,
       "missing/malformed core byte notation");
  std::string out;
  for (std::size_t i = 0; i < t.notation->size(); i += 2)
    out += char((hex((*t.notation)[i]) << 4) | hex((*t.notation)[i + 1]));
  return out;
}
void scalar(const std::string &s) {
  need(!s.empty() && s.size() <= 4, "source character is not one UTF-8 scalar");
  const auto first = static_cast<unsigned char>(s[0]);
  std::size_t width;
  std::uint32_t value, minimum;
  if (first < 0x80) {
    width = 1;
    value = first;
    minimum = 0;
  } else if (first >= 0xC2 && first <= 0xDF) {
    width = 2;
    value = first & 31;
    minimum = 0x80;
  } else if (first >= 0xE0 && first <= 0xEF) {
    width = 3;
    value = first & 15;
    minimum = 0x800;
  } else if (first >= 0xF0 && first <= 0xF4) {
    width = 4;
    value = first & 7;
    minimum = 0x10000;
  } else
    throw warm::Error("invalid UTF-8 leading byte");
  need(s.size() == width, "source character UTF-8 width mismatch");
  for (std::size_t i = 1; i < width; ++i) {
    const auto c = static_cast<unsigned char>(s[i]);
    need((c & 0xC0) == 0x80, "invalid UTF-8 continuation byte");
    value = (value << 6) | (c & 63);
  }
  need(value >= minimum && value <= 0x10FFFF &&
           !(value >= 0xD800 && value <= 0xDFFF),
       "overlong/surrogate/out-of-range UTF-8 scalar");
}
void byte_definition(const Tools &tools, const warm::Tool &t,
                     unsigned char value) {
  const auto encoded = bytes(t);
  need(encoded.size() == 1 && static_cast<unsigned char>(encoded[0]) == value &&
           t.mass == std::optional<std::uint64_t>(2) && t.parents.size() == 2,
       "byte definition disagrees with recorded UTF-8");
  for (std::size_t i = 0; i < 2; ++i) {
    const auto &p = t.parents[i];
    const auto &n = get(tools, p.target);
    core(n);
    need(p.ordinal == i && p.contribution == 1 &&
             n.mass == std::optional<std::uint64_t>(1) && n.parents.empty() &&
             n.notation && n.notation->size() == 1 &&
             hex((*n.notation)[0]) == (i == 0 ? value >> 4 : value & 15),
         "byte does not retain its two ordered nibble contributions");
  }
}
struct ByteRef {
  std::vector<std::uint32_t> path;
  // The source tool table is stable for the entire expansion consumer call.
  // Published provenance/occurrences still copy their own identities.
  const warm::ToolRef *character, *byte;
};
std::vector<ByteRef> expand(const Tools &tools, const warm::Tool &letter) {
  need(letter.notation && !letter.notation->empty() &&
           !letter.parents.empty() && letter.parents.size() <= UINT32_MAX,
       "missing letter source form/construction");
  std::string exact_form;
  std::vector<ByteRef> out;
  for (std::size_t i = 0; i < letter.parents.size(); ++i) {
    const auto &p = letter.parents[i];
    const auto &c = get(tools, p.target);
    const auto encoded = bytes(c);
    scalar(encoded);
    need(p.ordinal == i && c.mass && *c.mass == encoded.size() * 2 &&
             p.contribution == *c.mass,
         "character ordinal/mass disagrees with UTF-8");
    const bool ascii = encoded.size() == 1;
    need(ascii || c.parents.size() == encoded.size(),
         "missing/malformed recorded byte construction");
    for (std::size_t j = 0; j < encoded.size(); ++j) {
      const auto &ref = ascii ? c.ref : c.parents[j].target;
      byte_definition(tools, get(tools, ref),
                      static_cast<unsigned char>(encoded[j]));
      need(out.size() < std::size_t(INT32_MAX),
           "byte occurrence count overflow");
      out.push_back({{std::uint32_t(i), std::uint32_t(j)}, &c.ref, &ref});
    }
    exact_form += encoded;
  }
  need(std::string_view(exact_form) == std::string_view(*letter.notation),
       "letter source form differs from exact UTF-8 construction");
  need(letter.mass && *letter.mass == out.size() * std::uint64_t(2),
       "byte projection does not conserve exact letter mass");
  return out;
}
Point point(warm::Point p) { return {p.x, p.y, p.z}; }
ScaleRole role(warm::ScaleRole r) {
  switch (r) {
    case warm::ScaleRole::Root:
      return ScaleRole::Root;
    case warm::ScaleRole::PrimaryStep:
      return ScaleRole::PrimaryStep;
    case warm::ScaleRole::SecondaryCompression:
      return ScaleRole::SecondaryCompression;
    case warm::ScaleRole::NamingEquivalent:
      return ScaleRole::NamingEquivalent;
  }
  throw warm::Error("unknown scale role");
}
}  // namespace

warm::Bundle normalize_letters(warm::Bundle b,
                               const std::vector<LetterRequest> &requests) {
  need(b.recipe_version == 1 && b.structural_occurrences.empty() &&
           b.focal_fields.empty(),
       "legacy normalization requires recipe v1");
  need(b.nodes.empty() && b.occurrences.empty() && b.selections.empty(),
       "normalization requires definitions, not an existing occurrence recipe");
  need(!requests.empty() && requests.size() <= std::size_t(INT32_MAX) / 2,
       "empty/oversized letter request");
  const auto tools = index(b);
  const bool parts = std::any_of(
      requests.begin(), requests.end(),
      [](const auto &r) { return r.exposure == warm::Exposure::Parts; });
  b.nodes = {{-1, warm::ScaleRole::Root}};
  if (parts) b.nodes.push_back({0, warm::ScaleRole::PrimaryStep});
  std::set<std::uint64_t> entries;
  for (const auto &r : requests) {
    need(entries.insert(r.entry).second, "duplicate request entry");
    const auto expected = expand(tools, get(tools, r.letter));
    need(r.bytes.size() == expected.size(),
         "missing/extraneous byte placement");
    need(expected.size() < std::size_t(INT32_MAX) - b.occurrences.size(),
         "native occurrence capacity overflow");
    b.occurrences.push_back({{r.entry, {}},
                             r.letter.object,
                             parts ? 1 : 0,
                             r.aggregate.position,
                             r.aggregate.velocity});
    warm::Selection selection{r.entry, r.exposure, {}};
    for (std::size_t i = 0; i < expected.size(); ++i) {
      const auto &v = expected[i];
      need(r.bytes[i].path == v.path, "missing/reordered/repeated byte path");
      const warm::OccurrenceId id{r.entry, {v.path.begin(),v.path.end()}};
      const auto &state = r.bytes[i].initial;
      b.occurrences.push_back(
          {id, v.byte->object, 0, state.position, state.velocity});
      selection.parts.push_back(id);
    }
    b.selections.push_back(std::move(selection));
  }
  warm::validate(b);
  return b;
}

warm::Bundle normalize_structural_letters(
    warm::Bundle b,
    const std::vector<StructuralLetterRequest> &requests) {
  need(b.nodes.empty() && b.occurrences.empty() &&
           b.structural_occurrences.empty() && b.selections.empty(),
       "structural normalization requires definitions only");
  need(b.recipe_version == 1 || b.recipe_version == 2,
       "unsupported recipe version");
  need(!requests.empty() && requests.size() <= std::size_t(INT32_MAX) / 2,
       "empty/oversized letter request");
  b.recipe_version = 2;
  const auto tools = index(b);
  const bool parts = std::any_of(
      requests.begin(), requests.end(),
      [](const auto &r) { return r.exposure == warm::Exposure::Parts; });
  b.nodes = {{-1, warm::ScaleRole::Root}};
  if (parts)
    b.nodes.push_back({0, warm::ScaleRole::PrimaryStep});
  std::set<std::uint64_t> entries;
  for (const auto &r : requests) {
    need(entries.insert(r.entry).second, "duplicate request entry");
    const auto expected = expand(tools, get(tools, r.letter));
    need(expected.size() <
             std::size_t(INT32_MAX) - b.structural_occurrences.size(),
         "native occurrence capacity overflow");
    b.structural_occurrences.push_back(
        {{r.entry, {}}, r.letter.object, parts ? 1 : 0});
    warm::Selection selection{r.entry, r.exposure, {}};
    for (const auto &v : expected) {
      const warm::OccurrenceId id{r.entry, {v.path.begin(),v.path.end()}};
      b.structural_occurrences.push_back({id, v.byte->object, 0});
      selection.parts.push_back(id);
    }
    b.selections.push_back(std::move(selection));
  }
  warm::validate(b);
  return b;
}

bool operator==(const OccurrenceKey &a, const OccurrenceKey &b) {
  return a.study == b.study && a.source == b.source;
}
std::string occurrence_text(const warm::Uuid &study, const warm::OccurrenceId &source) {
  return occurrence_text(study,source,2);
}
std::string occurrence_text(const warm::Uuid &study, const warm::OccurrenceId &source,
                            int recipe_version) {
  need(!study.nil() && recipe_version >= 1 && recipe_version <= 3 &&
           (recipe_version == 3 || source.path.empty() || source.path.size() == 2),
       "invalid occurrence key");
  auto text = std::string(study.str()) + "/" + std::to_string(source.entry);
  for (auto ordinal : source.path) text += "/" + std::to_string(ordinal);
  return text;
}
std::string occurrence_text(const OccurrenceKey &k) {
  return occurrence_text(k.study,k.source);
}
std::string occurrence_text(const OccurrenceKey &k, int recipe_version) {
  return occurrence_text(k.study,k.source,recipe_version);
}

LetterProjection project_letters(const warm::Bundle &b,const warm::Uuid &study) {
  need(b.recipe_version == 1 || b.recipe_version == 2,
       "letter projection requires recipe v1 or v2");
  return project_recipe(b,study);
}

LetterProjection project_recipe(const warm::Bundle &b,const warm::Uuid &study) {
  warm::validate(b);
  const bool composed = b.recipe_version == 3;
  need(b.tools.size() <= UINT32_MAX && b.occurrences.size() <= UINT32_MAX &&
       b.structural_occurrences.size() <= UINT32_MAX,"projection recipe index overflow");
  LetterProjection out;
  out.study_ = study.nil() ? warm::new_uuid() : study;
  out.recipe_ = std::make_shared<warm::Bundle>(b);
  for (const auto &s : b.selections) out.exposures_.push_back(s.exposure);
  const auto tools = index(b);
  // Borrow occurrence IDs and definitions from stable input rows; publication
  // below still copies independent identities.
  struct OccurrenceSource {
    const warm::ObjectKey *definition;
    int node;
    bool active;
    const warm::Occurrence *initial; // Legacy state only; null for structural input.
    const warm::ToolRef *complete_character;
    std::uint32_t source_index, projection_index{};
  };
  std::map<std::reference_wrapper<const warm::OccurrenceId>, OccurrenceSource,
           OccurrenceIdLess> ordered;
  // Borrow stable input definition keys; value ordering still deduplicates them.
  std::set<std::reference_wrapper<const warm::ObjectKey>, ToolKeyLess> used;
  std::map<warm::ObjectKey,std::uint64_t> organizer_masses;
  for (const auto &o : b.occurrences) {
    ordered.emplace(std::cref(o.id), OccurrenceSource{&o.definition, o.node, false, &o, nullptr,
        std::uint32_t(&o-b.occurrences.data())});
    used.insert(std::cref(o.definition));
  }
  for (const auto &o : b.structural_occurrences) {
    ordered.emplace(std::cref(o.id), OccurrenceSource{&o.definition, o.node, false, nullptr, nullptr,
        std::uint32_t(&o-b.structural_occurrences.data())});
    used.insert(std::cref(o.definition));
    if (o.frame && !tools.at(o.definition)->mass) {
      auto &mass=organizer_masses[o.definition];
      mass=std::max(mass,o.frame->exact_mass);
    }
  }
  need(ordered.size()<=UINT32_MAX,"projection owner index overflow");
  std::uint32_t projection_index=0;
  for (auto &entry : ordered) entry.second.projection_index=projection_index++;
  // Temporary lookup metadata borrows only from the stable source tool table.
  // Published records below construct independent identity values.
  struct ProvenanceSource {
    std::uint64_t owner;
    const warm::ToolRef *character;
    std::uint32_t character_ordinal, byte_ordinal;
  };
  std::map<std::reference_wrapper<const warm::OccurrenceId>, ProvenanceSource,
           OccurrenceIdLess> provenance;
  for (const auto &s : b.selections) {
    const warm::OccurrenceId aggregate{s.entry, {}};
    auto &aggregate_source = ordered.at(std::cref(aggregate));
    if (!composed) {
      const auto &letter = *tools.at(*aggregate_source.definition);
      const auto expanded = expand(tools, letter);
      if (letter.parents.size() == 1)
        aggregate_source.complete_character = &letter.parents[0].target;
      for (std::size_t i = 0; i < expanded.size(); ++i) {
        const auto &v = expanded[i];
        need(s.parts[i] == warm::OccurrenceId{s.entry, {v.path.begin(),v.path.end()}},
             "invalid persisted byte path");
        provenance.emplace(
            std::cref(s.parts[i]),
            ProvenanceSource{s.entry, v.character, v.path[0], v.path[1]});
      }
    }
    if (s.exposure == warm::Exposure::Aggregate)
      aggregate_source.active = true;
    else
      for (const auto &part : s.parts)
        ordered.at(std::cref(part)).active = true;
  }
  std::vector<int> levels;
  if (composed) {
    levels.reserve(b.nodes.size());
    for (const auto &node : b.nodes)
      levels.push_back(node.role == warm::ScaleRole::Root ||
                               node.role == warm::ScaleRole::PrimaryStep
                           ? int(levels.size()) : levels[node.parent]);
    out.composition_.reserve(ordered.size());
  }
  if (b.recipe_version == 1)
    out.input_.capacity = int(ordered.size());
  for (const auto &source : used) {
    const auto &id = source.get();
    const auto &t = *tools.at(id);
    Definition d{InputText(warm::key(id)), t.mass ? *t.mass : organizer_masses.at(id), {}, {}, {}};
    const auto geometry = std::find_if(b.geometry.begin(), b.geometry.end(),
                                      [&](const auto &v) { return v.object == id; });
    if (geometry != b.geometry.end()) {
      d.centroid = point(geometry->centroid);
      for (const auto &s : geometry->spheres)
        d.components.push_back({point(s.centre), s.radius});
    }
    for (const auto &p : t.parents)
      d.parents.push_back(
          {InputText(warm::key(p.target.object)), p.ordinal, p.contribution});
    out.structural_input_.definitions.push_back(std::move(d));
  }
  for (const auto &[source_id, o] : ordered) {
    const auto &id = source_id.get();
    const auto &t = *tools.at(*o.definition);
    const auto slot = b.recipe_version == 1 ? int(out.occurrences_.size()) : -1;
    if (composed) {
      std::optional<std::uint32_t> parent;
      if (!id.path.empty()) {
        const warm::OccurrenceId prefix{id.entry,{id.path.begin(),id.path.end()-1}};
        parent = ordered.at(std::cref(prefix)).projection_index;
      }
      out.composition_.push_back({parent,levels[o.node],o.active ? t.mass.value_or(0) : 0});
    }
    // Stage allocating members before aggregate publication, so partial
    // initialization also unwinds correctly on the supported GCC 11 path.
    auto occurrence = id;
    detail::ProjectionOccurrence record{std::move(occurrence),
        std::uint32_t(&t-b.tools.data()),o.source_index,slot,o.node,o.active,{}, {}};
    if (const auto found = provenance.find(id); found != provenance.end()) {
      const auto &source = found->second;
      auto character = *source.character;
      const warm::OccurrenceId aggregate{source.owner,{}};
      record.byte = detail::ProjectionByteProvenance{ordered.at(std::cref(aggregate)).projection_index,std::move(character),
          source.character_ordinal, source.byte_ordinal};
    }
    if (o.complete_character) record.complete_character = *o.complete_character;
    auto id_text = InputText(occurrence_text(out.study_,record.source,b.recipe_version));
    auto definition_text = InputText(warm::key(*o.definition));
    if (b.recipe_version == 1) {
      const auto &initial = *o.initial;
      auto legacy_id = id_text;
      auto legacy_definition = definition_text;
      out.input_.occurrences.push_back(
          {std::move(legacy_id),std::move(legacy_definition),slot,o.node,
           point(initial.position), point(initial.velocity)});
    }
    out.structural_input_.occurrences.push_back({std::move(id_text),std::move(definition_text),o.node});
    // All record/key consumers are finished; no reference into the vector survives.
    out.occurrences_.push_back(std::move(record));
    const auto *resolved=out.resolve_definition(out.occurrences_.size()-1,nullptr);
    need(resolved && resolved->ref == t.ref,"projection definition/source revision mismatch");
  }
  // An active descendant replaces a portion of the nearest active ancestor
  // at its own level. Retain the rest of that ancestor's exact ordered shares.
  std::map<std::pair<std::size_t,std::uint32_t>,std::uint64_t> exposed_shares;
  for (std::size_t i=0;i<out.composition_.size();++i) {
    if (!out.occurrences_[i].active) continue;
    const auto &binding = out.composition_[i];
    const auto mass = binding.represented_mass;
    bool subtracted = false;
    auto child = i;
    while (const auto parent = out.composition_[child].parent) {
      auto &ancestor = out.composition_[*parent];
      const bool active = out.occurrences_[*parent].active;
      if (ancestor.level_node != out.composition_[child].level_node)
        need(active,"composed exposure omits a parent from another level");
      if (!subtracted && active && ancestor.level_node == binding.level_node) {
        need(ancestor.represented_mass >= mass,"overlapping composed representation");
        ancestor.represented_mass -= mass;
        exposed_shares[{*parent,out.occurrences_[child].source.path.back()}] += mass;
        subtracted = true;
      }
      child = *parent;
    }
  }
  for (std::size_t i=0;i<out.occurrences_.size();++i) {
    const auto &record = out.occurrences_[i];
    if (!record.active) continue;
    const auto &tool = b.tools[record.definition_index];
    for (std::size_t j=0;j<tool.parents.size();++j) {
      need(j<=UINT32_MAX,"projection parent selector overflow");
      const auto &p = tool.parents[j];
      auto count = p.contribution;
      if (composed) {
        const auto found = exposed_shares.find({i,p.ordinal});
        if (found != exposed_shares.end()) {
          need(found->second <= count,"overlapping composed construction share");
          count -= found->second;
        }
      }
      if (count) {
        auto parent_source = record.source;
        out.parents_.push_back({std::move(parent_source),std::uint32_t(i),std::uint32_t(j),
                                GroupKind::ParentValue,p.ordinal,count});
      }
    }
  }
  for (const auto &s : b.selections) {
    Selection selection{InputText(occurrence_text(out.study_, {s.entry, {}})),
                        {},
                        s.exposure == warm::Exposure::Aggregate
                            ? Exposure::Aggregate
                            : Exposure::Parts};
    for (const auto &id : s.parts)
      selection.parts.push_back(InputText(occurrence_text(out.study_,id,b.recipe_version)));
    out.structural_input_.selections.push_back(std::move(selection));
  }
  for (const auto &c : b.contacts) {
    auto a = InputText(occurrence_text(out.study_,c.a,b.recipe_version));
    auto other = InputText(occurrence_text(out.study_,c.b,b.recipe_version));
    out.structural_input_.contacts.push_back({std::move(a),std::move(other)});
  }
  for (const auto &f : b.focal_fields)
    out.structural_input_.focal_fields.push_back(
        {static_cast<GroupKind>(f.kind), InputText(warm::key(f.object))});
  if (b.recipe_version == 1) {
    out.input_.definitions = out.structural_input_.definitions;
    out.input_.selections = out.structural_input_.selections;
    out.input_.contacts = out.structural_input_.contacts;
  }
  return out;
}

namespace {
warm::OccurrenceId projection_id(const warm::OccurrenceId &id,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  return {id.entry,{id.path.begin(),id.path.end(),
      detail::SharedReservationAllocator<std::uint32_t>(domain)}};
}
OccurrenceKey projection_key(const warm::Uuid &header, const warm::OccurrenceId &source,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto study = warm::Uuid(header,domain);
  auto id = projection_id(source,domain);
  return {std::move(study),std::move(id)};
}
warm::ObjectKey projection_object(const warm::ObjectKey &key,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto scope = warm::Uuid(key.scope,domain);
  codec::Address address(key.address.begin(),key.address.end(),
      detail::SharedReservationAllocator<codec::AddressElement>(domain));
  return {std::move(scope),std::move(address)};
}
warm::ToolRef projection_reference(const warm::ToolRef &ref,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto object = projection_object(ref.object,domain);
  auto revision = warm::Uuid(ref.revision,domain);
  return {std::move(object),std::move(revision)};
}
template<class T, class Copy> warm::RecipeTable<T> recipe_tables(
    const warm::RecipeTable<T> &rows,
    const std::shared_ptr<detail::ReservationDomain> &domain, Copy copy) {
  warm::RecipeTable<T> result{detail::SharedReservationAllocator<T>(domain)};
  result.reserve(rows.size());
  for (const auto &row : rows) result.push_back(copy(row));
  return result;
}
warm::RecipeText projection_text(const warm::RecipeText &text,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  return {text.data(),text.size(),detail::SharedReservationAllocator<char>(domain)};
}
std::optional<warm::RecipeText> projection_text(const std::optional<warm::RecipeText> &text,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  if (!text) return {};
  return projection_text(*text,domain);
}
warm::Bundle projection_recipe(const warm::Bundle &b,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  // Build addressed rows directly; a detached whole-recipe copy would allocate
  // their backing before admission. Other recipe storage remains outside it.
  // Finish allocating into independent owners before aggregate moves so GCC 11
  // also unwinds every preceding member when a later request is refused.
  auto selection = warm::Uuid(b.ref.selection,domain);
  auto revision = warm::Uuid(b.ref.revision,domain);
  warm::BundleRef ref{std::move(selection),std::move(revision)};
  auto owner = warm::Uuid(b.owner,domain);
  auto creator = warm::Uuid(b.creator,domain);
  auto tools = recipe_tables(b.tools,domain,[&](const auto &t) -> warm::Tool {
    auto target = projection_reference(t.ref,domain);
    auto epoch = warm::Uuid(t.epoch,domain);
    auto recipe = projection_text(t.recipe,domain);
    auto notation = projection_text(t.notation,domain);
    auto parents = recipe_tables(t.parents,domain,[&](const auto &p) -> warm::Parent {
      return {projection_reference(p.target,domain),p.ordinal,p.stored_mass,p.contribution};
    });
    auto member_of = recipe_tables(t.member_of,domain,[&](const auto &ref) { return projection_reference(ref,domain); });
    auto author = warm::Uuid(t.author,domain);
    return {std::move(target),std::move(epoch),std::move(recipe),std::move(notation),t.mass,
        std::move(parents),std::move(member_of),std::move(author)};
  });
  auto geometry = recipe_tables(b.geometry,domain,[&](const auto &g) -> warm::Geometry {
    auto object = projection_object(g.object,domain);
    auto spheres = recipe_tables(g.spheres,domain,[](const auto &sphere) { return sphere; });
    return {std::move(object),g.centroid,std::move(spheres)};
  });
  auto nodes = recipe_tables(b.nodes,domain,[](const auto &n) { return n; });
  auto occurrences = recipe_tables(b.occurrences,domain,[&](const auto &o) -> warm::Occurrence {
    auto id = projection_id(o.id,domain);
    auto definition = projection_object(o.definition,domain);
    return {std::move(id),std::move(definition),o.node,o.position,o.velocity};
  });
  auto selections = recipe_tables(b.selections,domain,[&](const auto &s) -> warm::Selection {
    return {s.entry,s.exposure,recipe_tables(s.parts,domain,[&](const auto &id) { return projection_id(id,domain); })};
  });
  auto contacts = recipe_tables(b.contacts,domain,[&](const auto &c) -> warm::Contact {
    auto a = projection_id(c.a,domain);
    auto other = projection_id(c.b,domain);
    return {std::move(a),std::move(other)};
  });
  auto structural_occurrences = recipe_tables(b.structural_occurrences,domain,[&](const auto &o) -> warm::StructuralOccurrence {
    auto id = projection_id(o.id,domain);
    auto definition = projection_object(o.definition,domain);
    return {std::move(id),std::move(definition),o.node,o.frame};
  });
  auto focal_fields = recipe_tables(b.focal_fields,domain,[&](const auto &f) -> warm::FocalField {
    return {f.kind,projection_object(f.object,domain)};
  });
  return {std::move(ref),std::move(owner),std::move(creator),b.recipe_version,
      std::move(tools),std::move(geometry),std::move(nodes),std::move(occurrences),
      std::move(selections),std::move(contacts),std::move(structural_occurrences),std::move(focal_fields)};
}
detail::ProjectionOccurrence projection_row(const detail::ProjectionOccurrence &o,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  std::optional<detail::ProjectionByteProvenance> byte;
  if (o.byte) {
    auto character = projection_reference(o.byte->character,domain);
    byte.emplace(detail::ProjectionByteProvenance{o.byte->owner_index,std::move(character),o.byte->character_ordinal,o.byte->byte_ordinal});
  }
  std::optional<warm::ToolRef> complete;
  if (o.complete_character) complete.emplace(projection_reference(*o.complete_character,domain));
  auto source = projection_id(o.source,domain);
  return {std::move(source),o.definition_index,o.source_index,o.slot,o.node,o.active,
      std::move(byte),std::move(complete)};
}
detail::ProjectionParentContribution projection_row(const detail::ProjectionParentContribution &p,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto source = projection_id(p.source,domain);
  return {std::move(source),p.occurrence_index,p.parent_index,p.kind,p.ordinal,p.count};
}
template<class T> auto projection_rows(const detail::SharedReservedVector<T> &rows,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  detail::SharedReservedVector<T> result{detail::SharedReservationAllocator<T>(domain)};
  result.reserve(rows.size());
  for (const auto &row : rows) result.push_back(projection_row(row,domain));
  return result;
}
}

namespace {
template<class T> T input_row(const T &row, const std::shared_ptr<detail::ReservationDomain> &) {
  return row;
}
Definition input_row(const Definition &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  InputTable<ParentOccurrence> parents{detail::SharedReservationAllocator<ParentOccurrence>(domain)};
  parents.reserve(row.parents.size());
  for (const auto &p : row.parents)
    parents.push_back({InputText(p.value.begin(),p.value.end(),detail::SharedReservationAllocator<char>(domain)),p.ordinal,p.count});
  InputText id(row.id.begin(),row.id.end(),detail::SharedReservationAllocator<char>(domain));
  InputTable<Sphere> components(row.components.begin(),row.components.end(),detail::SharedReservationAllocator<Sphere>(domain));
  return {std::move(id),row.mass,row.centroid,std::move(components),std::move(parents)};
}
Selection input_row(const Selection &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  InputTable<InputText> parts{detail::SharedReservationAllocator<InputText>(domain)};
  parts.reserve(row.parts.size());
  for (const auto &part : row.parts)
    parts.emplace_back(part.begin(),part.end(),detail::SharedReservationAllocator<char>(domain));
  return {InputText(row.aggregate.begin(),row.aggregate.end(),detail::SharedReservationAllocator<char>(domain)),
      std::move(parts),row.exposure};
}
InputText input_text(const InputText &text, const std::shared_ptr<detail::ReservationDomain> &domain) {
  return InputText(text.begin(),text.end(),detail::SharedReservationAllocator<char>(domain));
}
Occurrence input_row(const Occurrence &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto id = input_text(row.id,domain);
  auto definition = input_text(row.definition,domain);
  return {std::move(id),std::move(definition),row.slot,row.study_node,row.position,row.velocity};
}
StructuralOccurrence input_row(const StructuralOccurrence &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto id = input_text(row.id,domain);
  auto definition = input_text(row.definition,domain);
  return {std::move(id),std::move(definition),row.study_node};
}
Contact input_row(const Contact &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto a = input_text(row.a,domain);
  auto b = input_text(row.b,domain);
  return {std::move(a),std::move(b)};
}
Membership input_row(const Membership &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  auto occurrence = input_text(row.occurrence,domain);
  auto group = input_text(row.group,domain);
  return {std::move(occurrence),std::move(group)};
}
FocalField input_row(const FocalField &row, const std::shared_ptr<detail::ReservationDomain> &domain) {
  return {row.kind,input_text(row.value,domain)};
}
template<class Input> Input projection_input(const Input &source,
    const std::shared_ptr<detail::ReservationDomain> &domain) {
  Input result;
  const auto copy=[&](auto &target, const auto &rows) {
    using Table = std::decay_t<decltype(target)>;
    target = Table(typename Table::allocator_type(domain));
    target.reserve(rows.size());
    for (const auto &row : rows) target.push_back(input_row(row,domain));
  };
  copy(result.nodes,source.nodes); copy(result.definitions,source.definitions);
  copy(result.occurrences,source.occurrences); copy(result.selections,source.selections);
  copy(result.contacts,source.contacts); copy(result.memberships,source.memberships);
  copy(result.focal_fields,source.focal_fields);
  if constexpr (std::is_same_v<Input,StudyInput>) result.capacity=source.capacity;
  return result;
}
}
// Explicit owner copies attach table, path, address, text and UUID backing.
// Ordinary value copies detach, including every retained input string.
LetterProjection::LetterProjection(const LetterProjection &other,
    const std::shared_ptr<detail::ReservationDomain> &domain)
    : LetterProjection(other,domain,other.recipe_
        ? std::allocate_shared<warm::Bundle>(detail::SharedReservationAllocator<warm::Bundle>(domain),
              projection_recipe(*other.recipe_,domain))
        : std::shared_ptr<const warm::Bundle>{}) {}

LetterProjection::LetterProjection(const LetterProjection &other)
    : LetterProjection(other,std::shared_ptr<detail::ReservationDomain>{}) {}

LetterProjection &LetterProjection::operator=(const LetterProjection &other) {
  if (this != &other) {
    // Copy assignment preserves the destination's selected domain. Stage the
    // complete independent value before replacing any destination member.
    LetterProjection copy(other,exposures_.get_allocator().domain);
    *this = std::move(copy);
  }
  return *this;
}

LetterProjection &LetterProjection::operator=(LetterProjection &&other) noexcept {
  if (this != &other) {
    // Reconstruct instead of memberwise assignment: an equal-allocator string
    // move can leave displaced backing in an allocator whose domain was moved.
    // Construction transfers backing without that displaced-buffer lifetime.
    this->~LetterProjection();
    ::new (static_cast<void *>(this)) LetterProjection(std::move(other));
  }
  return *this;
}

LetterProjection::LetterProjection(const LetterProjection &other,
    const std::shared_ptr<detail::ReservationDomain> &domain, OwnerSpare)
    : LetterProjection(other,domain,[&] {
        need(other.recipe_ && other.exposures_.get_allocator().domain == domain,
             "owner spare requires its retained recipe domain");
        return other.recipe_;
      }()) {}

LetterProjection::LetterProjection(const LetterProjection &other,
    const std::shared_ptr<detail::ReservationDomain> &domain, std::shared_ptr<const warm::Bundle> recipe)
    : study_(other.study_,domain), recipe_(std::move(recipe)),
      exposures_(other.exposures_.begin(),other.exposures_.end(),detail::SharedReservationAllocator<warm::Exposure>(domain)),
      occurrences_(projection_rows(other.occurrences_,domain)),
      composition_(other.composition_.begin(),other.composition_.end(),
                   detail::SharedReservationAllocator<detail::ProjectionComposition>(domain)),
      parents_(projection_rows(other.parents_,domain)),
      spare_parents_(projection_rows(other.spare_parents_,domain)),
      exposure_reserved_(other.exposure_reserved_), input_(projection_input(other.input_,domain)), structural_input_(projection_input(other.structural_input_,domain)) {}

const warm::Tool *LetterProjection::resolve_source(std::size_t index,
                                                       detail::PreparationWork *work) const {
  const auto equal=[&](const auto &a,const auto &b) { return work ? work->equal(a,b) : a==b; };
  if (work) work->charge(1);
  if (index>=occurrences_.size()) return nullptr;
  const auto &row=occurrences_[index];
  const auto &b=recipe();
  if (row.definition_index>=b.tools.size()) return nullptr;
  const auto &tool=b.tools[row.definition_index];
  const auto source=[&](const auto &rows) {
    if (row.source_index>=rows.size()) return false;
    const auto &original=rows[row.source_index];
    return equal(original.id,row.source) && original.node==row.node &&
        equal(original.definition,tool.ref.object);
  };
  if (!(b.recipe_version==1 ? source(b.occurrences) : source(b.structural_occurrences)))
    return nullptr;
  if ((!tool.mass || !*tool.mass) &&
      (b.recipe_version!=3 || !b.structural_occurrences[row.source_index].frame))
    return nullptr;
  return &tool;
}

const warm::Tool *LetterProjection::resolve_definition(std::size_t index,
                                                       detail::PreparationWork *work) const {
  const auto *tool=resolve_source(index,work);
  if (!tool) return nullptr;
  const auto &row=occurrences_[index];
  if (recipe().recipe_version == 3) {
    if (index >= composition_.size()) return nullptr;
    if (work) work->charge(1);
    const auto parent = composition_[index].parent;
    if (!parent) return row.source.path.empty() ? tool : nullptr;
    if (*parent >= index || row.source.path.empty()) return nullptr;
    const auto *owner = resolve_source(*parent,work);
    const auto &prefix = occurrences_[*parent].source;
    const auto ordinal = row.source.path.back();
    if (work) work->elements(row.source.path.size(),1);
    if (!owner || prefix.entry != row.source.entry ||
        prefix.path.size() != row.source.path.size()-1 ||
        !std::equal(prefix.path.begin(),prefix.path.end(),row.source.path.begin()) ||
        ordinal >= owner->parents.size()) return nullptr;
    const auto &edge = owner->parents[ordinal];
    const auto matches = work ? work->equal(edge.target,tool->ref) : edge.target==tool->ref;
    return edge.ordinal==ordinal && matches ? tool : nullptr;
  }
  if (!row.byte) return row.source.path.empty() ? tool : nullptr;
  const auto &byte=*row.byte;
  const auto *owner_tool=resolve_source(byte.owner_index,work);
  if (!owner_tool) return nullptr;
  const auto &owner=occurrences_[byte.owner_index];
  if (work) work->charge(1);
  if (owner.byte || !owner.source.path.empty() || owner.source.entry!=row.source.entry ||
      row.source.path.size()!=2 || byte.character_ordinal!=row.source.path[0] ||
      byte.byte_ordinal!=row.source.path[1] || byte.character_ordinal>=owner_tool->parents.size()) return nullptr;
  const auto &parent=owner_tool->parents[byte.character_ordinal];
  if (parent.ordinal!=byte.character_ordinal ||
      !(work ? work->equal(parent.target,byte.character) : parent.target==byte.character)) return nullptr;
  // Immutable recipe validation sealed character -> byte and selection-part
  // construction. Independent byte/owner source checks plus the full parent pin
  // and ordinals preserve that association without rescanning recipe tables.
  return tool;
}

ProjectedOccurrence LetterProjection::occurrence(std::size_t index) const {
  need(index<occurrences_.size(),"projection occurrence index out of range");
  const auto &row=occurrences_[index];
  const auto *tool=resolve_definition(index,nullptr);
  need(tool,"projection definition index/source mismatch");
  auto value=projection_row(row,{});
  auto study=warm::Uuid(study_,{});
  auto definition=projection_reference(tool->ref,{});
  std::optional<ByteProvenance> byte;
  if (value.byte) {
    auto owner=projection_key(study_,occurrences_[value.byte->owner_index].source,{});
    byte.emplace(ByteProvenance{std::move(owner),std::move(value.byte->character),
        value.byte->character_ordinal,value.byte->byte_ordinal});
  }
  std::optional<ComposedBinding> composition;
  if (recipe().recipe_version == 3) {
    const auto &binding = composition_[index];
    std::optional<ConstructionParent> parent;
    if (binding.parent) {
      const auto ordinal = row.source.path.back();
      auto key = projection_key(study_,occurrences_[*binding.parent].source,{});
      const auto &edge = resolve_source(*binding.parent,nullptr)->parents[ordinal];
      parent.emplace(ConstructionParent{std::move(key),ordinal,edge.contribution});
    }
    const auto &frame=recipe().structural_occurrences[row.source_index].frame;
    composition.emplace(ComposedBinding{std::move(parent),binding.level_node,
        *recipe().nodes[row.node].units,binding.represented_mass,
        frame ? frame->exact_mass : *tool->mass,frame});
  }
  return {{std::move(study),std::move(value.source)},std::move(definition),value.slot,value.node,value.active,
      std::move(byte),std::move(value.complete_character),std::move(composition)};
}

warm::Exposure LetterProjection::exposure(std::uint64_t entry) const {
  for (std::size_t i = 0; i < recipe().selections.size(); ++i)
    if (recipe().selections[i].entry == entry) return exposures_[i];
  throw warm::Error("unknown projected selection");
}

ParentContribution LetterProjection::parent(std::size_t index) const {
  const auto &row=detail::ProjectionAccess::parent(*this,false,index);
  const auto &target=detail::ProjectionAccess::parent_target(*this,false,index);
  auto occurrence=projection_key(study_,row.source,{});
  auto object=projection_object(target.object,{});
  return {std::move(occurrence),{row.kind,std::move(object)},row.ordinal,row.count};
}

const warm::Parent *LetterProjection::resolve_parent_source(bool spare,std::size_t index,
    detail::PreparationWork *work) const {
  if(work)work->charge(1);
  const auto &rows=spare?spare_parents_:parents_;
  if(index>=rows.size())return nullptr;
  const auto &parent=rows[index];
  if(parent.kind!=GroupKind::ParentValue || parent.occurrence_index>=occurrences_.size())return nullptr;
  const auto &source=occurrences_[parent.occurrence_index];
  if(!(work?work->equal(parent.source,source.source):parent.source==source.source))return nullptr;
  const auto *tool=resolve_definition(parent.occurrence_index,work);
  if(!tool || parent.parent_index>=tool->parents.size())return nullptr;
  const auto &edge=tool->parents[parent.parent_index];
  if(work)work->charge(1);
  // V3 participation uses the exact residual of this ordered edge.
  if(edge.ordinal!=parent.ordinal || !parent.count ||
     (recipe().recipe_version==3 ? parent.count>edge.contribution : parent.count!=edge.contribution))
    return nullptr;
  return &edge;
}

const warm::Parent *LetterProjection::resolve_parent(bool spare,std::size_t index,
    detail::PreparationWork *work) const {
  const auto *edge=resolve_parent_source(spare,index,work);
  if(!edge)return nullptr;
  const auto &parent=(spare?spare_parents_:parents_)[index];
  if(work)work->charge(1);
  return occurrences_[parent.occurrence_index].active==spare?nullptr:edge;
}

void LetterProjection::reserve_exposure(detail::PreparationWork &meter) {
  meter.charge(1);
  need(recipe().recipe_version == 2, "projection is not structural");
  std::size_t count = 0;
  for (std::size_t i=0;i<occurrences_.size();++i) {
    meter.charge(1);
    const auto *t = resolve_definition(i,&meter);
    need(t && t->parents.size() <= SIZE_MAX - count,
         "projection parent reservation overflow");
    count += t->parents.size();
  }
  const auto reserve = [&](auto &rows) {
    meter.charge(1);
    if (count > rows.capacity()) meter.elements(rows.size(),sizeof(detail::ProjectionParentContribution));
    rows.reserve(count);
  };
  reserve(parents_);
  reserve(spare_parents_);
  for (std::size_t i=0;i<occurrences_.size();++i) {
    const auto &o=occurrences_[i];
    meter.charge(1);
    if (exposure_reserved_ || o.active) continue;
    const auto *t = resolve_definition(i,&meter);
    need(t,"projection definition index/source mismatch");
    for (std::size_t j=0;j<t->parents.size();++j) {
      meter.charge(1);
      need(i<=UINT32_MAX && j<=UINT32_MAX,"projection parent selector overflow");
      const auto &p=t->parents[j];
      meter.charge(sizeof(detail::ProjectionParentContribution));
      meter.copy_key(o.source);
      auto source = projection_id(o.source,spare_parents_.get_allocator().domain);
      spare_parents_.push_back({std::move(source),std::uint32_t(i),std::uint32_t(j),
          GroupKind::ParentValue,p.ordinal,p.contribution});
    }
  }
  exposure_reserved_ = true;
}

void LetterProjection::prepare_exposure(LetterProjection &next, const OccurrenceKey &owner,
                                        warm::Exposure target, detail::PreparationWork &meter) const {
  meter.charge(1);
  need(recipe().recipe_version == 2 && meter.equal(owner.study,study_) && owner.source.path.empty(),
       "exposure change requires this structural study's aggregate owner");
  bool other = false;
  for (std::size_t i = 0; i < recipe().selections.size(); ++i) {
    meter.charge(1);
    if (recipe().selections[i].entry == owner.source.entry) { other = exposures_[i] != target; break; }
  }
  need((target == warm::Exposure::Aggregate || target == warm::Exposure::Parts) &&
       other, "exposure change requires the other alternative");
  need(&next != this && next.exposure_reserved_ && meter.equal(next.study_,study_) &&
       meter.equal(next.recipe().ref.selection,recipe().ref.selection) && meter.equal(next.recipe().ref.revision,recipe().ref.revision) &&
       next.occurrences_.size() == occurrences_.size(), "foreign or unreserved projection buffer");
  for (std::size_t i=0;i<occurrences_.size();++i) {
    const auto *current=resolve_definition(i,&meter);
    const auto *candidate=next.resolve_definition(i,&meter);
    need(current && candidate && meter.equal(current->ref,candidate->ref) &&
         meter.equal(occurrences_[i].source,next.occurrences_[i].source),
         "exposure buffers differ in recipe-bound occurrence meaning");
  }
  // The committed pools are steady. Candidate rows retain immutable meaning
  // even after a refused attempt leaves both roles temporarily in one pool.
  for(const bool spare:{false,true}) {
    const auto &current=spare?spare_parents_:parents_;
    for(std::size_t i=0;i<current.size();++i)
      need(resolve_parent(spare,i,&meter),"committed projection parent index/source mismatch");
    const auto &candidate=spare?next.spare_parents_:next.parents_;
    for(std::size_t i=0;i<candidate.size();++i)
      need(next.resolve_parent_source(spare,i,&meter),"candidate projection parent index/source mismatch");
  }
  for (std::size_t i = 0; i < recipe().selections.size(); ++i)
    {
      meter.charge(1);
      const auto value = recipe().selections[i].entry == owner.source.entry ? target : exposures_[i];
      next.exposures_[i] = value;
      next.structural_input_.selections[i].exposure = value == warm::Exposure::Aggregate
          ? Exposure::Aggregate : Exposure::Parts;
    }
  for (std::size_t i = 0; i < occurrences_.size(); ++i) {
    meter.charge(1);
    auto &o = next.occurrences_[i];
    o.active = o.source.entry == owner.source.entry
        ? o.source.path.empty() == (target == warm::Exposure::Aggregate) : occurrences_[i].active;
  }
  // Move the reserved contribution objects, including their nested allocations.
  // Never destroy/recreate path or UUID storage when changing active cardinality.
  // Prepay the whole transfer: stopping between move and clear would leave
  // moved-from contribution objects in the pool and break the next retry.
  meter.elements(next.spare_parents_.size(),2*sizeof(detail::ProjectionParentContribution));
  for (auto &p : next.spare_parents_) next.parents_.push_back(std::move(p));
  next.spare_parents_.clear();
  std::size_t active = 0;
  for (std::size_t i=0;i<next.occurrences_.size();++i) {
    const auto &o=next.occurrences_[i];
    meter.charge(1);
    if (!o.active) continue;
    const auto *tool = next.resolve_definition(i,&meter);
    need(tool, "missing immutable projected definition");
    for (const auto &p : tool->parents) {
      meter.charge(1);
      auto found=active;
      for(;found<next.parents_.size();++found) {
        const auto &v=detail::ProjectionAccess::parent(next,false,found);
        if(meter.equal(v.source,o.source) && v.ordinal==p.ordinal) {
          // Only a row matching this active occurrence is read as active here;
          // unrelated inactive rows still share this intermediate vector.
          const auto *edge=next.resolve_parent(false,found,&meter);
          need(edge,"candidate projection parent index/source mismatch");
          if(meter.equal(edge->target,p.target))break;
        }
      }
      need(found != next.parents_.size(), "reserved projection contribution missing");
      meter.elements(3,sizeof(detail::ProjectionParentContribution));
      std::iter_swap(next.parents_.begin()+active,next.parents_.begin()+found);
      ++active;
    }
  }
  meter.elements(next.parents_.size()-active,2*sizeof(detail::ProjectionParentContribution));
  for (std::size_t i = active; i < next.parents_.size(); ++i)
    next.spare_parents_.push_back(std::move(next.parents_[i]));
  next.parents_.resize(active);
}

StudyInput LetterProjection::bind(const std::vector<StudyNode> &nodes) const {
  for (std::size_t i=0;i<occurrences_.size();++i) need(resolve_definition(i,nullptr),"projection definition index/source mismatch");
  need(recipe().recipe_version == 1,
       "legacy numerical binding requires recipe v1");
  need(nodes.size() == recipe().nodes.size(),
       "native layout differs from normalized recipe");
  for (std::size_t i = 0; i < nodes.size(); ++i)
    need(nodes[i].layout && nodes[i].parent == recipe().nodes[i].parent &&
             nodes[i].role == role(recipe().nodes[i].role),
         "native binding differs from normalized exposure");
  auto input = input_;
  input.nodes.assign(nodes.begin(),nodes.end());
  return input;
}
StructuralStudyInput LetterProjection::bind_structure(
    const std::vector<StudyNode> &nodes) const {
  for (std::size_t i=0;i<occurrences_.size();++i) need(resolve_definition(i,nullptr),"projection definition index/source mismatch");
  need(
      recipe().recipe_version == 2,
      "structural binding requires recipe v2; explicitly adapt legacy recipes");
  need(nodes.size() == recipe().nodes.size(),
       "native layout differs from normalized recipe");
  for (std::size_t i = 0; i < nodes.size(); ++i)
    need(nodes[i].layout && nodes[i].parent == recipe().nodes[i].parent &&
             nodes[i].role == role(recipe().nodes[i].role),
         "native binding differs from normalized exposure");
  auto input = structural_input_;
  input.nodes.assign(nodes.begin(),nodes.end());
  return input;
}
}  // namespace assembly
