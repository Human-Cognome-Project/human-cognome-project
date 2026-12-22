// One sparse occurrence domain. Only the edit owner knows which
// addresses are free. A guard names one occupation of a physical slot.
struct Ticket {
  Count id;
  int address,pin;
};
struct Slot {
  Count id{};
  int pin{-1},next{-1};
};

struct Surface {
  engine::Runtime &r;
  Layout &layout;
  int capacity;
  std::vector<int> widths;
  bool moving;
  std::vector<Slot> slots;
  Directory directory;
  Count serial{Count(1)<<40};
  int free{-1},active{};
  Code admit,release,finish,inspect;
  std::vector<Code> walks;
  std::vector<const CompiledKernelData *> compiled;
  std::vector<int> handles;
  static constexpr int batch=1024;
  Ndarray edits;
  using Access=engine::testing::CompiledKernelAccess;

  Surface(engine::Runtime &r,Layout &l,std::vector<int> recipe,bool moving)
      :r(r),layout(l),capacity(l.cells.front().limit),widths(std::move(recipe)),
       moving(moving),slots(capacity),directory(r,widths.size()),
       edits(&r.program(),PrimitiveType::i32,{batch}) {}

  // As in #601, wide and mixed samples use all-one poses. For the
  // redistribution control, A's two children and B's one start apart.
  static int seed(int pin,int j) {
    return pin==0 ? (j ? 2*j : 1) : pin==1 ? 7-j : pin+10;
  }
  Code mutation(bool remove) {
    Emit b(r,layout);
    auto &cell=layout.cells.front();
    auto changes=b.create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto loop=b.create_range_for(b.get_int32(0),b.arg(1),false,r.cpu_threads());
    {
      auto guard=b.get_loop_guard(loop);
      auto index=b.get_loop_index(loop);
      auto i=b.create_global_load(b.create_external_ptr(changes,{index}));
      if (remove) {
        auto ptr=b.create_global_ptr(&cell.lanes,{i});
        ptr->is_cell_access=true;
        b.insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&cell.lanes,ptr));
      } else {
        auto first=b.create_arg_load({2},PrimitiveType::u64,false,0);
        b.write(cell.id,{i},b.create_add(first,b.create_cast(index,PrimitiveType::u64)));
        b.write(layout.kind,{i},b.arg(3));
        b.bit(cell.open,{i},b.create_cmp_ne(b.arg(4),b.get_int32(0)));
        for (int j=0;j<3;++j) {
          auto valid=b.get_if_guard(b.create_if(b.create_cmp_ge(b.arg(4),b.get_int32(j))),true);
          for (auto x:cell.x) b.write(x,{i,b.get_int32(j)},b.real(b.arg(5+j)));
        }
      }
    }
    std::vector<Param> args{Param::array(PrimitiveType::i32),integer()};
    if (!remove) {
      args.push_back(Param::scalar(PrimitiveType::u64));
      args.resize(8,integer());
    }
    return kernel(b,remove ? "pool_remove" : "pool_admit",args);
  }
  void build() {
    admit=mutation(false);
    release=mutation(true);
    Emit c(r,layout),f(r,layout);
    c.compact();
    directory.compact=kernel(c,"pool_compact",{Param::array(PrimitiveType::i32),integer()});
    f.finish();
    finish=kernel(f,"pool_finish",{integer(),integer()});
    inspect=reader();
    walks.reserve(widths.size());
    for (int pin=0;pin<int(widths.size());++pin) {
      Emit b(r,layout);
      b.walk(layout.cells.front(),widths[pin],widths[pin]>0,0,2,Traversal::Members);
      walks.push_back(kernel(b,"pool_walk_"+std::to_string(pin),std::vector<Param>(11,integer())));
      compiled.push_back(Access::code(walks.back()));
      handles.push_back(-1);
    }
  }

  bool current(Ticket h) const {
    if (h.address<0 || h.address>=capacity) return false;
    auto &slot=slots[h.address];
    return h.id && slot.id==h.id && slot.pin==h.pin;
  }
  bool add(int pin,int count) {
    if (pin<0 || pin>=int(widths.size()) || count<=0 || count>capacity-active ||
        Count(count)>std::numeric_limits<Count>::max()-serial) return false;
    std::array<int,batch> addresses;
    while (count) {
      int size=std::min(count,batch);
      Count first=serial+1;
      for (int k=0;k<size;++k) {
        int i=free<0 ? directory.high : free;
        auto &slot=slots.at(i);
        require(!slot.id,"address in use");
        free=slot.next;
        slot={++serial,pin,-1};
        directory.changed(pin,i,1);
        addresses[k]=i;
      }
      engine::upload(edits,addresses.data(),size*sizeof(int));
      auto ctx=admit.make_context();
      ctx.set_arg_ndarray({0},edits);
      ctx.set_arg_int({1},size);
      ctx.set_arg_uint({2},first);
      ctx.set_arg_int({3},pin);
      ctx.set_arg_int({4},widths[pin]);
      for (int j=0;j<3;++j) ctx.set_arg_int({5+j},moving ? seed(pin,j) : 1);
      admit.launch(ctx);
      r.synchronize();
      active+=size;
      count-=size;
    }
    return true;
  }
  // Victim selection is fixture work. The owner retires only supplied
  // guarded addresses. Flush small batches without any per-pin roster.
  bool retire(Ticket h) {
    if (!current(h)) return false;
    drop(&h,1);
    return true;
  }
  void drop(const Ticket *tickets,int size) {
    std::array<int,batch> addresses;
    require(size>0 && size<=batch,"edit batch");
    for (int k=0;k<size;++k) {
      auto h=tickets[k];
      require(current(h),"retire stale ticket");
      addresses[k]=h.address;
      slots[h.address]={0,-1,free};
      free=h.address;
      directory.changed(h.pin,h.address,-1);
    }
    engine::upload(edits,addresses.data(),size*sizeof(int));
    auto ctx=release.make_context();
    ctx.set_arg_ndarray({0},edits);
    ctx.set_arg_int({1},size);
    release.launch(ctx);
    r.synchronize();
    active-=size;
  }

  // Membership changes are committed separately from ordinary ticks.
  void tick(bool all,bool init=false,bool counters=false) {
    require(!directory.dirty,"uncommitted membership");
    for (int phase:{0,1,2}) {
      for (int n=0;n<int(walks.size());++n) {
        if (!directory.count[n]) continue;
        auto &k=walks[n];
        launch(r,k,{init,all,n+2,phase,counters,1,0,0,0,directory.start[n],directory.start[n+1]});
        require(Access::code(k)==compiled[n],"replaced traversal");
        int id=compiled[n]->get_handle().value().get_launch_id();
        if (handles[n]<0) handles[n]=id;
        require(handles[n]==id,"replaced handle");
      }
      if (phase==1) launch(r,finish,{all,int(walks.size())+2});
    }
  }

  // Observer only. Keep every control and trial value for exact
  // comparisons across refused edits and for surviving addresses.
  static constexpr int packet=13,header=14,body=17,row=header+3*body;
  int fields() const { return int(widths.size())+2; }
  int records() const { return fields()*packet+capacity; }
  Code reader() {
    Emit b(r,layout);
    auto out=b.create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto ids=b.create_ndarray_arg_load({1},PrimitiveType::u64,1,0);
    auto write=[&](V at,V x){b.create_global_store(b.create_external_ptr(out,{at}),x);};
    {
      auto loop=b.create_range_for(b.get_int32(0),b.get_int32(fields()),false,r.cpu_threads());
      auto guard=b.get_loop_guard(loop);
      auto f=b.get_loop_index(loop);
      auto at=b.create_mul(f,b.get_int32(packet));
      int j=0;
      auto emit=[&](V x){write(b.create_add(at,b.get_int32(j++)),x);};
      for (auto x:layout.centre) emit(b.read(x,{f}));
      emit(b.read(layout.mass,{f}));
      for (auto v:{layout.wake,layout.touched,layout.examined,layout.visits,layout.reads})
        emit(b.real(b.read(v,{f})));
      emit(b.read(layout.weight,{f}));
      for (auto x:layout.moment) emit(b.read(x,{f}));
      require(j==packet,"packet stride");
    }
    {
      auto loop=b.create_range_for(b.get_int32(0),b.arg(2),false,r.cpu_threads());
      auto guard=b.get_loop_guard(loop);
      auto i=b.get_loop_index(loop);
      write(b.create_add(i,b.get_int32(fields()*packet)),b.real(b.read(layout.members,{i})));
    }
    auto &l=layout.cells.front();
    b.each(l,Traversal::Direct,[&](V i) {
      b.create_global_store(b.create_external_ptr(ids,{i}),b.read(l.id,{i}));
      auto at=b.create_add(b.get_int32(records()),b.create_mul(i,b.get_int32(row)));
      int k=0;
      auto emit=[&](V x){write(b.create_add(at,b.get_int32(k++)),x);};
      emit(b.real(b.read(layout.kind,{i})));
      emit(b.real(b.read(l.open,{i})));
      for (auto &v:{l.local,l.change,l.next,l.delta}) for (auto x:v) emit(b.read(x,{i}));
      for (int j=0;j<3;++j) {
        Ix ix{i,b.get_int32(j)};
        for (auto &v:{l.x,l.trial,l.offset,l.carry,l.target})
          for (auto x:v) emit(b.read(x,ix));
        emit(b.real(b.read(l.pending,ix)));
        emit(b.real(b.read(l.evaluated,ix)));
      }
      require(k==row,"cell stride");
    });
    return kernel(b,"pool_observer",{Param::array(PrimitiveType::f32),
                                    Param::array(PrimitiveType::u64),integer()});
  }
};

