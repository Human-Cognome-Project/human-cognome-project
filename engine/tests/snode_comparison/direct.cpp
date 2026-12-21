// Test-only lowering from Warm pins and exposure, before assembly.
#include "bindings.h"
#include "engine/snode_tree_owner.h"
#include "engine/transfer.h"
#include "field/physical_pair_target.h"
#include <iostream>

namespace comparison {
namespace {
using namespace taichi::lang;
using Vec = std::array<Stmt *,3>;
using Index = std::vector<Stmt *>;
using Leaves = std::array<SNode *,3>;
SNode *leaf(SNode &node, DataType type=PrimitiveType::f32) {
  auto &v=node.insert_children(SNodeType::place);
  v.dt=type;
  return &v;
}
Leaves triple(SNode &node) { return {leaf(node),leaf(node),leaf(node)}; }

struct Cell {
  Leaves x, trial, carry, target;
  SNode *pending, *evaluated;
  explicit Cell(SNode &n) : x(triple(n)),trial(triple(n)),carry(triple(n)),target(triple(n)),
      pending(leaf(n,PrimitiveType::i32)),evaluated(leaf(n,PrimitiveType::i32)) {}
};
struct Packet {
  Leaves centre,next,change,delta;
  SNode *mass,*next_mass,*dirty,*scattered;
  explicit Packet(SNode &node) : centre(triple(node)),next(triple(node)),
      change(triple(node)),delta(triple(node)),mass(leaf(node)),next_mass(leaf(node)),
      dirty(leaf(node,PrimitiveType::i32)),scattered(leaf(node,PrimitiveType::i32)) {}
};
struct Saved {
  Leaves offset;
  SNode *valid;
  explicit Saved(SNode &n):offset(triple(n)),valid(leaf(n,PrimitiveType::i32)) {}
};
struct Layout {
  SNode &uses, &work;
  SNode *entry,*visited;
  std::vector<Cell> cells;
  std::map<std::size_t,Packet> local;
  Packet shared;
  std::vector<Saved> saved;
  std::vector<bool> indexed;
  std::map<std::string,int> slots;
  Layout(SNode &r,const Shape &s,int capacity=0,std::set<std::size_t> local_depths={}) :
      uses(r.pointer(Axis(0),s.entries.size())),work(uses.bitmasked(Axis(1),1)),
      entry(leaf(uses,PrimitiveType::u64)),visited(leaf(uses,PrimitiveType::i32)),
      shared(r.dense(Axis(0),capacity ? capacity : s.fields.size())) {
    leaf(work,PrimitiveType::i32);
    auto widths=s.widths;
    if (capacity) for (auto &row:s.input.bundle.structural_occurrences) {
      const auto &path=row.id.path;
      if (widths.size()<path.size()) widths.resize(path.size());
      for (std::size_t i=0;i<path.size();++i) {
        require(path[i]<INT_MAX,"ordinal exceeds native width");
        widths[i]=std::max(widths[i],int(path[i])+1);
      }
    }
    for (auto &f:s.fields) if (f.organizer) local_depths.insert(f.organizer->path.size());
    // A unary edge has ordinal zero. Keep its own leaves, packet and
    // declared depth, but it needs no additional physical coordinate.
    int axis=0;
    SNode *node=&uses;
    for (std::size_t depth=0;depth<=widths.size();++depth) {
      if (depth) {
        indexed.push_back(!cost::packed || widths[depth-1]!=1);
        if (indexed.back()) {
          require(++axis<taichi_max_num_indices,"path exceeds native axes");
          node=&node->dense(Axis(axis),widths[depth-1]);
        }
      }
      cells.emplace_back(*node);
      if (capacity) saved.emplace_back(*node);
      if (local_depths.count(depth)) local.try_emplace(depth,*node);
    }
    if (capacity) {
      std::cout<<"layout initial=";
      for (int w:s.widths) std::cout<<w<<",";
      std::cout<<" reserved=";
      for (int w:widths) std::cout<<w<<",";
      std::cout<<" child_axes="<<axis<<" local_depths="<<local.size()<<" shared_slots="<<capacity<<'\n';
    }
  }
  Cell &cell(const Id &id) { return cells.at(id.path.size()); }
  Packet &packet(const Field &f) { return f.organizer ? local.at(f.organizer->path.size()) : shared; }
};

struct Emit : IRBuilder {
  const Shape &s;
  Layout &l;
  Emit(const Shape &s,Layout &l) : s(s),l(l) {}
  Index path(const Id &id) {
    Index ix{get_int32(s.lane(id))};
    for (std::size_t j=0;j<id.path.size();++j)
      if (l.indexed.at(j)) ix.push_back(get_int32(id.path[j]));
    return ix;
  }
  Stmt *read(SNode *v,const Index &ix) { return create_global_load(create_global_ptr(v,ix)); }
  void write(SNode *v,const Index &ix,Stmt *x) { create_global_store(create_global_ptr(v,ix),x); }
  Stmt *weight(Count n) { return create_cast(get_uint64(n),PrimitiveType::f32); }
  Stmt *nonzero(Stmt *x) { return create_cmp_ne(x,get_float32(0)); }
  Stmt *any(const Vec &v) {
    return create_logical_or(nonzero(v[0]),create_logical_or(nonzero(v[1]),nonzero(v[2])));
  }
  Stmt *flag(SNode *v,const Index &ix) { return create_cmp_ne(read(v,ix),get_int32(0)); }
  void bit(SNode *v,const Index &ix,Stmt *value) {
    write(v,ix,create_select(value,get_int32(1),get_int32(0)));
  }
  Vec zero() { return {get_float32(0),get_float32(0),get_float32(0)}; }
  void select_entry(int lane,Stmt *on) {
    auto *branch = create_if(on);
    for (bool enabled : {true,false}) {
      auto scope = get_if_guard(branch,enabled);
      auto *ptr = create_global_ptr(&l.work,{get_int32(lane),get_int32(0)});
      ptr->is_cell_access = true;
      insert(Stmt::make_typed<SNodeOpStmt>(enabled ? SNodeOpType::activate :
          SNodeOpType::deactivate,&l.work,ptr));
    }
  }
  void seed(bool supplied) {
    for (auto &[id,mass] : s.masses) {
      auto &cell = l.cell(id);
      auto ix = path(id);
      for (int a=0;a<3;++a) write(cell.x[a],ix,get_float32(s.input.pose.at(id)[a]));
      write(cell.pending,ix,get_int32(!supplied || (s.lane(id)==0 && id.path.size()<2)));
      write(cell.evaluated,ix,get_int32(0));
    }
    for (auto entry:s.entries) {
      Id p{entry,{}};
      write(l.entry,path(p),get_uint64(entry));
    }
    offsets([&](SNode *v,Index ix,Stmt *value){ write(v,ix,value); });
  }
  template<class F> void offsets(F emit) {
    if (!l.saved.empty()) return;
    for (const auto &[id,x]:s.input.pose) {
      if (s.masses.count(id) || !s.branches.count(id)) continue;
      Id parent=id;
      do { parent.path.pop_back(); } while (!s.masses.count(parent));
      for (int a=0;a<3;++a)
        emit(l.cell(id).x[a],path(id),get_float32(x[a]-s.input.pose.at(parent)[a]));
    }
  }

