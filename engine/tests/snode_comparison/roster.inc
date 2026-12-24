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
  void authorize(const BundleRef &published) {
    // Only the exact result of a completed public publication is added.
    std::ofstream out(setting("HCP_COVER_PINS"),std::ios::app);
    out<<published.selection.str()<<' '<<published.revision.str()<<std::endl;
    require(bool(out),"public ticket registration");
    refs.push_back(published);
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

struct Selection {
  Bundle recipe;
  std::vector<ToolRef> roots;
  Selection(const PublicRoster &requested,const Bundle &base,const Bundle &late) {
    // Only exact root pins advertised on the two guarded sources qualify.
    // Repeated occurrences share a root and one geometry declaration.
    auto first=declarations(base),second=declarations(late);
    require(second.size()==1 && second.begin()->first.path.empty(),"late leaf catalogue");
    std::map<ObjectKey,ToolRef> pins;
    for (auto source:{&base,&late}) {
      require(source->nodes.size()==1 && source->nodes.front().units==1.,"source units");
      for (auto &tool:source->tools) {
        auto [it,inserted]=pins.emplace(tool.ref.object,tool.ref);
        if (!inserted && !(it->second==tool.ref)) throw Conflict("dependency revision mismatch");
      }
    }
    recipe.ref={new_uuid(),new_uuid()};
    recipe.recipe_version=3;
    recipe.nodes=base.nodes;
    std::set<ObjectKey> used,unique;
    for (auto &[id,ref]:requested) {
      auto it=first.find(id);
      if (it!=first.end()) require(it->second==ref,"base occurrence revision");
      else require(id.path.empty() && second.begin()->second==ref,"unadvertised declaration");
      recipe.structural_occurrences.push_back({id,ref.object,0});
      used.insert(ref.object);
      if (id.path.empty()) {
        recipe.selections.push_back({id.entry,Exposure::Aggregate,{}});
        if (unique.insert(ref.object).second) roots.push_back(ref);
      }
    }
    for (auto &[id,ref]:first) require(requested.count(id),"missing base declaration");
    for (auto source:{&base,&late}) for (auto &g:source->geometry)
      if (used.erase(g.object)) recipe.geometry.push_back(g);
    require(used.empty(),"missing public geometry");
  }
};
} // namespace roster

void RosterCache::resolve(const PublicRoster &requested,bool stale) {
  using namespace warm;
  if (lease && declarations(recipe)==requested) {
    require(!stale,"stale probe requires changed declarations");
    std::cout<<"assembly reused=1 entries="<<recipe.selections.size()<<'\n';
    return;
  }
  roster::Authority auth(stale);
  RosterCache base,late;
  roster::timed("base",[&]{base=roster::acquire(auth,auth.refs[0]);});
  roster::timed("late",[&]{late=roster::acquire(auth,auth.refs[1]);});
  if (stale) throw std::runtime_error("accepted stale source");
  std::optional<roster::Selection> selected;
  roster::timed("assemble",[&]{selected.emplace(requested,base.recipe,late.recipe);});
  // SharedManager::publish_selection has a single source. After the
  // two-source gate above use the same Toolbox exact-root operations.
  Toolbox store(setting("HCP_WARM_TEST_CONNINFO"),{auth.writer(),auth.owner,WriterRole::Manager});
  std::optional<Prepared> candidate;
  roster::timed("prepare",[&]{
    candidate.emplace(store.prepare(std::move(selected->recipe),selected->roots));
  });
  BundleRef ref;
  roster::timed("publish",[&]{ref=store.publish(std::move(*candidate),{});});
  roster::timed("register",[&]{auth.authorize(ref);});
  RosterCache next;
  roster::timed("verify",[&]{next=roster::acquire(auth,ref);});
  require(declarations(next.recipe)==requested,"published roster mismatch");
  *this=std::move(next);
  std::cout<<"assembly reused=0 entries="<<recipe.selections.size()<<" roots="<<selected->roots.size()
           <<" tools="<<recipe.tools.size()<<" declarations="<<requested.size()<<'\n';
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
  roster::Selection unionRecipe(requested,base.bundle,late.recipe);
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
