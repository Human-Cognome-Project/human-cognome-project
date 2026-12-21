// Test-only, single-scale lowering. No assembly, projection or Harness input.
#include "comparison.h"
#include "engine/snode_tree_owner.h"
#include "engine/transfer.h"
#include "field/numeric_ir.h"
#include <algorithm>
#include <optional>
#include <set>

namespace comparison {
namespace {
using namespace taichi::lang;
using Pins = std::map<warm::ObjectKey,const warm::Tool *>;
struct Field {
  std::string key;
  std::optional<Id> organizer;
  std::map<Id,Count> sources;
};
Id child(Id id, const warm::Parent &edge) {
  id.path.push_back(edge.ordinal);
  return id;
}

// Specialize at admission. For this shape every terminal parcel is listed,
// ordinary, and on the same analytical level. No exposure edits in this test.
struct Shape {
  const Input &input;
  Pins pins;
  const warm::Tool *root{}, *connector{};
  std::vector<Count> entries;
  std::map<Id,Count> masses;
  std::vector<Field> fields;
  const warm::Tool &resolve(const warm::ToolRef &ref) const {
    auto &tool = *pins.at(ref.object);
    require(tool.ref==ref,"stale child");
    return tool;
  }
  int lane(const Id &id) const {
    auto at = std::find(entries.begin(),entries.end(),id.entry);
    require(at!=entries.end(),"unknown lane");
    return int(at-entries.begin());
  }
  explicit Shape(const Input &in) : input(in) {
    const auto &b = in.bundle;
    require(b.recipe_version==3 && b.nodes.size()==1 && b.nodes.front().units==1 &&
            b.contacts.empty() && b.selections.size()==2,"comparison profile");
    for (auto &t : b.tools) pins.emplace(t.ref.object,&t);
    std::map<Id,warm::ObjectKey> declared;
    for (auto &r : b.structural_occurrences) declared.emplace(r.id,r.definition);
    std::set<warm::ObjectKey> definitions, memberships;
    std::map<Id,std::map<Id,Count>> members;
    for (auto &use : b.selections) {
      Id p{use.entry,{}};
      entries.push_back(p.entry);
      auto tool = pins.at(declared.at(p));
      require((!root || root==tool) && tool->parents.size()==1,"incompatible root");
      root = tool;
      connector = &resolve(root->parents.front().target);
      require(connector->parents.size()==2,"expected two ordered parts");
      auto c = child(p,root->parents.front());
      require(declared.at(c)==connector->ref.object,"connector pin");
      auto present = [&](const Id &id) {
        return use.exposure==warm::Exposure::Aggregate ? id.path.empty() :
            std::find(use.parts.begin(),use.parts.end(),id)!=use.parts.end();
      };
      require(present(p),"root absent");
      masses[p] = *root->mass;
      if (present(c)) {
        members[p][c] = masses[c] = *connector->mass;
      }
      for (auto &edge : connector->parents) {
        auto part = child(c,edge);
        auto &leaf = resolve(edge.target);
        require(leaf.parents.empty() && declared.at(part)==leaf.ref.object &&
                *leaf.mass==edge.contribution,"part pin");
        Id cover = present(c) ? c : p;
        if (present(part)) {
          members[cover][part] = masses[part] = edge.contribution;
          cover = part;
          for (auto &ref : leaf.member_of) memberships.insert(resolve(ref).ref.object);
        }
        definitions.insert(declared.at(cover));
      }
    }
    // Production response order: definition keys, local member points in
    // occurrence order, then memberships. A covered parcel supplies each
    // open definition along its path at the finest exposed position.
    auto bind = [&](const warm::ObjectKey &key, bool membership) {
      Field f{warm::key(key),{},{}};
      for (auto entry : entries) {
        Id p{entry,{}};
        auto c = child(p,root->parents.front());
        for (auto &edge : connector->parents) {
          auto part = child(c,edge);
          const auto &t = resolve(edge.target);
          bool supplies = root->ref.object==key || connector->ref.object==key || t.ref.object==key;
          if (membership)
            supplies = std::any_of(t.member_of.begin(),t.member_of.end(),
                [&](const auto &ref){ return resolve(ref).ref.object==key; });
          auto cover = masses.count(part) ? part : masses.count(c) ? c : p;
          if (supplies) f.sources[cover] += edge.contribution;
        }
      }
      fields.push_back(std::move(f));
    };
    for (auto &key : definitions) bind(key,false);
    for (auto &[id,sources] : members) fields.push_back({"members/"+name(id),id,sources});
    require(memberships.size()==1 && *memberships.begin()==b.focal_fields.at(0).object,"shared F");
    bind(*memberships.begin(),true);
  }
};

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
struct Layout {
  SNode &uses, &connectors, &parts, &work, &points;
  Cell p,c,part;
  Leaves centre,next,change,delta;
  SNode *mass,*next_mass,*entry;
  Layout(SNode &r, const Shape &s) :
      uses(r.pointer(Axis(0),s.entries.size())),
      connectors(uses.dense(Axis(1),s.root->parents.size())),
      parts(connectors.dense(Axis(2),s.connector->parents.size())),
      work(uses.bitmasked(Axis(1),1)),points(r.dense(Axis(0),s.fields.size())),
      p(uses),c(connectors),part(parts),centre(triple(points)),next(triple(points)),
      change(triple(points)),delta(triple(points)),mass(leaf(points)),next_mass(leaf(points)),
      entry(leaf(uses,PrimitiveType::u64)) {
    leaf(work,PrimitiveType::i32);
  }
  Cell &cell(const Id &id) { return id.path.empty() ? p : id.path.size()==1 ? c : part; }
};

struct Emit : IRBuilder {
  const Shape &s;
  Layout &l;
  Emit(const Shape &s,Layout &l) : s(s),l(l) {}
  Index path(const Id &id) {
    Index ix{get_int32(s.lane(id))};
    for (auto k:id.path) ix.push_back(get_int32(k));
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
      auto c = child(p,s.root->parents.front());
      if (!s.masses.count(c) && s.input.pose.count(c))
        for (int a=0;a<3;++a)
          write(l.c.x[a],path(c),get_float32(s.input.pose.at(c)[a]-s.input.pose.at(p)[a]));
    }
  }

