// Included beside the private Emit and Runner definitions in direct.cpp.
// This bounded menu is specialized at admission. Each exposure references
// the same entry lanes, ordinal levels and reserved shared packet coordinates.
struct Selection {
  Input input;
  Shape shape;
  std::unique_ptr<Runner> runner;
  std::map<std::string,int> order;
  explicit Selection(Input in):input(std::move(in)),shape(input) {
    for (auto &f:shape.fields) order.emplace(f.key,int(order.size()));
  }

  // The order of response accumulation is a property of the live study.
  // Continuing packets retain rank. Assign new packets the first free ranks
  // in declaration order, including the organizer-local packets.
  void bind_order(const Selection &previous,Count entry) {
    std::map<std::string,int> next;
    std::set<int> used;
    for (auto &f:shape.fields) if (previous.order.count(f.key)) {
      int slot=previous.order.at(f.key);
      next.emplace(f.key,slot);
      used.insert(slot);
    }
    int slot=0;
    bool changed=false;
    for (auto &f:shape.fields) {
      if (!next.count(f.key)) {
        while (used.count(slot)) ++slot;
        next.emplace(f.key,slot++);
      }
      if (entry) {
        // A surviving packet retains outside rows before reinserted sources.
        // A reopened packet starts again in declared occurrence order.
        auto prior=std::find_if(previous.shape.fields.begin(),previous.shape.fields.end(),
            [&](const Field &p){return p.key==f.key;});
        std::vector<Source> ordered;
        if (prior!=previous.shape.fields.end()) {
          for (auto &row:prior->sources)
            if (std::get<0>(row).entry!=entry) ordered.push_back(row);
          for (auto &row:f.sources)
            if (std::get<0>(row).entry==entry) ordered.push_back(row);
          require(std::is_permutation(ordered.begin(),ordered.end(),f.sources.begin(),f.sources.end()),
                  "edit changed an outside share");
        } else {
          ordered=f.sources;
          std::stable_sort(ordered.begin(),ordered.end());
        }
        if (ordered!=f.sources) {
          f.sources.swap(ordered);
          changed=true;
        }
      }
    }
    if (next!=order) {
      order=std::move(next);
      for (auto &[id,rows]:shape.reads)
        std::stable_sort(rows.begin(),rows.end(),[&](const Reading &a,const Reading &b) {
          return order.at(shape.fields[a.field].key)<order.at(shape.fields[b.field].key);
        });
      changed=true;
    }
    if (changed) runner.reset();
  }
};

struct Menu {
  using Key=std::map<Count,Paths>;
  std::map<Key,std::unique_ptr<Selection>> choices;
  std::map<std::string,int> slots;
  std::set<std::size_t> depths;
  Selection *full{},*start{};

  static Key key(const Input &in) {
    Key key;
    for (auto &use:in.bundle.selections) {
      auto &paths=key[use.entry];
      for (auto &id:use.parts) paths.push_back(id.path);
    }
    return key;
  }
  static Count entry(const Input &in,const Action &action) {
    return action.entry ? action.entry : in.bundle.selections.front().entry;
  }
  Selection *lookup(const Input &in,const Action &action) const {
    auto request=key(in);
    request.at(entry(in,action))=action.paths;
    return choices.at(request).get();
  }
  explicit Menu(const Study &study) {
    const auto &input=study.input;
    full=start=&bind(key(input),input);
    if (study.grow) {
      Input small=input;
      auto &b=small.bundle;
      b.structural_occurrences.resize(1);
      b.selections.resize(1);
      b.focal_fields.resize(1);
      small.pose.erase({2,{}});
      auto request=key(small);
      start=&bind(request,std::move(small));
      return;
    }
    auto committed=key(input);
    for (const auto &action:study.actions) {
      if (action.tick) continue;
      auto request=committed;
      request.at(entry(input,action))=action.paths;
      // Prebind the scripted alternatives only. A numeric refusal can
      // have a valid shape. Live::change still determines actual success
      // and lookup always starts from the installed input.
      if (choices.count(request)) {
        if (choices.at(request) && action.expected==Outcome::Applied) committed=request;
        continue;
      }
      auto next=input;
      for (auto &use:next.bundle.selections) {
        const auto &paths=request.at(use.entry);
        use.exposure=paths.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
        use.parts.clear();
        for (auto &path:paths) use.parts.push_back({use.entry,path});
      }
      try {
        bind(request,std::move(next));
        if (action.expected==Outcome::Applied) committed=request;
      } catch (const Uncovered &) {
        choices.emplace(request,nullptr);
      }
    }
  }

