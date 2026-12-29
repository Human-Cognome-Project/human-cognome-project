// Interactive Phase 4 probe. Supply each new Warm construction after
// the previous population has advanced. One Runtime for the whole input.
namespace composition {
using Access=engine::testing::CompiledKernelAccess;
using Keys=std::map<std::string,int>;
constexpr int self=0,local=1,source=2,context=3;
constexpr int trace_mode=4;
constexpr int pair_words=5; // audit only, count, lane/field and three FP32 bit patterns
// Each integer share is at most INT64_MAX. Even INT_MAX/18 rows
// times INT_MAX/32 lanes fit in 117 bits. Round the total only once.
using Wide=unsigned __int128;
std::uint32_t bits(float x) {
  std::uint32_t word;
  std::memcpy(&word,&x,sizeof(word));
  return word;
}
struct Edge { int role,field; Count weight; };
struct Part {
  int parent,start,width,begin,end;
  Count mass;
};

struct Recipe {
  std::vector<Part> parts;
  std::vector<Edge> edges;
  int sources{};
  int size() const { return int(parts.size()); }
};

// Each primary level is fully exposed in common units. Resolve exact
// contribution slices, membership closure and receiver roles with the
// same Warm binder as the independent direct comparison. The expanded
// rows are a host validation oracle and input to the one-time difference.
Recipe lower(Input in,Keys &keys,int budget) {
  auto &b=in.bundle;
  const auto &root=b.tools.back();
  b.nodes={{-1,warm::ScaleRole::Root,1.}};
  b.selections={{1,warm::Exposure::Parts,{}}};
  auto &ids=b.selections.front().parts;
  ids.push_back({1,{}});
  std::vector<const warm::Tool *> tools{&root};
  Recipe recipe;
  recipe.parts.push_back({});
  for (int j=0;j<int(tools.size());++j) {
    const auto &t=*tools[j];
    int depth=int(ids[j].path.size());
    if (depth==int(b.nodes.size())) b.nodes.push_back({depth-1,warm::ScaleRole::PrimaryStep,1.});
    b.structural_occurrences.push_back({ids[j],t.ref.object,depth});
    auto &row=recipe.parts[j];
    row.start=int(tools.size());
    row.width=int(t.parents.size());
    row.mass=t.mass.value();
    for (auto &edge:t.parents) {
      require(int(tools.size())<budget,"definition exceeds whole body budget");
      ids.push_back(child(ids[j],edge));
      tools.push_back(&resolve(b,edge.target.object));
      recipe.parts.push_back({j,0,0,0,0,0});
    }
  }
  warm::validate(b);
  Shape shape(in);
  for (int j=0;j<recipe.size();++j) {
    auto &row=recipe.parts[j];
    row.begin=int(recipe.edges.size());
    for (auto &r:shape.reads.at(ids[j])) {
      auto &f=shape.fields.at(r.field);
      int role,field=0;
      if (f.organizer) {
        role=r.self ? self : local;
        require(*f.organizer==ids[r.self ? j : row.parent],"nonlocal organizer");
      } else {
        role=r.contextual ? context : source;
        field=keys.try_emplace(f.key,int(keys.size())).first->second;
      }
      if (role==source) ++recipe.sources;
      recipe.edges.push_back({role,field,r.weight});
    }
    row.end=int(recipe.edges.size());
  }
  require(recipe.sources && recipe.edges.size()<=std::size_t(INT_MAX/18),"edge indexing");
  require(recipe.edges.front().role==source &&
          recipe.edges.front().weight==recipe.parts.front().mass,"missing whole definition share");
  return recipe;
}

SNode *number(SNode &n) { return place(n,PrimitiveType::i32); }
// Host-only positions of this definition's insertions, for generating
// later compositions. No binding or rank column enters an SNode tree.
struct Binding {
  int child,row,first,last;
};
struct Patch {
  std::vector<Edge> additions;
  int sources{};
};
struct Schema {
  int id{};
  SNode *role,*field,*weight;
  Schema(SNode &root,const Patch &patch) {
    auto &e=root.dense(Axis(0),int(patch.additions.size()));
    role=number(e); field=number(e); weight=place(e,PrimitiveType::u64);
  }
  static constexpr int nodes=5;
};

// Independent total budgets. An address names one live occupation.
// Only that occurrence's actual number of bodies is claimed.
enum Reason { admitted=1, displaced=2, incoming=4, history=8, neighbour_mean=16, shared=32 };
constexpr int gather_mode=5,wake_mode=6;
constexpr int remove_mode=7;
struct Arena {
  // Motion consumes the current page. Finish releases that page, then
  // changed-field wakes append to the page already seeded by motion.
  bool loss_probe{},corrected{};
  enum class Probe { none,product,difference,products };
  Probe probe=Probe::none;
  Triple edit_error{};
  SNode *participants{};
  bool rebuild() const { return participants!=nullptr; }
  int slots{},fields{};
  SNode *init_vectors{},*queue{},*length{},*page{},*rank{},*entered{},*receivers{};
  Triple total{},residual{};
  bool retained() const { return queue!=nullptr; }
  SNode *work{},*pending{},*reduce{},*proof{},*dirty{},*changed{},*finished{};
  bool selective() const { return work!=nullptr; }
  SNode *id,*pin,*base,*members;
  Triple x,trial,carry,target,mean,change,centre,moment;
  SNode *hits,*writes,*mass,*visits;
  Arena(SNode &root,int slots,int bodies,int fields,bool deltas=false,bool retain=false,bool rebuild=false):slots(slots),fields(fields) {
    auto &a=root.dense(Axis(0),slots);
    id=place(a,PrimitiveType::u64);
    pin=number(a); base=number(a); members=number(a);
    auto &b=root.dense(Axis(0),bodies);
    x=triple(b); trial=triple(b); carry=triple(b);
    target=triple(b); mean=triple(b); change=triple(b);
    auto &f=root.dense(Axis(0),fields);
    centre=triple(f); moment=triple(f);
    writes=number(f); mass=place(f); visits=number(f); hits=number(f);
    if (retain) {
      queue=number(root.dense(Axis(0),2*slots));
      length=number(root.dense(Axis(0),2*fields));
      page=number(f); init_vectors=number(f);
      if (rebuild) {
        edit_error=triple(f);
        participants=number(a);
      }
      rank=number(a);
      entered=number(a);
      receivers=number(a);
      total=triple(f);
      residual=triple(f);
    }
    if (deltas) {
      work=&a.bitmasked(Axis(1),1);
      number(*work);
      pending=number(b); reduce=number(b); proof=number(b);
      dirty=number(f); changed=number(f); finished=number(f);
    }
  }
};

struct Writer : IRBuilder {
  engine::Runtime &runtime;
  Arena &a;
  Writer(engine::Runtime &r,Arena &a):runtime(r),a(a) {}
  V i(int x) { return get_int32(x); }
  V arg(int n) { return create_arg_load({n},PrimitiveType::i32,false,0); }
  V f(V x) { return create_cast(x,PrimitiveType::f32); }
  V read(SNode *v,V at) { return create_global_load(create_global_ptr(v,{at})); }
  void write(SNode *v,V at,V x) { create_global_store(create_global_ptr(v,{at}),x); }
  V plus(V x,V y) { return create_add(x,y); }
  V minus(V x,V y) { return create_sub(x,y); }
  V mul(V x,V y) { return create_mul(x,y); }
  V at(V n,int stride,int offset) { return plus(mul(n,i(stride)),i(offset)); }
  template<class F> void loop(V lo,V hi,F body) {
    auto range=create_range_for(lo,hi,false,runtime.cpu_threads());
    auto scope=get_loop_guard(range);
    body(get_loop_index(range));
  }
  template<class F> void when(V condition,F body) {
    auto scope=get_if_guard(create_if(condition),true);
    body();
  }
  Code build(const std::string &name,std::vector<Param> params) {
    return Code(runtime,name,extract_ir(),params,engine::MathMode::Strict);
  }

