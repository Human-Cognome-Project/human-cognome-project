#pragma once

#include "comparison.h"
#include <algorithm>
#include <optional>
#include <set>

namespace comparison {
struct Field {
  std::string key;
  std::optional<Id> organizer;
  std::vector<Source> sources;
  std::set<Id> contextual;
  float span{};
};
struct Reading {
  std::size_t field;
  Count weight;
  bool self{}, contextual{};
};

inline Id child(Id id, const warm::Parent &edge) {
  id.path.push_back(edge.ordinal);
  return id;
}

// Admission-only specialization for the bounded comparisons. Walk the actual
// pins, including unlisted ordinals. The stack dies before kernel execution.
struct Uncovered : std::runtime_error {
  Uncovered():std::runtime_error("uncovered parcel") {}
};
struct Shape {
  const Input &input;
  std::vector<Count> entries;
  std::map<Id,Count> masses;
  std::map<Id,const warm::Tool *> branches;
  std::vector<int> widths;
  std::vector<Field> fields;
  std::map<Id,std::vector<Reading>> reads;
  std::map<Id,int> mixed_targets;
  std::size_t parcels{}, unlisted{};

  int lane(const Id &id) const {
    const auto at=std::find(entries.begin(),entries.end(),id.entry);
    require(at!=entries.end(),"unknown lane");
    return int(at-entries.begin());
  }