  Selection &bind(const Key &key,Input in) {
    warm::validate(in.bundle);
    auto selected=std::make_unique<Selection>(std::move(in));
    for (const auto &f:selected->shape.fields) {
      if (f.organizer) depths.insert(f.organizer->path.size());
      else slots.try_emplace(f.key,int(slots.size()));
    }
    return *choices.emplace(key,std::move(selected)).first->second;
  }
};

// Resolve only the origins consumed by this transition. Keep the candidate
// in native SSA until every coordinate, saved displacement and centre passes.
struct Edit : Emit {
  const Shape &before;
  const Action &action;
  std::map<Id,Vec> origins,retiring;
  std::set<Id> wake;
  Stmt *ok;

  Edit(Layout &layout,const Shape &from,const Shape &to,const Action &action)
      :Emit(to,layout),before(from),action(action),
       ok(create_cmp_eq(get_int32(0),get_int32(0))) {}
  static Id parent(Id id) {
    id.path.pop_back();
    return id;
  }
  void check(Stmt *value) {
    ok=create_logical_and(ok,field::detail::supported_real(*this,value,false));
  }
  Vec origin(const Id &id) {
    auto [at,fresh]=origins.try_emplace(id);
    auto &x=at->second;
    if (!fresh) return x;
    if (before.masses.count(id)) {
      for (int k=0;k<3;++k) x[k]=position(id,k,false);
      if (action.inject.count(id)) x[0]=get_float32(action.inject.at(id));
    } else if (!id.path.empty()) {
      const auto base=origin(parent(id));
      const auto &saved=l.saved.at(id.path.size());
      auto ix=path(id);
      // In these complete-root covers a first disclosure inherits the
      // enclosing donor's current pose. A valid zero is still a restoration.
      auto valid=flag(saved.valid,ix);
      for (int k=0;k<3;++k)
        x[k]=create_select(valid,create_add(base[k],read(saved.offset[k],ix)),base[k]);
    } else if (std::find(before.entries.begin(),before.entries.end(),id.entry)==before.entries.end()) {
      for (int k=0;k<3;++k) x[k]=get_float32(s.input.pose.at(id)[k]);
    } else {
      // The child-only cover in #553 has two disjoint direct children.
      // A returning root takes their mass-weighted origin before retirement.
      auto sum=zero();
      Count total=0;
      for (auto &[child,m]:before.masses) if (child.entry==id.entry) {
        require(child.path.size()==1,"expected a direct child cover");
        auto v=origin(child);
        total+=m;
        for (int k=0;k<3;++k) sum[k]=create_add(sum[k],create_mul(weight(m),v[k]));
      }
      require(total==s.masses.at(id),"incomplete returning root");
      for (int k=0;k<3;++k) x[k]=create_div(sum[k],weight(total));
    }
    for (auto v:x) check(v);
    return x;
  }

