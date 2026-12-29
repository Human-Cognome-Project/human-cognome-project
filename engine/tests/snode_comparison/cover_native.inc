// Included only in the explicit cost experiment. One book for the current
// cover. Offsets and motion state never cross the edit boundary.
namespace cover {
constexpr int width=8,F=32,maxWalks=5;
int pinLimit=4;
int slots=6,N=slots*width;
bool frontier=false,sharedHost=false,compact=false,parallelFinish=false,verifyPatch=false;
int starts,queueAudit;
bool stableRows=false,localEdit=false;
// Narrow recipes keep the original 32-bit rows. Wide recipes also
// have a parallel weight column, addressed by the same row number.
bool wide=false,fit=false;
bool studyCentre=false;
int momentBase;
constexpr float spanRadius=0.125f;
int weightsBase;
constexpr int rowBits=11,rowMask=(1<<rowBits)-1,lengthShift=20;
constexpr int lowBits=19,lowMask=(1<<lowBits)-1,exactMass=1<<24;
static_assert(rowMask<=INT_MAX>>lengthShift && rowMask*255<=INT_MAX>>rowBits);
int pack(int address,Count weight,Count tag) {
  require(address>=0 && address<1024 && tag<64 &&
          weight>0 && weight<=Count(wide ? exactMass : 255),"packed row");
  return address+((wide ? 0 : int(weight))<<10)+(int(tag)<<18);
}
void add_mass(Count &sum,Count part) {
  require(part && part<=exactMass-sum,"FP32 integer mass range");
  sum+=part;
}
void field_mass(const comparison::Field &field) {
  Count sum=0;
  for (auto &[id,ordinal,w]:field.sources) add_mass(sum,w);
}
int response_total(const std::vector<Reading> &reads) {
  require(!reads.empty() && reads.size()<=rowMask,"response interval");
  Count total=0;
  for (auto &r:reads) add_mass(total,r.weight);
  return int(total);
}
int donor_end(const std::vector<int> &data) {
  return int(data.size()/(wide ? 2 : 1));
}
void append_donor(std::vector<int> &data,int address,Count weight) {
  data.push_back(pack(address,weight,0));
  if (wide) data.push_back(int(weight));
}

constexpr int readMax=16,sendMax=64;
enum BodyWord { Live,Parent,Ancestor,Begin,End,Wake,SeedX,SeedY,SeedZ,DonorBegin,DonorEnd,BW };
enum FieldWord { Owner,First,Last,Replace,FW };
int bodies=2*slots,fields=bodies+BW*N,rows=fields+FW*F,limit=rows+3*512;
int ordinary=4*F+3*N,diagnostic=ordinary+14*N+F;
// Fixed slices keep unrelated row addresses stable on a one-lane edit.
int sendBase,fieldBase,totals,receivers,ends,members;
void configure() {
  auto setting=std::getenv("HCP_COVER_SLOTS");
  slots=setting ? std::stoi(setting) : 6;
  frontier=std::getenv("HCP_FRONTIER")!=nullptr;
  if (auto option=std::getenv("HCP_PUBLICATION")) {
    std::string mode=option;
    parallelFinish=mode=="parallel";
    localEdit=mode=="local";
    stableRows=parallelFinish || mode=="stable" || localEdit;
    compact=stableRows || mode=="compact";
    sharedHost=compact || mode=="shared";
    require(frontier && sharedHost,"expected frontier with shared, compact, stable, parallel or local");
  }
  verifyPatch=std::getenv("HCP_VERIFY_PATCH")!=nullptr;
  require(!verifyPatch || (sharedHost && !compact),"patch replay needs shared mode");
  require(slots>=6 && slots<=128,"comparison capacity");
  N=slots*width;
  bodies=2*slots;
  fields=bodies+(localEdit ? 0 : BW*N);
  rows=fields+FW*F;
  ordinary=4*F+3*N;
  diagnostic=ordinary+14*N+F;
  sendBase=N*(readMax+width);
  fieldBase=sendBase+slots*sendMax;
  // A single bounded row bank replaces the per-record worst cases.
  int capacity=compact ? 384+8*slots : fieldBase+F*(slots+16);
  if (auto option=std::getenv("HCP_COVER_ROWS")) {
    require(std::getenv("HCP_QUIET_ROSTER") && std::getenv("HCP_AUTO_WALKS"),
            "row override requires automatic quiet comparison");
    auto end=option+std::strlen(option);
    auto parsed=std::from_chars(option,end,capacity);
    require(parsed.ec==std::errc{} && parsed.ptr==end && capacity>0 && capacity<=rowMask,
            "expected row count from 1 through 2047");
  }
  totals=rows+capacity;
  require(!compact || totals-rows<=rowMask,"packed bank address");
  receivers=totals+(localEdit ? 0 : N);
  ends=receivers+F;
  members=ends+slots;
  starts=members+slots;
  pinLimit=4;
  if (auto option=std::getenv("HCP_FIVE_WALKS")) {
    require(std::string(option)=="1" && frontier && slots==6 &&
            std::getenv("HCP_QUIET_ROSTER"),"five walks require the quiet six-entry comparison");
    pinLimit=maxWalks;
  }
  limit=frontier ? starts+(compact ? slots : 0) : rows+3*(512+8*(slots-6));
}
// All attempt-local data is separate from live work and observations.
struct FitCells {
  Triple delta{},origin{},answer{},raw{},shift{},direction{};
  SNode *parent{},*active{},*mode{},*fixed{},*claim{},*visited{},*awake{},*blocker{},*hits{},*organizer{};
  void allocate(SNode &root) {
    auto &b=root.dense(Axis(0),N+1);
    for (auto *v:{&delta,&origin,&answer,&raw,&shift,&direction}) *v=triple(b);
    for (auto **v:{&parent,&active,&mode,&fixed,&claim,&visited,&awake,&blocker,&hits,&organizer})
      *v=composition::number(b);
  }
};
struct Cells:composition::Arena {
  FitCells fitCells;
  SNode *book,*valid,*radius{};
  // The retained layout uses declaration addresses and variable ranges.
  // No fixed field ranks or per-definition fixture queues.
  Cells(SNode &root,int entries,int shared):Arena(root,entries,N+1,shared,true),book(nullptr) {
    fitCells.allocate(root);
    auto &b=root.dense(Axis(0),N+1);
    radius=place(b);
    valid=composition::number(b);
    offset=triple(b);
  }
  Triple offset;
  SNode *queue{},*length{},*changedKeys{},*commits{},*counts{};
  Triple sum{},low{},error{},anchor{};
  explicit Cells(SNode &root):Arena(root,cover::slots,N+1,F,true) {
    if (fit) fitCells.allocate(root);
    book=composition::number(root.dense(Axis(0),limit));
    auto &b=root.dense(Axis(0),N);
    valid=composition::number(b);
    offset=triple(b);
    if (!frontier) return;
    auto &f=root.dense(Axis(0),F);
    sum=triple(f); low=triple(f); error=triple(f); anchor=triple(f);
    changedKeys=composition::number(f);
    commits=composition::number(b);
    queue=composition::number(root.dense(Axis(0),cover::slots*pinLimit));
    length=composition::number(root.dense(Axis(0),pinLimit+1));
    counts=composition::number(root.dense(Axis(0),2));
  }
};

struct EmitCover:composition::Writer {
  Cells &c;
  EmitCover(engine::Runtime &r,Cells &cells):Writer(r,cells),c(cells) {}
  V word(V j,int d=0) { return read(c.book,plus(j,i(d))); }
  V body(V t,int d) { return word(at(t,BW,bodies+d)); }
  V packet(V k,int d) { return word(at(k,FW,fields+d)); }
  V nonzero(V x) { return create_cmp_ne(x,get_float32(0)); }
  V either(V x,V y) { return create_logical_or(x,y); }
  V both(V x,V y) { return create_logical_and(x,y); }
  using Acc=std::array<AllocaStmt *,3>;
  AllocaStmt *fresh_sum() {
    auto v=create_local_var(PrimitiveType::f32);
    create_local_store(v,get_float32(0));
    return v;
  }
  void add(AllocaStmt *dst,V x) { create_local_store(dst,plus(create_local_load(dst),x)); }
  template<typename Function> void each(V first,V end,Function visit,ArgLoadStmt *packetData=nullptr,V base=nullptr) {
    loop(first,end,[&](V j){
      if (frontier) {
        auto load=[&](int column)->V {
          if (!packetData) return word(j,column ? weightsBase : rows);
          auto at=wide ? plus(mul(j,i(2)),i(column)) : j;
          return create_global_load(create_external_ptr(packetData,{plus(base,at)}));
        };
        auto row=load(0);
        auto weight=wide ? load(1) : create_and(create_shr(row,i(10)),i(255));
        visit(create_and(row,i(1023)),f(weight),create_shr(row,i(18)));
      } else {
        auto row=at(j,3,rows);
        visit(word(row),f(word(row,1)),word(row,2));
      }
    });
  }

