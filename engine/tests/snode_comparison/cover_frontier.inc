// Alternative to the dense #615 control. This uses the device range
// bound and combined weighted displacement from #613. The declarations
// give the walk its path domain. Shares and group ends are edit data.
namespace cover {
struct Frontier:EmitCover {
  using EmitCover::EmitCover;
  V push(SNode *list,int index,V value) {
    auto n=create_atomic_add(create_global_ptr(c.counts,{i(index)}),i(1));
    write(list,n,value);
    return n;
  }
  void dirty(V k) {
    auto old=create_atomic_or(create_global_ptr(a.dirty,{k}),i(1));
    when(create_cmp_eq(old,i(0)),[&]{push(c.changedKeys,0,k);});
  }
  // Patch invitations run on a single lane. During parallel finish
  // several fields and several bodies can all invite the same lane.
  bool competing{};
  void invite(V lane) {
    auto prior=competing ? create_atomic_or(create_global_ptr(a.members,{lane}),i(1))
                         : read(a.members,lane);
    when(create_cmp_eq(prior,i(0)),[&]{
      auto pin=read(a.pin,lane);
      auto n=competing ? create_atomic_add(create_global_ptr(c.length,{pin}),i(1))
                       : read(c.length,pin);
      write(c.queue,plus(mul(minus(pin,i(1)),i(slots)),n),lane);
      if (!competing) {
        write(c.length,pin,plus(n,i(1)));
        write(a.members,lane,i(1));
      }
    });
  }
  void wake(V t) {
    if (competing) create_atomic_or(create_global_ptr(a.pending,{t}),i(1));
    else write(a.pending,t,i(1));
    invite(create_shr(t,i(3)));
  }
  Code patch() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto load=[&](V j){return create_global_load(create_external_ptr(data,{j}));};
    int base=localEdit ? 6 : 5;
    auto changed=plus(i(base),load(i(1))),notices=plus(changed,load(i(2)));
    auto headers=plus(notices,load(i(3)));
    // Donors exist only in this edit, after the notices and optional
    // header pairs. Book patches always occupy the packet tail.
    auto placement=localEdit ? plus(headers,mul(load(i(5)),i(2))) : headers;
    auto start=minus(arg(1),mul(load(i(0)),i(2)));
    loop(i(0),load(i(0)),[&](V j) {
      auto at=plus(start,mul(i(2),j));
      write(c.book,load(at),load(plus(at,i(1))));
    });
    loop(i(base),changed,[&](V j){
      auto pos=load(j);
      auto lane=localEdit ? load(pos) : pos;
      when(word(mul(lane,i(2)),1),[&]{write(a.members,lane,i(0));});
      if (localEdit) {
        // The patch carries temporary geometry just for declared paths
        // in this lane. Header pairs follow all geometry installs.
        auto count=load(plus(pos,i(1)));
        install_geometry(lane,count,[&](V t,int d)->V {
          if (d==Wake) return i(0);
          int off=d==Live ? 0 : d==Parent ? 1 : d-SeedX+2;
          return load(plus(plus(pos,i(2+off)),mul(minus(t,mul(lane,i(width))),i(7))));
        },data,placement);
      } else install_lane(lane,data,placement);
    });
    if (localEdit) loop(i(0),load(i(5)),[&](V j){
      auto pos=plus(headers,mul(j,i(2)));
      write(a.reduce,load(pos),load(plus(pos,i(1))));
    });
    loop(i(0),i(1),[&](V) {
      // Only a roster removal can leave a queued address invalid.
      // Repack those lists from live participants. Ordinary cover edits
      // preserve their pending page and append just the notified rows.
      when(load(i(4)),[&]{
        for (int p=1;p<=pinLimit;++p) write(c.length,i(p),i(0));
        loop(i(0),load(i(4)),[&](V j) {
          auto lane=word(j,members);
          write(a.members,lane,i(0));
          auto first=mul(lane,i(width));
          loop(first,plus(first,i(width)),[&](V t) {
            when(both(flag(a.reduce,t),flag(a.pending,t)),[&]{invite(lane);});
          });
        });
      });
      loop(notices,headers,[&](V j){wake(load(j));});
      loop(changed,notices,[&](V j) {
        auto k=load(j);
        for (auto v:a.change) write(v,k,get_float32(0));
        dirty(k);
      });
    });
    if (fit) loop(i(0),i(N),[&](V t){
      write(c.fitCells.active,t,read(c.fitCells.mode,t));
    });
    return build("frontier_patch",{Param::array(PrimitiveType::i32),integer()});
  }

