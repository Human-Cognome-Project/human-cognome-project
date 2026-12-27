// A bounded Warm v3 family with a residual part, repeated exposed units
// and shared definition and membership fields. No assembled projection in execution.
#include "comparison.h"
#ifdef HCP_COST
#include "bindings.h"
#include "roster.h"
#include "inventory.h"
#include <charconv>
#include <random>
#include "picosha2.h"
#include <filesystem>
#include <iomanip>
#include <memory>
#include <sstream>
namespace comparison::cost {
void seed_live();
Input acquire_live(Publication,std::shared_ptr<void> &guard);
Input restore_live(const Input &,const std::string &);
void save_live(const Input &,const warm::Bundle &,const State &,const std::string &);
}
#include <cstring>
#endif
#include "coherence.h"
#include "letter_projection_fixture.h"
#include "engine/snode_tree_owner.h"
#include "engine/transfer.h"
#include "field/numeric_ir.h"
#include "prepared_metrics.h"
#include "taichi/ir/transforms.h"
#include "taichi/codegen/compiled_kernel_data.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <set>
#include <cmath>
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
  // An unrelated singleton aggregate can have a hidden unit with
  // dormant membership. It supplies only its own definition packet.
  if (use.exposure==warm::Exposure::Aggregate && width==0 && root.mass==1 &&
      root.member_of.empty()) {
    const auto &edge=root.parents.front();
    const auto &hidden=resolve(b,edge.target.object);
    if (edge.ordinal || edge.contribution!=1 || !(hidden.ref==edge.target) ||
        !hidden.parents.empty() || hidden.mass!=1) return {};
    // The single hidden unit may only name dormant memberships.
    // Reject a cover with a hidden contribution to an active field.
    for (auto &selection:b.selections) for (auto &part:selection.parts) {
      const auto &active=listed(b,part);
      if (active.ref.object==hidden.ref.object) return {};
      for (auto &a:active.member_of) for (auto &g:hidden.member_of)
        if (a.object==g.object) return {};
    }
    const auto &v=in.pose.at(id);
    pose.assign(v.begin(),v.end());
    return Binding{root.ref,hidden.ref,hidden.ref,{},0};
  }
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

