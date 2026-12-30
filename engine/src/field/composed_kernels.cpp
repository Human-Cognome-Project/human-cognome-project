#include "field/composed_kernels.h"
#include "field/numeric_ir.h"
#include <algorithm>
#include <climits>

namespace field::composed {
using namespace taichi::lang;

void Bank::allocate(SNode &root,int columns,int count) {
  width=columns;
  rows=count;
  auto size=std::size_t(columns)*std::max(1,count);
  if (size>=INT_MAX) throw std::length_error("composed SNode storage range");
  auto &cells=root.dense(Axis(0),int(size));
  words=&cells.insert_children(SNodeType::place);
  words->dt=PrimitiveType::i32;
}

namespace {
using V=Stmt *;
using Vec=std::array<V,3>;
using Var=AllocaStmt *;
using Code=engine::CompiledKernel;
struct Builder:IRBuilder {
  engine::Runtime &runtime;
  Banks &a;
  int N;
  Builder(engine::Runtime &r,Banks &tree):runtime(r),a(tree),N(tree.paths.rows-1) {}
  V i(int x) { return get_int32(x); }
  V f(V x) { return create_cast(x,PrimitiveType::f32); }
  V plus(V x,V y) { return create_add(x,y); }
  V minus(V x,V y) { return create_sub(x,y); }
  V mul(V x,V y) { return create_mul(x,y); }
  V at(V n,int stride,int offset=0) { return plus(mul(n,i(stride)),i(offset)); }
  V either(V x,V y) { return create_logical_or(x,y); }
  V both(V x,V y) { return create_logical_and(x,y); }
  GlobalPtrStmt *ptr(Bank b,V j,int k=0) { return create_global_ptr(b.words,{at(j,b.width,k)}); }
  V get(Bank b,V j,int k=0) { return create_global_load(ptr(b,j,k)); }
  void set(Bank b,V j,int k,V x) { create_global_store(ptr(b,j,k),x); }
  V value(Bank b,V j,int k) { return create_bit_cast(get(b,j,k),PrimitiveType::f32); }
  void put(Bank b,V j,int k,V x) { set(b,j,k,create_bit_cast(x,PrimitiveType::i32)); }
  V path(V j,int k) { return get(a.paths,j,k); }
  V xyz(V j,int k) { return value(a.paths,j,k); }
  V flag(V t,int k) { return create_cmp_ne(path(t,k),i(0)); }
  V arg(int j) { return create_arg_load({j},PrimitiveType::i32,false,0); }
  template<class F> void loop(V lo,V hi,F body) {
    auto range=create_range_for(lo,hi,false,runtime.cpu_threads());
    auto scope=get_loop_guard(range);
    body(get_loop_index(range));
  }
  template<class F> void when(V condition,F body) {
    auto scope=get_if_guard(create_if(condition),true);
    body();
  }
  Code build(const std::string &name,std::vector<engine::Param> params={}) {
    return Code(runtime,"composed_"+name,extract_ir(),params,engine::MathMode::Strict);
  }
  engine::Param array() {return engine::Param::array(PrimitiveType::i32);}
  engine::Param integer() {return engine::Param::scalar(PrimitiveType::i32);}
  Code install() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    int offset=0;
    for (auto bank:{a.paths,a.defs,a.edges,a.groups}) {
      int size=bank.width*bank.rows;
      if (size) loop(i(0),i(size),[&](V j){
        create_global_store(create_global_ptr(bank.words,{j}),
            create_global_load(create_external_ptr(data,{plus(i(offset),j)})));
      });
      offset+=size;
    }
    return build("install",{array()});
  }
  V load(Var p) { return create_local_load(p); }
  Var var(V initial,DataType type=PrimitiveType::i32) {
    auto p=create_local_var(type);
    create_local_store(p,initial);
    return p;
  }
  V d64(V x) { return create_cast(x,PrimitiveType::f64); }
  V real(double x) { return get_float64(x); }
  V equal(V x,V y) { return create_cmp_eq(x,y); }
  V different(V x,V y) { return create_cmp_ne(x,y); }
  V less(V x,V y) { return create_cmp_lt(x,y); }
  V dot(Vec x,Vec y) {
    V s=real(0);
    for (int d=0;d<3;++d) s=plus(s,mul(x[d],y[d]));
    return s;
  }