  void prepare(Stmt *refresh) {
    for (std::size_t j=0;j<s.fields.size();++j)
      write(l.packet(s.fields[j]).dirty,coordinate(j),get_int32(0));
    for (auto entry : s.entries) {
      Stmt *selected = refresh;
      write(l.visited,{get_int32(s.lane({entry,{}}))},get_int32(0));
      for (auto &[id,mass] : s.masses) if (id.entry==entry) {
        auto &cell = l.cell(id);
        write(cell.evaluated,path(id),get_int32(0));
        selected = create_logical_or(selected,flag(cell.pending,path(id)));
      }
      select_entry(s.lane({entry,{}}),selected);
    }
  }

  Index coordinate(std::size_t j) {
    const auto &f=s.fields[j];
    return f.organizer ? path(*f.organizer) : Index{get_int32(l.slots.empty() ? int(j) : l.slots.at(f.key))};
  }
  field::detail::PhysicalPairTarget pair_values(const Field &f,bool trial) {
    const auto &[left,i,m]=f.sources.at(0);
    const auto &[right,k,n]=f.sources.at(1);
    Vec a{},b{};
    for (int axis=0;axis<3;++axis) {
      a[axis]=position(left,axis,trial);
      b[axis]=position(right,axis,trial);
    }
    return field::detail::physical_pair_target(*this,a,b,get_uint64(m),get_uint64(n),get_float32(f.span));
  }
  Vec pair_target(const Field &f,const Id &id) {
    const auto pair=pair_values(f,false);
    return std::get<0>(f.sources.front())==id ? pair.first : pair.second;
  }
  Vec operand(std::size_t j,const Id &id,const Index &ix) {
    const auto &f=s.fields[j];
    auto &p=l.packet(f);
    auto at=coordinate(j);
    Vec result{};
    if (f.span) result=pair_target(f,id);
    for (int a=0;a<3;++a) {
      if (f.organizer==id) result[a]=read(p.change[a],at);
      else result[a]=create_sub(f.span ? result[a] : read(p.centre[a],at),read(l.cell(id).x[a],ix));
    }
    return result;
  }

