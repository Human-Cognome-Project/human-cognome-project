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
  if (std::getenv("HCP_SEED_MV")) {
    require(std::getenv("HCP_DEMAND"),"extra group requires demand fixture");
    auto group=letter_fixture::object(letter_fixture::floor_address(3007));
    b.tools.push_back({{group,new_uuid()},epoch,"live-cover",{},2,{},{},author});
    for (int j:{3,4}) b.tools.at(j).member_of.push_back(b.tools.back().ref);
  }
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
  bool demand=std::getenv("HCP_DEMAND");
  bool shared=demand || std::getenv("HCP_SHARED_FIELD");
  auto combined=b;
  b.ref={new_uuid(),new_uuid()};
  b.tools.clear(); b.geometry.clear();
  b.structural_occurrences.clear(); b.selections.clear();
  auto late=leaf(3011);
  if (auto mass=std::getenv("HCP_SEED_LATE")) {
    require(std::string(mass)=="255" || std::string(mass)=="256","late seed mass");
    b.tools.at(0).mass=std::stoul(mass);
  }
  if (shared) {
    auto &group=combined.tools.at(6);
    require(group.ref.object==letter_fixture::object(letter_fixture::floor_address(3006)) &&
            b.tools.front().mass==256,"shared fixture");
    b.tools.front().member_of.push_back(group.ref);
    b.tools.push_back(group);
  }
  // The source declaration has its own identity, independent of
  // the occurrence numbers assigned by a running study.
  Count example=demand ? 1 : 17;
  b.structural_occurrences.push_back({{example,{}},late,0});
  b.selections.push_back({example,Exposure::Aggregate,{}});
  auto second=manager.publish(b).ref();
  std::ofstream file(setting("HCP_COVER_PINS"));
  file<<owner.str()<<' '<<first.selection.str()<<' '<<first.revision.str()<<' '
      <<second.selection.str()<<' '<<second.revision.str();
  if (demand) {
    std::ofstream writer(setting("HCP_ROSTER_WRITER"));
    writer<<author.str()<<std::endl;
    require(bool(writer),"fixture writer");
  } else if (shared) {
    // Publish only the public structural union. Live exposure, positions
    // and the decision to use this roster stay with the study.
    combined.ref={new_uuid(),new_uuid()};
    combined.tools.push_back(b.tools.front());
    combined.geometry.push_back(b.geometry.front());
    combined.structural_occurrences.push_back(b.structural_occurrences.front());
    combined.selections.push_back(b.selections.front());
    auto joined=manager.publish(std::move(combined)).ref();
    file<<' '<<joined.selection.str()<<' '<<joined.revision.str();
  }
  file<<std::endl;
  require(bool(file),"fixture context");
}
// One host-configured public ticket. Neither a command nor a checkpoint
// supplies a namespace, owner, or additional publication.
Input retained_catalogue(std::shared_ptr<void> &lease) {
  using namespace warm;
  auto context=viewport::Json::parse(setting("HCP_RETAINED_WARM_CONTEXT"));
  require(!context.contains("catalogue") && !context.contains("recipe"),"expected composed context");
  auto &pin=context.at("composed_recipe");
  Uuid owner(context.at("instance").get<std::string>());
  BundleRef ref{Uuid(pin.at("selection").get<std::string>()),Uuid(pin.at("revision").get<std::string>())};
  require(!owner.nil(),"missing public owner");
  auto store=std::make_shared<Toolbox>(setting("HCP_WARM_TEST_CONNINFO"),
      Context{new_uuid(),owner,WriterRole::Reader});
  auto manager=std::make_shared<SharedManager>(*store,
      std::vector<ObjectKey>{letter_fixture::object("00"),letter_fixture::object("02")},
      SharedManager::Source{},std::vector<BundleRef>{ref});
  auto ticket=manager->configured_ticket(ref);
  auto consumer=new_uuid();
  auto [value,guard]=viewport::acquire_guarded(
      [&]{return manager->acquire(ticket,consumer);},
      [store,manager,ticket,consumer]{manager->release(ticket,consumer);});
  auto &b=value.bundle;
  require(b.owner==owner && b.recipe_version==3 && b.ref.selection==ref.selection &&
          b.ref.revision==ref.revision && b.focal_fields.empty() && b.contacts.empty(),
          "expected unrestricted composed publication");
  lease=std::make_shared<viewport::Pin>(std::move(guard));
  return {std::move(b),{},{}};
}

