// A bounded Warm v3 family with a residual part, repeated exposed units
// and two shared definition fields. No assembled projection in execution.
#include "comparison.h"
#include "engine/snode_tree_owner.h"
#include "engine/transfer.h"
#include "field/numeric_ir.h"
#include "prepared_metrics.h"
#include "taichi/ir/transforms.h"
#include "taichi/codegen/compiled_kernel_data.h"
#include <algorithm>
#include <fstream>
#include <iostream>

namespace engine::testing {
struct CompiledKernelAccess {
  static const auto *code(const CompiledKernel &k) { return &k.compiled_data(); }
};
}

namespace comparison {
namespace {
using namespace taichi::lang;
using engine::Param;
using Code=engine::CompiledKernel;
using V=Stmt *;
using Vec=std::array<V,3>;
using Ix=std::vector<V>;
using Triple=std::array<SNode *,3>;

#ifdef HCP_COST
// Isolate requested allocations of a detached copy from the actual run.
// Includes dynamic vectors and map nodes, excludes inline sizeof(T).
template<class T> void measure_copy(const T &object,const char *label) {
  cost::allocations(true,label);
  T copy=object;
  cost::allocations(false,label);
  std::cout<<label<<" inline="<<sizeof(copy)<<'\n';
}
#endif

// Construct one validated Warm fixture shared by the two independent tests.
// Lowering needs the pin and constituent list, not the per-entry projection.
Study repeated(int n,int width,bool edits) {
  auto pin=[](int i) {
    return warm::Uuid("00000000-0000-4000-8000-"+std::to_string(200000000000LL+i));
  };
  Study study;
  auto &b=study.input.bundle;
  b=fixture(false,false).bundle;
  b.ref={pin(width),pin(100+width*100+n)};
  b.focal_fields.clear();
  auto parent=b.tools[1];
  parent.ref=b.tools.at(width+1).ref;
  b.tools.resize(2);
  const auto unit=b.tools[0].ref, residual=b.tools[1].ref;
  parent.ref.revision=pin(10+width);
  parent.mass=width+1;
  for (int j=0;j<=width;++j)
    parent.parents.push_back({j==width ? residual : unit,unsigned(j),{},1});
  b.tools.push_back(parent);
  b.structural_occurrences.clear();
  b.selections.clear();
  for (int i=0;i<n;++i) {
    Count entry=(Count(1)<<40)+3*i+7;
    Id root{entry,{}};
    b.selections.push_back({entry,warm::Exposure::Parts,{root}});
    b.structural_occurrences.push_back({root,parent.ref.object,0});
    float x=float(i*4+1);
    study.input.pose[root]={x,float(i),-x};
    for (auto &edge:parent.parents) {
      Id part{entry,{edge.ordinal}};
      b.structural_occurrences.push_back({part,edge.target.object,0});
      if (int(edge.ordinal)==width) continue;
      b.selections.back().parts.push_back(part);
      float d=n==1 ? 0.f : float(3*int(edge.ordinal)-1);
      study.input.pose[part]={x+d,float(i)-d,-x+d};
    }
  }
  warm::validate(b);
  const Action tick{"tick",{},Outcome::Applied,{},true};
  study.actions={tick,tick};
  if (edits) {
    auto entry=b.selections.back().entry;
    Paths open;
    for (auto &part:b.selections.back().parts) open.push_back(part.path);
    study.actions.push_back({"fold",{},Outcome::Applied,{},false,Roster::Keep,entry});
    study.actions.push_back(tick);
    study.actions.push_back({"open",open,Outcome::Applied,{},false,Roster::Keep,entry});
    study.actions.push_back(tick);
    study.actions.push_back(tick);
  }
  return study;
}

SNode *place(SNode &p,DataType t=PrimitiveType::f32) {
  auto &v=p.insert_children(SNodeType::place);
  v.dt=t;
  return &v;
}
Triple triple(SNode &p) { return {place(p),place(p),place(p)}; }
struct Layout {
  SNode &lanes,&bodies,&order,&shared;
  SNode *id,*open,*width,*slot,*pending,*evaluated,*wake,*mass;
  Triple x,trial,offset,carry,target,local,change,next,delta,centre;
  Layout(SNode &r,int capacity,int parts)
      :lanes(r.pointer(Axis(0),capacity)),bodies(lanes.dense(Axis(1),parts+1)),
       order(r.dense(Axis(0),capacity)),shared(r.dense(Axis(0),2)),
       id(place(lanes,PrimitiveType::u64)),open(place(lanes,PrimitiveType::i32)),
       width(place(lanes,PrimitiveType::i32)),slot(place(order,PrimitiveType::i32)),
       pending(place(bodies,PrimitiveType::i32)),evaluated(place(bodies,PrimitiveType::i32)),
       wake(place(shared,PrimitiveType::i32)),mass(place(shared)),
       x(triple(bodies)),trial(triple(bodies)),offset(triple(bodies)),
       carry(triple(bodies)),target(triple(bodies)),local(triple(lanes)),
       change(triple(lanes)),next(triple(lanes)),delta(triple(lanes)),centre(triple(shared)) {}
};

struct Emit : IRBuilder {
  engine::Runtime &r;
  Layout &l;
  Emit(engine::Runtime &r,Layout &l):r(r),l(l) {}
  V arg(int i) { return create_arg_load({i},PrimitiveType::i32,false,0); }
  V read(SNode *v,const Ix &ix) { return create_global_load(create_global_ptr(v,ix)); }
  void write(SNode *v,const Ix &ix,V t) { create_global_store(create_global_ptr(v,ix),t); }
  V flag(SNode *v,const Ix &ix) { return create_cmp_ne(read(v,ix),get_int32(0)); }
  void bit(SNode *v,const Ix &ix,V b) { write(v,ix,create_select(b,get_int32(1),get_int32(0))); }
  V either(V a,V b) { return create_logical_or(a,b); }
  V nz(V a) { return create_cmp_ne(a,get_float32(0)); }
  V real(V a) { return create_cast(a,PrimitiveType::f32); }
  V any(Vec a) { return either(nz(a[0]),either(nz(a[1]),nz(a[2]))); }

