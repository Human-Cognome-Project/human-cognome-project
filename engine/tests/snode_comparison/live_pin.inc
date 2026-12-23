// Explicit snode_cost fixture. Run seed only against a fresh test store.
namespace comparison::cost {
const char *setting(const char *key) {
  auto value=std::getenv(key);
  require(value && *value,"missing private test setting");
  return value;
}

void seed_live() {
  using namespace warm;
  auto conn=setting("HCP_WARM_TEST_CONNINFO");
  auto owner=new_uuid(),author=new_uuid(),epoch=new_uuid();
  auto prefix=letter_fixture::object("00");
  Administrator(conn).configure({{prefix,BindingKind::Shared,epoch,new_uuid(),"retained-core",
    "f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121",{author}},
    {letter_fixture::object("02"),BindingKind::Shared,epoch,new_uuid(),"retained-linguistics",
    "9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296",{author}}});
  Toolbox store(conn,{author,owner,WriterRole::Manager});
  SharedManager manager(store,{prefix},[](const ObjectKey &)->std::optional<ColdRecord>{
    throw Error("unexpected cold read");
  });
  auto b=composed_fixture::separated(owner,author,epoch);
  b.nodes.resize(1);
  b.focal_fields.clear();
  b.structural_occurrences.clear();
  b.selections.clear();
  auto leaf=[&](int number) {
    auto object=letter_fixture::object(letter_fixture::floor_address(number));
    b.tools.push_back({{object,new_uuid()},epoch,"live-cover",{},1,{},{},author});
    b.geometry.push_back({object,{},{{{},0.125}}});
    return object;
  };
  auto isolated=leaf(3010);
  // A repeated higher ordinal. Both uses share one nested definition.
  auto &root=b.tools[0];
  root.mass=6;
  root.parents.push_back({b.tools[2].ref,2,2,2});
  for (Count j:{7,9}) {
    for (auto [path,n]:std::vector<std::pair<OccurrencePath,int>>{
        {{},0},{{0},1},{{0,0},3},{{0,1},4},{{1},2},{{2},2}})
      b.structural_occurrences.push_back({{j,path},b.tools[n].ref.object,0});
    b.selections.push_back({j,Exposure::Aggregate,{}});
  }
  b.selections[0]={7,Exposure::Parts,{{7,{}},{7,{0}},{7,{0,1}}}};
  b.structural_occurrences.push_back({{11,{}},b.tools[3].ref.object,0});
  b.structural_occurrences.push_back({{13,{}},isolated,0});
  for (Count j:{11,13}) b.selections.push_back({j,Exposure::Aggregate,{}});
  auto first=manager.publish(b).ref();
  b.ref={new_uuid(),new_uuid()};
  b.tools.clear(); b.geometry.clear();
  b.structural_occurrences.clear(); b.selections.clear();
  auto late=leaf(3011);
  if (auto mass=std::getenv("HCP_SEED_LATE")) {
    require(std::string(mass)=="255" || std::string(mass)=="256","late seed mass");
    b.tools.at(0).mass=std::stoul(mass);
  }
  b.structural_occurrences.push_back({{17,{}},late,0});
  b.selections.push_back({17,Exposure::Aggregate,{}});
  auto second=manager.publish(std::move(b)).ref();
  std::ofstream file(setting("HCP_COVER_PINS"));
  file<<owner.str()<<' '<<first.selection.str()<<' '<<first.revision.str()<<' '
      <<second.selection.str()<<' '<<second.revision.str()<<std::endl;
  require(bool(file),"fixture context");
}
Input acquire_live(bool late,std::shared_ptr<void> &guard) {
  using namespace warm;
  std::ifstream file(setting("HCP_COVER_PINS"));
  std::string owner,a,b,c,d;
  require(bool(file>>owner>>a>>b>>c>>d),"fixture pins");
  BundleRef ref{Uuid(late ? c : a),Uuid(late ? d : b)};
  auto store=std::make_shared<Toolbox>(setting("HCP_WARM_TEST_CONNINFO"),
      Context{new_uuid(),Uuid(owner),WriterRole::Reader});
  auto manager=std::make_shared<SharedManager>(*store,std::vector<ObjectKey>{letter_fixture::object("00")},
      SharedManager::Source{},std::vector<BundleRef>{ref});
  auto ticket=manager->configured_ticket(ref);
  auto consumer=new_uuid();
  auto [acquired,lease]=viewport::acquire_guarded(
    [&]{return manager->acquire(ticket,consumer);},
    [store,manager,ticket,consumer]{manager->release(ticket,consumer);});
  guard=std::make_shared<viewport::Pin>(std::move(lease));
  Input in;
  in.bundle=std::move(acquired.bundle);
  require(in.bundle.recipe_version==3 && in.bundle.ref.selection==ref.selection &&
          in.bundle.ref.revision==ref.revision && in.bundle.owner==Uuid(owner),"acquired pin");
  if (late) in.pose={{{17,{}},{8,0,0}}};
  else in.pose={{{7,{}},{14,0,0}},{{7,{0}},{16,0,0}},{{7,{0,1}},{19,0,0}},
                {{9,{}},{30,0,0}},{{11,{}},{-3,0,0}},{{13,{}},{80,0,0}}};
  return in;
}

// Materialize the existing V5 writer's detached capture only at save.
// Position payload is entirely the candidate's committed observation.
void save_live(const Input &in,const warm::Bundle &pin,const State &snapshot,const std::string &path) {
  auto original=assembly::ActiveAssembly::assemble(pin,pin.owner,false);
  auto live=original.select_composed(in.bundle.selections);
  viewport::CompletedState state{};
  state.tick=snapshot.tick;
  auto &report=state.report;
  report.frame_anchor={0.,0.,0.};
  report.handle.study=live.study();
  report.numerical_profile=field::NumericalProfile::retained();
  report.prepared.scales.push_back({{nullptr,-1,assembly::ScaleRole::Root},1.});
  report.prepared.capacity=int(snapshot.bodies.size());
  report.particles.resize(3*snapshot.bodies.size());
  for (auto &[id,body]:snapshot.bodies) {
    auto key=id;
    auto &rows=pin.structural_occurrences;
    auto row=std::find_if(rows.begin(),rows.end(),[&](auto &item){return item.id==key;});
    require(row!=rows.end() && !row->node,"save declaration");
    auto tool=std::find_if(pin.tools.begin(),pin.tools.end(),[&](auto &t){return t.ref.object==row->definition;});
    require(tool!=pin.tools.end(),"save origin");
    report.origins.push_back({{live.study(),id},tool->ref,{}});
    assembly::PreparedParticle p{};
    p.occurrence.id=std::string(live.study().str())+"/"+name(id);
    p.occurrence.study_node=0;
    p.occurrence.slot=int(report.prepared.particles.size());
    for (int k=0;k<3;++k) report.particles[k*snapshot.bodies.size()+p.occurrence.slot]=body.xyz[k];
    report.prepared.particles.push_back(std::move(p));
  }
  require(viewport::save_retained_restart(path,state,live.shared_recipe(),pin.ref,1e-6,{},
          viewport::PopulationCheckpoint::Packed,&live)==viewport::CheckpointSave::Saved,"V5 durability");
}
Input restore_live(const Input &pin,const std::string &path) {
  auto saved=viewport::read_retained_restart(path);
  require(saved.composed() && saved.catalogue.selection==pin.bundle.ref.selection &&
          saved.catalogue.revision==pin.bundle.ref.revision && !saved.packed->wide && saved.dt==1e-6,"mixed V5");
  auto restart=viewport::prepare_retained_restart(saved,pin.bundle);
  require(restart.frame==field::FrameAnchor{},"study coordinates");
  Input in=pin;
  in.pose.clear();
  for (auto &use:in.bundle.selections) {
    use={use.entry,warm::Exposure::Aggregate,{}};
    for (auto &row:*saved.packed->disclosed) if (row.id.entry==use.entry) {
      use.exposure=warm::Exposure::Parts;
      use.parts.push_back(row.id);
    }
  }
  for (auto &p:restart.positions) {
    auto &x=p.position;
    require(p.units==1. && in.pose.emplace(p.occurrence,XYZ{float(x[0]),float(x[1]),float(x[2])}).second,
            "restored position");
  }
  std::cout<<"V5 saved_tick="<<saved.tick<<" local_tick=0 rows="<<in.pose.size()<<std::endl;
  return in;
}
} // namespace comparison::cost
