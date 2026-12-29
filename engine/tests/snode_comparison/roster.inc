// Comparison-only cache manager for a single writer in an isolated
// public store. The allowlist is trusted host configuration. Neither
// a checkpoint nor a live command can add an arbitrary ticket.
namespace comparison::cost {
PublicRoster declarations(const warm::Bundle &b) {
  std::map<warm::ObjectKey,warm::ToolRef> refs;
  for (auto &t:b.tools) refs.emplace(t.ref.object,t.ref);
  PublicRoster roster;
  for (auto &row:b.structural_occurrences) {
    require(row.definition.scope.nil() && warm::contains(letter_fixture::object("00"),row.definition),
            "outside public fixture");
    require(!row.node && roster.emplace(row.id,refs.at(row.definition)).second,"public declaration");
  }
  return roster;
}

bool branch_enabled() {
  auto mode=std::getenv("HCP_BRANCH_ROOT");
  return mode && std::string(mode)=="3001";
}

namespace roster {
using namespace warm;
template<class F> void timed(const char *name,F action) {
  using Clock=std::chrono::steady_clock;
  auto start=Clock::now();
  action();
  std::cout<<"manager "<<name<<" ms="
           <<std::chrono::duration<double,std::milli>(Clock::now()-start).count()<<'\n';
}

struct Authority {
  Uuid owner;
  std::vector<BundleRef> refs;
  explicit Authority(bool stale=false) {
    std::ifstream input(setting("HCP_COVER_PINS"));
    std::string actor,a,b;
    require(bool(input>>actor),"public store owner");
    owner=Uuid(actor);
    while (input>>a) {
      require(bool(input>>b),"incomplete public ticket");
      refs.push_back({Uuid(a),Uuid(b)});
    }
    require(input.eof() && refs.size()>=2,"public sources");
    // Negative control: source two has an out-of-date expected head.
    if (stale) refs[1].revision=refs[0].revision;
  }
  Uuid writer() const {
    std::ifstream input(setting("HCP_ROSTER_WRITER"));
    std::string actor;
    require(bool(input>>actor),"public store writer");
    return Uuid(actor);
  }
  // Serial, trusted fixture files. Rename makes each transition visible
  // in full across process exits. No power-loss or multi-writer claim.
  template<class Write> static void replace(const std::string &path,Write write) {
    auto temp=path+".next";
    std::ofstream out(temp);
    write(out);
    out.close();
    require(bool(out),"write manager configuration");
    std::filesystem::rename(temp,path);
  }
  std::optional<BundleRef> pending() const {
    std::ifstream in(setting("HCP_ROSTER_WRITER"));
    std::string actor,s,r,extra;
    require(bool(in>>actor) && Uuid(actor)==writer(),"manager identity");
    if (!(in>>s) && in.eof()) return {};
    require(bool(in>>r) && !(in>>extra) && in.eof(),"incomplete intent");
    return BundleRef{Uuid(s),Uuid(r)};
  }
  void intent(const BundleRef *ref) const {
    auto actor=writer();
    replace(setting("HCP_ROSTER_WRITER"),[&](auto &out) {
      out<<actor.str()<<'\n';
      if (ref) out<<ref->selection.str()<<' '<<ref->revision.str()<<'\n';
    });
  }
  void authorize(const BundleRef &published) const {
    for (auto &t:refs) if (t.selection==published.selection) {
      require(t.revision==published.revision,"registered revision differs");
      return;
    }
    auto path=setting("HCP_COVER_PINS");
    replace(path,[&](auto &out) {
      std::ifstream prior(path);
      out<<prior.rdbuf()<<published.selection.str()<<' '<<published.revision.str()<<'\n';
    });
  }
};

RosterCache acquire(const Authority &auth,const BundleRef &requested) {
  auto store=std::make_shared<Toolbox>(setting("HCP_WARM_TEST_CONNINFO"),
                                      Context{new_uuid(),auth.owner,WriterRole::Reader});
  auto manager=std::make_shared<SharedManager>(*store,std::vector<ObjectKey>{letter_fixture::object("00")},
                                               SharedManager::Source{},auth.refs);
  auto ticket=manager->configured_ticket(requested);
  auto consumer=new_uuid();
  auto [value,lease]=viewport::acquire_guarded(
      [&]{return manager->acquire(ticket,consumer);},
      [store,manager,ticket,consumer]{manager->release(ticket,consumer);});
  require(value.bundle.owner==auth.owner && value.bundle.recipe_version==3,"assembled public owner");
  return {std::move(value.bundle),std::make_shared<viewport::Pin>(std::move(lease))};
}

void gate(const PublicRoster &requested) {
  require(!requested.empty(),"empty public roster");
  for (auto &[id,ref]:requested)
    require(id.entry && ref.object.scope.nil() && !ref.revision.nil() &&
            contains(letter_fixture::object("00"),ref.object),"public roots required");
}

// The catalogue's sample entry number is local to that catalogue.
// Project each advertised tree onto the requested occurrence identity.
struct Selection {
  Bundle recipe;
  std::vector<ToolRef> roots;
  std::size_t authorized{};
  Selection(const PublicRoster &requested,const std::vector<const Bundle *> &sources) {
    gate(requested);
    std::map<ObjectKey,ToolRef> pins;
    std::map<ObjectKey,const Geometry *> geometry;
    using Tree=std::map<OccurrencePath,ToolRef>;
    std::map<ObjectKey,Tree> advertised;
    for (auto source:sources) {
      require(source->nodes.size()==1 && source->nodes.front().units==1. &&
              source->nodes.front().role==ScaleRole::Root,"source units");
      for (auto &tool:source->tools) {
        auto [it,inserted]=pins.emplace(tool.ref.object,tool.ref);
        if (!inserted && !(it->second==tool.ref)) throw Conflict("dependency revision mismatch");
      }
      for (auto &g:source->geometry) {
        auto [it,fresh]=geometry.emplace(g.object,&g);
        if (fresh) continue;
        auto &other=*it->second;
        auto equal=[](auto &p,auto &q){return p.x==q.x && p.y==q.y && p.z==q.z;};
        require(equal(g.centroid,other.centroid) && g.spheres.size()==other.spheres.size() &&
                std::equal(g.spheres.begin(),g.spheres.end(),other.spheres.begin(),[&](auto &x,auto &y){
                  return equal(x.centre,y.centre) && x.radius==y.radius;
                }),"conflicting public geometry");
      }
      std::map<Count,Tree> trees;
      for (auto &[id,ref]:declarations(*source)) trees[id.entry].emplace(id.path,ref);
      for (auto &[entry,tree]:trees) {
        auto [it,fresh]=advertised.emplace(tree.at({}).object,tree);
        require(fresh || it->second==tree,"conflicting public paths");
      }
    }
    recipe.ref={new_uuid(),new_uuid()};
    recipe.recipe_version=3;
    recipe.nodes.push_back({-1,ScaleRole::Root,1.});
    PublicRoster expanded;
    std::set<ObjectKey> used,unique;
    for (auto &[id,ref]:requested) if (id.path.empty()) {
      require(advertised.count(ref.object) && pins.at(ref.object)==ref,"unadvertised declaration");
      for (auto &[path,part]:advertised.at(ref.object)) expanded.emplace(Id{id.entry,path},part);
      recipe.selections.push_back({id.entry,Exposure::Aggregate,{}});
      if (unique.insert(ref.object).second) roots.push_back(ref);
    }
    require(expanded==requested,"public occurrence paths or revisions");
    // Each advertised root now has one exact revision and path domain.
    authorized=advertised.size();
    for (auto &[id,ref]:requested) {
      recipe.structural_occurrences.push_back({id,ref.object,0});
      if (used.insert(ref.object).second) recipe.geometry.push_back(*geometry.at(ref.object));
    }
  }
};

// Trusted, comparison-only public fixture. Advertise precisely this
// construction from the acquired base, independent of any live exposure.
// This detached catalogue is never registered as a restart ticket.
Bundle branch_catalogue(const Bundle &base) {
  require(branch_enabled(),"branch catalogue disabled");
  auto refs=declarations(base);
  Bundle branch=base;
  branch.ref={new_uuid(),new_uuid()};
  branch.structural_occurrences.clear();
  branch.selections={{1,Exposure::Aggregate,{}}};
  auto advertise=[&](OccurrencePath path,int number) {
    auto source=path;
    source.insert(source.begin(),0);
    auto &pin=refs.at({7,source});
    require(pin.object==letter_fixture::object(letter_fixture::floor_address(number)),
            "unexpected public branch");
    branch.structural_occurrences.push_back({{1,path},pin.object,0});
  };
  advertise({},3001);
  advertise({0},3003);
  advertise({1},3004);
  validate(branch);
  return branch;
}

void require_base(const PublicRoster &requested,const Bundle &base) {
  for (auto &[id,ref]:declarations(base))
    require(requested.count(id) && requested.at(id)==ref,"missing base declaration");
}

// Only this comparison manager handles a writer identity or a pending
// result. Reader acquisition always uses the ordinary configured list.
struct PublicManager {
  Authority auth;
  explicit PublicManager(bool stale=false):auth(stale) {}

