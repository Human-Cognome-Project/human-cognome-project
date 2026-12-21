#include "assembly/projection_access.h"
#include "assembly/folded_field_shares.h"
#include "assembly/structural_admission_plan.h"
#include "assembly/intrinsic_geometry.h"
#include "field/cascade_source.h"
#include "taichi/ir/snode.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <map>
#include <new>
#include <tuple>

namespace assembly::detail {
namespace {
struct Refusal {
  AdmissionPlanStatus status;
  field::BudgetFailure failure{};
};
void need(bool ok, AdmissionPlanStatus status = AdmissionPlanStatus::InvalidInput) {
  if (!ok) throw Refusal{status};
}
std::uint64_t sum(std::uint64_t a, std::uint64_t b) {
  need(b <= UINT64_MAX-a, AdmissionPlanStatus::Overflow);
  return a+b;
}
bool same_field(const FieldKey &a, const FieldKey &b, PreparationWork &w) {
  w.charge(1);
  return a.kind == b.kind && a.level_node == b.level_node && a.use == b.use &&
      a.organizer == b.organizer && w.equal(a.object,b.object);
}
warm::ObjectKey copy_object(const warm::ObjectKey &key,
    const std::shared_ptr<ReservationDomain> &domain, PreparationWork &w) {
  w.copy_key(key);
  auto scope = warm::Uuid(key.scope,domain);
  codec::Address address(key.address.begin(),key.address.end(),
      SharedReservationAllocator<codec::AddressElement>(domain));
  return {std::move(scope),std::move(address)};
}
warm::ToolRef copy_ref(const warm::ToolRef &ref,
    const std::shared_ptr<ReservationDomain> &domain, PreparationWork &w) {
  auto object = copy_object(ref.object,domain,w);
  w.copy_key(ref.revision);
  auto revision = warm::Uuid(ref.revision,domain);
  return {std::move(object),std::move(revision)};
}
warm::OccurrenceId copy_occurrence(const warm::OccurrenceId &key,
    const std::shared_ptr<ReservationDomain> &domain, PreparationWork &w) {
  w.copy_key(key);
  warm::OccurrencePath path(key.path.begin(),key.path.end(),
      SharedReservationAllocator<std::uint32_t>(domain));
  return {key.entry,std::move(path)};
}
AdmissionSource empty_source(const std::shared_ptr<ReservationDomain> &domain) {
  // GCC 11 does not fully unwind allocating nested aggregate temporaries.
  // Construct independent owners first; only nonallocating moves form the row.
  auto owner = warm::Uuid(domain);
  auto study = warm::Uuid(domain);
  auto generation = warm::Uuid(domain);
  auto selection = warm::Uuid(domain);
  auto revision = warm::Uuid(domain);
  warm::BundleRef recipe{std::move(selection),std::move(revision)};
  return {std::move(owner),std::move(study),std::move(generation),std::move(recipe)};
}
// Compare the existing scope/address encoding without an unaccounted temporary
// std::string from warm::key. Both spelling and field kind must match.
bool same_focus(const FocalField &request, const FieldKey &key, PreparationWork &w) {
  w.charge(1); w.elements(request.value.size(),1); w.copy_key(key.object);
  if (request.kind != key.kind || key.object.address.size() != 5) return false;
  const auto &text = request.value;
  const auto &scope = key.object.scope.str();
  if (text.size() != scope.size()+15 ||
      !std::equal(scope.begin(),scope.end(),text.begin()) || text[scope.size()] != '/')
    return false;
  std::size_t at = scope.size()+1;
  for (std::size_t i=0; i<5; ++i) {
    const auto &e = key.object.address[i];
    if (e.partial || !codec::is_valid_element(e)) return false;
    if (i && text[at++] != codec::kDelimiter) return false;
    if (text[at++] != codec::kAlphabet[e.first] ||
        text[at++] != codec::kAlphabet[e.second]) return false;
  }
  return true;
}
template<class T> void reserve(ReservedVector<T> &v, std::uint64_t count, PreparationWork &w) {
  need(count <= v.max_size(),AdmissionPlanStatus::Overflow);
  w.elements(count,sizeof(T));
  v.reserve(count);
}
}

StructuralAdmissionPlan::StructuralAdmissionPlan(const std::shared_ptr<ReservationDomain> &domain)
    : domain_(domain), source_(empty_source(domain)),
      commands_(ReservationAllocator<field::UpdateCommand>(domain.get())),
      intrinsics_(ReservationAllocator<field::PlacementIntrinsic>(domain.get())),
      occurrences_(ReservationAllocator<AdmissionOccurrenceCommand>(domain.get())),
      fields_(ReservationAllocator<AdmissionFieldCommand>(domain.get())),
      focus_(ReservationAllocator<field::UpdateRef>(domain.get())),
      nodes_(ReservationAllocator<field::LiveRefreshNode>(domain.get())),
      children_(ReservationAllocator<int>(domain.get())),
      contributions_(ReservationAllocator<field::LiveRefreshContribution>(domain.get())),
      organizers_(ReservationAllocator<field::LiveRefreshOrganizer>(domain.get())),
      frames_(ReservationAllocator<field::LiveRefreshFrame>(domain.get())),
      recipients_(ReservationAllocator<field::LiveRefreshRecipient>(domain.get())) {}

AdmissionPlanResult StructuralAdmissionPlan::build(const ActiveAssembly &assembly,
    const AdmissionBindings &bindings, const field::PreparedCapacity &capacity,
    const std::shared_ptr<ReservationDomain> &domain, std::uint64_t allowance) {
  AdmissionPlanResult result;
  PreparationWork w(allowance);
  try {
    w.charge(1); // Fixed header/control setup; sized work is charged separately.
    need(bool(domain));
    auto plan = reserve_unique<StructuralAdmissionPlan>(domain,[&](auto *p) {
      ::new (static_cast<void *>(p)) StructuralAdmissionPlan(domain);
    });
    plan->prepare(assembly,bindings,capacity,w);
    result.plan = std::move(plan);
    result.status = AdmissionPlanStatus::Ok;
  } catch (const Refusal &r) {
    result.status = r.status; result.failure = r.failure;
  } catch (const PreparationStop &stop) {
    result.status = stop.result.status == PreparationStatus::Overflow
        ? AdmissionPlanStatus::Overflow : AdmissionPlanStatus::WorkExhausted;
    result.work = stop.result;
  } catch (const ReservationStop &) {
    result.status = domain->result().status == ReservationStatus::Overflow
        ? AdmissionPlanStatus::Overflow : AdmissionPlanStatus::AllocationExhausted;
  } catch (const std::bad_alloc &) {
    result.status = AdmissionPlanStatus::AllocationExhausted;
  } catch (const std::invalid_argument &) {
    result.status = AdmissionPlanStatus::InvalidNumerics;
  }
  if (result.work.status == PreparationStatus::Ok) result.work = w.result();
  if (domain) result.reservation = domain->result();
  return result;
}

void StructuralAdmissionPlan::prepare(const ActiveAssembly &assembly,
    const AdmissionBindings &b, const field::PreparedCapacity &capacity, PreparationWork &w) {
  using field::Budget;
  using field::UpdateCommand;
  using field::UpdateOp;
  using field::UpdateRef;
  const auto &p = assembly.projection_;
  need(w.equal(assembly.memberships_.study_,p.study()));
  const auto &recipe = p.recipe();
  const bool composed = recipe.recipe_version == 3;
  const auto &limits = capacity.limits();
  const bool independent = capacity.independent_fields();
  const bool organizers = b.composed_organizers;
  const bool physical_links = capacity.composed_neighbours();
  if (physical_links) {
    need(organizers && b.composed_member_self && !recipe.contacts.empty() &&
         b.contact_spans.size()==recipe.contacts.size());
    for (float span : b.contact_spans) {
      w.charge(1);
      need(std::isnormal(span) && span>0,AdmissionPlanStatus::InvalidNumerics);
    }
  } else need(b.contact_spans.empty());
  need(!organizers || (composed && independent && capacity.profile().retained_float() &&
                       capacity.direct_targets() && capacity.owned_positions()),
       AdmissionPlanStatus::Unsupported);
  const auto cap = [&](Budget kind, std::uint64_t required) {
    w.charge(1);
    if (required > limits[kind])
      throw Refusal{AdmissionPlanStatus::CapacityExhausted,{kind,required,limits[kind]}};
  };
  need(capacity.profile().transactional() &&
       (recipe.recipe_version == 2 || (composed && independent)) &&
       assembly.inputs_available() && !assembly.local_,AdmissionPlanStatus::Unsupported);
  need(w.equal(b.source.owner,assembly.owner()) && w.equal(b.source.study,assembly.study()) &&
       w.equal(b.source.generation,assembly.generation()) &&
       w.equal(b.source.recipe.selection,recipe.ref.selection) &&
       w.equal(b.source.recipe.revision,recipe.ref.revision));
  // No implicit coordinate rebase or restart hints in the initial plan subset.
  w.elements(b.frame_anchor.size(),1);
  for (double coordinate : b.frame_anchor)
    need(coordinate == 0,AdmissionPlanStatus::Unsupported);
  cap(Budget::Particles,b.bodies.size()); cap(Budget::Fields,b.fields.size());
  cap(Budget::CascadeNodes,b.comparisons.size()); cap(Budget::Focus,b.focus.size());
  need(!b.bodies.empty());
  if (independent)
    need(b.fields.empty() && b.comparisons.empty() && !b.character_rollup &&
         !b.endpoint_rollup && b.nibble_scopes.empty());
  else
    need(!b.fields.empty() && !b.focus.empty());
  need(b.layout.size() == recipe.nodes.size() && !b.layout.empty());
  ReservedVector<double> units{ReservationAllocator<double>(domain_.get())};
  reserve(units,b.layout.size(),w);
  for (std::size_t i=0; i<b.layout.size(); ++i) {
    w.charge(1);
    const auto &v = b.layout[i];
    const auto &node = v.node;
    need(node.layout && node.parent == recipe.nodes[i].parent &&
         int(node.role) == int(recipe.nodes[i].role));
    for (std::size_t j=0; j<i; ++j) { w.charge(1); need(node.layout != b.layout[j].node.layout); }
    double expected = 1;
    if (!i) need(node.parent == -1 && node.role == ScaleRole::Root &&
                 node.layout->type == taichi::lang::SNodeType::root);
    else {
      need(node.parent >= 0 && std::size_t(node.parent) < i);
      bool child = false;
      for (const auto &c : b.layout[node.parent].node.layout->ch) {
        w.charge(1); child |= c.get() == node.layout;
      }
      need(child);
      expected = units[node.parent];
      switch (node.role) {
        case ScaleRole::PrimaryStep: expected *= 64; break;
        case ScaleRole::SecondaryCompression:
        case ScaleRole::NamingEquivalent: break;
        default: need(false);
      }
    }
    if (composed) expected = recipe.nodes[i].units.value_or(0);
    need(field::NumericalProfile::supported_real(expected) && expected > 0 &&
         v.units == expected,AdmissionPlanStatus::Unsupported);
    units.push_back(expected);
  }
  const auto tool = [&](const warm::ToolRef &ref) -> const warm::Tool & {
    const warm::Tool *found = nullptr;
    for (const auto &t : recipe.tools) {
      w.charge(1);
      if (w.equal(t.ref.object,ref.object)) { need(!found && w.equal(t.ref,ref)); found = &t; }
    }
    need(found); return *found;
  };
  const bool separate_memberships = capacity.separate_membership_roots();
  const auto location = [&](const warm::OccurrenceId &id) {
    const auto &rows = ProjectionAccess::rows(p);
    const auto at = std::lower_bound(rows.begin(),rows.end(),id,
        [&](const auto &row,const auto &key) { w.copy_key(row.source); w.copy_key(key); return row.source<key; });
    need(at!=rows.end() && w.equal(at->source,id));
    return std::size_t(at-rows.begin());
  };
  const auto level = [&](std::size_t index) {
    return composed ? ProjectionAccess::composition(p,index).level_node : -1;
  };
  const auto represented = [&](std::size_t index,const warm::Tool &definition) {
    return composed ? ProjectionAccess::composition(p,index).represented_mass : *definition.mass;
  };
  const auto exact_mass = [&](std::size_t index,const warm::Tool &definition) {
    return organizers ? *definition.mass : represented(index,definition);
  };
  const auto visit_parent_shares = [&](std::size_t index,const warm::Tool &definition,const auto &emit) {
    std::uint64_t total=0;
    if (!composed) {
      for (const auto &parent : definition.parents) {
        total=sum(total,parent.contribution);
        emit(parent.target.object,parent.contribution,parent.ordinal,FieldUse::Ordinary);
      }
      return total;
    }
    const auto &rows=ProjectionAccess::active_parents(p);
    const auto first=std::lower_bound(rows.begin(),rows.end(),index,
        [&](const auto &row,std::size_t key) { w.charge(1); return row.occurrence_index<key; });
    for (auto at=first;at!=rows.end() && at->occurrence_index==index;++at) {
      total=sum(total,at->count);
      if (const auto use=assembly.composed_parent_use(definition.ref,level(index),at->ordinal,&w)) {
        const auto &pin=ProjectionAccess::parent_target(p,false,at-rows.begin(),&w);
        emit(pin.object,at->count,at->ordinal,*use);
      }
    }
    return total;
  };
  const auto definition_use=[&](std::size_t index,const warm::Tool &definition) {
    return assembly.composed_definition_use(definition.ref,level(index),&w);
  };
  if (separate_memberships)
    need(!b.character_rollup && !b.endpoint_rollup && b.focus.size()==1 &&
         b.focus.front().kind==GroupKind::ParentValue);
  ReservedVector<std::size_t> ordered{ReservationAllocator<std::size_t>(domain_.get())};
  reserve(ordered,b.bodies.size(),w);
  std::uint64_t edges = 0;
  const auto no_parent = p.occurrence_count();
  ReservedVector<std::size_t> frame_parent{ReservationAllocator<std::size_t>(domain_.get())};
  ReservedVector<std::uint64_t> member_mass{ReservationAllocator<std::uint64_t>(domain_.get())};
  std::uint64_t frame_count = 0, organizer_count = 0;
  if (organizers) {
    reserve(frame_parent,p.occurrence_count(),w);
    reserve(member_mass,p.occurrence_count(),w);
    frame_parent.resize(p.occurrence_count(),no_parent);
    member_mass.resize(p.occurrence_count());
  }
  for (std::size_t index=0;index<p.occurrence_count();++index) {
    const auto &o=ProjectionAccess::row(p,index);
    w.charge(1);
    if (!o.active) continue;
    const auto *definition=ProjectionAccess::resolve(p,index,&w); need(definition);
    const auto residual=represented(index,*definition);
    if (!organizers && !residual) continue;
    need(ordered.size() < b.bodies.size());
    ordered.push_back(index);
    if (!composed) edges=sum(edges,sum(1,definition->parents.size()));
    if (organizers) {
      for (auto parent=ProjectionAccess::composition(p,index).parent; parent;
           parent=ProjectionAccess::composition(p,*parent).parent) {
        w.charge(1);
        if (!ProjectionAccess::row(p,*parent).active) continue;
        frame_parent[index]=*parent;
        organizer_count+=member_mass[*parent]==0;
        member_mass[*parent]=sum(member_mass[*parent],*definition->mass);
        ++frame_count;
        break;
      }
    }
    if (separate_memberships) {
      const auto *letter = o.byte ? ProjectionAccess::resolve(p,o.byte->owner_index,&w) : definition;
      need(letter && letter->mass==2 && letter->parents.size()==1);
      const auto &byte = letter->parents.front();
      need(byte.ordinal==0 && byte.contribution==2 && w.equal(byte.target.object,b.focus.front().object));
      if (o.byte) {
        need(o.byte->character_ordinal==0 && o.byte->byte_ordinal==0 &&
             w.equal(o.byte->character,byte.target) && w.equal(definition->ref,byte.target));
        edges = sum(edges,1);
      }
    }
  }
  need(ordered.size() == b.bodies.size());
  const warm::Tool *endpoint_rollup = nullptr;
  if (b.endpoint_rollup) {
    w.charge(1);
    need(!b.character_rollup);
    const auto owner_index = ProjectionAccess::find(p,b.endpoint_rollup->owner,w);
    need(owner_index<p.occurrence_count());
    const auto &owner = ProjectionAccess::row(p,owner_index);
    endpoint_rollup = ProjectionAccess::resolve(p,owner_index,&w);
    need(endpoint_rollup && !owner.active && !owner.byte &&
         w.equal(endpoint_rollup->ref,b.endpoint_rollup->endpoint));
    const auto &parents = endpoint_rollup->parents;
    need(!parents.empty() && parents.size() <= ordered.size());
    ReservedVector<std::uint64_t> counts{ReservationAllocator<std::uint64_t>(domain_.get())};
    reserve(counts,parents.size(),w);
    counts.resize(parents.size());
    for (const auto index : ordered) {
      w.charge(1);
      const auto &part = ProjectionAccess::row(p,index);
      const auto *definition = ProjectionAccess::resolve(p,index,&w);
      // The sealed projection binds each byte to the full parent pin and both
      // source ordinals. Check the active cohort's exact counts per parent.
      need(definition && part.byte && part.byte->owner_index == owner_index &&
           part.byte->character_ordinal < counts.size());
      auto &count = counts[part.byte->character_ordinal];
      count = sum(count,*definition->mass);
    }
    std::uint64_t total = 0;
    for (std::size_t i=0; i<counts.size(); ++i) {
      w.charge(1);
      need(counts[i] && counts[i] == parents[i].contribution);
      total = sum(total,counts[i]);
    }
    need(total == *endpoint_rollup->mass);
    edges = sum(edges,sum(ordered.size(),ordered.size()));
  }
  if (b.character_rollup) {
    w.charge(1);
    const auto &rollup = *b.character_rollup;
    const auto owner_index = ProjectionAccess::find(p,rollup.owner,w);
    need(owner_index < p.occurrence_count());
    const auto &owner = ProjectionAccess::row(p,owner_index);
    const auto *endpoint = ProjectionAccess::resolve(p,owner_index,&w);
    need(endpoint && !owner.active && !owner.byte && owner.complete_character &&
         w.equal(*owner.complete_character,rollup.character) && endpoint->parents.size() == 1);
    const auto &character = tool(rollup.character);
    need(character.mass && *character.mass == *endpoint->mass &&
         character.parents.size() >= 2 && character.parents.size() == ordered.size());
    // The existing projection checks each byte's complete source relationship.
    // Match the whole active cohort to the ordered scalar construction here.
    std::uint64_t total = 0;
    for (std::size_t i=0; i<ordered.size(); ++i) {
      w.charge(1);
      const auto &part = ProjectionAccess::row(p,ordered[i]);
      const auto *definition = ProjectionAccess::resolve(p,ordered[i],&w);
      const auto &edge = character.parents[i];
      need(definition && part.byte && part.byte->owner_index == owner_index &&
           part.byte->character_ordinal == 0 && part.byte->byte_ordinal == i &&
           edge.ordinal == i && w.equal(definition->ref,edge.target) &&
           *definition->mass == edge.contribution);
      total = sum(total,edge.contribution);
    }
    need(total == *character.mass);
    edges = sum(edges,ordered.size());
  }
  // A comparison belongs to the resolved role. Level selects a declaration
  // and provides reporting provenance. Only a local member packet has an owner.
  struct SourceField {
    GroupKind kind;
    const warm::ObjectKey *object;
    int level;
    FieldUse use;
    std::optional<std::size_t> organizer{};
  };
  const auto less = [&w](const SourceField &a, const SourceField &c) {
    w.charge(1);
    if (a.kind != c.kind) return a.kind < c.kind;
    if (a.use != c.use) return a.use < c.use;
    if (a.organizer != c.organizer) return a.organizer < c.organizer;
    w.copy_key(*a.object); w.copy_key(*c.object);
    return *a.object < *c.object;
  };
  const auto source_bit=[](GroupKind kind) { return 1u<<static_cast<unsigned>(kind); };
  struct DerivedField { int index; unsigned source_kinds; };
  using FieldEntry = std::pair<const SourceField,DerivedField>;
  std::map<SourceField,DerivedField,decltype(less),ReservationAllocator<FieldEntry>>
      derived(less,ReservationAllocator<FieldEntry>(domain_.get()));
  std::optional<MembershipFields> declarations;
  if (composed)
    declarations.emplace(MembershipFields::collect(p,true,domain_,&w,MembershipBasis::OwningLetter,true));
  const auto &members=declarations ? *declarations : assembly.memberships_;
  const auto add = [&](GroupKind kind,const warm::ObjectKey &object,int at_level,
                       FieldUse use=FieldUse::Ordinary,
                       std::optional<std::size_t> organizer=std::nullopt) {
    w.charge(1);
    const SourceField key{composed_field_kind(kind,use),&object,at_level,use,organizer};
    const auto at = derived.lower_bound(key);
    if (at != derived.end() && !less(key,at->first)) {
      at->second.source_kinds|=source_bit(kind);
      return;
    }
    cap(Budget::Fields,sum(derived.size(),1));
    cap(Budget::CascadeNodes,sum(derived.size(),1));
    derived.emplace_hint(at,key,DerivedField{0,source_bit(kind)});
  };
  using Slot=std::pair<std::size_t,std::uint32_t>;
  using SlotEntry=std::pair<const Slot,std::size_t>;
  std::map<Slot,std::size_t,std::less<>,ReservationAllocator<SlotEntry>>
      children(std::less<>{},ReservationAllocator<SlotEntry>(domain_.get()));
  if (composed) {
    for (std::size_t i=0;i<no_parent;++i) {
      w.charge(1);
      if (const auto parent=ProjectionAccess::composition(p,i).parent)
        need(children.emplace(Slot{*parent,ProjectionAccess::row(p,i).source.path.back()},i).second);
    }
  }
  if (independent) {
    for (auto index : ordered) {
      const auto &definition=ProjectionAccess::tool(p,index,&w);
      const auto at_level = level(index);
      if (represented(index,definition))
        add(GroupKind::SiblingDefinition,definition.ref.object,at_level,definition_use(index,definition));
      if (frame_count && member_mass[index])
        add(GroupKind::ParentValue,definition.ref.object,at_level,definition_use(index,definition),index);
      visit_parent_shares(index,definition,[&](const auto &object,auto,auto ordinal,FieldUse use) {
        // A named ordinal explicitly exposes a use. A default stored slot
        // alone cannot open a comparison for its folded contents.
        if (composed && use==FieldUse::Ordinary) {
          const auto child=children.find({index,ordinal});
          if (child==children.end() || !ProjectionAccess::row(p,child->second).active) return;
        }
        add(GroupKind::ParentValue,object,at_level,use);
      });
    }
    for (const auto &member : members.contributions_) {
      w.charge(1);
      need(member.target_index < members.targets_.size());
      const auto &target=members.targets_[member.target_index];
      if (!composed) add(member.kind,target.object,-1);
      else {
        const auto index=location(member.occurrence);
        if (ProjectionAccess::row(p,index).active && ProjectionAccess::composition(p,index).represented_mass)
          add(member.kind,target.object,level(index));
      }
    }
  }
  int next_field=0;
  for (auto &entry : derived) entry.second.index=next_field++;

  using RowKey=std::tuple<std::size_t,int,std::uint64_t,int>;
  using RowEntry=std::pair<const RowKey,std::uint64_t>;
  std::map<RowKey,std::uint64_t,std::less<>,ReservationAllocator<RowEntry>>
      sources(std::less<>{},ReservationAllocator<RowEntry>(domain_.get()));
  struct ContextualShare { std::size_t body,field; std::uint64_t count; };
  ReservedVector<ContextualShare> contextual{ReservationAllocator<ContextualShare>(domain_.get())};
  if (composed) {
    // Each terminal parcel belongs to exactly one exposed body. A branch
    // absent from the occurrence table still owns its exact ordinal share.
    // Traverse outward so a repeated declaration along one path is credited
    // once, while equal pins on different ordinals retain both masses.
    using BindingEntry=std::pair<const std::size_t,int>;
    std::multimap<std::size_t,int,std::less<>,ReservationAllocator<BindingEntry>>
        memberships(std::less<>{},ReservationAllocator<BindingEntry>(domain_.get()));
    for (const auto &member : members.contributions_) {
      w.charge(1);
      const auto &target=members.targets_[member.target_index];
      const auto at=derived.find({member.kind,&target.object,-1,FieldUse::Ordinary});
      if (at!=derived.end()) memberships.emplace(location(member.occurrence),at->second.index);
    }
    ReservedVector<std::size_t> seen{ReservationAllocator<std::size_t>(domain_.get())};
    reserve(seen,derived.size(),w);
    seen.resize(derived.size());
    // A definition and its ordinal formulas bind to their represented
    // occurrence at the declaration's level. A shared membership instead
    // follows the finest exposed position of each portion of its mass.
    using Cover=std::pair<std::size_t,std::size_t>;
    ReservedVector<Cover> cover{ReservationAllocator<Cover>(domain_.get())};
    reserve(cover,recipe.nodes.size(),w);
    cover.resize(recipe.nodes.size());
    FoldedFieldShares folded(assembly,w,domain_.get());
    const auto eligible=[&](GroupKind kind,const warm::ObjectKey &object,FieldUse use) {
      return derived.count({kind,&object,-1,use})!=0;
    };
    std::size_t parcel=0;
    const auto contribute=[&](std::size_t leaf,std::uint64_t count,std::optional<std::uint32_t> slot) {
      ++parcel;
      const auto missing=slot;
      auto body=leaf;
      while (!ProjectionAccess::row(p,body).active || !ProjectionAccess::composition(p,body).represented_mass) {
        w.charge(1);
        const auto parent=ProjectionAccess::composition(p,body).parent;
        need(parent.has_value());
        body=*parent;
      }
      const auto credit=[&](std::size_t source,int field,std::uint64_t ordinal,int at_level) {
        w.charge(1);
        if (seen[field]==parcel) return;
        seen[field]=parcel;
        auto &mass=sources[{source,field,ordinal,physical_links ? at_level : 0}];
        mass=sum(mass,count);
      };
      for (auto index=leaf;;) {
        w.charge(1);
        const auto &binding=ProjectionAccess::composition(p,index);
        const auto &definition=ProjectionAccess::tool(p,index,&w);
        auto &owner=cover.at(binding.level_node);
        const auto active=ProjectionAccess::row(p,index).active;
        if (active && owner.first!=parcel) owner={parcel,index};
        const auto resolve=[&](GroupKind kind,const warm::ObjectKey &object,FieldUse use,
                               std::uint64_t ordinal) {
          const auto at=derived.find({composed_field_kind(kind,use),&object,binding.level_node,use});
          if (at!=derived.end()) credit(active ? owner.second : body,at->second.index,ordinal,binding.level_node);
        };
        resolve(GroupKind::SiblingDefinition,definition.ref.object,definition_use(index,definition),0);
        if (slot) {
          const auto &edge=definition.parents.at(*slot);
          if (const auto use=assembly.composed_parent_use(definition.ref,binding.level_node,*slot,&w))
            resolve(GroupKind::ParentValue,edge.target.object,*use,*slot);
        }
        const auto range=memberships.equal_range(index);
        for (auto it=range.first;it!=range.second;++it) credit(body,it->second,0,binding.level_node);
        if (!binding.parent) break;
        slot=ProjectionAccess::row(p,index).source.path.back();
        index=*binding.parent;
      }
      if (missing) {
        const auto &pin=ProjectionAccess::tool(p,leaf,&w).parents.at(*missing).target;
        for (const auto &[key,mass] : folded.get(pin,level(leaf),eligible)) {
          w.charge(1);
          const auto &[kind,target,use,ordinal]=key;
          const auto field=derived.at({kind,&folded.object(target),-1,use}).index;
          // A declaration already credited on the enclosing path covers
          // the whole parcel. Otherwise keep all of its eligible ordinals.
          if (seen[field]==parcel) continue;
          auto &total=sources[{body,field,ordinal,physical_links ? level(leaf) : 0}];
          total=sum(total,mass);
        }
      }
    };
    for (std::size_t i=0;i<no_parent;++i) {
      const auto &definition=ProjectionAccess::tool(p,i,&w);
      if (definition.parents.empty()) contribute(i,*definition.mass,std::nullopt);
      for (const auto &edge : definition.parents) {
        w.charge(1);
        if (!children.count({i,edge.ordinal})) contribute(i,edge.contribution,edge.ordinal);
      }
    }
    // An organizer whose mass is fully distributed still receives its own
    // whole-field target. The member poll alone owns its local self term.
    if (frame_count) {
      reserve(contextual,memberships.size(),w);
      for (const auto &[index,field] : memberships) {
        w.charge(1);
        if (!member_mass[index]) continue;
        const auto source=sources.lower_bound({index,field,0,0});
        if (source==sources.end() || std::get<0>(source->first)!=index ||
            std::get<1>(source->first)!=field)
          contextual.push_back({index,std::size_t(field),*ProjectionAccess::tool(p,index,&w).mass});
      }
    }
    edges=sum(sources.size(),frame_count);
  } else {
    edges=sum(edges,members.contributions_.size());
  }
  // A composed contact is one binary target with two full sources. Keep
  // the force/velocity contact ledger separate.
  const auto contacts=physical_links ? 0 : recipe.contacts.size();
  if (physical_links) edges=sum(edges,sum(recipe.contacts.size(),recipe.contacts.size()));
  cap(Budget::Participation,edges); cap(Budget::Contacts,contacts);
  const auto field_count = independent ? sum(derived.size(),b.contact_spans.size()) : b.fields.size();
  if (physical_links) {
    cap(Budget::Fields,field_count);
    cap(Budget::CascadeNodes,field_count);
  }
  const auto commands = sum(sum(ordered.size(),field_count),sum(edges,contacts));
  cap(Budget::BootstrapCommands,commands);
  need(commands <= INT_MAX,AdmissionPlanStatus::Overflow);
  std::sort(ordered.begin(),ordered.end(),[&](std::size_t a, std::size_t c) {
    const auto &left=ProjectionAccess::row(p,a).source,&right=ProjectionAccess::row(p,c).source;
    w.copy_key(left); w.copy_key(right);
    return left < right;
  });
  reserve(commands_,commands,w); reserve(intrinsics_,ordered.size(),w);
  reserve(occurrences_,ordered.size(),w); reserve(fields_,field_count,w);
  reserve(focus_,composed && !b.focus.empty() ? field_count : b.focus.size(),w);
  reserve(nodes_,independent ? field_count : b.comparisons.size(),w);
  reserve(contributions_,edges,w);
  reserve(organizers_,organizer_count,w);
  reserve(frames_,frame_count,w);
  reserve(recipients_,contextual.size(),w);
  for (const auto *id : {&b.source.owner,&b.source.study,&b.source.generation,
                        &b.source.recipe.selection,&b.source.recipe.revision}) w.copy_key(*id);
  source_ = b.source; // All destinations already have domain-attached allocators.
  const auto append = [&](const UpdateCommand &command) {
    w.charge(sizeof(command)); need(commands_.size() < commands);
    const int index = int(commands_.size()); commands_.push_back(command); return index;
  };
  for (std::size_t i=0; i<ordered.size(); ++i) {
    const auto &o = ProjectionAccess::row(p,ordered[i]);
    const auto *resolved=ProjectionAccess::resolve(p,ordered[i],&w); need(resolved);
    const auto &pin=resolved->ref;
    need(w.equal(p.study(),source_.study));
    const AdmissionBody *input = nullptr;
    for (const auto &v : b.bodies) {
      w.charge(1);
      if (ProjectionAccess::matches(p,ordered[i],v.occurrence,w)) { need(!input); input = &v; }
    }
    need(input && w.equal(input->definition,pin) && input->node == o.node &&
         o.node >= 0 && std::size_t(o.node) < units.size());
    need(input->kind > 0 && input->kind <= 255 && input->address >= 0);
    cap(Budget::Potential,std::uint64_t(input->address)+1);
    const bool point = capacity.direct_targets();
    need(field::NumericalProfile::supported_real(input->mass) && input->mass > 0,
         AdmissionPlanStatus::InvalidNumerics);
    for (std::size_t j=0; j<i; ++j) {
      w.charge(1); need(commands_[j].address != input->address);
      if (!point) {
        const auto &g = intrinsics_[j].geometry;
        const bool same = w.equal(occurrences_[j].definition,input->definition);
        need(same ? (g.definition == input->geometry.definition && g.revision == input->geometry.revision)
                  : (g.definition != input->geometry.definition || g.revision != input->geometry.revision));
      }
    }
    const auto &definition = tool(pin);
    need(definition.mass && *definition.mass);
    double radius = 0;
    if (!point) {
      need(input->geometry.complete && input->geometry.definition && input->geometry.revision);
      const warm::Geometry *geometry = nullptr;
      for (const auto &g : recipe.geometry) {
        w.charge(1);
        if (w.equal(g.object,pin.object)) { need(!geometry); geometry = &g; }
      }
      need(geometry);
      w.elements(geometry->spheres.size(),sizeof(warm::Sphere));
      radius = intrinsic_enclosing_radius(geometry->centroid,geometry->spheres) * units[o.node];
      need(field::NumericalProfile::supported_real(radius) && radius >= 0,
           AdmissionPlanStatus::InvalidNumerics);
    }
    UpdateCommand c; c.operation = UpdateOp::DefineParticle;
    c.kind = input->kind; c.address = input->address;
    c.exact_mass = exact_mass(ordered[i],definition);
    need(!composed || input->mass == double(*c.exact_mass));
    const int command = append(c);
    w.charge(sizeof(field::PlacementIntrinsic));
    intrinsics_.push_back({std::uint64_t(command),i,input->mass,radius,input->geometry});
    auto key = copy_occurrence(o.source,domain_,w);
    auto ref = copy_ref(pin,domain_,w);
    w.charge(sizeof(AdmissionOccurrenceCommand));
    occurrences_.push_back({std::move(key),std::move(ref),command,o.node,units[o.node]});
  }
  const auto define_field = [&](GroupKind kind, const warm::ObjectKey &key,
                                int native_kind,int address,int at_level,
                                FieldUse use=FieldUse::Ordinary,
                                std::optional<std::size_t> organizer=std::nullopt) {
    UpdateCommand c; c.operation = UpdateOp::DefineField; c.kind = native_kind; c.address = address;
    const int command = append(c);
    auto object = copy_object(key,domain_,w);
    w.charge(sizeof(AdmissionFieldCommand));
    fields_.push_back({{kind,std::move(object),at_level,use,organizer},command});
  };
  for (auto &[key,binding] : derived) {
    need(binding.index == int(fields_.size()));
    define_field(key.kind,*key.object,1,binding.index,key.level,key.use,key.organizer);
  }
  for (std::size_t i=0;i<b.contact_spans.size();++i) {
    const auto left=location(recipe.contacts[i].a);
    define_field(GroupKind::PhysicalNeighbour,ProjectionAccess::tool(p,left,&w).ref.object,
                 1,int(fields_.size()),level(left));
    fields_.back().contact=int(i);
  }
  for (std::size_t i=0; i<b.fields.size(); ++i) {
    w.charge(1); const auto &f = b.fields[i];
    need(f.kind > 0 && f.kind <= 255 && f.address >= 0 &&
         f.field.kind >= GroupKind::SiblingDefinition && f.field.kind <= GroupKind::Membership);
    cap(Budget::Fields,std::uint64_t(f.address)+1);
    for (std::size_t j=0; j<i; ++j) {
      w.charge(1); need(b.fields[j].address != f.address && !same_field(b.fields[j].field,f.field,w));
    }
    define_field(f.field.kind,f.field.object,f.kind,f.address,-1);
  }
  const auto field_index = [&](GroupKind kind,const warm::ObjectKey &object,int at_level=-1,
                               FieldUse use=FieldUse::Ordinary,
                               std::optional<std::size_t> organizer=std::nullopt) {
    if (independent) {
      const auto at = derived.find({composed_field_kind(kind,use),&object,at_level,use,organizer});
      need(at != derived.end());
      return std::size_t(at->second.index);
    }
    for (std::size_t i=0; i<fields_.size(); ++i) {
      w.charge(1);
      if (fields_[i].field.kind == kind && w.equal(fields_[i].field.object,object)) return i;
    }
    throw Refusal{AdmissionPlanStatus::InvalidInput};
  };
  ReservedVector<int> receiving_levels{ReservationAllocator<int>(domain_.get())};
  if (physical_links) {
    reserve(receiving_levels,edges,w);
    receiving_levels.resize(edges,-1);
  }
  std::uint64_t position = 0;
  const auto insert = [&](std::size_t body,std::size_t field,std::uint64_t count,std::uint64_t ordinal) {
    const auto mass=*commands_[body].exact_mass;
    need(count && count <= mass);
    UpdateCommand c; c.operation = UpdateOp::InsertParticipation;
    c.first = UpdateRef::pending(int(body)); c.second = UpdateRef::pending(fields_[field].command);
    c.position = position++; c.ordinal = ordinal; c.exact_count = count;
    c.share = float(double(count)/double(mass));
    return append(c);
  };
  ReservedVector<std::size_t> body_index{ReservationAllocator<std::size_t>(domain_.get())};
  ReservedVector<std::size_t> member_fields{ReservationAllocator<std::size_t>(domain_.get())};
  ReservedVector<int> frame_commands{ReservationAllocator<int>(domain_.get())};
  if (frame_count) {
    reserve(body_index,p.occurrence_count(),w);
    reserve(member_fields,p.occurrence_count(),w);
    reserve(frame_commands,frame_count,w);
    body_index.resize(p.occurrence_count(),ordered.size());
    member_fields.resize(p.occurrence_count(),field_count);
    for (std::size_t i=0; i<ordered.size(); ++i) {
      const auto index=ordered[i];
      w.charge(1);
      body_index[index]=i;
      if (!member_mass[index]) continue;
      const auto &definition=ProjectionAccess::tool(p,index,&w);
      const auto f=field_index(GroupKind::ParentValue,definition.ref.object,level(index),
          definition_use(index,definition),index);
      member_fields[index]=f;
      need(member_mass[index]<=*commands_[i].exact_mass);
      const auto receiving = b.composed_member_self ? *commands_[i].exact_mass : member_mass[index];
      organizers_.push_back({f,UpdateRef::pending(int(i)),receiving,b.composed_member_self});
    }
    std::sort(organizers_.begin(),organizers_.end(),
        [&](const auto &a,const auto &b) { w.charge(1); return a.member_node<b.member_node; });
  }
  for (std::size_t i=0; i<ordered.size(); ++i) {
    const auto &o = ProjectionAccess::row(p,ordered[i]);
    const auto *resolved=ProjectionAccess::resolve(p,ordered[i],&w); need(resolved);
    const auto &t = *resolved;
    if (composed) {
      const auto index=ordered[i];
      auto row=sources.lower_bound({index,0,0,0});
      for (;row!=sources.end() && std::get<0>(row->first)==index;++row) {
        w.charge(1);
        if (physical_links) receiving_levels.at(position)=std::get<3>(row->first);
        insert(i,std::get<1>(row->first),row->second,std::get<2>(row->first));
      }
      if (frame_count && frame_parent[index]!=no_parent)
        frame_commands.push_back(insert(i,member_fields[frame_parent[index]],*t.mass,o.source.path.back()));
      continue;
    }
    const auto source_mass = represented(ordered[i],t);
    const auto at_level = level(ordered[i]);
    const auto edge = [&](GroupKind kind, const warm::ObjectKey &object,
                          std::uint64_t count,std::uint64_t ordinal,FieldUse use=FieldUse::Ordinary) {
      insert(i,field_index(kind,object,at_level,use),count,ordinal);
    };
    if (source_mass)
      edge(GroupKind::SiblingDefinition,t.ref.object,source_mass,0,definition_use(ordered[i],t));
    const auto parent_mass=visit_parent_shares(ordered[i],t,[&](const auto &object,auto count,auto ordinal,FieldUse use) {
      w.charge(1); edge(GroupKind::ParentValue,object,count,ordinal,use);
    });
    need(t.parents.empty() || parent_mass == source_mass);
    if (separate_memberships && o.byte)
      edge(GroupKind::ParentValue,b.focus.front().object,*t.mass,o.byte->character_ordinal);
    if (b.character_rollup) {
      w.charge(1);
      edge(GroupKind::ParentValue,b.character_rollup->character.object,*t.mass,o.byte->byte_ordinal);
    }
    if (endpoint_rollup) {
      w.charge(1);
      edge(GroupKind::ParentValue,o.byte->character.object,*t.mass,o.byte->character_ordinal);
      edge(GroupKind::SiblingDefinition,endpoint_rollup->ref.object,*t.mass,o.byte->character_ordinal);
    }
    for (const auto &m : members.contributions_) {
      w.charge(1);
      w.charge(1);
      need(m.target_index<members.targets_.size());
      const auto &target=members.targets_[m.target_index];
      if (w.equal(m.occurrence,o.source)) {
        need(m.count == source_mass);
        // Retain the prior object-association validation charge. The pin now
        // owns the sole object, while explicit kind and full revision still validate.
        w.charge(1);
        w.elements(2,target.object.scope.str().size());
        w.elements(target.object.address.size(),2*sizeof(codec::AddressElement));
        need(m.kind == GroupKind::Membership);
        tool(target); edge(m.kind,target.object,m.count,0);
      }
    }
  }
  for (const auto &share : contextual) {
    recipients_.push_back({share.field,UpdateRef::pending(int(body_index[share.body])),share.count});
  }
  std::sort(recipients_.begin(),recipients_.end(),[&](const auto &a,const auto &b) {
    w.charge(1);
    return std::tie(a.node,a.particle.command)<std::tie(b.node,b.particle.command);
  });
  const auto occurrence_index = [&](const warm::OccurrenceId &key) {
    for (std::size_t i=0; i<occurrences_.size(); ++i) {
      // Preserve the prior full-key validation charge for this scan even
      // though the common study is now borrowed from the sealed header.
      w.charge(1); w.charge(source_.study.str().size()); w.copy_key(occurrences_[i].occurrence);
      w.elements(key.path.size(),sizeof(std::uint32_t));
      if (occurrences_[i].occurrence == key) return int(i);
    }
    throw Refusal{AdmissionPlanStatus::InvalidInput};
  };
  const auto contact_begin = commands_.size();
  for (std::size_t i=0; i<recipe.contacts.size(); ++i) {
    w.charge(1); const auto &contact = recipe.contacts[i];
    const int a = occurrence_index(contact.a), c = occurrence_index(contact.b);
    need(a != c);
    if (physical_links) {
      // Warm validation has already ruled out repeated unordered pairs.
      const auto link=derived.size()+i;
      insert(a,link,*commands_[a].exact_mass,0);
      insert(c,link,*commands_[c].exact_mass,1);
      continue;
    }
    for (std::size_t j=0; j<i; ++j) {
      w.charge(1); const auto &old = commands_[contact_begin+j];
      need(!((old.first.command == a && old.second.command == c) ||
             (old.first.command == c && old.second.command == a)));
    }
    UpdateCommand command; command.operation = UpdateOp::InsertContact;
    command.first = UpdateRef::pending(a); command.second = UpdateRef::pending(c);
    command.position = i; append(command);
  }
  need(position == edges);
  need(commands_.size() == commands);
  // Every declared field owns all and only its emitted source rows. The caller
  // chooses the tree, while cohort order comes from this one canonical ledger.
  const auto select_focus = [&] {
    const auto append_focus=[&](int command) {
      for (const auto &current : focus_) {
        w.charge(1);
        if (current.command==command) return;
      }
      cap(Budget::Focus,sum(focus_.size(),1));
      w.charge(sizeof(UpdateRef));
      focus_.push_back(UpdateRef::pending(command));
    };
    if (const auto *targets=assembly.composed_focus()) {
      need(composed && targets->size()==b.focus.size());
      for (std::size_t i=0; i<targets->size(); ++i) {
        const auto &key=b.focus[i];
        need(same_field(targets->at(i),key,w));
        const auto selected=derived.find({key.kind,&key.object,key.level_node,key.use});
        if (selected!=derived.end()) append_focus(fields_[selected->second.index].command);
      }
      return;
    }
    // An explicit ActiveAssembly override takes precedence over recipe focus.
    const auto requested = assembly.focus_override_ ? assembly.focal_fields_.size() : recipe.focal_fields.size();
    need(requested == b.focus.size());
    for (std::size_t i=0; i<b.focus.size(); ++i) {
      w.charge(1); const auto &key = b.focus[i];
      if (assembly.focus_override_) need(same_focus(assembly.focal_fields_[i],key,w));
      else need(int(recipe.focal_fields[i].kind) == int(key.kind) &&
                w.equal(recipe.focal_fields[i].object,key.object));
      need(key.level_node == -1 && key.use==FieldUse::Ordinary &&
           key.kind>=GroupKind::SiblingDefinition && key.kind<=GroupKind::Membership);
      for (std::size_t j=0; j<i; ++j) need(!same_field(key,b.focus[j],w));
      if (composed) {
        const auto start=focus_.size();
        std::optional<FieldUse> matched_use;
        for (const auto &[source,field] : derived) {
          w.charge(1);
          if (source.organizer || !(field.source_kinds & source_bit(key.kind)) ||
              !w.equal(*source.object,key.object)) continue;
          // An untyped focal request cannot determine which of two declared
          // uses to follow. Omit that observation until an exact role is chosen.
          if (matched_use && *matched_use!=source.use) {
            focus_.resize(start);
            break;
          }
          matched_use=source.use;
          append_focus(fields_[field.index].command);
        }
        // A valid observation may refer to a currently dormant field.
      } else {
        const auto f = field_index(key.kind,key.object);
        w.charge(sizeof(UpdateRef)); focus_.push_back(UpdateRef::pending(fields_[f].command));
      }
    }
  };
  if (independent) {
    cap(Budget::CascadeLevels,1);
    cap(Budget::CascadeReferences,edges);
    cap(Budget::CascadeLinks,frame_count);
    const auto receiving_only=sum(organizer_count,recipients_.size());
    cap(Budget::LiveResponses,sum(edges,receiving_only));
    ReservedVector<std::size_t> cursor{ReservationAllocator<std::size_t>(domain_.get())};
    reserve(cursor,field_count,w);
    cursor.resize(field_count);
    const auto first_edge = ordered.size()+field_count;
    const auto index_of = [&](const UpdateCommand &edge) {
      return std::size_t(edge.second.command)-ordered.size();
    };
    for (std::size_t i=first_edge; i<first_edge+edges; ++i) {
      w.charge(1);
      ++cursor[index_of(commands_[i])];
    }
    std::size_t offset = 0;
    for (std::size_t i=0; i<field_count; ++i) {
      field::LiveRefreshNode node;
      node.field_command = fields_[i].command;
      node.comparison = i+1;
      node.level = physical_links ? fields_[i].field.level_node : 0;
      if (fields_[i].contact>=0) node.contact_span=b.contact_spans[fields_[i].contact];
      if (capacity.profile().retained_float()) {
        node.calculation = node.storage = engine::numeric::Real::F32;
        node.retained_fraction_bits = capacity.profile().field_fraction_bits;
      }
      node.cohort_begin = offset;
      node.cohort_count = cursor[i];
      offset += cursor[i];
      cursor[i] = node.cohort_begin;
      w.charge(sizeof(node));
      nodes_.push_back(node);
    }
    contributions_.resize(edges);
    auto frame=frame_commands.begin();
    for (std::size_t i=first_edge; i<first_edge+edges; ++i) {
      w.charge(sizeof(field::LiveRefreshContribution));
      const auto &edge = commands_[i];
      const auto field=index_of(edge);
      const auto row=cursor[field]++;
      contributions_[row] = {edge.first,{},int(i)};
      if (physical_links) contributions_[row].receiving_level=receiving_levels.at(i-first_edge);
      if (frame!=frame_commands.end() && std::size_t(*frame)==i) {
        frames_.push_back({field,row});
        ++frame;
      }
    }
    need(frame==frame_commands.end());
    if (frame_count) {
      auto coverage=receiving_only;
      for (const auto &node : nodes_) {
        int last=-1;
        for (auto i=node.cohort_begin;i<node.cohort_begin+node.cohort_count;++i) {
          w.charge(1);
          const auto body=contributions_[i].occurrence.command;
          coverage=sum(coverage,body!=last);
          last=body;
        }
      }
      cap(Budget::CascadeCoverage,coverage);
    }
    select_focus();
    return;
  }
  need(b.comparisons.size() == fields_.size());
  const auto rollup_children = [&](std::size_t node, GroupKind kind,
                                   const warm::ObjectKey *character) {
    const auto &children = b.comparisons[node].children;
    std::size_t next = 0;
    for (std::size_t i=0; i<ordered.size(); ++i) {
      w.charge(1);
      const auto &pin = ProjectionAccess::row(p,ordered[i]).byte->character.object;
      if (character && !w.equal(*character,pin)) continue;
      const auto &object = kind == GroupKind::ParentValue ? pin : occurrences_[i].definition.object;
      bool seen = false;
      for (std::size_t j=0; j<next; ++j) {
        w.charge(1);
        if (w.equal(b.comparisons[children[j]].field.object,object)) {
          seen = true;
          break;
        }
      }
      if (seen) continue;
      need(next < children.size());
      const auto child = children[next++];
      need(child >= 0 && std::size_t(child) < node);
      const auto &field = b.comparisons[child].field;
      need(field.kind == kind && w.equal(field.object,object));
    }
    need(next && next == children.size());
  };
  if (b.character_rollup) {
    w.charge(1);
    const auto &root = b.comparisons.back();
    need(root.field.kind == GroupKind::ParentValue &&
         w.equal(root.field.object,b.character_rollup->character.object));
    rollup_children(b.comparisons.size()-1,GroupKind::SiblingDefinition,nullptr);
  }
  if (endpoint_rollup) {
    w.charge(1);
    const auto &root = b.comparisons.back();
    need(root.field.kind==GroupKind::SiblingDefinition &&
         w.equal(root.field.object,endpoint_rollup->ref.object));
    rollup_children(b.comparisons.size()-1,GroupKind::ParentValue,nullptr);
    for (const int child : root.children) {
      w.charge(1);
      rollup_children(child,GroupKind::SiblingDefinition,&b.comparisons[child].field.object);
    }
  }
  std::uint64_t links = 0;
  struct Coverage { std::size_t node, body; field::CascadeCoverage value; };
  ReservedVector<Coverage> coverage{ReservationAllocator<Coverage>(domain_.get())};
  // At most one coverage entry per participation; this bounds temporary space.
  reserve(coverage,edges,w);
  ReservedVector<int> parents{ReservationAllocator<int>(domain_.get())},
      ranks{ReservationAllocator<int>(domain_.get())},
      child_uses{ReservationAllocator<int>(domain_.get())};
  reserve(parents,b.comparisons.size(),w); reserve(ranks,b.comparisons.size(),w);
  reserve(child_uses,b.comparisons.size(),w);
  w.elements(b.comparisons.size(),3*sizeof(int));
  parents.assign(b.comparisons.size(),-1); ranks.assign(b.comparisons.size(),0);
  child_uses.assign(b.comparisons.size(),0);
  const auto coverage_at = [&](std::size_t node, std::size_t body) -> const field::CascadeCoverage * {
    for (const auto &v : coverage) { w.charge(1); if (v.node == node && v.body == body) return &v.value; }
    return nullptr;
  };
  for (std::size_t i=0; i<b.comparisons.size(); ++i) {
    w.charge(1);
    for (int child : b.comparisons[i].children) {
      w.charge(1);
      need(child >= 0 && std::size_t(child) < i && parents[child] != int(i));
      parents[child] = int(i);
      ++child_uses[child];
      links = sum(links,1);
    }
  }
  cap(Budget::CascadeLinks,links);
  const auto edge_begin = occurrences_.size()+fields_.size();
  struct ScopedLink { int branch, child, command; bool confirmed{}; };
  ReservedVector<ScopedLink> scoped{ReservationAllocator<ScopedLink>(domain_.get())};
  const bool editable_scopes = capacity.editable_scopes();
  for (std::size_t child=0; child<b.comparisons.size(); ++child) {
    w.charge(1);
    if (child_uses[child] < 2) continue;
    need(editable_scopes ||
         (b.character_rollup && capacity.hierarchy_mode()==field::PreparedHierarchyMode::ScopedNibbleBootstrap) ||
         (endpoint_rollup && capacity.hierarchy_mode()==field::PreparedHierarchyMode::ScopedEndpointBootstrap));
    const auto &publisher = b.comparisons[child];
    const bool split_memberships = separate_memberships && !publisher.children.empty();
    need(publisher.field.kind==GroupKind::ParentValue && publisher.retained_fraction_bits==52 &&
         (publisher.children.empty() || (split_memberships && w.equal(publisher.field.object,b.focus.front().object))));
    if (scoped.capacity() == 0)
      reserve(scoped,std::min(edges,limits[Budget::CascadeLinks]),w);
    const auto field = fields_[field_index(publisher.field.kind,publisher.field.object)].command;
    const auto begin = scoped.size();
    for (std::size_t j=edge_begin; j<edge_begin+edges; ++j) {
      w.charge(1);
      const auto &edge = commands_[j];
      if (edge.second.command != field) continue;
      const auto body = edge.first.command;
      const auto &part = ProjectionAccess::row(p,ordered[body]);
      const auto *definition = ProjectionAccess::resolve(p,ordered[body],&w);
      need(definition && (part.byte || separate_memberships));
      if (split_memberships)
        need(part.byte && w.equal(definition->ref.object,publisher.field.object) && *edge.exact_count==*definition->mass);
      else {
        need(edge.ordinal < definition->parents.size());
        const auto &parent = definition->parents[edge.ordinal];
        need(parent.ordinal == edge.ordinal && parent.contribution == *edge.exact_count &&
             w.equal(parent.target.object,publisher.field.object));
      }
      int branch = -1;
      for (std::size_t i=child+1; i<b.comparisons.size(); ++i) {
        w.charge(1);
        const auto &candidate = b.comparisons[i];
        if (split_memberships ? candidate.field.kind!=GroupKind::Membership
            : candidate.field.kind!=GroupKind::SiblingDefinition ||
                  !w.equal(candidate.field.object,definition->ref.object)) continue;
        for (int link : candidate.children) {
          w.charge(1);
          if (link != int(child)) continue;
          if (split_memberships) {
            const auto member = fields_[field_index(GroupKind::Membership,candidate.field.object)].command;
            bool included = false;
            for (std::size_t row=edge_begin; row<edge_begin+edges; ++row) {
              w.charge(1);
              const auto &participation = commands_[row];
              if (participation.first.command==body && participation.second.command==member) {
                included = true;
                break;
              }
            }
            if (!included) continue;
          }
          need(branch < 0 && candidate.retained_fraction_bits == 52);
          branch = int(i);
        }
      }
      need(branch >= 0);
      cap(Budget::CascadeLinks,sum(scoped.size(),1));
      w.charge(sizeof(ScopedLink));
      scoped.push_back({branch,int(child),int(j)});
    }
    const auto count = scoped.size()-begin;
    need(count >= std::size_t(child_uses[child]));
    links = sum(links,count-child_uses[child]);
    scoped_nibble_rows_ = true;
  }
  need(editable_scopes || scoped_nibble_rows_ == capacity.scoped_rows());
  // A caller may additionally assert every derived selection by full byte key
  // and ordinal. The immutable ledger above determines the selections.
  if (!b.nibble_scopes.empty()) {
    need(b.nibble_scopes.size() == scoped.size());
    for (const auto &assertion : b.nibble_scopes) {
      w.charge(1);
      bool found = false;
      for (auto &link : scoped) {
        w.charge(1);
        const auto &edge = commands_[link.command];
        if (b.comparisons[link.branch].comparison != assertion.branch_comparison ||
            edge.ordinal != assertion.ordinal ||
            !ProjectionAccess::matches(p,ordered[edge.first.command],assertion.byte,w)) continue;
        need(!link.confirmed);
        link.confirmed = found = true;
      }
      need(found);
    }
  }
  w.elements(parents.size(),sizeof(int));
  std::fill(parents.begin(),parents.end(),-1);
  cap(Budget::CascadeLinks,links); cap(Budget::CascadeReferences,edges);
  reserve(children_,links,w);
  for (std::size_t i=0; i<b.comparisons.size(); ++i) {
    w.charge(1); const auto &input = b.comparisons[i];
    need(input.comparison && input.level >= 0);
    need(input.retained_fraction_bits >= 0 && input.retained_fraction_bits <= 52,
         AdmissionPlanStatus::Unsupported);
    const auto f = field_index(input.field.kind,input.field.object);
    for (std::size_t j=0; j<i; ++j) {
      w.charge(1); need(input.comparison != b.comparisons[j].comparison &&
                       !same_field(input.field,b.comparisons[j].field,w));
    }
    field::LiveRefreshNode node;
    node.field_command = fields_[f].command; node.comparison = input.comparison;
    node.level = input.level; node.retained_fraction_bits = input.retained_fraction_bits;
    node.cohort_begin = contributions_.size(); node.child_begin = children_.size();
    for (std::size_t row=0; row<edges; ++row) {
      w.charge(1); const auto &e = commands_[edge_begin+row];
      if (e.second.command != node.field_command) continue;
      w.charge(sizeof(field::LiveRefreshContribution));
      contributions_.push_back({e.first,{},int(edge_begin+row)});
    }
    node.cohort_count = contributions_.size()-node.cohort_begin;
    need(node.cohort_count);
    for (std::size_t body=0; body<occurrences_.size(); ++body) {
      field::CascadeCoverage value{{},0,*commands_[body].exact_mass};
      for (std::size_t row=0; row<edges; ++row) {
        w.charge(1); const auto &e = commands_[edge_begin+row];
        if (e.first.command == int(body) && e.second.command == node.field_command)
          need(field::detail::add_coverage(value,*e.exact_count,value.denominator));
      }
      if (value.count) {
        cap(Budget::CascadeCoverage,sum(coverage.size(),1));
        w.charge(sizeof(Coverage)); coverage.push_back({i,body,value});
      }
    }
    for (int child : input.children) {
      w.charge(1);
      need(child >= 0 && std::size_t(child) < i && parents[child] < 0 &&
           b.comparisons[child].level <= input.level);
      if (child_uses[child]>1) {
        w.charge(1);
        const auto begin = children_.size();
        for (const auto &scope : scoped) {
          w.charge(1);
          if (scope.branch!=int(i) || scope.child!=child) continue;
          int link = child;
          for (std::size_t j=nodes_[child].cohort_begin;
               j<nodes_[child].cohort_begin+nodes_[child].cohort_count; ++j) {
            w.charge(1);
            if (contributions_[j].source_command==scope.command) link = -1-int(j);
          }
          need(link<0 && children_.size()<links);
          w.charge(sizeof(int)); children_.push_back(link);
        }
        need(children_.size()>begin);
      } else {
        parents[child] = int(i);
        need(children_.size()<links);
        w.charge(sizeof(int)); children_.push_back(child);
      }
      ranks[i] = std::max(ranks[i],ranks[child]+1);
    }
    node.child_count = children_.size()-node.child_begin;
    if (node.child_count) for (std::size_t body=0; body<occurrences_.size(); ++body) {
      const auto *parent = coverage_at(i,body);
      std::uint64_t accounted = 0;
      for (std::size_t j=node.child_begin; j<children_.size(); ++j) {
        w.charge(1);
        const int child = children_[j];
        if (child<0) {
          const auto &edge = commands_[contributions_[-1-child].source_command];
          if (edge.first.command==int(body)) {
            const field::CascadeCoverage part{{},*edge.exact_count,*commands_[body].exact_mass};
            need(parent && field::detail::account_child(*parent,part,accounted));
          }
          continue;
        }
        const auto *part = coverage_at(child,body);
        if (part) need(parent && field::detail::account_child(*parent,*part,accounted));
      }
      need(accounted == (parent ? parent->count : 0));
    }
    cap(Budget::CascadeLevels,std::uint64_t(ranks[i])+1);
    w.charge(sizeof(node)); nodes_.push_back(node);
  }
  need(children_.size()==links);
  for (std::size_t i=0; i<parents.size(); ++i) {
    w.charge(1);
    if (separate_memberships) {
      if (parents[i]<0 && child_uses[i]<2) need(b.comparisons[i].field.kind==GroupKind::Membership);
    } else need((parents[i] < 0) == (i+1 == parents.size() || child_uses[i]>1));
  }
  for (std::size_t body=0; body<occurrences_.size(); ++body) {
    bool leaf = false;
    std::size_t roots = 0;
    for (std::size_t i=0; i<nodes_.size(); ++i) {
      w.charge(1); if (!nodes_[i].child_count && coverage_at(i,body)) leaf = true;
      if (separate_memberships && parents[i]<0 && child_uses[i]<2) {
        const auto *cohort = coverage_at(i,body);
        if (cohort) {
          need(cohort->count==cohort->denominator);
          ++roots;
        }
      }
    }
    need(leaf && (!separate_memberships || roots==1));
  }
  select_focus();
}
}