  void install_lane(V lane,ArgLoadStmt *data=nullptr,V placement=nullptr) {
    install_geometry(lane,i(width),[&](V t,int d){return body(t,d);},data,placement);
  }
  template<class Load> void install_geometry(V lane,V count,Load get,ArgLoadStmt *data,V placement) {
    auto first=mul(lane,i(width)),end=plus(first,count);
    write(a.pin,lane,word(mul(lane,i(2))));
    auto fresh=word(mul(lane,i(2)),1);
    loop(first,end,[&](V t) {
      // Read the old live parcels before their possible retirement.
      // A surviving donor never changes pose in this kernel.
      Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
      auto mass=fresh_sum();
      each(get(t,DonorBegin),get(t,DonorEnd),[&](V j,V w,V) {
        add(mass,w);
        for (int d=0;d<3;++d) add(sum[d],mul(w,read(a.x[d],j)));
      },data,placement);
      auto old=both(create_cmp_eq(fresh,i(0)),flag(a.reduce,t));
      auto live=get(t,Live);
      auto p=get(t,Parent);
      auto saved=both(create_cmp_eq(fresh,i(0)),flag(c.valid,t));
      auto closing=both(old,create_cmp_eq(live,i(0)));
      for (int d=0;d<3;++d) {
        auto base=read(a.mean[d],p);
        auto seed=create_bit_cast(get(t,SeedX+d),PrimitiveType::f32);
        auto restored=plus(base,read(c.offset[d],t));
        auto returning=create_div(create_local_load(sum[d]),create_max(get_float32(1),create_local_load(mass)));
        auto donor=create_select(nonzero(create_local_load(mass)),returning,base);
        auto origin=create_select(old,read(a.x[d],t),
            create_select(fresh,seed,create_select(saved,restored,donor)));
        if (fit) origin=create_select(live,read(c.fitCells.answer[d],t),origin);
        write(a.mean[d],t,origin);
        when(closing,[&]{write(c.offset[d],t,minus(origin,base));});
        when(live,[&]{
          write(a.x[d],t,origin);
          write(a.trial[d],t,origin);
        });
      }
      write(c.valid,t,bit(both(create_cmp_ne(t,first),
            both(create_cmp_eq(live,i(0)),either(saved,closing)))));
      write(a.pending,t,bit(both(live,either(get(t,Wake),both(old,flag(a.pending,t))))));
      write(a.reduce,t,live);
      write(a.proof,t,i(0));
    });
  }

