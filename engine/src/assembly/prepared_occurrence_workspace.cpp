#include "assembly/prepared_occurrence_workspace.h"
#include "assembly/prepared_lod_workspace.h"
#include "field/prepared_storage.h"
#include "field/cascade_source.h"
#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <type_traits>

namespace assembly::detail {
namespace {
template<class T> void reserve(ReservedVector<T> &v, std::size_t n, PreparationWork &work) {
  work.elements(n,sizeof(T));
  v.reserve(n);
}
AdmissionOccurrenceCommand copy_source(const AdmissionOccurrenceCommand &source,
    const std::shared_ptr<ReservationDomain> &domain, std::size_t path_capacity,
    std::size_t address_capacity, PreparationWork &work) {
  work.copy_key(source.occurrence); work.copy_key(source.definition);
  auto scope=warm::Uuid(source.definition.object.scope,domain);
  codec::Address address(source.definition.object.address.begin(),source.definition.object.address.end(),
      SharedReservationAllocator<codec::AddressElement>(domain));
  if (address_capacity>address.capacity()) {
    work.elements(address_capacity,sizeof(codec::AddressElement));
    address.reserve(address_capacity);
  }
  auto revision=warm::Uuid(source.definition.revision,domain);
  warm::OccurrencePath path(source.occurrence.path.begin(),source.occurrence.path.end(),
      SharedReservationAllocator<std::uint32_t>(domain));
  work.elements(path_capacity,sizeof(std::uint32_t)); path.reserve(path_capacity);
  warm::OccurrenceId occurrence{source.occurrence.entry,std::move(path)};
  warm::ObjectKey object{std::move(scope),std::move(address)};
  warm::ToolRef definition{std::move(object),std::move(revision)};
  return {std::move(occurrence),std::move(definition),source.command,source.node,source.units};
}
}
PreparedOccurrenceWorkspace::PreparedOccurrenceWorkspace(PreparedStudyOwner &owner,
    PreparationWork &work)
    : live_(ReservationAllocator<std::size_t>(owner.domain_.get())),
      next_(ReservationAllocator<std::size_t>(owner.domain_.get())),
      node_fields_(ReservationAllocator<std::size_t>(owner.domain_.get())),
      catalogue_(ReservationAllocator<AdmissionOccurrenceCommand>(owner.domain_.get())),
      templates_(ReservationAllocator<std::size_t>(owner.domain_.get())),
      addresses_(ReservationAllocator<int>(owner.domain_.get())),
      known_(ReservationAllocator<unsigned char>(owner.domain_.get())),
      incoming_(ReservationAllocator<IncomingBody>(owner.domain_.get())),
      incoming_sources_(ReservationAllocator<AdmissionOccurrenceCommand>(owner.domain_.get())),
      incoming_intrinsics_(ReservationAllocator<field::PlacementIntrinsic>(owner.domain_.get())),
      starts_(ReservationAllocator<field::FrameAnchor>(owner.domain_.get())),
      next_bodies_(ReservationAllocator<engine::RecordHandle>(owner.domain_.get())),
      definitions_(ReservationAllocator<field::UpdateCommand>(owner.domain_.get())),
      commands_(ReservationAllocator<field::UpdateCommand>(owner.domain_.get())),
      intrinsics_(ReservationAllocator<field::PlacementIntrinsic>(owner.domain_.get())),
      participation_(ReservationAllocator<Participation>(owner.domain_.get())),
      nodes_(ReservationAllocator<field::LiveRefreshNode>(owner.domain_.get())),
      children_(ReservationAllocator<int>(owner.domain_.get())),
      field_cursors_(ReservationAllocator<std::size_t>(owner.domain_.get())),
      contributions_(ReservationAllocator<field::LiveRefreshContribution>(owner.domain_.get())) {
  const auto &plan = *owner.plan_;
  const auto count = plan.occurrences().size();
  const auto &capacity = owner.harness().prepared_storage().capacity;
  const auto &limits = capacity.limits();
  const auto slots=limits[field::Budget::Particles];
  parts_=capacity.independent_fields() &&
      owner.source_->shared_recipe().selections.front().exposure==warm::Exposure::Parts;
  reserve(live_,slots,work); reserve(next_,slots,work); reserve(next_bodies_,slots,work);
  reserve(owner.bodies_,slots,work);
  reserve(catalogue_,slots,work); reserve(templates_,slots,work);
  reserve(addresses_,slots,work); reserve(known_,slots,work);
  std::size_t path_capacity=0, address_capacity=0, root_size=0, largest_root=1;
  auto entry=plan.occurrences().front().occurrence.entry;
  for (const auto &row : plan.occurrences()) {
    work.charge(1); path_capacity=std::max(path_capacity,row.occurrence.path.size());
    address_capacity=std::max(address_capacity,row.definition.object.address.size());
    if (parts_) {
      if (row.occurrence.entry!=entry) { entry=row.occurrence.entry; root_size=0; }
      largest_root=std::max(largest_root,++root_size);
    }
  }
  const auto incoming_capacity=parts_ ? std::min<std::size_t>(largest_root,slots-count) : 1;
  reserve(incoming_,incoming_capacity,work); reserve(incoming_sources_,incoming_capacity,work);
  reserve(incoming_intrinsics_,incoming_capacity,work);
  if (capacity.independent_fields()) reserve(starts_,incoming_capacity,work);
  for (std::size_t i=0; i<incoming_capacity; ++i)
    incoming_sources_.push_back(copy_source(plan.occurrences().front(),owner.domain_,
                                            path_capacity,address_capacity,work));
  for (std::size_t i=0; i<slots; ++i) {
    work.charge(1);
    catalogue_.push_back(copy_source(plan.occurrences()[i<count ? i : 0],owner.domain_,
                                     path_capacity,address_capacity,work));
    templates_.push_back(i<count ? i : 0); known_.push_back(i<count);
  }
  const auto address_start=work.result().charged;
  for (const auto &row : plan.occurrences()) {
    work.charge(1);
    addresses_.push_back(plan.commands()[row.command].address);
  }
  if (addresses_.size()<slots) {
    const auto less = [&](int a,int b) { work.charge(1); return a<b; };
    ReservedVector<int> sorted{ReservationAllocator<int>(owner.domain_.get())};
    const int *occupied=addresses_.data();
    // Keep addresses aligned with their templates. The dense prefix is
    // already sorted and reserve() keeps it stable during the scan.
    if (!std::is_sorted(addresses_.begin(),addresses_.end(),less)) {
      reserve(sorted,count,work);
      work.charge(count);
      sorted.assign(addresses_.begin(),addresses_.end());
      std::sort(sorted.begin(),sorted.end(),less);
      occupied=sorted.data();
    }
    std::size_t next_occupied=0;
    for (std::uint64_t candidate=0; addresses_.size()<slots; ++candidate) {
      work.charge(1);
      if (candidate>=limits[field::Budget::Potential])
        throw std::runtime_error("editable owner: missing potential declaration");
      if (next_occupied<count && int(candidate)==occupied[next_occupied])
        ++next_occupied;
      else
        addresses_.push_back(int(candidate));
    }
  }
  address_selection_work_=work.result().charged-address_start;
  reserve(definitions_,count,work); reserve(intrinsics_,count,work);
  reserve(commands_,limits[field::Budget::Batch],work);
  reserve(participation_,plan.commands().size(),work);
  const auto hierarchy = plan.hierarchy();
  reserve(nodes_,hierarchy.node_count,work); reserve(node_fields_,hierarchy.node_count,work);
  reserve(children_,hierarchy.child_count,work);
  work.elements(limits[field::Budget::Fields],sizeof(std::size_t));
  field_cursors_.resize(limits[field::Budget::Fields]);
  reserve(contributions_,limits[field::Budget::CascadeReferences],work);
  for (std::size_t i=0; i<count; ++i) {
    work.charge(1); live_.push_back(i);
    const auto command = plan.occurrences()[i].command;
    definitions_.push_back(plan.commands().at(command));
    bool found = false;
    for (const auto &intrinsic : plan.intrinsics()) {
      work.charge(1);
      if (intrinsic.command == std::uint64_t(command)) {
        intrinsics_.push_back(intrinsic); found = true; break;
      }
    }
    if (!found) throw std::runtime_error("editable owner: missing intrinsic");
  }
  const auto field_index = [&](int command) {
    for (std::size_t i=0; i<plan.fields().size(); ++i) {
      work.charge(1);
      if (plan.fields()[i].command == command) return i;
    }
    throw std::runtime_error("editable owner: missing field");
  };
  for (const auto &command : plan.commands()) {
    work.charge(1);
    if (command.operation != field::UpdateOp::InsertParticipation) continue;
    std::size_t body = count;
    for (std::size_t i=0; i<count; ++i) {
      work.charge(1);
      if (plan.occurrences()[i].command == command.first.command) { body=i; break; }
    }
    if (body == count || !command.exact_count)
      throw std::runtime_error("editable owner: invalid participation template");
    participation_.push_back({body,field_index(command.second.command),
        *command.exact_count,command.ordinal,command.share});
  }
  for (std::size_t i=0; i<hierarchy.node_count; ++i) {
    work.charge(1);
    nodes_.push_back(hierarchy.nodes[i]);
    node_fields_.push_back(field_index(hierarchy.nodes[i].field_command));
  }
  for (std::size_t i=0; i<hierarchy.child_count; ++i) {
    work.charge(1); children_.push_back(hierarchy.children[i]);
  }
}

void PreparedOccurrenceWorkspace::stage_source(const PreparedStudyOwner &owner,
    std::size_t source_template, std::uint64_t entry, std::size_t staged, PreparationWork &work) {
  const auto &original=owner.occurrences_[source_template];
  auto &copy=incoming_sources_[staged];
  work.copy_key(original.definition);
  copy.definition=original.definition;
  work.copy_key(original.occurrence);
  copy.occurrence.entry=entry;
  copy.occurrence.path=original.occurrence.path;
  copy.command=original.command;
  copy.node=original.node;
  copy.units=original.units;
}

field::UpdateResult PreparedOccurrenceWorkspace::select_occurrence(const PreparedStudyOwner &owner,
    const PreparedOccurrenceEdit &request, PreparationWork &work, std::size_t &outgoing_at) {
  field::UpdateResult result;
  const auto &s=owner.harness().prepared_storage();
  result.generation=s.generation;
  std::size_t selected = catalogue_.size();
  for (std::size_t i=0; i<catalogue_.size(); ++i) {
    work.charge(1); if (!known_[i]) continue;
    work.copy_key(request.occurrence.source);
    work.copy_key(catalogue_[i].occurrence);
    if (request.occurrence.source == catalogue_[i].occurrence) { selected=i; break; }
  }
  // A declared destination keeps its immutable template even after its
  // reusable instance metadata has been evicted by another occurrence.
  std::size_t declared_template=definitions_.size();
  if (request.present) for (std::size_t i=0; i<owner.occurrences_.size(); ++i) {
    work.copy_key(request.occurrence.source); work.copy_key(owner.occurrences_[i].occurrence);
    if (request.occurrence.source == owner.occurrences_[i].occurrence) { declared_template=i; break; }
  }
  std::size_t source_template=definitions_.size();
  if (request.definition_pin) {
    if (!request.present || request.clone_from || !request.occurrence.source.path.empty()) return result;
    const auto preferred = selected != catalogue_.size() ? templates_[selected] : declared_template;
    source_template = owner.pinned_template(owner.occurrences_,preferred,*request.definition_pin,work);
    if (source_template == definitions_.size() || owner.occurrences_[source_template].node != 0) return result;
  } else if (request.clone_from) {
    if (!request.present || !request.occurrence.source.path.empty() ||
        !work.equal(request.clone_from->study,owner.source_->study())) return result;
    for (std::size_t i=0; i<owner.occurrences_.size(); ++i) {
      work.copy_key(owner.occurrences_[i].occurrence); work.copy_key(request.clone_from->source);
      if (request.clone_from->source == owner.occurrences_[i].occurrence) { source_template=i; break; }
    }
    if (source_template == definitions_.size() ||
        !owner.occurrences_[source_template].occurrence.path.empty() || owner.occurrences_[source_template].node != 0)
      return result;
    if (declared_template != definitions_.size() && source_template != declared_template) return result;
    if (selected != catalogue_.size() && templates_[selected] != source_template) return result;
  } else if (selected == catalogue_.size() && request.present) {
    source_template=declared_template;
  }
  new_identity_=selected == catalogue_.size();
  if (new_identity_) {
    if (!request.present || source_template == definitions_.size()) return result;
    // Immutable source templates stay available. Reuse an instance metadata
    // slot only after its old occurrence has left the native model.
    for (std::size_t i=0; i<catalogue_.size(); ++i) {
      work.charge(1); bool active=false;
      for (auto ordinal : live_) { work.charge(1); active |= ordinal == i; }
      if (!active) { selected=i; break; }
    }
    if (selected == catalogue_.size()) {
      result.status=field::UpdateStatus::CapacityExhausted;
      result.failure={field::Budget::Particles,live_.size()+1,s.capacity.limits()[field::Budget::Particles]};
      return result;
    }
    stage_source(owner,source_template,request.occurrence.source.entry,0,work);
  } else source_template=templates_[selected];
  std::size_t at = live_.size();
  for (std::size_t i=0; i<live_.size(); ++i) {
    work.charge(1); if (live_[i] == selected) at=i;
  }
  if (request.present == (at != live_.size())) { result.status=field::UpdateStatus::NoChange; return result; }
  // Fixed comparison/focus fields must retain a nonempty supported cohort.
  if (!request.present && live_.size() == 1) { result.status=field::UpdateStatus::Unsupported; return result; }
  if (request.present) {
    work.charge(1);
    incoming_.push_back({selected,source_template});
  } else outgoing_at=at;
  result.status=field::UpdateStatus::Ok;
  return result;
}

field::UpdateResult PreparedOccurrenceWorkspace::select_parts(const PreparedStudyOwner &owner,
    const PreparedOccurrenceEdit &request, PreparationWork &work) {
  field::UpdateResult result;
  const auto &s=owner.harness().prepared_storage();
  result.generation=s.generation;
  const auto &target=request.occurrence.source;
  if (!request.present || !target.path.empty() || request.definition_pin ||
      !request.clone_from || !request.clone_from->source.path.empty() ||
      !work.equal(request.clone_from->study,owner.source_->study())) return result;

  // Admission keeps the pinned exposed occurrences sorted by root and path.
  // The complete template is the contiguous span for the declared root.
  const auto &source=owner.occurrences_;
  const auto entry=request.clone_from->source.entry;
  const auto first=std::lower_bound(source.begin(),source.end(),entry,[&](const auto &row, auto key) {
    work.charge(1);
    return row.occurrence.entry<key;
  });
  auto end=first;
  for (; end!=source.end(); ++end) {
    work.charge(1);
    if (end->occurrence.entry!=entry) break;
  }
  const auto count=std::size_t(end-first);
  if (!count) return result;
  for (auto slot : live_) {
    work.charge(1);
    if (catalogue_[slot].occurrence.entry==target.entry) {
      const auto &original=source[templates_[slot]].occurrence;
      result.status=original.entry==entry ? field::UpdateStatus::NoChange : field::UpdateStatus::InvalidInput;
      return result;
    }
  }
  if (count>catalogue_.size()-live_.size()) {
    result.status=field::UpdateStatus::CapacityExhausted;
    result.failure={field::Budget::Particles,live_.size()+count,catalogue_.size()};
    return result;
  }
  // Parts presence is insertion-only. Each successful batch appends its
  // slots, leaving the remaining prepared suffix free for the next root.
  new_identity_=true;
  const auto first_template=std::size_t(first-source.begin());
  for (std::size_t i=0; i<count; ++i) {
    work.charge(1);
    incoming_.push_back({live_.size()+i,first_template+i});
    stage_source(owner,first_template+i,target.entry,i,work);
  }
  result.status=field::UpdateStatus::Ok;
  return result;
}

field::UpdateResult PreparedOccurrenceWorkspace::prepare(const PreparedStudyOwner &owner,
    const PreparedOccurrenceEdit &request, PreparationWork &work) {
  using field::UpdateCommand; using field::UpdateOp; using field::UpdateRef;
  field::UpdateResult result;
  const auto &s=owner.harness().prepared_storage();
  result.generation=s.generation;
  if (request.expected_generation!=s.generation) { result.status=field::UpdateStatus::Stale; return result; }
  if (!work.equal(request.occurrence.study,owner.source_->study())) return result;
  adding_=request.present;
  incoming_.clear();
  incoming_intrinsics_.clear();
  starts_.clear();
  std::size_t outgoing_at=live_.size();
  result=parts_ ? select_parts(owner,request,work) : select_occurrence(owner,request,work,outgoing_at);
  if (result.status!=field::UpdateStatus::Ok) return result;
  commands_.clear(); contributions_.clear(); next_.clear(); next_bodies_.clear();
  const auto append = [&](const UpdateCommand &command) {
    work.charge(sizeof(command));
    const auto limit = s.capacity.limits()[field::Budget::Batch];
    if (commands_.size() >= limit) {
      result.status=field::UpdateStatus::CapacityExhausted;
      result.failure={field::Budget::Batch,commands_.size()+1,limit}; return false;
    }
    commands_.push_back(command); return true;
  };
  engine::RecordHandle outgoing;
  if (adding_) {
    for (const auto &body : incoming_) {
      auto definition=definitions_[body.source_template]; definition.address=addresses_[body.slot];
      if (!append(definition)) return result;
      auto intrinsic=intrinsics_[body.source_template];
      intrinsic.command=intrinsic.order=incoming_intrinsics_.size();
      work.charge(sizeof(intrinsic));
      incoming_intrinsics_.push_back(intrinsic);
    }
    if (request.insertion_point) {
      work.elements(incoming_.size(),sizeof(field::FrameAnchor));
      starts_.assign(incoming_.size(),*request.insertion_point);
    }
    const auto first_template=incoming_.front().source_template;
    std::uint64_t position=s.live.edges;
    for (const auto &row : participation_) {
      work.charge(1);
      if (row.occurrence<first_template || row.occurrence-first_template>=incoming_.size()) continue;
      UpdateCommand command; command.operation=UpdateOp::InsertParticipation;
      command.first=UpdateRef::pending(int(row.occurrence-first_template));
      command.second=UpdateRef::existing(owner.fields_[row.field]);
      command.position=position++; command.ordinal=row.ordinal;
      command.share=row.share; command.exact_count=row.count;
      if (!append(command)) return result;
    }
  } else {
    outgoing=owner.bodies_[outgoing_at];
    for (std::size_t i=0; i<s.live.edges; ++i) {
      work.charge(1); if (!field::detail::same_handle(s.edges[i].first,outgoing)) continue;
      UpdateCommand command; command.operation=UpdateOp::RemoveParticipation;
      command.row=i; command.generation=s.generation;
      if (!append(command)) return result;
    }
    for (std::size_t i=0; i<s.live.contacts; ++i) {
      work.charge(1);
      if (!field::detail::same_handle(s.contacts[i].first,outgoing) &&
          !field::detail::same_handle(s.contacts[i].second,outgoing)) continue;
      UpdateCommand command; command.operation=UpdateOp::RemoveContact;
      command.row=i; command.generation=s.generation;
      if (!append(command)) return result;
    }
    UpdateCommand command; command.operation=UpdateOp::RetireParticle;
    command.first=UpdateRef::existing(outgoing);
    if (!append(command)) return result;
  }
  for (std::size_t i=0; i<live_.size(); ++i) {
    work.charge(1); if (!adding_ && i==outgoing_at) continue;
    next_.push_back(live_[i]); next_bodies_.push_back(owner.bodies_[i]);
  }
  for (const auto &body : incoming_) {
    work.charge(1);
    next_.push_back(body.slot); next_bodies_.push_back({});
  }

  // The sealed ledger and this edit's commands name current field records.
  // Rebuild the counts on each attempt. The descriptor keeps full occurrence
  // handles and generation-stamped source rows in committed then pending order.
  const auto visit_rows = [&](const auto &visit) {
    for (std::size_t row=0; row<s.live.edges; ++row) {
      work.charge(1);
      const auto &edge=s.edges[row];
      if (!adding_ && field::detail::same_handle(edge.first,outgoing)) continue;
      visit(edge.second.record,field::LiveRefreshContribution{
          UpdateRef::existing(edge.first),{s.generation,row,edge.ordinal},-1});
    }
    if (adding_) for (std::size_t command=incoming_.size(); command<commands_.size(); ++command) {
      work.charge(1);
      const auto &pending=commands_[command];
      visit(pending.second.handle.record,field::LiveRefreshContribution{
          pending.first,{},int(command)});
    }
  };
  work.elements(field_cursors_.size(),sizeof(std::size_t));
  std::fill(field_cursors_.begin(),field_cursors_.end(),0);
  visit_rows([&](int record,const field::LiveRefreshContribution &) {
    ++field_cursors_[record];
  });

  std::size_t total=0;
  const auto limit=s.capacity.limits()[field::Budget::CascadeReferences];
  for (std::size_t i=0; i<nodes_.size(); ++i) {
    work.charge(1);
    auto &node=nodes_[i]; node.field=owner.fields_[node_fields_[i]]; node.field_command=-1;
    auto &cursor=field_cursors_[node.field.record];
    node.cohort_begin=total;
    node.cohort_count=cursor;
    if (!node.cohort_count) { result.status=field::UpdateStatus::Unsupported; return result; }
    if (node.cohort_count>limit-total) {
      result.status=field::UpdateStatus::CapacityExhausted;
      result.failure={field::Budget::CascadeReferences,limit+1,limit};
      return result;
    }
    cursor=total;
    total+=node.cohort_count;
  }
  work.elements(total,sizeof(field::LiveRefreshContribution));
  contributions_.resize(total);
  visit_rows([&](int record,const field::LiveRefreshContribution &row) {
    work.charge(sizeof(row));
    contributions_[field_cursors_[record]++]=row;
  });
  result.status=field::UpdateStatus::Ok;
  return result;
}
field::LiveRefreshSpec PreparedOccurrenceWorkspace::hierarchy() const {
  return {nodes_.data(),nodes_.size(),children_.data(),children_.size(),
          contributions_.data(),contributions_.size()};
}
void PreparedOccurrenceWorkspace::publish(PreparedStudyOwner &owner) {
  const auto &s=owner.harness().prepared_storage();
  const auto previous_bodies=owner.bodies_.size();
  for (std::size_t i=0; i<incoming_.size(); ++i) {
    const auto &body=incoming_[i];
    const auto claim=s.resolved.at(i);
    if (claim.context != s.particles.context() || !claim.incarnation || claim.record < 0 ||
        std::size_t(claim.record) >= s.particle_headers.size() ||
        claim.address != addresses_[body.slot] ||
        !field::detail::same_handle(claim,s.particle_headers[claim.record]) ||
        s.source_masses[claim.record] != *definitions_[body.source_template].exact_mass)
      throw std::runtime_error("editable owner: invalid committed claim");
    next_bodies_[previous_bodies+i]=claim;
  }
  static_assert(std::is_nothrow_move_constructible<AdmissionOccurrenceCommand>::value &&
                std::is_nothrow_move_assignable<AdmissionOccurrenceCommand>::value);
  if (new_identity_) for (std::size_t i=0; i<incoming_.size(); ++i) {
    const auto &body=incoming_[i];
    std::swap(catalogue_[body.slot],incoming_sources_[i]);
    templates_[body.slot]=body.source_template;
    known_[body.slot]=1;
  }
  owner.bodies_.swap(next_bodies_);
  live_.swap(next_);
}

PreparedOccurrenceEditResult PreparedStudyOwner::edit(const warm::Uuid &authorization,
    const ExecutionHandle &handle, const PreparedOccurrenceEdit &request) {
  authorize(authorization,handle);
  PreparedOccurrenceEditResult out;
  out.publication.generation=harness().prepared_storage().generation;
  if (!ready()) { out.publication.status=field::UpdateStatus::Unready; return out; }
  const bool independent = harness().prepared_storage().capacity.independent_fields();
  if (request.insertion_point.has_value() != (independent && request.present) ||
      (independent && (pending_insertion_ || (!request.present && !lod_)))) {
    out.publication.status=field::UpdateStatus::Unsupported;
    return out;
  }
  if(lod_ && (!independent || !request.present))return edit_lod_presence(request);
  if (!edits_ && !lod_) { out.publication.status=field::UpdateStatus::Unsupported; return out; }
  using Clock=std::chrono::steady_clock;
  const auto elapsed=[](Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
  };
  const auto preparation_started=Clock::now();
  PreparationWork work(request.preparation_work);
  try {
    out.publication=lod_ ? lod_->presence(*this,request,work) : edits_->prepare(*this,request,work);
  }
  catch (const PreparationStop &stop) {
    out.preparation=stop.result; out.preparation_ms=elapsed(preparation_started); return out;
  }
  out.preparation=work.result();
  out.preparation_ms=elapsed(preparation_started);
  if (out.publication.status != field::UpdateStatus::Ok) return out;
  const auto tick=harness().prepared_storage().completed_ticks;
  try {
    if (independent) {
      PendingInsertion insertion{request.placement_work,request.placement_cells,request.hierarchy_work};
      const auto preflight_started=Clock::now();
      try {
        insertion.growth = lod_growth();
        out.publication=stage_insertion(harness(),insertion,false);
        if (insertion.growth && out.publication.status == field::UpdateStatus::Ok)
          harness().prepared_storage().check_growth_overlap(*insertion.growth);
      } catch (const field::CapacityError &error) {
        out.publication.status = field::UpdateStatus::CapacityExhausted;
        out.publication.failure = error.failure;
      }
      out.preflight_ms=elapsed(preflight_started);
      if (out.publication.status == field::UpdateStatus::Ok) {
        pending_insertion_ = insertion;
        out.queued=true;
      }
      return out;
    }
    if (edits_->adding_)
      out.publication=harness().stage_current_admission(generation_,edits_->commands_.data(),edits_->commands_.size(),
          edits_->incoming_intrinsics_.data(),edits_->incoming_intrinsics_.size(),edits_->hierarchy(),
          request.placement_work,request.placement_cells,
          request.hierarchy_work,true);
    else
      out.publication=harness().refresh_live_hierarchy(generation_,edits_->commands_.data(),edits_->commands_.size(),
          edits_->hierarchy(),request.hierarchy_work);
    if (out.publication.status == field::UpdateStatus::Ok) {
      if (harness().prepared_storage().completed_ticks != tick ||
          harness().prepared_storage().generation != out.publication.generation)
        throw std::runtime_error("editable owner: inconsistent committed edit");
      edits_->publish(*this);
      generation_=out.publication.generation;
      if (!ready()) throw std::runtime_error("editable owner: stale published mapping");
    }
    if (!harness().ready()) phase_=PreparedOwnerPhase::Failed;
  } catch (...) {
    harness().ready_=false; phase_=PreparedOwnerPhase::Failed; throw;
  }
  return out;
}

field::UpdateResult PreparedStudyOwner::stage_insertion(field::Harness &target, const PendingInsertion &pending, bool commit) {
  const auto &commands=lod_ ? lod_->commands_ : edits_->commands_;
  const auto &intrinsics=lod_ ? lod_->intrinsics_ : edits_->incoming_intrinsics_;
  const auto &starts=lod_ ? lod_->starts_ : edits_->starts_;
  const auto hierarchy=lod_ ? lod_->hierarchy() : edits_->hierarchy();
  const auto &resident=target.prepared_storage().capacity;
  if (!commit && resident.profile().retained_float()) {
    // Check mandatory commit work before queueing. With growth, the remaining
    // native validation runs on the detached binding built from the completed tick.
    const auto &capacity=pending.growth ? *pending.growth : resident;
    auto checked=target.check_insertion_request(capacity,commands.data(),commands.size(),
        intrinsics.data(),intrinsics.size(),starts.data(),hierarchy,pending.placement_work,pending.hierarchy_work);
    if (pending.growth || checked.status!=field::UpdateStatus::Ok) return checked;
  }
  return target.stage_current_admission(generation_,commands.data(),commands.size(),
      intrinsics.data(),intrinsics.size(),hierarchy,
      pending.placement_work,pending.placement_cells,pending.hierarchy_work,commit,false,nullptr,0,
      nullptr,0,nullptr,0,starts.data());
}

field::UpdateResult PreparedStudyOwner::complete_insertion() {
  const auto tick=harness().prepared_storage().completed_ticks;
  const auto pending = *pending_insertion_;
  pending_insertion_.reset();
  std::unique_ptr<field::Harness> staged;
  field::BudgetFailure refusal;
  try {
    if (pending.growth) staged = harness().prepare_retained_growth(*pending.growth);
  } catch (const field::CapacityError &error) {
    refusal = error.failure;
  } catch (const field::HostAllocationError &error) {
    refusal = error.failure;
  }
  if (refusal.exhausted()) {
    field::UpdateResult result;
    result.generation = generation_;
    result.status = field::UpdateStatus::CapacityExhausted;
    result.failure = refusal;
    return result;
  }
  auto &target = staged ? *staged : harness();
  try {
    auto result=stage_insertion(target,pending,true);
    if (result.status == field::UpdateStatus::Ok) {
      const auto &storage = target.prepared_storage();
      if (storage.completed_ticks != tick || storage.generation != result.generation)
        throw std::runtime_error("prepared owner: inconsistent insertion publication");
      if (lod_) lod_->publish(*this,storage);
      else edits_->publish(*this);
      if (staged) installed_->swap(staged);
      generation_=result.generation;
      if (!ready()) throw std::runtime_error("prepared owner: stale inserted mapping");
    }
    return result;
  } catch (...) {
    if (&target == &harness()) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; }
    throw;
  }
}
}  // namespace assembly::detail