struct Snapshot {
  std::vector<Count> ids;
  std::vector<float> data;
};
struct Observer {
  Surface &s;
  Ndarray data,ids;
  explicit Observer(Surface &s):s(s),
      data(&s.r.program(),PrimitiveType::f32,{s.records()+Surface::row*s.capacity}),
      ids(&s.r.program(),PrimitiveType::u64,{s.capacity}) {}

  Snapshot capture() {
    Snapshot out;
    out.ids.resize(s.capacity);
    out.data.resize(s.records()+Surface::row*s.capacity);
    engine::upload(ids,out.ids.data(),out.ids.size()*sizeof(Count));
    engine::upload(data,out.data.data(),out.data.size()*sizeof(float));
    auto ctx=s.inspect.make_context();
    ctx.set_arg_ndarray({0},data);
    ctx.set_arg_ndarray({1},ids);
    ctx.set_arg_int({2},s.active);
    s.inspect.launch(ctx);
    s.r.synchronize();
    engine::readback(ids,out.ids.data(),out.ids.size()*sizeof(Count));
    engine::readback(data,out.data.data(),out.data.size()*sizeof(float));
    require(!s.directory.dirty && s.directory.start.back()==s.active,"stale interval");
    std::vector<bool> seen(s.capacity);
    for (int n=0;n<int(s.widths.size());++n) {
      for (int k=s.directory.start[n];k<s.directory.start[n+1];++k) {
        int i=int(out.data.at(s.fields()*Surface::packet+k));
        require(!seen.at(i) && s.slots[i].pin==n,"duplicate or foreign address");
        seen[i]=true;
      }
    }
    for (int i=0;i<s.capacity;++i) {
      auto &slot=s.slots[i];
      require(out.ids[i]==slot.id && seen[i]==bool(slot.id),"identity or missing address");
      if (!slot.id) continue;
      auto cell=out.data.data()+s.records()+i*Surface::row;
      require(cell[0]==slot.pin && cell[1]==(s.widths[slot.pin]>0),"wrong pin or cover");
    }
    return out;
  }
  const float *cell(const Snapshot &v,int i) const {
    return v.data.data()+s.records()+i*Surface::row;
  }
  void edited(const Snapshot &prior,const Snapshot &now,int added) const {
    int fresh=0;
    for (int i=0;i<s.capacity;++i) if (now.ids[i]) {
      auto p=cell(now,i);
      if (!prior.ids.empty() && prior.ids[i]==now.ids[i]) {
        require(std::equal(p,p+Surface::row,cell(prior,i)),"edit changed survivor state");
        continue;
      }
      ++fresh;
      auto pin=s.slots[i].pin;
      for (int k=2;k<Surface::row;++k) {
        int j=(k-Surface::header)/Surface::body;
        bool pose=k>=Surface::header && j<=s.widths[pin] && (k-Surface::header)%Surface::body<3;
        float value=pose ? (s.moving ? Surface::seed(pin,j) : 1) : 0;
        require(p[k]==value,"inherited history or wrong admission pose");
      }
    }
    require(fresh==added,"wrong replacement count");
  }