  V flag(SNode *s,V t) { return create_cmp_ne(read(s,t),i(0)); }
  V bit(V on,int value=1) { return create_select(on,i(value),i(0)); }
  void mark(SNode *s,V t,int reason) { write(s,t,create_or(read(s,t),i(reason))); }
  V activity(V lane,SNodeOpType op) {
    auto ptr=create_global_ptr(a.work,{lane,i(0)});
    ptr->is_cell_access=true;
    return insert(Stmt::make_typed<SNodeOpStmt>(op,a.work,ptr));
  }
  void select_lane(V lane,V enabled) {
    auto condition=create_if(enabled);
    for (bool on:{true,false}) {
      auto branch=get_if_guard(condition,on);
      activity(lane,on ? SNodeOpType::activate : SNodeOpType::deactivate);
    }
  }
  V bank(V pin,V other) {
    auto current=read(a.page,pin);
    return create_select(other,minus(i(1),current),current);
  }
  V counter(V pin,V bank) { return plus(pin,mul(bank,i(a.fields))); }
  V offset_in_page(V first,V bank) { return plus(first,mul(bank,i(a.slots))); }
  void enqueue(V pin,V first,V member,V other) {
    auto page=bank(pin,other);
    auto slot=create_atomic_add(create_global_ptr(a.length,{counter(pin,page)}),i(1));
    write(a.queue,plus(offset_in_page(first,page),slot),member);
  }
  Code compact() {
    auto cursor=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    loop(i(0),arg(1),[&](V j) {
      when(create_cmp_ne(read(a.id,j),get_uint64(0)),[&] {
        auto dest=create_atomic_add(create_external_ptr(cursor,{read(a.pin,j)}),i(1));
        write(a.members,dest,j);
        if (a.retained()) write(a.rank,j,dest);
      });
    });
    return build("compose_compact",{Param::array(PrimitiveType::i32),integer()});
  }
  // One uploaded edit row per address, including releases (zero ID).
  Code edit() {
    auto input=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
    loop(i(0),arg(1),[&](V n) {
      auto word=[&](int k){return create_global_load(create_external_ptr(input,{at(n,5,k)}));};
      auto index=[&](int k){return create_cast(word(k),PrimitiveType::i32);};
      V id=word(0),lane=index(1),base=index(2);
      if (a.selective()) select_lane(lane,create_cmp_ne(id,get_uint64(0)));
      write(a.id,lane,id); write(a.base,lane,base); write(a.pin,lane,index(3));
      loop(i(0),index(4),[&](V j) {
        auto t=plus(base,j);
        if (a.selective()) {
          write(a.pending,t,i(admitted)); write(a.reduce,t,i(1)); write(a.proof,t,i(0));
        }
        for (int axis=0;axis<3;++axis) {
          // Distinct ordinal and lane inputs. The unrelated singleton
          // remains at its own centre.
          auto seed=plus(plus(mul(lane,i(7+axis)),mul(j,i(3+axis))),i(axis));
          auto initial=f(minus(create_mod(seed,i(31)),i(15)));
          auto uniform=get_float32(axis ? 0 : 2);
          write(a.x[axis],t,create_select(create_cmp_eq(arg(3),i(4)),uniform,
                 create_select(create_cmp_eq(arg(3),i(1)),get_float32(0),initial)));
          for (auto v:{a.trial,a.target,a.carry,a.mean,a.change})
            write(v[axis],t,get_float32(0));
        }
      });
    });
    // A separate edit-only launch reuses the staging array. One
    // packed update per changed field, including the last exit.
    loop(i(0),arg(2),[&](V j) {
      auto word=create_global_load(create_external_ptr(input,{j}));
      auto key=create_cast(create_shr(word,get_uint64(32)),PrimitiveType::i32);
      auto value=create_bit_cast(create_cast(word,PrimitiveType::u32),PrimitiveType::f32);
      // A replacement can leave the total unchanged but move its contributors.
      if (a.selective()) write(a.dirty,key,i(1));
      when(create_cmp_ge(value,get_float32(0)),[&] {
        write(a.mass,key,value);
        write(a.writes,key,plus(read(a.writes,key),i(1)));
      });
    });
    // Controlled input: set a starting X before initialization or supply
    // one organizer history impulse. Never derive an edit from readback.
    loop(i(0),arg(4),[&](V n) {
      auto word=[&](int j){return create_global_load(create_external_ptr(input,{at(n,3,j)}));};
      auto lane=create_cast(word(0),PrimitiveType::i32);
      auto t=create_cast(word(1),PrimitiveType::i32);
      auto x=create_bit_cast(create_cast(word(2),PrimitiveType::u32),PrimitiveType::f32);
      when(create_cmp_eq(arg(3),i(2)),[&]{write(a.x[0],t,x);});
      when(create_cmp_eq(arg(3),i(3)),[&] {
        write(a.change[0],t,x);
        if (a.selective()) {
          if (a.retained()) when(create_cmp_eq(activity(lane,SNodeOpType::is_active),i(0)),[&] {
            auto first=create_cast(create_shr(word(0),get_uint64(32)),PrimitiveType::i32);
            enqueue(read(a.pin,lane),first,read(a.rank,lane),i(0));
          });
          mark(a.pending,t,history);
          activity(lane,SNodeOpType::activate);
        }
      });
    });
    return build("compose_edit",{Param::array(PrimitiveType::u64),integer(),integer(),integer(),integer()});
  }
  Code finish() {
    loop(i(0),arg(0),[&](V k) {
      if (a.retained()) {
        auto page=read(a.page,k);
        write(a.length,counter(k,page),i(0));
        write(a.page,k,minus(i(1),page));
      }
      if (a.selective()) {
        write(a.changed,k,i(0));
        write(a.finished,k,read(a.dirty,k));
      }
      when(a.selective() ? flag(a.dirty,k) : i(1),[&] {
        auto w=read(a.mass,k);
        for (int axis=0;axis<3;++axis) {
          V sum=read(a.moment[axis],k);
          if (a.retained()) {
            // TwoSum of the previous high word and the net change.
            // Retain the low word even if publication held. On last
            // exit there is no residual claim on a future occupant.
            V x=read(a.total[axis],k),low=read(a.residual[axis],k);
            if (a.rebuild()) {
              // On edits use only the fresh reduction, including its
              // own low word. On ticks retain the compensated history.
              x=create_select(arg(1),get_float32(0),x);
              low=create_select(arg(1),a.corrected ? get_float32(0) : read(a.edit_error[axis],k),low);
            }
            auto hi=plus(x,sum);
            auto b=minus(hi,x);
            V err=plus(minus(x,minus(hi,b)),minus(sum,b));
            if (a.rebuild()) {
              if (a.corrected) err=plus(err,read(a.edit_error[axis],k));
              when(a.corrected ? i(1) : arg(1),[&]{write(a.edit_error[axis],k,get_float32(0));});
            }
            auto lo=plus(low,err);
            auto next=plus(hi,lo);
            auto z=minus(next,hi);
            auto rest=plus(minus(hi,minus(next,z)),minus(lo,z));
            auto empty=create_cmp_eq(w,get_float32(0));
            sum=create_select(empty,get_float32(0),next);
            write(a.total[axis],k,sum);
            write(a.residual[axis],k,create_select(empty,get_float32(0),rest));
          }
          auto next=create_div(sum,create_select(create_cmp_eq(w,get_float32(0)),get_float32(1),w));
          if (a.selective())
            when(create_cmp_ne(next,read(a.centre[axis],k)),[&]{write(a.changed,k,i(1));});
          write(a.centre[axis],k,next);
          write(a.moment[axis],k,get_float32(0));
        }

        if (!a.retained()) {
          write(a.visits,k,read(a.hits,k));
          write(a.hits,k,i(0));
        }
        if (a.selective()) write(a.dirty,k,i(0));
      });
      if (a.retained()) {
        // A zero combined delta can still have changed source rows.
        write(a.visits,k,read(a.hits,k));
        write(a.hits,k,i(0));
      }
    });
    if (a.rebuild()) return build("compose_finish",{integer(),integer()});
    return build("compose_finish",{integer()});
  }

  // Test-only snapshot. Empty slots are ignored and no snapshot ever
  // supplies a motion operand.
  Code observer() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto ids=create_ndarray_arg_load({1},PrimitiveType::u64,1,0);
    auto put=[&](V at,V v){create_global_store(create_external_ptr(data,{at}),v);};
    loop(i(0),arg(2),[&](V t) {
      create_global_store(create_external_ptr(ids,{t}),read(a.id,t));
      put(t,f(read(a.members,t)));
    });
    loop(i(0),arg(3),[&](V t) {
      int k=0;
      for (auto v:{a.x,a.trial,a.target,a.carry,a.mean,a.change})
        for (auto leaf:v) put(plus(arg(2),at(t,18,k++)),read(leaf,t));
    });
    loop(i(0),arg(4),[&](V k) {
      auto base=plus(arg(2),mul(i(18),arg(3)));
      for (int axis=0;axis<3;++axis) put(plus(base,at(k,6,axis)),read(a.centre[axis],k));
      put(plus(base,at(k,6,3)),read(a.mass,k));
      put(plus(base,at(k,6,4)),f(read(a.visits,k)));
      put(plus(base,at(k,6,5)),f(read(a.writes,k)));
    });
    if (a.selective()) {
      auto end=plus(plus(arg(2),mul(i(18),arg(3))),mul(i(6),arg(4)));
      loop(i(0),arg(2),[&](V j) {
        put(plus(end,j),f(bit(activity(j,SNodeOpType::is_active))));
      });
      auto offset=plus(end,arg(2));
      loop(i(0),arg(3),[&](V j) {
        put(plus(offset,at(j,2,0)),f(read(a.pending,j)));
        put(plus(offset,at(j,2,1)),f(read(a.proof,j)));
      });
      auto flags=plus(offset,mul(i(2),arg(3)));
      if (a.retained()) {
        auto extra=plus(flags,mul(i(2),arg(4)));
        loop(i(0),arg(4),[&](V j) {
          for (int axis=0;axis<3;++axis) {
            put(plus(extra,at(j,6,axis)),read(a.total[axis],j));
            put(plus(extra,at(j,6,axis+3)),read(a.residual[axis],j));
          }
        });
        auto deposits=plus(extra,mul(i(6),arg(4)));
        loop(i(0),arg(4),[&](V j) {
          put(plus(deposits,j),f(read(a.init_vectors,j)));
        });
        auto rows=plus(deposits,arg(4));
        auto tail=plus(rows,mul(i(2),arg(2)));
        if (a.rebuild()) loop(i(0),arg(2),[&](V j) {
          put(plus(tail,j),f(read(a.participants,j)));
        });
        if (a.loss_probe) {
          auto end=a.rebuild() ? plus(tail,arg(2)) : tail;
          put(end,read(a.moment[0],i(0)));
          put(plus(end,i(1)),a.rebuild() ? read(a.edit_error[0],i(0)) : get_float32(0));
        }
        loop(i(0),arg(2),[&](V j) {
          put(plus(rows,at(j,2,0)),f(read(a.entered,j)));
          put(plus(rows,at(j,2,1)),f(read(a.receivers,j)));
        });
      }
      loop(i(0),arg(4),[&](V j) {
        put(plus(flags,at(j,2,0)),f(read(a.finished,j)));
        put(plus(flags,at(j,2,1)),f(read(a.changed,j)));
      });
    }
    return build("compose_observe",{Param::array(PrimitiveType::f32),
          Param::array(PrimitiveType::u64),integer(),integer(),integer()});
  }
};

// The following schedule only exists while emitting a walk. A site
// names a particular tree's leaves, never a runtime choice of owners.
struct Site {
  const Schema *tree;
  int row;
};
struct Run {
  float divisor;
  std::vector<int> bodies;
};
struct Plan {
  const Recipe &recipe;
  std::vector<Site> sites;
  std::vector<Run> runs;
  std::vector<int> local_edge;
  int group_tests{},wake_tests{},receiver_keys{};
  int operands{},contributors{},means{},pieces{},patterns{},audit_pieces{},audit_patterns{};

  // Within a depth, bodies with identical leaf, role and field sequences
  // can share arithmetic. Keep the response order of each
  // body and the original child order of each local mean.
  void schedule() {
    std::vector<int> depth(recipe.size());
    std::map<std::pair<std::vector<int>,Wide>,std::vector<int>> groups;
    for (int j=0;j<recipe.size();++j) {
      auto &p=recipe.parts[j];
      if (j) depth[j]=depth[p.parent]+1;
      std::vector<int> key{depth[j],p.width};
      Wide total=0;
      int link=-1;
      for (int k=p.begin;k<p.end;++k) {
        total+=recipe.edges[k].weight; // includes contextual and local responses
        key.push_back(sites[k].tree->id);
        key.push_back(recipe.edges[k].role);
        key.push_back(recipe.edges[k].field);
        if (recipe.edges[k].role==local) link=k;
      }
      require(!j || (link>=0 && recipe.edges[link].weight==p.mass),"parent share");
      local_edge.push_back(link);
      require(total!=0,"empty response total");
      groups[{std::move(key),total}].push_back(j);
    }
    for (auto &entry:groups)
      runs.push_back({float(entry.first.second),std::move(entry.second)});
  }
  explicit Plan(const Recipe &r):recipe(r) {}
};