// Keep the six original IDs and lanes fixed. Insert one unrelated
// aggregate after each of the first 'extra' entries, before the edited tail.
Study unrelated(int extra) {
  auto study=mixed(6,true);
  auto &in=study.input;
  auto &b=in.bundle;
  b.ref.revision=pin(700+extra);
  auto tool=[&](int n) {
    auto t=b.tools[1];
    t.ref={letter_fixture::object(letter_fixture::floor_address(3500+n)),pin(710+n)};
    return t;
  };
  auto g=tool(0),hidden=tool(1),c=tool(2);
  hidden.member_of={g.ref};
  c.parents.push_back({hidden.ref,0,{},1});
  for (auto &t:{g,hidden,c}) b.tools.push_back(t);
  for (int i=0;i<extra;++i) {
    Id id{b.selections[2*i].entry+1,{}};
    b.structural_occurrences.push_back({id,c.ref.object,0});
    b.structural_occurrences.push_back({{id.entry,{0}},hidden.ref.object,0});
    b.selections.insert(b.selections.begin()+2*i+1,{id.entry,warm::Exposure::Aggregate,{}});
    in.pose[id]={42,0,0};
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
constexpr int max_definitions=3;
constexpr int max_fields=max_definitions+2; // unit, optional membership, parent pins
// A pointer owns the mutable occurrence, including all constituent slots.
// The partitioned layout is retained for the #601 cost comparison only.
struct Cells {
  SNode &lanes,&bodies;
  int base,limit;
  SNode *id,*open,*pending,*evaluated;
  Triple x,trial,offset,carry,target,local,change,next,delta;
  Cells(SNode &r,int start,int count,int parts)
      :lanes(r.pointer(Axis(0),count)),bodies(lanes.dense(Axis(1),parts+1)),
       base(start),limit(count),
       id(place(lanes,PrimitiveType::u64)),open(place(lanes,PrimitiveType::i32)),
       pending(place(bodies,PrimitiveType::i32)),evaluated(place(bodies,PrimitiveType::i32)),
       x(triple(bodies)),trial(triple(bodies)),offset(triple(bodies)),
       carry(triple(bodies)),target(triple(bodies)),local(triple(lanes)),
       change(triple(lanes)),next(triple(lanes)),delta(triple(lanes)) {}
};
struct Layout {
  std::vector<Cells> cells;
  static std::vector<Cells> branches(SNode &r,int parts,const std::vector<int> &limits) {
    std::vector<Cells> out;
    out.reserve(limits.size());
    int base=0;
    for (int count:limits) {
      out.emplace_back(r,base,count,parts);
      base+=count;
    }
    return out;
  }
  SNode &shared;
  SNode *touched,*wake,*mass,*weight;
  Triple centre,moment;
  SNode *kind{},*members{};
  SNode *examined{},*visits{},*reads{};
  Layout(SNode &r,int parts,const std::vector<int> &limits,int pins=0,bool measure=false)
      :cells(branches(r,parts,limits)),shared(r.dense(Axis(0),(pins ? pins : int(limits.size()))+2)),
       touched(place(shared,PrimitiveType::i32)),wake(place(shared,PrimitiveType::i32)),
       mass(place(shared)),weight(place(shared)),centre(triple(shared)),moment(triple(shared)) {
    if (!pins) return;
    require(cells.size()==1,"expected one occurrence pool");
    kind=place(cells.front().lanes,PrimitiveType::i32);
    members=place(r.dense(Axis(0),limits.front()),PrimitiveType::i32);
    if (measure) {
      examined=place(shared,PrimitiveType::i32);
      visits=place(shared,PrimitiveType::i32);
      reads=place(shared,PrimitiveType::i32);
    }
  }
};

enum class Traversal { Direct,Adaptive,Single,Members };

struct Emit : IRBuilder {
  engine::Runtime &r;
  Layout &s;
  Emit(engine::Runtime &r,Layout &s):r(r),s(s) {}
  V arg(int i) { return create_arg_load({i},PrimitiveType::i32,false,0); }
  V read(SNode *v,const Ix &ix) { return create_global_load(create_global_ptr(v,ix)); }
  void write(SNode *v,const Ix &ix,V t) { create_global_store(create_global_ptr(v,ix),t); }
  V flag(SNode *v,const Ix &ix) { return create_cmp_ne(read(v,ix),get_int32(0)); }
  void bit(SNode *v,const Ix &ix,V b) { write(v,ix,create_select(b,get_int32(1),get_int32(0))); }
  V either(V a,V b) { return create_logical_or(a,b); }
  V nz(V a) { return create_cmp_ne(a,get_float32(0)); }
  V real(V a) { return create_cast(a,PrimitiveType::f32); }
  V any(Vec a) { return either(nz(a[0]),either(nz(a[1]),nz(a[2]))); }

  void touch(V group,V width,V common) {
    write(s.touched,{group},get_int32(2));
    auto shared=get_if_guard(create_if(width),true);
    write(s.touched,{get_int32(0)},get_int32(2));
    auto member=get_if_guard(create_if(create_cmp_eq(common,get_int32(2))),true);
    write(s.touched,{get_int32(1)},get_int32(2));
  }
  void admit() {
    touch(create_add(arg(1),arg(5)),arg(3),arg(5));
    auto &l=s.cells.front();
    auto i=arg(0);
    write(s.kind,{i},arg(1));
    write(l.id,{i},create_arg_load({2},PrimitiveType::u64,false,0));
    bit(l.open,{i},create_cmp_ne(arg(3),get_int32(0)));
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
    touch(create_add(arg(1),arg(3)),arg(2),arg(3));
    auto &l=s.cells.front();
    auto i=arg(0);
    auto ptr=create_global_ptr(&l.lanes,{i});
    ptr->is_cell_access=true;
    insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::deactivate,&l.lanes,ptr));
  }
  void expose() {
    touch(create_add(arg(1),arg(3)),arg(2),arg(3));
    auto &l=s.cells.front();
    auto i=arg(0);
    auto show=arg(4);
    write(l.open,{i},show);
    for (int a=0;a<3;++a) write(l.change[a],{i},get_float32(0));
    auto loop=create_range_for(get_int32(1),create_add(arg(2),get_int32(1)),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto j=get_loop_index(loop);
    for (int a=0;a<3;++a) {
      auto p=read(l.x[a],{i,get_int32(0)}),x=read(l.x[a],{i,j});
      auto offset=read(l.offset[a],{i,j});
      write(l.offset[a],{i,j},create_select(show,offset,create_sub(x,p)));
      write(l.x[a],{i,j},create_select(show,create_add(p,offset),x));
    }
  }

  // A flat root pointer has a known coordinate domain. Test native
  // activity before any payload access, including in the observer.
  template<class F>
  void each(Cells &l,Traversal method,F body) {
    if (method==Traversal::Members) {
      auto loop=create_range_for(arg(9),arg(10),false,r.cpu_threads());
      auto scope=get_loop_guard(loop);
      body(read(s.members,{get_loop_index(loop)}));
      return;
    }
    if (method!=Traversal::Direct) {
      auto loop=create_struct_for(&l.lanes,false,r.cpu_threads(),method==Traversal::Single ? 1 : 0);
      auto scope=get_loop_guard(loop);
      body(get_loop_index(loop,0));
      return;
    }
    auto loop=create_range_for(get_int32(0),get_int32(l.limit),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto i=get_loop_index(loop);
    auto ptr=create_global_ptr(&l.lanes,{i});
    ptr->is_cell_access=true;
    auto present=insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::is_active,&l.lanes,ptr));
    auto active=get_if_guard(create_if(present),true);
    body(i);
  }

  // Once per changed roster. Atomics assign disjoint destinations in
  // each definition's interval. No occurrence payload is moved.
  void compact() {
    auto &l=s.cells.front();
    auto cursor=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto loop=create_range_for(get_int32(0),arg(1),false,r.cpu_threads());
    auto scope=get_loop_guard(loop);
    auto i=get_loop_index(loop);
    auto ptr=create_global_ptr(&l.lanes,{i});
    ptr->is_cell_access=true;
    auto present=insert(Stmt::make_typed<SNodeOpStmt>(SNodeOpType::is_active,&l.lanes,ptr));
    auto active=get_if_guard(create_if(present),true);
    auto pin=read(s.kind,{i});
    auto at=create_atomic_add(create_external_ptr(cursor,{pin}),get_int32(1));
    write(s.members,{at},i);
  }

  // One specialization per parent pin. Each repeated child is one
  // unit. The undisclosed final unit stays with its parent.
  void walk(Cells &l,int width,bool member,int capacity,int parts,
            Traversal method=Traversal::Direct) {
    each(l,method,[&](V i) {
      auto phase=[&](int n){return create_if(create_cmp_eq(arg(3),get_int32(n)));};
      {
        auto advance=get_if_guard(phase(0),true);
        motion(l,i,width,member);
      }
      {
        auto gather=get_if_guard(phase(1),true);
        contribute(l,i,width,member,capacity,parts);
      }
      auto commit=get_if_guard(phase(2),true);
      publish(l,i,width,member);
    });
  }

  // Frame args describe the map from local positions to common units.
  V common_position(V x,int a) { return create_add(real(arg(6+a)),create_mul(real(arg(5)),x)); }
  void motion(Cells &l,V i,int width,bool member) {
    auto initialize=arg(0),all=arg(1);
    auto parent=arg(2);
    V moved=get_int32(0);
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
        auto displacement=[&](V f) {
          auto d=create_sub(read(s.centre[a],{f}),common_position(x,a));
          return create_div(d,real(arg(5)));
        };
        auto unit=width ? displacement(get_int32(0)) : nullptr;
        auto group=displacement(parent);
        auto membership=[&]{ return displacement(get_int32(1)); };
        V correction;
        if (!width) correction=group;
        else if (j) {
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
      V changed=get_int32(0);
      for (int a=0;a<3;++a)
        changed=either(changed,create_cmp_ne(read(l.trial[a],ix),read(l.x[a],ix)));
      auto dirty=[&](V f,V condition) {
        auto mark=get_if_guard(create_if(condition),true);
        create_atomic_or(create_global_ptr(s.touched,{f}),get_int32(1));
      };
      dirty(parent,changed);
      if (width) {
        auto contributes=j ? changed :
            create_logical_and(changed,create_cmp_eq(open,get_int32(0)));
        dirty(get_int32(0),contributes);
        if (member) dirty(get_int32(1),contributes);
      }
      moved=either(moved,changed);
      if (!j) for (int a=0;a<3;++a)
        carry[a]=create_sub(read(l.trial[a],ix),read(l.x[a],ix));
    };
    body(0);
    if (!width) return;
    auto exposed=get_if_guard(create_if(open),true);
    for (int j=1;j<=width;++j) body(j);
    auto calculate=create_if(either(moved,either(initialize,all)));
    {
      auto clean=get_if_guard(calculate,false);
      for (int a=0;a<3;++a) {
        write(l.next[a],{i},read(l.local[a],{i}));
        write(l.delta[a],{i},get_float32(0));
      }
    }
    auto dirty=get_if_guard(calculate,true);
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

  // Diagnostics reserve independent slots for each visit and XYZ load.
  // Also count every native gather iteration before testing dirty flags.
  static int trace_size(int capacity,int parts) { return 2+capacity+3*capacity*(parts+1); }

  void contribute(Cells &l,V i,int width,bool member,int capacity,int parts) {
    // The scale probe omits per-source diagnostics from timed walks.
    auto trace=capacity ? create_ndarray_arg_load({4},PrimitiveType::i32,1,0) : nullptr;
    int stride=trace_size(capacity,parts);
    auto count=[&](V at) {
      return create_atomic_add(create_external_ptr(trace,{at}),get_int32(1));
    };
    auto count_work=[&](SNode *counter,V field) {
      if (!counter) return;
      auto enabled=get_if_guard(create_if(arg(4)),true);
      create_atomic_add(create_global_ptr(counter,{field}),get_int32(1));
    };
    auto parent=arg(2);
    count_work(s.examined,parent);
    if (trace) {
      count(create_add(get_int32(max_fields*stride),parent));
      auto coordinate=create_add(i,get_int32(l.base));
      auto worker=insert(Stmt::make_typed<InternalFuncStmt>("linear_thread_idx",Ix{}));
      auto tag=create_add(get_int32(max_fields*(stride+1)),coordinate);
      create_global_store(create_external_ptr(trace,{tag}),create_add(worker,get_int32(1)));
    }
    auto packet=[&](V f,bool shared) {
      auto dirty=get_if_guard(create_if(either(arg(1),flag(s.touched,{f}))),true);
      count_work(s.visits,f);
      auto base=create_mul(f,get_int32(stride));
      auto put=[&](V pos,V value) {
        create_global_store(create_external_ptr(trace,{create_add(base,pos)}),value);
      };
      if (trace) put(create_add(count(base),get_int32(2)),create_add(i,get_int32(l.base)));
      auto open=flag(l.open,{i});
      auto from=create_select(open,get_int32(shared),get_int32(0));
      auto n=create_select(open,get_int32(width+1),get_int32(1));
      auto exact=create_select(open,get_int32(1),get_int32(shared ? width : width+1));
      auto slots=create_range_for(from,n,false,1);
      auto part=get_loop_guard(slots);
      auto j=get_loop_index(slots);
      if (trace) {
        auto index=count(create_add(base,get_int32(1)));
        auto start=create_add(get_int32(2+capacity),create_mul(index,get_int32(3)));
        put(start,create_add(i,get_int32(l.base)));
        put(create_add(start,get_int32(1)),j);
        put(create_add(start,get_int32(2)),exact);
      }
      count_work(s.reads,f);
      auto weight=real(exact);
      create_atomic_add(create_global_ptr(s.weight,{f}),weight);
      for (int a=0;a<3;++a) {
        auto x=common_position(read(l.trial[a],{i,j}),a);
        create_atomic_add(create_global_ptr(s.moment[a],{f}),create_mul(weight,x));
      }
    };
    packet(parent,false);
    if (width) packet(get_int32(0),true);
    if (member) packet(get_int32(1),true);
  }

  // Launch after all definitions have contributed. Empty scratch is
  // restored here, before any occurrence consumes the completed packet.
  void finish() {
    auto fields=create_range_for(get_int32(0),arg(1),false,r.cpu_threads());
    auto scope=get_loop_guard(fields);
    auto f=get_loop_index(fields);
    auto reason=read(s.touched,{f});
    write(s.wake,{f},get_int32(0));
    auto calculate=get_if_guard(create_if(either(arg(0),reason)),true);
    auto total=read(s.weight,{f});
    V changed=either(create_cmp_eq(reason,get_int32(2)),create_cmp_ne(read(s.mass,{f}),total));
    write(s.touched,{f},get_int32(0));
    write(s.mass,{f},total);
    write(s.weight,{f},get_float32(0));
    auto live=get_if_guard(create_if(nz(total)),true);
    for (int a=0;a<3;++a) {
      auto next=create_div(read(s.moment[a],{f}),total);
      write(s.moment[a],{f},get_float32(0));
      changed=either(changed,create_cmp_ne(next,read(s.centre[a],{f})));
      write(s.centre[a],{f},next);
    }
    bit(s.wake,{f},changed);
  }

  void publish(Cells &l,V i,int width,bool member) {
    auto edit=arg(0);
    auto open=flag(l.open,{i});
    V local=get_int32(0),self=get_int32(0);
    for (int a=0;a<3;++a) {
      auto next=read(l.next[a],{i}),d=read(l.delta[a],{i});
      local=either(local,create_cmp_ne(next,read(l.local[a],{i})));
      self=either(self,either(nz(d),nz(read(l.change[a],{i}))));
      write(l.local[a],{i},next);
      write(l.change[a],{i},d);
    }
    auto n=create_select(open,get_int32(width+1),get_int32(1));
    auto parts=create_range_for(get_int32(0),n,false,1);
    auto part=get_loop_guard(parts);
    auto j=get_loop_index(parts);
    auto root=create_cmp_eq(j,get_int32(0));
    V wake=either(create_logical_and(edit,flag(l.pending,{i,j})),flag(s.wake,{arg(2)}));
    if (width) {
      V common=flag(s.wake,{get_int32(0)});
      if (member) common=either(common,flag(s.wake,{get_int32(1)}));
      wake=either(wake,create_logical_and(either(create_cmp_ne(j,get_int32(0)),
                  create_cmp_eq(open,get_int32(0))),common));
    }
    wake=either(wake,create_logical_and(open,either(local,create_logical_and(root,self))));
    for (int a=0;a<3;++a) {
      auto next=read(l.trial[a],{i,j});
      wake=either(wake,either(nz(read(l.carry[a],{i,j})),create_cmp_ne(next,read(l.x[a],{i,j}))));
      write(l.x[a],{i,j},next);
    }
    bit(l.pending,{i,j},wake);
  }

  // Coordinate-addressed diagnostics. No traversal order input.
  void observe(int parts) {
    auto out=create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto tags=create_ndarray_arg_load({1},PrimitiveType::u64,1,0);
    auto put=[&](V at,V v){ create_global_store(create_external_ptr(out,{at}),v); };
    for (int f=0;f<max_fields;++f) {
      for (int a=0;a<3;++a) put(get_int32(4*f+a),read(s.centre[a],{get_int32(f)}));
      put(get_int32(4*f+3),read(s.mass,{get_int32(f)}));
    }
    for (auto &l:s.cells) each(l,Traversal::Direct,[&](V i) {
      auto coordinate=create_add(i,get_int32(l.base));
      create_global_store(create_external_ptr(tags,{coordinate}),read(l.id,{i}));
      auto base=create_mul(coordinate,get_int32(stride(parts)));
      int offset=4*max_fields;
      auto emit=[&](V v){ put(create_add(base,get_int32(offset++)),v); };
      emit(real(coordinate));
      emit(real(read(l.open,{i})));
      for (auto v:l.local) emit(read(v,{i}));
      for (auto v:l.change) emit(read(v,{i}));
      for (int j=0;j<=parts;++j) {
        Ix ix{i,get_int32(j)};
        for (auto &t:{l.x,l.carry,l.target,l.offset}) for (auto v:t) emit(read(v,ix));
        emit(real(read(l.evaluated,ix)));
        emit(real(read(l.pending,ix)));
      }
      require(offset==4*max_fields+stride(parts),"reader stride");
    });
  }
  static int stride(int parts) { return 8+14*(parts+1); }
};

// Shared, edit-time membership. The host supplies only range sizes.
// The native scan takes its pin from each active occurrence. A change
// of exposure within the same occurrence preserves its membership.
struct Directory {
  Code compact;
  std::vector<int> count,start;
  Ndarray cursor;
  int high{};
  bool dirty{};
  Directory(engine::Runtime &r,int pins)
      :count(pins),start(pins+1),cursor(&r.program(),PrimitiveType::i32,{pins}) {}
  void changed(int pin,int address,int delta) {
    count.at(pin)+=delta;
    high=std::max(high,address+1);
    dirty=true;
  }
  void refresh(engine::Runtime &r) {
    if (!dirty) return;
    int pins=int(count.size());
    for (int n=0;n<pins;++n) start[n+1]=start[n]+count[n];
    engine::upload(cursor,start.data(),pins*sizeof(int));
    auto ctx=compact.make_context();
    ctx.set_arg_ndarray({0},cursor);
    ctx.set_arg_int({1},high);
    compact.launch(ctx);
    r.synchronize();
    std::vector<int> ends(pins);
    engine::readback(cursor,ends.data(),pins*sizeof(int));
    require(std::equal(ends.begin(),ends.end(),start.begin()+1),"membership count mismatch");
    dirty=false;
  }
};

struct Claim { Count entry,version; int lane,program; bool open; };

struct Owner {
  engine::Runtime &runtime;
  Layout &layout;
  int capacity,parts;
  bool dump;
  Code admit,release,expose,finish,reader;
  Directory directory;
  std::vector<Claim> claims;
  std::vector<int> trace; // diagnostics only
  int visits(int f) const { return trace.at(f*Emit::trace_size(capacity,parts)); }
  int sources(int f) const { return trace.at(f*Emit::trace_size(capacity,parts)+1); }
  std::vector<int> coordinates(int f) const {
    auto start=trace.begin()+f*Emit::trace_size(capacity,parts)+2;
    require(visits(f)>=0 && visits(f)<=capacity,"entry count");
    return {start,start+visits(f)};
  }
  int iterations(int n) const {
    return trace.at(max_fields*Emit::trace_size(capacity,parts)+common()+n);
  }
  int coordinate(Claim h) const { return h.lane; }
  int worker(Claim h) const {
    return trace.at(trace.size()-capacity+coordinate(h))-1;
  }
  Count serial{};
  int builds{};
  using Access=engine::testing::CompiledKernelAccess;
  struct Definition : Binding {
    Code walk;
    const CompiledKernelData *data;
    int handle{-1};
    int scale{1};
    std::array<int,3> origin{};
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
      :runtime(r),layout(l),capacity(capacity),parts(parts),dump(dump),directory(r,max_definitions) {
    claims.reserve(capacity);
    trace.resize(max_fields*(1+Emit::trace_size(capacity,parts))+capacity);
    definitions.reserve(max_definitions);
    auto integer=Param::scalar(PrimitiveType::i32);
    Emit a(r,l),b(r,l),c(r,l),d(r,l),f(r,l),index(r,l);
    index.compact();
    directory.compact=compile(index,"reuse_compact",{Param::array(PrimitiveType::i32),integer});
    a.admit();
    admit=compile(a,"reuse_init",{integer,integer,Param::scalar(PrimitiveType::u64),integer,
                                  Param::array(PrimitiveType::f32),integer});
    b.retire();
    release=compile(b,"reuse_release",std::vector<Param>(4,integer));
    c.expose();
    expose=compile(c,"reuse_expose",std::vector<Param>(5,integer));
    d.finish();
    finish=compile(d,"reuse_finish",{integer,integer});
    f.observe(parts);
    reader=compile(f,"reuse_diagnostic",{Param::array(PrimitiveType::f32),
                                         Param::array(PrimitiveType::u64)});
  }

  int program(const Binding &pin) {
    if (!pin.width && (definitions.empty() || pin.unit.object==definitions.front().unit.object)) return -1;
    if (pin.width && !definitions.empty() && (!(definitions.front().unit==pin.unit) ||
        !(definitions.front().member==pin.member))) return -1;
    for (int n=0;n<int(definitions.size());++n) {
      const auto &def=definitions[n];
      if (def.parent.object==pin.parent.object)
        return def.parent==pin.parent && def.width==pin.width && def.residual==pin.residual ? n : -1;
    }
    int n=int(definitions.size());
    if (n==max_definitions) return -1;
    Emit ir(runtime,layout);
    ir.walk(layout.cells.front(),pin.width,pin.member.has_value(),capacity,parts,Traversal::Members);
    auto integer=Param::scalar(PrimitiveType::i32);
    auto name="reuse_walk_"+std::string(1,char('A'+n));
    auto k=compile(ir,name,{integer,integer,integer,integer,Param::array(PrimitiveType::i32),
                            integer,integer,integer,integer,integer,integer});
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
    if (lane<0 || lane>=capacity || rank!=int(claims.size())) return false;
    auto &use=in.bundle.selections.at(rank);
    for (auto h:claims) if (lane==h.lane || use.entry==h.entry) return false;
    std::vector<float> pose;
    auto pin=bind_cover(in,rank,parts,pose);
    if (!pin) return false;
    int n=program(*pin);
    if (n<0) return false;
    auto &def=definitions[n];
    auto ctx=admit.make_context();
    ctx.set_arg_int({0},lane);
    ctx.set_arg_int({1},n);
    ctx.set_arg_uint({2},use.entry);
    ctx.set_arg_int({3},def.width);
    auto seed=bind(ctx,4,PrimitiveType::f32,pose);
    ctx.set_arg_int({5},common());
    admit.launch(ctx);
    runtime.synchronize();
    directory.changed(n,lane,1);
    claims.push_back({use.entry,++serial,lane,n,def.width!=0});
    return true;
  }
  bool current(Claim ticket) const {
    for (auto &h:claims) if (h.lane==ticket.lane)
      return h.entry==ticket.entry && h.version==ticket.version && h.program==ticket.program;
    return false;
  }
  bool edit(Claim h,bool open) {
    if (!current(h) || !definitions[h.program].width) return false;
    auto it=std::find_if(claims.begin(),claims.end(),[&](Claim c){return c.lane==h.lane;});
    if (it->open==open) return false;
    launch(expose,{h.lane,h.program,definitions[h.program].width,common(),open});
    it->open=open;
    return true;
  }
  void pop() {
    auto h=claims.back();
    auto &def=definitions.at(h.program);
    launch(release,{h.lane,h.program,def.width,common()});
    directory.changed(h.program,h.lane,-1);
    claims.pop_back();
  }
  void step(bool all,bool initialize) {
    directory.refresh(runtime);
    std::fill(trace.begin(),trace.end(),0);
    std::unique_ptr<Ndarray> diagnostic;
    for (int phase:{0,1,2}) {
      for (int n=0;n<int(definitions.size());++n) {
        auto &def=definitions[n];
        if (!directory.count[n]) continue;
        require(Access::code(def.walk)==def.data && def.scale>0,"traversal identity or scale");
        auto ctx=def.walk.make_context();
        ctx.set_arg_int({0},initialize);
        ctx.set_arg_int({1},all);
        ctx.set_arg_int({2},common()+n);
        ctx.set_arg_int({3},phase);
        if (diagnostic) ctx.set_arg_ndarray({4},*diagnostic);
        else diagnostic=bind(ctx,4,PrimitiveType::i32,trace);
        ctx.set_arg_int({5},def.scale);
        for (int a=0;a<3;++a) ctx.set_arg_int({6+a},def.origin[a]);
        ctx.set_arg_int({9},directory.start[n]);
        ctx.set_arg_int({10},directory.start[n+1]);
        def.walk.launch(ctx);
        runtime.synchronize();
        auto &registration=def.data->get_handle();
        require(registration.has_value(),"unregistered traversal");
        if (def.handle<0) def.handle=registration->get_launch_id();
        require(def.handle==registration->get_launch_id(),"changed launch handle");
      }
      if (phase==1) launch(finish,{all,common()+int(definitions.size())});
    }
    if (diagnostic) engine::readback(*diagnostic,trace.data(),trace.size()*sizeof(int));
    for (int n=0;n<int(definitions.size());++n)
      require(iterations(n)==directory.count[n],"native traversal population");
  }

  State observe() {
    std::vector<Count> tags(capacity);
    std::vector<float> out(4*max_fields+Emit::stride(parts)*capacity);
    auto ctx=reader.make_context();
    auto output=bind(ctx,0,PrimitiveType::f32,out);
    auto entries=bind(ctx,1,PrimitiveType::u64,tags);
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
    std::vector<std::string> labels;
    auto packet=[&](const std::string &label) {
      int f=labels.size();
      labels.push_back(label);
      auto centre=xyz();
      auto mass=out.at(k++);
      if (!mass) return;
      auto &p=state.fields[label];
      p.xyz=centre;
      p.dirty=visits(f)>0;
      p.mass=mass;
    };
    packet(unit);
    if (first.member) packet(membership(first.member->object));
    for (auto &def:definitions) packet(identity(K::SiblingDefinition,warm::key(def.parent.object)));
    // Host claims locate diagnostic rows only.
    for (auto h:claims) {
      require(worker(h)>=0,"missed active coordinate");
      k=4*max_fields+Emit::stride(parts)*coordinate(h);
      auto &def=definitions.at(h.program);
      auto key=warm::key(def.parent.object);
      auto group=identity(K::SiblingDefinition,key);
      int lane=int(out.at(k++));
      require(lane==coordinate(h) && tags.at(lane)==h.entry,"native coordinate or entry mismatch");
      tags[lane]=0;
      bool open=out.at(k++);
      int width=def.width;
      require(open==h.open,"native exposure");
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
            for (int a=0;a<3;++a) {
              d[a]=label==local ? p.xyz[a]-x[a] :
                  (p.xyz[a]-(def.origin[a]+def.scale*x[a]))/def.scale;
            }
          }
          b.rows.push_back({label,w,mass,d,self});
          b.divisor+=float(w);
        };
        if (width && (j || !open)) response(unit,j ? 1 : width);
        response(group,open ? 1 : mass);
        if (open) response(local,mass,!j,j ? j-1 : 0);
        if (def.member && (j || !open)) response(membership(def.member->object),j ? 1 : width);
      }
    }
    require(std::all_of(tags.begin(),tags.end(),[](Count id){return id==0;}),
            "retired lane visited");
    // Check every executed gather against the independently decoded
    // cover. Do not infer a visit from a response or a pending bit.
    for (int f=0;f<int(labels.size());++f) {
      if (!visits(f)) {
        require(!sources(f),"reads on skipped packet");
        continue;
      }
      const auto &point=state.fields.at(labels[f]);
      require(sources(f)==int(point.ordered.size()),"wrong number of source reads");
      std::set<int> entries;
      using Load=std::array<int,3>;
      std::multiset<Load> expected,actual;
      int at=f*Emit::trace_size(capacity,parts)+2+capacity;
      for (const auto &[id,ordinal,weight]:point.ordered) {
        auto pos=std::find_if(claims.begin(),claims.end(),[entry=id.entry](Claim h){return h.entry==entry;});
        require(pos!=claims.end(),"unclaimed source");
        entries.insert(coordinate(*pos));
        int slot=id.path.empty() ? 0 : int(id.path.front())+1;
        expected.insert(Load{coordinate(*pos),slot,int(weight)});
        actual.insert(Load{trace.at(at),trace.at(at+1),trace.at(at+2)});
        at+=3;
      }
      auto seen=coordinates(f);
      require(actual==expected,"native source or share");
      require(std::is_permutation(seen.begin(),seen.end(),entries.begin(),entries.end()),
              "extra or missing entry visit");
    }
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
    check(identity(K::ParentValue,key,{},name({owner.claims[rank].entry,{}})),mass-1,local);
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
  Layout l(*root,parts,{capacity},max_definitions);
  tree.node=tree.program->add_snode_tree(std::move(root),false);
  Owner owner(runtime,l,capacity,parts,dump);
  engine::SNodeTreeOwner::Drain drain(tree);
  auto ids=runtime.issued_snode_ids();
  std::vector<SNode *> nodes{tree.node->root(),&l.shared};
  for (auto &cells:l.cells) nodes.insert(nodes.end(),{&cells.lanes,&cells.bodies});
  prepared_test::Metrics metrics(runtime,nodes);
  std::cout<<"bytes owner="<<sizeof(Owner)<<" layout="<<sizeof(Layout)
           <<" cells="<<l.cells.capacity()*sizeof(Cells)<<" definition="<<sizeof(Owner::Definition)<<" claim="<<sizeof(Claim)
           <<" claims_capacity="<<owner.claims.capacity()
           <<" diagnostic_buffers="<<capacity*sizeof(Count)+(4*max_fields+capacity*Emit::stride(parts))*sizeof(float)
           <<" trace="<<owner.trace.size()*sizeof(int)<<" code="<<sizeof(Code)<<std::endl;
  auto report=[&](const char *stage) {
    std::cout<<"reuse "<<stage<<" live="<<owner.claims.size()
             <<" builds="<<owner.builds<<" compiled="<<owner.compiled()
             <<" snodes="<<runtime.issued_snode_ids()<<" lanes=";
    for (auto h:owner.claims) std::cout<<h.lane<<",";
    for (int n=0;n<int(owner.definitions.size());++n) {
      auto &def=owner.definitions[n];
      std::cout<<" width="<<def.width<<" live="<<owner.directory.count[n]<<" handle="<<def.handle;
    }
    if (!owner.claims.empty()) {
      for (int f=0;f<owner.common()+int(owner.definitions.size());++f) {
        std::cout<<" packet="<<f<<" visits="<<owner.visits(f)<<" reads="<<owner.sources(f)<<" path=";
        for (int i:owner.coordinates(f)) std::cout<<i<<",";
      }
    }
    if (!owner.claims.empty()) {
      for (int n=0;n<int(owner.definitions.size());++n)
        std::cout<<" branch"<<n<<"="<<owner.iterations(n);
      std::cout<<" coordinate/worker=";
      for (auto h:owner.claims) std::cout<<owner.coordinate(h)<<"/"<<owner.worker(h)<<",";
    }
    auto sample=metrics.sample();
    auto *exec=metrics.impl.get_runtime_executor();
    for (auto &cells:l.cells) {
      auto *list=metrics.query<void *>("LLVMRuntime_get_element_lists",
                                      exec->get_llvm_runtime(),cells.lanes.id);
      require(metrics.list_bytes(list)==0,"flat walk or observer built a traversal list");
    }
    std::cout<<" lists="<<sample.chunks<<" requested="<<sample.requested<<std::endl;
    require(runtime.issued_snode_ids()==ids && owner.compiled()==Count(owner.builds) &&
            owner.builds==6+int(owner.definitions.size()),"new kernel or layout");
  };
  report("common");
  std::vector<Replay> tests;
  auto activate=[&](const Input &in,int rank) {
    // Reserve the same coordinates for A and B across the dilution tests.
    auto index=in.bundle.selections.at(rank).entry-((Count(1)<<40)+7);
    int lane=index%3 ? std::array<int,4>{3,5,8,10}.at(index/3) : int((index/3*5+1)%capacity);
    require(owner.add(in,rank,lane),"admission");
  };
  auto clear=[&] { while (!owner.claims.empty()) owner.pop(); };
  auto exercise=[&](Study study,bool all,bool asleep=false) {
    Trace trace;
    auto &in=study.input;
    std::size_t poses=0;
    for (int i=0;i<int(in.bundle.selections.size());++i) {
      auto previous=owner.claims;
      activate(in,i);
      for (auto h:previous) require(owner.current(h),"growth lost claim");
      poses+=std::max<std::size_t>(1,in.bundle.selections[i].parts.size());
      int n=i+1;
      if ((n&(n-1))==0 || n==int(in.bundle.selections.size())) {
        owner.step(all,true);
        auto initial=owner.observe();
        coherence::centres(initial);
        require(initial.bodies.size()==poses,"population");
        for (auto &[id,b]:initial.bodies) require(b.xyz==in.pose.at(id),"admission changed a pose");
        if (n==2 && !member && !asleep && owner.claims[0].program!=owner.claims[1].program)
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
      require(owner.visits(1)==6 && owner.sources(1)==10,
              "unrelated lane visited by F");
      std::cout<<"F extra="<<owner.claims.size()-6<<" visits="<<owner.visits(1)
               <<" reads="<<owner.sources(1)<<" mass=10 moment=50 x=5"<<std::endl;
    }
    if (in.bundle.selections.size()==7) {
      require(owner.visits(0)==7 && owner.visits(1)==4 && owner.visits(2)==3 &&
              owner.sources(0)==11 && owner.sources(1)==12 && owner.sources(2)==6,
              "initial participant visits");
    }
    auto h=owner.claims.back();
    bool interior=study.actions.size()>2 && study.actions[2].entry!=h.entry;
    if (interior) h=owner.claims.front();
    auto previous=owner.claims;
    for (auto &action:study.actions) {
      if (!action.tick) {
        require(action.entry==h.entry && owner.edit(h,!action.paths.empty()),"edit claim");
        for (auto handle:previous) require(owner.current(handle),"lost claim");
      }
      owner.step(all,!action.tick);
      trace.push_back(owner.observe());
      coherence::centres(trace.back());
      if (action.tick) coherence::tick(trace[trace.size()-2],trace.back(),all,true);
      if (trace.size()==2 && study.actions.size()>2) {
        require(!owner.edit(h,true),"accepted redundant exposure");
        check_preserved(trace.back(),owner.observe());
      }
      if (asleep && trace.size()==3) {
        require(owner.sources(0)==5 && owner.visits(2)==(all ? 1 : 0),
                "dirty unit omitted a sleeper or clean B was polled");
      }
      if (member && in.bundle.selections.size()>6) {
        auto extra=owner.common()+owner.claims[1].program;
        require(owner.visits(extra)==(all ? int(in.bundle.selections.size())-6 : 0),
                "unexpected unrelated packet work");
        auto &root=listed(in.bundle,{in.bundle.selections[1].entry,{}});
        auto &hidden=resolve(in.bundle,root.parents.front().target.object);
        require(!trace.back().fields.count(membership(hidden.member_of.front().object)),
                "dormant G opened");
      }
      if (!action.tick) survivors(trace[trace.size()-2],trace.back(),h.entry);
      report(action.label.c_str());
    }
    if (asleep) {
      Id b{owner.claims[1].entry,{}},unit{b.entry,{0}};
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
      if (!interior) {
        owner.pop();
        require(!owner.edit(h,true),"accepted retired handle");
        owner.step(all,true);
        auto reduced=owner.observe();
        survivors(trace.back(),reduced,h.entry);
        report("retire");
        activate(in,int(owner.claims.size()));
        require(!owner.edit(h,false) && owner.claims.back().lane==h.lane &&
                owner.claims.back().entry==h.entry,"accepted stale handle after reuse");
        for (auto other:previous) if (other.entry!=h.entry)
          require(owner.current(other),"retirement lost another claim");
        owner.step(all,true);
        auto reused=owner.observe();
        survivors(reduced,reused,h.entry);
        require(reused.bodies.at(child).xyz==in.pose.at(child),"stale child after reuse");
        owner.step(all,false);
        auto advanced=owner.observe();
        coherence::centres(advanced);
        coherence::tick(reused,advanced,all,true);
        report("reuse");
      }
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
      auto claim=owner.claims.front();
      auto refuse=[&](Input bad) {
        warm::validate(bad.bundle);
        auto serial=owner.serial;
        require(!owner.add(bad,1,6) && owner.serial==serial && owner.claims.size()==1 &&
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
      // Check the supplied entry/path mapping before either history moves.
      auto admitted=[&](const State &state) {
        if (state.bodies.size()!=in.pose.size()) return false;
        for (const auto &[id,x]:in.pose)
          if (state.bodies.at(id).xyz!=x) return false;
        return true;
      };
      require(admitted(actual.front()),"permutation changed initial path pose");
      auto swapped=actual.front();
      std::swap(swapped.bodies.at({claim.entry,{0}}).xyz,swapped.bodies.at({claim.entry,{1}}).xyz);
      require(!admitted(swapped),"undetected repeated-child swap");
      owner.step(canonical.all,false);
      actual.push_back(owner.observe());
      for (int i:{0,1}) coherence::inventory(canonical.trace[i],actual[i]);
      coherence::tick(actual[0],actual[1],canonical.all,true);
      std::cout<<"canonical match permutation="<<mode<<" all="<<canonical.all<<std::endl;
      clear();
    }
  };
  // Fold A to put its two unit shares on one point opposite B's one.
  // First change the whole frame. Then encode A and B in different
  // local frames and let the same native walks combine them.
  auto frames=[&](bool all) {
    const XYZ translation{8,-6,10};
    auto example=[&](bool translated,bool local,bool changed) {
      auto input=mixed(2).input;
      for (int n:{0,1}) {
        auto &d=owner.definitions[n];
        if (local) {
          d.origin=n ? std::array<int,3>{-4,4,0} : std::array<int,3>{8,-6,10};
          d.scale=n ? 4 : 2;
        }
        for (auto &id:input.bundle.selections[n].parts) {
          auto &x=input.pose.at(id);
          if (changed && n && !id.path.empty()) x[0]+=3;
          for (int a=0;a<3;++a) {
            if (translated) x[a]=translation[a]+2*x[a];
            x[a]=(x[a]-d.origin[a])/d.scale;
          }
        }
        activate(input,n);
      }
      require(owner.edit(owner.claims.front(),false),"frame fold");
      owner.step(all,true);
      auto before=owner.observe();
      owner.step(all,false);
      auto after=owner.observe();
      coherence::motion(before,after,all,true);
      clear();
      for (auto &d:owner.definitions) {
        d.origin={};
        d.scale=1;
      }
      return before;
    };
    auto base=example(false,false,false);
    auto shifted=example(true,false,false);
    auto mixed_units=example(false,true,false);
    auto changed=example(false,true,true);
    coherence::inventory(base,shifted);
    coherence::inventory(base,mixed_units);
    auto unit=identity(warm::FieldKind::SiblingDefinition,warm::key(owner.definitions[0].unit.object));
    auto &point=base.fields.at(unit);
    require(point.mass==3 && point.xyz[0]==2 && changed.fields.at(unit).xyz[0]==3,
            "changed geometry lost");
    for (int a=0;a<3;++a) {
      auto c=point.xyz[a];
      require(std::abs(shifted.fields.at(unit).xyz[a]-(translation[a]+2*c))<2e-6f &&
              mixed_units.fields.at(unit).xyz[a]==c,"common centre");
      for (auto &[id,w]:point.sources) {
        auto displacement=[&,id=id,w=w](const State &state) {
          auto &row=state.bodies.at(id).rows.front();
          require(row.field==unit && row.numerator==w,"frame unit share");
          return row.offset[a];
        };
        float d=c-base.bodies.at(id).xyz[a];
        require(std::abs(displacement(shifted)/2-d)<2e-6f &&
                displacement(mixed_units)*(w==2 ? 2 : 4)==d,"scaled displacement");
      }
    }
    std::cout<<"frames unit mass=3 base=2 transformed=12 mixed=2 changed=3"<<std::endl;
  };
  for (bool all:{false,true}) {
    exercise(mixed(member ? 6 : 7,member),all);
    permute(tests.back(),{0});
    if (member) {
      for (int extra:{2,4}) exercise(unrelated(extra),all);
      continue;
    }
    frames(all);
    auto interior=mixed(7);
    for (auto &action:interior.actions)
      if (!action.tick) action.entry=interior.input.bundle.selections.front().entry;
    exercise(interior,all);
    // Reopening without motion may change the FP32 reduction order.
    for (int i=0;i<7;++i) activate(interior.input,i);
    owner.step(all,true);
    auto initial=owner.observe();
    auto first=owner.claims.front();
    for (bool open:{false,true}) {
      require(owner.edit(first,open),"interior edit");
      owner.step(all,true);
    }
    auto reopened=owner.observe();
    auto group=identity(warm::FieldKind::SiblingDefinition,warm::key(owner.definitions[0].parent.object));
    for (auto state:{&initial,&reopened})
      require(std::abs(state->fields.at(group).xyz[0]-160./12)<1e-6,"interior centre");
    require(!owner.edit(first,true),"reopened twice");
    check_preserved(reopened,owner.observe());
    for (auto &[id,b]:initial.bodies)
      require(reopened.bodies.at(id).xyz==b.xyz,"changed no-motion pose");
    report("interior");
    clear();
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
        auto before=owner.claims;
        for (int i=int(before.size());i<n;++i) activate(input,i);
        owner.step(all,true);
        auto expanded=owner.observe();
        if (!before.empty()) survivors(prior,expanded,0);
        for (auto h:before) require(owner.current(h),"growth lost claim");
        owner.step(all,false);
        auto moved=owner.observe();
        require(moved.bodies.size()==expanded.bodies.size(),"live growth");
        coherence::centres(expanded);
        coherence::centres(moved);
        coherence::tick(expanded,moved,all,true);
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
  require(a.data!=b.data && owner.builds==(member ? 9 : 8),"definition builds");
  std::cout<<"final A="<<a.handle<<" B="<<b.handle<<std::endl;
  require(a.handle>=0 && b.handle>=0 && a.handle!=b.handle,"launch identity");
  return tests;
}
} // namespace

#ifdef HCP_COST
#include "traversal.inc"
#endif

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
      coherence::inventory(expected[i],actual[i]);
      if (!i) for (auto &[id,b]:expected[i].bodies)
        require(b.xyz==actual[i].bodies.at(id).xyz,name(id)+" initial pose");
      coherence::centres(expected[i]);
      if (i && test.study.actions.at(i-1).tick)
        coherence::tick(expected[i-1],expected[i],test.all,false);
    }
    std::cout<<"coherent "<<expected.size()<<" frames, all="<<test.all<<"\n";
  }
}

void reuse(int workers,bool dump) {
  for (bool member:{false,true}) paired(workers,dump,member);
}
} // namespace comparison
