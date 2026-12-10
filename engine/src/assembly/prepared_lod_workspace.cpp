#include "assembly/prepared_lod_workspace.h"
#include "assembly/exchange_contract.h"
#include "assembly/projection_access.h"
#include "field/prepared_storage.h"
#include "field/cascade_source.h"
#include <algorithm>
#include <climits>
#include <new>
#include <stdexcept>
#include <type_traits>

namespace assembly::detail {
namespace {
void need(bool v) { if(!v) throw warm::Error("unsupported whole-field alternatives"); }
bool same(const FieldKey &a,const FieldKey &b) {return a.kind==b.kind && a.object==b.object;}
template<class Range,class Value> bool contains(const Range &values,const Value &value,PreparationWork &w) {
  return std::find_if(values.begin(),values.end(),[&](const auto &candidate) {
    w.charge(1);return candidate==value;
  })!=values.end();
}
template<class T> void reserve(ReservedVector<T> &v,std::size_t n,PreparationWork &w) {
  w.elements(n,sizeof(T));v.reserve(n);
}
template<class Allocate>
field::BudgetFailure edit_allocation(const ReservationDomain &domain, const char *name,
    std::optional<std::uint64_t> bytes, Allocate allocate) {
  using field::Budget;
  try {
    allocate();
  } catch (const ReservationStop &) {
    const auto &failed = domain.result();
    if (failed.status == ReservationStatus::WorkExhausted)
      return {Budget::OwnerAllocationWork,failed.required_work,domain.budget().allocation_work,name};
    return {Budget::OwnerMetadataBytes,
        failed.status == ReservationStatus::Overflow ? UINT64_MAX : failed.required_bytes,
        domain.budget().bytes,name};
  } catch (const std::bad_alloc &) {
    return {Budget::HostAllocationBytes,bytes.value_or(0),0,name,false,bytes.has_value()};
  }
  return {};
}
AdmissionOccurrenceCommand copy(const AdmissionOccurrenceCommand &s,
    const std::shared_ptr<ReservationDomain> &d,std::size_t paths,PreparationWork &w) {
  w.copy_key(s.occurrence);w.copy_key(s.definition);
  auto scope=warm::Uuid(s.definition.object.scope,d);
  codec::Address address(s.definition.object.address.begin(),s.definition.object.address.end(),
      SharedReservationAllocator<codec::AddressElement>(d));
  auto revision=warm::Uuid(s.definition.revision,d);
  warm::OccurrencePath path(s.occurrence.path.begin(),s.occurrence.path.end(),SharedReservationAllocator<std::uint32_t>(d));
  w.elements(paths,sizeof(std::uint32_t));path.reserve(paths);
  return {{s.occurrence.entry,std::move(path)},{{std::move(scope),std::move(address)},std::move(revision)},s.command,s.node,s.units};
}
}
PreparedLodWorkspace::PreparedLodWorkspace(PreparedStudyOwner &o,const PreparedLodAlternative &alternative,
    ReservedUnique<StructuralAdmissionPlan> plan,bool editable,bool fixed_character,PreparationWork &w)
    :sides_{{Side(o.domain_.get()),Side(o.domain_.get())}},
     catalogue_(ReservationAllocator<AdmissionOccurrenceCommand>(o.domain_.get())),
     next_catalogue_(ReservationAllocator<AdmissionOccurrenceCommand>(o.domain_.get())),
     incoming_source_(!editable ? AdmissionOccurrenceCommand{} :
                      copy(o.plan_->occurrences().front(),o.domain_,2,w)),
     templates_(ReservationAllocator<std::size_t>(o.domain_.get())),live_(ReservationAllocator<std::size_t>(o.domain_.get())),
     next_(ReservationAllocator<std::size_t>(o.domain_.get())),order_(ReservationAllocator<std::size_t>(o.domain_.get())),
     known_(ReservationAllocator<unsigned char>(o.domain_.get())),
     addresses_(ReservationAllocator<int>(o.domain_.get())),field_commands_(ReservationAllocator<int>(o.domain_.get())),
     next_bodies_(ReservationAllocator<engine::RecordHandle>(o.domain_.get())),
     next_fields_(ReservationAllocator<engine::RecordHandle>(o.domain_.get())),outgoing_(ReservationAllocator<engine::RecordHandle>(o.domain_.get())),
     commands_(ReservationAllocator<field::UpdateCommand>(o.domain_.get())),
     intrinsics_(ReservationAllocator<field::PlacementIntrinsic>(o.domain_.get())),
     starts_(ReservationAllocator<field::FrameAnchor>(o.domain_.get())),
     groups_(ReservationAllocator<field::PlacementExchangeGroup>(o.domain_.get())),
     fixed_groups_(ReservationAllocator<field::PlacementExchangeGroup>(o.domain_.get())),
     nodes_(ReservationAllocator<field::LiveRefreshNode>(o.domain_.get())),children_(ReservationAllocator<int>(o.domain_.get())),
     contributions_(ReservationAllocator<field::LiveRefreshContribution>(o.domain_.get())),
     rows_(ReservationAllocator<AdmissionOccurrenceCommand>(o.domain_.get())),
     candidate_rows_(ReservationAllocator<AdmissionOccurrenceCommand>(o.domain_.get())),
     row_ordinals_(ReservationAllocator<std::size_t>(o.domain_.get())),
     next_row_ordinals_(ReservationAllocator<std::size_t>(o.domain_.get())),
     offsets_(ReservationAllocator<std::size_t>(o.domain_.get())),
     incoming_rows_(ReservationAllocator<std::size_t>(o.domain_.get())),
     incoming_positions_(ReservationAllocator<std::size_t>(o.domain_.get())),
     field_ordinals_(ReservationAllocator<std::size_t>(o.domain_.get())),
     next_field_ordinals_(ReservationAllocator<std::size_t>(o.domain_.get())),
     field_indices_(ReservationAllocator<int>(o.domain_.get())),
     node_indices_(ReservationAllocator<int>(o.domain_.get())),
     scope_branches_(ReservationAllocator<int>(o.domain_.get())),
     current_field_addresses_(ReservationAllocator<int>(o.domain_.get())),
     current_field_records_(ReservationAllocator<int>(o.domain_.get())),
     pending_fields_(ReservationAllocator<int>(o.domain_.get())),
     field_cursors_(ReservationAllocator<std::size_t>(o.domain_.get())),
     live_templates_(ReservationAllocator<LiveTemplate>(o.domain_.get())),
     independent_(o.harness().prepared_storage().capacity.independent_fields()),
     catalogue_edits_(independent_ || !alternative.initially_live.empty()),
     size_rows_(o.harness().prepared_storage().capacity.profile().retained_float()),
     bootstrapping_(catalogue_edits_),
     fixed_presence_(!editable),independent_edits_(alternative.independent_edits) {
  const auto &initially_live=alternative.initially_live;
  const auto &initial_clones=alternative.initial_clones;
  const auto &source=*alternative.source;
  need(!catalogue_edits_ || editable || independent_);
  need(initial_clones.empty() || (independent_ && editable));
  need(o.source_->projection_.recipe_.get()==source.projection_.recipe_.get() &&
       o.source_->study()==source.study() && o.source_->owner()==source.owner() &&
       !o.source_->local() && !source.local());
  const auto &a=*o.plan_; const auto &b=*plan;
  need(!a.occurrences().empty() && a.focus().size()==(independent_ ? 0 : 1) &&
       b.focus().size()==a.focus().size());
  if (fixed_presence_ || catalogue_edits_) {
    need(o.source_->shared_recipe().contacts.empty());
    reserve(fixed_groups_,a.occurrences().size(),w);
    std::size_t fine = 0;
    for (std::size_t coarse=0; coarse<a.occurrences().size(); ++coarse) {
      w.charge(1);
      const auto &root = a.occurrences()[coarse];
      need(root.occurrence.path.empty() && root.node==1 &&
           o.source_->projection_.exposure(root.occurrence.entry)==warm::Exposure::Aggregate &&
           source.projection_.exposure(root.occurrence.entry)==warm::Exposure::Parts);
      const auto declaration = LetterExchangeContract::collect(o.source_->projection_,
          {o.source_->study(),root.occurrence},warm::Exposure::Parts,o.domain_,&w,
          o.source_->projection_.recipe_);
      need(declaration.outgoing().size()==1 &&
           w.equal(declaration.outgoing().front().occurrence.source,root.occurrence) &&
           w.equal(declaration.outgoing().front().definition,root.definition) &&
           !declaration.incoming().empty() && declaration.incoming().size()<=b.occurrences().size()-fine);
      const auto begin = fine;
      for (const auto &expected : declaration.incoming()) {
        w.charge(1);
        const auto &part = b.occurrences()[fine++];
        need(part.node==0 && w.equal(expected.occurrence.source,part.occurrence) &&
             w.equal(expected.definition,part.definition));
        if (!catalogue_edits_) for (const auto &outgoing : a.occurrences()) {
          w.charge(1);
          need(a.commands()[outgoing.command].address!=b.commands()[part.command].address);
        }
      }
      fixed_groups_.push_back({coarse,1,begin,fine-begin});
    }
    need(fine==b.occurrences().size());
    for (const auto *side : {&a,&b})
      for (const auto &body : side->intrinsics()) {
        w.charge(1);
        need(body.mass==double(*side->commands()[body.command].exact_mass));
      }
    if (!independent_) for (const auto &old_field : a.fields())
      for (const auto &new_field : b.fields()) {
        w.charge(1);
        need((old_field.field.kind==new_field.field.kind &&
              w.equal(old_field.field.object,new_field.field.object)) ==
             (a.commands()[old_field.command].address==b.commands()[new_field.command].address));
      }
  } else need(a.occurrences().size()==b.occurrences().size());
  const auto &limits=o.catalogue_capacity().limits();
  const auto slots=limits[field::Budget::Particles],fields=limits[field::Budget::Fields];
  need(slots && (fixed_presence_ || catalogue_edits_ || slots<=limits[field::Budget::Potential]/2));
  need(o.source_->projection_.exposure(a.occurrences()[0].occurrence.entry)==warm::Exposure::Aggregate);
  for(std::size_t i=0;!fixed_presence_ && !catalogue_edits_ && i<a.occurrences().size();++i) {
    w.charge(1); const auto &old=a.occurrences()[i]; const auto &fresh=b.occurrences()[i];
    need(old.occurrence.path.empty() && old.node==1 && fresh.node==0 &&
         fresh.occurrence.entry==old.occurrence.entry && fresh.occurrence.path.size()==2 &&
         fresh.occurrence.path[0]==0 && fresh.occurrence.path[1]==0 &&
         o.source_->projection_.exposure(old.occurrence.entry)==warm::Exposure::Aggregate &&
         source.projection_.exposure(old.occurrence.entry)==warm::Exposure::Parts);
    const auto declaration=LetterExchangeContract::collect(o.source_->projection_,{o.source_->study(),old.occurrence},
        warm::Exposure::Parts,o.domain_,&w,o.source_->projection_.recipe_);
    need(declaration.outgoing().size()==1 && declaration.incoming().size()==1 &&
         declaration.incoming()[0].occurrence.source==fresh.occurrence &&
         declaration.incoming()[0].definition==fresh.definition &&
         old.definition==a.occurrences()[0].definition && fresh.definition==b.occurrences()[0].definition);
    path_capacity_=std::max(path_capacity_,fresh.occurrence.path.size());
  }
  const auto focused=[&](const StructuralAdmissionPlan &p)->const AdmissionFieldCommand& {
    const auto command=p.focus()[0].command;
    const auto it=std::find_if(p.fields().begin(),p.fields().end(),[&](const auto &f){w.charge(1);return f.command==command;});
    need(it!=p.fields().end());return *it;
  };
  if (independent_) {
    // The two plans already sort by kind and pinned key. Merge their field
    // identities so a shared field keeps its native address and comparison.
    const auto less = [&](const FieldKey &x,const FieldKey &y) {
      w.charge(1);
      if (x.kind!=y.kind) return x.kind<y.kind;
      w.copy_key(x.object);w.copy_key(y.object);
      return x.object<y.object;
    };
    auto &first=sides_[0].field_addresses;
    auto &second=sides_[1].field_addresses;
    reserve(first,a.fields().size(),w);reserve(second,b.fields().size(),w);
    int address=0;
    for (std::size_t i=0,j=0; i<a.fields().size() || j<b.fields().size(); ++address) {
      const bool take_first=j==b.fields().size() ||
          (i<a.fields().size() && !less(b.fields()[j].field,a.fields()[i].field));
      const bool take_second=i==a.fields().size() ||
          (j<b.fields().size() && !less(a.fields()[i].field,b.fields()[j].field));
      need(std::uint64_t(address)<fields);
      if (take_first) { first.push_back(address);++i; }
      if (take_second) { second.push_back(address);++j; }
    }
  } else if (fixed_character) {
    const auto &focus_a=focused(a), &focus_b=focused(b);
    const auto hierarchy=b.hierarchy();
    need(focus_a.field.kind==GroupKind::ParentValue && same(focus_a.field,focus_b.field) &&
         focus_b.command==hierarchy.nodes[hierarchy.node_count-1].field_command);
  } else {
    const auto &focus_a = focused(a), &focus_b = focused(b);
    const auto kind = o.harness().prepared_storage().capacity.separate_membership_roots()
        ? GroupKind::ParentValue : GroupKind::Membership;
    need(focus_a.field.kind==kind && same(focus_a.field,focus_b.field) &&
         a.commands()[focus_a.command].address==b.commands()[focus_b.command].address);
  }
  sides_[1].plan=std::move(plan);
  for(std::size_t side=0;side<2;++side) {
    const auto &p=side?*sides_[1].plan:a;
    auto &edges=sides_[side].edges;
    auto &offsets=sides_[side].edge_offsets;
    reserve(edges,p.commands().size(),w);
    if (independent_) reserve(offsets,p.occurrences().size()+1,w);
    for(const auto &c:p.commands()) {
      w.charge(1); if(c.operation!=field::UpdateOp::InsertParticipation) continue;
      auto body=p.occurrences().size(),field=p.fields().size();
      if (independent_) {
        body=std::size_t(c.first.command);field=std::size_t(c.second.command)-p.occurrences().size();
        need(body<p.occurrences().size() && field<p.fields().size() &&
             (edges.empty() || edges.back().occurrence<=body));
        while (offsets.size()<=body) { w.charge(1);offsets.push_back(edges.size()); }
      } else {
        for(std::size_t j=0;j<p.occurrences().size();++j) {w.charge(1);if(p.occurrences()[j].command==c.first.command)body=j;}
        for(std::size_t j=0;j<p.fields().size();++j) {w.charge(1);if(p.fields()[j].command==c.second.command)field=j;}
      }
      need(body<p.occurrences().size() && field<p.fields().size() && c.exact_count.has_value());
      edges.push_back({body,field,c});
    }
    if (independent_) {
      w.elements(p.occurrences().size()+1-offsets.size(),sizeof(std::size_t));
      offsets.resize(p.occurrences().size()+1,edges.size());
    }
    const auto spec = p.hierarchy();
    if (spec.scoped_nibble_rows) {
      need(catalogue_edits_);
      auto &publishers = sides_[side].scope_publishers;
      reserve(publishers,spec.contribution_count,w);
      for (std::size_t i=0; i<spec.node_count; ++i) {
        const auto &node = spec.nodes[i];
        w.elements(node.cohort_count,sizeof(std::size_t));
        publishers.insert(publishers.end(),node.cohort_count,i);
      }
    }
  }
  if(!fixed_presence_ || catalogue_edits_) {
    reserve(catalogue_,slots,w);reserve(templates_,slots,w);reserve(known_,slots,w);
    reserve(live_,slots,w);reserve(next_,slots,w);
    if (!catalogue_edits_) {
      reserve(next_catalogue_,slots,w);reserve(addresses_,2*slots,w);reserve(order_,slots,w);
    }
  }
  reserve(next_bodies_,slots,w);
  reserve(o.bodies_,slots,w);reserve(o.fields_,fields,w);reserve(next_fields_,fields,w);reserve(field_commands_,fields,w);
  reserve(outgoing_,slots,w);reserve(intrinsics_,slots,w);reserve(groups_,slots,w);
  const auto &capacity = o.harness().prepared_storage().capacity;
  reserve(commands_, capacity.profile().retained_float() ? capacity.initial_command_capacity()
                                                         : limits[field::Budget::Batch], w);
  reserve(nodes_,limits[field::Budget::CascadeNodes],w);
  reserve(children_,limits[field::Budget::CascadeLinks],w);
  if (!size_rows_) reserve(contributions_,limits[field::Budget::CascadeReferences],w);
  if (catalogue_edits_) {
    const auto &fine = *sides_[1].plan;
    std::size_t address_length = 0;
    for (const auto *side : {&a,&fine})
      for (const auto &row : side->occurrences()) {
        w.charge(1);
        address_length = std::max(address_length,row.definition.object.address.size());
      }
    for (const auto &group : fixed_groups_) {
      w.charge(1);
      address_stride_ = std::max(address_stride_,group.incoming_count+1);
    }
    const auto root_limit=std::min(std::uint64_t(INT_MAX),limits[field::Budget::Potential])/address_stride_;
    const auto root_slots=independent_ ? std::min(root_limit,std::uint64_t(slots)) : slots;
    need(a.occurrences().size()<=root_slots && root_slots<=root_limit && root_slots<=slots);
    need(initial_clones.size()<=root_slots-a.occurrences().size());
    if (independent_) {
      reserve(starts_,address_stride_-1,w);
      reserve(current_field_addresses_,fields,w);reserve(current_field_records_,fields,w);
      reserve(pending_fields_,fields,w);reserve(field_cursors_,fields,w);
    }
    const auto buffer = [&](const AdmissionOccurrenceCommand &row) {
      auto value = copy(row,o.domain_,2,w);
      w.elements(address_length,sizeof(codec::AddressElement));
      value.definition.object.address.reserve(address_length);
      return value;
    };
    incoming_source_ = buffer(a.occurrences().front());
    if (!size_rows_) {
      reserve(rows_,slots,w);
      reserve(candidate_rows_,slots,w);
    }
    reserve(row_ordinals_,slots,w);reserve(next_row_ordinals_,slots,w);reserve(offsets_,slots,w);
    reserve(incoming_rows_,slots,w);reserve(incoming_positions_,slots,w);
    reserve(field_ordinals_,fields,w);reserve(next_field_ordinals_,fields,w);reserve(field_indices_,fields,w);
    reserve(node_indices_,limits[field::Budget::CascadeNodes],w);
    if (a.hierarchy().scoped_nibble_rows || fine.hierarchy().scoped_nibble_rows) {
      reserve(scope_branches_,limits[field::Budget::CascadeNodes],w);
      reserve(live_templates_,slots,w);
    }
    const auto &declared_rows=a.occurrences();
    const auto find_declared=[&](std::uint64_t entry) {
      return std::lower_bound(declared_rows.begin(),declared_rows.end(),entry,[&](const auto &row,auto key) {
        w.charge(1);return row.occurrence.entry<key;
      });
    };
    const auto is_declared=[&](const auto &row,std::uint64_t entry) {
      return row!=declared_rows.end() && row->occurrence.entry==entry;
    };
    for (std::size_t i=0; i<root_slots; ++i) {
      w.charge(1);
      const bool declared=i<declared_rows.size();
      const bool clone=!declared && i-declared_rows.size()<initial_clones.size();
      auto root=declared ? i : 0;
      if (clone) {
        const auto k=i-declared_rows.size();
        const auto &saved=initial_clones[k];
        const auto original=find_declared(saved.template_entry);
        need((!k || initial_clones[k-1].entry<saved.entry) &&
             is_declared(original,saved.template_entry) &&
             !is_declared(find_declared(saved.entry),saved.entry));
        root=std::size_t(original-declared_rows.begin());
      }
      catalogue_.push_back(buffer(declared_rows[root]));
      if (clone) catalogue_.back().occurrence.entry=initial_clones[i-declared_rows.size()].entry;
      templates_.push_back(root);
      known_.push_back(declared || clone);
      if (clone || (declared && contains(initially_live,catalogue_.back().occurrence.entry,w)))
        live_.push_back(i);
    }
    for (std::size_t i=0; !size_rows_ && i<slots; ++i) {
      w.charge(1);
      rows_.push_back(buffer(a.occurrences().front()));
      candidate_rows_.push_back(buffer(a.occurrences().front()));
    }
    need(live_.size()==initially_live.size()+initial_clones.size());
    return;
  }
  for(std::size_t i=0;!fixed_presence_ && i<slots;++i) {
    w.charge(1);const auto index=i<a.occurrences().size()?i:0;
    catalogue_.push_back(copy(a.occurrences()[index],o.domain_,path_capacity_,w));
    next_catalogue_.push_back(copy(a.occurrences()[index],o.domain_,path_capacity_,w));
    templates_.push_back(index);known_.push_back(i<a.occurrences().size());
    if(i<a.occurrences().size())live_.push_back(i);
    for(std::size_t side=0;side<2;++side) {
      const auto &p=side?*sides_[1].plan:a; int address=-1;
      if(i<a.occurrences().size()) address=p.commands()[p.occurrences()[i].command].address;
      else for(std::size_t candidate=0;candidate<limits[field::Budget::Potential];++candidate) {
        w.charge(1);bool used=contains(addresses_,int(candidate),w);
        for(const auto *q:std::array<const StructuralAdmissionPlan*,2>{{&a,sides_[1].plan.get()}}) for(const auto &row:q->occurrences()) {
          w.charge(1);used|=q->commands()[row.command].address==int(candidate);
        }
        if(!used) {address=int(candidate);break;}
      }
      need(address>=0 && !contains(addresses_,address,w));addresses_.push_back(address);
    }
  }
}
field::UpdateResult PreparedLodWorkspace::presence(const PreparedStudyOwner &o,const PreparedOccurrenceEdit &r,PreparationWork &w) {
  field::UpdateResult out;out.generation=o.generation_;
  if(r.expected_generation!=o.generation_) {out.status=field::UpdateStatus::Stale;return out;}
  const auto other_edit=r.present ? IndependentLodEdits::RemoveOnly : IndependentLodEdits::InsertOnly;
  if (fixed_presence_ || (independent_ && independent_edits_==other_edit)) {
    out.status=field::UpdateStatus::Unsupported;return out;
  }
  if(!w.equal(r.occurrence.study,o.source_->study()) || !r.occurrence.source.path.empty())return out;
  const auto &declared=sides_[0].plan->occurrences(); auto immutable=declared.size();
  for(std::size_t i=0;i<declared.size();++i){w.charge(1);if(declared[i].occurrence.entry==r.occurrence.source.entry)immutable=i;}
  selected_=catalogue_.size();
  for(std::size_t i=0;i<catalogue_.size();++i){w.charge(1);if(known_[i] && catalogue_[i].occurrence.entry==r.occurrence.source.entry)selected_=i;}
  source_template_=declared.size();
  if(r.definition_pin) {
    if(!r.present || r.clone_from)return out;
    const auto preferred=selected_!=catalogue_.size()?templates_[selected_]:immutable;
    source_template_=o.pinned_template(declared,preferred,*r.definition_pin,w);
    if(source_template_==declared.size())return out;
  } else if(r.clone_from) {
    if(!r.present || !w.equal(r.clone_from->study,o.source_->study()) || !r.clone_from->source.path.empty()) return out;
    for(std::size_t i=0;i<declared.size();++i){w.charge(1);if(declared[i].occurrence.entry==r.clone_from->source.entry)source_template_=i;}
    if(source_template_==declared.size() || (immutable!=declared.size() && source_template_!=immutable) ||
       (selected_!=catalogue_.size() && templates_[selected_]!=source_template_))return out;
  } else if(selected_!=catalogue_.size())source_template_=templates_[selected_];
  else source_template_=immutable;
  new_identity_=selected_==catalogue_.size();
  if(new_identity_) {
    if(!r.present || source_template_==declared.size())return out;
    if (independent_) {
      w.elements(catalogue_.size(),sizeof(std::size_t));
      offsets_.assign(catalogue_.size(),SIZE_MAX);
      for (const auto slot : live_) {
        w.charge(1);
        offsets_[slot]=0;
      }
      for (auto i=declared.size();i<catalogue_.size();++i) {
        w.charge(1);
        if (offsets_[i]==SIZE_MAX) { selected_=i;break; }
      }
    } else for (std::size_t i=0;i<catalogue_.size();++i) {
      w.charge(1);
      if (!contains(live_,i,w)) { selected_=i;break; }
    }
    if (selected_==catalogue_.size()) {
      out.status=field::UpdateStatus::CapacityExhausted;
      const auto &limits=o.harness().prepared_storage().capacity.limits();
      const auto roots=catalogue_.size()+1;
      const auto addresses=roots*address_stride_;
      out.failure=independent_ && addresses>limits[field::Budget::Potential]
          ? field::BudgetFailure{field::Budget::Potential,addresses,limits[field::Budget::Potential]}
          : field::BudgetFailure{field::Budget::Particles,roots,catalogue_.size()};
      return out;
    }
  }
  const bool active=contains(live_,selected_,w);
  if(active==r.present){
    if(!independent_ || r.present) out.status=field::UpdateStatus::NoChange;
    return out;
  }
  if(!r.present && live_.size()==1){out.status=field::UpdateStatus::Unsupported;return out;}
  changing_=false;adding_=r.present;target_=side_;
  if(new_identity_) {
    const auto &row=sides_[catalogue_edits_ ? 0 : side_].plan->occurrences()[source_template_];
    w.copy_key(row.definition);w.copy_key(row.occurrence);
    incoming_source_=row;incoming_source_.occurrence.entry=r.occurrence.source.entry;
  }
  out=catalogue_edits_ ? build_catalogue(o,w) : build(o,w);
  if (independent_ && r.present && out.status==field::UpdateStatus::Ok) {
    w.elements(intrinsics_.size(),sizeof(field::FrameAnchor));
    starts_.assign(intrinsics_.size(),*r.insertion_point);
  }
  return out;
}
field::UpdateResult PreparedLodWorkspace::exposure(const PreparedStudyOwner &o,const PreparedLodEdit &r,PreparationWork &w) {
  field::UpdateResult out;out.generation=o.generation_;
  if(r.expected_generation!=o.generation_){out.status=field::UpdateStatus::Stale;return out;}
  if(r.exposure!=warm::Exposure::Aggregate && r.exposure!=warm::Exposure::Parts)return out;
  target_=r.exposure==warm::Exposure::Parts;
  if(target_==side_){out.status=field::UpdateStatus::NoChange;return out;}
  changing_=true;adding_=false;new_identity_=false;
  if (catalogue_edits_) return build_catalogue(o,w);
  for(std::size_t i=0;i<catalogue_.size();++i) {
    w.charge(1);if(!known_[i])continue;
    const auto &row=sides_[target_].plan->occurrences()[templates_[i]];w.copy_key(row.definition);w.copy_key(row.occurrence);
    next_catalogue_[i]=row;next_catalogue_[i].occurrence.entry=catalogue_[i].occurrence.entry;
  }
  return build(o,w);
}
field::UpdateResult PreparedLodWorkspace::build(const PreparedStudyOwner &o,PreparationWork &w) {
  using field::UpdateOp;using field::UpdateRef;
  const auto &s=o.harness().prepared_storage();field::UpdateResult out;out.generation=s.generation;
  const auto &p=*sides_[target_].plan;
  commands_.clear();intrinsics_.clear();groups_.clear();outgoing_.clear();next_.clear();next_bodies_.clear();
  next_fields_.clear();field_commands_.clear();nodes_.clear();children_.clear();contributions_.clear();
  const auto append=[&](field::UpdateCommand c){w.charge(sizeof(c));if(commands_.size()==commands_.capacity()) {out.status=field::UpdateStatus::CapacityExhausted;out.failure={field::Budget::Batch,commands_.size()+1,commands_.capacity()};return false;}commands_.push_back(c);return true;};
  for(std::size_t i=0;i<live_.size();++i) {
    w.charge(1);const auto slot=live_[i];
    if(changing_ || (!adding_ && slot==selected_))outgoing_.push_back(o.bodies_[i]);
    if(!changing_ && !(!adding_ && slot==selected_)){next_.push_back(slot);next_bodies_.push_back(o.bodies_[i]);}
  }
  const auto incoming=[&](std::size_t slot,std::size_t which) {
    w.charge(1);const auto command=p.occurrences()[which].command;
    auto c=p.commands()[command];
    if(!fixed_presence_)c.address=addresses_[2*slot+target_];
    const auto index=commands_.size();
    if(!append(c))return false;
    const auto it=std::find_if(p.intrinsics().begin(),p.intrinsics().end(),[&](const auto &v){w.charge(1);return v.command==std::uint64_t(command);});need(it!=p.intrinsics().end());
    auto intrinsic=*it;intrinsic.command=index;intrinsic.order=intrinsics_.size();intrinsics_.push_back(intrinsic);
    if(!fixed_presence_)next_.push_back(slot);
    next_bodies_.push_back({});return true;
  };
  if(fixed_presence_) {
    for(const auto &body:o.bodies_){w.charge(1);outgoing_.push_back(body);}
    for(std::size_t i=0;i<p.occurrences().size();++i) if(!incoming(i,i))return out;
    for (const auto &group : fixed_groups_) {
      w.charge(1);
      if (target_==1) groups_.push_back(group);
      else groups_.push_back({group.incoming_begin,group.incoming_count,
                              group.outgoing_begin,group.outgoing_count});
    }
  } else if(changing_) {
    order_.clear();outgoing_.clear();
    for(const auto slot:live_){w.charge(1);order_.push_back(slot);}
    std::sort(order_.begin(),order_.end(),[&](auto a,auto b){w.charge(1);return catalogue_[a].occurrence.entry<catalogue_[b].occurrence.entry;});
    for(std::size_t i=0;i<order_.size();++i) {
      w.charge(1);const auto slot=order_[i];
      for(std::size_t old=0;old<live_.size();++old){w.charge(1);if(live_[old]==slot)outgoing_.push_back(o.bodies_[old]);}
      if(!incoming(slot,templates_[slot]))return out;
      groups_.push_back({i,1,i,1});
    }
  } else if(adding_ && !incoming(selected_,source_template_))return out;
  const auto &current_fields=field_sources();
  for(const auto &f:p.fields()) {
    w.copy_key(f.field.object);std::size_t at=current_fields.size();
    for(std::size_t i=0;i<current_fields.size();++i){w.charge(1);if(same(current_fields[i].field,f.field))at=i;}
    if(at!=current_fields.size()){next_fields_.push_back(o.fields_[at]);field_commands_.push_back(-1);}
    else {
      field_commands_.push_back(int(commands_.size()));next_fields_.push_back({});
      if(!append(p.commands()[f.command]))return out;
    }
  }
  const auto retired=[&](const engine::RecordHandle &h){for(const auto &v:outgoing_){w.charge(1);if(field::detail::same_handle(v,h))return true;}return false;};
  std::size_t removed=0;
  for(std::size_t row=0;row<s.live.edges;++row) {
    w.charge(1);if(!retired(s.edges[row].first))continue;
    field::UpdateCommand c;c.operation=UpdateOp::RemoveParticipation;c.row=row;c.generation=s.generation;if(!append(c))return out;++removed;
  }
  for(std::size_t row=0;row<s.live.contacts;++row) {
    w.charge(1);if(!retired(s.contacts[row].first)&&!retired(s.contacts[row].second))continue;
    field::UpdateCommand c;c.operation=UpdateOp::RemoveContact;c.row=row;c.generation=s.generation;if(!append(c))return out;
  }
  for(const auto &h:outgoing_) {field::UpdateCommand c;c.operation=UpdateOp::RetireParticle;c.first=UpdateRef::existing(h);if(!append(c))return out;}
  for(std::size_t i=0;i<current_fields.size();++i) {
    w.charge(1);const auto &f=current_fields[i];bool kept=false;for(const auto &n:p.fields()){w.charge(1);kept|=same(f.field,n.field);}
    if(!kept){field::UpdateCommand c;c.operation=UpdateOp::RetireField;c.first=UpdateRef::existing(o.fields_[i]);if(!append(c))return out;}
  }
  std::size_t position=s.live.edges-removed;
  for(std::size_t i=0;i<intrinsics_.size();++i) {
    const auto which=fixed_presence_ ? i : changing_ ? templates_[order_[i]] : source_template_;
    for(const auto &edge:sides_[target_].edges) {
      w.charge(1);if(edge.occurrence!=which)continue;
      auto c=edge.command;c.first=UpdateRef::pending(int(intrinsics_[i].command));
      c.second=field_commands_[edge.field]<0?UpdateRef::existing(next_fields_[edge.field]):UpdateRef::pending(field_commands_[edge.field]);
      c.position=position++;if(!append(c))return out;
    }
  }
  const auto spec=p.hierarchy();
  for(std::size_t i=0;i<spec.child_count;++i){w.charge(1);children_.push_back(spec.children[i]);}
  for(std::size_t i=0;i<spec.node_count;++i) {
    w.charge(1);auto node=spec.nodes[i];auto field=p.fields().size();
    for(std::size_t j=0;j<p.fields().size();++j){w.charge(1);if(p.fields()[j].command==node.field_command)field=j;}
    need(field<p.fields().size());node.field=next_fields_[field];node.field_command=field_commands_[field];node.cohort_begin=contributions_.size();
    const auto contribution=[&](field::LiveRefreshContribution c) {
      w.charge(sizeof(c));if(contributions_.size()==contributions_.capacity()){out.status=field::UpdateStatus::CapacityExhausted;out.failure={field::Budget::CascadeReferences,contributions_.size()+1,contributions_.capacity()};return false;}
      contributions_.push_back(c);return true;
    };
    if(node.field_command<0)for(std::size_t row=0;row<s.live.edges;++row) {
      w.charge(1);const auto &e=s.edges[row];if(!retired(e.first)&&field::detail::same_handle(e.second,node.field))
        if(!contribution({UpdateRef::existing(e.first),{s.generation,row,e.ordinal},-1}))return out;
    }
    for(std::size_t c=0;c<commands_.size();++c) {
      w.charge(1);const auto &e=commands_[c];if(e.operation!=UpdateOp::InsertParticipation)continue;
      if(node.field_command<0?(e.second.command<0 && field::detail::same_handle(e.second.handle,node.field)):e.second.command==node.field_command)
        if(!contribution({e.first,{},int(c)}))return out;
    }
    node.cohort_count=contributions_.size()-node.cohort_begin;
    if(!node.cohort_count){out.status=field::UpdateStatus::Unsupported;return out;}
    nodes_.push_back(node);
  }
  out.status=field::UpdateStatus::Ok;return out;
}
field::UpdateResult PreparedLodWorkspace::build_catalogue(const PreparedStudyOwner &o,PreparationWork &w) {
  using field::UpdateCommand;
  using field::UpdateOp;
  using field::UpdateRef;
  field::UpdateResult out;
  const auto &s = o.harness().prepared_storage();
  out.generation = s.generation;
  const auto &side = sides_[target_];
  const auto &plan = *side.plan;
  const auto spec = plan.hierarchy();
  const auto &current_fields = field_sources();
  const bool size_commands = s.capacity.profile().retained_float();
  const auto command_budget = bootstrapping_ && size_commands
      ? field::Budget::BootstrapCommands : field::Budget::Batch;
  const auto command_limit = size_commands ? o.catalogue_capacity().limits()[command_budget] : commands_.capacity();
  const auto range = [&](std::size_t root, std::size_t side) {
    const auto &group = fixed_groups_[root];
    return side ? std::pair{group.incoming_begin,group.incoming_count}
                : std::pair{group.outgoing_begin,group.outgoing_count};
  };
  const auto visit_edges = [&](std::size_t body,const auto &visit) {
    const auto begin=independent_ ? side.edge_offsets[body] : 0;
    const auto end=independent_ ? side.edge_offsets[body+1] : side.edges.size();
    for (std::size_t k=begin;k<end;++k) {
      w.charge(1);
      const auto &edge=side.edges[k];
      if (edge.occurrence==body && !visit(edge)) return false;
    }
    return true;
  };
  const auto insert = [&](const UpdateCommand &command) {
    w.charge(sizeof(command));
    if (commands_.size() >= command_limit) {
      out.status = field::UpdateStatus::CapacityExhausted;
      out.failure = {command_budget, commands_.size() + 1, command_limit};
      return false;
    }
    need(commands_.size() < commands_.capacity());
    commands_.push_back(command);
    return true;
  };

  commands_.clear();intrinsics_.clear();groups_.clear();outgoing_.clear();
  next_.clear();next_bodies_.clear();next_row_ordinals_.clear();
  next_fields_.clear();next_field_ordinals_.clear();field_commands_.clear();
  incoming_rows_.clear();incoming_positions_.clear();
  nodes_.clear();children_.clear();contributions_.clear();
  live_templates_.clear();
  pending_fields_.clear();
  incoming_fields_ = 0;
  scoped_rows_ = false;
  w.elements(catalogue_.size(),sizeof(std::size_t));
  offsets_.assign(catalogue_.size(),SIZE_MAX);
  std::size_t offset = 0;
  for (const auto slot : live_) {
    w.charge(1);
    if (!bootstrapping_) {
      offsets_[slot] = offset;
      const auto width = range(templates_[slot],side_).second;
      if (changing_ || (!adding_ && slot==selected_)) {
        for (std::size_t j=0; j<width; ++j) {
          w.charge(1);outgoing_.push_back(o.bodies_[offset+j]);
        }
      }
      offset += width;
    }
    if (bootstrapping_ || changing_ || adding_ || slot!=selected_) next_.push_back(slot);
  }
  if (adding_) next_.push_back(selected_);
  const auto entry = [&](std::size_t slot) {
    return new_identity_ && slot==selected_ ? incoming_source_.occurrence.entry
                                            : catalogue_[slot].occurrence.entry;
  };
  std::sort(next_.begin(),next_.end(),[&](auto a,auto b) {
    w.charge(1);return entry(a)<entry(b);
  });

  w.elements(plan.fields().size(),sizeof(int));
  // With every declaration present, all fields in the side's plan are live.
  const bool complete = independent_ &&
      std::count_if(next_.begin(),next_.end(),[&](auto slot) {
        w.charge(1);
        return slot<fixed_groups_.size();
      })==std::ptrdiff_t(fixed_groups_.size());
  field_indices_.assign(plan.fields().size(),complete ? -2 : -1);

  if (independent_) {
    const auto fields=o.catalogue_capacity().limits()[field::Budget::Fields];
    w.elements(fields,2*sizeof(int));
    current_field_addresses_.assign(fields,-1);
    current_field_records_.assign(fields,-1);
    for (std::size_t i=0;i<field_ordinals_.size();++i) {
      w.charge(1);
      const auto address=sides_[side_].field_addresses[field_ordinals_[i]];
      current_field_addresses_[address]=int(i);
    }
  }

  const auto root_for = [&](std::size_t slot) {
    return new_identity_ && slot==selected_ ? source_template_ : templates_[slot];
  };
  const auto is_fresh = [&](std::size_t slot) {
    return bootstrapping_ || changing_ || (adding_ && slot==selected_);
  };
  const auto mark_fields = [&](std::size_t body) {
    visit_edges(body,[&](const auto &edge) {
      field_indices_[edge.field]=-2;
      return true;
    });
  };
  std::size_t required_commands = 0;
  if (size_commands) {
    // Every retained body and incidence has a template span. Count fresh
    // spans, retired rows and the field difference before reserving a batch.
    required_commands = outgoing_.size();
    std::size_t proposed_bodies = 0;
    for (const auto slot : next_) {
      w.charge(1);
      const auto [begin, width] = range(root_for(slot), target_);
      proposed_bodies += width;
      if (is_fresh(slot))
        required_commands += width + side.edge_offsets[begin + width] - side.edge_offsets[begin];
      if (!complete)
        for (auto body = begin; body < begin + width; ++body)
          mark_fields(body);
    }
    if (changing_) required_commands += s.live.edges;
    else if (!outgoing_.empty()) {
      for (std::size_t row = 0; row < s.live.edges; ++row) {
        w.charge(1);
        required_commands += retires(s.edges[row].first, w);
      }
    }
    auto field_changes = field_ordinals_.size();
    for (std::size_t i = 0; i < field_indices_.size(); ++i) {
      w.charge(1);
      if (field_indices_[i] != -2) continue;
      if (current_field_addresses_[side.field_addresses[i]] >= 0) --field_changes;
      else ++field_changes;
    }
    required_commands += field_changes;
    if (required_commands > command_limit) {
      out.status = field::UpdateStatus::CapacityExhausted;
      out.failure = {command_budget, required_commands, command_limit};
      return out;
    }
    if (required_commands > commands_.capacity()) {
      out.failure = edit_allocation(*o.domain_,"retained-edit-commands",
          required_commands * sizeof(UpdateCommand),[&] { reserve(commands_,required_commands,w); });
      if (out.failure.exhausted()) {
        out.status = field::UpdateStatus::CapacityExhausted;
        return out;
      }
    }
    if (proposed_bodies>next_bodies_.capacity()) {
      out.status = field::UpdateStatus::CapacityExhausted;
      out.failure = {field::Budget::Particles,proposed_bodies,next_bodies_.capacity()};
      return out;
    }
    out.failure = edit_allocation(*o.domain_,"retained-candidate-occurrences",
        proposed_bodies * sizeof(AdmissionOccurrenceCommand),[&] { reserve(candidate_rows_,proposed_bodies,w); });
    if (out.failure.exhausted()) {
      out.status = field::UpdateStatus::CapacityExhausted;
      return out;
    }
  }

  std::size_t retired_begin = 0;
  for (const auto slot : next_) {
    w.charge(1);
    const auto root = root_for(slot);
    const auto [begin,width] = range(root,target_);
    if (width>next_bodies_.capacity()-next_bodies_.size()) {
      out.status = field::UpdateStatus::CapacityExhausted;
      out.failure = {field::Budget::Particles,next_bodies_.size()+width,next_bodies_.capacity()};
      return out;
    }
    const bool fresh = is_fresh(slot);
    if (changing_) {
      const auto retired_count = range(root,side_).second;
      groups_.push_back({retired_begin,retired_count,intrinsics_.size(),width});
      retired_begin += retired_count;
    }
    for (std::size_t j=0; j<width; ++j) {
      w.charge(1);
      const auto index = begin+j;
      const auto &source = plan.occurrences()[index];
      const auto at = next_bodies_.size();
      if (size_rows_) {
        out.failure = edit_allocation(*o.domain_,"retained-occurrence-pins",std::nullopt,
            [&] { candidate_rows_.push_back(copy(source,o.domain_,source.occurrence.path.size(),w)); });
        if (out.failure.exhausted()) {
          out.status = field::UpdateStatus::CapacityExhausted;
          return out;
        }
      } else {
        w.copy_key(source.definition);w.copy_key(source.occurrence);
        candidate_rows_[at] = source;
      }
      candidate_rows_[at].occurrence.entry = entry(slot);
      next_row_ordinals_.push_back(at);
      if (fresh) {
        auto command = plan.commands()[source.command];
        command.address = int(slot*address_stride_+(target_ ? 1+j : 0));
        const auto native = commands_.size();
        if (!insert(command)) return out;
        w.charge(1);
        auto intrinsic = plan.intrinsics().at(index);
        need(intrinsic.command==std::uint64_t(source.command));
        intrinsic.command = native;
        intrinsic.order = intrinsics_.size();
        intrinsics_.push_back(intrinsic);
        incoming_rows_.push_back(index);
        incoming_positions_.push_back(at);
        next_bodies_.push_back({});
      } else next_bodies_.push_back(o.bodies_[offsets_[slot]+j]);
      if (spec.scoped_nibble_rows) {
        w.charge(sizeof(LiveTemplate));
        live_templates_.push_back({index,fresh ? UpdateRef::pending(int(intrinsics_.back().command))
                                                : UpdateRef::existing(next_bodies_.back())});
      }
      if (!complete && !size_commands) mark_fields(index);
    }
  }

  for (std::size_t i=0; i<plan.fields().size(); ++i) {
    w.charge(1);
    if (field_indices_[i]!=-2) continue;
    const auto &field = plan.fields()[i];
    field_indices_[i] = int(next_fields_.size());
    next_field_ordinals_.push_back(i);
    int retained=-1;
    if (independent_) {
      const auto address=side.field_addresses[i];
      retained=current_field_addresses_[address];
      current_field_addresses_[address]=-1;
      if (retained>=0) current_field_records_[o.fields_[retained].record]=int(i);
    } else {
      const auto match=std::find_if(field_ordinals_.begin(),field_ordinals_.end(),[&](auto old) {
        w.charge(1);return same(current_fields[old].field,field.field);
      });
      if (match!=field_ordinals_.end()) retained=int(match-field_ordinals_.begin());
    }
    if (retained>=0) {
      next_fields_.push_back(o.fields_[retained]);
      field_commands_.push_back(-1);
    } else {
      next_fields_.push_back({});
      field_commands_.push_back(int(commands_.size()));
      auto command=plan.commands()[field.command];
      ++incoming_fields_;
      if (independent_) {
        command.address=side.field_addresses[i];
        pending_fields_.push_back(int(i));
      }
      if (!insert(command)) return out;
    }
  }
  std::size_t removed = 0;
  for (std::size_t row=0; row<s.live.edges; ++row) {
    w.charge(1);
    if (!retires(s.edges[row].first,w)) continue;
    UpdateCommand command;
    command.operation = UpdateOp::RemoveParticipation;
    command.row = row;command.generation = s.generation;
    if (!insert(command)) return out;
    ++removed;
  }
  for (std::size_t row=0; row<s.live.contacts; ++row) {
    w.charge(1);
    const auto &contact = s.contacts[row];
    if (!retires(contact.first,w) && !retires(contact.second,w)) continue;
    UpdateCommand command;
    command.operation = UpdateOp::RemoveContact;
    command.row = row;command.generation = s.generation;
    if (!insert(command)) return out;
  }
  for (const auto &claim : outgoing_) {
    UpdateCommand command;
    command.operation = UpdateOp::RetireParticle;
    command.first = UpdateRef::existing(claim);
    if (!insert(command)) return out;
  }
  for (std::size_t old=0; old<field_ordinals_.size(); ++old) {
    w.charge(1);
    const auto retained = independent_
      ? current_field_addresses_[sides_[side_].field_addresses[field_ordinals_[old]]]<0
      : std::any_of(next_field_ordinals_.begin(),next_field_ordinals_.end(),[&](auto i) {
      w.charge(1);
      return same(current_fields[field_ordinals_[old]].field,plan.fields()[i].field);
    });
    if (retained) continue;
    UpdateCommand command;
    command.operation = UpdateOp::RetireField;
    command.first = UpdateRef::existing(o.fields_[old]);
    if (!insert(command)) return out;
  }
  std::size_t position = s.live.edges-removed;
  const auto edge_begin=commands_.size();
  for (std::size_t i=0; i<intrinsics_.size(); ++i) {
    if (!visit_edges(incoming_rows_[i],[&](const auto &edge) {
      auto command = edge.command;
      const auto field = field_indices_[edge.field];
      need(field>=0);
      command.first = UpdateRef::pending(int(intrinsics_[i].command));
      command.second = field_commands_[field]<0 ? UpdateRef::existing(next_fields_[field])
                                               : UpdateRef::pending(field_commands_[field]);
      command.position = position++;
      return insert(command);
    })) return out;
  }
  if (size_commands) need(commands_.size() == required_commands);
  if (independent_) return build_independent_refresh(o,edge_begin,w);

  const auto field_for = [&](int command) {
    for (std::size_t i=0; i<plan.fields().size(); ++i) {
      w.charge(1);
      if (plan.fields()[i].command==command) return field_indices_[i];
    }
    return -1;
  };
  const int focus = field_for(plan.focus().front().command);
  if (focus<0 || (!bootstrapping_ && field_commands_[focus]>=0)) {
    out.status = field::UpdateStatus::Unsupported;
    return out;
  }
  if (bootstrapping_) bootstrap_focus_ = UpdateRef::pending(field_commands_[focus]);
  w.elements(spec.node_count,sizeof(int));
  node_indices_.assign(spec.node_count,-1);
  const auto scope_is_live = [&](int child) {
    const auto &input = plan.commands()[spec.contributions[-1-child].source_command];
    return std::any_of(live_templates_.begin(),live_templates_.end(),[&](const auto &live) {
      w.charge(1);return int(live.occurrence)==input.first.command;
    });
  };
  if (spec.scoped_nibble_rows) {
    // Plan rows are sealed for the declared catalogue. A publisher still uses
    // its ordinary packet when just one of its branches is currently present.
    w.elements(spec.node_count,sizeof(int));
    scope_branches_.assign(spec.node_count,-1);
    for (std::size_t i=0; i<spec.node_count; ++i) {
      const auto &node = spec.nodes[i];
      if (field_for(node.field_command)<0) continue;
      for (std::size_t j=node.child_begin; j<node.child_begin+node.child_count; ++j) {
        w.charge(1);
        const int child = spec.children[j];
        if (child>=0 || !scope_is_live(child)) continue;
        auto &branch = scope_branches_[side.scope_publishers[-1-child]];
        if (branch==-1) branch = int(i);
        else if (branch!=int(i)) branch = -2;
      }
    }
  }
  const auto append_child = [&](int child) {
    w.charge(sizeof(child));
    if (children_.size()==children_.capacity()) {
      out.status = field::UpdateStatus::CapacityExhausted;
      out.failure = {field::Budget::CascadeLinks,children_.size()+1,children_.capacity()};
      return false;
    }
    children_.push_back(child);
    return true;
  };
  for (std::size_t i=0; i<spec.node_count; ++i) {
    w.charge(1);
    auto node = spec.nodes[i];
    const int field = field_for(node.field_command);
    if (field<0) continue;
    node_indices_[i] = int(nodes_.size());
    node.field = next_fields_[field];
    node.field_command = field_commands_[field];
    const auto first = node.child_begin;
    node.child_begin = children_.size();
    for (std::size_t j=0; j<node.child_count; ++j) {
      w.charge(1);
      const int child = spec.children[first+j];
      if (child>=0) {
        need(std::size_t(child)<i);
        if (node_indices_[child]>=0 && !append_child(node_indices_[child])) return out;
        continue;
      }
      if (!scope_is_live(child)) continue;
      const auto source = std::size_t(-1-child);
      const auto publisher = side.scope_publishers[source];
      need(publisher<i && node_indices_[publisher]>=0);
      const int native_child = node_indices_[publisher];
      if (scope_branches_[publisher]==int(i)) {
        const auto already_linked = std::any_of(children_.begin()+node.child_begin,children_.end(),[&](int link) {
          w.charge(1);return link==native_child;
        });
        if (!already_linked && !append_child(native_child)) return out;
        continue;
      }
      need(scope_branches_[publisher]==-2);
      const auto &input = plan.commands()[spec.contributions[source].source_command];
      const auto &cohort = nodes_[native_child];
      for (const auto &live : live_templates_) {
        w.charge(1);
        if (int(live.occurrence)!=input.first.command) continue;
        const auto begin = contributions_.begin()+cohort.cohort_begin;
        const auto end = begin+cohort.cohort_count;
        const auto row = std::find_if(begin,end,[&](const auto &candidate) {
          w.charge(1);
          const auto ordinal = candidate.source_command<0 ? candidate.source.ordinal
                                                          : commands_[candidate.source_command].ordinal;
          return ordinal==input.ordinal && live.body.command==candidate.occurrence.command &&
                 field::detail::same_handle(live.body.handle,candidate.occurrence.handle);
        });
        need(row!=end);
        if (!append_child(-1-int(row-contributions_.begin()))) return out;
        scoped_rows_ = true;
      }
    }
    node.child_count = children_.size()-node.child_begin;
    node.cohort_begin = contributions_.size();
    const auto append = [&](field::LiveRefreshContribution row) {
      w.charge(sizeof(row));
      if (contributions_.size()==contributions_.capacity()) {
        out.status = field::UpdateStatus::CapacityExhausted;
        out.failure = {field::Budget::CascadeReferences,contributions_.size()+1,contributions_.capacity()};
        return false;
      }
      contributions_.push_back(row);
      return true;
    };
    if (node.field_command<0) for (std::size_t j=0; j<s.live.edges; ++j) {
      w.charge(1);
      const auto &edge = s.edges[j];
      if (field::detail::same_handle(edge.second,node.field) && !retires(edge.first,w) &&
          !append({UpdateRef::existing(edge.first),{s.generation,j,edge.ordinal},-1})) return out;
    }
    for (std::size_t j=0; j<commands_.size(); ++j) {
      w.charge(1);
      const auto &edge = commands_[j];
      if (edge.operation!=UpdateOp::InsertParticipation) continue;
      const bool same_field = node.field_command<0
          ? edge.second.command<0 && field::detail::same_handle(edge.second.handle,node.field)
          : edge.second.command==node.field_command;
      if (same_field && !append({edge.first,{},int(j)})) return out;
    }
    node.cohort_count = contributions_.size()-node.cohort_begin;
    need(node.cohort_count);
    nodes_.push_back(node);
  }
  out.status = field::UpdateStatus::Ok;
  return out;
}
bool PreparedLodWorkspace::retires(const engine::RecordHandle &claim,PreparationWork &w) const {
  if (independent_ && changing_) return true;
  return std::any_of(outgoing_.begin(),outgoing_.end(),[&](const auto &old) {
    w.charge(1);return field::detail::same_handle(claim,old);
  });
}

field::UpdateResult PreparedLodWorkspace::build_independent_refresh(const PreparedStudyOwner &o,
    std::size_t edge_begin,PreparationWork &w) {
  using field::UpdateRef;
  const auto &s=o.harness().prepared_storage();
  const auto limit=o.catalogue_capacity().limits()[field::Budget::CascadeReferences];
  const auto &side=sides_[target_];
  const auto spec=side.plan->hierarchy();
  field::UpdateResult out;
  out.generation=s.generation;
  need(spec.node_count==side.plan->fields().size() && !spec.child_count);
  // Surviving participation rows keep their order across an edit.
  const auto visit = [&](const auto &emit) {
    if (!changing_) for (std::size_t i=0;i<s.live.edges;++i) {
      w.charge(1);
      const auto &edge=s.edges[i];
      if (retires(edge.first,w)) continue;
      emit(current_field_records_[edge.second.record],field::LiveRefreshContribution{
          UpdateRef::existing(edge.first),{s.generation,i,edge.ordinal},-1});
    }
    for (std::size_t i=edge_begin;i<commands_.size();++i) {
      w.charge(1);
      const auto &edge=commands_[i];
      const auto field=edge.second.command<0 ? current_field_records_[edge.second.handle.record]
          : pending_fields_[std::size_t(edge.second.command)-intrinsics_.size()];
      emit(field,field::LiveRefreshContribution{edge.first,{},int(i)});
    }
  };
  w.elements(spec.node_count,sizeof(std::size_t));
  field_cursors_.assign(spec.node_count,0);
  visit([&](int field,const auto &) {
    need(field>=0 && std::size_t(field)<field_cursors_.size());
    ++field_cursors_[field];
  });
  std::size_t total=0;
  for (std::size_t pos=0;pos<next_field_ordinals_.size();++pos) {
    w.charge(1);
    const auto i=next_field_ordinals_[pos];
    auto node=spec.nodes[i];
    if (s.capacity.profile().retained_float()) {
      node.calculation = node.storage = engine::numeric::Real::F32;
      node.retained_fraction_bits = s.capacity.profile().field_fraction_bits;
    }
    auto &cursor=field_cursors_[i];
    if (cursor>limit-total) {
      out.status=field::UpdateStatus::CapacityExhausted;
      out.failure={field::Budget::CascadeReferences,total+cursor,limit};
      return out;
    }
    need(cursor);
    node.field=next_fields_[pos];
    node.field_command=field_commands_[pos];
    node.comparison=std::uint64_t(side.field_addresses[i])+1;
    node.cohort_begin=total;
    node.cohort_count=cursor;
    cursor=total;
    total+=node.cohort_count;
    nodes_.push_back(node);
  }
  w.elements(total,sizeof(field::LiveRefreshContribution));
  if (size_rows_) {
    out.failure = edit_allocation(*o.domain_,"retained-candidate-contributions",
        total * sizeof(field::LiveRefreshContribution),[&] { contributions_.reserve(total); });
    if (out.failure.exhausted()) {
      out.status = field::UpdateStatus::CapacityExhausted;
      return out;
    }
  }
  contributions_.resize(total);
  visit([&](int field,const auto &row) {
    w.charge(sizeof(row));
    contributions_[field_cursors_[field]++]=row;
  });
  out.status=field::UpdateStatus::Ok;
  return out;
}

field::LiveRefreshSpec PreparedLodWorkspace::hierarchy() const {return {nodes_.data(),nodes_.size(),children_.data(),children_.size(),contributions_.data(),contributions_.size(),scoped_rows_};}
void PreparedLodWorkspace::discard_candidate() noexcept {
  if (!size_rows_) return;
  decltype(candidate_rows_)(candidate_rows_.get_allocator()).swap(candidate_rows_);
  decltype(contributions_)(contributions_.get_allocator()).swap(contributions_);
}
void PreparedLodWorkspace::publish(PreparedStudyOwner &o, const field::detail::PreparedStorage &s) {
  for(std::size_t i=0;i<intrinsics_.size();++i) {
    const auto command=intrinsics_[i].command;const auto claim=s.resolved.at(command);
    need(claim.context==s.particles.context() && claim.incarnation && claim.record>=0 &&
         field::detail::same_handle(claim,s.particle_headers.at(claim.record)) &&
         claim.address==commands_[command].address && s.source_masses.at(claim.record)==*commands_[command].exact_mass);
    next_bodies_[catalogue_edits_ ? incoming_positions_[i] : changing_ ? i : next_bodies_.size()-1]=claim;
  }
  for(std::size_t i=0;i<next_fields_.size();++i)if(field_commands_[i]>=0) {
    const auto claim=s.resolved.at(field_commands_[i]);
    need(claim.context==s.fields.context() && claim.incarnation && claim.record>=0 && field::detail::same_handle(claim,s.field_headers.at(claim.record)) &&
         claim.address==commands_[field_commands_[i]].address);
    next_fields_[i]=claim;
  }
  if(changing_ && !fixed_presence_ && !catalogue_edits_)catalogue_.swap(next_catalogue_);
  else if(new_identity_) {
    static_assert(std::is_nothrow_move_constructible<AdmissionOccurrenceCommand>::value && std::is_nothrow_move_assignable<AdmissionOccurrenceCommand>::value);
    std::swap(catalogue_[selected_],incoming_source_);templates_[selected_]=source_template_;known_[selected_]=1;
  }
  if (catalogue_edits_) {
    rows_.swap(candidate_rows_);row_ordinals_.swap(next_row_ordinals_);
    field_ordinals_.swap(next_field_ordinals_);
  }
  live_.swap(next_);o.bodies_.swap(next_bodies_);o.fields_.swap(next_fields_);side_=target_;
}

std::optional<field::PreparedCapacity> PreparedStudyOwner::lod_growth() const {
  using field::Budget;
  if (!catalogue_capacity_ || !lod_ || lod_->bootstrapping_) return std::nullopt;
  const auto &storage = harness().prepared_storage();
  const auto &current = storage.capacity.limits();
  const auto &limit = catalogue_capacity().limits();
  // Incoming claims coexist with outgoing claims. The installed and proposed
  // participation ledgers already have separate arrays in each binding.
  const auto p = storage.live.particles + lod_->intrinsics_.size();
  const auto f = storage.live.fields + lod_->incoming_fields_;
  const auto e = lod_->contributions_.size();
  for (const auto &[kind, count] : {std::pair{Budget::Particles,p},
                                   std::pair{Budget::Fields,f},
                                   std::pair{Budget::Participation,e}})
    if (count > limit[kind]) throw field::CapacityError({kind,count,limit[kind]});
  if (p <= current[Budget::Particles] && f <= current[Budget::Fields] && e <= current[Budget::Participation])
    return std::nullopt;
  // Include the complete edit batch when constructing the detached binding
  // so it will not need another command allocation during overlap.
  return storage.capacity.with_retained_extent(std::max<std::uint64_t>(p,current[Budget::Particles]),
      std::max<std::uint64_t>(f,current[Budget::Fields]),
      std::max<std::uint64_t>(e,current[Budget::Participation]),lod_->commands_.size());
}

PreparedOccurrenceEditResult PreparedStudyOwner::commit_lod(PreparedOccurrenceEditResult out,
    std::uint64_t placement_work,std::uint64_t cells,std::uint64_t hierarchy_work,
    const field::FrameAnchor *restart) {
  PreparedLodWorkspace::CandidateLifetime candidate{lod_.get()};
  if(out.publication.status!=field::UpdateStatus::Ok)return out;
  const auto tick=harness().prepared_storage().completed_ticks;
  const bool focused_bootstrap=lod_->bootstrapping_ && !lod_->independent_;
  std::unique_ptr<field::Harness> staged;
  field::BudgetFailure refusal;
  try {
    if (const auto next = lod_growth()) staged = harness().prepare_retained_growth(*next);
  } catch (const field::CapacityError &error) {
    refusal = error.failure;
  } catch (const field::HostAllocationError &error) {
    refusal = error.failure;
  }
  if (refusal.exhausted()) {
    out.publication.status = field::UpdateStatus::CapacityExhausted;
    out.publication.failure = refusal;
    return out;
  }
  auto &target = staged ? *staged : harness();
  try {
    if(!lod_->intrinsics_.empty())out.publication=target.stage_current_admission(generation_,lod_->commands_.data(),lod_->commands_.size(),
        lod_->intrinsics_.data(),lod_->intrinsics_.size(),lod_->hierarchy(),placement_work,cells,hierarchy_work,true,lod_->bootstrapping_,
        focused_bootstrap ? &lod_->bootstrap_focus_ : nullptr,focused_bootstrap ? 1 : 0,
        lod_->changing_?lod_->outgoing_.data():nullptr,lod_->changing_?lod_->outgoing_.size():0,
        lod_->changing_?lod_->groups_.data():nullptr,lod_->changing_?lod_->groups_.size():0,restart);
    else out.publication=target.refresh_live_hierarchy(generation_,lod_->commands_.data(),lod_->commands_.size(),lod_->hierarchy(),hierarchy_work);
    if(out.publication.status==field::UpdateStatus::Ok) {
      const auto &storage = target.prepared_storage();
      if(storage.failure_point==7)throw std::runtime_error("injected failure before whole-field mapping publication");
      if(storage.completed_ticks!=tick || storage.generation!=out.publication.generation)
        throw std::runtime_error("inconsistent whole-field commit");
      lod_->publish(*this,storage);
      if (staged) installed_->swap(staged);
      generation_=out.publication.generation;
      if (lod_->bootstrapping_) {
        lod_->bootstrapping_ = false;
        phase_ = PreparedOwnerPhase::Published;
      }
      if(!ready())throw std::runtime_error("unpublished whole-field mapping");
    }
    if(!harness().ready())phase_=PreparedOwnerPhase::Failed;
  } catch (...) {
    if (&target == &harness()) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; }
    throw;
  }
  return out;
}
PreparedOccurrenceEditResult PreparedStudyOwner::edit_lod_presence(const PreparedOccurrenceEdit &r) {
  PreparedOccurrenceEditResult out;out.publication.generation=generation_;PreparationWork w(r.preparation_work);
  try{out.publication=lod_->presence(*this,r,w);}catch(const PreparationStop &e){lod_->discard_candidate();out.preparation=e.result;return out;}
  out.preparation=w.result();return commit_lod(out,r.placement_work,r.placement_cells,r.hierarchy_work);
}
PreparedOccurrenceEditResult PreparedStudyOwner::lod(const warm::Uuid &owner,const ExecutionHandle &h,const PreparedLodEdit &r) {
  authorize(owner,h);PreparedOccurrenceEditResult out;out.publication.generation=generation_;
  if(!ready()){out.publication.status=field::UpdateStatus::Unready;return out;}
  if(!lod_ || pending_insertion_){out.publication.status=field::UpdateStatus::Unsupported;return out;}
  PreparationWork w(r.preparation_work);
  try{out.publication=lod_->exposure(*this,r,w);}catch(const PreparationStop &e){lod_->discard_candidate();out.preparation=e.result;return out;}
  out.preparation=w.result();return commit_lod(out,r.placement_work,r.placement_cells,r.hierarchy_work);
}
}