  void notify(const Field &f) {
    if (f.organizer) wake.insert(*f.organizer);
    wake.insert(f.contextual.begin(),f.contextual.end());
    for (auto &[id,ordinal,n]:f.sources) wake.insert(id);
  }
  void build() {
    auto status=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto commit=create_arg_load({1},PrimitiveType::i32,false,0);
    for (auto &[id,m]:before.masses) if (!s.masses.count(id) && !id.path.empty()) {
      auto base=origin(parent(id)),x=origin(id);
      for (int k=0;k<3;++k) {
        retiring[id][k]=create_sub(x[k],base[k]);
        check(retiring[id][k]);
      }
    }
    for (auto &[id,m]:s.masses) if (!before.masses.count(id)) {
      origin(id);
      wake.insert(id);
    }
    std::map<std::string,const Field *> old;
    for (auto &f:before.fields) old.emplace(f.key,&f);
    struct Update { std::size_t index; Vec centre; Stmt *mass; bool replace; };
    std::vector<Update> changes;
    std::size_t rows=0;
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &f=s.fields[j];
      auto previous=old.find(f.key);
      bool replace=previous==old.end() || previous->second->sources!=f.sources;
      bool refresh=replace;
      if (previous!=old.end()) {
        if (replace || previous->second->contextual!=f.contextual) {
          notify(*previous->second);
          notify(f);
        }
        old.erase(previous);
      }
      for (auto &[id,ordinal,n]:f.sources) refresh|=action.inject.count(id)!=0;
      if (!refresh) continue;
      notify(f);
      rows+=f.sources.size();
      auto anchor=origin(std::get<0>(f.sources.front()));
      Vec sum=zero(),centre;
      Stmt *mass=get_float32(0);
      for (auto &[id,ordinal,n]:f.sources) {
        auto v=origin(id);
        auto w=weight(n);
        mass=create_add(mass,w);
        for (int k=0;k<3;++k)
          sum[k]=create_add(sum[k],create_mul(w,create_sub(v[k],anchor[k])));
      }
      check(mass);
      for (int k=0;k<3;++k) {
        centre[k]=create_add(anchor[k],create_div(sum[k],mass));
        check(centre[k]);
      }
      changes.push_back({j,centre,mass,replace});
    }
    for (auto &[key,field]:old) notify(*field);
    std::cout<<"edit "<<action.label<<" origins";
    for (auto &[id,x]:origins) std::cout<<" "<<name(id);
    std::cout<<" save="<<retiring.size()<<" refresh="<<changes.size()
             <<" retire="<<old.size()<<" source_rows="<<rows<<std::endl;
    create_global_store(create_external_ptr(status,{get_int32(0)}),create_select(ok,get_int32(1),get_int32(0)));
    auto guard=get_if_guard(create_if(create_logical_and(ok,commit)),true);
    for (auto &[id,x]:retiring) {
      auto &saved=l.saved.at(id.path.size());
      auto ix=path(id);
      for (int k=0;k<3;++k) write(saved.offset[k],ix,x[k]);
      write(saved.valid,ix,get_int32(1));
    }
    for (auto &[id,m]:s.masses) {
      auto ix=path(id);
      auto &cell=l.cell(id);
      if (!before.masses.count(id) || action.inject.count(id)) {
        auto &x=origins.at(id);
        for (int k=0;k<3;++k) write(cell.x[k],ix,x[k]);
        if (!id.path.empty()) write(l.saved.at(id.path.size()).valid,ix,get_int32(0));
        if (before.branches.count(id)==0 && id.path.empty()) write(l.entry,ix,get_uint64(id.entry));
      }
      if (wake.count(id)) write(cell.pending,ix,get_int32(1));
      write(cell.evaluated,ix,get_int32(0));
    }
    for (auto &change:changes) {
      auto &packet=l.packet(s.fields[change.index]);
      auto ix=coordinate(change.index);
      write(packet.mass,ix,change.mass);
      for (int k=0;k<3;++k) {
        write(packet.centre[k],ix,change.centre[k]);
        if (change.replace) write(packet.change[k],ix,get_float32(0));
      }
      write(packet.dirty,ix,get_int32(0));
      write(packet.scattered,ix,get_int32(0));
    }
    // Only a complete removal releases a lane. Folding retains its offsets.
    for (auto entry:before.entries) if (!s.branches.count({entry,{}})) {
      auto ptr=create_global_ptr(&l.uses,{get_int32(before.lane({entry,{}}))});
      ptr->is_cell_access=true;
      insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&l.uses,ptr));
    }
  }
};

struct Claims {
  Count generation{},tick{};
  std::map<Id,Count> bodies;
  std::map<std::string,Count> fields;
  Claims select(const Shape &s) const {
    Claims next{generation+1,tick,{},{}};
    for (auto &[id,m]:s.masses)
      next.bodies.emplace(id,bodies.count(id) ? bodies.at(id) : next.generation);
    for (auto &f:s.fields)
      next.fields.emplace(f.key,fields.count(f.key) ? fields.at(f.key) : next.generation);
    return next;
  }
};
struct Ticket {
  std::weak_ptr<int> owner;
  Id id;
  Count incarnation;
  warm::ToolRef pin;
  double units;
};

