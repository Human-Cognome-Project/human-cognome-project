// Explicit cost target only. Use the same SNode cells, field reducer
// and three-phase occurrence program as the paired controls.
namespace cost {
namespace {
using Timer=std::chrono::steady_clock;
template<class F> double milliseconds(F f) {
  auto start=Timer::now();
  f();
  return std::chrono::duration<double,std::milli>(Timer::now()-start).count();
}

struct List {
  int used,chunks;
  Count size,stride;
  Count bytes() const { return chunks*size*stride; }
};
struct Meter : prepared_test::Metrics {
  explicit Meter(engine::Runtime &r):Metrics(r,{}) {}
  void *rt() { return impl.get_runtime_executor()->get_llvm_runtime(); }
  List list(void *p) {
    return {query<int>("ListManager_get_num_elements",p),
            query<int>("ListManager_get_num_active_chunks",p),
            query<Count>("ListManager_get_max_num_elements_per_chunk",p),
            query<Count>("ListManager_get_element_size",p)};
  }
  List traversal(SNode &node) {
    return list(query<void *>("LLVMRuntime_get_element_lists",rt(),node.id));
  }
  Count report(Layout &layout,SNode &root,const std::string &stage,int live,bool listed) {
    auto base=traversal(root);
    require(base.used==1 && base.stride==64,"root traversal record");
    auto s=sample();
    Count data=0,free=0,recycled=0,branches=0;
    int records=0,high=0,available=0,chunks=0;
    for (auto &l:layout.cells) {
      auto t=traversal(l.lanes);
      auto a=query<void *>("LLVMRuntime_get_node_allocators",rt(),l.lanes.id);
      auto d=list(query<void *>("NodeManager_get_data_list",a));
      auto f=list(query<void *>("NodeManager_get_free_list",a));
      auto r=list(query<void *>("NodeManager_get_recycled_list",a));
      int consumed=query<int>("NodeManager_get_free_list_used",a);
      require(t.used==(listed ? (l.limit+1023)/1024 : 0),"unexpected traversal range count");
      require(f.size==d.size && r.size==d.size && f.stride==4 && r.stride==4 &&
              d.stride==Count(l.lanes.cell_size_bytes) && !r.used,"allocator shape");
      require(d.chunks==int((d.used+d.size-1)/d.size),"chunk rounding");
      if (&l==&layout.cells.front())
        std::cout<<"sample "<<stage<<" record="<<base.stride<<" per_list="<<base.size
                 <<" stride="<<d.stride<<" per_node="<<d.size<<" first_data="<<d.used
                 <<" first_free="<<f.used<<" first_cursor="<<consumed;
      data+=d.bytes();
      high+=d.used;
      chunks+=d.chunks;
      free+=f.bytes();
      available+=std::max(0,f.used-consumed);
      recycled+=r.bytes();
      records+=t.used;
      branches+=t.bytes();
    }
    require(high-available==live,"allocated cell accounting");
    auto bytes=base.bytes()+branches+data+free+recycled;
    std::cout<<" live="<<live<<" high="<<high<<" available="<<available
             <<" records="<<records<<" root="<<base.bytes()<<" branches="<<branches
             <<" data_chunks="<<chunks<<" data="<<data<<" free="<<free
             <<" recycled="<<recycled<<" backing="<<bytes<<" requested="<<s.requested
             <<" pool_calls="<<s.pool.allocation_calls<<" pool_reserved="<<s.pool.reserved_bytes
             <<std::endl;
    return bytes;
  }
};

Param integer() { return Param::scalar(PrimitiveType::i32); }
Code kernel(Emit &b,const std::string &name,const std::vector<Param> &params) {
  return Code(b.r,name,b.extract_ir(),params,engine::MathMode::Strict);
}
void launch(engine::Runtime &r,Code &k,std::initializer_list<int> args) {
  auto ctx=k.make_context();
  int index=0;
  for (int x:args) ctx.set_arg_int({index++},x);
  k.launch(ctx);
  r.synchronize();
}

// Batch setup and removal avoid one host admission per occurrence.
// Each pin has one or two unit children and one retained residual.
int width(int n) { return 2-n%2; }
Code mutation(engine::Runtime &r,Layout &l,int n,bool remove) {
  auto &cell=l.cells[n];
  Emit b(r,l);
  auto loop=b.create_range_for(b.arg(0),b.arg(1),false,r.cpu_threads());
  {
    auto scope=b.get_loop_guard(loop);
    auto i=b.get_loop_index(loop);
    if (remove) {
      auto ptr=b.create_global_ptr(&cell.lanes,{i});
      ptr->is_cell_access=true;
      b.insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&cell.lanes,ptr));
    } else {
      auto id=b.create_add(b.create_cast(i,PrimitiveType::u64),b.get_uint64((Count(n)+1)<<40));
      b.write(cell.id,{i},id);
      b.write(cell.open,{i},b.get_int32(1));
      for (int j=0;j<=width(n);++j)
        for (auto x:cell.x) b.write(x,{i,b.get_int32(j)},b.get_float32(1));
    }
  }
  return kernel(b,(remove ? "drop_" : "add_")+std::to_string(n),{integer(),integer()});
}

