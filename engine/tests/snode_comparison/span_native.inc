// Included inside cover. The study compiles a single sphere at its
// origin per definition, all at the root scale. Only the span test and
// ray parameter use double. Motion and publication stay in FP32.
constexpr int stageWords=12;
constexpr int claimWords=9,passWords=8,blockerWords=11,replayWords=5;
int replay_start() { return 2+claimWords*N+blockerWords*N+5; }
struct Placement:Frontier {
  FitCells &z;
  // Optional final-pass diagnostic. Replayed XYZ and blocker already
  // occupy the ordinary claim record, even when the guard refuses.
  ArgLoadStmt *replayTrace{};
  void replay_word(V slot,int column,V value) {
    auto j=at(slot,replayWords,replay_start()+column);
    create_global_store(create_external_ptr(replayTrace,{j}),value);
  }
  Placement(engine::Runtime &r,Cells &c):Frontier(r,c),z(c.fitCells) {}
  using Var=AllocaStmt *;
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

  // Stage a complete proposed cover before installing any changed
  // descriptors. Donors, hidden origins and offsets come from live cells.
  Code stage() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    auto get=[&](V j){return create_global_load(create_external_ptr(data,{j}));};
    loop(i(0),i(1),[&](V){
      loop(i(0),i(N),[&](V t){
        auto item=[&](int d){return get(at(t,stageWords,d));};
        auto value=[&](int d){return create_bit_cast(item(d),PrimitiveType::f32);};
        auto mode=item(0),p=item(1);
        write(z.mode,t,mode);
        write(z.parent,t,p);
        write(z.visited,t,i(0));
        Acc sum{fresh_sum(),fresh_sum(),fresh_sum()};
        auto mass=fresh_sum();
        loop(item(2),item(3),[&](V j){
          auto index=mul(i(2),j);
          V donor=get(index),weight=f(get(plus(index,i(1))));
          add(mass,weight);
          for (int d=0;d<3;++d) add(sum[d],mul(weight,read(a.x[d],donor)));
        });
        for (int d=0;d<3;++d) {
          auto base=read(z.origin[d],p);
          auto w=load(mass);
          auto mean=create_div(load(sum[d]),create_max(w,get_float32(1)));
          auto x=create_select(flag(c.valid,t),plus(base,read(c.offset[d],t)),
                               create_select(nonzero(w),mean,base));
          x=create_select(item(4),value(5+d),x);
          x=create_select(equal(mode,i(1)),read(a.x[d],t),x);
          write(z.origin[d],t,x);
          write(z.direction[d],t,value(8+d));
        }
      });
    });
    return build("span_stage",{Param::array(PrimitiveType::i32),integer()});
  }

  // An ordinary request and its carried start are in the same frame.
  // An inactive parent sentinel contributes exactly zero.
  Vec request(V t,V edit,V all) {
    auto p=read(z.parent,t);
    auto moving=both(flag(z.visited,t),different(p,i(N)));
    auto awake=either(all,flag(a.pending,t));
    Vec carry{},q{};
    for (int d=0;d<3;++d) {
      carry[d]=create_select(moving,minus(read(z.answer[d],p),read(a.x[d],p)),get_float32(0));
      awake=either(awake,nonzero(carry[d]));
    }
    write(z.awake,t,bit(awake));
    for (int d=0;d<3;++d) {
      auto x=read(a.x[d],t);
      auto raw=plus(x,plus(read(z.delta[d],t),carry[d]));
      auto y=field::detail::publish_retained_float(*this,raw);
      q[d]=create_select(edit,read(z.origin[d],t),create_select(awake,y,x));
      write(z.shift[d],t,carry[d]);
      write(z.raw[d],t,raw);
      when(equal(edit,i(0)),[&]{
        write(z.direction[d],t,minus(plus(x,carry[d]),q[d]));
      });
    }
    return q;
  }
  V stationary(V t,V edit,Vec q) {
    V same=i(1);
    for (int d=0;d<3;++d) same=both(same,equal(q[d],read(a.x[d],t)));
    return create_select(edit,bit(equal(read(z.mode,t),i(1))),bit(same));
  }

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
  void reserve(V t,Vec q,V confined,Var failure) {
    Vec start{},ray{};
    for (int d=0;d<3;++d) {
      start[d]=d64(q[d]);
      ray[d]=d64(read(z.direction[d],t));
    }
    auto norm=dot(ray,ray);
    auto fixedDistance=real(4.*spanRadius*spanRadius);
    auto time=var(real(0),PrimitiveType::f64);
    auto search=get_loop_guard(create_while_true());
    Vec y{},exact{};
    V invalid=i(0);
    for (int d=0;d<3;++d) {
      exact[d]=plus(start[d],mul(load(time),ray[d]));
      auto moved=field::detail::publish_retained_float(*this,f(exact[d]));
      y[d]=create_select(equal(load(time),real(0)),q[d],moved);
      write(z.answer[d],t,y[d]);
      invalid=either(invalid,create_logical_not(field::detail::supported_real(*this,y[d],false)));
    }
    when(invalid,[&]{
      create_local_store(failure,plus(t,i(1)));
      create_break();
    });
    auto blocked=var(i(0)),exit=var(load(time),PrimitiveType::f64);
    loop(i(0),i(N),[&](V j){
      when(flag(z.claim,j),[&]{
        Vec delta{},rounded{};
        for (int d=0;d<3;++d) {
          auto c=d64(read(z.answer[d],j));
          delta[d]=minus(exact[d],c);
          rounded[d]=minus(d64(y[d]),c);
        }
        V distance2=fixedDistance;
        if (c.radius) {
          auto distance=plus(d64(read(c.radius,t)),d64(read(c.radius,j)));
          distance2=mul(distance,distance);
        }
        auto inside=less(dot(delta,delta),distance2);
        auto overlaps=less(dot(rounded,rounded),distance2);
        when(either(inside,overlaps),[&]{
          write(z.blocker,t,j);
          write(z.hits,t,plus(read(z.hits,t),i(1)));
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
    when(either(confined,equal(norm,real(0))),[&]{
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

  // One classification flip ends a pass. Two consecutive flips of
  // the same slot restore the entire starting claim set. Also compare
  // all three raw request components on the repeated held pass.
  struct Cycle {
    Var previous{},last{},installed{},replacements{},rechecks{};
    Acc raw{};
  };
  struct Trial {
    Var x{},blocker{},hits{};
    V watched{};
  };

  // Replay earlier slots in order. Keep every stationary
  // reservation (including sleepers), plus the proposed replacement.
  // Recheck even an earlier return to its own original centre.
  void recheck(V child,V all,Var failure,Var rechecks) {
    loop(i(0),child,[&](V t){
      when(equal(read(z.fixed,t),i(0)),[&]{write(z.claim,t,i(0));});
    });
    loop(i(0),child,[&](V t){
      when(both(flag(z.mode,t),equal(load(failure),i(0))),[&]{
        auto q=request(t,i(0),all);
        when(equal(stationary(t,i(0),q),i(0)),[&]{
          Vec prior{};
          for (int d=0;d<3;++d) prior[d]=read(z.answer[d],t);
          if (replayTrace) {
            replay_word(t,1,f(read(z.blocker,t)));
            for (int d=0;d<3;++d) replay_word(t,2+d,prior[d]);
          }
          add(rechecks,i(1));
          write(z.claim,t,i(0));
          write(z.hits,t,i(0));
          write(z.blocker,t,i(-1));
          reserve(t,q,i(0),failure);
          write(z.claim,t,i(1));
          V same=equal(load(failure),i(0));
          for (int d=0;d<3;++d) same=both(same,equal(prior[d],read(z.answer[d],t)));
          if (replayTrace) replay_word(t,0,create_select(same,get_float32(1),get_float32(-1)));
          when(create_logical_not(same),[&]{create_local_store(failure,i(N+2));});
        });
      });
    });
  }

  // Only the experimental alternative may install a different trial
  // result. The ordinary trial already excluded just this child.
  void replace(V t,V all,Var failure,Cycle &cycle) {
    auto repeated=both(equal(load(cycle.previous),t),equal(load(cycle.last),t));
    for (int d=0;d<3;++d)
      repeated=both(repeated,equal(load(cycle.raw[d]),read(z.raw[d],t)));
    when(both(repeated,equal(load(failure),i(0))),[&]{
      create_local_store(cycle.installed,t);
      create_local_store(cycle.previous,i(-1));
      create_local_store(cycle.last,i(-1));
      add(cycle.replacements,i(1));
      write(z.fixed,t,i(0));
      recheck(t,all,failure,cycle.rechecks);
    });
  }

  // Candidate only. All other established claims stay in place. The
  // ordinary search writes scratch and keeps its own failure status.
  V try_return(V t,Vec q,V hold,V edit,V confined,Var searches,Var matches,
               Trial &trial,Cycle &cycle,V all,Var failure) {
    auto result=var(hold);
    auto child=both(equal(edit,i(0)),different(read(z.parent,t),i(N)));
    auto leaving=both(flag(z.fixed,t),equal(hold,i(0)));
    when(both(child,leaving),[&]{
      add(searches,i(1));
      auto rejected=var(i(0));
      write(z.claim,t,i(0));
      reserve(t,q,confined,rejected);
      write(z.claim,t,i(1));
      Vec fitted{};
      for (int d=0;d<3;++d) fitted[d]=read(z.answer[d],t);
      if (trial.x) when(equal(t,trial.watched),[&]{
        create_local_store(trial.x,fitted[0]);
        create_local_store(trial.blocker,read(z.blocker,t));
        create_local_store(trial.hits,read(z.hits,t));
      });
      when(both(equal(load(rejected),i(0)),stationary(t,edit,fitted)),[&]{
        add(matches,i(1));
        create_local_store(result,i(1));
      });
      if (cycle.installed) when(both(equal(load(rejected),i(0)),equal(load(result),i(0))),[&]{
        replace(t,all,failure,cycle);
      });
      // A discarded fit cannot contribute to descendant carry.
      auto restore=[&]{for (int d=0;d<3;++d) write(z.answer[d],t,read(a.x[d],t));};
      if (cycle.installed) when(different(load(cycle.installed),t),restore);
      else restore();
    });
    return load(result);
  }

  // One deterministic serial range after all per-definition walks. A
  // fitted ancestor may change whether a descendant requests zero world
  // motion. Reclassify before committing any tentative reservation.
  Code solve(bool all,int traceWords,bool retainChild,bool replaceChild) {
    auto dst=create_ndarray_arg_load({0},PrimitiveType::f32,1,0);
    auto put=[&](V j,V x){create_global_store(create_external_ptr(dst,{j}),x);};
    auto edit=equal(arg(1),i(1)),confined=equal(arg(1),i(3));
    auto watched=traceWords ? arg(2) : nullptr;
    if (replaceChild && traceWords==blockerWords) replayTrace=dst;
    loop(i(0),i(1),[&](V){
      auto failure=var(i(0)),again=var(i(1)),passes=var(i(0));
      Cycle cycle;
      if (replaceChild)
        cycle={var(i(-1)),var(i(-1)),var(i(-1)),var(i(0)),var(i(0)),
               {fresh_sum(),fresh_sum(),fresh_sum()}};
      auto searches=retainChild ? var(i(0)) : nullptr;
      auto matches=retainChild ? var(i(0)) : nullptr;
      loop(i(0),i(N),[&](V t){
        when(equal(edit,i(0)),[&]{write(z.mode,t,read(z.active,t));});
        when(flag(z.mode,t),[&]{
          auto q=request(t,edit,i(all));
          for (int d=0;d<3;++d) write(z.answer[d],t,q[d]);
          write(z.fixed,t,stationary(t,edit,q));
        });
      });
      {
        auto round=get_loop_guard(create_while_true());
        when(equal(load(again),i(0)),[&]{create_break();});
        when(create_cmp_ge(load(passes),i(N)),[&]{
          create_local_store(failure,i(N+1));
          create_break();
        });
        add(passes,i(1));
        Trial trial;
        if (traceWords==blockerWords) trial={fresh_sum(),var(i(-1)),var(i(-1)),watched};
        auto trace=[&](int column,V value){
          put(at(minus(load(passes),i(1)),traceWords,2+claimWords*N+column),value);
        };
        if (traceWords) trace(3,get_float32(-1));
        if (replaceChild) create_local_store(cycle.installed,i(-1));
        create_local_store(again,i(0));
        create_local_store(failure,i(0));
        loop(i(0),i(N),[&](V t){
          if (replayTrace) replay_word(t,0,get_float32(0));
          auto hold=both(flag(z.mode,t),flag(z.fixed,t));
          write(z.claim,t,bit(hold));
          write(z.hits,t,i(0));
          write(z.blocker,t,i(-1));
          when(hold,[&]{
            for (int d=0;d<3;++d) write(z.answer[d],t,read(a.x[d],t));
          });
        });
        loop(i(0),i(N),[&](V t){
          // A break in this nested range would leave the outer solve
          // loop. Skip the rest of the range once a rebuild is needed.
          auto ready=both(flag(z.mode,t),equal(load(again),i(0)));
          if (replaceChild) ready=both(ready,equal(load(failure),i(0)));
          when(ready,[&]{
            auto q=request(t,edit,i(all));
            auto hold=stationary(t,edit,q);
            // Capture the earlier fit before replay can overwrite it.
            if (traceWords) when(equal(t,watched),[&]{
              auto p=read(z.parent,t);
              trace(0,read(z.raw[0],p));
              trace(1,read(z.answer[0],p));
              trace(2,f(read(z.blocker,p)));
              trace(3,f(read(z.claim,t)));
              trace(4,read(z.delta[0],t));
              trace(5,read(z.raw[0],t));
            });
            if (retainChild)
              hold=try_return(t,q,hold,edit,confined,searches,matches,trial,cycle,i(all),failure);
            when(different(hold,read(z.fixed,t)),[&]{
              // All reservations reflect the old stationary set. Restart
              // before this body or any later mover can search against it.
              if (replaceChild) {
                create_local_store(cycle.previous,load(cycle.last));
                create_local_store(cycle.last,t);
                when(flag(z.fixed,t),[&]{
                  for (int d=0;d<3;++d) create_local_store(cycle.raw[d],read(z.raw[d],t));
                });
              }
              write(z.fixed,t,hold);
              create_local_store(again,i(1));
            });
            auto search=both(equal(hold,i(0)),equal(load(again),i(0)));
            if (replaceChild) search=both(search,different(load(cycle.installed),t));
            when(search,[&]{
              // The claim set is immutable throughout the search.
              // Refuse a stale self claim before reading any blockers.
              auto claimed=flag(z.claim,t);
              when(claimed,[&]{create_local_store(failure,minus(i(-1),t));});
              when(create_logical_not(claimed),[&]{
                reserve(t,q,confined,failure);
                write(z.claim,t,i(1));
              });
            });
          });
        });
        if (traceWords) when(different(watched,i(N)),[&]{
          trace(6,f(read(z.fixed,watched)));
          trace(7,f(load(failure)));
          if (traceWords==blockerWords) {
            trace(8,load(trial.x));
            trace(9,f(load(trial.blocker)));
            trace(10,f(load(trial.hits)));
          }
        });
      }
      put(i(0),f(load(failure)));
      put(i(1),f(load(passes)));
      if (retainChild) {
        int counts=2+claimWords*N+traceWords*N;
        put(i(counts),f(load(searches)));
        put(i(counts+1),f(load(matches)));
        if (replaceChild) {
          put(i(counts+2),f(load(cycle.replacements)));
          put(i(counts+3),f(load(cycle.rechecks)));
          if (replayTrace) put(i(counts+4),f(load(cycle.installed)));
        }
      }
      loop(i(0),i(N),[&](V t){
        auto out=[&](int j,V x){put(at(t,claimWords,2+j),x);};
        out(0,f(read(z.fixed,t)));
        out(1,f(read(z.hits,t)));
        out(2,f(read(z.blocker,t)));
        for (int d=0;d<3;++d) {
          out(3+d,read(z.answer[d],t));
          out(6+d,create_select(edit,read(z.origin[d],t),read(z.raw[d],t)));
        }
      });
    });
    std::vector<Param> params{Param::array(PrimitiveType::f32),integer()};
    if (traceWords) params.push_back(integer());
    return build("span_solve",params);
  }

  // Detached control on a freshly admitted study. Translate the
  // entire trial frame exactly, then use the native local reducer.
  Code translation() {
    loop(i(0),i(1),[&](V){
      loop(i(0),i(N),[&](V t){
        write(a.trial[0],t,plus(read(a.x[0],t),get_float32(1)));
      });
      auto k=arg(0);
      finish_point(k,packet(k,Owner),packet(k,First),packet(k,Last),i(0));
    });
    return build("rigid_span_control",{integer()});
  }

  Code accept() {
    loop(i(0),i(1),[&](V){
      for (int pin=1;pin<=pinLimit;++pin) write(c.length,i(pin),i(0));
      loop(i(0),i(slots),[&](V lane){
        auto first=mul(lane,i(width));
        auto seen=var(i(0));
        loop(first,plus(first,i(width)),[&](V t){
          when(flag(z.visited,t),[&]{
            write(z.visited,t,i(0));
            create_local_store(seen,i(1));
            when(flag(z.awake,t),[&]{
              V moved=i(0),sent=i(0);
              for (int d=0;d<3;++d) {
                auto y=read(z.answer[d],t),carry=read(z.shift[d],t);
                write(a.trial[d],t,y);
                write(a.target[d],t,read(z.raw[d],t));
                write(a.carry[d],t,carry);
                moved=either(moved,different(y,read(a.x[d],t)));
                sent=either(sent,nonzero(carry));
              }
              auto k=read(z.organizer,t);
              when(create_cmp_ge(k,i(0)),[&]{
                V due=moved;
                for (auto v:a.change) due=either(due,nonzero(read(v,k)));
                when(due,[&]{dirty(k);});
              });
              write(a.proof,t,arg(1));
              write(a.pending,t,i(0));
              when(either(moved,sent),[&]{push(c.commits,1,t);});
            });
          });
        });
        when(load(seen),[&]{
          write(a.members,lane,i(0));
          write(a.base,lane,arg(1));
          send(lane);
        });
      });
    });
    return build("span_accept",{integer(),integer()});
  }
};