Input acquire_live(Publication which,std::shared_ptr<void> &guard) {
  using namespace warm;
  std::ifstream file(setting("HCP_COVER_PINS"));
  std::string owner,a,b;
  require(bool(file>>owner>>a>>b),"fixture pins");
  if (which!=Publication::Base) require(bool(file>>a>>b),"secondary publication missing");
  if (which==Publication::Joined) require(bool(file>>a>>b),"assembled publication missing");
  BundleRef ref{Uuid(a),Uuid(b)};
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
  if (which==Publication::Late && std::getenv("HCP_DEMAND")) {
    require(in.bundle.structural_occurrences.size()==1 &&
            in.bundle.structural_occurrences.front().id.path.empty(),"leaf source");
    return in;
  }
  if (which!=Publication::Base) {
    auto root=std::find_if(in.bundle.structural_occurrences.begin(),in.bundle.structural_occurrences.end(),
                          [](auto &row){return row.id==Id{17,{}};});
    require(root!=in.bundle.structural_occurrences.end() &&
            root->definition==letter_fixture::object(letter_fixture::floor_address(3011)),
            "wrong secondary publication");
  }
  if (which==Publication::Late) in.pose={{{17,{}},{8,0,0}}};
  else in.pose={{{7,{}},{14,0,0}},{{7,{0}},{16,0,0}},{{7,{0,1}},{19,0,0}},
                {{9,{}},{30,0,0}},{{11,{}},{-3,0,0}},{{13,{}},{80,0,0}}};
  return in;
}

void write_capture(const assembly::ActiveAssembly &,const warm::Bundle &,const State &,const std::string &);

// Materialize the existing V5 writer's detached capture only at save.
// Position payload is entirely the candidate's committed observation.
void save_live(const Input &in,const warm::Bundle &pin,const State &snapshot,const std::string &path) {
  // The chosen publication must describe every committed declaration
  // and its exact tool pins, including the membership dependencies.
  require(in.bundle.owner==pin.owner && in.bundle.structural_occurrences.size()==pin.structural_occurrences.size() &&
          in.bundle.selections.size()==pin.selections.size(),"checkpoint roster");
  for (auto &row:pin.structural_occurrences)
    require(std::any_of(in.bundle.structural_occurrences.begin(),in.bundle.structural_occurrences.end(),
        [&](auto &x){return x.id==row.id && x.node==row.node && x.definition==row.definition;}),"checkpoint declaration");
  for (auto &t:pin.tools)
    require(std::any_of(in.bundle.tools.begin(),in.bundle.tools.end(),[&](auto &x){
      return x.ref==t.ref && warm::tool_body(x)==warm::tool_body(t);
    }),"checkpoint tool revision");
  auto original=assembly::ActiveAssembly::assemble(pin,pin.owner,false);
  // The publication orders entries independently of live admission.
  // Match each exposure by identity before handing it to the V5 adapter.
  auto selections=pin.selections;
  for (auto &use:selections) {
    auto &active=in.bundle.selections;
    auto match=std::find_if(active.begin(),active.end(),[&](auto &x){return x.entry==use.entry;});
    require(match!=active.end(),"checkpoint exposure");
    use=*match;
  }
  auto live=original.select_composed(std::move(selections));
  write_capture(live,pin,snapshot,path);
}

