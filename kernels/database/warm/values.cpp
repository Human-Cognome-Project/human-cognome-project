#include "values.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <tuple>

namespace warm {
namespace {
void need(bool ok, const char *message) {
  if (!ok) throw Error(message);
}
void object_address(const codec::Address &address) {
  need(!address.empty() && codec::is_valid_address(address) &&
           !address.back().partial,
       "invalid, empty or wildcard object address");
}
void identity(const Uuid &id) { need(!id.nil(), "nil non-scope identity"); }
void exact(std::uint64_t n) {
  need(n <= std::uint64_t(std::numeric_limits<std::int64_t>::max()),
       "exact integer overflow");
}
void point(Point p) {
  need(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z),
       "non-finite initial geometry/state");
}
bool text_value(std::string_view value) {
  return value.find('\0') == std::string::npos;
}
std::string ref_key(const ToolRef &r) {
  return key(r.object) + "/" + std::string(r.revision.str());
}
void cycles(const std::map<std::string, const Tool *> &tools, bool membership) {
  std::map<std::string, int> state;
  std::function<void(const std::string &)> visit = [&](const std::string &id) {
    need(state[id] != 1, "cyclic construction/membership");
    if (state[id] == 2) return;
    state[id] = 1;
    const auto &tool = *tools.at(id);
    if (membership)
      for (const auto &group : tool.member_of) visit(key(group.object));
    else
      for (const auto &parent : tool.parents) visit(key(parent.target.object));
    state[id] = 2;
  };
  for (const auto &[id, unused] : tools) visit(id);
}
}  // namespace

Uuid::Uuid() : value_("00000000-0000-0000-0000-000000000000") {}
Uuid::Uuid(const std::shared_ptr<hcp::resources::ReservationDomain> &domain)
    : value_("00000000-0000-0000-0000-000000000000",
        hcp::resources::SharedReservationAllocator<char>(domain)) {}
