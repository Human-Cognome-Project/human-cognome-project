#pragma once
#include "function_assembly.h"
#include "inventory.h"
#include <cmath>

inline Inventory inventory(const Input &input) {
  Shape s(input);
  inspect(s);
  Inventory rows;
  for (auto &f:s.fields) {
    rows.fields.insert(f.key);
    for (auto &[id,ordinal,n]:f.sources) rows.sources.emplace(f.key,id,ordinal,n);
  }
  for (auto &[id,reads]:s.reads) for (auto &r:reads)
    rows.reads.emplace(s.fields.at(r.field).key,id,r.self,r.contextual,r.weight,s.masses.at(id));
  return rows;
}

// The study supplies the physical scale of a terminal constituent.
// Place ordered spans consecutively and enclose them about the mass centre.
// Work in base units until emitting the object's own local radius.
struct Spans {
  double floor_diameter;
  const std::map<Address,Tool> &tools;
  std::map<Address,double> cache;

  double radius(const Tool &tool) {
    const auto id=address(tool.ref);
    if (cache.count(id)) return cache.at(id);
    double end=0, moment=0;
    for (auto &edge:tool.parents) {
      auto r=radius(tools.at(address(edge.target)));
      moment+=edge.contribution*(end+r);
      end+=2*r;
    }
    if (tool.parents.empty()) {
      require(tool.mass.value()==1,"missing structural span "+id);
      return cache[id]=floor_diameter/2;
    }
    double centre=moment/tool.mass.value();
    return cache[id]=std::max(centre,end-centre);
  }
};

inline void publish(Assembly &reader,const Input &input,const std::string &label) {
  auto expected=inventory(input);
  expected.save(label+".rows");
  auto ticket=reader.manager.publish(input.bundle);
  auto consumer=new_uuid();
  auto pinned=reader.manager.acquire(ticket,consumer);
  reader.manager.release(ticket,consumer);
  // Acquire independently reconstructs children and both membership lists.
  std::map<Address,const Tool *> supplied;
  for (auto &t:input.bundle.tools) supplied.emplace(address(t.ref),&t);
  for (auto &t:pinned.bundle.tools) {
    auto &original=*supplied.at(address(t.ref));
    require(t.ref==original.ref && tool_body(t)==tool_body(original),"changed tool pin");
  }
  std::cout<<label<<" acquired roots="<<pinned.bundle.selections.size()
           <<" paths="<<pinned.bundle.structural_occurrences.size()
           <<" tools="<<pinned.bundle.tools.size()<<" geometry="<<pinned.bundle.geometry.size()
           <<" children="<<pinned.lists.children.size()
           <<" memberships="<<pinned.lists.members.size()<<" fields="<<expected.fields.size()
           <<" sources="<<expected.sources.size()<<" reads="<<expected.reads.size()<<"\n";
  Input actual{std::move(pinned.bundle),{},{}};
  inventory(actual).save(label+".acquired");
  auto ref=ticket.ref();
  std::ofstream context(label+".context");
  context<<Json{{"instance",std::string(reader.owner.str())},{"composed_recipe",{
    {"selection",std::string(ref.selection.str())},{"revision",std::string(ref.revision.str())}}}}<<'\n';
  context.close();
  require(bool(context),"write context");
}