struct Walk : Writer {
  const Schema &s;
  Plan &plan;
  const Recipe &recipe;
  // Compiler-side bindings only. Every field maps to three scalar
  // locals in the occurrence loop, independent of the field budget.
  const std::vector<std::pair<int,Count>> &credits;
  std::map<int,std::array<AllocaStmt *,3>> moments;
  Walk(engine::Runtime &r,Arena &a,const Schema &s,Plan &p,
       const std::vector<std::pair<int,Count>> &credits)
      :Writer(r,a),s(s),plan(p),recipe(p.recipe),credits(credits) {}

  void transfer(V j) {
    auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
    int k=0;
    for (auto v:{s.role,s.field,s.weight}) {
      auto ptr=create_external_ptr(buf,{at(j,3,k++)});
      auto branch=create_if(create_cmp_eq(arg(1),i(0)));
      {
        auto yes=get_if_guard(branch,true);
        write(v,j,create_cast(create_global_load(ptr),v->dt));
      }
      {
        auto no=get_if_guard(branch,false);
        create_global_store(ptr,create_cast(read(v,j),PrimitiveType::u64));
      }
    }
  }

  auto accumulator() {
    auto v=create_local_var(PrimitiveType::f32);
    create_local_store(v,get_float32(0));
    return v;
  }
  // A block of p positions has origin x0, inner stride s and a
  // translation d between blocks. The first change of stride gives
  // the candidate p. Check every position before emitting the formula.
  template<class F> V offset(const Run &run,V n,F value,bool audit=false) {
    auto x=[&](int k){return value(run.bodies[k]);};
    int count=int(run.bodies.size());
    if (count==1) return i(x(0));
    int step=x(1)-x(0),p=2;
    while (p<count && x(p)-x(p-1)==step) ++p;
    if (p==count) return step ? at(n,step,x(0)) : i(x(0));
    if (p<=count/2) {
      int block=x(p)-x(0);
      bool regular=true;
      for (int k=p;k<count && regular;++k)
        regular=std::int64_t(x(0))+std::int64_t(block)*(k/p)+std::int64_t(step)*(k%p)==x(k);
      if (regular) {
        ++(audit ? plan.audit_patterns : plan.patterns);
        auto result=i(x(0));
        if (block) result=plus(result,mul(i(block),create_div(n,i(p))));
        if (step) result=plus(result,mul(i(step),create_mod(n,i(p))));
        return result;
      }
    }
    V result=nullptr;
    for (int k=0;k<count;) {
      int stride=k+1<count ? x(k+1)-x(k) : 0;
      int end=k+1;
      while (end<count && x(end)-x(end-1)==stride) ++end;
      auto part=stride ? plus(i(x(k)),mul(minus(n,i(k)),i(stride))) : i(x(k));
      if (k) ++(audit ? plan.audit_pieces : plan.pieces);
      result=k ? create_select(create_cmp_ge(n,i(k)),part,result) : part;
      k=end;
    }
    return result;
  }

  // Coalesce consecutive rows of the same role from one fixed leaf.
  // A separate pass emits just contributors after publishing the target.
  template<class F> void edges(const Run &run,V n,V sample,bool contributing,F emit) {
    auto &p=recipe.parts[run.bodies.front()];
    auto logical=create_local_var(PrimitiveType::i32);
    create_local_store(logical,i(0));
    when(sample,[&] {
      create_local_store(logical,offset(run,n,[&](int j){return recipe.parts[j].begin;},true));
    });
    for (int k=p.begin;k<p.end;) {
      int role=recipe.edges[k].role,field=recipe.edges[k].field;
      if (contributing && role!=source) { ++k; continue; }
      auto &site=plan.sites[k];
      auto contiguous=[&](int d) {
        for (int j:run.bodies) {
          int pos=recipe.parts[j].begin+d;
          if (plan.sites[pos].row!=plan.sites[pos-1].row+1) return false;
        }
        return true;
      };
      int end=k+1;
      while (end<p.end && recipe.edges[end].role==role && recipe.edges[end].field==field &&
             plan.sites[end].tree==site.tree && contiguous(end-p.begin)) ++end;
      auto row=offset(run,n,[&](int j){return plan.sites[recipe.parts[j].begin+(k-p.begin)].row;});
      auto one=[&](V d) {
        emit(*site.tree,role,field,plus(row,d),plus(create_local_load(logical),plus(i(k-p.begin),d)));
      };
      if (end==k+1) one(i(0));
      else loop(i(0),i(end-k),one);
      ++(contributing ? plan.contributors : plan.operands);
      k=end;
    }
  }

  // Audit the physical address and the actual uint64 load. A second
  // token plane records the source-only reads, leaving holes elsewhere.
  void record(V sample,const Schema &node,V row,V logical,V weight,bool contributing) {
    when(sample,[&] {
      auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
      auto token=plus(get_uint64(Count(node.id)<<32),create_cast(row,PrimitiveType::u64));
      int col=contributing ? 2 : 0;
      create_global_store(create_external_ptr(buf,{at(logical,4,col)}),token);
      create_global_store(create_external_ptr(buf,{at(logical,4,col+1)}),weight);
    });
  }

  void body(const Run &run,V n,V base,V init,V sample) {
    auto position=offset(run,n,[](int j){return j;});
    auto t=plus(base,position);
    auto parent=plus(base,offset(run,n,[&](int j){return recipe.parts[j].parent;}));
    auto branch=create_if(init);
    {
      auto yes=get_if_guard(branch,true);
      for (int axis=0;axis<3;++axis) write(a.trial[axis],t,read(a.x[axis],t));
    }
    {
      auto no=get_if_guard(branch,false);
      evaluate(run,n,position,t,parent,sample);
    }
    contribute(run,n,t,sample);
  }
  void evaluate(const Run &run,V n,V position,V t,V parent,V sample) {
    auto sum=std::array{accumulator(),accumulator(),accumulator()};
    auto divisor=get_float32(run.divisor);
    when(sample,[&] {
      auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
      auto slot=plus(i(4*int(recipe.edges.size())),position);
      auto raw=create_bit_cast(divisor,PrimitiveType::u32);
      create_global_store(create_external_ptr(buf,{slot}),create_cast(raw,PrimitiveType::u64));
    });
    edges(run,n,sample,false,[&](const Schema &node,int role,int field,V row,V logical) {
      auto exact=read(node.weight,row),w=f(exact);
      record(sample,node,row,logical,exact,false);
      for (int axis=0;axis<3;++axis) {
        auto x=read(a.x[axis],t);
        auto delta=role==self ? read(a.change[axis],t) :
                   minus(role==local ? read(a.mean[axis],parent) : read(a.centre[axis],i(field)),x);
        create_local_store(sum[axis],plus(create_local_load(sum[axis]),mul(w,delta)));
      }
    });
    for (int axis=0;axis<3;++axis) {
      auto carry=run.bodies.front()
          ? minus(read(a.trial[axis],parent),read(a.x[axis],parent)) : get_float32(0);
      auto correction=create_div(create_local_load(sum[axis]),divisor);
      auto raw=plus(read(a.x[axis],t),plus(correction,carry));
      write(a.carry[axis],t,carry);
      write(a.target[axis],t,raw);
      write(a.trial[axis],t,field::detail::publish_retained_float(*this,raw));
    }
  }
  template<class F> void affected(int field,F emit) {
    if (a.selective()) when(flag(a.dirty,i(field)),emit);
    else emit();
  }
  // Diagnostic for single-row, weight-five sources only. FastTwoSum
  // on 4*d + d recovers the part missing from fl(5*d).
  V remainder5(V d,V term) {
    return minus(d,minus(term,mul(get_float32(4),d)));
  }
  void add_error(int field,int axis,V error) {
    when(create_cmp_ne(error,get_float32(0)),[&] {
      create_atomic_add(create_global_ptr(a.edit_error[axis],{i(field)}),error);
    });
  }
  void accumulate(const Run &run,V n,V t) {
    // A retiring slot is still live. A fresh slot has no previous share.
    auto remove=create_cmp_eq(arg(1),i(remove_mode));
    auto init=create_cmp_eq(arg(1),i(2));
    Vec movement;
    for (int axis=0;axis<3;++axis) {
      auto x=read(a.x[axis],t),y=read(a.trial[axis],t);
      movement[axis]=create_select(remove,minus(get_float32(0),x),create_select(init,x,minus(y,x)));
    }
    edges(run,n,i(0),true,[&](const Schema &node,int,int field,V row,V) {
      auto w=f(read(node.weight,row));
      when(arg(4),[&]{create_atomic_add(create_global_ptr(a.hits,{i(field)}),i(1));});
      auto &sum=moments.at(field);
      for (int axis=0;axis<3;++axis) {
        auto term=mul(w,movement[axis]);
        create_local_store(sum[axis],plus(create_local_load(sum[axis]),term));
        if (a.probe!=Arena::Probe::none) {
          auto error=remainder5(movement[axis],term);
          if (a.probe==Arena::Probe::difference) {
            // TwoSum(y,-x) separates subtraction loss from product loss.
            auto y=read(a.trial[axis],t);
            auto neg=minus(get_float32(0),read(a.x[axis],t));
            auto b=minus(movement[axis],y);
            auto rest=plus(minus(y,minus(movement[axis],b)),minus(neg,b));
            error=plus(error,mul(w,rest));
          }
          add_error(field,axis,error);
        }
      }
    });
  }
  void contribute(const Run &run,V n,V t,V sample) {
    edges(run,n,sample,true,[&](const Schema &node,int,int field,V row,V logical) {
      affected(field,[&] {
        auto exact=read(node.weight,row),w=f(exact),key=i(field);
        record(sample,node,row,logical,exact,true);
        when(arg(4),[&]{create_atomic_add(create_global_ptr(a.hits,{key}),i(1));});
        auto &sum=moments.at(field);
        for (int axis=0;axis<3;++axis) {
          auto x=read(a.rebuild() ? a.x[axis] : a.trial[axis],t);
          auto term=mul(w,x);
          create_local_store(sum[axis],plus(create_local_load(sum[axis]),term));
          if (a.probe==Arena::Probe::products) add_error(field,axis,remainder5(x,term));
        }
      });
    });
  }