  // Only the enclosing invocation can write these values. Hidden connectors
  // forward the incoming shift. An exposed cell returns its own completed shift.
  Vec move(const Id &id,Index ix,Vec carry,Stmt *all,Stmt *advance,std::optional<float> supplied) {
    auto &cell = l.cell(id);
    std::array<AllocaStmt *,3> result{};
    for (auto &v : result) {
      v = create_local_var(PrimitiveType::f32);
      create_local_store(v,get_float32(0));
    }
    {
      auto awake = create_logical_or(all,create_logical_or(flag(cell.pending,ix),any(carry)));
      auto scope = get_if_guard(create_if(awake),true);
      write(cell.evaluated,ix,get_int32(1));
      auto sum = zero();
      Stmt *divisor = get_float32(0);
      for (const auto &row:s.reads.at(id)) {
        auto w=weight(row.weight);
        divisor=create_add(divisor,w);
        const auto offsets=operand(row.field,id,ix);
        for (int a=0;a<3;++a) sum[a]=create_add(sum[a],create_mul(w,offsets[a]));
      }
      if (!s.mixed_targets.empty())
        divisor=create_mul(weight(s.masses.at(id)),get_float32(s.mixed_targets.at(id)));
      for (int a=0;a<3;++a) {
        Stmt *local = create_div(sum[a],divisor);
        if (supplied) local = get_float32(a ? 0 : id.path.empty() ? 4 : id.path.size()==1 ? *supplied : 0);
        auto correction = create_select(nonzero(carry[a]),create_add(local,carry[a]),local);
        auto x = read(cell.x[a],ix);
        auto target = create_add(x,correction);
        auto next = create_select(advance,field::detail::publish_retained_float(*this,target),x);
        write(cell.carry[a],ix,carry[a]);
        write(cell.target[a],ix,target);
        write(cell.trial[a],ix,next);
        create_local_store(result[a],create_sub(next,x));
      }
      // Only moved sources invalidate their active points. Contextual
      // recipients have no source edge. Several lanes can invalidate F.
      auto moved_here=get_if_guard(create_if(any({create_local_load(result[0]),
          create_local_load(result[1]),create_local_load(result[2])})),true);
      std::set<std::size_t> marked;
      for (const auto &row:s.reads.at(id)) if (!row.contextual && marked.insert(row.field).second) {
        auto &packet=l.packet(s.fields[row.field]);
        create_atomic_or(create_global_ptr(packet.dirty,coordinate(row.field)),get_int32(1));
      }
    }
    return {create_local_load(result[0]),create_local_load(result[1]),create_local_load(result[2])};
  }