  // Recompute packet means from the actual post-tick poses. Count work
  // from counter deltas, never from the number of expected sources.
  void audit(const Snapshot &prior,const Snapshot &now) const {
    std::vector<int> reads(s.fields()),visits(s.fields());
    std::vector<std::array<double,3>> sums(s.fields());
    for (int i=0;i<s.capacity;++i) if (now.ids[i]) {
      int n=s.slots[i].pin,w=s.widths[n];
      auto p=cell(now,i)+Surface::header;
      auto packet=[&](int f,int first) {
        ++visits[f];
        for (int j=first;j<=w;++j) {
          ++reads[f];
          for (int a=0;a<3;++a) sums[f][a]+=p[j*Surface::body+a];
        }
      };
      packet(n+2,0);
      if (w) { packet(0,1); packet(1,1); }
    }
    int examined=0,entries=0,loads=0;
    for (int f=0;f<s.fields();++f) {
      auto at=f*Surface::packet;
      auto delta=[&](int j){return now.data[at+j]-prior.data[at+j];};
      int expected=f<2 ? 0 : s.directory.count[f-2];
      require(delta(6)==expected && delta(7)==visits[f] && delta(8)==reads[f],
              "packet work or definition occupancy");
      require(now.data[at+3]==reads[f],"wrong mass");
      for (int a=0;a<3;++a) {
        double mean=sums[f][a]/reads[f];
        double bound=s.moving ? (reads[f]+4)*std::numeric_limits<float>::epsilon()*32 : 0;
        require(std::abs(now.data[at+a]-mean)<=bound,"incoherent packet");
      }
      examined+=int(delta(6));
      entries+=int(delta(7));
      loads+=int(delta(8));
    }
    std::cout<<" examined="<<examined<<" visits="<<entries<<" xyz="<<loads
             <<" F="<<visits[1]<<"/"<<reads[1]<<" bodies="<<s.active+reads[1];
  }
};