  Code install() {
    auto src=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    loop(i(0),arg(1),[&](V j) {
      write(c.book,j,create_global_load(create_external_ptr(src,{j})));
    });
    loop(i(0),i(slots),[&](V lane) {
      install_lane(lane);
    });
    loop(i(0),i(F),[&](V k) {
      write(a.dirty,k,packet(k,Replace));
      when(packet(k,Replace),[&]{
        for (auto v:a.change) write(v,k,get_float32(0));
      });
    });
    return build("cover_install",{Param::array(PrimitiveType::i32),integer()});
  }

  // One serial descent per selected occurrence. The pin fixes the path
  // domain. Its participation, nearest exposed ancestors and responses
  // are runtime reads, even for ordinals absent at first admission.
  Code walk(int pin,int count) {
    loop(i(0),i(slots),[&](V lane) {
      when(create_cmp_eq(read(a.pin,lane),i(pin)),[&]{
        auto first=mul(lane,i(width));
        loop(first,plus(first,i(count)),[&](V t){write(a.proof,t,i(0));});
      });
      when(both(create_cmp_eq(read(a.pin,lane),i(pin)),
                either(arg(0),activity(lane,SNodeOpType::is_active))),[&]{
        auto first=mul(lane,i(width));
        loop(first,plus(first,i(count)),[&](V t){
          when(flag(a.reduce,t),[&] {
            auto p=body(t,Ancestor);
            Vec carry{};
            V awake=either(arg(0),flag(a.pending,t));
            for (int d=0;d<3;++d) {
              carry[d]=minus(read(a.trial[d],p),read(a.x[d],p));
              awake=either(awake,nonzero(carry[d]));
            }
            when(awake,[&] {
              Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
              auto mass=fresh_sum();
              auto first=body(t,Begin),end=body(t,End);
              each(first,end,[&](V k,V w,V role) {
                add(mass,w);
                for (int d=0;d<3;++d) {
                  auto offset=create_select(create_cmp_eq(role,i(composition::self)),
                      read(a.change[d],k),minus(read(a.centre[d],k),read(a.x[d],t)));
                  add(sum[d],mul(w,offset));
                }
              });
              V moved=i(0),sent=i(0);
              for (int d=0;d<3;++d) {
                auto x=read(a.x[d],t);
                auto delta=create_div(create_local_load(sum[d]),create_local_load(mass));
                auto raw=plus(x,plus(delta,carry[d]));
                auto y=field::detail::publish_retained_float(*this,raw);
                write(a.trial[d],t,y);
                write(a.target[d],t,raw);
                write(a.carry[d],t,carry[d]);
                moved=either(moved,create_cmp_ne(x,y));
                sent=either(sent,nonzero(carry[d]));
              }
              write(a.proof,t,i(1));
              write(a.pending,t,bit(either(moved,sent)));
              when(moved,[&]{
                each(first,end,[&](V k,V,V role){
                  when(create_cmp_ne(role,i(composition::context)),[&]{
                    create_atomic_or(create_global_ptr(a.dirty,{k}),i(1));
                  });
                });
              });
            });
          });
        });
      });
    });
    return build("cover_pin_"+std::to_string(pin),{integer()});
  }