// Probe scheduling independently of the timed programs. Only active
// coordinates write a tag. The final partial range has holes and a live end.
void schedule(engine::Runtime &r,Layout &l,Meter &m) {
  for (int n=0;n<int(l.cells.size());++n) {
    auto &c=l.cells[n];
    auto add=mutation(r,l,n,false);
    launch(r,add,{0,c.limit-2});
    launch(r,add,{c.limit-1,c.limit});
    for (auto method:{Traversal::Direct,Traversal::Adaptive,Traversal::Single}) {
      Emit b(r,l);
      auto out=b.create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
      b.each(c,method,[&](V i) {
        auto tid=b.insert(Stmt::make_typed<InternalFuncStmt>("linear_thread_idx",Ix{}));
        b.create_global_store(b.create_external_ptr(out,{i}),b.create_add(tid,b.get_int32(1)));
      });
      std::string label=method==Traversal::Direct ? "bounds" :
                        method==Traversal::Adaptive ? "adaptive" : "single";
      label+="_"+std::to_string(c.limit);
      auto k=kernel(b,label,{Param::array(PrimitiveType::i32)});
      std::vector<int> tags(c.limit+1);
      Ndarray array(&r.program(),PrimitiveType::i32,{int(tags.size())});
      auto ctx=k.make_context();
      ctx.set_arg_ndarray({0},array);
      for (int pass=0;pass<3;++pass) {
        std::fill(tags.begin(),tags.end(),0);
        engine::upload(array,tags.data(),tags.size()*sizeof(int));
        k.launch(ctx);
        r.synchronize();
        engine::readback(array,tags.data(),tags.size()*sizeof(int));
        std::set<int> workers;
        for (int i=0;i<=c.limit;++i) {
          require(bool(tags[i])==(i<c.limit && i!=c.limit-2),"scheduler tail or hole");
          if (tags[i]) workers.insert(tags[i]-1);
        }
        auto t=m.traversal(c.lanes);
        require(t.used==(method==Traversal::Direct ? 0 : (c.limit+1023)/1024),"list size");
        std::cout<<"scheduler "<<label<<" records="<<t.used<<" bytes="<<t.bytes()
                 <<" active="<<c.limit-1<<" workers="<<workers.size()
                 <<" last_worker="<<tags[c.limit-1]-1<<" worker0="<<std::count(tags.begin(),tags.end(),1)
                 <<std::endl;
      }
    }
  }
}