void write_capture(const assembly::ActiveAssembly &live,const warm::Bundle &pin,
                   const State &snapshot,const std::string &path) {
  viewport::CompletedState state{};
  state.tick=snapshot.tick;
  auto &report=state.report;
  report.frame_anchor={0.,0.,0.};
  report.handle.study=live.study();
  report.numerical_profile=field::NumericalProfile::retained();
  for (auto &node:pin.nodes)
    report.prepared.scales.push_back({{nullptr,node.parent,assembly::ScaleRole(node.role)},node.units.value()});
  report.prepared.capacity=int(snapshot.bodies.size());
  report.particles.resize(3*snapshot.bodies.size());
  for (auto &[id,body]:snapshot.bodies) {
    auto key=id;
    auto &rows=pin.structural_occurrences;
    auto row=std::find_if(rows.begin(),rows.end(),[&](auto &item){return item.id==key;});
    require(row!=rows.end(),"save declaration");
    auto tool=std::find_if(pin.tools.begin(),pin.tools.end(),[&](auto &t){return t.ref.object==row->definition;});
    require(tool!=pin.tools.end(),"save origin");
    report.origins.push_back({{live.study(),id},tool->ref,{}});
    assembly::PreparedParticle p{};
    p.occurrence.id=std::string(live.study().str())+"/"+name(id);
    p.occurrence.study_node=row->node;
    p.occurrence.slot=int(report.prepared.particles.size());
    for (int k=0;k<3;++k) report.particles[k*snapshot.bodies.size()+p.occurrence.slot]=body.xyz[k];
    report.prepared.particles.push_back(std::move(p));
  }
  require(viewport::save_retained_restart(path,state,live.shared_recipe(),pin.ref,1e-6,{},
          viewport::PopulationCheckpoint::Packed,&live)==viewport::CheckpointSave::Saved,"V5 durability");
}
Input reconstruct(const Input &pin,const viewport::RetainedRestart &saved,
                  const std::set<Count> *present=nullptr) {
  require(saved.composed() && saved.catalogue.selection==pin.bundle.ref.selection &&
          saved.catalogue.revision==pin.bundle.ref.revision && saved.packed && !saved.packed->wide && saved.dt==1e-6,"mixed V5");
  auto &nodes=pin.bundle.nodes;
  auto &space=saved.packed->space;
  require(space.size()==nodes.size(),"restart space size");
  for (std::size_t j=0;j<nodes.size();++j)
    require(space[j].node.parent==nodes[j].parent && space[j].node.role==assembly::ScaleRole(nodes[j].role)
            && space[j].units==nodes[j].units.value(),"restart node binding");
  auto restart=viewport::prepare_retained_restart(saved,pin.bundle);
  require(restart.frame==field::FrameAnchor{},"study coordinates");
  Input in=pin;
  in.pose.clear();
  if (present) {
    auto &uses=in.bundle.selections;
    uses.erase(std::remove_if(uses.begin(),uses.end(),[&](auto &use){
      return !present->count(use.entry);
    }),uses.end());
    require(uses.size()==present->size() && !uses.empty(),"study membership");
    for (auto &row:*saved.packed->disclosed)
      require(present->count(row.id.entry),"disclosure for absent entry");
    for (auto &row:saved.packed->active)
      require(present->count(row.id.entry),"pose for absent entry");
  }
  for (auto &use:in.bundle.selections) {
    use={use.entry,warm::Exposure::Aggregate,{}};
    for (auto &row:*saved.packed->disclosed) if (row.id.entry==use.entry) {
      use.exposure=warm::Exposure::Parts;
      use.parts.push_back(row.id);
    }
  }
  std::map<Id,int> binding;
  for (auto &row:pin.bundle.structural_occurrences) binding.emplace(row.id,row.node);
  for (auto &row:*saved.packed->disclosed)
    require(binding.at(row.id)==int(row.node),"disclosure node");
  for (auto &row:saved.packed->active)
    require(binding.at(row.id)==int(row.node),"active node");
  for (auto &p:restart.positions) {
    auto &x=p.position;
    require(p.units==space.at(binding.at(p.occurrence)).units && in.pose.emplace(p.occurrence,XYZ{float(x[0]),float(x[1]),float(x[2])}).second,
            "restored position");
  }
  std::cout<<"V5 saved_tick="<<saved.tick<<" local_tick=0 rows="<<in.pose.size()<<std::endl;
  return in;
}
Input restore_live(const Input &pin,const std::string &path) {
  return reconstruct(pin,viewport::read_retained_restart(path));
}

