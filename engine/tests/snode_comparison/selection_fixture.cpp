// Producer for the isolated two-revision mechanical fixture. No live
// commands or solver state. Each run needs its own empty v3 test store.
#include "shared_manager.h"
#include "json.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>

using namespace warm;
using Json=nlohmann::json;
ObjectKey object(const std::string &address) {
  return {{},codec::decode_token_id(address).value()};
}

int main(int argc,char **argv) try {
  const auto conn=std::getenv("HCP_WARM_TEST_CONNINFO");
  if ((argc!=3 && argc!=4) || !conn || !*conn) throw Error("expected fixture, digest and fresh test store");
  auto data=Json::parse(std::ifstream(argv[1]));
  auto owner=new_uuid(),author=new_uuid(),epoch=new_uuid();
  Bundle b;
  b.ref={new_uuid(),new_uuid()};
  b.owner=owner;
  b.creator=author;
  b.recipe_version=3;
  for (double units:data.at("units")) {
    int parent=int(b.nodes.size())-1;
    b.nodes.push_back({parent,parent<0 ? ScaleRole::Root : ScaleRole::PrimaryStep,units});
  }
  auto &tools=data.at("tools");
  std::map<std::string,std::size_t> ids;
  for (auto &t:tools) {
    auto name=t.at("name").get<std::string>();
    if (!ids.emplace(name,b.tools.size()).second) throw Error("duplicate name");
    auto key=object(t.at("key"));
    b.tools.push_back({{key,new_uuid()},epoch,"mechanical-study",RecipeText(name.c_str()),
                       t.at("mass").get<std::uint64_t>(),{},{},author});
    if (t.contains("radius")) b.geometry.push_back({key,{},{{{},t.at("radius").get<double>()}}});
  }
  for (std::size_t j=0;j<tools.size();++j) {
    auto &t=b.tools[j];
    for (auto &part:tools[j].at("parts")) {
      auto &p=b.tools.at(ids.at(part));
      t.parents.push_back({p.ref,std::uint32_t(t.parents.size()),{},*p.mass});
    }
    for (auto &group:tools[j].at("groups")) t.member_of.push_back(b.tools.at(ids.at(group)).ref);
  }
  auto declare=[&](auto &&visit,OccurrenceId id,std::size_t j)->void {
    if (id.path.size()>=tools.size()) throw Error("cyclic fixture");
    b.structural_occurrences.push_back({id,b.tools[j].ref.object,tools[j].at("node").get<int>()});
    std::uint32_t ordinal=0;
    for (auto &part:tools[j].at("parts")) {
      auto child=id;
      child.path.push_back(ordinal++);
      visit(visit,child,ids.at(part));
    }
  };
  for (auto &root:data.at("roots")) {
    auto id=root.at(0).get<std::uint64_t>();
    declare(declare,{id,{}},ids.at(root.at(1)));
    b.selections.push_back({id,Exposure::Aggregate,{}});
  }
  validate(b);
  Administrator(conn).configure({
    {object("00"),BindingKind::Shared,epoch,new_uuid(),"fixture-core",argv[2],{author}},
    {object("02"),BindingKind::Shared,epoch,new_uuid(),"fixture-empty",argv[2],{author}}
  },Administrator::Setup::Fresh);
  Toolbox store(conn,{author,owner,WriterRole::Manager});
  SharedManager manager(store,{object("00")},[](const ObjectKey &)->std::optional<ColdRecord>{
    throw Error("unexpected Cold request");
  });
  auto ticket=manager.publish(std::move(b));
  auto ref=ticket.ref();
  if (argc==4) {
    // Two immutable views of the very same tools, geometry and pins.
    auto consumer=new_uuid();
    auto original=manager.acquire(ticket,consumer).bundle;
    try {
      std::vector<ToolRef> roots;
      for (auto &root:data.at("roots")) roots.push_back(original.tools.at(ids.at(root.at(1))).ref);
      for (std::string variant:{"same","implicit"}) {
        auto copy=original;
        copy.ref={new_uuid(),new_uuid()};
        copy.tools.clear();
        auto &rows=copy.structural_occurrences;
        auto find=[&](OccurrenceId id) {
          auto it=std::find_if(rows.begin(),rows.end(),[&](auto &o){return o.id==id;});
          if (it==rows.end()) throw Error("missing bracket declaration");
          return it;
        };
        auto hub=find({99,{1}});
        if (variant=="same") hub->node=find({99,{}})->node;
        else rows.erase(hub);
        auto pin=manager.publish_selection(ticket,consumer,std::move(copy),roots).ref();
        std::ofstream file(std::string(argv[3])+"/"+variant+".context");
        file<<Json{{"instance",std::string(owner.str())},{"composed_recipe",{
          {"selection",std::string(pin.selection.str())},{"revision",std::string(pin.revision.str())}}}}<<'\n';
        file.close();
        if (!file) throw Error("cannot write fixture context");
      }
    } catch (...) {
      manager.release(ticket,consumer);
      throw;
    }
    manager.release(ticket,consumer);
  }
  std::cout<<Json{{"instance",std::string(owner.str())},{"composed_recipe",{
    {"selection",std::string(ref.selection.str())},{"revision",std::string(ref.revision.str())}}}}<<'\n';
} catch (const std::exception &e) {
  std::cerr<<"fixture: "<<e.what()<<'\n';
  return 1;
}