  // TwoSum correction at the shared addition as in delta_walk.inc.
  void contribute(V k,int d,V term) {
    auto x=create_atomic_add(create_global_ptr(a.moment[d],{k}),term);
    auto y=plus(x,term);
    auto z=minus(y,x);
    auto err=plus(minus(x,minus(y,z)),minus(term,z));
    when(nonzero(err),[&]{create_atomic_add(create_global_ptr(c.error[d],{k}),err);});
  }
  void send(V lane) {
    Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
    auto touched=create_local_var(PrimitiveType::i32);
    create_local_store(touched,i(0));
    each(cover::compact ? word(lane,starts) : at(lane,sendMax,sendBase),word(lane,ends),[&](V t,V w,V tag){
      auto last=create_cmp_ge(tag,i(F));
      auto k=create_select(last,minus(tag,i(F)),tag);
      V any=i(0);
      for (int d=0;d<3;++d) {
        auto dx=minus(read(a.trial[d],t),read(a.x[d],t));
        any=either(any,nonzero(dx));
        add(sum[d],mul(w,dx));
      }
      when(any,[&]{create_local_store(touched,i(1));});
      when(last,[&] {
        when(either(arg(0),create_local_load(touched)),[&]{
          dirty(k);
          when(both(create_local_load(touched),create_cmp_eq(packet(k,Owner),i(N))),[&]{
            for (int d=0;d<3;++d) contribute(k,d,create_local_load(sum[d]));
          });
        });
        for (auto v:sum) create_local_store(v,get_float32(0));
        create_local_store(touched,i(0));
      });
    });
  }
  Code walk(int pin,const std::vector<int> &parents,const warm::Tool &tool) {
    const int count=int(parents.size());
    const bool leaf=count==1;
    require(!leaf || tool.parents.empty(),"missing paths");
    auto size=create_local_var(PrimitiveType::i32);
    create_local_store(size,create_select(arg(0),arg(2),read(c.length,i(pin))));
    if (!fit) write(c.length,i(pin),i(0));
    loop(i(0),create_local_load(size),[&](V index) {
      auto lane=create_select(arg(0),word(plus(index,arg(1)),members),
                              read(c.queue,plus(index,i((pin-1)*slots))));
      if (!fit) {
        write(a.members,lane,i(0));
        write(a.base,lane,arg(3));
      } // visit stamp, never a motion input
      auto base=mul(lane,i(width));
      // The constituent offsets and repeated parent pattern survive
      // every cover. Decide once per lane which connectors carry.
      std::map<int,V> nearest;
      nearest[-1]=i(N);
      for (int parent:parents) if (!nearest.count(parent)) {
        auto j=plus(base,i(parent));
        nearest[parent]=create_select(flag(a.reduce,j),j,nearest.at(parents[parent]));
      }
      loop(base,plus(base,i(count)),[&](V t){
        when(flag(a.reduce,t),[&] {
          V p=i(N);
          for (int j=1;j<count;++j)
            p=create_select(create_cmp_eq(t,plus(base,i(j))),nearest.at(parents[j]),p);
          // On the fitted path, stage a local response. Do not consume
          // the queue or enter any displacement before all claims fit.
          if (fit) {
            write(c.fitCells.parent,t,p);
            write(c.fitCells.visited,t,i(1));
          }
          Vec carry{};
          V awake=either(arg(0),flag(a.pending,t));
          for (int d=0;d<3;++d) {
            carry[d]=leaf ? get_float32(0) : minus(read(a.trial[d],p),read(a.x[d],p));
            awake=either(awake,nonzero(carry[d]));
          }
          if (fit) awake=either(either(arg(0),flag(a.pending,t)),create_cmp_ne(p,i(N)));
          when(awake,[&] {
            Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
            auto owner=create_local_var(PrimitiveType::i32);
            create_local_store(owner,i(-1));
            V descriptor=localEdit ? read(a.reduce,t) : nullptr;
            auto first=localEdit ? create_and(descriptor,i(rowMask)) : body(t,Begin);
            V head=localEdit && !leaf ? word(first,rows) : nullptr;
            if (leaf) {
              for (int j=0;j<=int(tool.member_of.size());++j) {
                auto row=cover::compact ? word(first,rows+j) : word(at(t,readMax,rows+j));
                auto k=create_and(row,i(1023));
                for (int d=0;d<3;++d)
                  add(sum[d],mul(get_float32(float(*tool.mass)),minus(read(a.centre[d],k),read(a.x[d],t))));
              }
            } else each(first,localEdit ? plus(first,create_shr(head,i(lengthShift)))
                                        : body(t,End),[&](V k,V w,V role) {
              auto self=create_cmp_eq(localEdit ? create_and(role,i(3)) : role,i(composition::self));
              when(self,[&]{create_local_store(owner,k);});
              for (int d=0;d<3;++d) {
                auto dx=create_select(self,read(a.change[d],k),
                    minus(read(a.centre[d],k),read(a.x[d],t)));
                add(sum[d],mul(w,dx));
              }
            });
            V divisor;
            if (leaf) divisor=get_float32(float(*tool.mass*(1+tool.member_of.size())));
            else {
              V total=localEdit ? create_shr(descriptor,i(rowBits)) : word(t,totals);
              if (localEdit && wide)
                total=plus(total,mul(create_and(create_shr(head,i(10)),i(255)),i(1<<lowBits)));
              divisor=f(total);
            }
            V moved=i(0),sent=i(0);
            for (int d=0;d<3;++d) {
              auto x=read(a.x[d],t);
              auto delta=create_div(create_local_load(sum[d]),divisor);
              if (fit) {
                write(c.fitCells.delta[d],t,delta);
                continue;
              }
              auto raw=plus(x,plus(delta,carry[d]));
              auto y=field::detail::publish_retained_float(*this,raw);
              write(a.trial[d],t,y);
              write(a.target[d],t,raw);
              write(a.carry[d],t,carry[d]);
              moved=either(moved,create_cmp_ne(x,y));
              sent=either(sent,nonzero(carry[d]));
            }
            if (fit) {
              write(c.fitCells.organizer,t,create_local_load(owner));
              return;
            }
            auto k=create_local_load(owner);
            if (!leaf) when(create_cmp_ge(k,i(0)),[&]{
              V due=moved;
              for (auto v:a.change) due=either(due,nonzero(read(v,k)));
              when(due,[&]{dirty(k);});
            });
            write(a.proof,t,arg(3));
            write(a.pending,t,i(0));
            when(either(moved,sent),[&]{push(c.commits,1,t);});
          });
        });
      });
      if (!fit) send(lane);
    });
    return build("frontier_walk_"+std::to_string(pin),{integer(),integer(),integer(),integer()});
  }

