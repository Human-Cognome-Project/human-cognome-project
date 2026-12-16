#include "assembly/prepared_study_owner.h"
#include "assembly/projection_access.h"
#include "field/cascade_source.h"
#include "field/prepared_storage.h"
#include "engine/transfer.h"
#include "warm/starting_geometry.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

namespace assembly::detail {
namespace {
using field::UpdateOp;
using field::UpdateRef;
using field::UpdateStatus;
using Clock = std::chrono::steady_clock;

template<class T>
ReservedVector<T> table(ReservationDomain *domain, PreparationWork &work,
                        std::size_t capacity) {
  work.elements(capacity,sizeof(T));
  ReservedVector<T> result{ReservationAllocator<T>(domain)};
  result.reserve(capacity);
  return result;
}

void require_mapping(bool valid) {
  if (!valid) throw std::logic_error("inconsistent composed exchange mapping");
}

// Split the declared branch into disjoint masses. Undeclared children remain
// in their nearest declared whole. Each parcel contributes once per exposed
// conceptual level, through its deepest represented occurrence on that level.
// A new organizer can also sample the complete declared construction it leads.
struct ConstructionParcel {
  int parent{-1},level{};
  std::size_t before{},after{};
  std::uint64_t remaining{};
};
using TransferKey=std::pair<std::size_t,std::size_t>; // Recipient, donor.
using Transfer=std::pair<const TransferKey,std::uint64_t>;
using Transfers=std::map<TransferKey,std::uint64_t,std::less<>,ReservationAllocator<Transfer>>;

Transfers branch_transfers(const LetterProjection &projection,std::uint64_t entry,
    const ReservedVector<AdmissionOccurrenceCommand> &before,
    const ReservedVector<AdmissionOccurrenceCommand> &after,
    std::size_t level_count,bool organizers,ReservationDomain *domain,PreparationWork &work) {
  const auto &rows=ProjectionAccess::rows(projection);
  const auto begin=std::lower_bound(rows.begin(),rows.end(),entry,[&](const auto &row,auto value) {
    work.charge(1);
    return row.source.entry<value;
  });
  const auto end=std::upper_bound(begin,rows.end(),entry,[&](auto value,const auto &row) {
    work.charge(1);
    return value<row.source.entry;
  });
  const auto offset=std::size_t(begin-rows.begin());
  auto parcels=table<ConstructionParcel>(domain,work,end-begin);
  const auto body_at=[&](const auto &bodies,const auto &key) {
    const auto at=std::lower_bound(bodies.begin(),bodies.end(),key,[&](const auto &row,const auto &id) {
      work.copy_key(row.occurrence); work.copy_key(id);
      return row.occurrence<id;
    });
    return at!=bodies.end() && work.equal(at->occurrence,key) ? std::size_t(at-bodies.begin()) : bodies.size();
  };
  for (auto row=begin;row!=end;++row) {
    const auto index=std::size_t(row-rows.begin());
    const auto &binding=ProjectionAccess::composition(projection,index);
    const auto &tool=ProjectionAccess::tool(projection,index,&work);
    require_mapping(tool.mass && (!binding.parent || *binding.parent>=offset));
    const auto mass=*tool.mass;
    const auto parent=binding.parent ? int(*binding.parent-offset) : -1;
    if (parent>=0) {
      auto &remaining=parcels.at(parent).remaining;
      require_mapping(remaining>=mass);
      remaining-=mass;
    }
    parcels.push_back({parent,binding.level_node,body_at(before,row->source),
                       body_at(after,row->source),mass});
  }
  require_mapping(!parcels.empty() && parcels.front().parent<0);
  const auto root_level=parcels.front().level;
  Transfers transfers(std::less<>{},ReservationAllocator<Transfer>(domain));
  auto old_levels=table<std::size_t>(domain,work,level_count);
  auto new_levels=table<unsigned char>(domain,work,level_count);
  for (std::size_t i=0;i<parcels.size();++i) {
    const auto count=parcels[i].remaining;
    if (!count) continue;
    work.elements(level_count,2);
    old_levels.assign(level_count,before.size());
    new_levels.assign(level_count,0);
    for (int at=int(i);at>=0;at=parcels[at].parent) {
      work.charge(1);
      const auto &slice=parcels[at];
      auto &donor=old_levels[slice.level];
      if (donor==before.size()) donor=slice.before;
    }
    for (int at=int(i);at>=0;at=parcels[at].parent) {
      work.charge(1);
      const auto &slice=parcels[at];
      // Organizer claims carry their complete construction for placement.
      // The exact source ledger accounts separately for each residual parcel.
      if (slice.after==after.size() || (!organizers && new_levels[slice.level])) continue;
      new_levels[slice.level]=1;
      // Prefer a transferred share on the receiving level. A new level
      // borrows the same parcel's represented state at its construction parent.
      auto donor=old_levels[slice.level];
      for (int parent=slice.parent;donor==before.size() && parent>=0;parent=parcels[parent].parent) {
        work.charge(1);
        donor=old_levels[parcels[parent].level];
      }
      if (donor==before.size())
        throw warm::Error("composed disclosure has no donor for a represented share");
      work.charge(sizeof(Transfer));
      auto &weight=transfers[{slice.after,donor}];
      require_mapping(count<=UINT64_MAX-weight);
      weight+=count;
    }
    // Finer levels may show additional detail. Every parcel must still
    // have a representative at the owning construction's conceptual level.
    if (!new_levels[root_level])
      throw warm::Error("composed disclosure leaves part of the entry uncovered");
  }
  return transfers;
}
}

std::optional<std::size_t> PreparedStudyOwner::stage_composed_geometry(std::uint64_t entry,
    const StructuralAdmissionPlan &plan, const ReservedVector<UpdateRef> &references,
    ReservedVector<field::ScopedStart> &starts, DormantOffsets &retiring,
    ReservedVector<std::size_t> &reopening, PreparationWork &work) {
  auto &h=harness();
  if (!h.prepared_storage().capacity.composed_objects()) return 0;
  const auto &projection=source_->projection_;
  const auto &rows=ProjectionAccess::rows(projection);
  const auto first=std::lower_bound(rows.begin(),rows.end(),entry,[&](const auto &row,auto value) {
    work.charge(1);
    return row.source.entry<value;
  });
  const auto last=std::upper_bound(first,rows.end(),entry,[&](auto value,const auto &row) {
    work.charge(1);
    return value<row.source.entry;
  });
  const auto begin=std::size_t(first-rows.begin());
  const auto end=std::size_t(last-rows.begin());
  const auto find=[&](const auto &set,const warm::OccurrenceId &key) {
    const auto at=std::lower_bound(set.begin(),set.end(),key,[&](const auto &row,const auto &id) {
      work.copy_key(row.occurrence); work.copy_key(id);
      return row.occurrence<id;
    });
    return at!=set.end() && work.equal(at->occurrence,key) ? std::size_t(at-set.begin()) : set.size();
  };
  struct Transition { std::size_t before, after; };
  auto indices=table<Transition>(domain_.get(),work,end-begin);
  bool moves_geometry=false;
  for (std::size_t i=begin;i<end;++i) {
    const auto before=find(occurrences_,rows[i].source);
    const auto after=find(plan.occurrences(),rows[i].source);
    const bool old=before!=occurrences_.size(), next=after!=plan.occurrences().size();
    if ((old && !next) || (!old && next && dormant_offsets_.count(i)))
      moves_geometry=true;
    indices.push_back({before,after});
  }
  const auto *geometry = source_->starting_geometry_.get();
  unsigned seed_search = 1;
  if (geometry) {
    for (auto size = geometry->connector_count(); size; size >>= 1) ++seed_search;
    const bool matching_entry = std::any_of(first,last,[&](const auto &row) {
      work.charge(seed_search);
      return geometry->connector(row.source_index)!=nullptr;
    });
    if (!matching_entry) geometry = nullptr;
  }
  const auto stage_seeds = [&] {
    if (!geometry) return true;
    unsigned retained_search = 1;
    for (auto size = dormant_offsets_.size() + retiring.size(); size; size >>= 1)
      retained_search += 4;
    for (std::size_t i=begin;i<end;++i) {
      const auto [old,next] = indices[i-begin];
      if (old != occurrences_.size() || next == plan.occurrences().size()) continue;
      const auto command = references[next].command;
      require_mapping(command>=0 && std::size_t(command)<starts.size());
      if (!moves_geometry) {
        if (!plan.seed_starts_.empty()) starts[command] = plan.seed_starts_[next];
        continue;
      }
      // Resolve each hidden connector independently. A saved occurrence can
      // supply one edge even when a definition seed supplies its neighbour.
      warm::ConnectorOffset offset{};
      bool bound = false;
      auto row = i;
      while (const auto parent = ProjectionAccess::composition(projection,row).parent) {
        require_mapping(*parent>=begin && *parent<row);
        work.charge(seed_search + retained_search + 3);
        const auto *seed = geometry->connector(rows[row].source_index);
        const auto retained = dormant_offsets_.find(row);
        const auto withdrawn = retiring.find(row);
        if (retained == dormant_offsets_.end() && withdrawn == retiring.end() && !seed) break;
        for (std::size_t axis=0;axis<offset.size();++axis)
          offset[axis] += retained != dormant_offsets_.end() ? retained->second[axis] :
              withdrawn != retiring.end() ? withdrawn->second[axis] : seed->offset[axis];
        if (indices[*parent-begin].after != plan.occurrences().size()) {
          bound = true;
          break;
        }
        row = *parent;
      }
      if (!bound) continue;
      const auto placed = relative_start(offset);
      if (!placed) return false;
      if (starts[command].kind == field::ScopedStartKind::Ordinary && dormant_offsets_.count(i))
        reopening.push_back(i);
      starts[command] = *placed;
    }
    return true;
  };
  if (!moves_geometry) return stage_seeds() ? std::optional<std::size_t>(0) : std::nullopt;
  std::size_t bytes=0;
  if (h.path_==field::HostPath::BulkCopy) {
    bytes=h.particle_values_.bytes();
    work.charge(bytes);
    h.runtime_->synchronize();
    engine::readback(*h.particle_array_,h.particle_values_.data(),bytes);
  }
  const auto read=[&](std::size_t index) {
    const int slot=bodies_[index].record;
    field::ScopedStart result;
    for (int k=0;k<3;++k) {
      result.anchor[k]=h.particle(field::kPosX+k,slot);
      result.offset[k]=h.particle(field::kLocalX+k,slot);
    }
    result.kind=field::ScopedStartKind::Anchored;
    return result;
  };
  auto before_positions=table<field::ScopedStart>(domain_.get(),work,end-begin);
  auto after_positions=table<field::ScopedStart>(domain_.get(),work,end-begin);
  auto hidden_offsets = table<warm::ConnectorOffset>(domain_.get(),work,geometry ? end-begin : 0);
  const auto from_parent=[&](const auto &positions,std::optional<std::uint32_t> parent) {
    if (!parent) return field::ScopedStart{};
    require_mapping(*parent>=begin && *parent-begin<positions.size());
    return positions[*parent-begin];
  };
  for (std::size_t i=begin;i<end;++i) {
    work.charge(1);
    const auto parent=ProjectionAccess::composition(projection,i).parent;
    const auto [old,next]=indices[i-begin];
    const bool existing=old!=occurrences_.size(), selected=next!=plan.occurrences().size();
    const auto saved=dormant_offsets_.find(i);
    const auto old_parent=from_parent(before_positions,parent);
    const auto next_parent=from_parent(after_positions,parent);
    auto before=existing ? read(old) : old_parent;
    auto after=existing && selected ? before : next_parent;
    if (saved!=dormant_offsets_.end() && !existing) {
      for (int k=0;k<3;++k) {
        before.anchor[k]=old_parent.anchor[k]+old_parent.offset[k];
        after.anchor[k]=next_parent.anchor[k]+next_parent.offset[k];
      }
      before.offset=saved->second;
      after.offset=saved->second;
      if (selected && after.kind != field::ScopedStartKind::Ordinary) {
        const auto command=references[next].command;
        require_mapping(command>=0 && std::size_t(command)<starts.size());
        starts[command]=after;
        reopening.push_back(i);
      }
    }
    if (geometry) {
      warm::ConnectorOffset hidden{};
      if (!existing && parent) {
        work.charge(seed_search + 3);
        hidden = hidden_offsets[*parent-begin];
        const auto *seed = geometry->connector(rows[i].source_index);
        for (std::size_t axis=0;axis<hidden.size();++axis) {
          if (saved != dormant_offsets_.end()) hidden[axis] += saved->second[axis];
          else if (seed) hidden[axis] += seed->offset[axis];
        }
      }
      hidden_offsets.push_back(hidden);
    }
    if (existing && !selected && old_parent.kind != field::ScopedStartKind::Ordinary) {
      LocalOffset offset{};
      const auto record=bodies_[old].record;
      const bool in_parent=h.particle(field::kLocalPosition,record)!=0;
      for (int k=0;k<3;++k) {
        const auto hidden = geometry && parent ? hidden_offsets[*parent-begin][k] : 0;
        offset[k]=in_parent ? float(double(before.offset[k])-hidden) :
            (before.anchor[k]-old_parent.anchor[k])+(before.offset[k]-old_parent.offset[k]);
        if (!std::isfinite(offset[k])) return {};
      }
      work.charge(sizeof(DormantOffsets::value_type));
      retiring.emplace(i,offset);
    }
    before_positions.push_back(before);
    after_positions.push_back(after);
  }
  return stage_seeds() ? std::optional<std::size_t>(bytes) : std::nullopt;
}

PreparedOccurrenceEditResult PreparedStudyOwner::exchange_composed(
    const warm::Uuid &owner,const ExecutionHandle &handle,const PreparedComposedEdit &request) {
  authorize(owner,handle);
  PreparedOccurrenceEditResult out;
  out.publication.generation=generation_;
  const auto &recipe=source_->shared_recipe();
  if (!ready()) { out.publication.status=UpdateStatus::Unready; return out; }
  if (recipe.recipe_version!=3 || !recipe.contacts.empty() || lod_ || edits_ || pending_insertion_) {
    out.publication.status=UpdateStatus::Unsupported;
    return out;
  }
  if (request.expected_generation!=generation_) {
    out.publication.status=UpdateStatus::Stale;
    return out;
  }

  auto &s=harness().prepared_storage();
  const auto &limits=s.capacity.limits();
  auto *domain=domain_.get();
  const auto started=Clock::now();
  PreparationWork work(request.preparation_work);
  bool committing=false;
  try {
    const auto selected=std::find_if(recipe.selections.begin(),recipe.selections.end(),[&](const auto &row) {
      work.charge(1);
      return row.entry==request.entry;
    });
    if (selected==recipe.selections.end() ||
        request.paths.size()>recipe.structural_occurrences.size()) return out;
    const auto exposure=request.paths.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
    auto parts=warm::RecipeTable<warm::OccurrenceId>{SharedReservationAllocator<warm::OccurrenceId>(domain_)};
    work.elements(request.paths.size(),sizeof(warm::OccurrenceId));
    parts.reserve(request.paths.size());
    for (const auto &path : request.paths) {
      work.elements(path.size(),sizeof(std::uint32_t));
      warm::OccurrencePath copy(path.begin(),path.end(),SharedReservationAllocator<std::uint32_t>(domain_));
      parts.push_back({request.entry,std::move(copy)});
    }
    std::sort(parts.begin(),parts.end(),[&](const auto &a,const auto &b) {
      work.copy_key(a); work.copy_key(b);
      return a<b;
    });
    if (exposure==warm::Exposure::Aggregate && source_->exposure(request.entry)==exposure) {
      out.publication.status=UpdateStatus::NoChange;
      out.preparation=work.result();
      return out;
    }

    // Keep the current selection of the other entries, including any edits
    // made since the exact shared recipe was acquired.
    using SelectionIndex=std::pair<const std::uint64_t,std::size_t>;
    std::map<std::uint64_t,std::size_t,std::less<>,ReservationAllocator<SelectionIndex>>
        indexes(std::less<>{},ReservationAllocator<SelectionIndex>(domain));
    warm::RecipeTable<warm::Selection> selections{SharedReservationAllocator<warm::Selection>(domain_)};
    work.elements(recipe.selections.size(),sizeof(warm::Selection));
    selections.reserve(recipe.selections.size());
    for (const auto &row : recipe.selections) {
      work.charge(1);
      indexes.emplace(row.entry,selections.size());
      selections.push_back({row.entry,source_->exposure(row.entry),{}});
    }
    for (std::size_t i=0;i<source_->projected_occurrence_count();++i) {
      work.charge(1);
      auto row=source_->projected_occurrence(i);
      if (!row.active) continue;
      auto &selection=selections[indexes.at(row.key.source.entry)];
      if (selection.exposure==warm::Exposure::Parts) {
        work.copy_key(row.key.source);
        selection.parts.push_back(std::move(row.key.source));
      }
    }
    auto &next_selection=selections[selected-recipe.selections.begin()];
    if (next_selection.exposure==exposure && next_selection.parts==parts) {
      out.publication.status=UpdateStatus::NoChange;
      out.preparation=work.result();
      return out;
    }
    next_selection.exposure=exposure;
    next_selection.parts=std::move(parts);

    work.elements(recipe.structural_occurrences.size(),sizeof(warm::StructuralOccurrence));
    work.elements(recipe.nodes.size(),sizeof(warm::Node));
    for (const auto &tool : recipe.tools) {
      work.charge(sizeof(tool));
      work.copy_key(tool.ref);
      work.elements(tool.parents.size(),sizeof(warm::Parent));
      work.elements(tool.member_of.size(),sizeof(warm::ToolRef));
    }
    auto next=std::make_shared<const ActiveAssembly>(source_->select_composed(std::move(selections)));
    require_mapping(&next->shared_recipe()==&recipe);
    AdmissionBindings bindings;
    bindings.source={owner,next->study(),next->generation(),recipe.ref};
    bindings.layout.assign(composed_layout_.begin(),composed_layout_.end());
    bindings.focus.assign(composed_focus_.begin(),composed_focus_.end());
    bindings.composed_organizers=composed_organizers_;
    for (std::size_t i=0;i<next->projected_occurrence_count();++i) {
      work.charge(1);
      auto row=next->projected_occurrence(i);
      if (!row.active || (!composed_organizers_ && !row.composition->represented_mass)) continue;
      const auto definition=std::find_if(recipe.tools.begin(),recipe.tools.end(),[&](const auto &tool) {
        return work.equal(tool.ref,row.definition);
      });
      require_mapping(definition!=recipe.tools.end());
      const auto geometry=std::uint64_t(definition-recipe.tools.begin())+1;
      const auto &composition=*row.composition;
      const auto mass=composed_organizers_ ? composition.exact_mass : composition.represented_mass;
      bindings.bodies.push_back({std::move(row.key),std::move(row.definition),row.node,3,
          int(bindings.bodies.size()),double(mass),{geometry,1,true}});
    }
    auto planned=StructuralAdmissionPlan::build(*next,bindings,s.capacity,domain_,
        request.preparation_work-work.result().charged);
    if (planned.work.status!=PreparationStatus::Ok) {
      out.preparation=planned.work;
      out.preparation.charged+=work.result().charged;
      if (out.preparation.next_required) out.preparation.next_required+=work.result().charged;
      return out;
    }
    work.charge(planned.work.charged);
    if (!planned.plan) {
      out.preparation=work.result();
      out.publication.failure=planned.failure;
      switch (planned.status) {
        case AdmissionPlanStatus::CapacityExhausted:
        case AdmissionPlanStatus::AllocationExhausted:
          out.publication.status=UpdateStatus::CapacityExhausted; break;
        case AdmissionPlanStatus::Unsupported: out.publication.status=UpdateStatus::Unsupported; break;
        case AdmissionPlanStatus::InvalidNumerics: out.publication.status=UpdateStatus::InvalidNumerics; break;
        default: break;
      }
      return out;
    }
    auto &plan=*planned.plan;
    using Handle=engine::RecordHandle;
    const auto P=plan.occurrences().size(), F=plan.fields().size(), first_edge=P+F;
    const auto spec=plan.hierarchy();
    require_mapping(spec.node_count==F && !spec.child_count &&
                    spec.contribution_count==plan.commands().size()-first_edge);
    auto commands=table<field::UpdateCommand>(domain,work,bodies_.size()+fields_.size()+s.live.edges+plan.commands().size());
    auto intrinsics=table<field::PlacementIntrinsic>(domain,work,P);
    auto next_bodies=table<Handle>(domain,work,P);
    auto next_fields=table<Handle>(domain,work,F);
    auto body_refs=table<UpdateRef>(domain,work,P);
    auto field_refs=table<UpdateRef>(domain,work,F);
    auto old_selected=table<unsigned char>(domain,work,s.particle_headers.size());
    auto old_body_indexes=table<std::size_t>(domain,work,spec.frame_count ? s.particle_headers.size() : 0);
    auto kept_bodies=table<unsigned char>(domain,work,bodies_.size());
    auto field_indexes=table<int>(domain,work,s.field_headers.size());
    auto addresses=table<int>(domain,work,F);
    old_selected.resize(s.particle_headers.size());
    if (spec.frame_count) old_body_indexes.resize(s.particle_headers.size(),P);
    kept_bodies.resize(bodies_.size());
    field_indexes.resize(s.field_headers.size(),-1);
    for (std::size_t i=0;i<bodies_.size();++i) {
      work.charge(1);
      old_selected[bodies_[i].record]=occurrences_[i].occurrence.entry==request.entry;
    }
    const auto capacity=[&](field::Budget kind,std::size_t required) {
      if (required<=limits[kind]) return true;
      out.publication.status=UpdateStatus::CapacityExhausted;
      out.publication.failure={kind,required,limits[kind]};
      out.preparation=work.result();
      return false;
    };
    const auto allocate=[&](std::size_t &cursor,field::Budget kind,const auto &claims) {
      for (;cursor<limits[kind];++cursor) {
        work.charge(1);
        if (std::none_of(claims.begin(),claims.end(),[&](const auto &claim) {
              work.charge(1);
              return std::size_t(claim.address)==cursor;
            })) return capacity(kind,++cursor);
      }
      return capacity(kind,cursor+1);
    };
    std::size_t particle_address=0,field_address=0;
    const auto transfers=branch_transfers(source_->projection_,request.entry,occurrences_,
        plan.occurrences(),scales_.size(),composed_organizers_,domain,work);
    auto anchors=table<Handle>(domain,work,transfers.size());
    auto weights=table<std::uint64_t>(domain,work,transfers.size());
    auto groups=table<field::PlacementExchangeGroup>(domain,work,P);
    for (std::size_t i=0;i<P;++i) {
      const auto &row=plan.occurrences()[i];
      const auto at=std::lower_bound(occurrences_.begin(),occurrences_.end(),row.occurrence,
          [&](const auto &candidate,const auto &key) {
            work.copy_key(candidate.occurrence); work.copy_key(key);
            return candidate.occurrence<key;
          });
      auto command=plan.commands()[row.command];
      const auto first=transfers.lower_bound({i,0}),last=transfers.lower_bound({i+1,0});
      if (row.occurrence.entry==request.entry) {
        auto remaining=*command.exact_mass;
        for (auto donor=first;donor!=last;++donor) {
          work.charge(1);
          if (donor->second>remaining)
            throw warm::Error("composed disclosure exceeds the receiving mass");
          remaining-=donor->second;
        }
        if (remaining)
          throw warm::Error("composed disclosure has incomplete receiving mass");
      }
      if (at!=occurrences_.end() && work.equal(at->occurrence,row.occurrence)) {
        const auto j=std::size_t(at-occurrences_.begin());
        const auto claim=bodies_[j];
        require_mapping(at->node==row.node && work.equal(at->definition,row.definition));
        kept_bodies[j]=1;
        if (spec.frame_count) old_body_indexes[claim.record]=i;
        next_bodies.push_back(claim);
        body_refs.push_back(UpdateRef::existing(claim));
        const bool same_donor=first==last || (first->first.second==j && std::next(first)==last);
        if ((composed_organizers_ || same_donor) && s.source_masses[claim.record]==*command.exact_mass)
          continue;
        command.operation=UpdateOp::ReweightParticle;
        command.first=body_refs.back();
      } else {
        if (!allocate(particle_address,field::Budget::Potential,bodies_)) return out;
        command.address=int(particle_address-1);
        next_bodies.push_back({});
        body_refs.push_back(UpdateRef::pending(int(commands.size())));
      }
      require_mapping(row.occurrence.entry==request.entry && first!=last);
      const auto begin=anchors.size();
      for (auto at=first;at!=last;++at) {
        work.charge(1);
        anchors.push_back(bodies_[at->first.second]);
        weights.push_back(at->second);
      }
      groups.push_back({begin,anchors.size()-begin,commands.size(),1});
      auto intrinsic=plan.intrinsics()[i];
      intrinsic.command=intrinsic.order=commands.size();
      intrinsics.push_back(intrinsic);
      commands.push_back(command);
    }
    for (std::size_t i=0;i<F;++i) {
      const auto &row=plan.fields()[i];
      const auto at=std::find_if(field_sources_.begin(),field_sources_.end(),[&](const auto &candidate) {
        work.charge(1);
        const auto &a=candidate.field,&b=row.field;
        return a.kind==b.kind && a.level_node==b.level_node && a.use==b.use &&
            a.organizer==b.organizer && work.equal(a.object,b.object);
      });
      if (at!=field_sources_.end()) {
        const auto claim=fields_[at-field_sources_.begin()];
        field_indexes[claim.record]=int(i);
        next_fields.push_back(claim);
        field_refs.push_back(UpdateRef::existing(claim));
        addresses.push_back(claim.address);
        continue;
      }
      if (!allocate(field_address,field::Budget::Fields,fields_)) return out;
      auto command=plan.commands()[row.command];
      command.address=int(field_address-1);
      field_refs.push_back(UpdateRef::pending(int(commands.size())));
      next_fields.push_back({});
      addresses.push_back(command.address);
      commands.push_back(command);
    }
    const auto retire=[&](UpdateOp op,Handle claim) {
      work.charge(sizeof(field::UpdateCommand));
      field::UpdateCommand command;
      command.operation=op;
      command.first=UpdateRef::existing(claim);
      commands.push_back(command);
    };
    for (std::size_t i=0;i<bodies_.size();++i) {
      work.charge(1);
      if (kept_bodies[i]) continue;
      require_mapping(old_selected[bodies_[i].record]);
      retire(UpdateOp::RetireParticle,bodies_[i]);
    }
    for (auto claim : fields_) {
      work.charge(1);
      if (field_indexes[claim.record]<0) retire(UpdateOp::RetireField,claim);
    }
    using Contribution=field::LiveRefreshContribution;
    auto nodes=table<field::LiveRefreshNode>(domain,work,F);
    auto contributions=table<Contribution>(domain,work,spec.contribution_count);
    auto frames=table<field::LiveRefreshFrame>(domain,work,spec.frame_count);
    auto frame_fields=table<std::size_t>(domain,work,spec.frame_count ? P : 0);
    if (spec.frame_count) {
      frame_fields.resize(P,F);
      for (std::size_t i=0;i<spec.frame_count;++i) {
        work.charge(1);
        const auto &frame=spec.frames[i];
        frame_fields.at(spec.contributions[frame.contribution].occurrence.command)=frame.member_node;
      }
    }
    auto cursors=table<std::size_t>(domain,work,F);
    for (std::size_t i=0;i<F;++i) {
      auto node=spec.nodes[i];
      node.field=next_fields[i];
      node.field_command=field_refs[i].command;
      node.comparison=std::uint64_t(addresses[i])+1;
      cursors.push_back(node.cohort_begin);
      nodes.push_back(node);
    }
    contributions.resize(spec.contribution_count);
    const auto append=[&](std::size_t field,const Contribution &row,std::size_t body) {
      work.charge(sizeof(Contribution));
      const auto &node=nodes.at(field);
      auto &cursor=cursors[field];
      require_mapping(cursor<node.cohort_begin+node.cohort_count);
      if (spec.frame_count && frame_fields.at(body)==field)
        frames.push_back({field,cursor});
      contributions[cursor++]=row;
    };
    // The native ledger retains unedited rows in their original order.
    // New participation for this entry follows those survivors.
    std::uint64_t position=0;
    for (std::size_t i=0;i<s.live.edges;++i) {
      work.charge(1);
      const auto &edge=s.edges[i];
      if (!old_selected[edge.first.record]) {
        const auto field=field_indexes[edge.second.record];
        require_mapping(field>=0);
        const auto body=spec.frame_count ? old_body_indexes[edge.first.record] : 0;
        append(field,{UpdateRef::existing(edge.first),{generation_,i,edge.ordinal},-1},body);
        ++position;
      } else {
        field::UpdateCommand command;
        command.operation=UpdateOp::RemoveParticipation;
        command.row=i;
        command.generation=generation_;
        command.ordinal=edge.ordinal;
        commands.push_back(command);
      }
    }
    for (std::size_t i=first_edge;i<plan.commands().size();++i) {
      work.charge(1);
      auto command=plan.commands()[i];
      const auto body=std::size_t(command.first.command),field=std::size_t(command.second.command)-P;
      require_mapping(command.operation==UpdateOp::InsertParticipation);
      if (plan.occurrences()[body].occurrence.entry!=request.entry) continue;
      command.first=body_refs[body];
      command.second=field_refs[field];
      command.position=position++;
      append(field,{command.first,{},int(commands.size())},body);
      commands.push_back(command);
    }
    require_mapping(position==spec.contribution_count && frames.size()==spec.frame_count);
    for (std::size_t i=0;i<F;++i)
      require_mapping(cursors[i]==nodes[i].cohort_begin+nodes[i].cohort_count);
    if (!capacity(field::Budget::Batch,commands.size())) return out;

    auto focus=table<UpdateRef>(domain,work,plan.focus().size());
    for (auto ref : plan.focus()) focus.push_back(field_refs.at(std::size_t(ref.command)-P));
    auto organizers=table<field::LiveRefreshOrganizer>(domain,work,spec.organizer_count);
    for (std::size_t i=0;i<spec.organizer_count;++i) {
      auto row=spec.organizers[i];
      row.particle=body_refs.at(row.particle.command);
      organizers.push_back(row);
    }
    auto recipients=table<field::LiveRefreshRecipient>(domain,work,spec.recipient_count);
    for (std::size_t i=0;i<spec.recipient_count;++i) {
      auto row=spec.recipients[i];
      row.particle=body_refs.at(row.particle.command);
      row.source=body_refs.at(row.source.command);
      recipients.push_back(row);
    }
    const UpdateRef empty_focus{};
    const field::LiveRefreshSpec hierarchy{nodes.data(),nodes.size(),nullptr,0,
        contributions.data(),contributions.size(),false,organizers.data(),organizers.size(),
        frames.data(),frames.size(),recipients.data(),recipients.size()};
    DormantOffsets retiring(std::less<>{},dormant_offsets_.get_allocator());
    auto reopening=table<std::size_t>(domain,work,s.capacity.composed_objects() ? groups.size() : 0);
    auto restored=table<field::ScopedStart>(domain,work,s.capacity.composed_objects() ? groups.size() : 0);
    restored.resize(s.capacity.composed_objects() ? groups.size() : 0);
    const auto geometry_readback=stage_composed_geometry(request.entry,plan,body_refs,
        restored,retiring,reopening,work);
    out.preparation=work.result();
    out.preparation_ms=std::chrono::duration<double,std::milli>(Clock::now()-started).count();
    if (!geometry_readback) {
      out.publication.status=UpdateStatus::InvalidNumerics;
      return out;
    }
    const auto tick=s.completed_ticks;
    const auto placed = std::any_of(restored.begin(),restored.end(),[](const auto &start) {
      return start.kind != field::ScopedStartKind::Ordinary;
    });
    committing=true;
    out.publication=harness().stage_current_admission(generation_,commands.data(),commands.size(),
        intrinsics.data(),intrinsics.size(),hierarchy,request.placement_work,1,
        request.hierarchy_work,true,false,focus.empty()?&empty_focus:focus.data(),focus.size(),
        anchors.empty()?nullptr:anchors.data(),anchors.size(),
        groups.empty()?nullptr:groups.data(),groups.size(),nullptr,true,
        weights.empty()?nullptr:weights.data(),placed?restored.data():nullptr);
    out.publication.readback_bytes+=*geometry_readback;
    out.publication.synchronizations+=*geometry_readback!=0;
    if (out.publication.status==UpdateStatus::Ok) {
      require_mapping(s.failure_point!=7 && s.completed_ticks==tick &&
                      s.generation==out.publication.generation);
      const auto publish=[&](const auto &refs,auto &claims,const auto &headers) {
        for (std::size_t i=0;i<refs.size();++i) {
          const auto command=refs[i].command;
          if (command>=0) {
            claims[i]=s.resolved.at(command);
            require_mapping(claims[i].address==commands[command].address);
          }
          require_mapping(claims[i].context && claims[i].incarnation &&
                          field::detail::same_handle(claims[i],headers.at(claims[i].record)));
        }
      };
      publish(body_refs,next_bodies,s.particle_headers);
      publish(field_refs,next_fields,s.field_headers);
      for (std::size_t i=0;i<P;++i)
        require_mapping(s.source_masses[next_bodies[i].record]==*plan.commands()[i].exact_mass);
      bodies_.swap(next_bodies);
      fields_.swap(next_fields);
      occurrences_.swap(plan.occurrences_);
      field_sources_.swap(plan.fields_);
      source_.swap(next);
      for (const auto index : reopening) dormant_offsets_.erase(index);
      for (const auto &row : retiring) dormant_offsets_.erase(row.first);
      dormant_offsets_.merge(retiring);
      generation_=out.publication.generation;
      require_mapping(ready());
    }
    if (!harness().ready()) phase_=PreparedOwnerPhase::Failed;
  } catch (const PreparationStop &stop) {
    out.preparation=stop.result;
  } catch (const ReservationStop &) {
    if (committing) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; throw; }
    out.publication.status=UpdateStatus::CapacityExhausted;
    out.preparation=work.result();
  } catch (const std::bad_alloc &) {
    if (committing) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; throw; }
    out.publication.status=UpdateStatus::CapacityExhausted;
    out.preparation=work.result();
  } catch (const warm::Error &) {
    if (committing) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; throw; }
    out.preparation=work.result();
  } catch (...) {
    if (committing) { harness().ready_=false; phase_=PreparedOwnerPhase::Failed; }
    throw;
  }
  return out;
}
}