  void descend(int threads,Stmt *all,Stmt *advance,std::optional<float> supplied) {
    auto loop = create_struct_for(&l.work,false,threads);
    auto scope = get_loop_guard(loop);
    auto i = get_loop_index(loop,0);
    write(l.visited,{i},get_int32(1));
    for (auto entry : s.entries) {
      Id p{entry,{}};
      auto lane = get_if_guard(create_if(create_cmp_eq(i,get_int32(s.lane(p)))),true);
      // Unroll only the selected ordinal paths. The displacement is a
      // local value in this invocation, including through hidden nodes.
      auto walk = [&](auto &&visit,const Id &id,Index ix,Vec shift) -> void {
        if (s.masses.count(id)) shift=move(id,ix,shift,all,advance,supplied);
        for (const auto &edge:s.branches.at(id)->parents) {
          const auto part=child(id,edge);
          if (!s.branches.count(part)) continue;
          Index next=ix;
          if (l.indexed.at(id.path.size())) next.push_back(get_int32(edge.ordinal));
          visit(visit,part,next,shift);
        }
      };
      walk(walk,p,{i},zero());
    }
  }

  Stmt *position(const Id &id,int a,bool trial) {
    auto &cell = l.cell(id);
    auto ix = path(id);
    auto x = read(cell.x[a],ix);
    return trial ? create_select(flag(cell.evaluated,ix),read(cell.trial[a],ix),x) : x;
  }
  Stmt *moved(const Id &id) {
    Vec shift;
    for (int a=0;a<3;++a) shift[a] = create_sub(position(id,a,true),position(id,a,false));
    return any(shift);
  }
  // Ordered, first-source anchored FP32. Compute both local poses before
  // differencing, even when the absolute packet has held its value.
  Stmt *mean(const Field &f,int a,Stmt *mass,bool local,bool trial) {
    auto coordinate = [&](const Id &id) -> Stmt * {
      auto v = position(id,a,trial);
      return local ? create_sub(v,position(*f.organizer,a,trial)) : v;
    };
    auto anchor = coordinate(std::get<0>(f.sources.front()));
    Stmt *sum = get_float32(0);
    for (auto &[id,ordinal,w] : f.sources)
      sum = create_add(sum,create_mul(weight(w),create_sub(coordinate(id),anchor)));
    return create_add(anchor,create_div(sum,mass));
  }
  void reduce(bool initial,Stmt *advance,Stmt *all) {
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &f = s.fields[j];
      auto &packet=l.packet(s.fields[j]);
      auto ix=coordinate(j);
      Stmt *mass = initial ? get_float32(0) : read(packet.mass,ix);
      if (initial) for (auto &[id,ordinal,n] : f.sources)
        mass = create_add(mass,weight(n));
      Stmt *dirty = get_int32(0);
      if (!initial) dirty=create_logical_or(all,flag(packet.dirty,ix));
      if (!initial && f.organizer) {
        for (auto change:packet.change)
          dirty = create_logical_or(dirty,create_logical_and(advance,nonzero(read(change,ix))));
      }
      write(initial ? packet.mass : packet.next_mass,ix,mass);
      for (int a=0;a<3;++a) {
        if (initial) {
          write(packet.centre[a],ix,mean(f,a,mass,false,false));
          write(packet.change[a],ix,get_float32(0));
        } else {
          write(packet.next[a],ix,read(packet.centre[a],ix));
          write(packet.delta[a],ix,read(packet.change[a],ix));
        }
      }
      bit(packet.dirty,ix,dirty);
      if (initial) continue;
      auto update = get_if_guard(create_if(dirty),true);
      for (int a=0;a<3;++a) {
        write(packet.next[a],ix,mean(f,a,mass,false,true));
        if (f.organizer) {
          auto advancing = get_if_guard(create_if(advance),true);
          auto delta = create_sub(mean(f,a,mass,true,true),mean(f,a,mass,true,false));
          write(packet.delta[a],ix,delta);
        }
      }
    }
  }