  void prepare(Stmt *refresh) {
    for (auto entry : s.entries) {
      Stmt *selected = refresh;
      for (auto &[id,mass] : s.masses) if (id.entry==entry) {
        auto &cell = l.cell(id);
        write(cell.evaluated,path(id),get_int32(0));
        selected = create_logical_or(selected,flag(cell.pending,path(id)));
      }
      select_entry(s.lane({entry,{}}),selected);
    }
  }

  Stmt *operand(std::size_t j,const Id &id,const Index &ix,int axis) {
    if (s.fields[j].organizer==id) return read(l.change[axis],{get_int32(j)});
    return create_sub(read(l.centre[axis],{get_int32(j)}),read(l.cell(id).x[axis],ix));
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
      for (std::size_t j=0;j<s.fields.size();++j) {
        auto &f = s.fields[j];
        bool self = f.organizer==id;
        if (!self && !f.sources.count(id)) continue;
        auto w = weight(self ? s.masses.at(id) : f.sources.at(id));
        divisor = create_add(divisor,w);
        for (int a=0;a<3;++a) {
          auto offset = operand(j,id,ix,a);
          sum[a] = create_add(sum[a],create_mul(w,offset));
        }
      }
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
    }
    return {create_local_load(result[0]),create_local_load(result[1]),create_local_load(result[2])};
  }