class Live {
  engine::Runtime &runtime;
  Layout &layout;
  Menu &menu;
  Selection *current;
  std::shared_ptr<int> lifetime=std::make_shared<int>(0);
  Claims claims;
  State last;
  bool ready=false;
  unsigned observers{},motion_sets{},edits{};
 public:
  Live(engine::Runtime &r,Layout &l,Menu &m)
      :runtime(r),layout(l),menu(m),current(menu.start),
       claims(Claims{}.select(current->shape)) {
    initialize(r,current->shape,layout,false);
    publish("start",false);
  }
 private:
  Runner &runner() {
    if (!current->runner) {
      current->runner=std::make_unique<Runner>(runtime,current->shape,layout);
      ++observers;
    }
    return *current->runner;
  }
 public:
  Ticket ticket(const Id &id) const {
    require(ready,"unavailable ticket");
    auto &b=current->input.bundle;
    for (auto &row:b.structural_occurrences) if (row.id==id)
      return {lifetime,id,claims.bodies.at(id),current->shape.branches.at(id)->ref,
              b.nodes.at(row.node).units.value()};
    throw std::runtime_error("unlisted path");
  }
  const Body *read(const Ticket &t) const {
    if (!ready || t.owner.lock()!=lifetime || !claims.bodies.count(t.id) ||
        claims.bodies.at(t.id)!=t.incarnation) return nullptr;
    auto bound=ticket(t.id);
    if (!(bound.pin==t.pin) || bound.units!=t.units) return nullptr;
    return &last.bodies.at(t.id);
  }
  const State *output() const { return ready ? &last : nullptr; }
 private:
  State snapshot(bool step=false) {
    auto state=runner().capture(step ? claims.tick : 0);
    state.generation=claims.generation;
    state.tick=claims.tick;
    state.bodies_claimed=claims.bodies;
    state.fields_claimed=claims.fields;
    return state;
  }
 public:
  void unchanged() {
    require(ready,"refusal invalidated owner");
    auto now=snapshot();
    check_preserved(last,now);
    require(now.saved==last.saved && now.generation==last.generation && now.tick==last.tick &&
            now.bodies_claimed==last.bodies_claimed && now.fields_claimed==last.fields_claimed,
            "refusal changed committed state");
  }
 private:
  void publish(const std::string &label,bool step) {
    cost::mark(step ? "tick" : claims.generation==1 ? "initialize" : "edit");
    cost::allocations(true,"observation");
    last=snapshot(step);
    cost::allocations(false,"observation");
    cost::mark("observe");
    ready=true;
    std::cout<<label<<" generation="<<claims.generation<<" tick="<<claims.tick
             <<" allocated_lanes="<<runtime.program().get_snode_num_dynamically_allocated(&layout.uses)
             <<" kernels="<<1+edits+observers+3*motion_sets;
    for (auto &[id,b]:last.bodies) {
      std::cout<<" "<<name(id)<<"@"<<claims.bodies.at(id)<<"="<<b.xyz[0]<<","<<b.xyz[1]<<","<<b.xyz[2]
               <<" pending="<<b.pending;
      for (auto &r:b.rows) if (r.self)
        std::cout<<" self="<<r.offset[0]<<","<<r.offset[1]<<","<<r.offset[2];
    }
    for (auto &[id,v]:last.saved)
      std::cout<<" saved/"<<name(id)<<"="<<v[0]<<","<<v[1]<<","<<v[2];
    std::cout<<'\n';
    for (auto &[key,p]:last.fields) {
      std::cout<<"  "<<key<<"@"<<claims.fields.at(key)<<"="<<p.xyz[0]<<","<<p.xyz[1]<<","<<p.xyz[2];
      for (auto &[id,ordinal,n]:p.ordered) std::cout<<" "<<name(id)<<"["<<ordinal<<"]*"<<n;
      std::cout<<'\n';
    }
    cost::mark("log");
    if (!step) cost::sample(runtime,label.c_str());
  }

 public:
  void advance(bool all,bool retry,bool fail=false) {
    require(ready,"advance of failed owner");
    auto &run=runner();
    if (!run.compiled) ++motion_sets;
    if (retry) {
      require(run.stage(all,true,all),"advancing trial invalid");
      unchanged(); // injected work refusal at the precommit barrier
      std::cout<<"refused staged advance tick="<<claims.tick<<'\n';
    }
    require(run.stage(all,true,all),"advancing retry invalid");
    ready=false;
    run.commit(true);
    if (fail) return; // backend lost after native stores, before owner publication
    ++claims.tick;
    publish("advance",true);
  }