  // The small bounded fixture uses one serialized commit. Body consumption
  // finishes before any next-tick wake. An invalid candidate cannot reach it.
  void publish(Stmt *advance) {
    for (auto &[id,mass] : s.masses) {
      auto &cell = l.cell(id);
      auto ix = path(id);
      auto selected = get_if_guard(create_if(flag(cell.evaluated,ix)),true);
      // Only a current evaluation wrote carry. A held child needs one
      // recheck when that input expires, independent of movement.
      Vec carry;
      for (int a=0;a<3;++a) carry[a] = read(cell.carry[a],ix);
      bit(cell.pending,ix,create_logical_or(moved(id),create_logical_and(advance,any(carry))));
      for (int a=0;a<3;++a) write(cell.x[a],ix,read(cell.trial[a],ix));
    }
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &f = s.fields[j];
      auto &packet=l.packet(s.fields[j]);
      auto ix=coordinate(j);
      auto changed = create_cmp_ne(read(packet.mass,ix),read(packet.next_mass,ix));
      Stmt *wake = changed;
      write(packet.mass,ix,read(packet.next_mass,ix));
      for (int a=0;a<3;++a) {
        auto next = read(packet.next[a],ix);
        changed = create_logical_or(changed,create_cmp_ne(read(packet.centre[a],ix),next));
        write(packet.centre[a],ix,next);
        auto d = read(packet.delta[a],ix);
        wake = create_logical_or(wake,create_logical_or(nonzero(read(packet.change[a],ix)),nonzero(d)));
        write(packet.change[a],ix,d);
      }
      if (f.organizer) {
        auto owner = get_if_guard(create_if(create_logical_or(changed,create_logical_and(advance,wake))),true);
        write(l.cell(*f.organizer).pending,path(*f.organizer),get_int32(1));
      }
      if (f.span) changed=create_logical_or(changed,flag(packet.dirty,ix));
      write(packet.scattered,ix,get_int32(0));
      auto scatter = get_if_guard(create_if(changed),true);
      for (const auto &id:f.contextual) write(l.cell(id).pending,path(id),get_int32(1));
      for (auto &[id,ordinal,n] : f.sources) write(l.cell(id).pending,path(id),get_int32(1));
      write(packet.scattered,ix,get_int32(1));
    }
  }