  // Each local link carries that child's entire mass in this exposure.
  // The organizer owns those links in ordinal order. Other insertions
  // can interrupt a contiguous run, so split it during generation.
  void local_packet(const Run &run,V n,V base,V init) {
    auto &p=recipe.parts[run.bodies.front()];
    auto t=plus(base,offset(run,n,[](int j){return j;}));
    auto first=offset(run,n,[&](int j){return recipe.parts[j].start;});
    auto root=plan.sites[p.begin];
    require(root.row==0 && recipe.edges[p.begin].weight==p.mass,"organizer root");
    auto total=f(read(root.tree->weight,i(0)));
    auto coordinates=[&](V child) {
      std::array<V,9> values;
      for (int axis=0;axis<3;++axis) {
        auto at=plus(base,child);
        auto trial=read(a.trial[axis],at);
        values[axis]=trial;
        values[axis+3]=minus(read(a.x[axis],at),read(a.x[axis],t));
        values[axis+6]=minus(trial,read(a.trial[axis],t));
      }
      return values;
    };
    auto anchor=coordinates(first);
    std::array<AllocaStmt *,9> sums;
    for (auto &sum:sums) sum=accumulator();
    auto link=[&](int k) {
      auto site=plan.sites[plan.local_edge[p.start+k]];
      for (int j:run.bodies) {
        auto &other=plan.sites[plan.local_edge[recipe.parts[j].start+k]];
        require(other.tree==root.tree && other.row==site.row,"child mass owner");
      }
      return site.row;
    };
    for (int k=0;k<p.width;) {
      int start=link(k),end=k+1;
      while (end<p.width && link(end)==start+end-k) ++end;
      ++plan.means;
      loop(i(k),i(end),[&](V index) {
        auto child=plus(first,index);
        auto w=f(read(root.tree->weight,plus(i(start-k),index)));
        auto values=coordinates(child);
        for (int n=0;n<9;++n)
          create_local_store(sums[n],plus(create_local_load(sums[n]),
                                          mul(w,minus(values[n],anchor[n]))));
      });
      k=end;
    }
    auto mean=[&](int n) {
      return plus(anchor[n],create_div(create_local_load(sums[n]),total));
    };
    V changed=i(0);
    for (int axis=0;axis<3;++axis) {
      auto next=mean(axis);
      if (a.selective())
        changed=create_logical_or(changed,create_cmp_ne(next,read(a.mean[axis],t)));
      write(a.mean[axis],t,next);
      when(create_cmp_eq(init,i(0)),[&] {
        auto delta=minus(mean(axis+6),mean(axis+3));
        if (a.selective()) when(create_cmp_ne(delta,read(a.change[axis],t)),[&] {
          mark(a.pending,t,history);
        });
        write(a.change[axis],t,delta);
      });
    }
    if (a.selective()) when(changed,[&] {
      loop(i(0),i(p.width),[&](V j){mark(a.pending,plus(base,plus(first,j)),neighbour_mean);});
    });
  }

  // Each compact member owns a disjoint audit row. Record the very
  // operands supplied to shared adds. Retained mode skips zero vectors.
  void publish(V k,V lane) {
    int rank=0;
    for (auto &entry:moments) {
      int field=entry.first;
      auto &sum=entry.second;
      auto emit=[&] {
        if (a.retained()) {
          create_atomic_or(create_global_ptr(a.dirty,{i(field)}),i(1));
          when(create_cmp_eq(arg(4),i(1)),[&] {
            create_atomic_add(create_global_ptr(a.init_vectors,{i(field)}),i(1));
          });
        }
        Vec xyz;
        for (int axis=0;axis<3;++axis) {
          xyz[axis]=create_local_load(sum[axis]);
          if (a.corrected) corrected_add(field,axis,xyz[axis],true);
          else create_atomic_add(create_global_ptr(a.moment[axis],{i(field)}),xyz[axis]);
        }
        when(create_cmp_eq(arg(4),i(2)),[&] {
          auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
          auto pair=at(minus(k,arg(2)),int(moments.size()),rank);
          auto start=at(pair,pair_words,4*int(recipe.edges.size())+recipe.size());
          auto ptr=[&](int col){return create_external_ptr(buf,{plus(start,i(col))});};
          auto count=ptr(0);
          create_global_store(count,plus(create_global_load(count),get_uint64(1)));
          create_global_store(ptr(1),plus(get_uint64(Count(field)<<32),create_cast(lane,PrimitiveType::u64)));
          for (int axis=0;axis<3;++axis)
            create_global_store(ptr(2+axis),create_cast(create_bit_cast(xyz[axis],PrimitiveType::u32),
                                                       PrimitiveType::u64));
        });
      };
      if (a.retained()) {
        V nonzero=i(0);
        for (auto *v:sum)
          nonzero=create_logical_or(nonzero,create_cmp_ne(create_local_load(v),get_float32(0)));
        when(nonzero,emit);
      } else affected(field,emit);
      ++rank;
    }
  }

  void advance(V k,V lane,V sample) {
    auto base=read(a.base,lane);
    auto init=create_cmp_eq(arg(1),i(2));
    for (auto &credit:credits)
      moments.emplace(credit.first,std::array{accumulator(),accumulator(),accumulator()});
    for (auto &run:plan.runs)
      loop(i(0),i(int(run.bodies.size())),[&](V n){body(run,n,base,init,sample);});
    publish(k,lane);
    for (auto &run:plan.runs) if (recipe.parts[run.bodies.front()].width)
      loop(i(0),i(int(run.bodies.size())),[&](V n){local_packet(run,n,base,init);});
    loop(i(0),i(recipe.size()),[&](V j) {
      auto t=plus(base,j);
      for (int axis=0;axis<3;++axis) write(a.x[axis],t,read(a.trial[axis],t));
    });
  }
#include "delta_walk.inc"
  Code compile(int pin) {
    V end=arg(3);
    if (a.retained()) {
      // Lower a device-computed range bound, including zero. A field
      // in a recipe has receivers in every copy of that recipe.
      std::set<int> keys;
      for (auto &e:recipe.edges) if (e.role==source || e.role==context) keys.insert(e.field);
      plan.receiver_keys=int(keys.size());
      auto limit=create_local_var(PrimitiveType::i32);
      create_local_store(limit,end);
      when(create_cmp_eq(arg(1),i(3)),[&] {
        auto length=read(a.length,counter(i(pin),bank(i(pin),i(0))));
        create_local_store(limit,plus(arg(2),length));
      });
      when(create_cmp_eq(arg(1),i(wake_mode)),[&] {
        create_local_store(limit,create_select(any(a.changed,keys),end,arg(2)));
      });
      if (a.rebuild()) when(create_cmp_eq(arg(1),i(gather_mode)),[&] {
        std::set<int> sources;
        for (auto &credit:credits) sources.insert(credit.first);
        create_local_store(limit,create_select(any(a.dirty,sources),end,arg(2)));
      });
      end=create_local_load(limit);
    }
    loop(arg(2),end,[&](V k) {
      auto branch=create_if(create_cmp_lt(arg(1),i(2)));
      {
        auto yes=get_if_guard(branch,true);
        transfer(k);
      }
      {
        auto no=get_if_guard(branch,false);
        // Only the checked advances sample constituent reads.
        auto sample=create_logical_and(create_cmp_eq(arg(1),i(trace_mode)),create_cmp_eq(k,arg(2)));
        if (a.rebuild()) {
          auto branch=create_if(create_cmp_eq(arg(1),i(gather_mode)));
          {
            auto yes=get_if_guard(branch,true);
            auto lane=read(a.members,k);
            gather(k,lane,read(a.base,lane));
          }
          moments.clear();
          {
            auto other=get_if_guard(branch,false);
            retained(k,i(pin));
          }
        } else if (a.retained()) retained(k,i(pin));
        else if (a.selective()) selective(k,read(a.members,k));
        else advance(k,read(a.members,k),sample);
      }
    });
    return build("compose_walk_"+std::to_string(pin),
                 {Param::array(PrimitiveType::u64),integer(),integer(),integer(),integer()});
  }
};

struct Definition {
  engine::SNodeTreeOwner tree;
  Recipe recipe;
  Code walk;
  const CompiledKernelData *data{};
  int handle{-1},group_tests{},wake_tests{},receiver_keys{};
  Count launches{};
  std::unique_ptr<Schema> schema;
  std::vector<int> children;
  // One exact credit per destination. The generator also uses the keys.
  std::vector<std::pair<int,Count>> credits;
  // The detached oracle tracks an expected (tree, row) per operand.
  // It is never supplied to a walk. The native trace writes one copy.
  std::vector<Count> expected;
  std::vector<Count> audit;
  std::size_t trace_size() const { return 4*expected.size()+recipe.size(); }

  std::vector<Binding> bindings;
  std::vector<int> ranks;

  // Resolve the insertion chain once, independently of the expected
  // trace. The emitted kernel has neither a tree selector nor ranks.
  Site resolve_site(const std::vector<std::unique_ptr<Definition>> &defs,int j,int rank) const {
    auto &b=bindings[j];
    auto begin=ranks.begin()+b.first,end=ranks.begin()+b.last;
    auto it=std::lower_bound(begin,end,rank);
    if (it!=end && *it==rank) return {schema.get(),int(it-ranks.begin())};
    require(b.child>=0,"missing operand");
    return defs[b.child]->resolve_site(defs,b.row,rank-int(it-begin));
  }

  Patch difference(const std::vector<std::unique_ptr<Definition>> &defs,int id) {
    Patch patch;
    std::vector<int> branch(recipe.size()),next(children.size());
    for (int j=0;j<recipe.size();++j) {
      auto &p=recipe.parts[j];
      Binding b{-1,0,int(ranks.size()),0};
      const Definition *inner=nullptr;
      int k=0,end=0;
      if (j) {
        // In breadth-first order the subsequence below one direct
        // ordinal has that constituent's original breadth-first order.
        int ordinal=branch[j]=p.parent ? branch[p.parent] : j-1;
        inner=defs.at(children.at(ordinal)).get();
        b.child=children[ordinal];
        b.row=next[ordinal]++;
        auto &part=inner->recipe.parts.at(b.row);
        require(part.mass==p.mass && part.width==p.width,"wrong constituent binding");
        k=part.begin;
        end=part.end;
      }
      for (int n=p.begin;n<p.end;++n) {
        auto &edge=recipe.edges[n];
        if (k<end) {
          auto &prior=inner->recipe.edges[k];
          if (prior.role==edge.role && prior.field==edge.field && prior.weight==edge.weight) {
            expected.push_back(inner->expected[k++]);
            continue;
          }
        }
        int slot=int(patch.additions.size());
        expected.push_back((Count(id)<<32)+slot);
        if (edge.role==source) ++patch.sources;
        ranks.push_back(n-p.begin);
        patch.additions.push_back(edge);
      }
      require(k==end,"parent removed or reordered inherited responses");
      b.last=int(patch.additions.size());
      bindings.push_back(b);
    }
    for (int n=0;n<int(children.size());++n)
      require(next[n]==defs[children[n]]->recipe.size(),"missing constituent position");
    return patch;
  }