  // #594 ordered anchored reducer. Gather only affected packets. Keep
  // organizer-relative history separate from absolute publication.
  Code gather() {
    loop(i(0),i(F),[&](V k) {
      auto owner=packet(k,Owner);
      auto local=create_cmp_ne(owner,i(N));
      auto first=packet(k,First),end=packet(k,Last);
      auto tick=arg(0);
      V expires=i(0);
      for (auto v:a.change) expires=either(expires,nonzero(read(v,k)));
      auto dirty=either(flag(a.dirty,k),both(tick,either(arg(1),expires)));
      write(a.changed,k,i(0));
      write(a.finished,k,bit(dirty));
      write(a.dirty,k,i(0));
      when(both(dirty,create_cmp_lt(first,end)),[&] {
        auto anchor=word(at(first,3,rows));
        auto mass=fresh_sum();
        std::array<Vec,3> base{};
        std::array<Acc,3> sum{};
        auto sample=[&](V t,int j,int d) {
          auto v=(j==2 ? a.x : a.trial)[d];
          auto x=read(v,t);
          return j ? minus(x,read(v,owner)) : x;
        };
        for (int j=0;j<3;++j) for (int d=0;d<3;++d) {
          base[j][d]=sample(anchor,j,d);
          sum[j][d]=fresh_sum();
        }
        each(first,end,[&](V t,V w,V) {
          add(mass,w);
          for (int j=0;j<3;++j) for (int d=0;d<3;++d)
            add(sum[j][d],mul(w,minus(sample(t,j,d),base[j][d])));
        });
        auto m=create_local_load(mass);
        V changed=create_cmp_ne(m,read(a.mass,k));
        V impulse=expires;
        write(a.mass,k,m);
        for (int d=0;d<3;++d) {
          auto mean=[&](int j){return plus(base[j][d],create_div(create_local_load(sum[j][d]),m));};
          auto y=mean(0);
          changed=either(changed,create_cmp_ne(y,read(a.centre[d],k)));
          write(a.centre[d],k,y);
          auto delta=create_select(both(tick,local),minus(mean(1),mean(2)),get_float32(0));
          impulse=either(impulse,nonzero(delta));
          write(a.change[d],k,delta);
        }
        write(a.changed,k,plus(bit(changed),bit(impulse,2)));
      });
    });
    return build("cover_gather",{integer(),integer()});
  }