  void validate() {
    auto *status = create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    Stmt *ok = create_cmp_eq(get_int32(0),get_int32(0));
    for (auto entry:s.entries) {
      Id p{entry,{}};
      ok = create_logical_and(ok,create_cmp_eq(read(l.entry,path(p)),get_uint64(entry)));
    }
    offsets([&](SNode *v,Index ix,Stmt *value) {
      ok=create_logical_and(ok,create_cmp_eq(read(v,ix),value));
    });
    auto check = [&](Stmt *v) {
      ok = create_logical_and(ok,field::detail::supported_real(*this,v,false));
    };
    for (auto &[id,mass] : s.masses) {
      auto &cell = l.cell(id);
      for (int a=0;a<3;++a) {
        check(position(id,a,true));
        auto ix = path(id);
        check(create_select(flag(cell.evaluated,ix),read(cell.target[a],ix),get_float32(0)));
      }
    }
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &packet=l.packet(s.fields[j]);
      auto ix=coordinate(j);
      if (s.fields[j].span) for (bool trial:{false,true})
        ok=create_logical_and(ok,pair_values(s.fields[j],trial).valid);
      for (auto v : packet.next) check(read(v,ix));
      for (auto d : packet.delta) check(read(d,ix));
      check(read(packet.next_mass,ix));
    }
    create_global_store(create_external_ptr(status,{get_int32(0)}),create_select(ok,get_int32(1),get_int32(0)));
  }
  int observe() {
    auto out = create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    int n=0;
    auto put = [&](Stmt *v){ create_global_store(create_external_ptr(out,{get_int32(n++)}),v); };
    for (auto entry:s.entries)
      put(create_cast(read(l.visited,path({entry,{}})),PrimitiveType::f32));
    for (auto &[id,mass] : s.masses) {
      auto &cell = l.cell(id);
      auto ix = path(id);
      for (auto leaves : {cell.x,cell.carry,cell.target})
        for (auto v : leaves) put(read(v,ix));
      for (auto v : {cell.evaluated,cell.pending}) put(create_cast(read(v,ix),PrimitiveType::f32));
      for (const auto &row:s.reads.at(id)) {
        for (auto *v:operand(row.field,id,ix)) put(v);
        if (s.fields[row.field].span) for (auto *v:pair_target(s.fields[row.field],id)) put(v);
      }
    }
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &packet=l.packet(s.fields[j]);
      auto ix=coordinate(j);
      for (auto v : packet.centre) put(read(v,ix));
      put(read(packet.mass,ix));
      put(create_cast(read(packet.dirty,ix),PrimitiveType::f32));
      put(create_cast(read(packet.scattered,ix),PrimitiveType::f32));
    }
    // Test-only audit. Read valid offsets separately from active responses.
    if (!l.saved.empty()) for (const auto &row:s.input.bundle.structural_occurrences) {
      if (row.id.path.empty()) continue;
      auto &saved=l.saved.at(row.id.path.size());
      auto ix=path(row.id);
      put(create_cast(read(saved.valid,ix),PrimitiveType::f32));
      for (auto *v:saved.offset) put(read(v,ix));
    }
    return n;
  }
};

State decode(const Shape &s,const std::vector<float> &data,std::size_t step) {
  State state;
  std::size_t n=0;
  auto xyz = [&]{ return XYZ{data.at(n++),data.at(n++),data.at(n++)}; };
  std::set<Count> visited;
  for (auto entry:s.entries) if (data.at(n++)) visited.insert(entry);
  std::size_t evaluated=0,responses=0,dirty=0,sources=0,sleeping=0,skipped=0;
  for (auto &[id,mass] : s.masses) {
    auto &body = state.bodies[id];
    body.xyz = xyz();
    body.carry = xyz();
    body.target = xyz();
    body.evaluated = data.at(n++)!=0;
    body.pending = data.at(n++)!=0;
    if (body.evaluated) {
      require(visited.count(id.entry),"evaluation outside selected lane");
      ++evaluated;
      responses+=s.reads.at(id).size();
    } else if (visited.count(id.entry)) ++skipped;
    for (const auto &row:s.reads.at(id)) {
      const auto &f=s.fields[row.field];
      body.rows.push_back({f.key,row.weight,mass,xyz(),row.self,row.contextual,f.span ? xyz() : XYZ{}});
      body.divisor+=float(row.weight);
    }
    if (!s.mixed_targets.empty()) body.divisor=float(mass)*float(s.mixed_targets.at(id));
  }
  for (auto &f : s.fields) {
    require(!state.fields.count(f.key),"duplicate direct field "+f.key);
    auto &p = state.fields[f.key];
    p.xyz = xyz();
    p.mass = data.at(n++);
    p.dirty = data.at(n++)!=0;
    p.scattered = data.at(n++)!=0;
    p.ordered = f.sources;
    dirty+=p.dirty;
    for (const auto &[id,ordinal,count]:f.sources) {
      p.sources[id]+=count;
      if (p.dirty) {
        ++sources;
        sleeping+=!state.bodies.at(id).evaluated;
      }
    }
  }
  if (n<data.size()) for (const auto &row:s.input.bundle.structural_occurrences) {
    if (row.id.path.empty()) continue;
    auto valid=data.at(n++);
    auto offset=xyz();
    if (valid) {
      require(!s.masses.count(row.id),"active offset "+name(row.id)+" flag "+std::to_string(valid));
      state.saved.emplace(row.id,offset);
    }
  }
  require(n==data.size(),"observation width");
  if (step) std::cout<<"visits tick="<<step<<" lanes="<<visited.size()
      <<" dormant="<<s.entries.size()-visited.size()<<" skipped_in_lane="<<skipped
      <<" evaluated="<<evaluated<<" responses="<<responses<<" dirty="<<dirty
      <<" source_rows="<<sources<<" sleeping_sources="<<sleeping<<'\n';
  return state;
}