  void admit() {
    auto i=arg(0);
    write(l.slot,{arg(1)},i);
    write(l.id,{i},create_arg_load({2},PrimitiveType::u64,false,0));
    write(l.width,{i},arg(3));
    write(l.open,{i},get_int32(1));
    auto input=create_ndarray_arg_load({4},PrimitiveType::f32,1,0);
    for (int a=0;a<3;++a) write(l.change[a],{i},get_float32(0));
    auto loop=create_range_for(get_int32(0),create_add(arg(3),get_int32(1)),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto j=get_loop_index(loop);
    for (int a=0;a<3;++a) {
      auto at=create_add(create_mul(j,get_int32(3)),get_int32(a));
      write(l.x[a],{i,j},create_global_load(create_external_ptr(input,{at})));
    }
  }
  void retire() {
    auto ptr=create_global_ptr(&l.lanes,{arg(0)});
    ptr->is_cell_access=true;
    insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&l.lanes,ptr));
  }
  void expose() {
    auto i=arg(0),show=arg(1);
    write(l.open,{i},show);
    for (int a=0;a<3;++a) write(l.change[a],{i},get_float32(0));
    auto loop=create_range_for(get_int32(1),create_add(read(l.width,{i}),get_int32(1)),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto j=get_loop_index(loop);
    for (int a=0;a<3;++a) {
      auto p=read(l.x[a],{i,get_int32(0)}),x=read(l.x[a],{i,j});
      auto offset=read(l.offset[a],{i,j});
      write(l.offset[a],{i,j},create_select(show,offset,create_sub(x,p)));
      write(l.x[a],{i,j},create_select(show,create_add(p,offset),x));
    }
  }

  // One specialization per parent pin. Each repeated child is one
  // unit. The undisclosed final unit stays with its parent.
  void walk(int width) {
    auto initialize=arg(0),all=arg(1);
    auto loop=create_struct_for(&l.lanes,false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto i=get_loop_index(loop,0);
    auto open=flag(l.open,{i});
    auto w=get_float32(width),mass=get_float32(width+1);
    Vec carry{get_float32(0),get_float32(0),get_float32(0)};
    auto body=[&](int j) {
      Ix ix{i,get_int32(j)};
      auto active=either(all,either(flag(l.pending,ix),any(carry)));
      auto evaluate=create_logical_and(create_cmp_eq(initialize,get_int32(0)),active);
      bit(l.evaluated,ix,evaluate);
      for (int a=0;a<3;++a) {
        auto x=read(l.x[a],ix);
        write(l.trial[a],ix,x);
        write(l.carry[a],ix,carry[a]);
        auto selected=get_if_guard(create_if(evaluate),true);
        auto unit=create_sub(read(l.centre[a],{get_int32(0)}),x);
        auto group=create_sub(read(l.centre[a],{get_int32(1)}),x);
        V correction;
        if (j) {
          auto local=create_sub(read(l.local[a],{i}),x);
          correction=create_div(create_add(create_add(unit,group),local),get_float32(3));
          correction=create_select(nz(carry[a]),create_add(correction,carry[a]),correction);
        } else {
          auto exposed=create_add(group,create_mul(mass,read(l.change[a],{i})));
          auto folded=create_add(create_mul(w,unit),create_mul(mass,group));
          correction=create_div(create_select(open,exposed,folded),
                                create_select(open,create_add(get_float32(1),mass),create_add(w,mass)));
        }
        auto target=create_add(x,correction);
        write(l.target[a],ix,target);
        write(l.trial[a],ix,field::detail::publish_retained_float(*this,target));
      }
      if (!j) for (int a=0;a<3;++a)
        carry[a]=create_sub(read(l.trial[a],ix),read(l.x[a],ix));
    };
    body(0);
    auto exposed=get_if_guard(create_if(open),true);
    for (int j=1;j<=width;++j) body(j);
    for (int a=0;a<3;++a) {
      auto mean=[&](SNode *v,bool relative) {
        auto at=[&](int j)->V {
          auto x=read(v,{i,get_int32(j)});
          return relative ? create_sub(x,read(v,{i,get_int32(0)})) : x;
        };
        auto anchor=at(1);
        V sum=get_float32(0);
        for (int j=1;j<=width;++j) sum=create_add(sum,create_sub(at(j),anchor));
        return create_add(anchor,create_div(sum,w));
      };
      auto delta=create_sub(mean(l.trial[a],true),mean(l.x[a],true));
      write(l.next[a],{i},mean(l.trial[a],false));
      write(l.delta[a],{i},create_select(initialize,read(l.change[a],{i}),delta));
    }
  }

  // Use declared source rank, independent of pointer activation order.
  // Both reductions use the same loop. Field 0 credits only repeated
  // units. Field 1 also credits the parent's residual.
  void reduce() {
    auto count=arg(0);
    auto fields=create_range_for(get_int32(0),get_int32(2),false,r.cpu_threads());
    auto scope=get_loop_guard(fields);
    auto f=get_loop_index(fields);
    auto first=read(l.slot,{get_int32(0)});
    auto skip=create_logical_and(create_cmp_eq(f,get_int32(0)),flag(l.open,{first}));
    Vec anchor;
    std::array<AllocaStmt *,3> sum;
    auto mass=create_local_var(PrimitiveType::f32);
    create_local_store(mass,get_float32(0));
    for (int a=0;a<3;++a) {
      anchor[a]=read(l.trial[a],{first,create_select(skip,get_int32(1),get_int32(0))});
      sum[a]=create_local_var(PrimitiveType::f32);
      create_local_store(sum[a],get_float32(0));
    }
    {
      auto ranks=create_range_for(get_int32(0),count,false,1);
      auto rank=get_loop_guard(ranks);
      auto i=read(l.slot,{get_loop_index(ranks)});
      auto open=flag(l.open,{i});
      auto width=read(l.width,{i});
      auto n=create_select(open,create_add(width,get_int32(1)),get_int32(1));
      auto from=create_select(open,create_sub(get_int32(1),f),get_int32(0));
      auto parts=create_range_for(from,n,false,1);
      auto part=get_loop_guard(parts);
      auto j=get_loop_index(parts);
      auto weight=real(create_select(open,get_int32(1),create_add(width,f)));
      create_local_store(mass,create_add(create_local_load(mass),weight));
      for (int a=0;a<3;++a) {
        auto diff=create_sub(read(l.trial[a],{i,j}),anchor[a]);
        create_local_store(sum[a],create_add(create_local_load(sum[a]),create_mul(weight,diff)));
      }
    }
    auto total=create_local_load(mass);
    V changed=create_cmp_ne(read(l.mass,{f}),total);
    write(l.mass,{f},total);
    for (int a=0;a<3;++a) {
      auto next=create_add(anchor[a],create_div(create_local_load(sum[a]),total));
      changed=either(changed,create_cmp_ne(next,read(l.centre[a],{f})));
      write(l.centre[a],{f},next);
    }
    bit(l.wake,{f},changed);
  }

  void publish() {
    auto edit=arg(0);
    auto loop=create_struct_for(&l.lanes,false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto i=get_loop_index(loop,0);
    auto open=flag(l.open,{i});
    V local=get_int32(0),self=get_int32(0);
    for (int a=0;a<3;++a) {
      auto next=read(l.next[a],{i}),d=read(l.delta[a],{i});
      local=either(local,create_cmp_ne(next,read(l.local[a],{i})));
      self=either(self,either(nz(d),nz(read(l.change[a],{i}))));
      write(l.local[a],{i},next);
      write(l.change[a],{i},d);
    }
    auto n=create_select(open,create_add(read(l.width,{i}),get_int32(1)),get_int32(1));
    auto parts=create_range_for(get_int32(0),n,false,1);
    auto part=get_loop_guard(parts);
    auto j=get_loop_index(parts);
    auto root=create_cmp_eq(j,get_int32(0));
    V wake=either(edit,flag(l.wake,{get_int32(1)}));
    wake=either(wake,create_logical_and(either(create_cmp_ne(j,get_int32(0)),
                create_cmp_eq(open,get_int32(0))),flag(l.wake,{get_int32(0)})));
    wake=either(wake,create_logical_and(open,either(local,create_logical_and(root,self))));
    for (int a=0;a<3;++a) {
      auto next=read(l.trial[a],{i,j});
      wake=either(wake,either(nz(read(l.carry[a],{i,j})),create_cmp_ne(next,read(l.x[a],{i,j}))));
      write(l.x[a],{i,j},next);
    }
    bit(l.pending,{i,j},wake);
  }

  // Test-only fixed reader. Read the same order vector as the gather.
  void observe(int parts) {
    auto out=create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto tags=create_ndarray_arg_load({1},PrimitiveType::u64,1,0);
    auto count=arg(2);
    auto put=[&](V at,V v){ create_global_store(create_external_ptr(out,{at}),v); };
    for (int f=0;f<2;++f) {
      for (int a=0;a<3;++a) put(get_int32(4*f+a),read(l.centre[a],{get_int32(f)}));
      put(get_int32(4*f+3),read(l.mass,{get_int32(f)}));
    }
    {
      auto loop=create_struct_for(&l.lanes,false,r.cpu_threads());
      auto scope=get_loop_guard(loop);
      auto i=get_loop_index(loop,0);
      create_global_store(create_external_ptr(tags,{i}),read(l.id,{i}));
    }
    auto ranks=create_range_for(get_int32(0),count,false,r.cpu_threads());
    auto scope=get_loop_guard(ranks);
    auto rank=get_loop_index(ranks);
    auto i=read(l.slot,{rank});
    auto base=create_mul(rank,get_int32(stride(parts)));
    int offset=8;
    auto emit=[&](V v){ put(create_add(base,get_int32(offset++)),v); };
    emit(real(i));
    emit(real(read(l.open,{i})));
    emit(real(read(l.width,{i})));
    for (auto v:l.local) emit(read(v,{i}));
    for (auto v:l.change) emit(read(v,{i}));
    for (int j=0;j<=parts;++j) {
      Ix ix{i,get_int32(j)};
      for (auto &t:{l.x,l.carry,l.target,l.offset}) for (auto v:t) emit(read(v,ix));
      emit(real(read(l.evaluated,ix)));
      emit(real(read(l.pending,ix)));
    }
    require(offset==8+stride(parts),"reader stride");
  }
  static int stride(int parts) { return 9+14*(parts+1); }
};

struct Claim { Count entry,version; int lane; };

struct Owner {
  engine::Runtime &runtime;
  Layout &layout;
  int capacity,parts;
  bool dump;
  Code admit,release,expose,gather,publish,reader;
  std::vector<Claim> ordered;
  Count serial{};
  int builds{};
  using Access=engine::testing::CompiledKernelAccess;
  struct Definition {
    warm::ToolRef parent,unit;
    int width;
    Code walk;
    const CompiledKernelData *data;
    int handle{-1};
  };

  const CompiledKernelData *bound{};

  Code compile(Emit &ir,const std::string &name,const std::vector<Param> &args={}) {
    auto body=ir.extract_ir();
    if (dump) {
      std::string text;
      irpass::print(body.get(),&text);
      std::ofstream out(name+".tir");
      out<<text;
      require(bool(out),"write IR");
    }
    ++builds;
    std::cout<<"build "<<builds<<" "<<name<<std::endl;
    Code kernel(runtime,name,std::move(body),args,engine::MathMode::Strict);
    if (dump) artifact(kernel,name);
    return kernel;
  }
  static void artifact(const Code &kernel,const std::string &name) {
    std::ofstream out(name+".tic",std::ios::binary);
    require(Access::code(kernel)->dump(out)==CompiledKernelData::Err::kNoError && out.good(),
            "compiled artifact");
  }

  Owner(engine::Runtime &r,Layout &l,int capacity,int parts,bool dump)
      :runtime(r),layout(l),capacity(capacity),parts(parts),dump(dump) {
    ordered.reserve(capacity);
    auto integer=Param::scalar(PrimitiveType::i32);
    Emit a(r,l),b(r,l),c(r,l),d(r,l),e(r,l),f(r,l);
    a.admit();
    admit=compile(a,"reuse_init",{integer,integer,Param::scalar(PrimitiveType::u64),integer,
                                  Param::array(PrimitiveType::f32)});
    b.retire();
    release=compile(b,"reuse_release",{integer});
    c.expose();
    expose=compile(c,"reuse_expose",{integer,integer});
    d.reduce();
    gather=compile(d,"reuse_shared",{integer});
    e.publish();
    publish=compile(e,"reuse_publish",{integer});
    f.observe(parts);
    reader=compile(f,"reuse_diagnostic",{Param::array(PrimitiveType::f32),
                                         Param::array(PrimitiveType::u64),integer});
  }

  Definition specialize(const warm::Bundle &b,const std::string &name) {
    const auto &root=b.tools.back();
    int width=int(root.parents.size())-1;
    require(width>0 && width<=parts && *root.mass==Count(width+1),"definition capacity");
    const auto unit=root.parents.front().target;
    for (int j=0;j<=width;++j) {
      auto &edge=root.parents[j];
      require(edge.ordinal==unsigned(j) && edge.contribution==1 &&
              (edge.target==unit)==(j<width),"expected repeated units followed by residual");
    }
    Emit ir(runtime,layout);
    ir.walk(width);
    auto integer=Param::scalar(PrimitiveType::i32);
    auto k=compile(ir,name,{integer,integer});
    auto *data=Access::code(k);
    return {root.ref,unit,width,std::move(k),data};
  }

  Count compiled() const {
    auto &p=*static_cast<LlvmProgramImpl *>(runtime.program().get_program_impl());
    auto c=p.compiler_ownership_counts(SIZE_MAX);
    require(c.status==OwnershipCountStatus::Present,"compiler counts unavailable");
    return c.pending_objects+c.loaded_objects;
  }
  void launch(Code &k,std::initializer_list<int> args) {
    auto ctx=k.make_context();
    int n=0;
    for (int v:args) ctx.set_arg_int({n++},v);
    k.launch(ctx);
    runtime.synchronize();
  }
  template<class T>
  std::unique_ptr<Ndarray> bind(LaunchContextBuilder &ctx,int index,DataType type,std::vector<T> &v) {
    std::vector<int> shape{int(v.size())};
    if (runtime.on_cuda()) {
      auto array=std::make_unique<Ndarray>(&runtime.program(),type,shape);
      engine::upload(*array,v.data(),v.size()*sizeof(T));
      ctx.set_arg_ndarray({index},*array);
      return array;
    }
    ctx.set_arg_external_array_with_shape({index},reinterpret_cast<uintptr_t>(v.data()),
                                           v.size()*sizeof(T),{int(v.size())});
    return {};
  }

  void add(const Definition &def,const Input &in,int rank,int lane) {
    require(lane>=0 && lane<capacity && rank==int(ordered.size()) &&
            (!bound || bound==def.data) && in.bundle.tools.back().ref==def.parent,"admission capacity or pin");
    auto &use=in.bundle.selections.at(rank);
    for (auto &h:ordered) require(lane!=h.lane && use.entry!=h.entry,"occupied");
    std::vector<float> pose;
    for (auto &id:use.parts) {
      auto &v=in.pose.at(id);
      pose.insert(pose.end(),v.begin(),v.end());
    }
    require(int(pose.size())==3*(def.width+1),"pose width");
    auto ctx=admit.make_context();
    ctx.set_arg_int({0},lane);
    ctx.set_arg_int({1},rank);
    ctx.set_arg_uint({2},use.entry);
    ctx.set_arg_int({3},def.width);
    auto seed=bind(ctx,4,PrimitiveType::f32,pose);
    admit.launch(ctx);
    runtime.synchronize();
    bound=def.data;
    ordered.push_back({use.entry,++serial,lane});
  }
  bool current(Claim ticket) const {
    for (auto &h:ordered) if (h.lane==ticket.lane)
      return h.entry==ticket.entry && h.version==ticket.version;
    return false;
  }
  bool edit(Claim h,bool open) {
    if (!current(h)) return false;
    launch(expose,{h.lane,open});
    return true;
  }
  void pop() {
    launch(release,{ordered.back().lane});
    ordered.pop_back();
    if (ordered.empty()) bound=nullptr;
  }
  void step(Definition &def,bool all,bool initialize) {
    require(bound==def.data && Access::code(def.walk)==def.data,"traversal identity");
    launch(def.walk,{initialize,all});
    auto &registration=def.data->get_handle();
    require(registration.has_value(),"unregistered traversal");
    if (def.handle<0) def.handle=registration->get_launch_id();
    require(def.handle==registration->get_launch_id(),"changed launch handle");
    launch(gather,{int(ordered.size())});
    launch(publish,{initialize});
  }

  State observe(const Definition &def) {
    require(bound==def.data,"reader definition");
    std::vector<Count> tags(capacity);
    std::vector<float> out(8+Emit::stride(parts)*ordered.size());
    auto ctx=reader.make_context();
    auto output=bind(ctx,0,PrimitiveType::f32,out);
    auto entries=bind(ctx,1,PrimitiveType::u64,tags);
    ctx.set_arg_int({2},ordered.size());
    reader.launch(ctx);
    runtime.synchronize();
    if (output) {
      engine::readback(*output,out.data(),out.size()*sizeof(float));
      engine::readback(*entries,tags.data(),tags.size()*sizeof(Count));
    }
    State state;
    std::size_t k=0;
    auto xyz=[&]{return XYZ{out.at(k++),out.at(k++),out.at(k++)};};
    using K=warm::FieldKind;
    auto key=warm::key(def.parent.object);
    auto unit=identity(K::SiblingDefinition,warm::key(def.unit.object));
    auto group=identity(K::SiblingDefinition,key);
    for (auto &label:{unit,group}) {
      auto &p=state.fields[label];
      p.xyz=xyz();
      p.mass=out.at(k++);
    }
    // Decode the two fixed field roles in native rank and ordinal order.
    // The resulting maps never enter a calculation.
    for (auto h:ordered) {
      int lane=int(out.at(k++));
      require(lane==h.lane && tags.at(lane)==h.entry,"native rank or entry mismatch");
      tags[lane]=0;
      bool open=out.at(k++);
      int width=int(out.at(k++));
      require(width==def.width,"native width");
      Id root{h.entry,{}};
      auto local=identity(K::ParentValue,key,{},name(root));
      auto centre=xyz(),change=xyz();
      if (open) {
        state.fields[local].xyz=centre;
        state.fields[local].mass=float(width);
      }
      for (int j=0;j<=parts;++j) {
        auto x=xyz(),carry=xyz(),target=xyz(),offset=xyz();
        bool evaluated=out.at(k++),pending=out.at(k++);
        if (j>width) continue;
        auto id=root;
        if (j) id.path.push_back(j-1);
        if (j && !open) {
          state.saved.emplace(id,offset);
          continue;
        }
        auto &b=state.bodies[id];
        b.xyz=x;
        b.carry=carry;
        b.target=target;
        b.evaluated=evaluated;
        b.pending=pending;
        Count mass=j ? 1 : width+1;
        auto response=[&](const std::string &label,Count w,bool self=false,unsigned ordinal=0) {
          auto &p=state.fields.at(label);
          XYZ d=change;
          if (!self) {
            p.sources[id]+=w;
            p.ordered.emplace_back(id,ordinal,w);
            for (int a=0;a<3;++a) d[a]=p.xyz[a]-x[a];
          }
          b.rows.push_back({label,w,mass,d,self});
          b.divisor+=float(w);
        };
        if (j || !open) response(unit,j ? 1 : width);
        response(group,open ? 1 : mass);
        if (open) response(local,mass,!j,j ? j-1 : 0);
      }
    }
    require(k==out.size() && std::all_of(tags.begin(),tags.end(),[](Count id){return id==0;}),
            "retired lane visited");
    return state;
  }
};


struct Replay {
  Study study;
  bool all;
  Trace trace;
};

// Neither readback nor the prepared replay supplies a seed for a later tick.
void survivors(const State &before,const State &after,Count edited) {
  for (auto &[id,b]:before.bodies) if (id.entry!=edited) {
    auto &next=after.bodies.at(id);
    require(next.xyz==b.xyz,"outside pose");
    for (auto &row:b.rows) if (row.self) {
      require(next.rows.back().self && next.rows.back().offset==row.offset &&
              before.fields.at(row.field).xyz==after.fields.at(row.field).xyz,"outside history");
    }
  }
}

std::vector<Replay> run(int workers,bool dump) {
  struct Restore {
    CompileConfig saved{default_compile_config};
    ~Restore() { default_compile_config=saved; }
  } restore;
  default_compile_config.print_kernel_llvm_ir_optimized=dump;
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=workers;
  settings.cuda=cost::cuda;
  engine::Runtime runtime(settings);
  require(runtime.on_cuda()==cost::cuda && runtime.cpu_threads()==workers,"reuse backend");
  std::cout<<"backend="<<(runtime.on_cuda() ? "cuda" : "cpu")<<" workers="<<workers<<std::endl;
  engine::SNodeTreeOwner tree;
  tree.program=&runtime.program();
  constexpr int capacity=12,parts=2;
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  Layout l(*root,capacity,parts);
  tree.node=tree.program->add_snode_tree(std::move(root),false);
  Owner owner(runtime,l,capacity,parts,dump);
  engine::SNodeTreeOwner::Drain drain(tree);
  auto ids=runtime.issued_snode_ids();
  prepared_test::Metrics metrics(runtime,{tree.node->root(),&l.lanes,&l.bodies,&l.order,&l.shared});
  std::cout<<"bytes owner="<<sizeof(Owner)<<" layout="<<sizeof(Layout)
           <<" definition="<<sizeof(Owner::Definition)<<" claim="<<sizeof(Claim)
           <<" claims_capacity="<<owner.ordered.capacity()
           <<" diagnostic_buffers="<<capacity*sizeof(Count)+(8+capacity*Emit::stride(parts))*sizeof(float)
           <<" code="<<sizeof(Code)<<std::endl;
  auto report=[&](const char *stage) {
    std::cout<<"reuse "<<stage<<" live="<<owner.ordered.size()
             <<" builds="<<owner.builds<<" compiled="<<owner.compiled()
             <<" snodes="<<runtime.issued_snode_ids()<<" lanes=";
    for (auto h:owner.ordered) std::cout<<h.lane<<",";
    auto sample=metrics.sample();
    std::cout<<" lists="<<sample.chunks<<" requested="<<sample.requested<<std::endl;
    require(runtime.issued_snode_ids()==ids && owner.compiled()==Count(owner.builds),"new kernel or layout");
  };
  report("common");
  auto primary=repeated(8,2,true);
  auto a=owner.specialize(primary.input.bundle,"reuse_walk_A");
  report("A");
#ifdef HCP_COST
  measure_copy(a.parent,"parent_pin");
  measure_copy(a.unit,"unit_pin");
#endif
  std::vector<Replay> tests;
  auto activate=[&](Owner::Definition &def,const Input &in,int rank) {
    // Source order is deliberately different from coordinate order.
    owner.add(def,in,rank,(rank*5+1)%capacity);
  };
  auto clear=[&] { while (!owner.ordered.empty()) owner.pop(); };
  auto exercise=[&](Owner::Definition &def,Study study,bool all) {
    Trace trace;
    auto &in=study.input;
    for (int i=0;i<int(in.bundle.selections.size());++i) {
      activate(def,in,i);
      int n=i+1;
      if ((n&(n-1))==0 || n==int(in.bundle.selections.size())) {
        owner.step(def,all,true);
        auto initial=owner.observe(def);
        require(initial.bodies.size()==std::size_t(n*(def.width+1)),"population");
        for (auto &[id,b]:initial.bodies) require(b.xyz==in.pose.at(id),"admission changed a pose");
        report("admit");
        if (n==int(in.bundle.selections.size())) trace.push_back(std::move(initial));
      }
    }
    auto h=owner.ordered.back();
    auto previous=owner.ordered;
    for (auto &action:study.actions) {
      if (!action.tick) {
        require(action.entry==h.entry && owner.edit(h,!action.paths.empty()),"edit claim");
        for (auto handle:previous) require(owner.current(handle),"lost claim");
      }
      owner.step(def,all,!action.tick);
      trace.push_back(owner.observe(def));
      if (!action.tick) survivors(trace[trace.size()-2],trace.back(),h.entry);
      report(action.label.c_str());
    }
    if (study.actions.size()>2) {
      Id root{h.entry,{}},child{h.entry,{0}};
      require(trace[3].saved.count(child) && trace[3].bodies.at(root).xyz!=trace[4].bodies.at(root).xyz,
              "folded parent did not move");
      for (int k=0;k<3;++k)
        require(trace[5].bodies.at(child).xyz[k]==trace[4].bodies.at(root).xyz[k]+trace[3].saved.at(child)[k],
                "lost offset");
      owner.pop();
      require(!owner.edit(h,true),"accepted retired handle");
      owner.step(def,all,true);
      auto reduced=owner.observe(def);
      survivors(trace.back(),reduced,h.entry);
      report("retire");
      activate(def,in,int(owner.ordered.size()));
      require(!owner.edit(h,false) && owner.ordered.back().lane==h.lane &&
              owner.ordered.back().entry==h.entry,"accepted stale handle after reuse");
      for (auto other:previous) if (other.entry!=h.entry)
        require(owner.current(other),"retirement lost another claim");
      owner.step(def,all,true);
      auto reused=owner.observe(def);
      survivors(reduced,reused,h.entry);
      require(reused.bodies.at(child).xyz==in.pose.at(child),"stale child after reuse");
      owner.step(def,all,false);
      require(owner.observe(def).bodies.count(child),"reuse tick");
      report("reuse");
    }
    std::cout<<"handle width="<<def.width<<" id="<<def.handle<<std::endl;
    clear();
    tests.push_back({std::move(study),all,std::move(trace)});
  };
  for (bool all:{false,true}) exercise(a,primary,all);
  auto other=repeated(2,1,false);
  auto b=owner.specialize(other.input.bundle,"reuse_walk_B");
  require(a.data!=b.data,"aliased definitions");
  report("B");
  for (bool all:{false,true}) {
    exercise(b,other,all);
    exercise(a,repeated(1,2,false),all);
    // Advance at every size on the same live tree, retaining the history
    // left by the prior tick as each next batch joins.
    State prior;
    for (int n:{1,2,4,8}) {
      auto before=owner.ordered;
      for (int i=int(before.size());i<n;++i) activate(a,primary.input,i);
      owner.step(a,all,true);
      auto expanded=owner.observe(a);
      if (!before.empty()) survivors(prior,expanded,0);
      for (auto h:before) require(owner.current(h),"growth lost claim");
      owner.step(a,all,false);
      auto moved=owner.observe(a);
      require(moved.bodies.size()==std::size_t(n*3),"live growth");
      prior=std::move(moved);
      report("advance_A");
    }
    clear();
  }
  if (dump) Owner::artifact(a.walk,"reuse_walk_A_after");
  std::cout<<"final A="<<a.handle<<" B="<<b.handle<<std::endl;
  require(a.handle>=0 && b.handle>=0 && a.handle!=b.handle,"launch identity");
  return tests;
}
} // namespace

void reuse(int workers,bool dump) {
#ifdef HCP_COST
  cost::audit=true;
#endif
  auto tests=run(workers,dump);
#ifdef HCP_COST
  measure_copy(tests.front().study,"fixture");
  measure_copy(tests.front().trace,"eight_frames");
  measure_copy(tests,"all_comparisons");
  cost::audit=false;
#endif
  for (auto &test:tests) {
#ifdef HCP_GEOMETRY_REFERENCE
    auto expected=reference(test.study.input,{workers,test.all,{}},&test.study);
#else
    // Live fold geometry is on the separate #586 stack. Main can check
    // the same admission and first two advances without requesting an edit.
    test.study.actions.resize(2);
    auto expected=reference(test.study.input,{workers,test.all,{}},&test.study);
#endif
    auto &actual=test.trace;
    for (std::size_t i=0;i<expected.size();++i) {
      if (i && test.study.actions.at(i-1).tick)
        compare({expected[i-1],expected[i]},{actual[i-1],actual[i]},1,true);
      else check_preserved(expected[i],actual[i]);
    }
    std::cout<<"matched "<<expected.size()<<" frames, all="<<test.all<<"\n";
  }
}
} // namespace comparison