// Negative control only. Try the actual Hot membership first. Separately
// isolate the writer's active rows from the disclosure projection, exactly
// as if a folded position had gone missing in a complete study.
void probe_composed_save(const Input &in,const warm::Bundle &pin,const State &snapshot,
                         const std::string &path,const std::string &baseline) {
  auto original=assembly::ActiveAssembly::assemble(pin,pin.owner,false);
  std::map<Count,warm::Selection> present;
  for (auto &use:in.bundle.selections)
    require(present.emplace(use.entry,use).second,"duplicate live entry");
  warm::RecipeTable<warm::Selection> hot;
  auto control=pin.selections;
  for (auto &use:control) {
    auto it=present.find(use.entry);
    if (it!=present.end()) {
      use=it->second;
      hot.push_back(use);
    } else require(use.exposure==warm::Exposure::Aggregate,"expected folded neighbour");
  }
  require(hot.size()==present.size() && hot.size()<control.size(),"expected reduced Hot selection");
  bool refused=false;
  try {
    (void)original.select_composed(hot);
  } catch (const warm::Error &e) {
    std::cout<<"select_composed entries="<<hot.size()<<" reference="<<control.size()
             <<" refused "<<e.what()<<std::endl;
    refused=true;
  }
  require(refused,"review newly supported subset");
  auto view=original.select_composed(std::move(control));
  view.require_complete_composed_cover();
  write_capture(view,pin,snapshot,path);
  auto full=viewport::read_retained_restart(baseline);
  auto reduced=viewport::read_retained_restart(path);
  require(full.composed() && reduced.composed() && full.tick==reduced.tick &&
          full.packed->manifest==reduced.packed->manifest &&
          *full.packed->disclosed==*reduced.packed->disclosed,"different control disclosure");
  auto before=viewport::prepare_retained_restart(full,pin);
  auto after=viewport::prepare_retained_restart(reduced,pin);
  std::size_t kept=0;
  for (auto &p:before.positions) {
    if (!present.count(p.occurrence.entry)) {
      require(p.occurrence.path.empty(),"removed entry was expanded");
      continue;
    }
    auto &q=after.positions.at(kept++);
    require(p.occurrence==q.occurrence && p.definition==q.definition && p.units==q.units &&
            p.position==q.position,"V5 survivor changed");
  }
  require(kept==after.positions.size() && kept==snapshot.bodies.size() &&
          before.positions.size()-kept==pin.selections.size()-present.size(),"V5 active rows");
  std::cout<<"diagnostic V5 same manifest and disclosures="<<full.packed->disclosed->size()
           <<" control="<<before.positions.size()<<" surviving="<<kept<<std::endl;
}

// Exercise the ordinary submission builder as well as the comparison's
// decoder. Do not infer intentional absence from a missing physical row.
Input receive_composed(const Input &pin,const std::string &path) {
  auto saved=viewport::read_retained_restart(path);
  require(saved.composed(),"expected composed V5");
  auto decoded=reconstruct(pin,saved);
  std::cout<<"ordinary bindings="<<saved.packed->active.size()
           <<" disclosures="<<saved.packed->disclosed->size()<<std::endl;
  auto source=std::make_shared<const assembly::ActiveAssembly>(
      assembly::ActiveAssembly::assemble(pin.bundle,pin.bundle.owner,false,{},saved.study));
  (void)viewport::retained_restart_submission(source,saved,field::HostPath::CpuDirect,
                                               field::PreparedMotion::DirectTarget);
  std::cout<<"ordinary composed submission accepted"<<std::endl;
  return decoded;
}
} // namespace comparison::cost
