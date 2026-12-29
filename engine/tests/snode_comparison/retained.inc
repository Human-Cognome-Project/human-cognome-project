// Retained CPU entry of the experimental cover owner. The Warm publication
// defines stable path addresses. Only the exposed relationships get rows.
namespace cover::retained {
enum PathWord { Mode,Up,ParentPath,Present,Node,Units,Radius,Pin,ReadFirst,ReadEnd,Divisor,Mass,Claim,PathWords };
enum FieldWord { LocalOwner,Shared,SourceFirst,SourceEnd,FieldWords };
constexpr int stride=3; // address, exact weight, ordinal (source) or role (read)
int narrow(std::size_t n) {
  require(n<=INT_MAX,"native index range");
  return int(n);
}
int bits(float v) { return int(composition::bits(v)); }
float real(int v) { float x; std::memcpy(&x,&v,sizeof x); return x; }

// Read a whole decimal token. Formatted unsigned extraction accepts a
// leading sign and can leave a suffix to be parsed as another argument.
bool read_entry(std::istringstream &args,Count &entry) {
  std::string token;
  if (!(args>>token)) return false;
  auto end=token.data()+token.size();
  auto parsed=std::from_chars(token.data(),end,entry);
  return parsed.ec==std::errc{} && parsed.ptr==end;
}

bool end_of_command(std::istringstream &args) {
  args>>std::ws;
  return args.eof();
}

// Reserve physical paths, never IDs or field lists. A source may occur
// repeatedly in the request. An unconfigured study retains the previous
// largest-tree allowance for the original operator scripts.
std::size_t reserve_paths(const Catalog &index) {
  std::size_t extra=0;
  auto option=std::getenv("HCP_RETAINED_RESERVE");
  if (!option) {
    for (auto &[id,rows]:index.records) extra=std::max(extra,rows.size());
    return extra;
  }
  std::string request=option;
  if (request=="prompt") {
    std::cout<<"loaded "<<index.records.size()<<" entries. Enter source IDs to size spare paths, one per requested copy:"<<std::endl;
    require(bool(std::getline(std::cin,request)),"missing path reservation");
  }
  std::istringstream args(request);
  while (!end_of_command(args)) {
    Count source;
    require(read_entry(args,source) && index.selection.count(source),"expected reference IDs for reservation");
    auto count=index.records.at(source).size();
    require(count<=INT_MAX/PathWords-extra,"path reservation overflow");
    extra+=count;
  }
  return extra;
}

// Keep stable addresses for surviving paths, even across holes left
// by a smaller or larger declaration. Lowest free slots preserve the
// parent-before-child traversal order within each new occurrence.
struct Domain {
  composition::Keys keys;
  Catalog index;
  // Hot ID -> reference entry, independent of current roster membership.
  std::map<Count,Count> origins;
  std::map<Id,int> cell;
  std::vector<int> header;
  std::vector<Id> path;
  std::set<int> available;
  int entryCapacity{};
  explicit Domain(const Input &in):index(in,nullptr) {
    auto &b=in.bundle;
    require(!b.selections.empty() && b.structural_occurrences.size()<INT_MAX/PathWords,"path count");
    auto extra=reserve_paths(index);
    std::size_t smallest=b.structural_occurrences.size();
    for (auto &[id,rows]:index.records) smallest=std::min(smallest,rows.size());
    require(smallest>0,"missing reference paths");
    entryCapacity=narrow(index.records.size()+extra/smallest);
    N=narrow(b.structural_occurrences.size()+extra);
    require(N<INT_MAX/PathWords,"path capacity");
    std::map<warm::ObjectKey,int> pins;
    std::map<warm::ObjectKey,const warm::Geometry *> geometry;
    std::map<warm::ObjectKey,const warm::Tool *> tools;
    for (auto &t:b.tools) {
      pins.emplace(t.ref.object,narrow(pins.size()));
      tools.emplace(t.ref.object,&t);
    }
    using K=warm::FieldKind;
    auto address=[&](K kind,const warm::ObjectKey &key){
      return keys.emplace(identity(kind,warm::key(key)),narrow(keys.size())).second;
    };
    auto membership=[&](auto &&visit,const warm::Tool &t)->void {
      for (auto &g:t.member_of)
        if (address(K::Membership,g.object)) visit(visit,*tools.at(g.object));
    };
    for (auto &g:b.geometry) geometry.emplace(g.object,&g);
    auto zero=[](auto &v){return v.x==0 && v.y==0 && v.z==0;};
    header.resize(PathWords*N);
    for (auto &[entry,paths]:index.records) for (auto &path:paths) {
      int t=narrow(cell.size());
      require(cell.emplace(path.id,t).second,"duplicate declared path");
      this->path.push_back(path.id);
      address(K::SiblingDefinition,path.definition);
      if (!path.id.path.empty()) address(K::ParentValue,path.definition);
      membership(membership,*tools.at(path.definition));
      auto &g=*geometry.at(path.definition);
      require(zero(g.centroid) && g.spheres.size()==1 && zero(g.spheres.front().centre),"centred sphere required");
      double u=b.nodes.at(path.node).units.value(),r=g.spheres.front().radius*u;
      require(u>0 && r>0 && std::isfinite(r) && float(u)==u && float(r)==r,"unsupported span");
      auto h=header.data()+t*PathWords;
      h[Node]=path.node; h[Units]=bits(float(u)); h[Radius]=bits(float(r));
      h[Pin]=pins.at(path.definition);
      h[ParentPath]=path.id.path.empty() ? N : cell.at(above(path.id));
    }
    require(cell.size()==b.structural_occurrences.size(),"path inventory");
    for (int t=narrow(path.size());t<N;++t) {
      header[t*PathWords+ParentPath]=N;
      available.insert(t);
    }
  }

