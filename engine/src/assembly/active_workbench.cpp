#include "assembly/projection_access.h"
#include "warm/starting_geometry.h"
#include "assembly/active_assembly.h"
#include "assembly/intrinsic_geometry.h"

#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <tuple>

namespace assembly {
namespace {
void require(bool ok) {
  if (!ok) throw warm::Error("invalid or incomplete active input");
}
Point point(warm::Point p) { return {p.x, p.y, p.z}; }
void local_ref(const LocalRef &r, const warm::Uuid &instance,
               const warm::Uuid &owner) {
  require(
      !r.object.scope.nil() && r.object.scope == instance && r.owner == owner &&
      !r.version.nil() && r.object.address.size() == 5 &&
      codec::decode_token_id(warm::address_text(r.object.address)).has_value());
  for (const auto &part : r.object.address) require(!part.partial);
}
std::string local_name(const LocalRef &r) {
  return warm::key(
      r.object);  // Version stays in provenance, not field identity.
}
std::string occurrence(const warm::Uuid &study, warm::OccurrenceId id) {
  return occurrence_text({study, std::move(id)});
}
}  // namespace

const warm::ObjectKey &Origin::definition() const {
  if (shared.has_value() == local.has_value())
    throw warm::Error("origin requires exactly one provenance pin");
  const auto &object = shared ? shared->object : local->object;
  const auto complete = [](const warm::Uuid &v) { return v.str().size() == 36 && !v.nil(); };
  if ((shared && (!object.scope.nil() || !complete(shared->revision))) ||
      (local && (!complete(object.scope) || !complete(local->version) || !complete(local->owner))) ||
      object.address.size() != 5)
    throw warm::Error("origin requires a complete provenance pin");
  for (const auto &part : object.address)
    if (part.partial || !codec::is_valid_element(part))
      throw warm::Error("origin requires a complete definition address");
  return object;
}

ActiveAssembly::ActiveAssembly(LetterProjection p, warm::Uuid owner,
                               bool required, std::optional<LocalInput> local,
                               MembershipBasis basis)
    : projection_(std::move(p)),
      memberships_(membership_fields(projection_,basis)),
      owner_(std::move(owner)),
      generation_(warm::new_uuid()),
      requires_local_(required),
      membership_basis_(basis),
      local_(std::move(local)) {
  require(!owner_.nil());
  for (const auto &t : projection_.recipe().tools)
    require(t.ref.object.scope.nil());
  if (!local_) return;
  local_ref(local_->source, instance(), owner_);
  std::map<warm::ObjectKey, LocalRef> refs;
  const auto register_ref = [&](const LocalRef &r) {
    local_ref(r, instance(), owner_);
    const auto found = refs.emplace(r.object, r);
    require(found.second || (found.first->second.version == r.version &&
                             found.first->second.owner == r.owner));
  };
  register_ref(local_->source);
  std::set<std::uint64_t> entries;
  for (const auto &o : detail::ProjectionAccess::rows(projection_))
    entries.insert(o.source.entry);
  std::set<warm::ObjectKey> definitions;
  for (const auto &v : local_->values) {
    register_ref(v.ref);
    require(v.mass > 0 &&
            v.mass <= std::uint64_t(std::numeric_limits<std::int64_t>::max()) &&
            definitions.insert(v.ref.object).second &&
            entries.insert(v.entry).second);
    detail::intrinsic_enclosing_radius(v.centroid, v.components);
  }
  for (const auto &e : local_->context) register_ref(e.target);
}
ActiveAssembly ActiveAssembly::assemble(warm::Bundle shared, warm::Uuid owner,
                                        bool required,
                                        std::optional<LocalInput> local, const warm::Uuid &study,
                                        MembershipBasis basis,
                                        std::shared_ptr<const warm::StartingGeometry> starts) {
  if (starts) {
    require(shared.recipe_version == 3 && starts->recipe().selection == shared.ref.selection &&
        starts->recipe().revision == shared.ref.revision);
  }
  auto out = ActiveAssembly(project_recipe(shared,study), std::move(owner), required,
                            std::move(local),basis);
  out.starting_geometry_ = std::move(starts);
  return out;
}
ActiveAssembly ActiveAssembly::revise(std::optional<LocalInput> local) const {
  auto revised = ActiveAssembly(projection_,owner_,requires_local_,std::move(local),membership_basis_);
  revised.focal_fields_ = focal_fields_;
  revised.focus_override_ = focus_override_;
  revised.composed_surface_ = composed_surface_;
  revised.starting_geometry_ = starting_geometry_;
  return revised;
}
ActiveAssembly ActiveAssembly::expose_all(warm::Exposure target) const {
  require(!local_ && inputs_available() && shared_recipe().recipe_version == 2 &&
      (target == warm::Exposure::Aggregate || target == warm::Exposure::Parts));
  detail::PreparationWork work(UINT64_MAX);
  auto current=LetterProjection(projection_,{},LetterProjection::OwnerSpare{});
  auto next=LetterProjection(projection_,{},LetterProjection::OwnerSpare{});
  current.reserve_exposure(work); next.reserve_exposure(work);
  for(const auto &selection:shared_recipe().selections) {
    if(current.exposure(selection.entry)==target) continue;
    current.prepare_exposure(next,{study(),{selection.entry,{}}},target,work);
    std::swap(current,next);
  }
  auto out=ActiveAssembly(std::move(current),owner_,requires_local_,{},membership_basis_);
  out.focal_fields_=focal_fields_;out.focus_override_=focus_override_;
  return out;
}
ActiveAssembly ActiveAssembly::select_composed(warm::RecipeTable<warm::Selection> selections) const {
  require(!local_ && inputs_available() && shared_recipe().recipe_version==3);
  require(std::equal(selections.begin(),selections.end(),shared_recipe().selections.begin(),
      shared_recipe().selections.end(),[](const auto &a,const auto &b) { return a.entry==b.entry; }));
  auto view=shared_recipe();
  view.selections=std::move(selections);
  auto active=project_recipe(view,study());
  // The projected occurrences and counts are live study state. Definition and
  // declaration lookups continue to use the exact acquired publication.
  active.recipe_=projection_.recipe_;
  ActiveAssembly out(std::move(active),owner_,requires_local_,{},membership_basis_);
  out.focal_fields_=focal_fields_;
  out.focus_override_=focus_override_;
  out.composed_surface_=composed_surface_;
  out.starting_geometry_=starting_geometry_;
  return out;
}

struct ActiveAssembly::ResolvedFieldFormula {
  warm::ToolRef definition;
  int level_node;
  FieldUse definition_use;
  std::vector<std::optional<FieldUse>> parent_uses;
};

struct ActiveAssembly::ComposedSurface {
  std::vector<std::string> roles;
  std::vector<ResolvedFieldFormula> formulas;
  std::optional<std::vector<FieldKey>> focus;
};

ActiveAssembly ActiveAssembly::with_composed_field_formulas(std::vector<ComposedFieldFormula> formulas,
    std::optional<std::vector<ComposedFieldFocus>> focus) const {
  const auto &recipe=shared_recipe();
  require(recipe.recipe_version==3 && !local_ && inputs_available());
  const auto key=[](const auto &row) {
    return std::tie(row.definition.object,row.level_node);
  };
  std::sort(formulas.begin(),formulas.end(),[&](const auto &a,const auto &b) {
    return key(a)<key(b);
  });
  std::set<std::string> names{std::string{}};
  for (const auto &formula : formulas) {
    names.insert(formula.definition_use);
    for (const auto &parent : formula.parent_uses)
      if (parent) names.insert(*parent);
  }
  auto surface=std::make_shared<ComposedSurface>();
  surface->roles.assign(names.begin(),names.end());
  surface->formulas.reserve(formulas.size());
  const auto id_of=[&](const std::string &role) {
    return static_cast<FieldUse>(std::lower_bound(surface->roles.begin(),surface->roles.end(),role)-
                                 surface->roles.begin());
  };
  std::map<warm::ObjectKey,const warm::Tool *> definitions;
  for (const auto &tool : recipe.tools) definitions.emplace(tool.ref.object,&tool);
  using UseKey=std::tuple<warm::ObjectKey,int,FieldUse>;
  std::set<UseKey> available;
  for (std::size_t i=0;i<formulas.size();++i) {
    const auto &row=formulas[i];
    require(!i || key(formulas[i-1])!=key(row));
    require(row.level_node>=0 && std::size_t(row.level_node)<recipe.nodes.size());
    const auto role=recipe.nodes[row.level_node].role;
    require(role==warm::ScaleRole::Root || role==warm::ScaleRole::PrimaryStep);
    const auto definition=definitions.find(row.definition.object);
    require(definition!=definitions.end() && definition->second->ref==row.definition &&
            row.parent_uses.size()==definition->second->parents.size());
    ResolvedFieldFormula resolved{row.definition,row.level_node,id_of(row.definition_use),{}};
    resolved.parent_uses.resize(row.parent_uses.size());
    if (focus) available.emplace(row.definition.object,row.level_node,resolved.definition_use);
    for (const auto &parent : definition->second->parents) {
      const auto &use=row.parent_uses.at(parent.ordinal);
      if (!use) continue;
      resolved.parent_uses[parent.ordinal]=id_of(*use);
      if (focus) available.emplace(parent.target.object,row.level_node,*resolved.parent_uses[parent.ordinal]);
    }
    surface->formulas.push_back(std::move(resolved));
  }
  if (focus) {
    auto &bound=surface->focus.emplace();
    for (const auto &target : *focus) {
      const auto definition=definitions.find(target.definition.object);
      require(definition!=definitions.end() && definition->second->ref==target.definition &&
              !target.use.empty() && names.count(target.use));
      const auto use=id_of(target.use);
      require(available.erase({target.definition.object,target.level_node,use})==1);
      bound.push_back({GroupKind::SiblingDefinition,target.definition.object,target.level_node,use});
    }
  }
  auto selected=revise(local_);
  selected.composed_surface_=std::move(surface);
  return selected;
}

std::string_view ActiveAssembly::composed_use_name(FieldUse use) const {
  if (use==FieldUse::Ordinary) return {};
  return composed_surface_->roles.at(static_cast<std::size_t>(use));
}

const std::vector<FieldKey> *ActiveAssembly::composed_focus() const {
  return composed_surface_ && composed_surface_->focus ? &*composed_surface_->focus : nullptr;
}

const ActiveAssembly::ResolvedFieldFormula *ActiveAssembly::composed_formula(
    const warm::ToolRef &definition,int level,detail::PreparationWork *work) const {
  if (!composed_surface_) return nullptr;
  const auto &formulas=composed_surface_->formulas;
  const auto key=std::tie(definition.object,level);
  const auto at=std::lower_bound(formulas.begin(),formulas.end(),key,[&](const auto &row,const auto &target) {
    if (work) {
      work->copy_key(row.definition.object);
      work->copy_key(definition.object);
      work->charge(1);
    }
    return std::tie(row.definition.object,row.level_node)<target;
  });
  if (at==formulas.end() || at->level_node!=level) return nullptr;
  return (work ? work->equal(at->definition,definition) : at->definition==definition) ? &*at : nullptr;
}

FieldUse ActiveAssembly::composed_definition_use(const warm::ToolRef &definition,int level,
    detail::PreparationWork *work) const {
  const auto *formula=composed_formula(definition,level,work);
  return formula ? formula->definition_use : FieldUse::Ordinary;
}

std::optional<FieldUse> ActiveAssembly::composed_parent_use(const warm::ToolRef &definition,
    int level,std::size_t ordinal,detail::PreparationWork *work) const {
  if (!composed_surface_) return FieldUse::Ordinary;
  const auto *formula=composed_formula(definition,level,work);
  return formula ? formula->parent_uses.at(ordinal) : std::nullopt;
}

std::optional<ParentContribution> ActiveAssembly::composed_parent_field(std::size_t index) const {
  const auto &parent=detail::ProjectionAccess::parent(projection_,false,index);
  const auto &definition=detail::ProjectionAccess::tool(projection_,parent.occurrence_index);
  const auto level=detail::ProjectionAccess::composition(projection_,parent.occurrence_index).level_node;
  const auto use=composed_parent_use(definition.ref,level,parent.ordinal);
  if (!use) return std::nullopt;
  auto row=projected_parent(index);
  row.field.kind=composed_field_kind(row.field.kind,*use);
  row.field.level_node=level;
  row.field.use=*use;
  return row;
}
void ActiveAssembly::require_complete_composed_cover() const {
  require(shared_recipe().recipe_version==3);
  // The owning level must cover the whole construction. Additional levels
  // can express a subset of that same mass.
  std::uint64_t remaining=0;
  int owning_level=-1;
  for (std::size_t i=0;i<projection_.occurrence_count();++i) {
    const auto &row=detail::ProjectionAccess::row(projection_,i);
    const auto &binding=detail::ProjectionAccess::composition(projection_,i);
    if (row.source.path.empty()) {
      require(!remaining);
      remaining=detail::ProjectionAccess::tool(projection_,i).mass.value_or(0);
      owning_level=binding.level_node;
    }
    if (binding.level_node==owning_level) {
      require(binding.represented_mass<=remaining);
      remaining-=binding.represented_mass;
    }
  }
  require(!remaining);
}
MembershipFields ActiveAssembly::composed_membership_inventory() const {
  require(shared_recipe().recipe_version==3);
  return MembershipFields::collect(projection_,true);
}
ActiveAssembly ActiveAssembly::restart() const {
  auto rebuilt = assemble(projection_.recipe(),owner_,requires_local_,local_,{},membership_basis_);
  rebuilt.focal_fields_ = focal_fields_;
  rebuilt.focus_override_ = focus_override_;
  rebuilt.composed_surface_ = composed_surface_;
  rebuilt.starting_geometry_ = starting_geometry_;
  return rebuilt;
}
ActiveAssembly ActiveAssembly::focus(std::vector<FocalField> fields) const {
  auto focused = revise(local_);
  focused.focal_fields_ = std::move(fields);
  focused.focus_override_ = true;
  return focused;
}
std::vector<Origin> ActiveAssembly::origins() const {
  std::vector<Origin> out;
  for (std::size_t i=0;i<projection_.occurrence_count();++i) {
    const auto &o=detail::ProjectionAccess::row(projection_,i);
    auto study=projection_.study();
    auto source=o.source;
    auto definition=detail::ProjectionAccess::definition(projection_,i);
    out.push_back({{std::move(study),std::move(source)},std::move(definition),{}});
  }
  if (local_)
    for (const auto &v : local_->values)
      out.push_back({{study(), {v.entry, {}}}, {}, v.ref});
  return out;
}
StructuralStudyInput ActiveAssembly::bind_structure(const std::vector<StudyNode> &nodes) const {
  require(inputs_available());
  if (local_)
    throw warm::Error("structural active binding does not yet support local overlays");
  auto input = memberships_.bind_structure(projection_, nodes);
  // An explicit empty override clears recipe focus. No override preserves it.
  if (focus_override_)
    input.focal_fields.assign(focal_fields_.begin(), focal_fields_.end());
  return input;
}
StudyInput ActiveAssembly::bind(const std::vector<StudyNode> &nodes) const {
  require(inputs_available());
  auto input = memberships_.bind(projection_, nodes);
  input.focal_fields.assign(focal_fields_.begin(),focal_fields_.end());
  if (!local_) return input;
  for (const auto &v : local_->values) {
    require(input.capacity < std::numeric_limits<int>::max());
    const auto id = occurrence(study(), {v.entry, {}});
    input.definitions.push_back(
        {InputText(local_name(v.ref)), v.mass, v.centroid, {v.components.begin(),v.components.end()}, {}});
    input.occurrences.push_back({InputText(id), InputText(local_name(v.ref)), input.capacity++, 0,
                                 point(v.initial.position),
                                 point(v.initial.velocity)});
  }
  for (const auto &e : local_->context)
    input.memberships.push_back(
        {InputText(occurrence(study(), e.occurrence)), InputText(local_name(e.target))});
  std::set<warm::OccurrenceId> moved;
  for (const auto &p : local_->placements) {
    require(moved.insert(p.occurrence).second);
    const auto id = occurrence(study(), p.occurrence);
    auto found =
        std::find_if(input.occurrences.begin(), input.occurrences.end(),
                     [&](const auto &o) { return std::string(o.id) == id; });
    require(found != input.occurrences.end());
    found->position = point(p.initial.position);
    found->velocity = point(p.initial.velocity);
  }
  std::set<warm::ObjectKey> resized;
  for (const auto &g : local_->geometry) {
    require(g.shared_definition.scope.nil() &&
            resized.insert(g.shared_definition).second);
    auto found = std::find_if(
        input.definitions.begin(), input.definitions.end(),
        [&](const auto &d) { return std::string(d.id) == warm::key(g.shared_definition); });
    require(found != input.definitions.end());
    found->centroid = g.centroid;
    found->components.assign(g.components.begin(),g.components.end());
  }
  return input;
}

}  // namespace assembly