  // Optional single-occurrence probe. Preserve latent shares even
  // when a different occurrence is the only opener of their field.
  struct Empty {};
  Shape(const Input &in,Empty):input(in) {}
  explicit Shape(const Input &in,std::set<std::string> *opened=nullptr,
                 const decltype(warm::Bundle::tools) *shared=nullptr) : input(in) {
    const auto &b=in.bundle;
    require(b.recipe_version==3 && b.contacts.size()==in.spans.size(),"comparison profile");
    using Key=warm::ObjectKey;
    std::map<Key,const warm::Tool *> pins;
    for (const auto &t:shared ? *shared : b.tools) pins.emplace(t.ref.object,&t);
    auto resolve = [&](const warm::ToolRef &ref) {
      auto t=pins.at(ref.object);
      require(t->ref==ref,"stale pin");
      return t;
    };
    std::map<Key,std::set<Key>> closure;
    auto groups = [&](auto &&visit,const warm::Tool &t) -> const std::set<Key> & {
      auto [it,fresh]=closure.try_emplace(t.ref.object);
      if (fresh) for (const auto &ref:t.member_of) {
        it->second.insert(ref.object);
        const auto &above=visit(visit,*resolve(ref));
        it->second.insert(above.begin(),above.end());
      }
      return it->second;
    };
    std::vector<int> levels;
    for (const auto &node:b.nodes)
      levels.push_back(node.role==warm::ScaleRole::Root || node.role==warm::ScaleRole::PrimaryStep
          ? int(levels.size()) : levels.at(node.parent));
    std::map<Id,const warm::StructuralOccurrence *> listed;
    for (const auto &row:b.structural_occurrences) listed.emplace(row.id,&row);
    for (const auto &use:b.selections) {
      entries.push_back(use.entry);
      if (use.exposure==warm::Exposure::Aggregate) masses[{use.entry,{}}]=0;
      else for (const auto &id:use.parts) masses[id]=0;
    }

    // A declaration opens only with represented mass at its own level.
    // For membership the receiver of a parcel is always its finest cover.
    struct Node { Id id; const warm::Tool *tool; int level; };
    std::vector<Node> path;
    std::map<Id,std::vector<Source>> local;
    enum Kind { Definition, Ordinal, Membership };
    using Role=std::pair<Kind,Key>;
    using Slice=std::tuple<Id,unsigned,int>;
    std::map<Role,std::map<Slice,Count>> active;
    std::set<Role> declared;
    auto parcel = [&](Count mass,bool bind) {
      std::map<int,Id> cover;
      std::optional<Id> finest;
      for (const auto &n:path) if (masses.count(n.id)) {
        cover[n.level]=n.id;
        finest=n.id;
      }
      if (!finest) throw Uncovered();
      std::set<Role> credited;
      for (std::size_t i=path.size();i--;) {
        const auto &id=path[i].id;
        const auto *t=path[i].tool;
        const auto level=path[i].level;
        const bool exposed=masses.count(id);
        const Id &owner=exposed ? cover.at(level) : *finest;
        const bool primary=exposed && owner==id;
        auto apply = [&](Kind kind,const Key &key,bool open,const Id &source,unsigned ordinal=0) {
          Role role{kind,key};
          if (!bind) {
            if (open) {
              active.try_emplace(role);
              if (opened) declared.insert(role);
            }
          } else if ((opened || active.count(role)) && credited.insert(role).second) {
            active[role][{source,ordinal,b.contacts.empty() ? 0 : level}]+=mass;
          }
        };
        apply(Definition,t->ref.object,primary,owner);
        if (i+1<path.size()) {
          const auto &part=path[i+1];
          apply(Ordinal,part.tool->ref.object,primary && masses.count(part.id),
                owner,part.id.path.back());
        }
        for (const auto &key:groups(groups,*t)) apply(Membership,key,primary,*finest);
      }
    };
    auto walk = [&](auto &&visit,const Id &id,const warm::Tool *t,int level,
                    std::optional<Id> parent,bool bind) -> void {
      if (listed.count(id)) {
        const auto &row=*listed.at(id);
        require(row.definition==t->ref.object,"ordinal pin");
        level=levels.at(row.node);
      } else if (!bind) ++unlisted;
      path.push_back({id,t,level});
      if (masses.count(id)) {
        if (!bind) {
          require(listed.count(id) && t->mass,"invalid active path");
          for (std::size_t i=1;i<path.size();++i)
            if (path[i-1].level!=path[i].level && !masses.count(path[i-1].id))
              throw Uncovered();
          masses.at(id)=*t->mass;
          if (parent) local[*parent].emplace_back(id,id.path.back(),*t->mass);
          for (const auto &n:path) {
            branches.emplace(n.id,n.tool);
            if (!n.id.path.empty()) {
              widths.resize(std::max(widths.size(),n.id.path.size()));
              auto &width=widths[n.id.path.size()-1];
              width=std::max(width,int(n.id.path.back()+1));
            }
          }
        }
        parent=id;
      }
      if (t->parents.empty()) {
        if (!bind) ++parcels;
        parcel(*t->mass,bind);
      }
      for (const auto &edge:t->parents) {
        auto *part=resolve(edge.target);
        require(*part->mass==edge.contribution,"nonintegral parcel");
        visit(visit,child(id,edge),part,level,parent,bind);
      }
      path.pop_back();
    };
    for (bool bind:{false,true}) for (auto entry:entries) {
      Id root{entry,{}};
      walk(walk,root,pins.at(listed.at(root)->definition),0,{},bind);
    }

    std::map<Id,std::set<int>> partial;
    auto append = [&](Field f,const std::map<Slice,Count> &slices) {
      std::map<Id,Count> totals;
      for (const auto &[slice,n]:slices) {
        const auto &[id,ordinal,level]=slice;
        f.sources.emplace_back(id,ordinal,n);
        totals[id]+=n;
      }
      if (f.organizer) reads[*f.organizer].push_back({fields.size(),masses.at(*f.organizer),true});
      for (const auto &id:f.contextual)
        reads[id].push_back({fields.size(),masses.at(id),false,true});
      if (b.contacts.empty()) {
        for (const auto &[id,ordinal,n]:f.sources) reads[id].push_back({fields.size(),n});
      } else {
        if (slices.empty()) for (const auto &[id,ordinal,n]:f.sources) totals[id]+=n;
        for (const auto &[id,n]:totals) reads[id].push_back({fields.size(),n});
        for (const auto &[slice,n]:slices) {
          const auto &[id,ordinal,level]=slice;
          if (totals.at(id)<masses.at(id)) partial[id].insert(level);
        }
      }
      fields.push_back(std::move(f));
    };
    for (Kind kind:{Definition,Ordinal,Membership}) {
      for (const auto &[role,slices]:active) if (role.first==kind) {
        Field f;
        using K=warm::FieldKind;
        f.key=identity(kind==Definition ? K::SiblingDefinition :
                       kind==Ordinal ? K::ParentValue : K::Membership,warm::key(role.second));
        if (opened && declared.count(role)) opened->insert(f.key);
        if (kind==Membership) for (const auto &member:local) {
          const auto &id=member.first;
          if (!groups(groups,*branches.at(id)).count(role.second)) continue;
          if (std::none_of(slices.begin(),slices.end(),[&](const auto &row) {
                return std::get<0>(row.first)==id;
              })) f.contextual.insert(id);
        }
        append(std::move(f),slices);
      }
      if (kind==Ordinal) for (const auto &[id,members]:local)
        append({identity(warm::FieldKind::ParentValue,warm::key(branches.at(id)->ref.object),{},name(id)),id,members,{}},{});
    }
    for (std::size_t i=0;i<b.contacts.size();++i) {
      const auto &[a,c]=b.contacts[i];
      append({pair_key(a,c),{},{{a,0,masses.at(a)},{c,1,masses.at(c)}},
              {},in.spans[i]}, {});
    }
    for (const auto &[id,m]:masses) {
      require(m && !reads.at(id).empty(),"missing receiver");
      if (!b.contacts.empty()) {
        int targets=1+int(partial[id].size());
        for (const auto &row:reads.at(id)) targets+=!row.self && row.weight==m;
        mixed_targets[id]=targets;
      }
    }
  }
};
}  // namespace comparison
