// A bounded Warm v3 family with a residual part, repeated exposed units
// and shared definition and membership fields. No assembled projection in execution.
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
warm::Uuid pin(int i) {
  return warm::Uuid("00000000-0000-4000-8000-"+std::to_string(200000000000LL+i));
}

Study repeated(int n,int width,bool edits) {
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

const warm::Tool &resolve(const warm::Bundle &b,const warm::ObjectKey &object) {
  for (auto &t:b.tools) if (t.ref.object==object) return t;
  throw std::runtime_error("missing definition");
}
const warm::Tool &listed(const warm::Bundle &b,const Id &id) {
  for (auto &o:b.structural_occurrences) if (o.id==id) {
    require(o.node==0,"unsupported scale");
    return resolve(b,o.definition);
  }
  throw std::runtime_error("missing occurrence");
}

// Inspect a validated recipe before allocating a coordinate or compiling.
// The selected paths are a set. Slot zero is the root, followed by the
// declared child ordinals, including when two edges have identical pins.
struct Binding {
  warm::ToolRef parent,unit,residual;
  std::optional<warm::ToolRef> member;
  int width;
};
std::optional<Binding> bind_cover(const Input &in,int rank,int parts,std::vector<float> &pose) {
  const auto &b=in.bundle;
  const auto &use=b.selections.at(rank);
  Id id{use.entry,{}};
  const auto &root=listed(b,id);
  int width=int(root.parents.size())-1;
  if (use.exposure!=warm::Exposure::Parts || width<1 || width>parts ||
      use.parts.size()!=std::size_t(width+1) || root.mass!=Count(width+1) ||
      !root.member_of.empty()) return {};
  auto pack=[&] {
    if (std::find(use.parts.begin(),use.parts.end(),id)==use.parts.end()) return false;
    const auto &v=in.pose.at(id);
    pose.insert(pose.end(),v.begin(),v.end());
    return true;
  };
  if (!pack()) return {};
  const auto &unit=root.parents.front().target;
  const auto &residual=root.parents.back().target;
  if (!(unit.object<root.ref.object) || unit==residual) return {};
  std::optional<warm::ToolRef> member;
  for (int j=0;j<=width;++j) {
    const auto &edge=root.parents[j];
    const auto &part=resolve(b,edge.target.object);
    if (edge.ordinal!=unsigned(j) || edge.contribution!=1 || !(part.ref==edge.target) ||
        part.mass!=1 || !part.parents.empty()) return {};
    if (j==width) {
      if (!part.member_of.empty()) return {};
      break;
    }
    id.path={unsigned(j)};
    if (!(part.ref==unit && listed(b,id).ref==unit) || !pack()) return {};
    if (!part.member_of.empty()) {
      member=part.member_of.front();
      const auto &f=resolve(b,member->object);
      if (part.member_of.size()!=1 || !(f.ref==*member) || !f.member_of.empty()) return {};
    }
  }
  return Binding{root.ref,unit,residual,member,width};
}

// Interleave the very same entries and pins as the single-pin controls.
// Edited populations end on A, whose existing script addresses the tail.
Study mixed(int n,bool member=false) {
  auto study=repeated(n,2,n>2);
  auto &in=study.input;
  auto &b=in.bundle;
  b.ref={pin(30+member),pin(400+10*n+member)};
  auto other=repeated(n,1,false);
  const auto &right=other.input.bundle;
  b.tools.push_back(right.tools.back());
  auto left=std::move(b.structural_occurrences);
  b.structural_occurrences.clear();
  for (int i=0;i<n;++i) {
    auto &use=b.selections[i];
    bool use_b=i%2 && (n==2 || i!=n-1);
    auto &source=use_b ? right.structural_occurrences : left;
    if (use_b) {
      in.pose.erase(use.parts.back());
      use=right.selections[i];
    }
    for (auto &o:source)
      if (o.id.entry==use.entry) b.structural_occurrences.push_back(o);
  }
  if (member) {
    // Mirror #592's first two exposed units and eight at X=6.
    for (auto &[id,p]:in.pose)
      p[0]=id.entry!=b.selections[0].entry ? 6.f :
           id.path.empty() ? 1.f : float(2*id.path.front());
    auto f=b.tools[1];
    f.ref={fixture(false,false).bundle.tools[4].ref.object,pin(50)};
    b.tools.push_back(f);
    auto &unit=b.tools.front();
    unit.member_of={f.ref};
    unit.ref.revision=pin(51);
    for (int i:{2,3}) {
      b.tools[i].ref.revision=pin(50+i);
      for (auto &edge:b.tools[i].parents)
        if (edge.target.object==unit.ref.object) edge.target=unit.ref;
    }
    b.focal_fields={{warm::FieldKind::Membership,f.ref.object}};
  }
  warm::validate(b);
  return study;
}

Study sleeping() {
  auto study=mixed(3);
  auto &in=study.input;
  auto &entries=in.bundle.selections;
  for (auto &[id,x]:in.pose) x={};
  in.pose.at({entries.front().entry,{}})[0]=-12;
  in.pose.at({entries.back().entry,{}})[0]=12;
  return study;
}

SNode *place(SNode &p,DataType t=PrimitiveType::f32) {
  auto &v=p.insert_children(SNodeType::place);
  v.dt=t;
  return &v;
}
Triple triple(SNode &p) { return {place(p),place(p),place(p)}; }
constexpr int max_definitions=2;
constexpr int max_fields=max_definitions+2; // unit, optional membership, parent pins
struct Layout {
  SNode &lanes,&bodies,&order,&routes,&shared;
  SNode *id,*open,*width,*slot,*route,*group,*touched,*pending,*evaluated,*wake,*mass;
  Triple x,trial,offset,carry,target,local,change,next,delta,centre;
  Layout(SNode &r,int capacity,int parts)
      :lanes(r.pointer(Axis(0),capacity)),bodies(lanes.dense(Axis(1),parts+1)),
       order(r.dense(Axis(0),capacity)),routes(order.dense(Axis(1),max_definitions)),
       shared(r.dense(Axis(0),max_fields)),
       id(place(lanes,PrimitiveType::u64)),open(place(lanes,PrimitiveType::i32)),
       width(place(lanes,PrimitiveType::i32)),slot(place(order,PrimitiveType::i32)),
       route(place(routes,PrimitiveType::i32)),group(place(lanes,PrimitiveType::i32)),
       touched(place(shared,PrimitiveType::i32)),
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
    write(l.route,{arg(5),arg(6)},i);
    write(l.group,{i},arg(7));
    write(l.touched,{arg(7)},get_int32(1));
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
    write(l.touched,{read(l.group,{arg(0)})},get_int32(1));
    auto ptr=create_global_ptr(&l.lanes,{arg(0)});
    ptr->is_cell_access=true;
    insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&l.lanes,ptr));
  }
  void expose() {
    auto i=arg(0),show=arg(1);
    write(l.touched,{read(l.group,{i})},get_int32(1));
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
  void walk(int width,bool member) {
    auto initialize=arg(0),all=arg(1);
    auto loop=create_range_for(get_int32(0),arg(3),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto i=read(l.route,{get_loop_index(loop),arg(2)});
    auto parent=read(l.group,{i});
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
        auto group=create_sub(read(l.centre[a],{parent}),x);
        auto membership=[&]{ return create_sub(read(l.centre[a],{get_int32(1)}),x); };
        V correction;
        if (j) {
          auto local=create_sub(read(l.local[a],{i}),x);
          V sum=create_add(create_add(unit,group),local);
          if (member) sum=create_add(sum,membership());
          correction=create_div(sum,get_float32(member ? 4 : 3));
          correction=create_select(nz(carry[a]),create_add(correction,carry[a]),correction);
        } else {
          auto exposed=create_add(group,create_mul(mass,read(l.change[a],{i})));
          V folded=create_add(create_mul(w,unit),create_mul(mass,group));
          V whole=create_add(w,mass);
          if (member) {
            folded=create_add(folded,create_mul(w,membership()));
            whole=create_add(whole,w);
          }
          correction=create_div(create_select(open,exposed,folded),
                                create_select(open,create_add(get_float32(1),mass),whole));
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

  // One ordered reduction per packet. The common unit and its optional
  // membership both credit the exposed units or their folded cover.
  // A parent packet also credits its residual, only within its own pin.
  void reduce() {
    auto count=arg(0);
    auto fields=create_range_for(get_int32(0),arg(1),false,r.cpu_threads());
    auto scope=get_loop_guard(fields);
    auto f=get_loop_index(fields);
    auto shared=create_cmp_lt(f,arg(2));
    std::array<AllocaStmt *,3> anchor,sum;
    auto zero=[&] {
      auto v=create_local_var(PrimitiveType::f32);
      create_local_store(v,get_float32(0));
      return v;
    };
    auto mass=zero();
    for (int a=0;a<3;++a) {
      anchor[a]=zero();
      sum[a]=zero();
    }
    {
      auto ranks=create_range_for(get_int32(0),count,false,1);
      auto rank=get_loop_guard(ranks);
      auto i=read(l.slot,{get_loop_index(ranks)});
      auto eligible=either(shared,create_cmp_eq(f,read(l.group,{i})));
      auto active=get_if_guard(create_if(eligible),true);
      auto open=flag(l.open,{i});
      auto width=read(l.width,{i});
      auto n=create_select(open,create_add(width,get_int32(1)),get_int32(1));
      auto from=create_select(create_logical_and(open,shared),get_int32(1),get_int32(0));
      auto parts=create_range_for(from,n,false,1);
      auto part=get_loop_guard(parts);
      auto j=get_loop_index(parts);
      auto folded=create_select(shared,width,create_add(width,get_int32(1)));
      auto weight=real(create_select(open,get_int32(1),folded));
      auto first=create_cmp_eq(create_local_load(mass),get_float32(0));
      create_local_store(mass,create_add(create_local_load(mass),weight));
      for (int a=0;a<3;++a) {
        auto x=read(l.trial[a],{i,j});
        auto base=create_select(first,x,create_local_load(anchor[a]));
        create_local_store(anchor[a],base);
        auto diff=create_sub(x,base);
        create_local_store(sum[a],create_add(create_local_load(sum[a]),create_mul(weight,diff)));
      }
    }
    auto total=create_local_load(mass);
    V changed=either(flag(l.touched,{f}),create_cmp_ne(read(l.mass,{f}),total));
    write(l.touched,{f},get_int32(0));
    write(l.mass,{f},total);
    auto live=get_if_guard(create_if(nz(total)),true);
    for (int a=0;a<3;++a) {
      auto next=create_add(create_local_load(anchor[a]),create_div(create_local_load(sum[a]),total));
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
    V wake=either(create_logical_and(edit,flag(l.pending,{i,j})),flag(l.wake,{read(l.group,{i})}));
    auto common=either(edit,either(flag(l.wake,{get_int32(0)}),
        create_logical_and(arg(1),flag(l.wake,{get_int32(1)}))));
    wake=either(wake,create_logical_and(either(create_cmp_ne(j,get_int32(0)),
                create_cmp_eq(open,get_int32(0))),common));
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
    for (int f=0;f<max_fields;++f) {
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
    int offset=4*max_fields;
    auto emit=[&](V v){ put(create_add(base,get_int32(offset++)),v); };
    emit(real(i));
    emit(real(read(l.open,{i})));
    emit(real(read(l.width,{i})));
    emit(real(read(l.group,{i})));
    for (auto v:l.local) emit(read(v,{i}));
    for (auto v:l.change) emit(read(v,{i}));
    for (int j=0;j<=parts;++j) {
      Ix ix{i,get_int32(j)};
      for (auto &t:{l.x,l.carry,l.target,l.offset}) for (auto v:t) emit(read(v,ix));
      emit(real(read(l.evaluated,ix)));
      emit(real(read(l.pending,ix)));
    }
    require(offset==4*max_fields+stride(parts),"reader stride");
  }
  static int stride(int parts) { return 10+14*(parts+1); }
};

struct Claim { Count entry,version; int lane,program; };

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
  struct Definition : Binding {
    Code walk;
    const CompiledKernelData *data;
    int handle{-1},live{};
  };

  std::vector<Definition> definitions;
  int common() const { return definitions.front().member ? 2 : 1; }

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
    definitions.reserve(max_definitions);
    auto integer=Param::scalar(PrimitiveType::i32);
    Emit a(r,l),b(r,l),c(r,l),d(r,l),e(r,l),f(r,l);
    a.admit();
    admit=compile(a,"reuse_init",{integer,integer,Param::scalar(PrimitiveType::u64),integer,
                                  Param::array(PrimitiveType::f32),integer,integer,integer});
    b.retire();
    release=compile(b,"reuse_release",{integer});
    c.expose();
    expose=compile(c,"reuse_expose",{integer,integer});
    d.reduce();
    gather=compile(d,"reuse_shared",{integer,integer,integer});
    e.publish();
    publish=compile(e,"reuse_publish",{integer,integer});
    f.observe(parts);
    reader=compile(f,"reuse_diagnostic",{Param::array(PrimitiveType::f32),
                                         Param::array(PrimitiveType::u64),integer});
  }

  int program(const Binding &pin) {
    if (!definitions.empty() && (!(definitions.front().unit==pin.unit) ||
        !(definitions.front().member==pin.member))) return -1;
    for (int n=0;n<int(definitions.size());++n) {
      const auto &def=definitions[n];
      if (def.parent.object==pin.parent.object)
        return def.parent==pin.parent && def.width==pin.width && def.residual==pin.residual ? n : -1;
    }
    int n=int(definitions.size());
    if (n==max_definitions) return -1;
    Emit ir(runtime,layout);
    ir.walk(pin.width,pin.member.has_value());
    auto integer=Param::scalar(PrimitiveType::i32);
    auto name="reuse_walk_"+std::string(1,char('A'+n));
    auto k=compile(ir,name,{integer,integer,integer,integer});
    auto *data=Access::code(k);
    definitions.push_back({pin,std::move(k),data});
    return n;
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

  bool add(const Input &in,int rank,int lane) {
    if (lane<0 || lane>=capacity || rank!=int(ordered.size())) return false;
    auto &use=in.bundle.selections.at(rank);
    // Append and tail removal keep declared contribution order. A
    // non-monotone insertion would need a rank edit, outside this witness.
    for (auto h:ordered) if (lane==h.lane || use.entry<=h.entry) return false;
    std::vector<float> pose;
    auto pin=bind_cover(in,rank,parts,pose);
    if (!pin) return false;
    int n=program(*pin);
    if (n<0) return false;
    auto &def=definitions[n];
    auto ctx=admit.make_context();
    ctx.set_arg_int({0},lane);
    ctx.set_arg_int({1},rank);
    ctx.set_arg_uint({2},use.entry);
    ctx.set_arg_int({3},def.width);
    auto seed=bind(ctx,4,PrimitiveType::f32,pose);
    ctx.set_arg_int({5},def.live);
    ctx.set_arg_int({6},n);
    ctx.set_arg_int({7},common()+n);
    admit.launch(ctx);
    runtime.synchronize();
    ++def.live;
    ordered.push_back({use.entry,++serial,lane,n});
    return true;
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
    --definitions.at(ordered.back().program).live;
    ordered.pop_back();
  }
  void step(bool all,bool initialize) {
    int visits=0;
    for (int n=0;n<int(definitions.size());++n) {
      auto &def=definitions[n];
      if (!def.live) continue;
      require(Access::code(def.walk)==def.data,"traversal identity");
      launch(def.walk,{initialize,all,n,def.live});
      visits+=def.live;
      auto &registration=def.data->get_handle();
      require(registration.has_value(),"unregistered traversal");
      if (def.handle<0) def.handle=registration->get_launch_id();
      require(def.handle==registration->get_launch_id(),"changed launch handle");
    }
    require(visits==int(ordered.size()),"traversal population");
    launch(gather,{visits,common()+int(definitions.size()),common()});
    launch(publish,{initialize,common()==2});
  }

  State observe() {
    std::vector<Count> tags(capacity);
    std::vector<float> out(4*max_fields+Emit::stride(parts)*ordered.size());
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
    const auto &first=definitions.front();
    auto unit=identity(K::SiblingDefinition,warm::key(first.unit.object));
    auto packet=[&](const std::string &label) {
      auto centre=xyz();
      auto mass=out.at(k++);
      if (!mass) return;
      auto &p=state.fields[label];
      p.xyz=centre;
      p.mass=mass;
    };
    packet(unit);
    if (first.member) packet(membership(first.member->object));
    for (auto &def:definitions) packet(identity(K::SiblingDefinition,warm::key(def.parent.object)));
    k=4*max_fields;
    // Decode native rank, field routing and ordinal order for comparison.
    for (auto h:ordered) {
      auto &def=definitions.at(h.program);
      auto key=warm::key(def.parent.object);
      auto group=identity(K::SiblingDefinition,key);
      int lane=int(out.at(k++));
      require(lane==h.lane && tags.at(lane)==h.entry,"native rank or entry mismatch");
      tags[lane]=0;
      bool open=out.at(k++);
      int width=int(out.at(k++));
      require(width==def.width && int(out.at(k++))==common()+h.program,"native binding");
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
        if (def.member && (j || !open)) response(membership(def.member->object),j ? 1 : width);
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

void starting_control(const State &s,const Owner &owner) {
  const auto &a=owner.definitions[0],&b=owner.definitions[1];
  using K=warm::FieldKind;
  auto check=[&](const std::string &label,float mass,float x) {
    auto &p=s.fields.at(label);
    require(p.mass==mass && p.xyz[0]==x,label+" initial control");
  };
  auto parent=[&](const Binding &pin,int rank,float mass,float x,float local) {
    auto key=warm::key(pin.parent.object);
    check(identity(K::SiblingDefinition,key),mass,x);
    check(identity(K::ParentValue,key,{},name({owner.ordered[rank].entry,{}})),mass-1,local);
  };
  require(s.fields.size()==5,"initial field count");
  check(identity(K::SiblingDefinition,warm::key(a.unit.object)),3,7.f/3);
  parent(a,0,3,4.f/3,1.5f);
  parent(b,1,2,4.5f,4);
}

std::vector<Replay> run(int workers,bool dump,bool member) {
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
  prepared_test::Metrics metrics(runtime,{tree.node->root(),&l.lanes,&l.bodies,&l.order,&l.routes,&l.shared});
  std::cout<<"bytes owner="<<sizeof(Owner)<<" layout="<<sizeof(Layout)
           <<" definition="<<sizeof(Owner::Definition)<<" claim="<<sizeof(Claim)
           <<" claims_capacity="<<owner.ordered.capacity()
           <<" diagnostic_buffers="<<capacity*sizeof(Count)+(4*max_fields+capacity*Emit::stride(parts))*sizeof(float)
           <<" code="<<sizeof(Code)<<std::endl;
  auto report=[&](const char *stage) {
    std::cout<<"reuse "<<stage<<" live="<<owner.ordered.size()
             <<" builds="<<owner.builds<<" compiled="<<owner.compiled()
             <<" snodes="<<runtime.issued_snode_ids()<<" lanes=";
    for (auto h:owner.ordered) std::cout<<h.lane<<",";
    for (auto &def:owner.definitions)
      std::cout<<" width="<<def.width<<" live="<<def.live<<" handle="<<def.handle;
    auto sample=metrics.sample();
    std::cout<<" lists="<<sample.chunks<<" requested="<<sample.requested<<std::endl;
    require(runtime.issued_snode_ids()==ids && owner.compiled()==Count(owner.builds) &&
            owner.builds==6+int(owner.definitions.size()),"new kernel or layout");
  };
  report("common");
  std::vector<Replay> tests;
  auto activate=[&](const Input &in,int rank) {
    require(owner.add(in,rank,(rank*5+1)%capacity),"admission");
  };
  auto clear=[&] { while (!owner.ordered.empty()) owner.pop(); };
  auto exercise=[&](Study study,bool all,bool asleep=false) {
    Trace trace;
    auto &in=study.input;
    std::size_t poses=0;
    for (int i=0;i<int(in.bundle.selections.size());++i) {
      auto previous=owner.ordered;
      activate(in,i);
      for (auto h:previous) require(owner.current(h),"growth lost claim");
      poses+=in.bundle.selections[i].parts.size();
      int n=i+1;
      if ((n&(n-1))==0 || n==int(in.bundle.selections.size())) {
        owner.step(all,true);
        auto initial=owner.observe();
        require(initial.bodies.size()==poses,"population");
        for (auto &[id,b]:initial.bodies) require(b.xyz==in.pose.at(id),"admission changed a pose");
        if (n==2 && !member && !asleep && owner.ordered[0].program!=owner.ordered[1].program)
          starting_control(initial,owner);
        report("admit");
        if (n==int(in.bundle.selections.size())) trace.push_back(std::move(initial));
      }
    }
    if (member) {
      auto &f=trace.front().fields.at(membership(in.bundle.focal_fields.front().object));
      float moment=0;
      for (auto &[id,ordinal,w]:f.ordered) moment+=float(w)*in.pose.at(id)[0];
      require(f.mass==10 && moment==50 && f.xyz[0]==5,"mixed membership control");
    }
    auto h=owner.ordered.back();
    auto previous=owner.ordered;
    for (auto &action:study.actions) {
      if (!action.tick) {
        require(action.entry==h.entry && owner.edit(h,!action.paths.empty()),"edit claim");
        for (auto handle:previous) require(owner.current(handle),"lost claim");
      }
      owner.step(all,!action.tick);
      trace.push_back(owner.observe());
      if (!action.tick) survivors(trace[trace.size()-2],trace.back(),h.entry);
      report(action.label.c_str());
    }
    if (asleep) {
      Id b{owner.ordered[1].entry,{}},unit{b.entry,{0}};
      require(!trace[2].bodies.at(unit).pending && !trace[2].bodies.at(b).pending &&
              trace[2].bodies.at(unit).evaluated==all,"B sleep");
      require(trace[3].bodies.at(unit).pending && !trace[3].bodies.at(b).pending &&
              trace[4].bodies.at(unit).evaluated && trace[4].bodies.at(unit).xyz[0]!=0 &&
              trace[4].bodies.at(b).evaluated==all,"cross-definition wake");
      std::cout<<"B child sleep -> wake -> x="<<trace[4].bodies.at(unit).xyz[0]<<std::endl;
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
      owner.step(all,true);
      auto reduced=owner.observe();
      survivors(trace.back(),reduced,h.entry);
      report("retire");
      activate(in,int(owner.ordered.size()));
      require(!owner.edit(h,false) && owner.ordered.back().lane==h.lane &&
              owner.ordered.back().entry==h.entry,"accepted stale handle after reuse");
      for (auto other:previous) if (other.entry!=h.entry)
        require(owner.current(other),"retirement lost another claim");
      owner.step(all,true);
      auto reused=owner.observe();
      survivors(reduced,reused,h.entry);
      require(reused.bodies.at(child).xyz==in.pose.at(child),"stale child after reuse");
      owner.step(all,false);
      require(owner.observe().bodies.count(child),"reuse tick");
      report("reuse");
    }
    clear();
    tests.push_back({std::move(study),all,std::move(trace)});
  };
  // Replay canonical states on the same compiled walks. Reorder the tool
  // table independently, then permute only the first entry's selected set.
  auto permute=[&](const Replay &canonical,std::initializer_list<int> modes) {
    for (int mode:modes) {
      auto in=canonical.study.input;
      auto &b=in.bundle;
      auto &paths=b.selections.front().parts;
      if (!mode) std::reverse(b.tools.begin(),b.tools.end());
      if (mode==1) std::swap(paths.at(1),paths.at(2));
      if (mode==2) std::rotate(paths.begin(),paths.begin()+1,paths.end());
      b.ref.revision=pin(600+mode+10*member);
      warm::validate(b);
      activate(in,0);
      owner.step(canonical.all,true);
      auto before=owner.observe();
      auto claim=owner.ordered.front();
      auto refuse=[&](Input bad) {
        warm::validate(bad.bundle);
        auto serial=owner.serial;
        require(!owner.add(bad,1,6) && owner.serial==serial && owner.ordered.size()==1 &&
                owner.current(claim),"changed roster on refusal");
        check_preserved(before,owner.observe());
      };
      auto bad=in;
      auto &use=bad.bundle.selections[1];
      use.parts.back().path={unsigned(use.parts.size()-1)}; // residual instead of last unit
      bad.pose[use.parts.back()]={91,92,93};
      refuse(std::move(bad));
      bad=in;
      auto parent=listed(bad.bundle,{bad.bundle.selections[1].entry,{}}).ref;
      for (auto &t:bad.bundle.tools) if (t.ref==parent) t.ref.revision=pin(680);
      refuse(std::move(bad));
      for (int rank=1;rank<int(b.selections.size());++rank) activate(in,rank);
      owner.step(canonical.all,true);
      Trace actual{owner.observe()};
      owner.step(canonical.all,false);
      actual.push_back(owner.observe());
      compare({canonical.trace[0],canonical.trace[1]},actual,1,true);
      std::cout<<"canonical match permutation="<<mode<<" all="<<canonical.all<<std::endl;
      clear();
    }
  };
  for (bool all:{false,true}) {
    exercise(mixed(member ? 6 : 7,member),all);
    permute(tests.back(),{0});
    if (member) continue;
    exercise(mixed(2),all);
    exercise(sleeping(),all,true);
    auto primary=repeated(8,2,true);
    exercise(primary,all);
    permute(tests.back(),{1,2});
    exercise(repeated(2,1,false),all);
    exercise(repeated(1,2,false),all);
    // Advance at every size on the same live tree, retaining the history
    // left by the prior tick as each next batch joins.
    auto advance=[&](const Input &input) {
      State prior;
      for (int n:{1,2,4,8}) {
        auto before=owner.ordered;
        for (int i=int(before.size());i<n;++i) activate(input,i);
        owner.step(all,true);
        auto expanded=owner.observe();
        if (!before.empty()) survivors(prior,expanded,0);
        for (auto h:before) require(owner.current(h),"growth lost claim");
        owner.step(all,false);
        auto moved=owner.observe();
        require(moved.bodies.size()==expanded.bodies.size(),"live growth");
        prior=std::move(moved);
        report("advance");
      }
      clear();
    };
    advance(primary.input);
    advance(mixed(8).input);
  }
  auto &a=owner.definitions.at(0),&b=owner.definitions.at(1);
  if (dump) {
    Owner::artifact(a.walk,"reuse_walk_A_after");
    Owner::artifact(b.walk,"reuse_walk_B_after");
  }
#ifdef HCP_COST
  measure_copy(static_cast<const Binding &>(a),"binding");
#endif
  require(a.data!=b.data && owner.builds==8,"definition builds");
  std::cout<<"final A="<<a.handle<<" B="<<b.handle<<std::endl;
  require(a.handle>=0 && b.handle>=0 && a.handle!=b.handle,"launch identity");
  return tests;
}
} // namespace

static void paired(int workers,bool dump,bool member) {
#ifdef HCP_COST
  cost::audit=true;
#endif
  auto tests=run(workers,dump && !member,member);
#ifdef HCP_COST
  measure_copy(tests.front().study,"fixture");
  measure_copy(tests.front().trace,"first_trace");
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

void reuse(int workers,bool dump) {
  for (bool member:{false,true}) paired(workers,dump,member);
}
} // namespace comparison