  Outcome change(const Action &action,bool retry) {
    require(ready,"edit of failed owner");
    auto *next=action.roster==Roster::Remove ? menu.start :
               action.roster==Roster::Add ? menu.full : menu.lookup(current->input,action);
    if (!next) return Outcome::Incomplete;
    if (next==current) return Outcome::Unchanged;
    next->bind_order(*current,action.roster==Roster::Keep ? Menu::entry(current->input,action) : 0);
    cost::allocations(true,"proposed");
    auto proposed=claims.select(next->shape);
    cost::allocations(false,"proposed");
    Edit ir(layout,current->shape,next->shape,action);
    ir.build();
    auto edit=compile(runtime,ir,"live_edit",{Param::array(PrimitiveType::i32),Param::scalar(PrimitiveType::i32)});
    ++edits;
    std::unique_ptr<Ndarray> status;
    if (!cost::direct) status=std::make_unique<Ndarray>(&runtime.program(),PrimitiveType::i32,std::vector<int>{1});
    auto attempt=[&](bool apply) {
      auto ctx=edit.make_context();
      int valid=0;
      if (cost::direct)
        ctx.set_arg_external_array_with_shape({0},reinterpret_cast<uintptr_t>(&valid),sizeof(valid),{1});
      else ctx.set_arg_ndarray({0},*status);
      ctx.set_arg_int({1},apply);
      edit.launch(ctx);
      runtime.synchronize();
      if (!cost::direct) engine::readback(*status,&valid,sizeof(valid));
      return valid!=0;
    };
    if (retry) {
      require(attempt(false),"invalid precommit edit");
      std::cout<<"refused staged edit generation="<<claims.generation<<'\n';
      unchanged();
    }
    ready=false;
    if (!attempt(true)) {
      ready=true;
      return Outcome::Overflow;
    }
    claims=std::move(proposed);
    current=next;
    publish(action.label,false);
    return Outcome::Applied;
  }
};

Trace replay(const Study &study,int workers,bool all,bool retry) {
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=workers;
  settings.cuda=cost::cuda;
  engine::Runtime r(settings);
  require(r.on_cuda()==cost::cuda && r.cpu_threads()==workers,"live backend");
  cost::mark("runtime");
  engine::SNodeTreeOwner tree;
  cost::allocations(true,"menu");
  Menu menu(study);
  cost::allocations(false,"menu");
  cost::mark("menu");
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  Layout l(*root,menu.full->shape,int(menu.slots.size()),menu.depths);
  l.slots=menu.slots;
  tree.program=&r.program();
  tree.node=r.program().add_snode_tree(std::move(root),false);
  engine::SNodeTreeOwner::Drain drain(tree);
  cost::mark("layout");
  Live live(r,l,menu);
  Trace trace{*live.output()};
  auto ticket=live.ticket(trace.front().bodies.begin()->first);
  // A copied claim must fail after the previous tree and Runtime have gone,
  // including on a repeat of the same study with matching pin and generation.
  static std::optional<Ticket> prior;
  if (prior) require(prior->owner.expired() && !live.read(*prior),"reused runtime ticket");
  prior=ticket;
  auto wrong=ticket;
  wrong.pin.revision=warm::new_uuid();
  require(!live.read(wrong),"wrong revision");
  wrong=ticket;
  wrong.units*=2;
  require(!live.read(wrong),"wrong scale");
  wrong=ticket;
  wrong.owner.reset();
  require(!live.read(wrong),"expired owner");
  std::optional<Ticket> retired;
  cost::mark("trace");
  for (auto &action:study.actions) {
    if (action.tick) live.advance(all,retry);
    else {
      if (action.roster==Roster::Remove) retired=live.ticket({2,{}});
      auto outcome=live.change(action,retry);
      require(outcome==action.expected,action.label+" unexpected edit outcome "+std::to_string(int(outcome)));
      if (outcome!=Outcome::Applied) live.unchanged();
      if (retired) {
        require(!live.read(*retired),"accepted retired incarnation");
        if (action.roster==Roster::Add) {
          auto fresh=live.ticket(retired->id);
          require(fresh.incarnation!=retired->incarnation &&
                  live.read(fresh)->xyz==study.input.pose.at(fresh.id),"equal-value reuse");
        }
      }
    }
    cost::allocations(true,"trace");
    trace.push_back(*live.output());
    cost::allocations(false,"trace");
    cost::mark("trace");
  }
  if (retry && study.fresh) {
    ticket=live.ticket(trace.back().bodies.begin()->first);
    require(live.read(ticket)!=nullptr,"missing claim before fault");
    live.advance(all,false,true);
    require(!live.output() && !live.read(ticket),"read through failed publication");
  }
  cost::sample(r,"end");
  return trace;
}