  // Copy only declaration data from the authorised source into the new
  // address range. No pose, claim, exposure or local offset is inherited.
  // index.selection stays the original reference table used by add.
  void bind(Input &in,Count source,Count fresh) {
    auto &rows=index.records.at(source);
    require(!index.records.count(fresh),"existing Hot ID");
    require(rows.size()<=available.size(),"Hot path capacity need="+std::to_string(rows.size())+
            " free="+std::to_string(available.size()));
    origins.emplace(fresh,source);
    auto &copy=index.records[fresh];
    for (auto row:rows) {
      int from=cell.at(row.id)*PathWords;
      row.id.entry=fresh;
      int t=*available.begin();
      available.erase(available.begin());
      require(cell.emplace(row.id,t).second,"duplicate Hot path");
      if (std::size_t(t)==path.size()) path.push_back(row.id);
      else path.at(t)=row.id;
      auto dest=header.data()+t*PathWords;
      std::copy_n(header.data()+from,PathWords,dest);
      dest[ParentPath]=row.id.path.empty() ? N : cell.at(above(row.id));
      copy.push_back(row);
      in.bundle.structural_occurrences.push_back(row);
    }
    in.bundle.selections.push_back({fresh,warm::Exposure::Aggregate,{}});
  }

  void release(Input &in,Count entry) {
    require(origins.erase(entry)==1,"missing Hot source");
    for (auto &row:index.records.at(entry)) {
      int t=cell.at(row.id);
      cell.erase(row.id);
      path.at(t)={};
      auto h=header.data()+t*PathWords;
      std::fill_n(h,PathWords,0);
      h[ParentPath]=N;
      available.insert(t);
    }
    index.records.erase(entry);
    auto &rows=in.bundle.structural_occurrences;
    rows.erase(std::remove_if(rows.begin(),rows.end(),[&](auto &row){
      return row.id.entry==entry;
    }),rows.end());
  }
};

struct Layout {
  const Domain &domain;
  Input input;
  Fragments parts;
  HostWork work;
  Shape shape;
  std::vector<int> book;
  int fieldBase,shared{},sources{},responses{};
  std::vector<Id> active;
  Layout(const Domain &d,Input proposed,const Layout *old,int generation):
      domain(d),input(std::move(proposed)),
      shape(combine(input,parts,old ? &old->parts : nullptr,&d.index,work,true)),
      book(d.header),fieldBase(narrow(book.size())) {
    require(!shape.entries.empty(),"empty roster");
    for (auto &[id,t]:d.cell) book[t*PathWords+Present]=parts.count(id.entry);
    auto count=shape.fields.size();
    narrow(book.size()+FieldWords*count);
    book.resize(book.size()+FieldWords*count);
    auto append=[&](int address,Count weight,unsigned tag) {
      require(weight && weight<=exactMass && tag<=INT_MAX,"relationship word range");
      narrow(book.size()+stride);
      book.insert(book.end(),{address,int(weight),int(tag)});
    };
    // Explicit half-open source ranges replace the fixture's last-send
    // bit. Local centres use the organizer path, never a shared rank.
    for (std::size_t k=0;k<count;++k) {
      auto &f=shape.fields[k];
      field_mass(f);
      auto h=fieldBase+FieldWords*k;
      book[h+LocalOwner]=f.organizer ? d.cell.at(*f.organizer) : N;
      book[h+Shared]=f.organizer ? 0 : d.keys.at(f.key);
      if (!f.organizer) ++shared;
      book[h+SourceFirst]=narrow(book.size());
      for (auto &[id,ordinal,w]:f.sources) {
        append(d.cell.at(id),w,ordinal);
        ++sources;
      }
      book[h+SourceEnd]=narrow(book.size());
      require(book[h+SourceEnd]>book[h+SourceFirst],"empty field");
    }
    require(shared>0,"missing shared fields");
    for (auto &[id,m]:shape.masses) {
      active.push_back(id);
      int t=d.cell.at(id),h=t*PathWords;
      bool same=old && old->shape.masses.count(id);
      book[h+Mode]=same ? 1 : 2;
      book[h+Claim]=same ? old->book.at(h+Claim) : generation;
      book[h+Up]=N;
      for (auto p=id;!p.path.empty();) {
        p.path.pop_back();
        if (shape.masses.count(p)) { book[h+Up]=d.cell.at(p); break; }
      }
      require(m && m<=exactMass,"receiving mass range");
      book[h+Mass]=int(m);
      book[h+ReadFirst]=narrow(book.size());
      Count total=0;
      for (auto &r:shape.reads.at(id)) {
        auto &f=shape.fields.at(r.field);
        auto role=r.self ? composition::self : f.organizer ? composition::local :
                  r.contextual ? composition::context : composition::source;
        add_mass(total,r.weight);
        append(narrow(r.field),r.weight,role);
        ++responses;
      }
      book[h+ReadEnd]=narrow(book.size());
      require(total>0,"missing response");
      book[h+Divisor]=int(total);
    }
    narrow(book.size()+9*std::size_t(N)+8*count);
  }
  float radius(int t) const {return real(book.at(t*PathWords+Radius));}
};

#include "hot_roster.inc"

struct Program:EmitCover {
  FitCells &z;
  ArgLoadStmt *ledger;
  Program(engine::Runtime &r,Cells &cells):EmitCover(r,cells),z(c.fitCells),
      ledger(create_ndarray_arg_load({0},PrimitiveType::i32,1,0)) {}
  V word(V j,int d=0) {return create_global_load(create_external_ptr(ledger,{plus(j,i(d))}));}
  Param rows() {return Param::array(PrimitiveType::i32);}
  V path(V t,int column) {return word(at(t,PathWords,column));}
  V field(V k,int column) {return word(at(k,FieldWords,N*PathWords+column));}
  template<class Fn> void range(V first,V end,Fn fn) {
    loop(i(0),create_floordiv(minus(end,first),i(stride)),[&](V j){
      auto row=plus(first,mul(j,i(stride)));
      fn(word(row),f(word(row,1)),word(row,2));
    });
  }
  Code install() {
    auto data=create_ndarray_arg_load({1},PrimitiveType::i32,1,0);
    auto get=[&](V j){return create_bit_cast(create_global_load(create_external_ptr(data,{j})),PrimitiveType::f32);};
    // Declaration order visits every ancestor before its descendants.
    loop(i(0),i(1),[&](V){
      loop(i(0),i(N),[&](V t){
        auto mode=path(t,Mode),p=path(t,Up);
        write(z.mode,t,mode);
        write(z.parent,t,p); write(z.visited,t,i(1));
        write(c.radius,t,create_bit_cast(path(t,Radius),PrimitiveType::f32));
        for (int d=0;d<3;++d) {
          auto seed=get(at(t,6,d));
          write(z.direction[d],t,get(at(t,6,3+d)));
          auto parent=read(z.origin[d],path(t,ParentPath));
          auto prior=field::detail::publish_retained_float(*this,plus(parent,read(c.offset[d],t)));
          auto base=create_select(flag(c.valid,t),prior,parent);
          auto opening=create_select(either(arg(2),create_cmp_eq(path(t,ParentPath),i(N))),seed,base);
          auto origin=create_select(create_cmp_eq(mode,i(1)),read(a.x[d],t),opening);
          write(z.origin[d],t,origin);
        }
      });
    });
    return build("retained_install",{rows(),rows(),integer()});
  }
  Code motion() {
    loop(i(0),i(N),[&](V t){
      write(z.parent,t,path(t,Up));
      when(flag(z.active,t),[&]{
        Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
        range(path(t,ReadFirst),path(t,ReadEnd),[&](V k,V w,V role){
          auto owner=field(k,LocalOwner),s=field(k,Shared);
          auto self=create_cmp_eq(role,i(composition::self));
          auto local=create_cmp_ne(owner,i(N));
          for (int d=0;d<3;++d) {
            auto y=create_select(local,read(a.mean[d],owner),read(a.centre[d],s));
            auto delta=create_select(self,read(a.change[d],owner),minus(y,read(a.x[d],t)));
            add(sum[d],mul(w,delta));
          }
        });
        for (int d=0;d<3;++d)
          write(z.delta[d],t,create_div(create_local_load(sum[d]),f(path(t,Divisor))));
      });
    });
    return build("retained_motion",{rows()});
  }
  Code publish() {
    loop(i(0),arg(1),[&](V k){
      auto owner=field(k,LocalOwner),s=field(k,Shared);
      auto first=field(k,SourceFirst),last=field(k,SourceEnd);
      auto anchor=word(first);
      auto mass=fresh_sum();
      std::array<Vec,3> base{};
      std::array<Acc,3> sum{};
      auto sample=[&](V t,int j,int d){
        auto plane=(j==2 ? a.x : z.answer)[d];
        return j ? minus(read(plane,t),read(plane,owner)) : read(plane,t);
      };
      for (int j=0;j<3;++j) for (int d=0;d<3;++d) {
        base[j][d]=sample(anchor,j,d);
        sum[j][d]=fresh_sum();
      }
      range(first,last,[&](V t,V w,V){
        add(mass,w);
        for (int j=0;j<3;++j) for (int d=0;d<3;++d)
          add(sum[j][d],mul(w,minus(sample(t,j,d),base[j][d])));
      });
      auto m=create_local_load(mass);
      when(create_cmp_eq(owner,i(N)),[&]{write(a.mass,s,m);});
      when(create_cmp_ne(owner,i(N)),[&]{write(a.proof,owner,create_cast(m,PrimitiveType::i32));});
      for (int d=0;d<3;++d) {
        auto mean=[&](int j){return plus(base[j][d],create_div(create_local_load(sum[j][d]),m));};
        V y=mean(0),change=create_select(arg(2),minus(mean(1),mean(2)),get_float32(0));
        when(create_cmp_eq(owner,i(N)),[&]{write(a.centre[d],s,y);});
        when(create_cmp_ne(owner,i(N)),[&]{write(a.mean[d],owner,y);write(a.change[d],owner,change);});
      }
    });
    // Save a folding child's offset before any parent's position changes.
    loop(i(0),i(N),[&](V t){
      auto p=path(t,ParentPath);
      auto hidden=both(path(t,Present),create_cmp_eq(path(t,Mode),i(0)));
      auto closing=both(flag(z.active,t),create_cmp_ne(p,i(N)));
      when(both(hidden,closing),[&]{
        for (int d=0;d<3;++d) write(c.offset[d],t,minus(read(a.x[d],t),read(a.x[d],p)));
      });
      write(c.valid,t,create_select(hidden,create_select(closing,i(1),read(c.valid,t)),i(0)));
    });
    loop(i(0),i(N),[&](V t){
      write(z.active,t,path(t,Mode));
      when(flag(z.active,t),[&]{for (int d=0;d<3;++d) write(a.x[d],t,read(z.answer[d],t));});
    });
    return build("retained_publish",{rows(),integer(),integer()});
  }
  Code readback() {
    auto data=create_ndarray_arg_load({2},PrimitiveType::i32,1,0);
    auto put=[&](V j,V x){create_global_store(create_external_ptr(data,{j}),x);};
    loop(i(0),i(N),[&](V t){
      for (int d=0;d<3;++d) put(at(t,3,d),create_bit_cast(read(a.x[d],t),PrimitiveType::i32));
    });
    loop(i(0),arg(1),[&](V k){
      auto owner=field(k,LocalOwner),s=field(k,Shared);
      auto local=create_cmp_ne(owner,i(N));
      auto out=[&](int j,V x){put(at(k,7,3*N+j),create_bit_cast(x,PrimitiveType::i32));};
      out(0,create_select(local,f(read(a.proof,owner)),read(a.mass,s)));
      for (int d=0;d<3;++d) {
        out(1+d,create_select(local,read(a.mean[d],owner),read(a.centre[d],s)));
        out(4+d,read(a.change[d],owner));
      }
    });
    return build("retained_read",{rows(),integer(),rows()});
  }
};

// Keep native path and field addresses for the ticket's lifetime. Each
// proposed exposure has its own exact-sized array of relationship rows.
struct Native {
  engine::SNodeTreeOwner tree;
  std::unique_ptr<Cells> cells;
  std::unique_ptr<Session> session;
  Code install,motion,publish,inspect;
  bool tickTrace{}; // Scratch is usable only after successful tick publication.
  Native(engine::Runtime &r,const Domain &d) {
    tree.program=&r.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    cells=std::make_unique<Cells>(*root,d.entryCapacity,narrow(d.keys.size()));
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    r.synchronize();
    session=std::make_unique<Session>(r,*cells);
    install=Program(r,*cells).install();
    motion=Program(r,*cells).motion();
    publish=Program(r,*cells).publish();
    inspect=Program(r,*cells).readback();
  }
};
struct Resident {
  std::shared_ptr<const Domain> binding;
  Layout layout;
  Native &native;
  Ndarray ledger;
  int generation;
  Count tick;
  Resident(Native &owner,std::shared_ptr<const Domain> domain,Input proposed,Resident *old,std::mt19937 &rng):
      binding(std::move(domain)),layout(*binding,std::move(proposed),old ? &old->layout : nullptr,old ? old->generation+1 : 1),
      native(owner),ledger(owner.tree.program,PrimitiveType::i32,std::vector<int>{narrow(layout.book.size())}),
      generation(old ? old->generation+1 : 1),tick(old ? old->tick : 0) {
    auto &l=layout;
    auto &pose=l.input.pose;
    if (!pose.empty()) {
      require(pose.size()==l.active.size(),"restart roster");
      std::size_t overlaps=0,pairs=0;
      double gap=std::numeric_limits<double>::infinity();
      for (auto &[id,x]:pose) {
        require(l.shape.masses.count(id),"inactive restart row");
        for (auto &[other,y]:pose) {
          if (!(other<id)) break;
          ++pairs;
          double g=clearance(id,x,other,y);
          gap=std::min(gap,g);
          if (g<0 && !overlaps++)
            std::cout<<"restart conflict="<<name(other)<<","<<name(id)<<" gap="<<g<<'\n';
        }
      }
      std::cout<<"restart pairs="<<pairs<<" overlaps="<<overlaps<<" minimum="<<gap<<std::endl;
      require(!overlaps,"overlapping V5 spans");
    }
    engine::upload(ledger,l.book.data(),l.book.size()*sizeof(int));
    std::vector<int> packet(6*N);
    std::uniform_real_distribution<float> unit(-.5f,.5f);
    for (auto &[id,t]:binding->cell) {
      auto h=t*PathWords;
      XYZ seed{},direction{};
      if (l.book[h+Mode]==2) {
        if (!pose.empty()) seed=pose.at(id);
        else {
          if (!old) for (auto &x:seed) x=coherence::publish(unit(rng)*real(l.book[h+Units]));
          direction[rng()%3]=rng()%2 ? 1.f : -1.f;
        }
      }
      for (int d=0;d<3;++d) {
        packet[6*t+d]=bits(seed[d]);
        packet[6*t+3+d]=bits(direction[d]);
      }
    }
    auto ctx=native.install.make_context();
    ctx.set_arg_ndarray({0},ledger);
    ctx.set_arg_external_array_with_shape({1},reinterpret_cast<uintptr_t>(packet.data()),
                                          packet.size()*sizeof(int),{narrow(packet.size())});
    ctx.set_arg_int({2},!pose.empty());
    native.install.launch(ctx);
    native.tree.synchronize();
    fit(true);
  }
  State commit_edit() {
    publish(true);
    auto state=observe();
    auto &pose=layout.input.pose;
    for (auto &[id,x]:pose) require(state.bodies.at(id).xyz==x,"restart position changed");
    pose.clear();
    return state;
  }