// Allocation probe. One compiled program per branch in each treatment.
// Constant unit poses make mass and XYZ exact through all growth steps.
void measure(engine::Runtime &r,Layout &l,Meter &meter,SNode &root,bool listed,bool many,int ramp) {
  int count=int(l.cells.size());
  std::vector<Code> add,drop,walk;
  Code finish,read;
  auto compile=milliseconds([&] {
    for (int n=0;n<count;++n) {
      add.push_back(mutation(r,l,n,false));
      drop.push_back(mutation(r,l,n,true));
      Emit b(r,l);
      b.walk(l.cells[n],width(n),true,0,2,listed ? Traversal::Adaptive : Traversal::Direct);
      walk.push_back(kernel(b,"tick_"+std::to_string(n),std::vector<Param>(9,integer())));
    }
    Emit f(r,l),o(r,l);
    f.finish();
    finish=kernel(f,"finish",{integer(),integer()});
    auto out=o.create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto fields=o.create_range_for(o.get_int32(0),o.get_int32(count+2),false,r.cpu_threads());
    {
      auto guard=o.get_loop_guard(fields);
      auto i=o.get_loop_index(fields);
      int column=0;
      for (auto leaf:{l.mass,l.centre[0],l.centre[1],l.centre[2]}) {
        auto at=o.create_add(i,o.get_int32((count+2)*column++));
        o.create_global_store(o.create_external_ptr(out,{at}),o.read(leaf,{i}));
      }
    }
    read=kernel(o,"check_packets",{Param::array(PrimitiveType::f32)});
  });
  std::cout<<"build_ms="<<compile<<" walks="<<walk.size()<<std::endl;
  auto tick=[&](bool all,bool init) {
    for (int phase:{0,1,2}) {
      for (int n=0;n<count;++n) launch(r,walk[n],{init,all,n+2,phase,0,1,0,0,0});
      if (phase==1) launch(r,finish,{all,count+2});
    }
  };
  std::vector<float> result(4*(count+2));
  Ndarray array(&r.program(),PrimitiveType::f32,{int(result.size())});
  std::vector<int> live(count);
  auto stage=[&](const char *label,int size) {
    int active=0,units=0;
    auto edit=milliseconds([&] {
      for (int n=0;n<count;++n) {
        int next=many ? std::min(size,1+n%4) : std::min(size,l.cells[n].limit);
        // Bound individual allocation bursts on the million-body ramp.
        int batch=ramp ? ramp : size;
        for (int start=live[n];start<next;start+=batch)
          launch(r,add[n],{start,std::min(next,start+batch)});
        if (next<live[n]) launch(r,drop[n],{next,live[n]});
        live[n]=next;
        active+=next;
        units+=width(n)*next;
      }
    });
    double initial=milliseconds([&]{tick(true,true);});
    auto before=meter.report(l,root,label,active,listed);
    auto check=[&] {
      auto ctx=read.make_context();
      ctx.set_arg_ndarray({0},array);
      read.launch(ctx);
      r.synchronize();
      engine::readback(array,result.data(),result.size()*sizeof(float));
      for (int f=0;f<count+2;++f) {
        auto expected=f<2 ? units : (width(f-2)+1)*live[f-2];
        require(result[f]==expected,"wrong packet mass");
        for (int a=1;a<=3;++a)
          require(result[a*(count+2)+f]==1,"wrong packet centre");
      }
    };
    check();
    tick(true,false);
    auto sample=meter.sample();
    auto timed=[&](bool all) {
      std::array<double,3> times;
      for (double &time:times)
        time=milliseconds([&] { for (int i=0;i<5;++i) tick(all,false); })/5;
      std::sort(times.begin(),times.end());
      check();
      return times[1];
    };
    double loaded=timed(true),clean=timed(false);
    auto after=meter.sample();
    require(after.requested==sample.requested && before==meter.report(l,root,"steady",active,listed),
            "recurring allocation");
    std::cout<<"work "<<label<<" active="<<active<<" bodies="<<active+units
             <<" shared_entries="<<3*active<<" shared_xyz="<<active+3*units
             <<" edit_ms="<<edit<<" first_ms="<<initial<<" loaded_ms="<<loaded
             <<" clean_ms="<<clean<<" pool_delta="<<after.pool.allocation_calls-sample.pool.allocation_calls
             <<std::endl;
  };
  stage("first",1);
  if (ramp) {
    stage("million",200000);
    return;
  }
  if (many) stage("mixed",4);
  else for (int size:{1024,1025,16384,16385,32769})
    stage(std::to_string(size).c_str(),size);
  stage("retire",1);
  stage("reuse",many ? 4 : 32769);
}