Uuid::Uuid(std::string_view value) : value_(value) {
  need(value_.size() == 36, "malformed UUID");
  for (std::size_t i = 0; i < value_.size(); ++i) {
    auto &c = value_[i];
    if (i == 8 || i == 13 || i == 18 || i == 23)
      need(c == '-', "malformed UUID");
    else {
      if (c >= 'A' && c <= 'F') c = char(c - 'A' + 'a');
      need((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'), "malformed UUID");
    }
  }
}
Uuid::Uuid(const Uuid &other, const std::shared_ptr<hcp::resources::ReservationDomain> &domain)
    : value_(other.value_.data(),other.value_.size(),
        hcp::resources::SharedReservationAllocator<char>(domain)) {}
bool Uuid::nil() const { return value_ == "00000000-0000-0000-0000-000000000000"; }
Uuid new_uuid() {
  std::random_device random;
  std::string value = "00000000-0000-4000-8000-000000000000";
  for (std::size_t i = 0; i < value.size(); ++i)
    if (value[i] != '-' && i != 14 && i != 19)
      value[i] = "0123456789abcdef"[random() & 15];
  return Uuid(value);
}
std::string address_text(const codec::Address &address) {
  object_address(address);
  return *codec::encode_token_id(address);
}
std::string address_array(const codec::Address &address) {
  const auto text = address_text(address);
  std::string out = "{";
  for (std::size_t i = 0; i < text.size(); i += 3) {
    if (i) out += ',';
    out += text.substr(i, 2);
  }
  return out + "}";
}
std::string key(const ObjectKey &o) {
  return std::string(o.scope.str()) + "/" + address_text(o.address);
}
bool operator==(const ObjectKey &a, const ObjectKey &b) {
  return a.scope == b.scope && a.address == b.address;
}
bool operator<(const ObjectKey &a, const ObjectKey &b) {
  // Rendering used to validate both operands, even across different scopes.
  object_address(a.address);
  object_address(b.address);
  if (a.scope != b.scope) return a.scope < b.scope;
  // Full couplets have fixed width and the alphabet is in byte order.
  // Dots occur at identical offsets; a strict address prefix sorts first.
  return std::lexicographical_compare(a.address.begin(), a.address.end(),
      b.address.begin(), b.address.end(), [](const auto &x, const auto &y) {
        return std::tie(x.first, x.second) < std::tie(y.first, y.second);
      });
}
bool operator==(const ToolRef &a, const ToolRef &b) {
  return a.object == b.object && a.revision == b.revision;
}
bool operator==(const OccurrenceId &a, const OccurrenceId &b) {
  return a.entry == b.entry && a.path == b.path;
}
bool operator<(const OccurrenceId &a, const OccurrenceId &b) {
  return std::tie(a.entry, a.path) < std::tie(b.entry, b.path);
}
bool contains(const ObjectKey &prefix, const ObjectKey &o) {
  object_address(prefix.address);
  object_address(o.address);
  return prefix.scope == o.scope && prefix.address.size() <= o.address.size() &&
         std::equal(prefix.address.begin(), prefix.address.end(),
                    o.address.begin());
}
std::string tool_body(const Tool &t) {
  std::ostringstream out;
  out << key(t.ref.object) << ' ' << t.epoch.str() << ' '
      << std::quoted(t.recipe) << ' ';
  out << bool(t.notation) << ' ' << std::quoted(t.notation.value_or("")) << ' ';
  out << bool(t.mass) << ' ' << t.mass.value_or(0) << '\n';
  for (const auto &p : t.parents)
    out << p.ordinal << ' ' << ref_key(p.target) << ' ' << bool(p.stored_mass)
        << ' ' << p.stored_mass.value_or(0) << ' ' << p.contribution << '\n';
  std::set<std::string> groups;
  for (const auto &g : t.member_of) groups.insert(ref_key(g));
  for (const auto &g : groups) out << g << '\n';
  return out.str();
}
void validate_directory(const std::vector<Binding> &bindings) {
  const Binding *core = nullptr, *ling = nullptr;
  for (const auto &b : bindings) {
    need(b.kind == BindingKind::Shared || b.kind == BindingKind::Personal ||
             b.kind == BindingKind::Temporary,
         "invalid binding kind");
    const auto address = address_text(b.prefix.address);
    identity(b.epoch);
    identity(b.policy);
    need(!b.source_handle.empty() && text_value(b.source_handle) &&
             !b.writers.empty(),
         "incomplete binding");
    std::set<Uuid> writers;
    for (const auto &w : b.writers) {
      identity(w);
      need(writers.insert(w).second, "duplicate writer");
    }
    if (b.kind == BindingKind::Shared) {
      need(b.prefix.scope.nil() && (address == "00" || address == "02"),
           "unassigned shared root");
      if (address == "00")
        core = &b;
      else
        ling = &b;
    } else {
      need(!b.prefix.scope.nil(),
           "personal/temporary binding needs owning instance");
      need(address[0] == (b.kind == BindingKind::Personal ? 'y' : 'z'),
           "wrong reserved prefix family");
    }
    if (b.kind != BindingKind::Temporary) {
      need(b.snapshot_hash && b.snapshot_hash->size() == 64,
           "missing validated snapshot hash");
      for (char c : *b.snapshot_hash)
        need((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'),
             "invalid snapshot hash");
    } else
      need(!b.snapshot_hash, "temporary lifetime is not a source snapshot");
    for (const auto &other : bindings)
      if (&b != &other)
        need(!contains(b.prefix, other.prefix), "overlapping root bindings");
  }
  need(core && ling && core->epoch == ling->epoch,
       "incompatible or incomplete source pair");
}
void apply_default_composed_units(Bundle &b) {
  need(b.recipe_version==3,"default composed units require recipe v3");
  for (std::size_t i=0;i<b.nodes.size();++i) {
    auto &node=b.nodes[i];
    if (!i) {
      need(node.parent==-1 && node.role==ScaleRole::Root,"invalid composed root");
      if (!node.units) node.units=1.;
      continue;
    }
    need(node.parent>=0 && std::size_t(node.parent)<i &&
         node.role!=ScaleRole::Root,"invalid composed scale parent");
    if (!node.units)
      node.units=*b.nodes[node.parent].units * (node.role==ScaleRole::PrimaryStep ? 2. : 1.);
  }
}

void validate(const Bundle &b) {
  identity(b.ref.selection);
  identity(b.ref.revision);
  identity(b.owner);
  identity(b.creator);
  need(b.recipe_version >= 1 && b.recipe_version <= 3,
       "unsupported recipe version");
  const bool composed = b.recipe_version == 3;
  need(b.recipe_version == 1
           ? b.structural_occurrences.empty() && b.focal_fields.empty()
           : b.occurrences.empty(),
       "mixed legacy and structural recipe inputs");
  std::map<std::string, const Tool *> tools;
  for (const auto &t : b.tools) {
    identity(t.ref.revision);
    identity(t.epoch);
    identity(t.author);
    need(!t.recipe.empty() && text_value(t.recipe) &&
             (!t.notation || text_value(*t.notation)) &&
             tools.emplace(key(t.ref.object), &t).second,
         "duplicate/incomplete tool or NUL text");
    if (t.mass) exact(*t.mass);
  }
  auto target = [&](const ToolRef &r) -> const Tool & {
    auto it = tools.find(key(r.object));
    need(it != tools.end() && it->second->ref == r,
         "missing or inconsistent dependency revision");
    return *it->second;
  };
  for (const auto &[unused, ptr] : tools) {
    const auto &t = *ptr;
    auto dependency = [&](const ToolRef &r) -> const Tool & {
      need(r.object.scope.nil() || r.object.scope == t.ref.object.scope,
           "private dependency escape");
      return target(r);
    };
    std::uint64_t total = 0;
    for (std::size_t i = 0; i < t.parents.size(); ++i) {
      const auto &p = t.parents[i];
      const auto &parent = dependency(p.target);
      exact(p.contribution);
      need(p.ordinal == i && p.contribution > 0 && parent.mass &&
               *parent.mass == p.contribution,
           "invalid ordinal or resolved contribution");
      if (p.stored_mass) {
        exact(*p.stored_mass);
        need(*p.stored_mass == p.contribution, "conflicting parent-row mass");
      }
      need(p.contribution <= std::uint64_t(INT64_MAX) - total,
           "mass sum overflow");
      total += p.contribution;
    }
    if (!t.parents.empty())
      need(t.mass && total == *t.mass, "construction mass mismatch");
    std::set<std::string> groups;
    for (const auto &g : t.member_of) {
      dependency(g);
      need(groups.insert(key(g.object)).second, "duplicate direct membership");
    }
  }
  cycles(tools, false);
  cycles(tools, true);
  std::set<std::string> geometry;
  for (const auto &g : b.geometry) {
    need(tools.count(key(g.object)) && geometry.insert(key(g.object)).second &&
             !g.spheres.empty(),
         "invalid geometry owner/layout");
    point(g.centroid);
    for (const auto &s : g.spheres) {
      point(s.centre);
      need(std::isfinite(s.radius) && s.radius >= 0, "invalid sphere");
    }
  }
  const auto count = b.recipe_version == 1 ? b.occurrences.size()
                                           : b.structural_occurrences.size();
  need(count > 0 && count <= std::size_t(INT32_MAX), "empty/oversized recipe");
  std::map<OccurrenceId, StructuralOccurrence> occurrences;
  auto add = [&](const StructuralOccurrence &o) {
    need((composed || o.id.path.empty() || o.id.path.size() == 2) &&
             occurrences.emplace(o.id, o).second,
         "invalid/duplicate occurrence path");
    const auto it = tools.find(key(o.definition));
    need(it != tools.end() && (o.frame || (it->second->mass && *it->second->mass > 0)),
         "missing live definition mass");
    if (o.frame) {
      const auto &tool=*it->second;
      exact(o.frame->exact_mass);
      need(composed && o.id.path.empty() && o.definition.address.size()==5 && o.frame->exact_mass &&
           (tool.mass ? *tool.mass==o.frame->exact_mass : tool.parents.empty()),
           "invalid organizing occurrence mass or path");
    }
    if (b.recipe_version == 1)
      need(geometry.count(key(o.definition)), "missing live geometry");
  };
  if (b.recipe_version == 1)
    for (const auto &o : b.occurrences) {
      point(o.position);
      point(o.velocity);
      // Stage allocating members before aggregate conversion: supported GCC 11
      // must unwind the copied path if the definition copy throws.
      auto id = o.id;
      auto definition = o.definition;
      add({std::move(id),std::move(definition),o.node});
    }
  else
    for (const auto &o : b.structural_occurrences)
      add(o);
  std::set<OccurrenceId> selected, active;
  bool parts_exposed = false;
  for (const auto &s : b.selections) {
    need(s.exposure == Exposure::Aggregate || s.exposure == Exposure::Parts,
         "invalid exposure");
    const OccurrenceId aggregate{s.entry, {}};
    need(occurrences.count(aggregate) && selected.insert(aggregate).second &&
             (composed || !s.parts.empty()),
         "missing/overlapping aggregate");
    if (composed) {
      if (s.exposure == Exposure::Aggregate) {
        need(s.parts.empty(), "aggregate exposure has active parts");
        active.insert(aggregate);
      } else {
        need(!s.parts.empty(), "parts exposure has no active occurrences");
        for (const auto &part : s.parts)
          need(part.entry == s.entry && occurrences.count(part) &&
                   active.insert(part).second,
               "missing, foreign or duplicate active occurrence");
      }
      continue;
    }
    const auto &letter = *tools.at(key(occurrences.at(aggregate).definition));
    RecipeTable<OccurrenceId> expected;
    for (const auto &character : letter.parents) {
      const auto &c = target(character.target);
      const bool ascii_byte = c.mass && *c.mass == 2;
      const std::size_t count = ascii_byte ? 1 : c.parents.size();
      need(count > 0 && count <= UINT32_MAX, "missing byte construction");
      for (std::size_t byte = 0; byte < count; ++byte) {
        const OccurrenceId id{s.entry,
                              {character.ordinal, std::uint32_t(byte)}};
        need(occurrences.count(id) && selected.insert(id).second,
             "missing/overlapping byte part");
        const auto &byte_tool = *tools.at(key(occurrences.at(id).definition));
        const auto &byte_ref = ascii_byte ? c.ref : c.parents[byte].target;
        need(byte_tool.ref == byte_ref &&
                 byte_tool.mass == std::optional<std::uint64_t>(2) &&
                 byte_tool.parents.size() == 2 &&
                 byte_tool.parents[0].contribution == 1 &&
                 byte_tool.parents[1].contribution == 1,
             "part is not the recorded byte position");
        expected.push_back(id);
      }
    }
    need(expected == s.parts, "missing, reordered or extraneous recipe parts");
    if (s.exposure == Exposure::Aggregate)
      active.insert(aggregate);
    else {
      parts_exposed = true;
      active.insert(s.parts.begin(), s.parts.end());
    }
  }
  if (composed) {
    std::map<std::uint64_t,std::uint64_t> child_mass;
    std::size_t framed=0, pinned=0;
    for (const auto &[id, o] : occurrences) {
      if (!o.frame) continue;
      ++framed;
      need(active.count(id) && o.node>=0 && std::size_t(o.node)<b.nodes.size(),
           "organizing frame must have its root active");
      if (!o.frame->parent) {
        ++pinned;
        continue;
      }
      const auto parent=occurrences.find({*o.frame->parent,{}});
      need(parent!=occurrences.end() && parent->second.frame && parent->second.node>o.node &&
           std::size_t(parent->second.node)<b.nodes.size() &&
           b.nodes[parent->second.node].units>b.nodes[o.node].units,
           "organizing parent must bind a coarser node");
      const auto &member=*tools.at(key(o.definition));
      const auto &leader=*tools.at(key(parent->second.definition));
      if (parent->second.frame->parent)
        need(std::find(member.member_of.begin(),member.member_of.end(),leader.ref)!=member.member_of.end(),
             "organizing relationship lacks the pinned membership");
      auto &total=child_mass[parent->first.entry];
      need(o.frame->exact_mass<=std::uint64_t(INT64_MAX)-total,"organizing mass overflow");
      total+=o.frame->exact_mass;
    }
    need(!framed || pinned==1,"organizing frames require one construct");
    for (const auto &[id, o] : occurrences) {
      if (!o.frame) continue;
      const auto &definition=*tools.at(key(o.definition));
      const auto children=child_mass.find(id.entry);
      need(definition.mass ? children==child_mass.end()
                           : children!=child_mass.end() && children->second==o.frame->exact_mass,
           "organizing mass differs from its declared children");
      need(o.frame->parent || !definition.mass,"construct must organize participating children");
    }
    for (const auto &[id, o] : occurrences) {
      if (id.path.empty()) {
        need(selected.count(id), "stray occurrence outside selections");
        continue;
      }
      const OccurrenceId prefix{id.entry, {id.path.begin(), id.path.end() - 1}};
      const auto parent = occurrences.find(prefix);
      need(parent != occurrences.end(), "missing construction prefix");
      const auto &edges = tools.at(key(parent->second.definition))->parents;
      const auto ordinal = id.path.back();
      need(ordinal < edges.size() && edges[ordinal].target.object == o.definition,
           "occurrence does not match the pinned construction edge");
    }
  } else {
    need(selected.size() == occurrences.size(),
         "stray occurrence outside selections");
    for (const auto &n : b.nodes)
      need(!n.units, "explicit space units require recipe v3");
  }
  if (b.recipe_version == 1) {
    need(b.nodes.size() == (parts_exposed ? 2u : 1u) &&
             b.nodes[0].parent == -1 && b.nodes[0].role == ScaleRole::Root,
         "invalid normalized root layout");
    if (parts_exposed)
      need(b.nodes[1].parent == 0 && b.nodes[1].role == ScaleRole::PrimaryStep,
           "invalid primary letter binding");
    for (const auto &[unused, o] : occurrences)
      need(o.node == (parts_exposed && o.id.path.empty() ? 1 : 0),
           "binding inconsistent with supplied exposure");
  } else {
    need(!b.nodes.empty() && b.nodes.size() <= std::size_t(INT32_MAX) &&
             b.nodes[0].parent == -1 && b.nodes[0].role == ScaleRole::Root,
         "invalid structural root layout");
    std::vector<int> primary_depth(composed ? 0 : b.nodes.size(), 0);
    for (std::size_t i = 0; i < b.nodes.size(); ++i) {
      const auto &n = b.nodes[i];
      need(i == 0 || (n.parent >= 0 && std::size_t(n.parent) < i &&
               (n.role == ScaleRole::PrimaryStep ||
                n.role == ScaleRole::SecondaryCompression ||
                n.role == ScaleRole::NamingEquivalent)),
           "invalid structural role/parent");
      if (composed) {
        need(n.units && std::isfinite(*n.units) && *n.units > 0,
             "missing or invalid defined space units");
        if (i && n.role != ScaleRole::PrimaryStep)
          need(n.units == b.nodes[n.parent].units,
               "space attachment changed units");
        continue;
      }
      if (!i) continue;
      primary_depth[i] =
          primary_depth[n.parent] + (n.role == ScaleRole::PrimaryStep);
      need(primary_depth[i] <= (parts_exposed ? 1 : 0),
           "unsupported structural primary depth");
    }
    for (const auto &[unused, o] : occurrences)
      need(o.node >= 0 && std::size_t(o.node) < b.nodes.size() &&
               (composed || primary_depth[o.node] ==
                   (parts_exposed && o.id.path.empty() ? 1 : 0)),
           "structural binding inconsistent with exposure");
  }
  std::set<std::pair<OccurrenceId, OccurrenceId>> contacts;
  for (const auto &c : b.contacts) {
    need(active.count(c.a) && active.count(c.b) && !(c.a == c.b),
         "inactive/missing/self contact");
    need(contacts.emplace(std::min(c.a, c.b), std::max(c.a, c.b)).second,
         "duplicate contact");
  }
  if (b.recipe_version != 1 && !b.focal_fields.empty()) {
    using Field = std::pair<int, ObjectKey>;
    std::set<Field> available, selected_fields;
    for (const auto &id : active) {
      const auto &t = *tools.at(key(occurrences.at(id).definition));
      available.emplace(int(FieldKind::SiblingDefinition), t.ref.object);
      for (const auto &p : t.parents)
        available.emplace(int(FieldKind::ParentValue), p.target.object);
      const auto &owner =
          *tools.at(key(occurrences.at({id.entry, {}}).definition));
      std::set<ObjectKey> reached;
      std::function<void(const Tool &)> follow = [&](const Tool &member) {
        for (const auto &g : member.member_of)
          if (reached.insert(g.object).second) {
            available.emplace(int(FieldKind::Membership), g.object);
            follow(target(g));
          }
      };
      if (composed) follow(t);
      follow(owner);
    }
    for (const auto &f : b.focal_fields) {
      const Field field{int(f.kind), f.object};
      need(available.count(field) && selected_fields.insert(field).second,
           "missing, inactive or duplicate focal field");
    }
  }
}
Bundle structural_from_v1(const Bundle &legacy, BundleRef publication,
                          std::vector<FocalField> focal_fields) {
  validate(legacy);
  need(legacy.recipe_version == 1, "adapter requires a legacy v1 recipe");
  need(!(legacy.ref.selection == publication.selection &&
         legacy.ref.revision == publication.revision),
       "structural adapter requires a distinct publication identity");
  auto out = legacy;
  out.ref = std::move(publication);
  out.recipe_version = 2;
  for (const auto &o : legacy.occurrences)
    out.structural_occurrences.push_back({o.id, o.definition, o.node});
  out.occurrences.clear();
  out.focal_fields.assign(std::make_move_iterator(focal_fields.begin()),
                          std::make_move_iterator(focal_fields.end()));
  validate(out);
  return out;
}
}  // namespace warm