  // Compare the nested native trace to the child's measured standalone
  // trace. Skip only operands actually read from this new tree. Repeated
  // uses have independent cursors, including when their pins are equal.
  std::vector<Count> standalone;
  void check_paths(const std::vector<Count> &actual,
                   const std::vector<std::unique_ptr<Definition>> &defs) {
    std::vector<int> ordinal(recipe.size()),cursor(children.size());
    for (int j=1;j<recipe.size();++j) {
      const auto &p=recipe.parts[j];
      int use=ordinal[j]=p.parent ? ordinal[p.parent] : j-1;
      auto &original=*defs.at(children.at(use));
      for (int k=p.begin;k<p.end;++k) {
        auto owner=int(actual[k]>>32);
        if (owner!=schema->id) {
          require(actual[k]==original.standalone.at(cursor[use]++),"nested operand changed");
        } else if (standalone.empty() && !original.children.empty()) {
          auto &e=recipe.edges[k];
          std::cout<<"extra tree="<<schema->id<<" ordinal="<<use<<" body="<<j
                   <<" parent="<<p.parent<<" role="<<e.role<<" field="<<e.field
                   <<" weight="<<e.weight<<'\n';
        }
      }
    }
    for (int use=0;use<int(children.size());++use) {
      auto &original=*defs[children[use]];
      require(cursor[use]==int(original.standalone.size()),"short constituent trace");
      if (standalone.empty() && !original.children.empty())
        std::cout<<"use tree="<<schema->id<<" ordinal="<<use<<" child="<<original.schema->id
                 <<" matched="<<cursor[use]<<'\n';
    }
  }

  void trace(engine::Runtime &r,int first,int end,bool init,
             const std::vector<std::unique_ptr<Definition>> &defs,bool gather=false,bool retain=false) {
    auto words=trace_size()+pair_words*credits.size()*(end-first);
    require(words<=INT_MAX,"pair audit indexing");
    audit.assign(trace_size(),UINT64_MAX);
    audit.resize(words,0);
    Ndarray buffer(&r.program(),PrimitiveType::u64,{int(audit.size())});
    auto bytes=audit.size()*sizeof(Count);
    engine::upload(buffer,audit.data(),bytes);
    call(r,buffer,retain ? 3 : gather ? gather_mode : init ? 2 : trace_mode,first,end,2);
    r.synchronize();
    engine::readback(buffer,audit.data(),bytes);
    if (init || gather || retain) return;
    std::vector<Count> actual(expected.size());
    for (std::size_t k=0;k<actual.size();++k) {
      auto &e=recipe.edges[k];
      actual[k]=audit[4*k];
      require(audit[4*k+1]==e.weight &&
              audit[4*k+2]==(e.role==source ? expected[k] : UINT64_MAX) &&
              audit[4*k+3]==(e.role==source ? e.weight : UINT64_MAX),"wrong native share or contributor");
    }
    if (standalone.empty()) std::cout<<"divisors tree="<<schema->id<<" values=";
    for (int j=0;j<recipe.size();++j) {
      auto &p=recipe.parts[j];
      Wide total=0;
      for (int k=p.begin;k<p.end;++k) total+=recipe.edges[k].weight;
      require(audit[4*expected.size()+j]==bits(float(total)),"wrong compiled divisor");
      if (standalone.empty()) std::cout<<float(total)<<",";
    }
    if (standalone.empty()) std::cout<<'\n';
    require(actual==expected,"wrong native operand provenance");
    check_paths(actual,defs);
    if (!standalone.empty()) return;
    standalone=actual;
    std::map<int,int> reads;
    for (auto value:actual) ++reads[int(value>>32)];
    std::cout<<"trace tree="<<schema->id<<" rows="<<actual.size()<<" reads=";
    for (auto &[tree,count]:reads) std::cout<<tree<<"/"<<count<<",";
    std::cout<<" tokens=";
    for (auto value:actual) std::cout<<(value>>32)<<"/"<<std::uint32_t(value)<<",";
    std::cout<<"\nloads tree="<<schema->id<<" sources="<<recipe.sources<<" tokens=";
    for (std::size_t k=0;k<actual.size();++k) {
      auto value=audit[4*k+2];
      if (value!=UINT64_MAX)
        std::cout<<k<<"/"<<(value>>32)<<"/"<<std::uint32_t(value)<<"/"<<audit[4*k+3]<<",";
    }
    std::cout<<std::endl;
  }

  void call(engine::Runtime &r,Ndarray &buf,int mode,int first,int end,int audit) {
    auto before=events();
    auto ctx=walk.make_context();
    ctx.set_arg_ndarray({0},buf);
    ctx.set_arg_int({1},mode);
    ctx.set_arg_int({2},first);
    ctx.set_arg_int({3},end);
    ctx.set_arg_int({4},audit);
    walk.launch(ctx);
    auto after=events();
    require(after.program==&r.program() && after.code==data && after.launch==before.launch+1 &&
            after.compile==before.compile,"wrong Program or recompiled walk");
    int current=data->get_handle().value().get_launch_id();
    if (!launches) handle=current;
    require(handle==current,"launch registration changed");
    ++launches;
  }
  void install(engine::Runtime &r,const Patch &patch) {
    std::vector<Count> words;
    auto push=[&](int v){words.push_back(Count(v));};
    for (auto &e:patch.additions) {
      push(e.role); push(e.field); words.push_back(e.weight);
    }
    Ndarray buffer(&r.program(),PrimitiveType::u64,{int(words.size())});
    auto bytes=words.size()*sizeof(Count);
    engine::upload(buffer,words.data(),bytes);
    int n=int(patch.additions.size());
    call(r,buffer,0,0,n,false);
    r.synchronize();
    std::vector<Count> actual(words.size());
    engine::upload(buffer,actual.data(),bytes);
    call(r,buffer,1,0,n,false);
    r.synchronize();
    engine::readback(buffer,actual.data(),bytes);
    require(actual==words,"SNode definition changed order, share or role");
  }
};

// Allocate exact contiguous breadth-first spans. Fragmentation can
// refuse a batch. Plan on a detached copy before changing any claims.
struct Occupant { Count id{}; int pin{-1},base{}; };
struct Frame {
  std::vector<Count> ids;
  std::vector<float> data;
};
struct StudyOwner {
  engine::Runtime &r;
  Program *program;
  Arena &a;
  Meter meter;
  int capacity,budget,field_budget;
  Directory directory;
  Code edit,finish,observe;
  Ndarray edits,poses,tags;
  std::vector<std::unique_ptr<Definition>> defs;
  std::vector<Occupant> slots;
  std::map<int,int> vacant;
  Keys keys;
  std::vector<Wide> masses;
  std::map<int,Wide> touched;
  Input catalog;
  Count serial{Count(1)<<40};
  int active{},bodies{};
  const Count initial_compiles=events().compile;
  static constexpr int helpers=4;

  StudyOwner(engine::Runtime &r,Arena &a,int lanes,int budget,int fields)
      :r(r),program(&r.program()),a(a),meter(r),capacity(lanes),budget(budget),
       field_budget(fields),directory(r,program->compile_config().llvm_snode_tree_capacity),
       edits(program,PrimitiveType::u64,{std::max(5*lanes,fields)}),
       poses(program,PrimitiveType::f32,{a.retained() ? (4+a.rebuild())*lanes+20*budget+15*fields+2*a.loss_probe :
             a.selective() ? 2*lanes+20*budget+8*fields : lanes+18*budget+6*fields}),
       tags(program,PrimitiveType::u64,{lanes}),slots(lanes),vacant{{0,budget}} {
    directory.count.clear();
    directory.start.resize(1);
    auto &b=catalog.bundle;
    b.ref={pin(1),pin(2)};
    b.owner=b.creator=pin(3);
    b.recipe_version=3;
    auto start=events();
    double ms=milliseconds([&]{
      directory.compact=Writer(r,a).compact();
      edit=Writer(r,a).edit();
      finish=Writer(r,a).finish();
      observe=Writer(r,a).observer();
    });
    require(events().compile-start.compile==helpers,"helper compilation events");
    std::cout<<"helpers count="<<helpers<<" build_ms="<<ms<<" ids="<<r.issued_snode_ids()
             <<" tree_cap="<<program->compile_config().llvm_snode_tree_capacity
             <<" id_cap="<<program->compile_config().llvm_snode_capacity<<std::endl;
  }

  warm::Tool &tool(Input &in,Count mass) {
    auto &b=in.bundle;
    int n=int(b.tools.size());
    auto key=letter_fixture::object(letter_fixture::floor_address(3100+n));
    b.tools.push_back({{key,pin(100+n)},pin(4),"live-comparison",{},mass,{},{},b.owner});
    return b.tools.back();
  }

