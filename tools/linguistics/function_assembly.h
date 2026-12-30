#pragma once
// Native read-back of the isolated seed. Expected paths and weights are
// test oracles only. Assembly follows Cold parents and memberships by ID.
#include "warm/shared_manager.h"
#include "bindings.h"
#include "json.hpp"

#include <fstream>
#include <iostream>

using namespace warm;
using namespace comparison;
using Json = nlohmann::json;
using Address = std::string;
using Addresses = std::vector<Address>;

inline ObjectKey object(const Address &a) {
  return {{}, codec::decode_token_id(a).value()};
}
inline Address address(const ToolRef &ref) { return address_text(ref.object.address); }

struct Assembly {
  ColdReader core, ling;
  Uuid owner = new_uuid(), actor = new_uuid(), epoch = new_uuid();
  Toolbox store;
  SharedManager manager;
  std::map<Address, Tool> tools;
  std::set<Address> visiting;

  Assembly(const Address &c, const Address &l, const Address &w)
      : core(c), ling(l), store(w, {actor, owner, WriterRole::Manager}),
        manager(store, {object("00"), object("02")}, [&](const ObjectKey &o) {
          return (contains(object("00"), o) ? core : ling).read(o.address);
        }) {
    require(core.read_only() && ling.read_only(), "writable source");
  }

  const Tool &follow(const Address &id) {
    if (tools.count(id)) return tools.at(id);
    require(visiting.insert(id).second, "cyclic Cold dependency");
    auto key=object(id);
    auto record=manager.read(key);
    require(record.has_value(), "missing public input " + id);
    Tool t{{key, new_uuid()}, epoch, "cold-function-trial", std::nullopt,
           record->mass, {}, {}, actor};
    if (record->notation) t.notation.emplace(record->notation->c_str());
    for (const auto &p:record->parents) {
      auto &part=follow(address_text(p.address));
      t.parents.push_back({part.ref, p.ordinal, p.stored_mass, part.mass.value()});
    }
    for (const auto &g:record->member_of)
      t.member_of.push_back(follow(address_text(g)).ref);
    visiting.erase(id);
    return tools.emplace(id, std::move(t)).first->second;
  }

  Input assemble(const Addresses &roots) {
    Input input;
    auto &b=input.bundle;
    b.ref={new_uuid(), new_uuid()};
    b.owner=owner;
    b.creator=actor;
    b.recipe_version=3;
    b.nodes.push_back({-1, ScaleRole::Root, 1});
    // Retain every ordinal, even when two paths share a tool.
    auto visit=[&](auto &&self, Id id, const Tool &tool)->void {
      b.structural_occurrences.push_back({id, tool.ref.object, 0});
      for (auto &edge:tool.parents)
        self(self, child(id, edge), tools.at(address(edge.target)));
    };
    for (const auto &root:roots) {
      Count entry=b.selections.size();
      visit(visit, {entry,{}}, follow(root));
      b.selections.push_back({entry, Exposure::Aggregate, {}});
    }
    for (auto &item:tools) b.tools.push_back(item.second);
    validate(b);
    return input;
  }
};

inline Addresses parents(const Tool &tool) {
  Addresses ids;
  for (auto &edge:tool.parents) ids.push_back(address(edge.target));
  return ids;
}

using Weights = std::map<std::string, std::map<Id,Count>>;

inline Weights inspect(const Shape &s) {
  Weights sources, receivers;
  for (auto &field:s.fields)
    for (auto &[id, ordinal, weight]:field.sources)
      sources[field.key][id]+=weight;
  for (auto &[id, rows]:s.reads)
    for (auto &r:rows)
      if (!r.self && !r.contextual)
        receivers[s.fields.at(r.field).key][id]+=r.weight;
  require(sources==receivers, "source/receiver disagreement");
  return sources;
}

using Parents = decltype(Tool::parents);

inline bool same_input(const Parents &a, const Parents &b) {
  if (a.size()!=b.size()) return false;
  for (size_t i=0;i<a.size();++i)
    if (!(a[i].target==b[i].target) || a[i].ordinal!=b[i].ordinal ||
        a[i].stored_mass!=b[i].stored_mass || a[i].contribution!=b[i].contribution)
      return false;
  return true;
}

// The seed's explicit function directory identifies which memberships
// describe availability. Only the addressed Cold records supply the edges.
inline Parents common_input(const Tool &glyph, const std::map<Address,Tool> &tools,
                            const std::set<Address> &functions) {
  const Tool *first=nullptr;
  size_t count=0;
  for (auto &group:glyph.member_of) {
    if (!functions.count(address(group))) continue;
    auto &role=tools.at(address(group));
    require(role.ref==group && role.mass==glyph.mass && !role.parents.empty(),
            "incomplete function "+address(group));
    if (first && !same_input(first->parents,role.parents))
      throw Error("ambiguous ordered inputs for "+address(glyph.ref)+
                  " via "+address(first->ref)+" and "+address(role.ref));
    if (!first) first=&role;
    ++count;
  }
  require(first,"missing function for "+address(glyph.ref));
  if (count==1) {
    require(glyph.parents.size()==1 && glyph.parents.front().target==first->ref,
            "chosen role disagrees with literal "+address(glyph.ref));
  } else require(glyph.parents.empty(),"additive alternatives "+address(glyph.ref));
  return first->parents;
}

inline std::set<Address> function_directory(const Json &study) {
  std::set<Address> functions;
  for (auto &item:study.at("additions"))
    if (item[0]=="function") functions.insert(item.back());
  return functions;
}