  // Stage disclosed paths only. A failed fit leaves positions, claims,
  // field links and centres at their last completed values.
  Code stage() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    loop(i(0),i(1),[&](V){
      loop(i(0),i(N),[&](V t){
        auto word=[&](int d){return create_global_load(create_external_ptr(data,{at(t,7,d)}));};
        auto mode=word(0);
        set(a.paths,t,Mode,mode);
        auto p=path(t,Parent);
        for (int d=0;d<3;++d) {
          auto start=create_select(either(equal(p,i(N)),arg(1)),word(1+d),path(p,Origin+d));
          set(a.paths,t,Origin+d,create_select(equal(mode,i(1)),path(t,X+d),start));
          set(a.paths,t,Direction+d,word(4+d));
        }
      });
    });
    return build("stage",{array(),integer()});
  }

  // Centred spans, unconfined motion and stationary-claim retry from
  // the retained CPU comparison. Only the ray test uses double.
  // If contact rounds back inside a sphere, move to the next
  // publication cell along the ray. A retained word has an even low bit.
  // Its rounding interval ends 0.5 or 1.5 FP32 steps from the word.
  V next_cell(V x,V q,V v,V current) {
    auto up=less(real(0),v);
    auto bits=create_bit_cast(x,PrimitiveType::i32);
    auto step=create_select(different(less(x,get_float32(0)),up),i(1),i(-1));
    auto adjacent=create_bit_cast(plus(bits,step),PrimitiveType::f32);
    auto spacing=minus(d64(adjacent),d64(x));
    spacing=create_select(equal(x,get_float32(0)),
        create_select(up,real(0x1p-149),real(-0x1p-149)),spacing);
    auto half=create_select(equal(create_and(bits,i(2)),i(0)),real(1.5),real(.5));
    auto edge=plus(d64(x),mul(half,spacing));
    auto nz=different(v,real(0));
    auto b=create_div(minus(edge,q),create_select(nz,v,real(1)));
    auto next=plus(create_max(current,b),mul(create_max(real(1),create_abs(b)),real(0x1p-50)));
    return create_select(nz,next,real(1e100));
  }
  void reserve(V t,Vec q,Var failure) {
    Vec start{},ray{};
    for (int d=0;d<3;++d) {
      start[d]=d64(q[d]);
      ray[d]=d64(xyz(t,Direction+d));
    }
    auto norm=dot(ray,ray);
    auto time=var(real(0),PrimitiveType::f64);
    auto search=get_loop_guard(create_while_true());
    Vec y{},exact{};
    V invalid=i(0);
    for (int d=0;d<3;++d) {
      exact[d]=plus(start[d],mul(load(time),ray[d]));
      auto moved=field::detail::publish_retained_float(*this,f(exact[d]));
      y[d]=create_select(equal(load(time),real(0)),q[d],moved);
      put(a.paths,t,Answer+d,y[d]);
      invalid=either(invalid,create_logical_not(field::detail::supported_real(*this,y[d],false)));
    }
    when(invalid,[&]{
      create_local_store(failure,plus(t,i(1)));
      create_break();
    });
    auto blocked=var(i(0)),exit=var(load(time),PrimitiveType::f64);
    loop(i(0),i(N),[&](V j){
      when(flag(j,Held),[&]{
        Vec delta{},rounded{};
        for (int d=0;d<3;++d) {
          auto c=d64(xyz(j,Answer+d));
          delta[d]=minus(exact[d],c);
          rounded[d]=minus(d64(y[d]),c);
        }
        auto distance=plus(d64(xyz(t,Radius)),d64(xyz(j,Radius)));
        auto distance2=mul(distance,distance);
        auto inside=less(dot(delta,delta),distance2);
        auto overlaps=less(dot(rounded,rounded),distance2);
        when(either(inside,overlaps),[&]{
          create_local_store(blocked,i(1));
          when(inside,[&]{
            auto b=dot(delta,ray),c=minus(dot(delta,delta),distance2);
            auto root=create_sqrt(create_max(real(0),minus(mul(b,b),mul(norm,c))));
            auto dt=create_div(minus(root,b),create_select(equal(norm,real(0)),real(1),norm));
            create_local_store(exit,create_max(load(exit),plus(load(time),dt)));
          });
        });
      });
    });
    when(equal(load(blocked),i(0)),[&]{create_break();});
    when(equal(norm,real(0)),[&]{
      create_local_store(failure,plus(t,i(1)));
      create_break();
    });
    when(create_cmp_le(load(exit),load(time)),[&]{
      V next=real(1e100);
      for (int d=0;d<3;++d) next=create_min(next,next_cell(y[d],start[d],ray[d],load(time)));
      create_local_store(exit,next);
    });
    // The number of distinct rounding cells can exceed the roster
    // size by orders of magnitude. Require progress along the ray.
    when(create_logical_not(less(load(time),load(exit))),[&]{
      create_local_store(failure,plus(t,i(1)));
      create_break();
    });
    create_local_store(time,load(exit));
  }