  void identity() {
    auto c=meter.impl.compiler_ownership_counts(SIZE_MAX);
    require(&r.program()==program && int(defs.size())+1==program->get_snode_tree_size() &&
            c.status==OwnershipCountStatus::Present &&
            c.pending_objects+c.loaded_objects==helpers+defs.size() &&
            events().compile==initial_compiles+helpers+defs.size(),"Program or compiler inventory");
    std::set<int> handles;
    for (auto &p:defs) {
      auto &d=*p;
      require(program->get_snode_root(d.tree.node->id())==d.tree.node->root() &&
              Access::code(d.walk)==d.data && d.data->get_handle()->get_launch_id()==d.handle &&
              handles.insert(d.handle).second,"lost definition or compiled object");
    }
  }
  // A normalized supply, including prior pins and dependencies. A
  // failed resource check consumes neither a tree nor a definition ID.
  bool define(const std::vector<int> &children,Count leaf=0,std::vector<int> groups={}) {
    int n=int(defs.size());
    const auto &limits=program->compile_config();
    int issued=r.issued_snode_ids();
    if (issued>limits.llvm_snode_capacity-Schema::nodes ||
        program->get_snode_tree_size()>=limits.llvm_snode_tree_capacity) return false;
    int width=1;
    for (int k:children) {
      require(k>=0 && k<n,"unknown dependency");
      if (defs[k]->recipe.size()>budget-width) return false;
      width+=defs[k]->recipe.size();
    }
    Input next;
    Recipe recipe;
    Keys fields;
    double bind=milliseconds([&] {
      next=catalog;
      fields=keys;
      auto &t=tool(next,leaf);
      for (int k:children) {
        auto &part=next.bundle.tools.at(k+2);
        require(*part.mass<=Count(INT64_MAX)-*t.mass,"recipe mass overflow");
        *t.mass+=*part.mass;
        t.parents.push_back({part.ref,unsigned(t.parents.size()),{},*part.mass});
      }
      for (int k:groups) t.member_of.push_back(next.bundle.tools.at(k).ref);
      recipe=lower(next,fields,budget);
    });
    if (int(fields.size())>field_budget || (a.retained() && n>=field_budget)) return false;
    auto d=std::make_unique<Definition>();
    d->recipe=std::move(recipe);
    d->children=children;
    auto &tree=d->tree;
    Patch patch;
    Plan plan(d->recipe);
    std::set<int> dependencies;
    // No tree is retired within a study. Check the actual ID below.
    int id=program->get_snode_tree_size();
    double route=milliseconds([&] {
      patch=d->difference(defs,id);
    });
    tree.program=program;
    auto prior=events();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    d->schema=std::make_unique<Schema>(*root,patch);
    double setup=milliseconds([&] {
      tree.node=program->add_snode_tree(std::move(root),false);
      r.synchronize();
    });
    require(tree.node->id()==id,"unexpected tree allocation order");
    d->schema->id=id;
    route+=milliseconds([&] {
      for (int j=0;j<d->recipe.size();++j) {
        auto &p=d->recipe.parts[j];
        for (int k=p.begin;k<p.end;++k) {
          auto site=d->resolve_site(defs,j,k-p.begin);
          plan.sites.push_back(site);
          dependencies.insert(site.tree->id);
        }
      }
      plan.schedule();
      std::map<int,Wide> credit;
      for (auto &e:d->recipe.edges) if (e.role==source) credit[e.field]+=e.weight;
      for (auto [field,total]:credit) {
        require(total<=d->recipe.parts.front().mass,"duplicate field credit");
        d->credits.emplace_back(field,Count(total));
      }
    });
    auto before=events();
    require(r.issued_snode_ids()==issued+Schema::nodes && before.layouts==prior.layouts+1 &&
            before.compile==prior.compile,"unexpected tree or compilation");
    double build=milliseconds([&] {
      d->walk=Walk(r,a,*d->schema,plan,d->credits).compile(n);
      d->data=Access::code(d->walk);
      d->receiver_keys=plan.receiver_keys;
      d->wake_tests=plan.wake_tests;
      d->group_tests=plan.group_tests;
    });
    auto compiled=events();
    std::ostringstream encoded;
    require(d->data->dump(encoded)==CompiledKernelData::Err::kNoError && encoded.good(),
            "compiled traversal size");
    bool loaded=d->data->get_handle().has_value();
    double install=milliseconds([&]{d->install(r,patch);});
    auto ready=events();
    require(compiled.compile==before.compile+1 && ready.compile==compiled.compile &&
            ready.launch==before.launch+2 && ready.registrations-before.registrations==Count(!loaded),
            "new definition build/registration");
    std::cout<<"define pin="<<n<<" children="<<children.size()<<" parts="<<d->recipe.size()
             <<" rows="<<d->recipe.edges.size()<<" sources="<<d->recipe.sources
             <<" owned="<<patch.additions.size()<<" own_sources="<<patch.sources
             <<" runs="<<plan.runs.size()<<" motion_sites="<<plan.operands
             <<" source_sites="<<plan.contributors<<" mean_runs="<<plan.means
             <<" credits="<<d->credits.size()<<" patterns="<<plan.patterns<<" pieces="<<plan.pieces
             <<" audit_patterns="<<plan.audit_patterns<<" audit_pieces="<<plan.audit_pieces<<" code_bytes="<<encoded.tellp()
             <<" dependencies="<<dependencies.size()-1<<" route_ms="<<route<<" tree="<<tree.node->id()
             <<" bytes="<<tree.node->root()->cell_size_bytes<<" ids="<<r.issued_snode_ids()
             <<" handle="<<d->handle<<" lazy="<<(!loaded)<<" compile="<<ready.compile
             <<" bind_ms="<<bind<<" tree_ms="<<setup<<" build_ms="<<build
             <<" compiler_ms="<<(compiled.compile_us-before.compile_us)/1000.0
             <<" install_ms="<<install<<" install_up="<<ready.up-before.up
             <<" verify_down="<<ready.down-before.down<<std::endl;
    defs.push_back(std::move(d));
    catalog=std::move(next);
    keys=std::move(fields);
    masses.resize(keys.size());
    directory.count.push_back(0);
    directory.start.push_back(0);
    identity();
    return true;
  }

  int seed_mode{};
  void mutate(const std::vector<Count> &batch,bool packets=false,int fixture=0) {
    engine::upload(edits,batch.data(),batch.size()*sizeof(Count));
    auto ctx=edit.make_context();
    ctx.set_arg_ndarray({0},edits);
    ctx.set_arg_int({1},packets || fixture ? 0 : batch.size()/5);
    ctx.set_arg_int({3},fixture ? fixture : seed_mode);
    ctx.set_arg_int({4},fixture ? batch.size()/3 : 0);
    ctx.set_arg_int({2},packets ? batch.size() : 0);
    edit.launch(ctx);
    r.synchronize();
  }
  void adjust(int pin,int copies) {
    for (auto [field,credit]:defs[pin]->credits) {
      auto &mass=masses[field];
      touched.try_emplace(field,mass);
      if (copies>0) mass+=Wide(credit)*copies;
      else {
        require(copies==-1 && mass>=credit,"unbalanced retirement");
        mass-=credit;
      }
    }
  }
  // Coalesce all changes at this edit boundary, including replacements.
  // Retain exact totals on the host. Publish the rounded FP32 value
  // once if and only if the credited total changed.
  int publish_masses() {
    std::vector<Count> batch;
    for (auto [field,old]:touched) {
      if (masses[field]!=old) batch.push_back((Count(field)<<32)|bits(float(masses[field])));
      else if (a.selective()) batch.push_back((Count(field)<<32)|bits(-1.f));
    }
    if (!batch.empty()) mutate(batch,true);
    return int(batch.size());
  }
  bool add(int n,int count) {
    if (n<0 || n>=int(defs.size()) || count<=0 || count>capacity-active ||
        Count(count)>UINT64_MAX-serial) return false;
    int width=defs[n]->recipe.size();
    if (count>(budget-bodies)/width) return false;
    auto plan=vacant;
    std::vector<Count> batch;
    for (int j=0;j<capacity && count;++j) if (!slots[j].id) {
      auto found=plan.begin();
      while (found!=plan.end() && found->second<width) ++found;
      if (found==plan.end()) return false;
      auto [base,length]=*found;
      plan.erase(found);
      if (length>width) plan.emplace(base+width,length-width);
      batch.insert(batch.end(),{serial+1+batch.size()/5,Count(j),Count(base),Count(n),Count(width)});
      --count;
    }
    require(!count,"vacant slot accounting");
    mutate(batch);
    adjust(n,int(batch.size()/5));
    vacant.swap(plan);
    for (std::size_t k=0;k<batch.size();k+=5) {
      int lane=int(batch[k+1]);
      slots[lane]={++serial,n,int(batch[k+2])};
      directory.changed(n,lane,1);
      ++active;
      bodies+=width;
    }
    return true;
  }
  bool current(Ticket h) const {
    if (!h.id || h.address<0 || h.address>=capacity) return false;
    auto &old=slots[h.address];
    return old.pin==h.pin && old.id==h.id;
  }
  bool retire(Ticket h) {
    if (!current(h)) return false;
    if (a.retained() && !a.rebuild()) {
      // The accepted outgoing pose must still be addressable here.
      defs[h.pin]->call(r,edits,remove_mode,h.address,h.address+1,false);
      r.synchronize();
    }
    mutate({0,Count(h.address),0,0,0});
    release_slot(h);
    return true;
  }
  void release_slot(Ticket h) {
    auto &old=slots[h.address];
    int length=defs[h.pin]->recipe.size(),base=old.base;
    adjust(h.pin,-1);
    directory.changed(h.pin,h.address,-1);
    --active;
    bodies-=length;
    auto it=vacant.lower_bound(base);
    if (it!=vacant.end() && base+length==it->first) {
      length+=it->second;
      it=vacant.erase(it);
    }
    if (it!=vacant.begin()) {
      auto prev=std::prev(it);
      if (prev->first+prev->second==base) {
        base=prev->first;
        length+=prev->second;
        vacant.erase(prev);
      }
    }
    vacant.emplace(base,length);
    old={};
  }
  void tick(bool init,bool counters,bool pairs=false) {
    require(!directory.dirty,"stale composition membership");
    for (int n=0;n<int(defs.size());++n) if (directory.count[n]) {
      if (pairs)
        defs[n]->trace(r,directory.start[n],directory.start[n+1],init,defs);
      else
        defs[n]->call(r,edits,init ? 2 : 3,directory.start[n],directory.start[n+1],counters);
    }
    launch(r,finish,{int(keys.size())});
  }
  Frame capture() {
    Frame frame;
    frame.ids.resize(capacity);
    frame.data.resize(capacity+18*budget+6*keys.size()+
                      (a.selective() ? capacity+2*budget+2*keys.size() : 0)+
                      (a.retained() ? (2+a.rebuild())*capacity+7*keys.size()+2*a.loss_probe : 0));
    auto ctx=observe.make_context();
    ctx.set_arg_ndarray({0},poses);
    ctx.set_arg_ndarray({1},tags);
    ctx.set_arg_int({2},capacity);
    ctx.set_arg_int({3},budget);
    ctx.set_arg_int({4},keys.size());
    observe.launch(ctx);
    r.synchronize();
    engine::readback(tags,frame.ids.data(),frame.ids.size()*sizeof(Count));
    engine::readback(poses,frame.data.data(),frame.data.size()*sizeof(float));
    std::vector<bool> seen(capacity);
    for (int n=0;n<int(defs.size());++n)
      for (int j=directory.start[n];j<directory.start[n+1];++j) {
        int lane=int(frame.data[j]);
        require(!seen.at(lane) && slots[lane].pin==n,"duplicate or foreign member");
        seen[lane]=true;
      }
    for (int j=0;j<capacity;++j)
      require(frame.ids[j]==slots[j].id && seen[j]==bool(slots[j].id),"lost live entry");
    return frame;
  }