  double clearance(const Id &a,const XYZ &x,const Id &b,const XYZ &y) const {
    double square=0;
    for (int d=0;d<3;++d) { double dx=double(x[d])-y[d]; square+=dx*dx; }
    auto &cell=layout.domain.cell;
    return std::sqrt(square)-layout.radius(cell.at(a))-layout.radius(cell.at(b));
  }
  // Diagnostic only. Recompute each unrounded request from the prior
  // observation and the fitted parent. Never feed these values to a kernel.
  void verify_motion() {
    auto &l=layout;
    auto data=readback();
    auto position=data.data()+l.book.size(),points=position+3*N;
    auto &s=*native.session;
    for (auto &id:l.active) {
      int t=l.domain.cell.at(id),parent=l.book.at(t*PathWords+Up);
      XYZ sum{};
      Count divisor=0;
      for (auto &r:l.shape.reads.at(id)) {
        auto point=points+7*r.field;
        divisor+=r.weight;
        for (int d=0;d<3;++d) {
          float offset=r.self ? real(point[4+d]) : real(point[1+d])-real(position[3*t+d]);
          sum[d]+=float(r.weight)*offset;
        }
      }
      auto raw=s.result(t,6);
      for (int d=0;d<3;++d) {
        float carry=parent==N ? 0 : s.result(parent)[d]-real(position[3*parent+d]);
        float q=real(position[3*t+d])+(sum[d]/float(divisor)+carry);
        require(q==raw[d],"raw target mismatch "+name(id));
      }
    }
    std::cout<<"verified raw targets="<<l.active.size()<<'\n';
  }
  void fit(bool edit) {
    native.tickTrace=false;
    auto &s=*native.session;
    if (!edit) {
      auto ctx=native.motion.make_context();
      ctx.set_arg_ndarray({0},ledger);
      native.motion.launch(ctx);
      native.tree.synchronize();
    }
    s.placement.resize(2+N*claimWords);
    // Mode 2 requests an ordinary advancing solve with unconfined rays.
    s.transport(s.solveSpan,s.placement,false,edit ? 1 : 2);
    require(!s.placement.front(),"no clear placement");
    double gap=std::numeric_limits<double>::infinity();
    auto &ids=layout.active;
    auto &cell=layout.domain.cell;
    int blocked=0;
    for (auto &id:ids) {
      int t=cell.at(id);
      auto x=s.result(t);
      auto q=s.result(t,6);
      bool hit=s.placement.at(2+t*claimWords+1)!=0;
      blocked+=hit;
      if (!edit) for (auto &v:q) v=coherence::publish(v);
      if (!hit) require(x==q,"unobstructed claim moved "+name(id));
      if (edit && layout.book[t*PathWords+Mode]==1)
        require(!hit && s.placement[2+t*claimWords],"surviving claim lost");
      for (auto &other:ids) {
        if (!(other<id)) break;
        auto g=clearance(id,x,other,s.result(cell.at(other)));
        require(g>=0,"span overlap");
        gap=std::min(gap,g);
      }
    }
    std::cout<<"claims="<<ids.size()<<" blocked="<<blocked<<" passes="<<s.placement[1]<<" gap="<<gap<<'\n';
    if (!edit) verify_motion();
  }
  void publish(bool edit) {
    auto ctx=native.publish.make_context();
    ctx.set_arg_ndarray({0},ledger);
    ctx.set_arg_int({1},narrow(layout.shape.fields.size()));
    ctx.set_arg_int({2},!edit);
    native.publish.launch(ctx);
    native.tree.synchronize();
    native.tickTrace=!edit;
    if (!edit) ++tick;
  }
  std::vector<int> readback() {
    int n=narrow(layout.book.size()),m=narrow(layout.shape.fields.size());
    std::vector<int> data(n+3*N+7*m);
    engine::readback(ledger,data.data(),n*sizeof(int));
    auto ctx=native.inspect.make_context();
    ctx.set_arg_ndarray({0},ledger);
    ctx.set_arg_int({1},m);
    ctx.set_arg_external_array_with_shape({2},reinterpret_cast<uintptr_t>(data.data()+n),
                                          (data.size()-n)*sizeof(int),{narrow(data.size()-n)});
    native.inspect.launch(ctx);
    native.tree.synchronize();
    return data;
  }
  // Resolve addresses from a native readback, independent of merge order.
  // Export the same identity order as the #640 retained-operator reader.
  void evidence(const std::string &prefix) {
    auto &l=layout;
    auto data=readback();
    require(std::equal(l.book.begin(),l.book.end(),data.begin()),"native ledger changed");
    // Verify the merge independently of the per-entry cache. Record the
    // native traversal order too, which a sorted multiset cannot test.
    std::map<std::string,int> ranks;
    for (auto &f:l.shape.fields) ranks.emplace(f.key,narrow(ranks.size()));
    verify_fragments(l.shape,ranks);
    std::ofstream order(prefix+".ordered");
    order<<hot::reference(l.input.bundle)<<'\n';
    // Full unfiltered centre words and pre-publication requests for
    // checking the operator report against the native audit.
    std::ofstream detail(prefix+".detail");
    for (auto [entry,source]:l.domain.origins) {
      // Recheck even folded paths against the original reference records.
      auto &reference=l.domain.index.records.at(source);
      auto &copy=l.domain.index.records.at(entry);
      require(copy.size()==reference.size(),"Hot path count");
      for (std::size_t i=0;i<copy.size();++i) {
        auto &row=copy[i];
        auto &pin=reference[i];
        require(row.id.entry==entry && row.id.path==pin.id.path &&
                row.definition==pin.definition && row.node==pin.node,"Hot source binding");
      }
      detail<<"D "<<entry<<' '<<source<<'\n';
    }
    Inventory rows;
    std::ofstream poses(prefix+".poses"),claims(prefix+".claims");
    claims<<tick<<' '<<generation<<'\n';
    for (std::size_t k=0;k<l.shape.fields.size();++k) {
      auto &key=l.shape.fields[k].key;
      rows.fields.insert(key);
      auto point=data.data()+l.book.size()+3*N+7*k;
      detail<<"C "<<key;
      for (int d=0;d<4;++d) detail<<' '<<point[d];
      detail<<'\n';
      int h=l.fieldBase+FieldWords*int(k);
      order<<"F "<<key<<' '<<data[h+LocalOwner]<<' '<<data[h+Shared]<<'\n';
      for (int j=data[h+SourceFirst];j<data[h+SourceEnd];j+=stride) {
        order<<"S "<<name(path_at(data[j]))<<' '<<data[j+2]<<' '<<data[j+1]<<'\n';
        rows.sources.emplace(key,path_at(data[j]),data[j+2],data[j+1]);
      }
    }
    for (auto &id:l.active) {
      int t=l.domain.cell.at(id),h=t*PathWords;
      order<<"B "<<hot::binding(l.domain,t)<<' '<<data[h+Mass]<<' '<<data[h+Divisor]<<'\n';
      detail<<"A "<<name(id)<<' '<<t<<' '<<data[h+Radius]<<'\n';
      claims<<name(id)<<' '<<data[h+Claim]<<'\n';
      if (native.tickTrace) {
        auto &trace=native.session->placement;
        int start=2+t*claimWords;
        detail<<"T "<<name(id)<<' '<<trace.at(start+1);
        for (int d=0;d<3;++d) detail<<' '<<bits(trace.at(start+6+d));
        detail<<'\n';
      }
      poses<<name(id)<<' '<<data[h+Pin]<<' '<<data[h+Node]<<' '<<data[h+Units];
      for (int d=0;d<3;++d) poses<<' '<<data[l.book.size()+3*t+d];
      poses<<'\n';
      for (int j=data[h+ReadFirst];j<data[h+ReadEnd];j+=stride) {
        auto &key=l.shape.fields.at(data[j]).key;
        auto role=data[j+2];
        order<<"R "<<key<<' '<<role<<' '<<data[j+1]<<'\n';
        rows.reads.emplace(key,id,role==composition::self,role==composition::context,data[j+1],data[h+Mass]);
      }
    }
    poses.close();
    claims.close();
    order.close();
    detail.close();
    require(poses && claims && order && detail,"write pose and claim evidence");
    rows.save(prefix+".rows");
  }
  State observe() {
    auto &l=layout;
    auto data=readback();
    auto mismatch=std::mismatch(l.book.begin(),l.book.end(),data.begin());
    if (mismatch.first!=l.book.end())
      throw std::runtime_error("native binding mismatch word "+std::to_string(mismatch.first-l.book.begin()));
    State state;
    state.tick=tick; state.generation=generation;
    auto pos=data.data()+l.book.size();
    auto points=pos+3*N;
    for (auto &id:l.active) {
      int t=l.domain.cell.at(id);
      auto &b=state.bodies[id];
      for (int d=0;d<3;++d) b.xyz[d]=real(pos[3*t+d]);
      state.bodies_claimed[id]=data[t*PathWords+Claim];
    }
    for (std::size_t k=0;k<l.shape.fields.size();++k) {
      auto &f=l.shape.fields[k];
      auto &p=state.fields[f.key];
      p.mass=real(points[7*k]);
      for (int d=0;d<3;++d) p.xyz[d]=real(points[7*k+1+d]);
      auto h=l.fieldBase+FieldWords*k;
      for (int j=data[h+SourceFirst];j<data[h+SourceEnd];j+=stride)
        p.ordered.emplace_back(path_at(data[j]),data[j+2],data[j+1]);
      require(p.ordered==f.sources,"native source mismatch");
    }
    double error=0;
    coherence::inspect_centres(state,[&](const std::string &key,int,double,double,double delta,double bound){
      require(std::abs(delta)<=bound,"centre mismatch "+key);
      error=std::max(error,std::abs(delta));
    });
    std::cout<<"frame tick="<<tick<<" generation="<<generation<<" entries="<<l.shape.entries.size()
             <<" paths="<<l.domain.cell.size()<<" capacity="<<N<<" bodies="<<state.bodies.size()<<" shared="<<l.shared
             <<" local="<<state.fields.size()-l.shared<<" sources="<<l.sources<<" reads="<<l.responses
             <<" bytes="<<native.tree.node->root()->cell_size_bytes+l.book.size()*sizeof(int)<<" max_error="<<error
             <<" free_paths="<<l.domain.available.size()<<" projected="<<l.work.projected
             <<" layouts="<<events().layouts<<" compiled="<<events().compile<<std::endl;
    return state;
  }
  const Id &path_at(int t) const {return layout.domain.path.at(t);}
};

#include "inspect.inc"

int drive(int argc,char **argv) {
  bool witness=argc==6 && std::string(argv[4])=="hot";
  bool ordinary=argc==6 && std::string(argv[4])=="ordinary";
  require(argc==4 || argc==5 || witness || ordinary,"workers exchange retained [CHECKPOINT | ordinary V5 | hot FILE]");
  int workers=std::stoi(argv[1]);
  require(workers==1 || workers==2,"CPU worker count");
  direct=true;
  localEdit=true;
  profiling=true;
  std::cout<<std::setprecision(9);
  std::shared_ptr<void> lease;
  auto pin=retained_catalogue(lease);
  auto domain=std::make_shared<const Domain>(pin);
  std::set<Count> issued;
  auto initial=witness ? hot::reopen(pin,*domain,argv[5]) :
               ordinary ? receive_composed(pin,argv[5]) :
               argc==5 ? reopen_study(pin,argv[4]) : pin;
  engine::InstanceSettings settings;
  settings.cuda=false;
  settings.cpu_threads=workers;
  engine::Runtime runtime(settings);
  require(!runtime.on_cuda() && runtime.cpu_threads()==workers,"CPU backend");
  std::cout<<"retained CPU workers="<<workers<<" pins="<<pin.bundle.tools.size()
           <<" nodes="<<pin.bundle.nodes.size()<<std::endl;
  std::mt19937 random(137);
  Native owner(runtime,*domain);
  auto live=std::make_unique<Resident>(owner,domain,std::move(initial),nullptr,random);
  inspect::Watch watch;
  if (auto initialWatch=std::getenv("HCP_RETAINED_WATCH")) {
    std::istringstream args(initialWatch);
    require(watch.set(*domain,args),"expected a shared field and two reference entries");
  }
  watch.show(*live,live->commit_edit());
  auto audit=[&](const std::string &prefix){
    for (auto ext:{".rows",".poses",".claims",".ordered",".detail"})
      require(!std::filesystem::exists(prefix+ext),"expected fresh evidence prefix");
    live->evidence(prefix);
  };
  if (auto first=std::getenv("HCP_RETAINED_FIRST")) audit(first);
  std::string line;
  while (std::cout<<"ready"<<std::endl,std::getline(std::cin,line)) {
    std::istringstream stream(line);
    std::string op,arg;
    stream>>op;
    if (op=="quit") break;
    if (op=="pair") { inspect::suggest(live->layout,stream); continue; }
    if (op=="watch") {
      if (!watch.set(*live->binding,stream)) std::cout<<"refused expected watch FIELD LEFT RIGHT or watch off\n";
      else if (!watch.key.empty()) watch.show(*live,live->observe());
      continue;
    }
    if (op=="observe") { watch.show(*live,live->observe()); continue; }
    if (op=="audit") {
      require(bool(stream>>arg),"expected evidence prefix");
      audit(arg);
      continue;
    }
    if (op=="hot" || op=="probe-v5") {
      if (live->binding!=domain) {
        std::cout<<"refused diagnostic requires reference entries\n";
        continue;
      }
      require(bool(stream>>arg) && !std::filesystem::exists(arg),"expected new diagnostic file");
      auto state=live->observe();
      if (op=="hot") hot::capture(arg,live->layout,state);
      else {
        std::string baseline;
        require(bool(stream>>baseline),"expected control checkpoint");
        probe_composed_save(live->layout.input,pin.bundle,state,arg,baseline);
      }
      continue;
    }
    if (op=="tick") {
      live->fit(false);
      live->publish(false);
      watch.show(*live,live->observe());
      continue;
    }
    std::unique_ptr<Resident> candidate;
    auto next=random;
    Count fresh=0;
    try {
      if (op=="checkpoint" || op=="checkpoint-v5") {
        require(bool(stream>>arg) && !std::filesystem::exists(arg),"expected new checkpoint path");
        auto save=op=="checkpoint" ? save_study : save_live;
        save(live->layout.input,pin.bundle,live->observe(),arg);
        std::cout<<"saved tick="<<live->tick<<'\n';
        continue;
      }
      Count entry;
      require(read_entry(stream,entry),"expected unsigned entry ID");
      if (op=="duplicate") {
        require(read_entry(stream,fresh) && fresh!=0,"expected fresh Hot ID");
        require(!domain->index.records.count(fresh) && !issued.count(fresh),"expected fresh Hot ID");
      }
      if (op!="select") require(end_of_command(stream),"unexpected command arguments");
      auto binding=live->binding;
      require(binding->index.records.count(entry),"unknown entry");
      Input proposed=live->layout.input;
      auto &uses=proposed.bundle.selections;
      auto it=std::find_if(uses.begin(),uses.end(),[&](auto &s){return s.entry==entry;});
      if (op=="duplicate") {
        require(it!=uses.end() && domain->index.selection.count(entry),"expected live reference source");
        auto extended=std::make_shared<Domain>(*binding);
        extended->bind(proposed,entry,fresh);
        binding=std::move(extended);
      } else if (op=="drop") {
        require(it!=uses.end(),"absent entry");
        uses.erase(it);
        if (binding->origins.count(entry)) {
          auto reduced=std::make_shared<Domain>(*binding);
          reduced->release(proposed,entry);
          binding=reduced->origins.empty() ? domain : reduced;
        }
      } else if (op=="add") {
        require(it==uses.end(),"already present");
        uses.push_back(pin.bundle.selections.at(domain->index.selection.at(entry)));
      } else {
        require(op=="select" && it!=uses.end(),"expected select, duplicate, drop or add");
        it->parts.clear();
        while (stream>>arg) {
          Id id{entry,{}};
          if (arg!=".") {
            std::size_t offset=0;
            while (offset<arg.size()) {
              auto slash=arg.find('/',offset);
              auto token=arg.substr(offset,slash-offset);
              unsigned ordinal;
              auto end=token.data()+token.size();
              auto parsed=std::from_chars(token.data(),end,ordinal);
              require(parsed.ec==std::errc{} && parsed.ptr==end,"invalid ordinal");
              id.path.push_back(ordinal);
              if (slash==std::string::npos) break;
              offset=slash+1;
              require(offset<arg.size(),"missing ordinal");
            }
          }
          require(binding->cell.count(id) && std::find(it->parts.begin(),it->parts.end(),id)==it->parts.end(),
                  "unavailable or duplicate path");
          it->parts.push_back(id);
        }
        it->exposure=it->parts.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
      }
      candidate=std::make_unique<Resident>(owner,binding,std::move(proposed),live.get(),next);
    } catch (const std::exception &e) {
      std::cout<<"refused "<<e.what()<<std::endl;
      live->observe();
      continue;
    }
    watch.show(*candidate,candidate->commit_edit());
    live.swap(candidate);
    if (fresh) issued.insert(fresh);
    random=next;
  }
  return 0;
}
} // namespace cover::retained
