namespace cover {
struct Full {};
int free_slot(std::set<int> &used,int capacity) {
  for (int j=0;j<capacity;++j) if (used.insert(j).second) return j;
  throw Full{};
}
Id above(Id id) { require(!id.path.empty(),"root has no parent"); id.path.pop_back(); return id; }
using Claims=std::map<Id,Count>;
struct Plan {
  Input input;
  Shape shape;
  std::map<Count,Ticket> lanes;
  std::map<Id,int> cell;
  Claims claims;
  std::map<std::string,int> ranks;
  std::map<std::string,Count> packets;
  std::vector<int> words;
  Count generation;
  int affected{};
  explicit Plan(Input in,const Plan *old):
      input(std::move(in)),shape(input),words(rows),generation(old ? old->generation+1 : 1) {
    for (int t=0;t<N;++t) words[bodies+BW*t+Parent]=N;
    std::set<int> used;
    for (auto e:shape.entries) if (old && old->lanes.count(e)) {
      lanes.emplace(e,old->lanes.at(e));
      used.insert(lanes.at(e).address);
    }
    for (auto e:shape.entries) if (!lanes.count(e))
      lanes.emplace(e,Ticket{generation,free_slot(used,slots),-1});
    std::map<Count,std::set<Id>> paths;
    for (auto &row:input.bundle.structural_occurrences) paths[row.id.entry].insert(row.id);
    for (auto &[e,handle]:lanes) {
      if (paths.at(e).size()>width) throw Full{};
      int address=width*handle.address;
      for (auto &id:paths.at(e)) cell.emplace(id,address++);
    }
    used.clear();
    std::map<std::string,const comparison::Field *> before;
    for (auto &f:shape.fields) if (old && old->ranks.count(f.key)) {
      ranks.emplace(f.key,old->ranks.at(f.key));
      used.insert(ranks.at(f.key));
      packets.emplace(f.key,old->packets.at(f.key));
    }
    if (old) for (auto &f:old->shape.fields) before.emplace(f.key,&f);
    std::set<Id> wake;
    auto notify=[&](const comparison::Field &f) {
      if (f.organizer) wake.insert(*f.organizer);
      for (auto &[id,o,w]:f.sources) wake.insert(id);
      wake.insert(f.contextual.begin(),f.contextual.end());
    };
    if (old) for (auto &f:old->shape.fields) if (!ranks.count(f.key)) notify(f);
    auto cursor=[&]{return (int(words.size())-rows)/3;};
    auto append=[&](int index,Count weight,Count tag) {
      require(weight<=INT_MAX && tag<=INT_MAX,"bounded fixture encoding");
      words.insert(words.end(),{index,int(weight),int(tag)});
      if (int(words.size())>limit) throw Full{};
    };
    for (auto &f:shape.fields) {
      if (!ranks.count(f.key)) {
        ranks.emplace(f.key,free_slot(used,F));
        packets.emplace(f.key,generation);
      }
      auto previous=before.count(f.key) ? before.at(f.key) : nullptr;
      bool replace=!previous || previous->sources!=f.sources;
      if (replace || previous->contextual!=f.contextual) {
        if (previous) notify(*previous);
        notify(f);
      }
      int k=fields+FW*ranks.at(f.key);
      words[k+Owner]=f.organizer ? cell.at(*f.organizer) : N;
      words[k+First]=cursor();
      for (auto &[id,ordinal,w]:f.sources) append(cell.at(id),w,ordinal);
      words[k+Last]=cursor();
      words[k+Replace]=replace;
      affected+=replace;
    }
    auto rank=[&](const Reading &r){return ranks.at(shape.fields.at(r.field).key);};
    for (auto &[id,t]:cell) {
      int b=bodies+BW*t;
      words[b+Parent]=id.path.empty() ? N : cell.at(above(id));
      words[b+Ancestor]=N;
      for (auto p=id;!p.path.empty();) {
        p=above(p);
        if (shape.masses.count(p) && words[b+Ancestor]==N) words[b+Ancestor]=cell.at(p);
      }
      // First disclosure in the single-level fixture. Credit each
      // terminal parcel to its finest old representative. Saved edges
      // take precedence on the device, even when their value is zero.
      if (old && old->lanes.count(id.entry) && !old->claims.count(id) &&
          (id.path.empty() || shape.masses.count(id))) {
        std::map<Id,Count> donors;
        auto visit=[&](auto &&walk,Id part,const warm::Tool &tool)->void {
          if (tool.parents.empty()) {
            while (!old->claims.count(part)) {
              require(!part.path.empty(),"missing donor");
              part=above(part);
            }
            donors[part]+=*tool.mass;
          }
          for (auto &edge:tool.parents) {
            auto &tools=input.bundle.tools;
            auto next=std::find_if(tools.begin(),tools.end(),[&](auto &t){return t.ref==edge.target;});
            require(next!=tools.end(),"missing pinned part");
            walk(walk,child(part,edge),*next);
          }
        };
        visit(visit,id,*shape.branches.at(id));
        words[b+DonorBegin]=cursor();
        for (auto &[donor,mass]:donors) append(old->cell.at(donor),mass,0);
        words[b+DonorEnd]=cursor();
      }
      if (!shape.masses.count(id)) continue;
      bool continuing=old && old->claims.count(id);
      claims.emplace(id,continuing ? old->claims.at(id) : generation);
      words[b+Live]=1;
      words[b+Wake]=!continuing || wake.count(id) || old->words.at(b+Ancestor)!=words[b+Ancestor];
      if (!old || !old->lanes.count(id.entry)) for (int d=0;d<3;++d)
        words[b+SeedX+d]=int(composition::bits(input.pose.at(id)[d]));
      auto &reads=shape.reads.at(id);
      std::stable_sort(reads.begin(),reads.end(),[&](auto x,auto y){return rank(x)<rank(y);});
      words[b+Begin]=cursor();
      for (auto &r:reads) append(rank(r),r.weight,r.self ? composition::self :
          r.contextual ? composition::context : composition::source);
      words[b+End]=cursor();
    }
  }
};

struct Definition {
  warm::ToolRef pin;
  int count;
  Code walk;
};
struct Session {
  engine::Runtime &r;
  Cells &c;
  bool all;
  std::unique_ptr<Plan> plan;
  std::vector<Definition> pins;
  Code install,gather,commit,observe,inspect;
  Count tick{};
  Session(engine::Runtime &r,Cells &c,bool all):r(r),c(c),all(all),
    install(EmitCover(r,c).install()),gather(EmitCover(r,c).gather()),
    commit(EmitCover(r,c).commit()),observe(EmitCover(r,c).observe(false)),
    inspect(EmitCover(r,c).observe(true)) {}
  void launch(Code &code,std::initializer_list<int> args) {
    auto ctx=code.make_context();
    int index=0;
    for (auto v:args) ctx.set_arg_int({index++},v);
    code.launch(ctx);
    r.synchronize();
  }
  template<class T> void transport(Code &code,std::vector<T> &data,bool send,int length) {
    int n=int(data.size());
    auto bytes=n*sizeof(T);
    auto ctx=code.make_context();
    std::unique_ptr<Ndarray> buffer;
    if (direct) ctx.set_arg_external_array_with_shape({0},reinterpret_cast<uintptr_t>(data.data()),bytes,{n});
    else {
      buffer=std::make_unique<Ndarray>(&r.program(),send ? PrimitiveType::i32 : PrimitiveType::f32,
                                       std::vector<int>{n});
      if (send) engine::upload(*buffer,data.data(),bytes);
      ctx.set_arg_ndarray({0},*buffer);
    }
    if (length) ctx.set_arg_int({1},length);
    code.launch(ctx);
    r.synchronize();
    if (!direct && !send) engine::readback(*buffer,data.data(),bytes);
  }
  bool current(Ticket h) const {
    for (auto &[e,t]:plan->lanes)
      if (h.address==t.address && h.id==t.id && h.pin==t.pin) return true;
    return false;
  }
  void edit(Input in) {
    std::unique_ptr<Plan> next;
    auto host=milliseconds([&] {
      warm::validate(in.bundle);
      next=std::make_unique<Plan>(std::move(in),plan.get());
    });
    auto &b=next->input.bundle;
    auto initial=pins.size();
    auto calls=events();
    auto compile=milliseconds([&]{
      for (auto &[entry,t]:next->lanes) {
        auto e=entry;
        int count=0;
        auto root=std::find_if(b.structural_occurrences.begin(),b.structural_occurrences.end(),
            [&](auto &row){return row.id.entry==e && row.id.path.empty();});
        for (auto &row:b.structural_occurrences) count+=row.id.entry==e;
        auto tool=std::find_if(b.tools.begin(),b.tools.end(),[&](auto &v){return v.ref.object==root->definition;});
        int h=0;
        while (h<int(pins.size()) && !(pins[h].pin==tool->ref)) ++h;
        if (h==int(pins.size())) pins.push_back({tool->ref,count,EmitCover(r,c).walk(h+1,count)});
        require(count==pins[h].count,"different declaration domain");
        t.pin=h+1;
        next->words[t.address*2]=t.pin;
        next->words[t.address*2+1]=t.id==next->generation;
      }
    });
    require(events().compile-calls.compile==pins.size()-initial,"walk compile count");
    transport(install,next->words,true,int(next->words.size()));
    launch(gather,{0,0});
    launch(commit,{});
    plan=std::move(next);
    std::cout<<"binding host_ms="<<host<<" pin_ms="<<compile<<" paths="<<plan->cell.size()
             <<" fields="<<plan->ranks.size()<<" affected="<<plan->affected
             <<" bytes="<<plan->words.size()*4<<" pins="<<pins.size()<<'\n';
  }
  void advance() {
    auto before=events();
    for (auto &d:pins) launch(d.walk,{all});
    launch(gather,{1,all});
    launch(commit,{});
    auto after=events();
    require(after.compile==before.compile && after.up==before.up && after.down==before.down,
            "unexpected tick compile or transfer");
    ++tick;
  }
  std::vector<float> read(bool check) {
    int n=check ? int(plan->words.size()) : 0;
    std::vector<float> data(check ? diagnostic+F*3+n : ordinary);
    transport(check ? inspect : observe,data,false,n);
    return data;
  }
  State capture(const std::vector<float> &v,bool check) const {
    auto xyz=[&](int j){return XYZ{v.at(j),v.at(j+1),v.at(j+2)};};
    State s;
    s.tick=tick;
    s.generation=plan->generation;
    s.bodies_claimed=plan->claims;
    s.fields_claimed=plan->packets;
    auto &shape=plan->shape;
    if (check) for (int j=0;j<int(plan->words.size());++j)
      require(v.at(diagnostic+3*F+j)==float(plan->words[j]),"native binding mismatch");
    for (auto &f:shape.fields) {
      auto &p=s.fields[f.key];
      auto k=plan->ranks.at(f.key);
      p.xyz=xyz(4*k);
      p.mass=v.at(4*k+3);
      p.ordered=f.sources;
      for (auto &[id,o,w]:p.ordered) p.sources[id]+=w;
      if (check) p.dirty=v.at(ordinary+14*N+k);
    }
    for (auto &[id,t]:plan->cell) {
      int j=ordinary+14*t;
      if (check) {
        if (v.at(j+11)) s.saved.emplace(id,xyz(j+6));
        require(v.at(j+12)==shape.masses.count(id),"native participation");
      }
      if (!shape.masses.count(id)) continue;
      auto &b=s.bodies[id];
      b.xyz=xyz(4*F+3*t);
      if (!check) continue;
      b.target=xyz(j);
      b.carry=xyz(j+3);
      b.evaluated=v.at(j+9);
      b.pending=v.at(j+10);
      for (auto row:shape.reads.at(id)) {
        auto &key=shape.fields.at(row.field).key;
        XYZ delta=xyz(diagnostic+3*plan->ranks.at(key));
        if (!row.self) for (int d=0;d<3;++d) delta[d]=s.fields.at(key).xyz[d]-b.xyz[d];
        b.rows.push_back({key,row.weight,shape.masses.at(id),delta,row.self,row.contextual});
        b.divisor+=row.weight;
      }
    }
    coherence::centres(s);
    return s;
  }
};

XYZ relative_mean(const State &s,const Id &owner,const std::string &key) {
  auto &p=s.fields.at(key);
  auto x=s.bodies.at(owner).xyz;
  XYZ result{};
  for (int d=0;d<3;++d) {
    auto origin=s.bodies.at(std::get<0>(p.ordered.front())).xyz[d]-x[d];
    float sum=0;
    for (auto &[id,o,w]:p.ordered) sum+=float(w)*((s.bodies.at(id).xyz[d]-x[d])-origin);
    result[d]=origin+sum/p.mass;
  }
  return result;
}

void check_tick(const State &before,const State &after,bool all) {
  coherence::inventory(before,after);
  require(after.tick==before.tick+1 && before.saved==after.saved,"tick or dormant geometry");
  std::set<std::string> dirty;
  for (auto &[id,b]:after.bodies) {
    auto &old=before.bodies.at(id);
    XYZ carry{};
    for (Id p=id;!p.path.empty();) {
      p=above(p);
      if (!before.bodies.count(p)) continue;
      for (int d=0;d<3;++d)
        carry[d]=after.bodies.at(p).xyz[d]-before.bodies.at(p).xyz[d];
      break;
    }
    bool moved=b.xyz!=old.xyz;
    bool wake=moved || carry!=XYZ{};
    require(b.evaluated==(all || old.pending || carry!=XYZ{}),name(id)+" dispatch");
    if (b.evaluated) {
      require(carry==b.carry,name(id)+" carry");
      for (int d=0;d<3;++d) {
        float sum=0;
        for (auto &r:old.rows) sum+=float(r.numerator)*r.offset[d];
        float raw=old.xyz[d]+(sum/old.divisor+carry[d]);
        require(raw==b.target[d] && coherence::publish(raw)==b.xyz[d],name(id)+" motion");
      }
    } else require(!moved,"sleeper moved");
    int j=0;
    for (auto &r:b.rows) {
      auto &prior=old.rows.at(j++);
      wake|=before.fields.at(r.field).xyz!=after.fields.at(r.field).xyz;
      if (r.self) {
        auto x=relative_mean(before,id,r.field),y=relative_mean(after,id,r.field);
        for (int d=0;d<3;++d) require(y[d]-x[d]==r.offset[d],"history");
        wake|=prior.offset!=XYZ{} || r.offset!=XYZ{};
        if (prior.offset!=XYZ{}) dirty.insert(r.field);
      }
      if (moved && !r.contextual) dirty.insert(r.field);
    }
    require(b.pending==wake,name(id)+" wake");
  }
  for (auto &[key,p]:after.fields) require(p.dirty==(all || dirty.count(key)),key+" gather");
}

void check_edit(const State &old,const State &s) {
  require(old.tick==s.tick,"edit consumed tick");
  auto origin=[&](auto &&visit,const Id &id)->XYZ {
    if (old.bodies.count(id)) return old.bodies.at(id).xyz;
    XYZ x{};
    if (old.saved.count(id) || (!s.bodies.count(id) && !id.path.empty())) {
      x=visit(visit,above(id));
      if (old.saved.count(id)) for (int d=0;d<3;++d) x[d]+=old.saved.at(id)[d];
    } else {
      // Independent check from nested body masses. Subtract each live
      // descendant from its nearest live ancestor to avoid double credit.
      std::map<Id,Count> shares;
      Count covered=0;
      for (auto &[part,b]:old.bodies) {
        if (part.entry!=id.entry || part.path.size()<=id.path.size() ||
            !std::equal(id.path.begin(),id.path.end(),part.path.begin())) continue;
        auto m=b.rows.front().denominator;
        shares[part]=m;
        auto p=above(part);
        while (!(p==id) && !shares.count(p)) p=above(p);
        if (p==id) covered+=m;
        else shares.at(p)-=m;
      }
      Count total=s.bodies.count(id) ? s.bodies.at(id).rows.front().denominator : covered;
      require(total && total>=covered,"donor cover");
      if (total>covered) {
        auto p=above(id);
        while (!old.bodies.count(p)) p=above(p);
        shares[p]=total-covered;
      }
      for (auto &[part,m]:shares)
        for (int d=0;d<3;++d) x[d]+=m*old.bodies.at(part).xyz[d];
      for (auto &v:x) v/=total;
    }
    return x;
  };
  for (auto &[id,x]:old.saved) if (!s.bodies.count(id))
    require(s.saved.at(id)==x,"lost dormant edge");
  for (auto &[id,b]:s.bodies) {
    require(!s.saved.count(id),"active dormant edge");
    if (old.bodies.count(id)) {
      require(s.bodies_claimed.at(id)==old.bodies_claimed.at(id) &&
              (!old.bodies.at(id).pending || b.pending),"claim or pending lost");
    } else require(b.pending,"new receiver asleep");
    if (id.entry<17) require(b.xyz==origin(origin,id),name(id)+" edit origin");
    for (auto &row:b.rows) if (row.self) {
      XYZ expected{};
      if (old.fields.count(row.field) && old.fields.at(row.field).ordered==s.fields.at(row.field).ordered)
        for (auto &prior:old.bodies.at(id).rows) if (prior.self) expected=prior.offset;
      require(row.offset==expected,"edit history");
    }
  }
  for (auto &[id,b]:old.bodies) if (!id.path.empty() && !s.bodies.count(id)) {
    auto base=origin(origin,above(id));
    for (int d=0;d<3;++d) require(b.xyz[d]-base[d]==s.saved.at(id)[d],"folded edge");
  }
  for (auto &[key,p]:s.fields) {
    bool same=old.fields.count(key);
    if (same) require(old.fields_claimed.at(key)==s.fields_claimed.at(key),"field claim");
    require(p.dirty==(!same || old.fields.at(key).ordered!=p.ordered),"edit invalidation");
  }
}

template<class F> void measure_phase(std::string stage,F fn) {
  auto a=events();
  double ms=milliseconds(fn);
  auto b=events();
  std::cout<<"phase "<<stage<<" ms="<<ms<<" compile="<<b.compile-a.compile
           <<" compile_us="<<b.compile_us-a.compile_us<<" launch="<<b.launch-a.launch
           <<" sync="<<b.sync-a.sync<<" up="<<b.up-a.up<<" down="<<b.down-a.down<<'\n';
}

void display(const State &s,const Plan &plan) {
  std::cout<<"state tick="<<s.tick<<" generation="<<s.generation;
  for (auto &use:plan.input.bundle.selections)
    std::cout<<' '<<use.entry<<(use.exposure==warm::Exposure::Aggregate ? "=fold" : "=parts");
  std::cout<<'\n';
  auto show=[](XYZ x){std::cout<<x[0]<<','<<x[1]<<','<<x[2];};
  for (auto &[id,b]:s.bodies) {
    std::cout<<"pose "<<name(id)<<' '; show(b.xyz); std::cout<<'\n';
  }
  for (auto &[key,p]:s.fields) {
    std::cout<<"point "<<key<<" mass="<<p.mass<<" centre="; show(p.xyz);
    for (auto &[id,o,w]:p.ordered) std::cout<<' '<<name(id)<<':'<<o<<'x'<<w;
    std::cout<<'\n';
  }
}

Paths parse(std::istringstream &line) {
  Paths paths;
  for (std::string token;line>>token;) {
    warm::OccurrencePath path;
    if (token!=".") {
      std::replace(token.begin(),token.end(),'/',' ');
      std::istringstream parts(token);
      for (unsigned n;parts>>n;) path.push_back(n);
      require(parts.eof() && !path.empty(),"path");
    }
    paths.push_back(path);
  }
  return paths;
}

void select(Input &in,Count entry,const Paths &paths) {
  for (auto &use:in.bundle.selections) if (use.entry==entry) {
    use.exposure=paths.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
    use.parts.clear();
    for (auto &p:paths) use.parts.push_back({entry,p});
    return;
  }
  throw std::runtime_error("unknown occurrence");
}

// The second acquired recipe supplies a new root definition. These
// transient occurrences leave before saving the original recipe.
void admit(Input &in,const Input &late,Count e) {
  auto &b=in.bundle;
  require(e>=17 && b.owner==late.bundle.owner,"late entry");
  auto &t=late.bundle.tools.at(0);
  if (std::none_of(b.tools.begin(),b.tools.end(),[&](auto &x){return x.ref==t.ref;})) {
    b.tools.push_back(t);
    b.geometry.push_back(late.bundle.geometry.at(0));
  }
  b.structural_occurrences.push_back({{e,{}},t.ref.object,0});
  b.selections.push_back({e,warm::Exposure::Aggregate,{}});
  in.pose[{e,{}}]={float(e),1,0};
}
bool retire(Session &live,Input &in,std::vector<Ticket> tickets) {
  if (!composition::validate_releases(tickets,slots,true,[&](Ticket t){return live.current(t);}))
    return false;
  auto &b=in.bundle;
  for (auto h:tickets) {
    Count e=0;
    for (auto &[id,t]:live.plan->lanes) if (t.address==h.address) e=id;
    require(e>=17,"retire transient");
    auto erase=[&](auto &v,auto match){v.erase(std::remove_if(v.begin(),v.end(),match),v.end());};
    erase(b.selections,[&](auto &row){return row.entry==e;});
    erase(b.structural_occurrences,[&](auto &row){return row.id.entry==e;});
    in.pose.erase({e,{}});
  }
  return true;
}

void controls(Study &study,const Trace &trace,int workers,bool all) {
  auto compare_control=[&](const Trace &control,const char *label) {
    require(control.size()==trace.size(),"reference length");
    for (std::size_t j=0;j<trace.size();++j) {
      auto &x=trace[j],&y=control[j];
      std::cout<<"control "<<label<<" frame="<<j<<std::flush;
      coherence::inventory(y,x);
      require(x.tick==y.tick,"reference tick");
      double worst=0,range=0;
      for (auto &[id,b]:x.bodies) {
        auto &other=y.bodies.at(id);
        require(b.pending==other.pending,"reference pending "+name(id));
        for (auto &[other_id,p]:x.bodies) for (int d=0;d<3;++d) {
          double dx=double(b.xyz[d])-p.xyz[d],dy=double(other.xyz[d])-y.bodies.at(other_id).xyz[d];
          range=std::max(range,std::abs(dx));
          worst=std::max(worst,std::abs(dx-dy));
        }
      }
      std::cout<<" max_relative_error="<<worst<<" extent="<<range<<std::endl;
    }
  };
  compare_control(direct_live(study,workers,all,false),"live");
  compare_control(reference(study.input,{workers,all,{}},&study),"prepared");
}

int drive(int argc,char **argv) {
  require(argc==8,"workers exchange bulk/direct/cuda selective/all save/restore path full/thin/control");
  int workers=std::stoi(argv[1]);
  std::string mode=argv[3],policy=argv[4],phase=argv[5],path=argv[6],schedule=argv[7];
  cuda=mode=="cuda";
  direct=mode=="direct";
  bool all=policy=="all",restore=phase=="restore",thin=schedule=="thin",control=schedule=="control";
  require((workers==1 || workers==2) && (direct || cuda || mode=="bulk") &&
          (all || policy=="selective") && (restore || phase=="save") &&
          (thin || control || schedule=="full"),"exchange arguments");
  std::cout<<std::setprecision(9)<<"exchange "<<mode<<" workers="<<workers<<" "<<policy<<" "<<phase<<'\n';
  std::shared_ptr<void> lease,late_lease;
  Input pin,start;
  measure_phase("acquire",[&]{pin=acquire_live(false,lease);});
  if (restore) measure_phase("restore",[&]{start=restore_live(pin,path);});
  else start=pin;
  Study study;
  study.input=start;
  Trace trace;
  profiling=true;
  {
    engine::InstanceSettings settings;
    settings.cuda=cuda;
    settings.cpu_threads=workers;
    settings.read_environment=true;
    std::unique_ptr<engine::Runtime> runtime;
    measure_phase("runtime",[&]{runtime=std::make_unique<engine::Runtime>(settings);});
    auto &r=*runtime;
    require(r.on_cuda()==cuda && r.cpu_threads()==workers,"backend mismatch");
    engine::SNodeTreeOwner tree;
    tree.program=&r.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    Cells c(*root);
    measure_phase("tree",[&]{
      tree.node=tree.program->add_snode_tree(std::move(root),false);
      r.synchronize();
    });
    engine::SNodeTreeOwner::Drain drain(tree);
    std::unique_ptr<Session> session;
    measure_phase("common",[&]{session=std::make_unique<Session>(r,c,all);});
    auto &live=*session;
    measure_phase("initial",[&]{live.edit(start);});
    State previous;
    std::vector<float> last;
    auto snapshot=[&](bool advance,bool refused,bool final) {
      if (thin && !final) return;
      std::vector<float> data,diagnostics;
      measure_phase("observe",[&]{data=live.read(false);});
      auto view=live.capture(data,false);
      display(view,*live.plan);
      measure_phase("audit",[&]{diagnostics=live.read(true);});
      require(std::equal(data.begin(),data.end(),diagnostics.begin()),"read-only observation");
      auto state=live.capture(diagnostics,true);
      if (!last.empty()) {
        if (refused || final) require(last==diagnostics,"refusal or observation wrote state");
        else if (advance) check_tick(previous,state,all);
        else check_edit(previous,state);
      } else if (!thin) {
        require(!state.tick && state.saved.empty() && state.bodies.size()==start.pose.size(),"fresh operating frame");
        for (auto &[id,b]:state.bodies) {
          require(b.xyz==start.pose.at(id) && b.pending,"admission pose or first use");
          for (auto &row:b.rows) if (row.self) require(row.offset==XYZ{},"initial impulse");
        }
      }
      if (live.tick) {
        auto &isolated=state.bodies.at({13,{}});
        require(!isolated.pending && (!advance || isolated.evaluated==(live.tick==1 || all)),"unrelated wake");
      }
      int evaluated=0,pending=0,dirty=0;
      for (auto &[id,b]:state.bodies) {
        evaluated+=b.evaluated;
        pending+=b.pending;
        std::cout<<"audit "<<name(id)<<" claim="<<state.bodies_claimed.at(id)
                 <<" evaluated="<<b.evaluated<<" pending="<<b.pending;
        for (auto &row:b.rows)
          std::cout<<' '<<row.field<<':'<<(row.self ? "self" : row.contextual ? "context" : "source")
                   <<':'<<row.numerator<<'/'<<row.denominator<<'@'<<row.offset[0];
        std::cout<<'\n';
      }
      for (auto &[key,p]:state.fields) dirty+=p.dirty;
      for (auto &[id,x]:state.saved) std::cout<<"saved "<<name(id)<<' '<<x[0]<<','<<x[1]<<','<<x[2]<<'\n';
      std::cout<<"work tick="<<live.tick<<" evaluated="<<evaluated<<" pending="<<pending
               <<" dirty="<<dirty<<" saved="<<state.saved.size()<<std::endl;
      last=std::move(diagnostics);
      previous=std::move(state);
      if (control && !final) trace.push_back(previous);
    };
    snapshot(false,false,false);
    std::optional<Input> late;
    std::optional<Ticket> released;
    std::cout<<"ready"<<std::endl;
    for (std::string command;std::getline(std::cin,command);) {
      std::istringstream line(command);
      std::string op;
      if (!(line>>op)) continue;
      std::cout<<"request "<<command<<std::endl;
      auto begin=Timer::now();
      bool advance=op=="tick",refused=false;
      Action action;
      action.label=op;
      action.tick=advance;
      if (advance) measure_phase("tick",[&]{live.advance();});
      else {
        auto candidate=live.plan->input;
        if (op=="select" || op=="invalid") {
          require(bool(line>>action.entry),"entry");
          action.paths=parse(line);
          select(candidate,action.entry,action.paths);
          if (op=="invalid") action.expected=Outcome::Incomplete;
        } else {
          require(!control,"roster outside paired control");
          if (op=="add" || op=="budget") {
            if (!late) measure_phase("late",[&]{late=acquire_live(true,late_lease);});
            for (Count e;line>>e;) admit(candidate,*late,e);
          } else if (op=="drop" || op=="stale" || op=="duplicate") {
            std::vector<Ticket> batch;
            if (op=="stale") {
              auto h=released.value();
              bool reused=false;
              for (auto &[entry,t]:live.plan->lanes)
                reused|=h.address==t.address && h.pin==t.pin && h.id!=t.id;
              require(reused,"expected same-address reuse");
              std::cout<<"stale address="<<h.address<<" generation="<<h.id<<'\n';
              batch.push_back(h);
            }
            else for (Count e;line>>e;) batch.push_back(live.plan->lanes.at(e));
            require(!batch.empty(),"empty retirement");
            refused=!retire(live,candidate,batch);
            if (!refused) released=batch.back();
          } else throw std::runtime_error("unknown command");
        }
        try {
          if (!refused) measure_phase("edit",[&]{live.edit(std::move(candidate));});
        } catch (const warm::Error &) {
          require(op=="invalid","unexpected Warm refusal");
          refused=true;
        } catch (const Uncovered &) {
          require(op=="invalid","unexpected incomplete cover");
          refused=true;
        } catch (const Full &) {
          require(op=="budget","unexpected capacity refusal");
          refused=true;
        }
        require(refused==(op=="invalid" || op=="stale" || op=="duplicate" || op=="budget"),"edit outcome");
      }
      if (!advance)
        std::cout<<"request_ms="<<std::chrono::duration<double,std::milli>(Timer::now()-begin).count()
                 <<" refused="<<refused<<'\n';
      if (control) study.actions.push_back(action);
      snapshot(advance,refused,false);
    }
    snapshot(false,false,true);
    require(live.plan->lanes.size()==pin.bundle.selections.size(),"remove transient entries before save");
    if (!restore) measure_phase("save",[&]{save_live(live.plan->input,pin.bundle,previous,path);});
    std::cout<<"completed tick="<<live.tick<<" pins="<<live.pins.size()
             <<" cell="<<tree.node->root()->cell_size_bytes<<std::endl;
    sample(r,"end");
    if (control) {
      audit=true;
      measure_copy(live.plan->input,"input");
      measure_copy(live.plan->shape,"shape");
      measure_copy(live.plan->words,"words");
      measure_copy(live.plan->cell,"cells");
      measure_copy(live.plan->ranks,"ranks");
      measure_copy(live.plan->claims,"claims");
      measure_copy(live.plan->packets,"packets");
      measure_copy(live.plan->lanes,"lanes");
      audit=false;
    }
  }
  profiling=false;
  if (control) controls(study,trace,workers,all);
  return 0;
}
} // namespace cover