  void descend(int threads,Stmt *all,Stmt *advance,std::optional<float> supplied) {
    auto loop = create_struct_for(&l.work,false,threads);
    auto scope = get_loop_guard(loop);
    auto i = get_loop_index(loop,0);
    for (auto entry : s.entries) {
      Id p{entry,{}};
      auto lane = get_if_guard(create_if(create_cmp_eq(i,get_int32(s.lane(p)))),true);
      auto shift = move(p,{i},zero(),all,advance,supplied);
      auto c = child(p,s.root->parents.front());
      auto j = get_int32(c.path.back());
      if (s.masses.count(c)) shift = move(c,{i,j},shift,all,advance,supplied);
      auto parts = create_range_for(get_int32(0),get_int32(s.connector->parents.size()),false,1,0,true);
      auto ordinal = get_loop_guard(parts);
      auto k = get_loop_index(parts);
      for (auto &edge : s.connector->parents) {
        auto part = child(c,edge);
        if (!s.masses.count(part)) continue;
        auto selected = get_if_guard(create_if(create_cmp_eq(k,get_int32(edge.ordinal))),true);
        move(part,{i,j,k},shift,all,advance,supplied);
      }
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
    auto anchor = coordinate(f.sources.begin()->first);
    Stmt *sum = get_float32(0);
    for (auto &[id,w] : f.sources)
      sum = create_add(sum,create_mul(weight(w),create_sub(coordinate(id),anchor)));
    return create_add(anchor,create_div(sum,mass));
  }
  void reduce(bool initial,Stmt *advance,Stmt *all) {
    for (std::size_t j=0;j<s.fields.size();++j) {
      auto &f = s.fields[j];
      Index ix{get_int32(j)};
      Stmt *mass = get_float32(0), *dirty = all;
      for (auto &[id,n] : f.sources) {
        mass = create_add(mass,weight(n));
        if (!initial) dirty = create_logical_or(dirty,moved(id));
      }
      if (!initial && f.organizer) {
        dirty = create_logical_or(dirty,moved(*f.organizer));
        for (auto change:l.change) dirty = create_logical_or(dirty,nonzero(read(change,ix)));
      }
      write(initial ? l.mass : l.next_mass,ix,mass);
      for (int a=0;a<3;++a) {
        if (initial) {
          write(l.centre[a],ix,mean(f,a,mass,false,false));
          write(l.change[a],ix,get_float32(0));
        } else {
          write(l.next[a],ix,read(l.centre[a],ix));
          write(l.delta[a],ix,read(l.change[a],ix));
        }
      }
      if (initial) continue;
      auto update = get_if_guard(create_if(dirty),true);
      for (int a=0;a<3;++a) {
        write(l.next[a],ix,mean(f,a,mass,false,true));
        if (f.organizer) {
          auto advancing = get_if_guard(create_if(advance),true);
          auto delta = create_sub(mean(f,a,mass,true,true),mean(f,a,mass,true,false));
          write(l.delta[a],ix,delta);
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
      Index ix{get_int32(j)};
      auto changed = create_cmp_ne(read(l.mass,ix),read(l.next_mass,ix));
      Stmt *wake = changed;
      write(l.mass,ix,read(l.next_mass,ix));
      for (int a=0;a<3;++a) {
        auto next = read(l.next[a],ix);
        changed = create_logical_or(changed,create_cmp_ne(read(l.centre[a],ix),next));
        write(l.centre[a],ix,next);
        auto d = read(l.delta[a],ix);
        wake = create_logical_or(wake,create_logical_or(nonzero(read(l.change[a],ix)),nonzero(d)));
        write(l.change[a],ix,d);
      }
      if (f.organizer) {
        auto owner = get_if_guard(create_if(create_logical_or(changed,create_logical_and(advance,wake))),true);
        write(l.cell(*f.organizer).pending,path(*f.organizer),get_int32(1));
      }
      auto scatter = get_if_guard(create_if(changed),true);
      for (auto &[id,n] : f.sources) write(l.cell(id).pending,path(id),get_int32(1));
    }
  }

  void validate() {
    auto *status = create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    Stmt *ok = create_cmp_eq(get_int32(0),get_int32(0));
    for (auto entry:s.entries) {
      Id p{entry,{}};
      ok = create_logical_and(ok,create_cmp_eq(read(l.entry,path(p)),get_uint64(entry)));
      auto c = child(p,s.root->parents.front());
      if (!s.masses.count(c) && s.input.pose.count(c))
        for (int a=0;a<3;++a) {
          auto offset = get_float32(s.input.pose.at(c)[a]-s.input.pose.at(p)[a]);
          ok = create_logical_and(ok,create_cmp_eq(read(l.c.x[a],path(c)),offset));
        }
    }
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
      Index ix{get_int32(j)};
      for (auto v : l.next) check(read(v,ix));
      for (auto d : l.delta) check(read(d,ix));
      check(read(l.next_mass,ix));
    }
    create_global_store(create_external_ptr(status,{get_int32(0)}),create_select(ok,get_int32(1),get_int32(0)));
  }
  int observe() {
    auto out = create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    int n=0;
    auto put = [&](Stmt *v){ create_global_store(create_external_ptr(out,{get_int32(n++)}),v); };
    for (auto &[id,mass] : s.masses) {
      auto &cell = l.cell(id);
      auto ix = path(id);
      for (auto leaves : {cell.x,cell.carry,cell.target})
        for (auto v : leaves) put(read(v,ix));
      for (auto v : {cell.evaluated,cell.pending}) put(create_cast(read(v,ix),PrimitiveType::f32));
      for (std::size_t j=0;j<s.fields.size();++j)
        if (s.fields[j].organizer==id || s.fields[j].sources.count(id))
          for (int a=0;a<3;++a) put(operand(j,id,ix,a));
    }
    for (std::size_t j=0;j<s.fields.size();++j) {
      Index ix{get_int32(j)};
      for (auto v : l.centre) put(read(v,ix));
      put(read(l.mass,ix));

    }
    return n;
  }
};

State decode(const Shape &s,const std::vector<float> &data) {
  State state;
  std::size_t n=0;
  auto xyz = [&]{ return XYZ{data.at(n++),data.at(n++),data.at(n++)}; };
  for (auto &[id,mass] : s.masses) {
    auto &body = state.bodies[id];
    body.xyz = xyz();
    body.carry = xyz();
    body.target = xyz();
    body.evaluated = data.at(n++)!=0;
    body.pending = data.at(n++)!=0;
    for (const auto &f:s.fields) {
      if (f.organizer==id) body.rows.push_back({f.key,mass,mass,xyz(),true});
      else if (f.sources.count(id))
        body.rows.push_back({f.key,f.sources.at(id),mass,xyz(),false});
    }
  }
  for (auto &f : s.fields) {
    auto &p = state.fields[f.key];
    p.xyz = xyz();
    p.mass = data.at(n++);
    p.sources = f.sources;
  }
  require(n==data.size(),"observation width");
  return state;
}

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
  using engine::Param;
  auto compile = [&](Emit &e,const char *label,std::vector<Param> args={}) {
    return engine::CompiledKernel(r,label,e.extract_ir(),args,engine::MathMode::Strict);
  };
  const auto integer = Param::scalar(PrimitiveType::i32);
  Emit start(s,l),move(s,l),gather(s,l),commit(s,l),read(s,l);
  start.seed(supplied.has_value());
  start.reduce(true,nullptr,nullptr);
  auto init = compile(start,"direct_init");
  auto force = move.create_arg_load({0},PrimitiveType::i32,false,0);
  auto advance = move.create_arg_load({1},PrimitiveType::i32,false,0);
  move.prepare(force);
  move.descend(r.cpu_threads(),force,advance,supplied);
  auto motion = compile(move,"direct_descent",{integer,integer});
  gather.reduce(false,gather.create_arg_load({1},PrimitiveType::i32,false,0),
                gather.create_arg_load({2},PrimitiveType::i32,false,0));
  gather.validate();
  auto reduce = compile(gather,"direct_field",{Param::array(PrimitiveType::i32),integer,integer});
  commit.publish(commit.create_arg_load({0},PrimitiveType::i32,false,0));
  auto publish = compile(commit,"direct_commit",{integer});
  int width = read.observe();
  auto observe = compile(read,"direct_observe",{Param::array(PrimitiveType::f32)});
  Ndarray output(&r.program(),PrimitiveType::f32,{width}), status(&r.program(),PrimitiveType::i32,{1});
  engine::SNodeTreeOwner::Drain drain(tree);
  auto launch = [](engine::CompiledKernel &kernel) {
    auto ctx = kernel.make_context();
    kernel.launch(ctx);
  };
  Trace trace;
  auto capture = [&] {
    auto ctx = observe.make_context();
    ctx.set_arg_ndarray({0},output);
    observe.launch(ctx);
    r.synchronize();
    std::vector<float> data(width);
    engine::readback(output,data.data(),sizeof(float)*data.size());
    return decode(s,data);
  };
  launch(init);
  trace.push_back(capture());
  bool advancing = true;
  auto stage = [&](bool step) {
    auto ctx = motion.make_context();
    ctx.set_arg_int({0},schedule.all || step!=advancing);
    ctx.set_arg_int({1},step);
    motion.launch(ctx);
    auto field = reduce.make_context();
    field.set_arg_ndarray({0},status);
    field.set_arg_int({1},step);
    field.set_arg_int({2},schedule.all);
    reduce.launch(field);
    r.synchronize();
    int valid=0;
    engine::readback(status,&valid,sizeof(valid));
    require(valid==1,"invalid trial");
  };
  for (bool step : schedule.advance) {
    if (schedule.retry_second && trace.size()==2) {
      // Discard a staged recheck before commit, then run it again.
      stage(step);
      check_preserved(trace.back(),capture());
    }
    stage(step);
    auto apply = publish.make_context();
    apply.set_arg_int({0},step);
    publish.launch(apply);
    trace.push_back(capture());
    advancing = step;
  }
  return trace;
}
}  // namespace

Trace direct(const Input &input,const Schedule &schedule) {
  return execute(input,schedule,std::nullopt);
}

void corrections(const Input &input,int threads,float local,float expected) {
  auto trace = execute(input,{threads,false,{true}},local);
  auto &end = trace.back();
  auto id = input.bundle.selections.front().parts.back();
  auto &child = end.bodies.at(id);
  auto &point = end.fields.at(warm::key(input.bundle.focal_fields.front().object));
  if (end.bodies.count({7,{0}}))
    require(end.bodies.at({7,{0}}).xyz[0]==16+local,"supplied connector");
  require(child.xyz[0]==expected && child.evaluated==(expected!=15) &&
          !trace.front().bodies.at(id).pending && !end.bodies.at({9,{}}).evaluated &&
          end.bodies.at({9,{}}).xyz[0]==30 &&
          end.bodies.at({7,{}}).xyz[0]==14 && point.mass==2 && point.xyz[0]==(expected+30)/2,
          "supplied correction");
}
}  // namespace comparison
