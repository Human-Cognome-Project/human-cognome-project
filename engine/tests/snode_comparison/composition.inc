// Interactive Phase 4 probe. Supply each new Warm construction after
// the previous population has advanced. One Runtime for the whole input.
namespace composition {
using Access=engine::testing::CompiledKernelAccess;
using Keys=std::map<std::string,int>;
constexpr int self=0,local=1,source=2,context=3;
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
// One binding per exposed position, in #603 breadth-first pose order.
// Each points into the immediate constituent's original tree. first/last
// and from/to select only this layer's extra operands and contributors.
struct BindingRow {
  int tree,row,first,last,from,to;
};
struct Insertion { int rank; Edge value; };
struct Patch {
  std::vector<BindingRow> bindings;
  std::vector<Insertion> additions;
  std::vector<int> sources;
};
struct Schema {
  int id{};
  SNode *parent,*start,*begin,*end;
  SNode *tree,*row,*first,*last,*from,*to;
  SNode *rank,*role,*field,*weight,*edge;
  Schema(SNode &root,const Patch &patch) {
    auto &p=root.dense(Axis(0),int(patch.bindings.size()));
    parent=number(p); start=number(p);
    begin=number(p); end=number(p);
    tree=number(p); row=number(p); first=number(p); last=number(p);
    from=number(p); to=number(p);
    auto &e=root.dense(Axis(0),int(patch.additions.size()));
    rank=number(e); role=number(e); field=number(e); weight=place(e,PrimitiveType::u64);
    auto &c=root.dense(Axis(0),int(patch.sources.size()));
    edge=number(c);
  }
  static constexpr int nodes=19; // root, three dense nodes and 15 leaves
};
using Dependencies=std::map<int,const Schema *,std::greater<int>>;

// Independent total budgets. An address names one live occupation.
// Only that occurrence's actual number of bodies is claimed.
struct Arena {
  SNode *id,*pin,*base,*members;
  Triple x,trial,carry,target,mean,change,centre,moment;
  SNode *hits,*weight,*mass,*visits;
  Arena(SNode &root,int slots,int bodies,int fields) {
    auto &a=root.dense(Axis(0),slots);
    id=place(a,PrimitiveType::u64);
    pin=number(a); base=number(a); members=number(a);
    auto &b=root.dense(Axis(0),bodies);
    x=triple(b); trial=triple(b); carry=triple(b);
    target=triple(b); mean=triple(b); change=triple(b);
    auto &f=root.dense(Axis(0),fields);
    centre=triple(f); moment=triple(f);
    weight=place(f); mass=place(f); visits=number(f); hits=number(f);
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

  Code compact() {
    auto cursor=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    loop(i(0),arg(1),[&](V j) {
      when(create_cmp_ne(read(a.id,j),get_uint64(0)),[&] {
        auto dest=create_atomic_add(create_external_ptr(cursor,{read(a.pin,j)}),i(1));
        write(a.members,dest,j);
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
      write(a.id,lane,id); write(a.base,lane,base); write(a.pin,lane,index(3));
      loop(i(0),index(4),[&](V j) {
        auto t=plus(base,j);
        for (int axis=0;axis<3;++axis) {
          // Distinct ordinal and lane inputs. The unrelated singleton
          // remains at its own centre.
          auto seed=plus(plus(mul(lane,i(7+axis)),mul(j,i(3+axis))),i(axis));
          write(a.x[axis],t,f(minus(create_mod(seed,i(31)),i(15))));
          for (auto v:{a.trial,a.target,a.carry,a.mean,a.change})
            write(v[axis],t,get_float32(0));
        }
      });
    });
    return build("compose_edit",{Param::array(PrimitiveType::u64),integer()});
  }
  Code finish() {
    loop(i(0),arg(0),[&](V k) {
      auto w=read(a.weight,k);
      write(a.mass,k,w);
      write(a.weight,k,get_float32(0));
      for (int axis=0;axis<3;++axis) {
        auto sum=read(a.moment[axis],k);
        write(a.centre[axis],k,create_div(sum,create_select(create_cmp_eq(w,get_float32(0)),
                                                           get_float32(1),w)));
        write(a.moment[axis],k,get_float32(0));
      }
      write(a.visits,k,read(a.hits,k));
      write(a.hits,k,i(0));
    });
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
      for (int axis=0;axis<3;++axis) put(plus(base,at(k,5,axis)),read(a.centre[axis],k));
      put(plus(base,at(k,5,3)),read(a.mass,k));
      put(plus(base,at(k,5,4)),f(read(a.visits,k)));
    });
    return build("compose_observe",{Param::array(PrimitiveType::f32),
          Param::array(PrimitiveType::u64),integer(),integer(),integer()});
  }
};

struct Walk : Writer {
  Schema &s;
  const Dependencies &dependencies;
  Walk(engine::Runtime &r,Arena &a,Schema &s,const Dependencies &deps)
      :Writer(r,a),s(s),dependencies(deps) {}
  // The same program installs its immutable rows and reads them back
  // on the first two launches. This branch stays outside ordinary work.
  void transfer(V j,int parts,int edges,int sources) {
    auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
    auto row=[&](int base,std::initializer_list<SNode *> columns) {
      int k=0;
      for (auto v:columns) {
        auto ptr=create_external_ptr(buf,{plus(i(base),at(j,int(columns.size()),k++))});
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
    };
    when(create_cmp_lt(j,i(parts)),[&]{row(0,{s.parent,s.start,s.begin,s.end,
        s.tree,s.row,s.first,s.last,s.from,s.to});});
    when(create_cmp_lt(j,i(edges)),[&]{row(10*parts,{s.rank,s.role,s.field,s.weight});});
    when(create_cmp_lt(j,i(sources)),[&]{row(10*parts+4*edges,{s.edge});});
  }

  auto accumulator() {
    auto v=create_local_var(PrimitiveType::f32);
    create_local_store(v,get_float32(0));
    return v;
  }
  // SNode operands in Taichi IR name a fixed leaf. Emit one case per
  // distinct reachable tree, in reverse installation order. Every link
  // goes to an older tree, so a descent visits any case at most once.
  auto variable(V value) {
    auto slot=create_local_var(PrimitiveType::i32);
    create_local_store(slot,value);
    return slot;
  }
  template<class F> void descend(V j,F visit) {
    auto tree=variable(i(s.id)),position=variable(j);
    for (auto &entry:dependencies) {
      auto schema=entry.second;
      when(create_cmp_eq(create_local_load(tree),i(schema->id)),[&] {
        auto pos=create_local_load(position);
        create_local_store(tree,read(schema->tree,pos));
        create_local_store(position,read(schema->row,pos));
        visit(*schema,pos,tree);
      });
    }
  }

  // Remove this layer's insertion ranks on the way down. The root
  // owns all its own responses. No expanded operand map is uploaded.
  std::array<V,3> operand(V j,V k,V sample) {
    auto index=variable(minus(k,read(s.begin,j)));
    auto role=variable(i(-1)),field=variable(i(-1));
    auto weight=accumulator();
    descend(j,[&](const Schema &node,V pos,auto tree) {
      auto take=[&](V at) {
        create_local_store(role,read(node.role,at));
        create_local_store(field,read(node.field,at));
        create_local_store(weight,f(read(node.weight,at)));
        create_local_store(tree,i(-1));
        when(sample,[&] {
          auto buf=create_ndarray_arg_load({0},PrimitiveType::u64,1,0);
          auto token=plus(get_uint64(Count(node.id)<<32),create_cast(at,PrimitiveType::u64));
          create_global_store(create_external_ptr(buf,{k}),token);
        });
      };
      auto requested=create_local_load(index);
      auto branch=create_if(create_cmp_eq(pos,i(0)));
      {
        auto root=get_if_guard(branch,true);
        take(requested);
      }
      {
        auto nested=get_if_guard(branch,false);
        loop(read(node.first,pos),read(node.last,pos),[&](V n) {
          auto rank=read(node.rank,n);
          when(create_cmp_lt(rank,requested),[&] {
            create_local_store(index,minus(create_local_load(index),i(1)));
          });
          when(create_cmp_eq(rank,requested),[&]{take(n);});
        });
      }
    });
    return {create_local_load(role),create_local_load(field),create_local_load(weight)};
  }

  void contribute(V base,V j) {
    auto t=plus(base,j);
    descend(j,[&](const Schema &node,V pos,auto) {
      loop(read(node.from,pos),read(node.to,pos),[&](V n) {
        auto edge=read(node.edge,n);
        auto key=read(node.field,edge),w=f(read(node.weight,edge));
        when(arg(4),[&]{create_atomic_add(create_global_ptr(a.hits,{key}),i(1));});
        create_atomic_add(create_global_ptr(a.weight,{key}),w);
        for (int axis=0;axis<3;++axis) {
          auto value=read(a.trial[axis],t);
          create_atomic_add(create_global_ptr(a.moment[axis],{key}),mul(w,value));
        }
      });
    });
  }

  void motion(V base,V j,V sample) {
    auto t=plus(base,j),parent=plus(base,read(s.parent,j));
    auto sum=std::array{accumulator(),accumulator(),accumulator()};
    auto divisor=accumulator();
    loop(read(s.begin,j),read(s.end,j),[&](V k) {
      auto edge=operand(j,k,sample);
      auto role=edge[0],field=edge[1],weight=edge[2];
      create_local_store(divisor,plus(create_local_load(divisor),weight));
      for (int axis=0;axis<3;++axis) {
        auto x=read(a.x[axis],t);
        auto relative=accumulator();
        when(create_cmp_eq(role,i(self)),[&] {
          create_local_store(relative,read(a.change[axis],t));
        });
        when(create_cmp_eq(role,i(local)),[&] {
          create_local_store(relative,minus(read(a.mean[axis],parent),x));
        });
        when(create_cmp_ge(role,i(source)),[&] {
          create_local_store(relative,minus(read(a.centre[axis],field),x));
        });
        create_local_store(sum[axis],plus(create_local_load(sum[axis]),
                                         mul(weight,create_local_load(relative))));
      }
    });
    for (int axis=0;axis<3;++axis) {
      auto d=minus(read(a.trial[axis],parent),read(a.x[axis],parent));
      auto carry=create_select(create_cmp_eq(j,i(0)),get_float32(0),d);
      auto correction=create_div(create_local_load(sum[axis]),create_local_load(divisor));
      auto raw=plus(read(a.x[axis],t),plus(correction,carry));
      write(a.carry[axis],t,carry);
      write(a.target[axis],t,raw);
      write(a.trial[axis],t,field::detail::publish_retained_float(*this,raw));
    }
  }
  // The first operand of a fully exposed definition is its whole
  // definition share. Use that original weight for local means too.
  V mass(V j) {
    auto result=accumulator();
    descend(j,[&](const Schema &node,V pos,auto) {
      when(create_cmp_eq(pos,i(0)),[&] {
        create_local_store(result,f(read(node.weight,i(0))));
      });
    });
    return create_local_load(result);
  }

  // Consecutive breadth-first offsets delimit the ordinal run. The
  // last position is always a leaf. Share one descent per child across
  // XYZ and both relative means before publishing any new pose.
  void local_packet(V base,V j,V init) {
    auto first=read(s.start,j),end=read(s.start,plus(j,i(1)));
    when(create_cmp_lt(first,end),[&] {
      auto t=plus(base,j),total=mass(j);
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
      loop(first,end,[&](V child) {
        auto w=mass(child);
        auto values=coordinates(child);
        for (int n=0;n<9;++n)
          create_local_store(sums[n],plus(create_local_load(sums[n]),
                                          mul(w,minus(values[n],anchor[n]))));
      });
      auto mean=[&](int n) {
        return plus(anchor[n],create_div(create_local_load(sums[n]),total));
      };
      for (int axis=0;axis<3;++axis) {
        write(a.mean[axis],t,mean(axis));
        when(create_cmp_eq(init,i(0)),[&] {
          write(a.change[axis],t,minus(mean(axis+6),mean(axis+3)));
        });
      }
    });
  }

  // One worker owns a complete occurrence. Every shared centre remains
  // readable until all walks finish. Only source rows enter the reducer.
  void advance(V base,int parts,V sample) {
    auto init=create_cmp_eq(arg(1),i(2));
    loop(i(0),i(parts),[&](V j) {
      auto branch=create_if(init);
      {
        auto yes=get_if_guard(branch,true);
        auto t=plus(base,j);
        for (int axis=0;axis<3;++axis) write(a.trial[axis],t,read(a.x[axis],t));
      }
      {
        auto no=get_if_guard(branch,false);
        motion(base,j,sample);
      }
    });
    if (parts>1) loop(i(0),i(parts-1),[&](V j){local_packet(base,j,init);});
    loop(i(0),i(parts),[&](V j) {
      contribute(base,j);
      auto t=plus(base,j);
      for (int axis=0;axis<3;++axis) write(a.x[axis],t,read(a.trial[axis],t));
    });
  }
  Code compile(int pin,int parts,int edges,int sources) {
    loop(arg(2),arg(3),[&](V k) {
      auto branch=create_if(create_cmp_lt(arg(1),i(2)));
      {
        auto yes=get_if_guard(branch,true);
        transfer(k,parts,edges,sources);
      }
      {
        auto no=get_if_guard(branch,false);
        auto sample=create_logical_and(arg(4),create_cmp_eq(k,arg(2)));
        advance(read(a.base,read(a.members,k)),parts,sample);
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
  int handle{-1};
  Count launches{};
  std::unique_ptr<Schema> schema;
  std::vector<int> children;
  // The detached oracle tracks an expected (tree, row) per operand.
  // It is never supplied to a walk. The native trace writes one copy.
  std::vector<Count> expected;

  Patch difference(const std::vector<std::unique_ptr<Definition>> &defs,int id) {
    Patch patch;
    std::vector<int> branch(recipe.size()),next(children.size());
    for (int j=0;j<recipe.size();++j) {
      auto &p=recipe.parts[j];
      BindingRow b{0,0,int(patch.additions.size()),0,int(patch.sources.size()),0};
      const Definition *inner=nullptr;
      int k=0,end=0;
      if (j) {
        // In breadth-first order the subsequence below one direct
        // ordinal has that constituent's original breadth-first order.
        int ordinal=branch[j]=p.parent ? branch[p.parent] : j-1;
        inner=defs.at(children.at(ordinal)).get();
        b.tree=inner->schema->id;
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
        if (edge.role==source) patch.sources.push_back(slot);
        patch.additions.push_back({n-p.begin,edge});
      }
      require(k==end,"parent removed or reordered inherited responses");
      b.last=int(patch.additions.size());
      b.to=int(patch.sources.size());
      patch.bindings.push_back(b);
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

  void trace(engine::Runtime &r,int first,int end,
             const std::vector<std::unique_ptr<Definition>> &defs) {
    std::vector<Count> actual(expected.size(),UINT64_MAX);
    Ndarray buffer(&r.program(),PrimitiveType::u64,{int(actual.size())});
    auto bytes=actual.size()*sizeof(Count);
    engine::upload(buffer,actual.data(),bytes);
    call(r,buffer,3,first,end,true);
    r.synchronize();
    engine::readback(buffer,actual.data(),bytes);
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
    std::cout<<std::endl;
  }

  void call(engine::Runtime &r,Ndarray &buf,int mode,int first,int end,bool audit) {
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
    for (int j=0;j<recipe.size();++j) {
      auto &p=recipe.parts[j];
      auto &b=patch.bindings[j];
      push(p.parent); push(p.start); push(p.begin); push(p.end);
      push(b.tree); push(b.row); push(b.first); push(b.last); push(b.from); push(b.to);
    }
    for (auto &op:patch.additions) {
      push(op.rank); push(op.value.role); push(op.value.field); words.push_back(op.value.weight);
    }
    for (int edge:patch.sources) push(edge);
    Ndarray buffer(&r.program(),PrimitiveType::u64,{int(words.size())});
    auto bytes=words.size()*sizeof(Count);
    engine::upload(buffer,words.data(),bytes);
    int n=std::max(recipe.size(),int(patch.additions.size()));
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
  Input catalog;
  Count serial{Count(1)<<40};
  int active{},bodies{};
  static constexpr int helpers=4;

  StudyOwner(engine::Runtime &r,Arena &a,int lanes,int budget,int fields)
      :r(r),program(&r.program()),a(a),meter(r),capacity(lanes),budget(budget),
       field_budget(fields),directory(r,program->compile_config().llvm_snode_tree_capacity),
       edits(program,PrimitiveType::u64,{5*lanes}),
       poses(program,PrimitiveType::f32,{lanes+18*budget+5*fields}),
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
            events().compile==helpers+defs.size(),"Program or compiler inventory");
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
    if (int(fields.size())>field_budget) return false;
    auto d=std::make_unique<Definition>();
    d->recipe=std::move(recipe);
    d->children=children;
    auto &tree=d->tree;
    Patch patch;
    Dependencies dependencies;
    // No tree is retired within a study. Check the actual ID below.
    int id=program->get_snode_tree_size();
    double route=milliseconds([&] {
      patch=d->difference(defs,id);
      auto add=[&](auto &&visit,int child) -> void {
        auto &dep=*defs.at(child);
        if (dependencies.emplace(dep.schema->id,dep.schema.get()).second)
          for (int k:dep.children) visit(visit,k);
      };
      for (int k:children) add(add,k);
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
    dependencies.emplace(id,d->schema.get());
    auto before=events();
    require(r.issued_snode_ids()==issued+Schema::nodes && before.layouts==prior.layouts+1 &&
            before.compile==prior.compile,"unexpected tree or compilation");
    double build=milliseconds([&] {
      d->walk=Walk(r,a,*d->schema,dependencies).compile(
          n,d->recipe.size(),int(patch.additions.size()),int(patch.sources.size()));
      d->data=Access::code(d->walk);
    });
    auto compiled=events();
    bool loaded=d->data->get_handle().has_value();
    double install=milliseconds([&]{d->install(r,patch);});
    auto ready=events();
    require(compiled.compile==before.compile+1 && ready.compile==compiled.compile &&
            ready.launch==before.launch+2 && ready.registrations-before.registrations==Count(!loaded),
            "new definition build/registration");
    std::cout<<"define pin="<<n<<" children="<<children.size()<<" parts="<<d->recipe.size()
             <<" rows="<<d->recipe.edges.size()<<" sources="<<d->recipe.sources
             <<" owned="<<patch.additions.size()<<" own_sources="<<patch.sources.size()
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
    directory.count.push_back(0);
    directory.start.push_back(0);
    identity();
    return true;
  }

  void mutate(const std::vector<Count> &batch) {
    engine::upload(edits,batch.data(),batch.size()*sizeof(Count));
    auto ctx=edit.make_context();
    ctx.set_arg_ndarray({0},edits);
    ctx.set_arg_int({1},batch.size()/5);
    edit.launch(ctx);
    r.synchronize();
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
  bool retire(Ticket h) {
    if (h.address<0 || h.address>=capacity) return false;
    auto &old=slots[h.address];
    if (!h.id || old.pin!=h.pin || old.id!=h.id) return false;
    int length=defs[h.pin]->recipe.size(),base=old.base;
    mutate({0,Count(h.address),0,0,0});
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
    return true;
  }
  void tick(bool init,bool counters) {
    require(!directory.dirty,"stale composition membership");
    for (int n=0;n<int(defs.size());++n) if (directory.count[n]) {
      if (!init && counters)
        defs[n]->trace(r,directory.start[n],directory.start[n+1],defs);
      else
        defs[n]->call(r,edits,init ? 2 : 3,directory.start[n],directory.start[n+1],counters);
    }
    launch(r,finish,{int(keys.size())});
  }
  Frame capture() {
    Frame frame;
    frame.ids.resize(capacity);
    frame.data.resize(capacity+18*budget+5*keys.size());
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
    return cell(frame,budget)+5*key;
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
    Count mass{};
    int visits{};
    std::array<double,3> sum{},largest{};
  };
  void verify(const Frame &old,const Frame &now,bool init) const {
    std::vector<Total> totals(keys.size());
    for (auto &h:slots) if (h.id) {
      auto &d=defs[h.pin]->recipe;
      for (int j=0;j<d.size();++j) {
        auto &p=d.parts[j];
        auto x=cell(old,h.base+j),y=cell(now,h.base+j);
        auto parent=cell(old,h.base+p.parent);
        XYZ sum{};
        float divisor=0;
        for (int k=p.begin;k<p.end;++k) {
          auto &e=d.edges[k];
          if (e.role==source) {
            auto &t=totals[e.field];
            t.mass+=e.weight;
            ++t.visits;
            for (int axis=0;axis<3;++axis) {
              t.sum[axis]+=double(y[axis])*e.weight;
              t.largest[axis]=std::max(t.largest[axis],std::abs(double(y[axis])));
            }
          }
          if (init) continue;
          divisor+=float(e.weight);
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
            float raw=x[axis]+(sum[axis]/divisor+carry);
            if (y[9+axis]!=carry || y[6+axis]!=raw || y[axis]!=coherence::publish(raw))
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
    }
    for (int k=0;k<int(keys.size());++k) {
      auto &t=totals[k];
      auto q=packet(now,k);
      require(q[3]==float(t.mass) && q[4]==t.visits,"source count or mass mismatch");
      for (int axis=0;axis<3;++axis) {
        double expected=t.mass ? t.sum[axis]/t.mass : 0;
        double bound=(t.visits+4)*std::numeric_limits<float>::epsilon()*t.largest[axis];
        require(std::abs(q[axis]-expected)<=bound,"shared centre mismatch");
      }
    }
    if (control_isolated) {
      auto d=cell(now,slots[6].base);
      require(d[0]==-4 && d[1]==3 && d[2]==10,"unrelated control moved");
    }
  }

  bool control_isolated=true;
  Frame previous;
  template<class F> void stage(const std::string &label,int count,F edit_batch) {
    auto before=events();
    double edit_ms=milliseconds(edit_batch);
    auto applied=events();
    double index_ms=milliseconds([&]{directory.refresh(r);});
    auto indexed=events();
    auto prior=capture();
    edited(previous,prior,count);
    previous={};
    double init_ms=milliseconds([&]{tick(true,true);});
    auto state=capture();
    verify(prior,state,true);
    prior={};
    int f=keys.at(membership(catalog.bundle.tools[0].ref.object));
    auto first=packet(state,f);
    auto g=keys.at(membership(catalog.bundle.tools[1].ref.object));
    auto second=packet(state,g);
    for (int j=0;j<2;++j) {
      tick(false,true);
      auto next=capture();
      verify(state,next,false);
      if (!j) {
        std::cout<<"stage "<<label<<" live="<<active<<" bodies="<<bodies
                 <<" fields="<<keys.size()<<" F_visits="<<first[4]<<" F_mass="<<first[3]
                 <<" G_visits="<<second[4]<<" G_mass="<<second[3]
                 <<" F_x="<<first[0]<<" A_x="<<cell(state,slots[0].base)[0]
                 <<" next_A="<<cell(next,slots[0].base)[0];
        if (slots[7].pin==4 && defs[4]->recipe.parts[0].width>=3) {
          int base=slots[7].base;
          std::cout<<" ord0="<<cell(state,base+1)[0]<<" ord2="<<cell(state,base+3)[0]
                   <<" next0="<<cell(next,base+1)[0]<<" next2="<<cell(next,base+3)[0];
        }
      }
      state=std::move(next);
    }
    int sources=0,rows=0,walks=0;
    for (int k=0;k<int(keys.size());++k) sources+=int(packet(state,k)[4]);
    for (int n=0;n<int(defs.size());++n) {
      rows+=directory.count[n]*int(defs[n]->recipe.edges.size());
      walks+=directory.count[n]>0;
    }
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
    std::cout<<" rows="<<rows<<" xyz="<<sources<<" edit_ms="<<edit_ms<<" index_ms="<<index_ms
             <<" edit_up="<<applied.up-before.up<<" index_up="<<indexed.up-applied.up
             <<" index_down="<<indexed.down-applied.down<<" init_ms="<<init_ms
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
    require(!owner.add(n,count) && owner.serial==serial &&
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
  return 0;
}

} // namespace composition