  const float *cell(const Frame &frame,int index) const {
    return frame.data.data()+capacity+18*index;
  }
  const float *packet(const Frame &frame,int key) const {
    return cell(frame,budget)+6*key;
  }
  void edited(const Frame &before,const Frame &after,int count) const {
    int added=0;
    for (int lane=0;lane<capacity;++lane) if (auto id=after.ids[lane]) {
      auto &h=slots[lane];
      int width=defs[h.pin]->recipe.size();
      auto first=cell(after,h.base);
      if (!before.ids.empty() && before.ids[lane]==id) {
        require(std::equal(first,first+18*width,cell(before,h.base)),"survivor state changed");
        continue;
      }
      ++added;
      for (int j=0;j<width;++j) {
        auto p=first+18*j;
        for (int axis=0;axis<3;++axis)
          require(p[axis]==(lane*(7+axis)+j*(3+axis)+axis)%31-15,"wrong ordinal seed");
        require(std::all_of(p+3,p+18,[](float v){return v==0;}),"inherited motion history");
      }
    }
    require(added==count,"wrong number of new claims");
  }

  // Recompute from observed poses and the independently retained host
  // recipe. Shared sums may arrive in any order. Per-body responses and
  // parent carry have a defined order.
  struct Total {
    Wide mass{};
    int visits{},moved{};
    std::array<double,3> sum{},largest{};
  };
  struct Pair {
    int visits{};
    std::array<double,3> sum{},absolute{};
    void add(const float *x,Count weight) {
      ++visits;
      for (int axis=0;axis<3;++axis) {
        auto term=double(x[axis])*weight;
        sum[axis]+=term;
        absolute[axis]+=std::abs(term);
      }
    }
    int check(const Count *words,int lane,int field) const {
      require(words[0]==1 && words[1]==((Count(field)<<32)|Count(lane)),"wrong publication");
      int cancellations=0;
      for (int axis=0;axis<3;++axis) {
        auto word=std::uint32_t(words[axis+2]);
        float value;
        std::memcpy(&value,&word,sizeof(value));
        auto bound=(visits+2)*std::numeric_limits<float>::epsilon()*absolute[axis];
        require(std::abs(value-sum[axis])<=bound,"occurrence moment");
        if (absolute[axis] && sum[axis]==0 && value==0) ++cancellations;
      }
      return cancellations;
    }
  };
  // Optional activity suffix in diagnostic frames, never read by a walk.
  const float *activity(const Frame &frame) const {
    return frame.data.data()+capacity+18*budget+6*keys.size();
  }
  int pending(const Frame &frame,int t) const { return int(activity(frame)[capacity+2*t]); }
  int proof(const Frame &frame,int t) const { return int(activity(frame)[capacity+2*t+1]); }
  const float *moment(const Frame &frame,int k) const {
    return activity(frame)+capacity+2*budget+2*keys.size()+6*k;
  }
  const float *entries(const Frame &frame,int j) const {
    return moment(frame,int(keys.size()))+keys.size()+2*j;
  }
  bool finished(const Frame &frame,int k) const {
    return !a.selective() || activity(frame)[capacity+2*budget+2*k]!=0;
  }
  bool changed(const Frame &frame,int k) const {
    return activity(frame)[capacity+2*budget+2*k+1]!=0;
  }
  Count initial_vectors(const Frame &old,const Frame &now) const {
    int end=int(keys.size());
    Count count=0;
    for (int k=0;k<end;++k) count+=Count(moment(now,end)[k]-moment(old,end)[k]);
    return count;
  }
  struct Counts {
    Count vectors{},singles{},cancelled_axes{},held_moments{},net_zero{};
    double moment_error{},centre_error{};
  };
  Counts verify(const Frame &old,const Frame &now,bool init,bool pairs) const {
    Counts checked;
    std::vector<Total> totals(keys.size());
    for (int member=0;member<active;++member) {
      int lane=int(now.data[member]);
      auto &h=slots[lane];
      auto &def=*defs[h.pin];
      auto &d=def.recipe;
      // Derive destinations and sums from the original expanded rows,
      // independently of grouped body order and the credit ledger.
      std::map<int,Pair> local_sums;
      for (int j=0;j<d.size();++j) {
        auto &p=d.parts[j];
        auto x=cell(old,h.base+j),y=cell(now,h.base+j);
        auto parent=cell(old,h.base+p.parent);
        XYZ sum{};
        Wide divisor=0;
        for (int k=p.begin;k<p.end;++k) {
          auto &e=d.edges[k];
          if (e.role==source) {
            auto &t=totals[e.field];
            if (a.retained()) {
              bool moved=init ? (a.rebuild() ? touched.count(e.field)!=0 :
                                   previous.ids.empty() || previous.ids[lane]!=h.id) : !std::equal(x,x+3,y);
              if (moved) ++t.moved;
              if (pairs) {
                XYZ delta{};
                for (int axis=0;axis<3;++axis) delta[axis]=y[axis]-x[axis];
                local_sums[e.field].add(delta.data(),e.weight);
              }
            } else if (pairs) local_sums[e.field].add(y,e.weight);
            t.mass+=e.weight;
            ++t.visits;
            for (int axis=0;axis<3;++axis) {
              t.sum[axis]+=double(y[axis])*e.weight;
              t.largest[axis]=std::max(t.largest[axis],std::abs(double(y[axis])));
            }
          }
          if (init) continue;
          divisor+=e.weight;
          for (int axis=0;axis<3;++axis) {
            float delta=e.role==self ? x[15+axis] :
                        (e.role==local ? parent[12+axis] : packet(old,e.field)[axis])-x[axis];
            sum[axis]+=float(e.weight)*delta;
          }
        }
        for (int axis=0;axis<3;++axis) {
          if (init) {
            require(y[axis]==x[axis] && y[15+axis]==x[15+axis],"edit moved survivor");
          } else {
            float carry=j ? cell(now,h.base+p.parent)[axis]-parent[axis] : 0;
            float raw=x[axis]+(sum[axis]/float(divisor)+carry);
            bool ran=!a.selective() || (activity(old)[lane] && (proof(now,h.base+j)&1));
            if ((ran && (y[9+axis]!=carry || y[6+axis]!=raw)) || y[axis]!=coherence::publish(raw))
              throw std::runtime_error("target mismatch entry "+std::to_string(h.id)+
                                       " row "+std::to_string(j)+" axis "+std::to_string(axis));
          }
          if (!p.width) continue;
          auto mean=[&](const Frame &frame,bool relative) {
            auto value=[&](int u) {
              float v=cell(frame,h.base+u)[axis];
              return relative ? v-cell(frame,h.base+j)[axis] : v;
            };
            float anchor=value(p.start),weighted=0;
            for (int k=p.start;k<p.start+p.width;++k)
              weighted+=float(d.parts[k].mass)*(value(k)-anchor);
            return anchor+weighted/float(p.mass);
          };
          require(y[12+axis]==mean(now,false),"local centre");
          if (!init) require(y[15+axis]==mean(now,true)-mean(old,true),"local history");
        }
      }
      if (pairs) {
        require(local_sums.size()==def.credits.size(),"publication width");
        auto index=def.trace_size()+pair_words*local_sums.size()*(member-directory.start[h.pin]);
        for (auto &[field,total]:local_sums) {
          bool sent=finished(now,field);
          if (a.retained()) {
            sent=def.audit.at(index)!=0;
            if (!sent) {
              for (int axis=0;axis<3;++axis)
                require(std::abs(total.sum[axis])<=(total.visits+2)*std::numeric_limits<float>::epsilon()*
                        total.absolute[axis],"lost displacement");
            } else {
              require(finished(now,field) && (def.audit.at(index+2) & 0x7fffffff ||
                      def.audit.at(index+3) & 0x7fffffff || def.audit.at(index+4) & 0x7fffffff),
                      "zero displacement published");
            }
          }
          if (sent) {
            checked.cancelled_axes+=total.check(&def.audit.at(index),lane,field);
            ++checked.vectors;
            checked.singles+=total.visits==1;
          } else require(def.audit.at(index)==0,"published clean field");
          index+=pair_words;
        }
      }
    }
    for (int k=0;k<int(keys.size());++k) {
      auto &t=totals[k];
      auto q=packet(now,k);
      require(t.mass==masses[k] && q[3]==float(t.mass) && (a.retained() ? q[4]==t.moved : !finished(now,k) || q[4]==t.visits),
              "source count or mass mismatch");
      require(q[3]==packet(old,k)[3] && q[5]==packet(old,k)[5],"mass edit during tick");
      bool moment_changed=false;
      for (int axis=0;axis<3;++axis) {
        double expected=t.mass ? t.sum[axis]/t.mass : 0;
        double bound=(t.visits+4)*std::numeric_limits<float>::epsilon()*t.largest[axis];
        if (a.retained()) {
          auto m=moment(now,k),before=moment(old,k);
          if (init && a.rebuild() && !touched.count(k))
            require(bits(before[axis])==bits(m[axis]) && bits(before[axis+3])==bits(m[axis+3]),
                    "unrelated moment changed");
          double exact=double(m[axis])+m[axis+3];
          moment_changed|=before[axis]!=m[axis] || before[axis+3]!=m[axis+3];
          double error=std::abs(exact-t.sum[axis]);
          checked.moment_error=std::max(checked.moment_error,error);
          checked.centre_error=std::max(checked.centre_error,std::abs(q[axis]-expected));
          require(t.mass ? q[axis]==m[axis]/q[3] : !m[axis] && !m[axis+3] && !q[axis],"moment publication");
          require(error<=double(t.mass)*0.0005*(1+std::abs(expected)),"retained moment drift");
        } else require(std::abs(q[axis]-expected)<=bound,"shared centre mismatch");
      }
      if (a.retained() && !init) {
        checked.held_moments+=moment_changed && !changed(now,k);
        checked.net_zero+=finished(now,k) && !moment_changed;
      }
    }
    if (control_isolated && slots[6].id) {
      auto d=cell(now,slots[6].base);
      require(d[0]==-4 && d[1]==3 && d[2]==10,"unrelated control moved");
    }
    if (a.retained() && init) checked.vectors=initial_vectors(old,now);
    return checked;
  }

