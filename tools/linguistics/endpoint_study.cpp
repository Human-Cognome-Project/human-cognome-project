// Build an experimental reference from #650's isolated seed. No Cold
// edits and no implicit default function for a presentation.
#include "function_assembly.h"
#include "inventory.h"
#include <cmath>

Inventory inventory(const Input &input) {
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

void publish(Assembly &reader,const Input &input,const std::string &label) {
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

// Each edit is a replacement of one occurrence's disclosure, independent
// of other occurrences using the same pin. An empty list refolds it.
void sequence(Input &input,const Json &edits) {
  std::ofstream live("live"),resume("resume");
  live<<"open\ntick 1\n";
  auto &b=input.bundle;
  size_t index=0;
  for (const auto &edit:edits) {
    auto entry=edit.at("entry").get<Count>();
    auto parts=edit.at("ordinals").get<std::vector<unsigned>>();
    auto &s=b.selections.at(entry);
    if (parts.empty()) {
      s={entry,Exposure::Aggregate,{}};
      live<<"refold "<<entry;
    } else {
      s={entry,Exposure::Parts,{{entry,{}}}};
      live<<"expand "<<entry<<" .";
      for (auto ordinal:parts) {
        s.parts.push_back({entry,{ordinal}});
        live<<" "<<ordinal;
      }
    }
    validate(b);
    inventory(input).save("state-"+std::to_string(++index)+".rows");
    live<<"\ntick 1\nobserve\n";
  }
  require(!edits.empty() && !edits.back().at("ordinals").empty(),"save an expanded study");
  live<<"save expanded.v5\n";
  resume<<"tick 1\n";
  for (auto &s:b.selections) if (s.exposure==Exposure::Parts) {
    live<<"refold "<<s.entry<<"\n";
    resume<<"refold "<<s.entry<<"\n";
    s={s.entry,Exposure::Aggregate,{}};
    inventory(input).save("state-"+std::to_string(++index)+".rows");
  }
  for (auto *stream:{&live,&resume}) {
    *stream<<"tick 1\nquit\n";
    stream->close();
    require(bool(*stream),"write study sequence");
  }
}

int main(int argc,char **argv) try {
  require(argc==7,"expected trial, study, selection, Warm database and both snapshot hashes");
  std::string db="dbname="+std::string(argv[1]), conn="dbname="+std::string(argv[4]);
  auto study=Json::parse(std::ifstream(argv[2]));
  auto request=Json::parse(std::ifstream(argv[3]));
  Addresses symbols;
  if (request.at("presentations")=="inventory") {
    for (auto &row:study.at("roots")) symbols.push_back(row.at("glyph"));
  } else symbols=request.at("presentations").get<Addresses>();
  auto uses=request.at("uses").get<Addresses>();
  auto endpoints=request.at("endpoints").get<Addresses>();
  auto roots=symbols;
  roots.insert(roots.end(),uses.begin(),uses.end());
  roots.insert(roots.end(),endpoints.begin(),endpoints.end());

  Assembly reader(db+"_core",db+"_ling",conn);
  // Follow public dependencies once. Only requested roots allocate
  // selections. The study projects paths after it resolves the symbols.
  Input before;
  auto &base=before.bundle;
  base.ref={new_uuid(),new_uuid()};
  base.owner=reader.owner;
  base.creator=reader.actor;
  base.recipe_version=3;
  for (auto &root:roots) {
    reader.follow(root);
    base.selections.push_back({base.selections.size(),Exposure::Aggregate,{}});
  }
  for (auto &item:reader.tools) base.tools.push_back(item.second);
  double low=request.at("endpoint_units"),high=request.at("symbol_units");
  double diameter=request.at("nibble_diameter");
  require(low>0 && high>low && diameter>0,"invalid profile");
  base.nodes={{-1,ScaleRole::Root,low},{0,ScaleRole::PrimaryStep,high}};
  for (size_t i=0;i<roots.size();++i)
    base.structural_occurrences.push_back({{i,{}},object(roots[i]),i<symbols.size()+uses.size()?1:0});

  // Project the boundary of the linguistic object from its role pins.
  // Give this study a distinct revision, preserving all memberships.
  // The original Cold literal and the five selected uses stay intact.
  auto functions=function_directory(study);
  std::map<Address,std::set<Address>> expected;
  for (auto &row:study.at("roots"))
    expected.emplace(row.at("glyph"),row.at("roles").get<std::set<Address>>());
  auto projected=reader.tools;
  for (const auto &id:std::set<Address>(symbols.begin(),symbols.end())) {
    auto &glyph=projected.at(id);
    std::set<Address> available;
    for (auto &ref:glyph.member_of)
      if (functions.count(address(ref))) available.insert(address(ref));
    require(available==expected.at(id),"incomplete role inventory "+id);
    glyph.parents=common_input(glyph,reader.tools,functions);
    glyph.ref.revision=new_uuid();
    glyph.recipe="function-symbol-boundary";
    if (!request.contains("edits")) for (auto &edge:glyph.parents)
      std::cout<<"study "<<id<<" ["<<edge.ordinal<<"] "<<address(edge.target)
               <<" mass="<<edge.contribution<<"\n";
  }
  // Same physical envelope in both arms, including the baseline glyphs
  // whose structural path is missing. No live position is supplied.
  Spans spans{diameter*low,projected,{}};
  std::map<ObjectKey,int> placed;
  auto place=[&](Bundle &recipe,const ObjectKey &key,int node) {
    auto [found,fresh]=placed.emplace(key,node);
    require(found->second==node,"incompatible geometry scales for one definition");
    if (!fresh) return;
    auto &tool=projected.at(address_text(key.address));
    auto r=spans.radius(tool)/recipe.nodes.at(node).units.value();
    require(r>0 && std::isfinite(r) && float(r)==r,"unrepresentable local span");
    recipe.geometry.push_back({key,{},{{{},r}}});
  };
  for (auto &row:base.structural_occurrences) place(base,row.definition,row.node);
  validate(base);
  auto after=before;
  auto &b=after.bundle;
  b.ref={new_uuid(),new_uuid()};
  for (auto &tool:b.tools) tool=projected.at(address(tool.ref));
  for (Count i=0;i<symbols.size();++i) {
    auto &symbol=projected.at(symbols[i]);
    for (auto &edge:symbol.parents) {
      place(b,edge.target.object,0);
      b.structural_occurrences.push_back({child({i,{}},edge),edge.target.object,0});
    }
  }
  validate(b);
  Administrator(conn).configure({
    {object("00"),BindingKind::Shared,reader.epoch,new_uuid(),"trial-core",argv[5],{reader.actor}},
    {object("02"),BindingKind::Shared,reader.epoch,new_uuid(),"trial-ling",argv[6],{reader.actor}}
  },Administrator::Setup::Fresh);
  if (!request.contains("edits")) publish(reader,before,"before");
  publish(reader,after,"after");
  if (request.contains("edits")) {
    sequence(after,request.at("edits"));
    return 0;
  }
  std::ofstream commands("live");
  commands<<"open\ntick 1\n";
  for (Count i=0;i<symbols.size();++i) {
    auto &s=b.selections.at(i);
    s.exposure=Exposure::Parts;
    s.parts.push_back({i,{}});
    commands<<"expand "<<i<<" .";
    for (auto &edge:projected.at(symbols[i]).parents) {
      s.parts.push_back(child({i,{}},edge));
      commands<<" "<<edge.ordinal;
    }
    validate(b);
    inventory(after).save("open-"+std::to_string(i)+".rows");
    commands<<"\ntick 1\nobserve\n";
    if (i+1==symbols.size()) commands<<"save expanded.v5\n";
    commands<<"refold "<<i<<"\ntick 1\n";
    s={i,Exposure::Aggregate,{}};
  }
  commands<<"quit\n";
  commands.close();
  require(bool(commands),"write commands");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"endpoint study: "<<e.what()<<"\n";
  return 1;
}