  void finish_point(V k,V owner,V first,V end,V edit) {
    auto local=create_cmp_ne(owner,i(N));
    // Reconstruction and local packets use current ordered sources.
    // Ordinary shared updates only consume the accumulated displacement.
    when(either(local,edit),[&] {
      auto anchor=create_and(word(first,rows),i(1023));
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
      when(edit,[&]{write(a.mass,k,m);});
      V changed=i(0),impulse=i(0);
      for (int d=0;d<3;++d) {
        auto mean=[&](int j){return plus(base[j][d],create_div(create_local_load(sum[j][d]),m));};
        auto y=mean(0);
        changed=either(changed,create_cmp_ne(y,read(a.centre[d],k)));
        write(a.centre[d],k,y);
        auto delta=create_select(edit,get_float32(0),minus(mean(1),mean(2)));
        impulse=either(impulse,either(nonzero(read(a.change[d],k)),nonzero(delta)));
        write(a.change[d],k,delta);
        when(edit,[&] {
          // Retain moment relative to the fixed first-source anchor of
          // this membership epoch. No absolute-position product at edit.
          write(c.sum[d],k,create_local_load(sum[0][d]));
          write(c.low[d],k,get_float32(0));
          write(c.anchor[d],k,base[0][d]);
        });
      }
      write(a.changed,k,bit(changed));
      when(both(local,impulse),[&]{wake(owner);});
    });
    when(both(create_cmp_eq(edit,i(0)),create_cmp_eq(owner,i(N))),[&] {
      auto mass=read(a.mass,k);
      V changed=i(0);
      for (int d=0;d<3;++d) {
        auto x=read(c.sum[d],k),delta=read(a.moment[d],k);
        auto hi=plus(x,delta),b=minus(hi,x);
        auto err=plus(minus(x,minus(hi,b)),minus(delta,b));
        auto lo=plus(read(c.low[d],k),plus(err,read(c.error[d],k)));
        auto next=plus(hi,lo),z=minus(next,hi);
        auto rest=plus(minus(hi,minus(next,z)),minus(lo,z));
        write(c.sum[d],k,next);
        write(c.low[d],k,rest);
        write(c.error[d],k,get_float32(0));
        write(a.moment[d],k,get_float32(0));
        auto y=plus(read(c.anchor[d],k),create_div(next,mass));
        changed=either(changed,create_cmp_ne(y,read(a.centre[d],k)));
        write(a.centre[d],k,y);
      }
      write(a.changed,k,bit(changed));
    });
    when(both(create_cmp_eq(edit,i(0)),flag(a.changed,k)),[&] {
      when(local,[&]{wake(owner);});
      loop(first,word(k,receivers),[&](V j){wake(create_and(word(j,rows),i(1023)));});
    });
  }
  Code finish_pending() {
    competing=parallelFinish;
    auto publish=[&] {
      loop(i(0),read(c.counts,i(0)),[&](V j) {
        auto k=read(c.changedKeys,j);
        finish_point(k,packet(k,Owner),packet(k,First),packet(k,Last),arg(0));
        write(a.dirty,k,i(0));
        write(a.finished,k,arg(1));
      });
      // Old positions must survive the final relative-history read.
      loop(i(0),read(c.counts,i(1)),[&](V j) {
        auto t=read(c.commits,j);
        for (int d=0;d<3;++d) write(a.x[d],t,read(a.trial[d],t));
        wake(t);
      });
      for (int j:{0,1}) write(c.counts,i(j),i(0));
    };
    // Top-level range tasks are ordered within one compiled launch.
    // The last task clears counts only after both ranges have drained.
    if (parallelFinish) publish();
    else loop(i(0),i(1),[&](V){publish();});
    return build("frontier_finish",{integer(),integer()});
  }
};
} // namespace cover