int pooled(engine::Runtime &r,const std::string &mode) {
  bool moving=mode=="pool",mixed=mode=="pool-mixed",wide=mode=="pool-wide";
  require(moving || mixed || wide || mode=="pool-million","unknown pool case");
  int pins=moving || mixed ? 16 : 2;
  int capacity=pins==16 ? 1024 : wide ? 49154 : 400000;
  std::vector<int> recipe;
  for (int n=0;n<pins;++n) recipe.push_back(moving && n>=2 ? 0 : width(n));
  engine::SNodeTreeOwner tree;
  tree.program=&r.program();
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  Layout layout(*root,2,{capacity},pins,true);
  double setup=milliseconds([&] {
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    r.synchronize();
  });
  auto *original=tree.node;
  auto ids=r.issued_snode_ids();
  Meter meter(r);
  Surface s(r,layout,recipe,moving);
  Observer observer(s);
  engine::SNodeTreeOwner::Drain drain(tree);
  double build=milliseconds([&]{s.build();});
  std::cout<<"pool mode="<<mode<<" cuda="<<r.on_cuda()<<" workers="<<r.cpu_threads()
           <<" capacity="<<capacity<<" pins="<<pins<<" root_cell="<<tree.node->root()->cell_size_bytes
           <<" slot="<<sizeof(Slot)<<" tree_ms="<<setup<<" build_ms="<<build<<std::endl;
  meter.report(layout,*tree.node->root(),"setup",0,false);
  auto identity=[&] {
    auto c=meter.impl.compiler_ownership_counts(SIZE_MAX);
    int builds=pins+5;
    require(c.status==OwnershipCountStatus::Present &&
            c.pending_objects+c.loaded_objects==Count(builds),"pool build count");
    require(tree.node==original && r.issued_snode_ids()==ids &&
            r.program().get_snode_tree_size()==1,"replaced tree");
    require(std::set<int>(s.handles.begin(),s.handles.end()).size()==s.handles.size(),
            "shared traversal registration");
    std::cout<<" tree="<<tree.node->id()<<" snodes="<<ids<<" builds="<<builds<<" handles=";
    for (int handle:s.handles) std::cout<<handle<<",";
  };
  auto median=[&](bool all) {
    std::array<double,3> times;
    for (auto &t:times)
      t=milliseconds([&]{for (int j=0;j<5;++j) s.tick(all);})/5;
    std::sort(times.begin(),times.end());
    return times[1];
  };
  Snapshot previous;
  auto stage=[&](const char *name,int added,auto edit) {
    double mutation_ms=milliseconds(edit);
    double index_ms=milliseconds([&]{s.directory.refresh(r);});
    auto admitted=observer.capture();
    observer.edited(previous,admitted,added);
    previous={};
    double first=milliseconds([&]{s.tick(true,true);});
    s.tick(true,false,true);
    auto now=observer.capture();
    std::cout<<"stage "<<name<<" A="<<s.directory.count[0]<<" B="<<s.directory.count[1]
             <<" active="<<s.active<<" discovery="<<s.directory.high;
    observer.audit(admitted,now);
    identity();
    std::cout<<" edit_ms="<<mutation_ms<<" index_ms="<<index_ms<<" first_ms="<<first;
    // The moving witness keeps one advance between edits so that a
    // reused address has genuine nonzero history at retirement.
    if (!moving) {
      auto before=meter.sample();
      double loaded=median(true),clean=median(false);
      require(meter.sample().requested==before.requested,"tick allocated backing");
      std::cout<<" loaded_ms="<<loaded<<" clean_ms="<<clean;
      // Check a clean tick separately. It still enters each interval,
      // skips every packet, and clears each active evaluation flag.
      s.tick(false,false,true);
      previous=observer.capture();
      for (int n=0;n<pins;++n)
        now.data[(n+2)*Surface::packet+6]+=s.directory.count[n];
      for (int i=0;i<capacity;++i) if (now.ids[i]) {
        int base=s.records()+i*Surface::row+Surface::header;
        for (int j=0;j<=recipe[s.slots[i].pin];++j)
          now.data[base+(j+1)*Surface::body-1]=0;
      }
      require(previous.ids==now.ids && previous.data==now.data,"resting state changed");
    } else previous=std::move(now);
    std::cout<<std::endl;
    meter.report(layout,*tree.node->root(),name,s.active,false);
  };
  auto add=[&](int n,int k){require(s.add(n,k),"unexpected admission refusal");};
  auto move=[&](int from,int to,int count) {
    // Select victims by address for this study only. Neither the scan
    // nor any victim list is part of a tick.
    std::array<Ticket,Surface::batch> tickets;
    int used=0;
    for (int i=capacity-1;i>=0 && count;--i) {
      if (s.slots[i].pin!=from) continue;
      tickets[used++]={s.slots[i].id,i,from};
      --count;
      if (!count || used==Surface::batch) {
        s.drop(tickets.data(),used);
        if (to>=0) add(to,used);
        used=0;
      }
    }
    require(!count,"insufficient victims");
  };
  if (moving) {
    stage("start",142,[&] {
      add(0,64);
      add(1,64);
      for (int n=2;n<pins;++n) add(n,1);
    });
    stage("sixty_five",1,[&]{add(0,1);});
    stage("full",881,[&]{add(0,881);});
    auto last=capacity-1;
    Ticket a{s.slots[last].id,last,0};
    auto history=observer.cell(previous,last)[5];
    require(s.current(a) && history!=0,"missing live A history");
    auto serial=s.serial;
    require(!s.add(1,1) && s.serial==serial && s.active==capacity && s.free<0,
            "shared limit changed claims");
    auto refused=observer.capture();
    require(refused.ids==previous.ids && refused.data==previous.data,"refusal changed state");
    stage("retry",1,[&] {
      require(s.retire(a),"retirement");
      add(1,1);
      require(s.current({serial+1,last,1}) && !s.retire(a),"reaccepted A handle");
    });
    std::cout<<"refused B at "<<capacity<<", recycled address="<<last<<" from="<<a.id
             <<" history="<<history<<" to="<<s.slots[last].id<<" stale=refused"<<std::endl;
    stage("B_heavy",881,[&]{move(0,1,881);});
    stage("A_again",882,[&]{move(1,0,882);});
  } else if (mixed) {
    stage("light",40,[&]{for (int n=0;n<pins;++n) add(n,1+n%4);});
    stage("dense",984,[&]{for (int n=0;n<pins;++n) add(n,63-n%4);});
  } else {
    int small=wide ? 16385 : 16384;
    int change=capacity-2*small;
    stage("first",2,[&]{add(0,1);add(1,1);});
    if (!wide)
      stage("million",capacity-2,[&]{add(0,capacity/2-1);add(1,capacity/2-1);});
    stage("A_heavy",wide ? capacity-2 : change/2,[&] {
      if (wide) {add(0,capacity-small-1);add(1,small-1);}
      else move(1,0,change/2);
    });
    stage("B_heavy",change,[&]{move(0,1,change);});
    stage("A_again",change,[&]{move(1,0,change);});
    if (wide) {
      stage("sparse",0,[&] {
        move(0,-1,capacity-small-1);
        move(1,-1,small-1);
      });
      stage("refill",capacity-2,[&] {
        add(0,small-1);
        add(1,capacity-small-1);
      });
    }
  }
  return 0;
}
