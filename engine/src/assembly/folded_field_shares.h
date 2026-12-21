#pragma once

#include "assembly/active_assembly.h"
#include "assembly/preparation_work.h"
#include <map>
#include <tuple>

namespace assembly::detail {

// An ordinal without a structural occurrence is still a complete pinned
// construction. Summarize it at the containing binding, without creating
// paths, bodies, or primary uses. Both callers supply an existing field set.
class FoldedFieldShares {
 public:
  using Key=std::tuple<GroupKind,std::size_t,FieldUse,std::uint32_t>;
  template<class K,class V,class Less=std::less<K>>
  using Table=std::map<K,V,Less,ReservationAllocator<std::pair<const K,V>>>;
  using Shares=Table<Key,std::uint64_t>;

  FoldedFieldShares(const ActiveAssembly &source,PreparationWork &work,ReservationDomain *domain)
      : source_(source), work_(work), domain_(domain),
        pins_(PinLess{work},domain_allocator<decltype(pins_)>()),
        cache_(domain_allocator<decltype(cache_)>()),
        stack_(ReservationAllocator<Frame>(domain)),
        pending_(ReservationAllocator<std::size_t>(domain)),
        visited_(ReservationAllocator<std::size_t>(domain)) {}

  const warm::ObjectKey &object(std::size_t i) const {
    return source_.shared_recipe().tools.at(i).ref.object;
  }

  // Warm validation guarantees an acyclic construction with one revision
  // per object. Visit repeated subgraphs once per level. Each incoming
  // ordinal still adds its own copy of the child's exact shares.
  template<class Eligible>
  const Shares &get(const warm::ToolRef &root,int level,const Eligible &eligible) {
    const auto &tools=source_.shared_recipe().tools;
    if (pins_.empty()) {
      work_.elements(tools.size(),sizeof(std::size_t));
      visited_.resize(tools.size());
      for (std::size_t i=0;i<tools.size();++i)
        pins_.emplace(&tools[i].ref.object,i);
    }
    const auto start=index(root);
    const auto cached=cache_.find({start,level});
    if (cached!=cache_.end()) return cached->second;
    stack_.push_back({start,0});
    while (!stack_.empty()) {
      work_.charge(1);
      auto &frame=stack_.back();
      const auto id=frame.tool;
      const auto &tool=tools[id];
      const auto [at,inserted]=cache_.try_emplace({id,level},domain_allocator<Shares>());
      auto &rows=at->second;
      if (inserted) {
        const auto use=source_.composed_definition_use(tool.ref,level,&work_);
        if (eligible(GroupKind::SiblingDefinition,tool.ref.object,use))
          rows.emplace(Key{GroupKind::SiblingDefinition,id,use,0},*tool.mass);
        // A diamond in member_of still credits this whole only once.
        const auto stamp=cache_.size();
        pending_.push_back(id);
        while (!pending_.empty()) {
          const auto member=pending_.back();
          pending_.pop_back();
          for (const auto &group : tools[member].member_of) {
            const auto target=index(group);
            if (visited_[target]==stamp) continue;
            visited_[target]=stamp;
            pending_.push_back(target);
            if (eligible(GroupKind::Membership,group.object,FieldUse::Ordinary))
              rows.emplace(Key{GroupKind::Membership,target,FieldUse::Ordinary,0},*tool.mass);
          }
        }
      }
      if (frame.next==tool.parents.size()) {
        stack_.pop_back();
        continue;
      }
      const auto &edge=tool.parents[frame.next];
      const auto child=index(edge.target);
      const auto found=cache_.find({child,level});
      if (found==cache_.end()) {
        stack_.push_back({child,0});
        continue;
      }
      ++frame.next;
      const auto role=source_.composed_parent_use(tool.ref,level,edge.ordinal,&work_);
      const auto kind=composed_field_kind(GroupKind::ParentValue,role.value_or(FieldUse::Ordinary));
      if (role && eligible(kind,edge.target.object,*role))
        rows[Key{kind,child,*role,edge.ordinal}]+=edge.contribution;
      for (const auto &[key,mass] : found->second) {
        work_.charge(1);
        const auto &[child_kind,target,use,ordinal]=key;
        (void)ordinal;
        if (role && child_kind==kind && target==child && use==*role) continue;
        auto &value=rows[key];
        // A membership on this whole already covers every descendant.
        if (child_kind==GroupKind::Membership && value==*tool.mass) continue;
        if (mass>*tool.mass-value) throw warm::Error("overlapping folded shares");
        value+=mass;
      }
    }
    return cache_.at({start,level});
  }

 private:
  struct PinLess {
    PreparationWork &work;
    bool operator()(const warm::ObjectKey *a,const warm::ObjectKey *b) const {
      work.copy_key(*a); work.copy_key(*b);
      return *a<*b;
    }
  };
  struct Frame { std::size_t tool,next; };
  template<class T> typename T::allocator_type domain_allocator() const {
    return ReservationAllocator<typename T::value_type>(domain_);
  }
  std::size_t index(const warm::ToolRef &pin) {
    work_.charge(1);
    const auto id=pins_.at(&pin.object);
    if (!work_.equal(source_.shared_recipe().tools[id].ref,pin))
      throw warm::Error("folded pin revision mismatch");
    return id;
  }
  const ActiveAssembly &source_;
  PreparationWork &work_;
  ReservationDomain *domain_;
  Table<const warm::ObjectKey *,std::size_t,PinLess> pins_;
  Table<std::pair<std::size_t,int>,Shares> cache_;
  ReservedVector<Frame> stack_;
  ReservedVector<std::size_t> pending_,visited_;
};

}  // namespace assembly::detail