  RosterCache finish(const BundleRef &ref) {
    auto trusted=auth;
    trusted.refs.push_back(ref);
    RosterCache next;
    timed("verify",[&]{next=acquire(trusted,ref);});
    require(next.recipe.creator==auth.writer(),"unexpected publication writer");
    timed("register",[&]{
      auth.authorize(ref);
      auth.intent(nullptr);
    });
    return next;
  }

  RosterCache publish(const PublicRoster &requested,const std::vector<BundleRef> &catalogues,
                      bool interrupt=false,const BundleRef *required=nullptr) {
    gate(requested);
    require(!auth.pending(),"recover pending publication first");
    std::vector<RosterCache> held;
    std::vector<const Bundle *> sources;
    held.reserve(catalogues.size());
    for (auto &ref:catalogues) {
      timed("source",[&]{held.push_back(acquire(auth,ref));});
      sources.push_back(&held.back().recipe);
    }
    std::optional<Bundle> branch;
    if (required) {
      bool found=false;
      for (auto source:sources) if (source->ref.selection==required->selection &&
                                    source->ref.revision==required->revision) {
        found=true;
        if (branch_enabled()) branch=branch_catalogue(*source);
        require_base(requested,*source);
      }
      require(found,"missing required source");
      if (branch) sources.push_back(&*branch);
    }
    std::optional<Selection> selected;
    timed("assemble",[&]{selected.emplace(requested,sources);});
    Toolbox store(setting("HCP_WARM_TEST_CONNINFO"),{auth.writer(),auth.owner,WriterRole::Manager});
    std::optional<Prepared> candidate;
    timed("prepare",[&]{
      candidate.emplace(store.prepare(std::move(selected->recipe),selected->roots));
    });
    // The prepared closure is detached. The interrupted host probe
    // owns no runtime or study leases and has released all sources.
    held.clear();
    auto ref=candidate->ref();
    timed("intent",[&]{auth.intent(&ref);});
    timed("publish",[&]{
      auto saved=store.publish(std::move(*candidate),{});
      require(saved.selection==ref.selection && saved.revision==ref.revision,"publication identity");
    });
    if (interrupt) std::_Exit(86);
    auto next=finish(ref);
    require(declarations(next.recipe)==requested,"published roster mismatch");
    std::cout<<"assembly reused=0 entries="<<next.recipe.selections.size()<<" roots="<<selected->roots.size()
             <<" tools="<<next.recipe.tools.size()<<" declarations="<<requested.size()<<'\n';
    return next;
  }
};
} // namespace roster

// Size from the two configured public sources and the optional branch.
// A restore ticket identifies a frame to check, never a new source.
std::size_t authorized_walks(const PublicRoster &requested) {
  roster::gate(requested);
  roster::Authority auth;
  RosterCache base,leaf;
  roster::timed("capacity_base",[&]{base=roster::acquire(auth,auth.refs[0]);});
  roster::timed("capacity_leaf",[&]{leaf=roster::acquire(auth,auth.refs[1]);});
  std::size_t capacity{};
  roster::timed("capacity_check",[&]{
    roster::require_base(requested,base.recipe);
    std::vector<const warm::Bundle *> sources{&base.recipe,&leaf.recipe};
    std::optional<warm::Bundle> branch;
    if (branch_enabled()) {
      branch=roster::branch_catalogue(base.recipe);
      sources.push_back(&*branch);
    }
    roster::Selection checked(requested,sources);
    capacity=checked.authorized;
    std::cout<<"catalogues="<<sources.size()<<" authorized="<<capacity
             <<" starting="<<checked.roots.size()<<" declarations="<<requested.size()<<'\n';
  });
  return capacity;
}

// Validate the proposed public declarations before touching the live
// plan. Use the same sources and selection checks again at checkpoint.
std::vector<warm::StructuralOccurrence> branch_tree(PublicRoster requested,Count entry) {
  roster::Authority auth;
  auto base=roster::acquire(auth,auth.refs[0]);
  auto leaf=roster::acquire(auth,auth.refs[1]);
  auto branch=roster::branch_catalogue(base.recipe);
  for (auto &[id,ref]:declarations(branch))
    require(requested.emplace(Id{entry,id.path},ref).second,"duplicate branch");
  roster::Selection check(requested,{&base.recipe,&leaf.recipe,&branch});
  auto &rows=branch.structural_occurrences;
  return {rows.begin(),rows.end()};
}

void RosterCache::resolve(const PublicRoster &requested,bool stale) {
  if (lease && declarations(recipe)==requested) {
    require(!stale,"stale probe requires changed declarations");
    std::cout<<"assembly reused=1 entries="<<recipe.selections.size()<<'\n';
    return;
  }
  roster::PublicManager manager(stale);
  auto &refs=manager.auth.refs;
  std::vector<warm::BundleRef> sources{refs[0],refs[1]};
  if (std::getenv("HCP_REVERSE_SOURCES")) std::reverse(sources.begin(),sources.end());
  *this=manager.publish(requested,sources,false,&refs[0]);
}

Input restore_roster(const std::string &path,RosterCache &cache) {
  auto saved=viewport::read_retained_restart(path);
  roster::Authority auth;
  roster::timed("acquire",[&]{cache=roster::acquire(auth,saved.catalogue);});
  Input pin,result;
  pin.bundle=cache.recipe;
  roster::timed("reconstruct",[&]{result=reconstruct(pin,saved);});
  return result;
}

// Host-only fixture controls. No reader accepts intent from a study.
void manage_roster(const std::string &op) {
  using namespace warm;
  roster::PublicManager manager;
  if (op=="recover") {
    auto ref=manager.auth.pending();
    if (ref) manager.finish(*ref);
    std::cout<<"recovered="<<bool(ref)<<'\n';
    return;
  }
  require(op=="interrupt" || op=="sources" || op=="branch-check","unknown manager command");
  auto &refs=manager.auth.refs;
  auto base=roster::acquire(manager.auth,refs[0]);
  auto leaf=roster::acquire(manager.auth,refs[1]);
  if (op=="branch-check") {
    auto branch=roster::branch_catalogue(base.recipe);
    auto requested=declarations(branch);
    std::vector<const Bundle *> sources{&base.recipe,&leaf.recipe};
    auto refuse=[&](const PublicRoster &rows,const std::string &why) {
      try { roster::Selection test(rows,sources); }
      catch (const std::runtime_error &e) {
        require(e.what()==why,"wrong branch refusal");
        std::cout<<"negative branch rejected "<<why<<'\n';
        return;
      }
      throw std::runtime_error("invalid branch accepted");
    };
    refuse(requested,"unadvertised declaration");
    sources.push_back(&branch);
    roster::Selection valid(requested,sources);
    auto missing=requested;
    missing.erase({1,{1}});
    refuse(missing,"public occurrence paths or revisions");
    for (auto &tool:branch.tools)
      if (tool.ref==requested.at({1,{0}})) tool.ref.revision=new_uuid();
    refuse(requested,"dependency revision mismatch");
    return;
  }
  auto requested=declarations(base.recipe);
  auto extra=declarations(leaf.recipe);
  requested.merge(extra);
  if (op=="interrupt") {
    base={}; leaf={};
    manager.publish(requested,{refs[1],refs[0]},true);
    throw std::runtime_error("missing interruption");
  }
  auto reject=[&](PublicRoster invalid,const std::string &message) {
    try { roster::Selection test(invalid,{&leaf.recipe,&base.recipe}); }
    catch (const std::runtime_error &e) { require(e.what()==message,"wrong selection refusal"); return; }
    throw std::runtime_error("accepted conflicting selection");
  };
  auto broken=requested;
  broken.erase(std::find_if(broken.begin(),broken.end(),[](auto &row){return !row.first.path.empty();}));
  reject(broken,"public occurrence paths or revisions");
  auto one=declarations(leaf.recipe).begin()->second;
  broken=requested;
  auto &unadvertised=broken.begin()->second;
  unadvertised.object=letter_fixture::object(letter_fixture::floor_address(3020));
  reject(broken,"unadvertised declaration");
  for (auto &tool:leaf.recipe.tools) if (!(tool.ref==one)) tool.ref.revision=new_uuid();
  reject(requested,"dependency revision mismatch");

  // Publish a separately pinned catalogue with only the requested
  // leaf. Substitute it for the original source on a second assembly.
  auto alternate=manager.publish({{{81,{}},one}},{refs[1]});
  roster::PublicManager another;
  auto result=another.publish(requested,{alternate.recipe.ref,refs[0]});
  require(declarations(result.recipe)==requested,"alternate source");
  std::cout<<"alternate source and conflicts checked\n";
}

// Host-only negative control for the production one-catalogue API.
void catalogue_probe() {
  using namespace warm;
  roster::Authority auth;
  Toolbox store(setting("HCP_WARM_TEST_CONNINFO"),{auth.writer(),auth.owner,WriterRole::Manager});
  SharedManager manager(store,{letter_fixture::object("00")},{},auth.refs);
  auto ticket=manager.configured_ticket(auth.refs[0]);
  auto consumer=new_uuid();
  auto [base,guard]=viewport::acquire_guarded([&]{return manager.acquire(ticket,consumer);},
                                             [&]{manager.release(ticket,consumer);});
  auto late=roster::acquire(auth,auth.refs[1]);
  auto requested=declarations(base.bundle);
  requested.merge(declarations(late.recipe));
  roster::Selection unionRecipe(requested,{&base.bundle,&late.recipe});
  try {
    manager.publish_selection(ticket,consumer,std::move(unionRecipe.recipe),unionRecipe.roots);
  } catch (const Unauthorized &e) {
    require(std::string(e.what())=="definition pin outside acquired catalogue" &&
            manager.activity().pinned_reads==1 && !manager.activity().publications,"catalogue gate");
    guard.release();
    std::cout<<"one catalogue refused, publications=0\n";
    return;
  }
  throw std::runtime_error("unadvertised root accepted");
}
} // namespace comparison::cost