  Vec request(V t,V edit) {
    auto p=path(t,Parent);
    Vec q{};
    for (int d=0;d<3;++d) {
      auto x=xyz(t,X+d);
      auto carry=minus(xyz(p,Answer+d),xyz(p,X+d));
      auto raw=plus(x,plus(xyz(t,Delta+d),carry));
      auto y=field::detail::publish_retained_float(*this,raw);
      q[d]=create_select(edit,xyz(t,Origin+d),y);
      when(equal(edit,i(0)),[&]{put(a.paths,t,Direction+d,minus(plus(x,carry),y));});
    }
    return q;
  }
  V stationary(V t,V edit,Vec q) {
    V same=i(1);
    for (int d=0;d<3;++d) same=both(same,equal(q[d],xyz(t,X+d)));
    return create_select(edit,create_select(equal(path(t,Mode),i(1)),i(1),i(0)),
                         create_select(same,i(1),i(0)));
  }
  Code fit() {
    auto dst=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto edit=arg(1);
    loop(i(0),i(1),[&](V){
      auto failure=var(i(0)),again=var(i(1)),passes=var(i(0));
      loop(i(0),i(N),[&](V t){
        when(equal(edit,i(0)),[&]{set(a.paths,t,Mode,path(t,Active));});
        when(flag(t,Mode),[&]{
          auto q=request(t,edit);
          for (int d=0;d<3;++d) put(a.paths,t,Answer+d,q[d]);
          set(a.paths,t,Fixed,stationary(t,edit,q));
        });
      });
      {
        auto round=get_loop_guard(create_while_true());
        when(equal(load(again),i(0)),[&]{create_break();});
        when(create_cmp_ge(load(passes),i(N)),[&]{
          create_local_store(failure,i(N+1));
          create_break();
        });
        create_local_store(passes,plus(load(passes),i(1)));
        create_local_store(again,i(0));
        create_local_store(failure,i(0));
        loop(i(0),i(N),[&](V t){
          auto hold=both(flag(t,Mode),flag(t,Fixed));
          set(a.paths,t,Held,create_select(hold,i(1),i(0)));
          when(hold,[&]{
            for (int d=0;d<3;++d) set(a.paths,t,Answer+d,path(t,X+d));
          });
        });
        loop(i(0),i(N),[&](V t){
          when(both(flag(t,Mode),equal(load(again),i(0))),[&]{
            auto q=request(t,edit);
            auto hold=stationary(t,edit,q);
            when(different(hold,path(t,Fixed)),[&]{
              set(a.paths,t,Fixed,hold);
              create_local_store(again,i(1));
            });
            when(both(equal(hold,i(0)),equal(load(again),i(0))),[&]{
              reserve(t,q,failure);
              set(a.paths,t,Held,i(1));
            });
          });
        });
      }
      create_global_store(create_external_ptr(dst,{i(0)}),load(failure));
    });
    return build("fit",{array(),integer()});
  }
  V mass(V t) {return get(a.defs,path(t,Pin),Mass);}
  V local(V t) {return plus(i(a.local),t);}
  template<class F> void groups(V pin,F visit) {
    loop(get(a.defs,pin,Groups),get(a.defs,pin,End),[&](V j){
      visit(at(get(a.groups,j),3,2));
    });
  }
  template<class F> void children(V t,V pin,F visit) {
    loop(i(0),get(a.defs,pin,Width),[&](V ordinal){
      auto edge=plus(get(a.defs,pin,First),ordinal);
      visit(plus(path(t,Children),ordinal),get(a.edges,edge),ordinal);
    });
  }
  template<class F> void each(V t,F visit) {
    auto cursor=var(path(t,Head));
    auto chain=get_loop_guard(create_while_true());
    when(less(load(cursor),i(0)),[&]{create_break();});
    auto j=load(cursor);
    visit(j);
    create_local_store(cursor,get(a.links,j,Next));
  }
  // Coalesce parcels at their finest cover, retaining distinct ordinals.
  // Context is a read only when this occurrence has no ordinary donation.
  void link(V t,V k,V ordinal,V weight,int role) {
    when(different(get(a.fields,k,Open),i(0)),[&]{
      auto found=var(i(0));
      each(t,[&](V j){
        when(both(equal(get(a.links,j,Field),k),equal(get(a.links,j,Ordinal),ordinal)),[&]{
          if (role==ReadRole::Source) set(a.links,j,Weight,plus(get(a.links,j,Weight),weight));
          create_local_store(found,i(1));
        });
      });
      when(equal(load(found),i(0)),[&]{
        auto j=get(a.counters,i(Used));
        set(a.links,j,Body,t);
        set(a.links,j,Field,k);
        set(a.links,j,Ordinal,ordinal);
        set(a.links,j,Weight,weight);
        set(a.links,j,Role,i(role));
        set(a.links,j,Next,path(t,Head));
        set(a.paths,t,Head,j);
        set(a.counters,i(Used),0,plus(j,i(1)));
      });
    });
  }
  // A serial outer task preserves parent order and exact repeated shares.
  // Each publish regenerates the relationship graph from the native tree.
  Code traverse() {
    loop(i(0),i(1),[&](V){
      auto count=get(a.counters,i(Traversals));
      set(a.counters,i(Traversals),0,plus(create_select(equal(count,i(INT_MAX)),i(0),count),i(1)));
      set(a.counters,i(Used),0,i(0));
      set(a.counters,i(Visits),0,i(0));
      loop(i(0),i(a.fields.rows),[&](V k){
        set(a.fields,k,Open,i(0));
        set(a.fields,k,LastLeaf,i(-1));
        set(a.fields,k,Total,i(0));
        for (int d=0;d<3;++d) {
          put(a.fields,k,Centre+d,get_float32(0));
          put(a.fields,k,Change+d,get_float32(0));
        }
      });
      loop(i(0),i(N),[&](V t){
        auto pin=path(t,Pin);
        set(a.paths,t,Head,i(-1));
        set(a.paths,t,Cover,create_select(flag(t,Mode),t,path(path(t,Parent),Cover)));
        when(flag(t,Mode),[&]{
          set(a.fields,at(pin,3),Open,i(1));
          groups(pin,[&](V k){set(a.fields,k,Open,i(1));});
        });
        children(t,pin,[&](V part,V target,V){
          set(a.paths,part,Pin,target);
          set(a.counters,i(Visits),0,plus(get(a.counters,i(Visits)),i(1)));
          when(flag(part,Mode),[&]{
            set(a.fields,at(target,3,1),Open,i(1));
            set(a.fields,local(t),Open,i(1));
          });
        });
      });
      loop(i(0),i(N),[&](V t){
        auto pin=path(t,Pin),owner=path(t,Cover);
        link(owner,at(pin,3),i(0),mass(t),ReadRole::Source);
        children(t,pin,[&](V part,V target,V ordinal){
          auto share=get(a.defs,target,Mass);
          link(owner,at(target,3,1),ordinal,share,ReadRole::Source);
          when(flag(part,Mode),[&]{link(part,local(t),ordinal,share,ReadRole::Source);});
        });
        // Each leaf credits a group once even across multiple ancestry
        // paths. Only an exposed definition can open that group's field.
        when(equal(get(a.defs,pin,Width),i(0)),[&]{
          auto cursor=var(t);
          auto walk=get_loop_guard(create_while_true());
          when(equal(load(cursor),i(N)),[&]{create_break();});
          auto p=load(cursor);
          groups(path(p,Pin),[&](V k){
            when(different(get(a.fields,k,LastLeaf),t),[&]{
              set(a.fields,k,LastLeaf,t);
              link(owner,k,i(0),mass(t),ReadRole::Source);
            });
          });
          create_local_store(cursor,path(p,Parent));
        });
      });
      loop(i(0),i(N),[&](V t){
        when(different(get(a.fields,local(t),Open),i(0)),[&]{
          link(t,local(t),i(0),mass(t),ReadRole::Preferred);
          groups(path(t,Pin),[&](V k){link(t,k,i(0),mass(t),ReadRole::Context);});
        });
      });
    });
    return build("traverse");
  }
  // Accumulate offsets from the first contributor. The preferred response
  // is the change in local centre relative to its moving organizer.
  Code publish() {
    loop(i(0),i(1),[&](V){
      loop(i(0),get(a.counters,i(Used)),[&](V j){
        when(equal(get(a.links,j,Role),i(ReadRole::Source)),[&]{
          auto t=get(a.links,j,Body),k=get(a.links,j,Field),w=get(a.links,j,Weight);
          auto total=get(a.fields,k,Total);
          when(equal(total,i(0)),[&]{set(a.fields,k,Anchor,t);});
          auto anchor=get(a.fields,k,Anchor);
          set(a.fields,k,Total,plus(total,w));
          for (int d=0;d<3;++d) {
            for (int column:{Centre,Change}) {
              auto at=column==Centre?Answer:X;
              auto offset=minus(xyz(t,at+d),xyz(anchor,at+d));
              put(a.fields,k,column+d,plus(value(a.fields,k,column+d),mul(f(w),offset)));
            }
          }
        });
      });
      loop(i(0),i(a.fields.rows),[&](V k){
        when(different(get(a.fields,k,Open),i(0)),[&]{
          auto anchor=get(a.fields,k,Anchor),w=f(get(a.fields,k,Total));
          for (int d=0;d<3;++d) {
            auto y=plus(xyz(anchor,Answer+d),create_div(value(a.fields,k,Centre+d),w));
            auto prior=plus(xyz(anchor,X+d),create_div(value(a.fields,k,Change+d),w));
            put(a.fields,k,Centre+d,y);
            put(a.fields,k,Change+d,get_float32(0));
            when(both(create_cmp_ge(k,i(a.local)),equal(arg(0),i(0))),[&]{
              auto owner=minus(k,i(a.local));
              put(a.fields,k,Change+d,minus(minus(y,xyz(owner,Answer+d)),minus(prior,xyz(owner,X+d))));
            });
          }
        });
      });
      loop(i(0),i(N),[&](V t){
        when(equal(path(t,Mode),i(2)),[&]{set(a.paths,t,Claim,arg(1));});
        set(a.paths,t,Active,create_select(flag(t,Mode),i(1),i(0)));
        when(flag(t,Mode),[&]{
          for (int d=0;d<3;++d) set(a.paths,t,X+d,path(t,Answer+d));
        });
      });
    });
    return build("publish",{integer(),integer()});
  }
  Code motion() {
    loop(i(0),i(N),[&](V t){
      when(flag(t,Active),[&]{
        std::array<Var,3> sum{};
        for (auto &s:sum) s=var(get_float32(0),PrimitiveType::f32);
        auto divisor=var(get_float32(0),PrimitiveType::f32);
        each(t,[&](V j){
          auto w=f(get(a.links,j,Weight)),k=get(a.links,j,Field);
          auto preferred=equal(get(a.links,j,Role),i(ReadRole::Preferred));
          create_local_store(divisor,plus(load(divisor),w));
          for (int d=0;d<3;++d) {
            auto offset=minus(value(a.fields,k,Centre+d),xyz(t,X+d));
            auto delta=create_select(preferred,value(a.fields,k,Change+d),offset);
            create_local_store(sum[d],plus(load(sum[d]),mul(w,delta)));
          }
        });
        for (int d=0;d<3;++d) put(a.paths,t,Delta+d,create_div(load(sum[d]),load(divisor)));
      });
    });
    return build("motion");
  }
  Code observe() {
    auto dst=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    int offset=0;
    for (auto bank:{a.counters,a.paths,a.fields,a.links}) {
      auto size=bank.width*bank.rows;
      auto count=bank.words==a.links.words?mul(i(LinkWords),get(a.counters,i(Used))):i(size);
      loop(i(0),count,[&](V j){
        create_global_store(create_external_ptr(dst,{plus(i(offset),j)}),
                            create_global_load(create_global_ptr(bank.words,{j})));
      });
      offset+=size;
    }
    return build("observe",{array()});
  }
};
} // namespace

void Kernels::compile(engine::Runtime &r,Banks &a) {
  install=Builder(r,a).install();
  stage=Builder(r,a).stage();
  fit=Builder(r,a).fit();
  traverse=Builder(r,a).traverse();
  publish=Builder(r,a).publish();
  motion=Builder(r,a).motion();
  observe=Builder(r,a).observe();
}
} // namespace field::composed