using engine::Param;
using Kernel=engine::CompiledKernel;
Kernel compile(engine::Runtime &r,Emit &e,const char *label,std::vector<Param> args={}) {
  // Multiple specializations coexist in one CPU Program.
  static unsigned serial=0;
  return Kernel(r,std::string(label)+"_"+std::to_string(++serial),e.extract_ir(),args,engine::MathMode::Strict);
}

void initialize(engine::Runtime &r,const Shape &s,Layout &l,bool supplied) {
  Emit start(s,l);
  start.seed(supplied);
  start.reduce(true,nullptr,nullptr);
  auto init=compile(r,start,"direct_init");
  auto ctx=init.make_context();
  init.launch(ctx);
  r.synchronize();
}

// A specialization borrows the same tree throughout its lifetime. Compile
// motion only for selections on which the caller actually requests a tick.
struct Runner {
  engine::Runtime &r;
  const Shape &s;
  Layout &l;
  Kernel observe,motion,reduce,publish;
  int width;
  std::unique_ptr<Ndarray> output;
  std::unique_ptr<Ndarray> status;
  bool compiled{};

  Runner(engine::Runtime &r,const Shape &s,Layout &l)
      :r(r),s(s),l(l) {
    Emit read(s,l);
    width=read.observe();
    std::size_t sources=0,readings=0,contexts=0;
    for (const auto &f:s.fields) {
      sources+=f.sources.size();
      contexts+=f.contextual.size();
    }
    for (const auto &[id,rows]:s.reads) readings+=rows.size();
    std::cout<<"selection lanes="<<s.entries.size()<<" parcels_per_walk="<<s.parcels
             <<" unlisted="<<s.unlisted<<" exposed="<<s.masses.size()
             <<" active_fields="<<s.fields.size()<<" sources="<<sources
             <<" readings="<<readings<<" contexts="<<contexts
             <<" readback_bytes="<<width*sizeof(float)<<'\n';
    observe=compile(r,read,"direct_observe",{Param::array(PrimitiveType::f32)});
    if (!cost::direct) {
      output=std::make_unique<Ndarray>(&r.program(),PrimitiveType::f32,std::vector<int>{width});
      status=std::make_unique<Ndarray>(&r.program(),PrimitiveType::i32,std::vector<int>{1});
    }
  }

  State capture(std::size_t step) {
    auto ctx=observe.make_context();
    std::vector<float> data(width);
    if (cost::direct)
      ctx.set_arg_external_array_with_shape({0},reinterpret_cast<uintptr_t>(data.data()),width*sizeof(float),{width});
    else ctx.set_arg_ndarray({0},*output);
    observe.launch(ctx);
    r.synchronize();
    if (!cost::direct) engine::readback(*output,data.data(),sizeof(float)*data.size());
    return decode(s,data,step);
  }

  void prepare(std::optional<float> supplied) {
    const auto integer=Param::scalar(PrimitiveType::i32);
    Emit move(s,l),gather(s,l),commit(s,l);
    auto force = move.create_arg_load({0},PrimitiveType::i32,false,0);
    auto advance = move.create_arg_load({1},PrimitiveType::i32,false,0);
    move.prepare(force);
    move.descend(r.cpu_threads(),force,advance,supplied);
    motion = compile(r,move,"direct_descent",{integer,integer});
    gather.reduce(false,gather.create_arg_load({1},PrimitiveType::i32,false,0),
                  gather.create_arg_load({2},PrimitiveType::i32,false,0));
    gather.validate();
    reduce = compile(r,gather,"direct_field",{Param::array(PrimitiveType::i32),integer,integer});
    commit.publish(commit.create_arg_load({0},PrimitiveType::i32,false,0));
    publish = compile(r,commit,"direct_commit",{integer});
    compiled=true;
  }