  Code commit() {
    loop(i(0),i(slots),[&](V lane) {
      auto first=mul(lane,i(width));
      auto awake=create_local_var(PrimitiveType::i32);
      create_local_store(awake,i(0));
      loop(first,plus(first,i(width)),[&](V t){
        when(flag(a.reduce,t),[&]{
          for (int d=0;d<3;++d) write(a.x[d],t,read(a.trial[d],t));
          each(body(t,Begin),body(t,End),[&](V k,V,V role){
            auto mask=create_select(create_cmp_eq(role,i(composition::self)),i(3),i(1));
            when(create_and(read(a.changed,k),mask),[&]{write(a.pending,t,i(1));});
          });
          when(flag(a.pending,t),[&]{create_local_store(awake,i(1));});
        });
      });
      select_lane(lane,create_local_load(awake));
    });
    return build("cover_commit",{});
  }

  Code observe(bool audit) {
    auto dst=create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto put=[&](V j,V x){create_global_store(create_external_ptr(dst,{j}),x);};
    loop(i(0),i(F),[&](V k){
      for (int d=0;d<3;++d) put(at(k,4,d),read(a.centre[d],k));
      put(at(k,4,3),read(a.mass,k));
      if (audit) put(plus(k,i(ordinary+14*N)),f(read(a.finished,k)));
      if (audit && studyCentre) {
        put(at(k,3,momentBase),read(c.anchor[0],k));
        put(at(k,3,momentBase+1),read(c.sum[0],k));
        put(at(k,3,momentBase+2),read(c.low[0],k));
      }
    });
    loop(i(0),i(N),[&](V t){
      for (int d=0;d<3;++d) put(at(t,3,4*F+d),read(a.x[d],t));
      if (audit) {
        int n=ordinary;
        for (auto v:{a.target,a.carry,c.offset}) for (auto leaf:v)
          put(at(t,14,n++),read(leaf,t));
        for (auto v:{a.proof,a.pending,c.valid})
          put(at(t,14,n++),f(read(v,t)));
        auto state=read(a.reduce,t);
        put(at(t,14,n++),localEdit ? create_bit_cast(state,PrimitiveType::f32) : f(state));
        put(at(t,14,n),f(frontier ? read(a.base,create_shr(t,i(3))) : body(t,Live)));
      }
    });
    if (audit) {
      loop(i(0),i(F),[&](V k) {
        for (int d=0;d<3;++d) put(at(k,3,diagnostic+d),read(a.change[d],k));
      });
      loop(i(0),arg(1),[&](V j) {
        auto value=word(j);
        put(plus(i(diagnostic+3*F),j),frontier ? create_bit_cast(value,PrimitiveType::f32) : f(value));
      });
      if (frontier) {
        int offset=diagnostic+3*F+limit;
        loop(i(0),i(pinLimit),[&](V j){
          put(plus(i(offset),j),f(read(c.length,plus(j,i(1)))));
        });
        loop(i(0),i(slots*pinLimit),[&](V j){
          put(plus(i(offset+pinLimit),j),f(read(c.queue,j)));
        });
      }
    }
    std::vector<Param> params{Param::array(PrimitiveType::f32)};
    if (audit) params.push_back(integer());
    return build(audit ? "cover_audit" : "cover_observe",params);
  }
};
} // namespace cover
