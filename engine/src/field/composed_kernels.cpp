#include "field/composed_kernels.h"
#include "field/numeric_ir.h"
#include <algorithm>
#include <climits>
#include <cstdlib>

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

void Primary::allocate(SNode &root,int count) {
  index.allocate(root,AddressWords,count);
  // One group bit covers 32 branches, each with 32 adjacent cells.
  branch=&root.bitmasked(Axis(0),groups).bitmasked(Axis(0),32);
  mask=&branch->bitmasked(Axis(0),32);
  auto place=[&](DataType type) {
    auto &leaf=mask->insert_children(SNodeType::place);
    leaf.dt=type;
    return &leaf;
  };
  pending_branch=&root.bitmasked(Axis(0),groups).bitmasked(Axis(0),32);
  pending=&pending_branch->bitmasked(Axis(0),32);
  candidate=&pending->insert_children(SNodeType::place);
  candidate->dt=PrimitiveType::i32;
  slot=place(PrimitiveType::i32);
  claim=place(PrimitiveType::i32);
  for (int d=0;d<3;++d) {
    x[d]=place(PrimitiveType::f32);
    delta[d]=place(PrimitiveType::f32);
  }
}

namespace {
using V=Stmt *;
using Vec=std::array<V,3>;
using Var=AllocaStmt *;
using Code=engine::CompiledKernel;
struct Builder:IRBuilder {
  engine::Runtime &runtime;
  Banks &a;
  Primary &space;
  int N;
  bool tracing;
  Builder(engine::Runtime &r,Banks &tree):runtime(r),a(tree),space(tree.primary),N(tree.paths.rows-1) {
    const auto *audit=std::getenv("HCP_COMPOSED_TRACE_MASK");
    tracing=space.mask && !runtime.on_cuda() && audit && std::string(audit)=="1";
  }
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
  V read(SNode *leaf,V cell) { return create_global_load(create_global_ptr(leaf,{cell})); }
  void write(SNode *leaf,V cell,V x) { create_global_store(create_global_ptr(leaf,{cell}),x); }
  V mask_op(V cell,SNodeOpType op,SNode *mask=nullptr) {
    if (!mask) mask=space.mask;
    auto p=create_global_ptr(mask,{cell});
    p->is_cell_access=true;
    return insert(Stmt::make_typed<SNodeOpStmt>(op,mask,p));
  }
  // Zero in the path index means no address, including the root carry
  // sentinel. Cell zero itself is a valid primary address.
  V address(V encoded) { return create_max(i(0),minus(encoded,i(1))); }
  V active(V t) {
    if (!space.mask) return flag(t,Active);
    auto code=get(space.index,t,Cell);
    return both(different(code,i(0)),mask_op(address(code),SNodeOpType::is_active));
  }
  V xyz(V j,int k) {
    if (!space.mask || k<X) return value(a.paths,j,k);
    auto code=get(space.index,j,Cell);
    auto leaf=k<Delta?space.x[k-X]:space.delta[k-Delta];
    return create_select(equal(code,i(0)),get_float32(0),read(leaf,address(code)));
  }
  template<class F> void particles(const char *pass,F body) {
    if (tracing) trace({"walk begin ",std::string(pass)});
    // Only the published hierarchy participates in either walk.
    static_assert(Primary::groups%32==0);
    loop(i(0),i(Primary::groups/32),[&](V w){
      auto upper=mul(w,i(32));
      set_bits(upper,active_word(space.branch->parent,upper),[&](V group,V){
        auto base=mul(group,i(32));
        set_bits(base,active_word(space.branch,base),[&](V branch,V){
          auto first=mul(branch,i(32));
          set_bits(first,active_word(space.mask,first),[&](V cell,V){
            auto slot=read(space.slot,cell);
            if (tracing) trace({"walk visit ",cell," ",slot});
            body(cell,slot);
          });
        });
      });
    });
    if (tracing) trace({"walk end ",std::string(pass)});
  }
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
    std::vector<SNode *> explicit_masks;
    if (space.mask) explicit_masks={space.branch->parent,space.branch,space.mask,
                                    space.pending_branch->parent,space.pending_branch,space.pending};
    return Code(runtime,"composed_"+name,extract_ir(),params,engine::MathMode::Strict,
                engine::Optimization::Program,std::move(explicit_masks));
  }
  engine::Param array() {return engine::Param::array(PrimitiveType::i32);}
  engine::Param integer() {return engine::Param::scalar(PrimitiveType::i32);}
  Code install() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    int offset=0;
    for (auto bank:{a.paths,a.defs,a.edges,a.groups,a.addresses}) {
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
      // Recover the outgoing cover bottom up before replacing any claim.
      // An active ancestor already owns its pose. Otherwise its same-level
      // parts propose the incoming centre, subject to the usual span fit.
      loop(i(0),i(N),[&](V t){
        set(a.paths,t,CoverMass,i(0));
        for (int d=0;d<3;++d) put(a.paths,t,Origin+d,get_float32(0));
      });
      loop(i(0),i(N),[&](V j){
        auto t=minus(i(N-1),j),p=path(t,Parent);
        auto total=path(t,CoverMass);
        auto weight=create_select(active(t),mass(t),total);
        set(a.paths,t,CoverMass,weight);
        when(different(weight,i(0)),[&]{
          for (int d=0;d<3;++d) {
            auto mean=create_div(xyz(t,Origin+d),f(weight));
            put(a.paths,t,Origin+d,create_select(active(t),xyz(t,X+d),mean));
          }
          when(both(different(p,i(N)),equal(path(t,Level),path(p,Level))),[&]{
            set(a.paths,p,CoverMass,plus(path(p,CoverMass),weight));
            for (int d=0;d<3;++d)
              put(a.paths,p,Origin+d,plus(xyz(p,Origin+d),mul(f(weight),xyz(t,Origin+d))));
          });
        });
      });
      loop(i(0),i(N),[&](V t){
        auto word=[&](int d){return create_global_load(create_external_ptr(data,{at(t,7,d)}));};
        auto mode=word(0);
        set(a.paths,t,Mode,mode);
        auto p=path(t,Parent);
        for (int d=0;d<3;++d) {
          auto start=create_select(equal(p,i(N)),word(1+d),path(p,Origin+d));
          auto proposal=create_select(flag(t,CoverMass),path(t,Origin+d),start);
          set(a.paths,t,Origin+d,create_select(arg(1),word(1+d),proposal));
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
  // A pass uses one immutable frame even if the focus is itself blocked.
  // Temporary points beyond a face share its edge bucket. Keep all their
  // slots until the final focus and hence the actual window are known.
  Vec focus_position() {
    Vec origin{};
    if (space.mask) for (int d=0;d<3;++d) origin[d]=d64(xyz(i(space.focus),Answer+d));
    return origin;
  }
  V axis(V x,V origin) {
    auto local=create_div(minus(x,origin),real(space.units));
    return plus(create_floor(create_div(local,real(space.pitch))),real(Primary::side/2));
  }
  V clamp_axis(V x) {
    return create_cast(create_min(real(Primary::side-1),create_max(real(0),x)),PrimitiveType::i32);
  }
  V linear(Vec p) {
    return plus(at(plus(at(p[0],Primary::side),p[1]),Primary::side),p[2]);
  }
  V occupied(V cell) {return mask_op(cell,SNodeOpType::is_active);}
  V pending(V cell) {return mask_op(cell,SNodeOpType::is_active,space.pending);}

  // Unroll the hierarchy while building the IR. Propagate only a first
  // arrival or last departure, stopping at the top bitmasked node.
  void arrive(SNode *mask,V cell) {
    if (mask->parent->type==SNodeType::bitmasked)
      when(equal(active_word(mask,cell),get_uint32(0)),[&]{
        arrive(mask->parent,create_div(cell,i(32)));
      });
    mask_op(cell,SNodeOpType::activate,mask);
  }
  void depart(SNode *mask,V cell) {
    mask_op(cell,SNodeOpType::deactivate,mask);
    if (mask->parent->type==SNodeType::bitmasked)
      when(equal(active_word(mask,cell),get_uint32(0)),[&]{
        depart(mask->parent,create_div(cell,i(32)));
      });
  }

  // Slot + 1 or zero. A published particle that intends to move does
  // not block its old cell. Only stationary and already accepted claims
  // have a replacement here. Never modify a published value during fit.
  V head(V cell) {
    auto first=var(i(0));
    auto live=occupied(cell);
    when(live,[&]{create_local_store(first,get(space.index,read(space.slot,cell),Replacement));});
    when(create_logical_not(live),[&]{
      when(pending(cell),[&]{create_local_store(first,read(space.candidate,cell));});
    });
    return load(first);
  }
  void claim(V t,Vec origin) {
    Vec pos{};
    V outside=i(0);
    for (int d=0;d<3;++d) {
      auto x=axis(d64(xyz(t,Answer+d)),origin[d]);
      pos[d]=clamp_axis(x);
      outside=either(outside,different(x,d64(pos[d])));
    }
    auto cell=linear(pos),code=plus(t,i(1)),prior=head(cell);
    set(space.index,t,Destination,plus(cell,i(1)));
    set(space.index,t,Previous,prior);
    set(space.index,t,Outside,create_select(outside,i(1),i(0)));
    auto live=occupied(cell);
    when(live,[&]{set(space.index,read(space.slot,cell),Replacement,code);});
    when(create_logical_not(live),[&]{
      when(equal(prior,i(0)),[&]{arrive(space.pending,cell);});
      write(space.candidate,cell,code);
    });
  }
  void discard() {
    loop(i(0),i(N),[&](V t){
      auto code=get(space.index,t,Destination);
      when(different(code,i(0)),[&]{
        auto cell=address(code);
        when(pending(cell),[&]{depart(space.pending,cell);});
        set(space.index,t,Destination,i(0));
      });
      set(space.index,t,Replacement,i(0));
    });
  }
  void destinations(Vec origin,Var failure) {
    auto final=focus_position();
    V shifted=i(0);
    for (int d=0;d<3;++d) shifted=either(shifted,different(final[d],origin[d]));
    when(shifted,[&]{
      discard();
      loop(i(0),i(N),[&](V t){when(flag(t,Mode),[&]{claim(t,final);});});
    });
    when(equal(path(i(space.focus),Mode),i(0)),[&]{create_local_store(failure,i(-1));});
    loop(i(0),i(N),[&](V t){
      when(both(flag(t,Mode),equal(load(failure),i(0))),[&]{
        when(different(get(space.index,t,Previous),i(0)),[&]{create_local_store(failure,i(-3));});
        when(different(get(space.index,t,Outside),i(0)),[&]{create_local_store(failure,i(-2));});
      });
    });
  }

  V active_word(SNode *mask,V base) {
    return create_bit_cast(mask_op(base,SNodeOpType::active_word,mask),PrimitiveType::u32);
  }
  template<class F> void set_bits(V base,V word,F visit) {
    auto bits=var(word,PrimitiveType::u32);
    auto scan=get_loop_guard(create_while_true());
    auto value=load(bits);
    when(equal(value,get_uint32(0)),[&]{create_break();});

    // Clear the lowest set bit. The bits below it give its offset, even
    // for bit 31. All word arithmetic is unsigned.
    auto below=minus(value,get_uint32(1));
    auto rest=create_and(value,below);
    auto bit=create_xor(value,rest);
    auto index=create_cast(create_popcnt(create_and(create_not(value),below)),PrimitiveType::i32);
    auto cell=plus(base,index);
    visit(cell,bit);
    create_local_store(bits,rest);
  }
  // The caller selects intersecting words, so both shifts are in [0,31].
  V clip(V base,V lo,V hi) {
    auto low=create_max(i(0),minus(lo,base));
    auto high=create_max(i(0),minus(plus(base,i(32)),hi));
    return create_and(create_shl(get_uint32(UINT32_MAX),low),
                      create_shr(get_uint32(UINT32_MAX),high));
  }
  V child_word(SNode *mask,V base,V parents,V bit) {
    auto bits=var(get_uint32(0),PrimitiveType::u32);
    when(different(create_and(parents,bit),get_uint32(0)),[&]{
      create_local_store(bits,active_word(mask,base));
    });
    return load(bits);
  }
  // The published and provisional bits are disjoint. A published bit can
  // still be awaiting its replacement, in which case it holds no span.
  template<class F> void visit_word(V base,V bounds,V live,V proposed,F visit) {
    set_bits(base,create_and(create_or(live,proposed),bounds),[&](V cell,V bit){
      if (tracing) trace({"fit cell ",cell});
      auto published=different(create_and(live,bit),get_uint32(0));
      auto cursor=var(i(0));
      when(published,[&]{
        create_local_store(cursor,get(space.index,read(space.slot,cell),Replacement));
      });
      when(create_logical_not(published),[&]{
        create_local_store(cursor,read(space.candidate,cell));
      });
      {
        auto chain=get_loop_guard(create_while_true());
        when(equal(load(cursor),i(0)),[&]{create_break();});
        auto j=minus(load(cursor),i(1));
        visit(j);
        create_local_store(cursor,get(space.index,j,Previous));
      }
    });
  }
  template<class F> void neighbours(V t,Vec origin,Vec exact,Vec rounded,F visit) {
    if (!space.mask) {
      loop(i(0),i(N),[&](V j){when(flag(j,Held),[&]{visit(j);});});
      return;
    }
    // Conservative union of both ray and rounded clearance boxes. The
    // exact sphere tests below still decide contact and the furthest exit.
    auto reach=plus(d64(xyz(t,Radius)),real(space.max_radius));
    Vec lo{},hi{};
    for (int d=0;d<3;++d) {
      auto x=exact[d],y=d64(rounded[d]);
      lo[d]=clamp_axis(axis(minus(create_min(x,y),reach),origin[d]));
      hi[d]=plus(clamp_axis(axis(plus(create_max(x,y),reach),origin[d])),i(1));
    }
    if (tracing) trace({"fit begin ",t," ",lo[0]," ",lo[1]," ",lo[2],
                        " ",hi[0]," ",hi[1]," ",hi[2]});
    // Four groups per x, each covering 16 y rows. Repeat the selected
    // four-bit y range across the eight x slices of an upper word.
    static_assert(Primary::side==64);
    auto begin=mul(lo[1],i(2)),end=mul(hi[1],i(2));
    auto first=create_div(begin,i(32)),last=create_div(minus(end,i(1)),i(32));
    auto stripes=mul(clip(i(0),first,plus(last,i(1))),get_uint32(0x11111111u));
    auto start=mul(lo[0],i(4)),stop=mul(hi[0],i(4));
    // Each row has a low and high half of z. Clip the union at every
    // level and read only children selected by their own source.
    auto halves=create_or(
        create_select(less(lo[2],i(32)),get_uint32(0x55555555u),get_uint32(0)),
        create_select(less(i(32),hi[2]),get_uint32(0xaaaaaaaau),get_uint32(0)));
    loop(create_div(start,i(32)),plus(create_div(minus(stop,i(1)),i(32)),i(1)),[&](V w){
      auto upper=mul(w,i(32));
      auto live=active_word(space.branch->parent,upper);
      auto pending_groups=active_word(space.pending_branch->parent,upper);
      auto groups=create_and(stripes,clip(upper,start,stop));
      set_bits(upper,create_and(create_or(live,pending_groups),groups),[&](V group,V selected){
        auto base=mul(group,i(32)),row=mul(create_and(group,i(3)),i(32));
        auto current=child_word(space.branch,base,live,selected);
        auto proposed=child_word(space.pending_branch,base,pending_groups,selected);
        auto bounds=create_and(clip(row,begin,end),halves);
        set_bits(base,create_and(create_or(current,proposed),bounds),[&](V branch,V bit){
          auto cell=mul(branch,i(32)),z=mul(create_and(branch,i(1)),i(32));
          auto published=child_word(space.mask,cell,current,bit);
          auto staged=child_word(space.pending,cell,proposed,bit);
          visit_word(cell,clip(z,lo[2],hi[2]),published,staged,visit);
        });
      });
    });
  }
  // Private CPU audit stream, captured alongside the instrumented fork.
  // Ordinary builds of the kernel contain no print statements.
  void trace(std::vector<PrintStmt::EntryType> row) {
    row.emplace_back("\n");
    create_print(row,std::vector<PrintStmt::FormatType>(row.size()));
  }
  void reserve(V t,Vec q,Vec origin,Var failure) {
    Vec start{},ray{};
    for (int d=0;d<3;++d) {
      start[d]=d64(q[d]);
      ray[d]=d64(xyz(t,Direction+d));
    }
    // Preserve the random edit inputs losslessly for independent replay.
    if (tracing) {
      auto bits=[&](V x){return create_bit_cast(x,PrimitiveType::i32);};
      trace({"fit input ",t," ",bits(q[0])," ",bits(q[1])," ",bits(q[2]),
             " ",path(t,Direction)," ",path(t,Direction+1)," ",path(t,Direction+2)});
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
    neighbours(t,origin,exact,y,[&](V j){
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
      if (tracing) trace({"fit span ",j," ",create_select(inside,i(1),i(0)),
                          " ",create_select(overlaps,i(1),i(0))});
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
    if (tracing) trace({"fit end ",t});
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
    auto p=path(t,Up);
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
        when(equal(edit,i(0)),[&]{set(a.paths,t,Mode,create_select(active(t),i(1),i(0)));});
        auto p=path(t,Parent);
        set(a.paths,t,Up,create_select(equal(p,i(N)),i(N),
            create_select(flag(p,Mode),p,path(p,Up))));
        when(flag(t,Mode),[&]{
          auto q=request(t,edit);
          for (int d=0;d<3;++d) put(a.paths,t,Answer+d,q[d]);
          set(a.paths,t,Fixed,stationary(t,edit,q));
        });
      });
      auto origin=focus_position();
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
          if (!space.mask) set(a.paths,t,Held,create_select(hold,i(1),i(0)));
          when(hold,[&]{
            for (int d=0;d<3;++d) put(a.paths,t,Answer+d,xyz(t,X+d));
            if (space.mask) claim(t,origin);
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
              reserve(t,q,origin,failure);
              if (space.mask) when(equal(load(failure),i(0)),[&]{claim(t,origin);});
              else set(a.paths,t,Held,i(1));
            });
          });
        });
        if (space.mask) when(different(load(again),i(0)),[&]{discard();});
      }
      if (space.mask) {
        when(equal(load(failure),i(0)),[&]{destinations(origin,failure);});
        when(different(load(failure),i(0)),[&]{discard();});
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
  // Walk a terminal share outwards. Each exposed level owns its
  // deepest representative on this branch. Hidden detail and groups
  // follow the finest disclosed occurrence across levels.
  void parcel(V depth,V leaf,V pass,V serial) {
    auto finest=var(i(N));
    loop(i(0),plus(depth,i(1)),[&](V d){
      auto slot=get(a.stack,d,Slot);
      when(flag(slot,Mode),[&]{create_local_store(finest,slot);});
    });
    auto weight=get(a.defs,leaf,Mass);
    loop(i(0),plus(depth,i(1)),[&](V step){
      auto d=minus(depth,step);
      auto pin=get(a.stack,d,DefinitionPin),slot=get(a.stack,d,Slot);
      auto representative=var(load(finest));
      when(flag(slot,Mode),[&]{
        loop(d,plus(depth,i(1)),[&](V j){
          auto other=get(a.stack,j,Slot);
          when(both(flag(other,Mode),equal(path(slot,Level),path(other,Level))),[&]{
            create_local_store(representative,other);
          });
        });
      });
      auto primary=both(flag(slot,Mode),equal(slot,load(representative)));
      auto credit=[&](V field,V open,V body,V ordinal) {
        when(both(equal(pass,i(0)),open),[&]{set(a.fields,field,Open,i(1));});
        when(both(equal(pass,i(1)),different(get(a.fields,field,LastLeaf),serial)),[&]{
          set(a.fields,field,LastLeaf,serial);
          link(body,field,ordinal,weight,ReadRole::Source);
        });
      };
      credit(at(pin,3),primary,load(representative),i(0));
      when(different(d,depth),[&]{
        auto child=plus(d,i(1));
        auto target=get(a.stack,child,DefinitionPin);
        credit(at(target,3,1),both(primary,flag(get(a.stack,child,Slot),Mode)),
               load(representative),minus(get(a.stack,d,Cursor),i(1)));
      });
      groups(pin,[&](V k){credit(k,primary,load(finest),i(0));});
    });
  }

  // Pass zero discovers every open field before pass one binds shares,
  // including earlier folded occurrences. Cursor is one past the ordinal
  // on the stack. Missing slots keep traversing the same definition DAG.
  void walk(V pass) {
    auto serial=var(i(0));
    loop(i(0),i(a.roots),[&](V root){
      auto depth=var(i(0));
      set(a.stack,i(0),Slot,root);
      set(a.stack,i(0),DefinitionPin,path(root,Pin));
      set(a.stack,i(0),Cursor,i(0));
      auto scope=get_loop_guard(create_while_true());
      auto d=load(depth);
      when(less(d,i(0)),[&]{create_break();});
      auto pin=get(a.stack,d,DefinitionPin),ordinal=get(a.stack,d,Cursor);
      auto width=get(a.defs,pin,Width);
      auto descend=less(ordinal,width);
      when(descend,[&]{
        auto edge=plus(get(a.defs,pin,First),ordinal);
        auto next=plus(d,i(1)),slot=get(a.stack,d,Slot);
        set(a.stack,d,Cursor,plus(ordinal,i(1)));
        set(a.stack,next,DefinitionPin,get(a.edges,edge));
        set(a.stack,next,Cursor,i(0));
        set(a.stack,next,Slot,i(N));
        when(different(slot,i(N)),[&]{
          set(a.stack,next,Slot,get(a.addresses,plus(path(slot,Children),ordinal)));
        });
        create_local_store(depth,next);
        when(equal(pass,i(1)),[&]{
          set(a.counters,i(Visits),0,plus(get(a.counters,i(Visits)),i(1)));
        });
      });
      when(equal(ordinal,width),[&]{
        when(equal(width,i(0)),[&]{
          parcel(d,pin,pass,load(serial));
          create_local_store(serial,plus(load(serial),i(1)));
        });
        create_local_store(depth,minus(d,i(1)));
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
        set(a.paths,t,Head,i(-1));
      });
      loop(i(0),i(2),[&](V pass){walk(pass);});
      loop(i(0),i(N),[&](V t){
        auto parent=path(t,Up);
        when(both(flag(t,Mode),different(parent,i(N))),[&]{
          set(a.fields,local(parent),Open,i(1));
          link(t,local(parent),path(t,Incoming),mass(t),ReadRole::Source);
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
  void relocate() {
    // Add new bits before clearing old ones. A branch that trades its
    // last occupant for another stays active throughout. The serial
    // publisher finishes all prior claim reads before writing any slots.
    loop(i(0),i(N),[&](V t){
      auto code=get(space.index,t,Cell);
      when(different(code,i(0)),[&]{
        set(space.index,t,NextClaim,read(space.claim,address(code)));
      });
      when(flag(t,Mode),[&]{
        auto cell=address(get(space.index,t,Destination));
        when(pending(cell),[&]{
          depart(space.pending,cell);
          arrive(space.mask,cell);
        });
      });
      set(space.index,t,Visited,create_select(arg(0),i(0),get(space.index,t,Attempt)));
      set(space.index,t,Attempt,i(0));
    });
    loop(i(0),i(N),[&](V t){
      auto code=get(space.index,t,Cell);
      when(different(code,i(0)),[&]{
        auto cell=address(code);
        when(equal(get(space.index,t,Replacement),i(0)),[&]{
          depart(space.mask,cell);
        });
        set(space.index,t,Replacement,i(0));
        set(space.index,t,Cell,i(0));
      });
      when(flag(t,Mode),[&]{
        auto cell=address(get(space.index,t,Destination));
        set(space.index,t,Destination,i(0));
        write(space.slot,cell,t);
        write(space.claim,cell,create_select(equal(path(t,Mode),i(2)),arg(1),get(space.index,t,NextClaim)));
        for (int d=0;d<3;++d) {
          write(space.x[d],cell,xyz(t,Answer+d));
          write(space.delta[d],cell,get_float32(0));
        }
        set(space.index,t,Cell,plus(cell,i(1)));
      });
    });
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
      if (space.mask) relocate();
      else loop(i(0),i(N),[&](V t){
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
    auto move=[&](V cell,V t){
      std::array<Var,3> sum{};
      for (auto &s:sum) s=var(get_float32(0),PrimitiveType::f32);
      auto divisor=var(get_float32(0),PrimitiveType::f32);
      each(t,[&](V j){
        auto w=f(get(a.links,j,Weight)),k=get(a.links,j,Field);
        auto preferred=equal(get(a.links,j,Role),i(ReadRole::Preferred));
        create_local_store(divisor,plus(load(divisor),w));
        for (int d=0;d<3;++d) {
          auto x=space.mask?read(space.x[d],cell):xyz(t,X+d);
          auto offset=minus(value(a.fields,k,Centre+d),x);
          auto delta=create_select(preferred,value(a.fields,k,Change+d),offset);
          create_local_store(sum[d],plus(load(sum[d]),mul(w,delta)));
        }
      });
      for (int d=0;d<3;++d) {
        auto delta=create_div(load(sum[d]),load(divisor));
        if (space.mask) write(space.delta[d],cell,delta);
        else put(a.paths,t,Delta+d,delta);
      }
      if (space.mask) set(space.index,t,Attempt,plus(cell,i(1)));
    };
    if (space.mask) particles("motion",move);
    else loop(i(0),i(N),[&](V t){when(active(t),[&]{move(nullptr,t);});});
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
    // The zeroed host buffer receives one row per active cell, in
    // stable path order regardless of the backend's traversal order.
    if (space.mask) particles("observation",[&](V cell,V t){
      auto sample=[&](int column,V value){
        create_global_store(create_external_ptr(dst,{at(t,SampleWords,offset+column)}),value);
      };
      sample(AddressSeen,plus(cell,i(1)));
      auto visited=get(space.index,t,Visited);
      sample(MotionSeen,visited);
      when(different(visited,i(0)),[&]{
        if (tracing) trace({"walk prior ",address(visited)});
        auto occupied=mask_op(address(visited),SNodeOpType::is_active);
        sample(StillOccupied,create_select(occupied,i(1),i(0)));
      });
      sample(Incarnation,read(space.claim,cell));
      for (int d=0;d<3;++d)
        sample(Position+d,create_bit_cast(read(space.x[d],cell),PrimitiveType::i32));
    });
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