#include "surface.inc"
#include "composition.inc"
#include "cover_native.inc"
#include "cover_frontier.inc"
#include "cover_study.inc"
#include "retained.inc"
} // namespace

int exchange(int argc,char **argv) {
  if (argc>=4 && std::string(argv[3])=="retained") return cover::retained::drive(argc,argv);
  if (argc==4 && std::string(argv[3])=="seed") { seed_live(); return 0; }
  if (argc==4 && std::string(argv[3])=="catalogue-probe") { catalogue_probe(); return 0; }
  if (argc==4) { manage_roster(argv[3]); return 0; }
  return cover::drive(argc,argv);
}
int traversal(int argc,char **argv) {
  require(argc>=5,"workers traversal cpu/cuda schedule/wide/mixed/million");
  int workers=std::stoi(argv[1]);
  std::string backend=argv[3],mode=argv[4];
  require((workers==1 || workers==2) && (backend=="cpu" || backend=="cuda"),"backend");
  cuda=backend=="cuda";
  bool scheduling=mode=="schedule";
  bool many=mode=="mixed" || mode=="mixed-list";
  bool million=mode=="million" || mode=="million-list" || mode=="million-batched";
  bool listed=mode=="wide-list" || mode=="mixed-list" || mode=="million-list";
  bool delta=mode=="delta" || mode=="retain" || mode=="rebuild" || mode=="correct" ||
             mode=="product" || mode=="difference" || mode=="products" || mode=="ordered";
  bool compose=mode=="compose" || delta;
  require(compose || argc==5,"unexpected arguments");
  bool pool=mode.rfind("pool",0)==0;
  require(compose || pool || scheduling || many || million || mode=="wide" || listed,"traversal mode");
  struct Restore {
    CompileConfig saved{default_compile_config};
    ~Restore() { default_compile_config=saved; }
  } restore;
  default_compile_config.print_kernel_llvm_ir_optimized=scheduling && !cuda;
  engine::InstanceSettings settings;
  // The live study accepts the fork's two LLVM capacity settings.
  settings.read_environment=compose;
  settings.cpu_threads=workers;
  settings.cuda=cuda;
  if (delta) return composition::compare_deltas(settings,argc,argv);
  engine::Runtime runtime(settings);
  require(runtime.on_cuda()==cuda && runtime.cpu_threads()==workers,"backend mismatch");
  if (compose) return composition::study(runtime,argc,argv);
  if (pool) return pooled(runtime,mode);
  auto limits=scheduling ? std::vector<int>{8,3,2051} :
              million ? std::vector<int>(2,200000) :
              many ? std::vector<int>(16,64) : std::vector<int>{32769,16385};
  engine::SNodeTreeOwner tree;
  tree.program=&runtime.program();
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  Layout l(*root,2,limits);
  double setup=milliseconds([&] {
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    runtime.synchronize();
  });
  engine::SNodeTreeOwner::Drain drain(tree);
  Meter meter(runtime);
  std::cout<<"run "<<backend<<" workers="<<workers<<" mode="<<mode<<" tree_ms="<<setup
           <<" root_cell="<<tree.node->root()->cell_size_bytes<<" ids="<<runtime.issued_snode_ids()
           <<std::endl;
  meter.report(l,*tree.node->root(),"setup",0,false);
  if (scheduling) schedule(runtime,l,meter);
  else {
    int ramp=million ? (mode=="million-batched" ? 1024 : 16384) : 0;
    measure(runtime,l,meter,*tree.node->root(),listed,many,ramp);
  }
  return 0;
}

} // namespace cost
