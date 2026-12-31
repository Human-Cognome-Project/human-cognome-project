// One disposable Warm publication from the literal #658 Cold constructions.
// Each construction edge expands one primary step in this simple-object test.
#include "study_publication.h"

namespace {
void levels(Assembly &reader, Input &input) {
  auto &b=input.bundle;
  Spans spans{1,reader.tools,{}};
  std::map<Address,int> depth;
  auto visit=[&](auto &&self,const Tool &tool)->int {
    const auto id=address(tool.ref);
    if (depth.count(id)) return depth.at(id);
    int level=0;
    for (auto &edge:tool.parents) {
      int next=self(self,reader.tools.at(address(edge.target)))+1;
      require(!level || next==level,"unequal child levels in simple object "+id);
      level=next;
    }
    if (int(b.nodes.size())==level)
      b.nodes.push_back({level-1,ScaleRole::PrimaryStep,2*b.nodes.back().units.value()});
    const double units=b.nodes.at(level).units.value();
    const double radius=spans.radius(tool)/units;
    b.geometry.push_back({tool.ref.object,{},{{{},radius}}});
    return depth[id]=level;
  };
  for (auto &o:b.structural_occurrences)
    o.node=visit(visit,reader.tools.at(address_text(o.definition.address)));
  validate(b);
}

// Emit one independent relationship inventory per edit. Tick after every
// root has disclosed the next layer, with all ancestors still exposed.
void sequence(Input input) {
  auto &b=input.bundle;
  std::ofstream commands("live");
  commands<<"open\ntick 1\n";
  int state=0;
  for (size_t depth=1;depth<b.nodes.size();++depth) {
    for (auto &selection:b.selections) {
      RecipeTable<Id> parts;
      for (auto &o:b.structural_occurrences)
        if (o.id.entry==selection.entry && o.id.path.size()<=depth) parts.push_back(o.id);
      if (parts.size()==selection.parts.size()) continue;
      selection.exposure=Exposure::Parts;
      selection.parts=std::move(parts);
      commands<<"expand "<<selection.entry;
      for (auto &id:selection.parts)
        commands<<" "<<(id.path.empty()?".":name(id).substr(name(id).find('/')+1));
      commands<<"\n";
      validate(b);
      inventory(input).save("state-"+std::to_string(++state)+".rows");
    }
    commands<<"tick 1\n";
  }
  commands<<"quit\n";
  commands.close();
  require(bool(commands),"write primary commands");
}
} // namespace

int main(int argc,char **argv) try {
  require(argc==6,"expected isolated trial, study, Warm database and both fingerprints");
  auto study=Json::parse(std::ifstream(argv[2]));
  std::map<std::string,Json> catalogue;
  for (auto &row:study.at("roots")) catalogue.emplace(row.at("key"),row);
  Addresses roots;
  for (auto key:{"linguistics:en:0037","linguistics:fr:0037","linguistics:fa:06F7","linguistics:en:0033"})
    roots.push_back(catalogue.at(key).at("glyph"));

  std::string cold="dbname="+std::string(argv[1]), warm_db="dbname="+std::string(argv[3]);
  Assembly reader(cold+"_core",cold+"_ling",warm_db);
  auto input=reader.assemble(roots);
  levels(reader,input);
  Administrator(warm_db).configure({
    {object("00"),BindingKind::Shared,reader.epoch,new_uuid(),"trial-core",argv[4],{reader.actor}},
    {object("02"),BindingKind::Shared,reader.epoch,new_uuid(),"trial-ling",argv[5],{reader.actor}}
  },Administrator::Setup::Fresh);
  publish(reader,input,"primary");
  sequence(std::move(input));
} catch (const std::exception &e) {
  std::cerr<<"primary study: "<<e.what()<<"\n";
  return 1;
}