  bool stage(bool force,bool step,bool all) {
    if (!compiled) prepare({});
    auto ctx = motion.make_context();
    ctx.set_arg_int({0},force);
    ctx.set_arg_int({1},step);
    motion.launch(ctx);
    auto field = reduce.make_context();
    int valid=0;
    if (cost::direct)
      field.set_arg_external_array_with_shape({0},reinterpret_cast<uintptr_t>(&valid),sizeof(valid),{1});
    else field.set_arg_ndarray({0},*status);
    field.set_arg_int({1},step);
    field.set_arg_int({2},all);
    reduce.launch(field);
    r.synchronize();
    if (!cost::direct) engine::readback(*status,&valid,sizeof(valid));
    return valid==1;
  }

  void commit(bool step) {
    auto apply=publish.make_context();
    apply.set_arg_int({0},step);
    publish.launch(apply);
    r.synchronize();
  }
};

#ifndef HCP_CONTACT_REFERENCE
#include "live_tree.inc"
#endif

Trace execute(const Input &input,const Schedule &schedule,std::optional<float> supplied) {
  Shape s(input);
  engine::InstanceSettings settings;
  settings.read_environment = false;
  settings.cpu_threads = schedule.threads;
  engine::Runtime r(settings);
  require(!r.on_cuda() && r.cpu_threads()==schedule.threads,"candidate CPU");
  auto root = std::make_unique<SNode>(0,SNodeType::root);
  Layout l(*root,s);
  engine::SNodeTreeOwner tree;
  tree.program = &r.program();
  tree.node = r.program().add_snode_tree(std::move(root),false);
  Runner run(r,s,l);
  engine::SNodeTreeOwner::Drain drain(tree);
  initialize(r,s,l,supplied.has_value());
  run.prepare(supplied);
  Trace trace{run.capture(0)};
  bool advancing=true;
  auto stage=[&](bool step) {
    require(run.stage(schedule.all || step!=advancing,step,schedule.all)!=schedule.refuse_pair,
            "unexpected trial validity");
  };
  for (bool step : schedule.advance) {
    if (schedule.retry_second && trace.size()==2) {
      // Discard a staged recheck before commit, then run it again.
      stage(step);
      check_preserved(trace.back(),run.capture(0));
    }
    stage(step);
    if (schedule.refuse_pair) {
      check_preserved(trace.back(),run.capture(0));
      return trace;
    }
    run.commit(step);
    trace.push_back(run.capture(trace.size()));
    advancing = step;
  }
  return trace;
}
}  // namespace

#ifndef HCP_CONTACT_REFERENCE
Trace direct_live(const Study &study,int workers,bool all,bool retry) {
  return replay(study,workers,all,retry);
}
#endif

Trace direct(const Input &input,const Schedule &schedule) {
  return execute(input,schedule,std::nullopt);
}

void corrections(const Input &input,int threads,float local,float expected) {
  auto trace = execute(input,{threads,false,{true}},local);
  auto &end = trace.back();
  auto id = input.bundle.selections.front().parts.back();
  auto &child = end.bodies.at(id);
  auto &point = end.fields.at(membership(input.bundle.focal_fields.front().object));
  if (end.bodies.count({7,{0}}))
    require(end.bodies.at({7,{0}}).xyz[0]==16+local,"supplied connector");
  require(child.xyz[0]==expected && child.evaluated==(expected!=15) &&
          !trace.front().bodies.at(id).pending && !end.bodies.at({9,{}}).evaluated &&
          end.bodies.at({9,{}}).xyz[0]==30 &&
          end.bodies.at({7,{}}).xyz[0]==14 && point.mass==2 && point.xyz[0]==(expected+30)/2,
          "supplied correction");
}
}  // namespace comparison