  bool control_isolated=true;
  Frame previous;
  template<class F> void stage(const std::string &label,int count,F edit_batch) {
    auto before=events();
    double edit_ms=milliseconds(edit_batch);
    auto applied=events();
    int updates=0;
    double mass_ms=milliseconds([&]{updates=publish_masses();});
    auto published=events();
    require(published.up-applied.up==sizeof(Count)*updates &&
            published.launch-applied.launch==Count(updates!=0),"mass edit traffic");
    double index_ms=milliseconds([&]{directory.refresh(r);});
    auto indexed=events();
    auto prior=capture();
    edited(previous,prior,count);
    int changed=0;
    std::cout<<"mass "<<label<<" changes=";
    for (int k=0;k<int(keys.size());++k) {
      auto pos=touched.find(k);
      bool update=pos!=touched.end() && pos->second!=masses[k];
      auto q=packet(prior,k);
      auto old=previous.data.size()>=std::size_t(capacity+18*budget+6*(k+1))
          ? packet(previous,k) : nullptr;
      require(q[3]==float(masses[k]) && q[5]==(old ? old[5] : 0)+int(update),
              "missing or unnecessary field publication");
      if (update) {
        ++changed;
        std::cout<<k<<"/"<<(old ? old[3] : 0)<<"/"<<q[3]<<",";
      }
    }
    require(changed==updates,"wrong field edit count");
    touched.clear();
    std::cout<<'\n';
    previous={};
    double init_ms=milliseconds([&]{tick(true,true);});
    auto state=capture();
    verify(prior,state,true,false);
    prior={};
    // Time the same initialization as #606 with source counters only.
    // Replay on unchanged positions to audit every pair outside timing.
    tick(true,true,true);
    auto replay=capture();
    auto counts=verify(state,replay,true,true);
    state=std::move(replay);
    int f=keys.at(membership(catalog.bundle.tools[0].ref.object));
    auto first=packet(state,f);
    auto g=keys.at(membership(catalog.bundle.tools[1].ref.object));
    auto second=packet(state,g);
    int d=defs[3]->credits.front().first;
    for (int j=0;j<2;++j) {
      tick(false,true,true);
      auto next=capture();
      auto moving=verify(state,next,false,true);
      require(moving.vectors==counts.vectors && moving.singles==counts.singles,"publication drift");
      if (!j) {
        std::cout<<"stage "<<label<<" live="<<active<<" bodies="<<bodies
                 <<" fields="<<keys.size()<<" F_visits="<<first[4]<<" F_mass="<<first[3]
                 <<" G_visits="<<second[4]<<" G_mass="<<second[3]
                 <<" D_mass="<<packet(state,d)[3]<<" D_writes="<<packet(state,d)[5]
                 <<" F_writes="<<first[5]<<" G_writes="<<second[5]
                 <<" F_x="<<first[0]<<" A_x="<<cell(state,slots[0].base)[0]
                 <<" next_A="<<cell(next,slots[0].base)[0];
        if (slots[7].pin==4 && defs[4]->recipe.parts[0].width>=3) {
          int base=slots[7].base;
          std::cout<<" ord0="<<cell(state,base+1)[0]<<" ord2="<<cell(state,base+3)[0]
                   <<" next0="<<cell(next,base+1)[0]<<" next2="<<cell(next,base+3)[0];
        }
      }
      std::cout<<" F_next"<<j<<"="<<packet(next,f)[0];
      state=std::move(next);
    }
    for (auto &d:defs) std::vector<Count>().swap(d->audit);
    std::cout<<" vectors="<<counts.vectors<<" scalars="<<3*counts.vectors
             <<" singles="<<counts.singles<<" init_cancelled_axes="<<counts.cancelled_axes;
    int sources=0,rows=0,walks=0;
    for (int k=0;k<int(keys.size());++k) sources+=int(packet(state,k)[4]);
    for (int n=0;n<int(defs.size());++n) {
      rows+=directory.count[n]*int(defs[n]->recipe.edges.size());
      walks+=directory.count[n]>0;
    }
    std::vector<float> writes;
    for (int k=0;k<int(keys.size());++k) writes.push_back(packet(state,k)[5]);
    state={};
    auto sample=meter.sample();
    auto start=events();
    std::array<double,3> times;
    for (double &t:times)
      t=milliseconds([&]{for (int j=0;j<5;++j) tick(false,false);})/5;
    auto end=events();
    auto final=meter.sample();
    std::sort(times.begin(),times.end());
    require(end.compile==before.compile && end.registrations==start.registrations &&
            end.launch-start.launch==15*Count(walks+1) && end.sync-start.sync==15 &&
            end.up==start.up && end.down==start.down && sample.compilation==final.compilation &&
            sample.requested==final.requested,"unexpected steady work");
    identity();
    previous=capture();
    for (int k=0;k<int(keys.size());++k) {
      auto q=packet(previous,k);
      require(q[3]==float(masses[k]) && q[5]==writes[k],"mass edit during measured advances");
    }
    std::cout<<" rows="<<rows<<" xyz="<<sources<<" edit_ms="<<edit_ms<<" index_ms="<<index_ms
             <<" edit_up="<<applied.up-before.up<<" mass_ms="<<mass_ms
             <<" mass_updates="<<updates<<" mass_up="<<published.up-applied.up
             <<" index_up="<<indexed.up-published.up
             <<" index_down="<<indexed.down-published.down<<" init_ms="<<init_ms
             <<" tick_ms="<<times[1]<<" launches="<<walks+1
             <<" lazy="<<end.registrations<<" compile="<<end.compile<<" trees="<<final.trees<<" ids="<<final.snodes
             <<" requested="<<final.requested<<" reserved="<<final.pool.reserved_bytes
             <<" handles=";
    for (auto &d:defs) std::cout<<d->handle<<"/"<<d->launches<<",";
    std::cout<<std::endl;
  }
};

int study(engine::Runtime &r,int argc,char **argv) {
  require(argc==8,"compose occurrence-budget body-budget field-budget");
  int lanes=std::stoi(argv[5]),budget=std::stoi(argv[6]);
  require(lanes>7 && lanes<INT_MAX/32 && budget>=lanes && budget<INT_MAX/32,"study sizes");
  int fields=std::stoi(argv[7]);
  require(fields>0 && fields<INT_MAX/32,"field budget");
  require(r.program().compile_config().llvm_snode_capacity>=36 &&
          r.program().compile_config().llvm_snode_tree_capacity>0,"insufficient arena capacity");
  profiling=true;
  engine::SNodeTreeOwner tree;
  tree.program=&r.program();
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  Arena arena(*root,lanes,budget,fields);
  double setup=milliseconds([&] {
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    r.synchronize();
  });
  std::cout<<"arena cuda="<<r.on_cuda()<<" workers="<<r.cpu_threads()<<" lanes="<<lanes
           <<" budget="<<budget<<" fields="<<fields<<" root="<<tree.node->root()->cell_size_bytes
           <<" tree_ms="<<setup<<std::endl;
  StudyOwner owner(r,arena,lanes,budget,fields);
  engine::SNodeTreeOwner::Drain drain(tree);
  owner.tool(owner.catalog,1);
  owner.tool(owner.catalog,1);
  require(owner.define({},2,{0}) && owner.define({},3,{0,1}) && owner.define({},1,{1})
          && owner.define({},5),"leaf definition");
  owner.stage("start",7,[&] {
    require(owner.add(0,2) && owner.add(1,2) && owner.add(2,2) && owner.add(3,1),"admission");
  });

  // Read only after the preceding stage has advanced. No roster or
  // maximum arity is passed to tree construction at startup.
  int copies;
  while (std::cin>>copies) {
    int group,length;
    require(bool(std::cin>>group>>length) && group>=-1 && group<int(owner.catalog.bundle.tools.size()) &&
            length>0 && length<=budget && copies>0,"construction header");
    std::vector<int> parts(length);
    for (int &k:parts) require(bool(std::cin>>k),"missing constituent");
    int n=int(owner.defs.size());
    auto before=events();
    if (!owner.define(parts,0,group<0 ? std::vector<int>{} : std::vector<int>{group})) {
      auto after=events();
      require(before.compile==after.compile && before.layouts==after.layouts,"late refusal");
      auto unchanged=owner.capture();
      require(unchanged.ids==owner.previous.ids && unchanged.data==owner.previous.data,
              "refusal changed live state");
      owner.identity();
      std::cout<<"definition refused pin="<<n<<" ids="<<r.issued_snode_ids()<<std::endl;
      break;
    }
    if (std::find(parts.begin(),parts.end(),3)!=parts.end()) owner.control_isolated=false;
    owner.stage("pin"+std::to_string(n),copies,[&] {
      require(owner.add(n,copies),"late admission");
    });
  }
  require(owner.defs.size()>4 && owner.active<lanes,"need late input and space for fill");
  int remaining=lanes-owner.active;
  auto refuse=[&](int n,int count) {
    auto serial=owner.serial;
    auto before=events();
    require(!owner.add(n,count) && owner.serial==serial && owner.touched.empty() &&
            events().launch==before.launch && !owner.directory.dirty,"partial admission");
    auto now=owner.capture();
    require(now.ids==owner.previous.ids && now.data==owner.previous.data,"changed on refusal");
  };
  int newest=int(owner.defs.size())-1;
  if (remaining>(budget-owner.bodies)/owner.defs[newest]->recipe.size()) {
    refuse(newest,remaining);
    std::cout<<"body refusal count="<<remaining<<std::endl;
  }
  owner.stage("full",remaining,[&]{require(owner.add(0,remaining),"fill");});
  refuse(1,1);
  int lane=7;
  auto old=owner.slots[lane];
  Ticket stale{old.id,lane,old.pin};
  owner.stage("recycle",1,[&] {
    require(owner.retire(stale) && owner.add(1,1) && !owner.retire(stale) &&
            owner.slots[lane].pin==1 && owner.slots[lane].base==old.base,"reuse");
  });
  auto replacement=owner.slots[lane];
  owner.stage("reverse",1,[&] {
    require(owner.retire({replacement.id,lane,1}) && owner.add(old.pin,1) &&
            !owner.retire(stale) && owner.slots[lane].base==old.base,"reverse");
  });
  std::cout<<"full refusal lane="<<lane<<" body="<<old.base<<" ids="<<old.id<<"/"
           <<replacement.id<<"/"<<owner.slots[lane].id<<" stale=refused"<<std::endl;
  // D is the sole contributor to its definition field in these controls.
  if (owner.control_isolated) {
    auto prior=owner.slots[6];
    int field=owner.defs[3]->credits.front().first;
    owner.stage("empty",0,[&] {
      require(owner.retire({prior.id,6,3}),"last exit");
    });
    auto centre=owner.packet(owner.previous,field);
    require(owner.masses[field]==0 && !centre[0] && !centre[1] && !centre[2],"empty field");
    owner.stage("return",1,[&] {
      require(owner.add(3,1) && owner.slots[6].id!=prior.id,"first reentry");
    });
    require(owner.masses[field]==5,"missing field after return");
  }
  return 0;
}

#include "delta_study.inc"
} // namespace composition
