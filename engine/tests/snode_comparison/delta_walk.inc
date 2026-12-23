  // All predicates below are native. The recipe determines which field
  // flags a group can read. No scheduling data comes back from the host.
  std::set<int> related(const Run &run,bool sources) {
    auto &p=recipe.parts[run.bodies.front()];
    std::set<int> keys;
    for (int k=p.begin;k<p.end;++k) {
      auto &e=recipe.edges[k];
      if (e.role==source || (!sources && e.role==context)) keys.insert(e.field);
    }
    return keys;
  }
  V any(SNode *flags,const std::set<int> &keys) {
    V value=i(0);
    for (int key:keys) value=create_logical_or(value,flag(flags,i(key)));
    return value;
  }
  V different(const Triple &left,const Triple &right,V t) {
    V value=i(0);
    for (int axis=0;axis<3;++axis)
      value=create_logical_or(value,create_cmp_ne(read(left[axis],t),read(right[axis],t)));
    return value;
  }
  void motion(V lane,V base) {
    auto init=create_cmp_eq(arg(1),i(2));
    auto audit=arg(4);
    // Many source ordinals can move together. Flag the destination
    // globally only once per contributing occurrence.
    std::map<int,AllocaStmt *> changed;
    if (!a.retained()) for (auto &credit:credits) {
      auto v=create_local_var(PrimitiveType::i32);
      create_local_store(v,i(0));
      changed.emplace(credit.first,v);
    }
    for (auto &run:plan.runs) {
      auto fields=related(run,true);
      loop(i(0),i(int(run.bodies.size())),[&](V n) {
        auto position=offset(run,n,[](int j){return j;});
        auto t=plus(base,position);
        auto parent=plus(base,offset(run,n,[&](int j){return recipe.parts[j].parent;}));
        bool child=run.bodies.front()!=0;
        when(audit,[&]{write(a.proof,t,i(0));});
        // An unevaluated trial already equals the retained pose. Only
        // admission needs to seed it before the first gather.
        when(init,[&] {
          when(flag(a.reduce,t),[&] {
            for (int axis=0;axis<3;++axis) write(a.trial[axis],t,read(a.x[axis],t));
          });
        });
        if (a.retained() && !a.rebuild()) when(create_logical_and(init,flag(a.reduce,t)),[&]{accumulate(run,n,t);});
        auto carry=child ? different(a.trial,a.x,parent) : i(0);
        auto needed=create_logical_or(flag(a.pending,t),carry);
        when(create_logical_and(create_cmp_eq(init,i(0)),needed),[&] {
          evaluate(run,n,position,t,parent,i(0));
          when(audit,[&]{write(a.proof,t,i(1));});
          auto moved=different(a.trial,a.x,t);
          write(a.pending,t,plus(bit(moved,displaced),bit(carry,incoming)));
          when(moved,[&] {
            if (recipe.parts[run.bodies.front()].width) write(a.reduce,t,i(1));
            if (child) write(a.reduce,parent,i(1));
            if (a.retained()) accumulate(run,n,t);
            else for (int field:fields) create_local_store(changed.at(field),i(1));
          });
        });
      });
    }
    for (auto &entry:changed) when(create_local_load(entry.second),[&] {
      create_atomic_or(create_global_ptr(a.dirty,{i(entry.first)}),i(1));
    });
    for (auto &run:plan.runs) if (recipe.parts[run.bodies.front()].width)
      loop(i(0),i(int(run.bodies.size())),[&](V n) {
        auto t=plus(base,offset(run,n,[](int j){return j;}));
        auto branch=create_if(flag(a.reduce,t));
        {
          auto yes=get_if_guard(branch,true);
          local_packet(run,n,base,init);
          when(audit,[&]{mark(a.proof,t,2);});
        }
        {
          // No relative change this tick. Retire an old self input
          // without reading the children again, and recheck on expiry.
          auto no=get_if_guard(branch,false);
          when(create_cmp_eq(init,i(0)),[&] {
            for (int axis=0;axis<3;++axis) {
              auto zero=get_float32(0);
              when(create_cmp_ne(read(a.change[axis],t),zero),[&] {
                write(a.change[axis],t,zero);
                mark(a.pending,t,history);
              });
            }
          });
        }
      });
    auto next=create_local_var(PrimitiveType::i32);
    create_local_store(next,i(0));
    loop(i(0),i(recipe.size()),[&](V j) {
      auto t=plus(base,j);
      write(a.reduce,t,i(0));
      when(flag(a.pending,t),[&]{create_local_store(next,i(1));});
      for (int axis=0;axis<3;++axis) write(a.x[axis],t,read(a.trial[axis],t));
    });
    select_lane(lane,create_local_load(next));
  }

  // The shared add has already rounded by the time finish sees it.
  // Recover its rounding error from the actual atomic predecessor,
  // independently on each axis. Both edit and motion sums use this
  // path in the corrected experiment, with disjoint scratch lifetimes.
  void corrected_add(int field,int axis,V term,bool motion) {
    auto old=create_atomic_add(create_global_ptr(a.moment[axis],{i(field)}),term);
    auto sum=plus(old,term);
    auto b=minus(sum,old);
    auto error=plus(minus(old,minus(sum,b)),minus(term,b));
    when(create_cmp_ne(error,get_float32(0)),[&] {
      create_atomic_add(create_global_ptr(a.edit_error[axis],{i(field)}),error);
      // Count secondary atomics only on audited ticks. This witness
      // counts vectors instead on edits. Inspect differences per phase.
      if (motion) when(create_cmp_eq(arg(4),i(2)),[&] {
        create_atomic_add(create_global_ptr(a.init_vectors,{i(field)}),i(1));
      });
    });
  }
  void replace_moments() {
    for (auto &credit:moments) when(flag(a.dirty,i(credit.first)),[&] {
      int field=credit.first;
      when(arg(4),[&]{create_atomic_add(create_global_ptr(a.init_vectors,{i(field)}),i(1));});
      for (int axis=0;axis<3;++axis) {
        corrected_add(field,axis,create_local_load(credit.second[axis]),false);
      }
    });
  }
  // #608 gathers after motion. The edit-only variant enters only
  // definitions with a dirty source, independently of activity.
  void gather(V k,V lane,V base) {
    std::set<int> keys;
    for (auto &credit:credits) keys.insert(credit.first);
    when(a.rebuild() ? i(1) : any(a.dirty,keys),[&] {
      if (a.rebuild()) when(arg(4),[&] {
        write(a.participants,lane,plus(read(a.participants,lane),i(1)));
      });
      for (auto &credit:credits)
        moments.emplace(credit.first,std::array{accumulator(),accumulator(),accumulator()});
      for (auto &run:plan.runs) {
        auto fields=related(run,true);
        plan.group_tests+=int(fields.size());
        when(any(a.dirty,fields),[&] {
          loop(i(0),i(int(run.bodies.size())),[&](V n) {
            auto t=plus(base,offset(run,n,[](int j){return j;}));
            contribute(run,n,t,i(0));
          });
        });
      }
      if (a.rebuild()) replace_moments();
      else publish(k,lane);
    });
  }
  void wake(V lane,V base) {
    for (auto &run:plan.runs) {
      auto keys=related(run,false);
      plan.wake_tests+=int(keys.size());
      when(any(a.changed,keys),[&] {
        activity(lane,SNodeOpType::activate);
        loop(i(0),i(int(run.bodies.size())),[&](V n) {
          auto t=plus(base,offset(run,n,[](int j){return j;}));
          mark(a.pending,t,shared);
        });
      });
    }
  }
  // Transfer, remove, initialize, motion and wake share the same
  // compiled handle. Directory offsets are stable between edits.
  void retained(V k,V pin) {
    auto waking=create_cmp_eq(arg(1),i(wake_mode));
    auto branch=create_if(waking);
    {
      auto yes=get_if_guard(branch,true);
      auto lane=read(a.members,k);
      when(arg(4),[&]{write(a.receivers,lane,plus(read(a.receivers,lane),i(1)));});
      when(create_cmp_eq(activity(lane,SNodeOpType::is_active),i(0)),[&]{
        enqueue(pin,arg(2),k,i(0));
      });
      wake(lane,read(a.base,lane));
    }
    {
      auto no=get_if_guard(branch,false);
      for (auto &credit:credits)
        moments.emplace(credit.first,std::array{accumulator(),accumulator(),accumulator()});
      auto member=create_local_var(PrimitiveType::i32);
      create_local_store(member,k);
      when(create_cmp_eq(arg(1),i(3)),[&]{
        create_local_store(member,read(a.queue,offset_in_page(k,bank(pin,i(0)))));
      });
      auto index=create_local_load(member);
      auto remove=a.rebuild() ? i(0) : create_cmp_eq(arg(1),i(remove_mode));
      auto slot=create_local_var(PrimitiveType::i32);
      create_local_store(slot,index);
      when(create_cmp_eq(remove,i(0)),[&]{create_local_store(slot,read(a.members,index));});
      auto lane=create_local_load(slot);
      auto base=read(a.base,lane);
      auto edit=create_if(remove);
      if (!a.rebuild()) {
        auto retiring=get_if_guard(edit,true);
        for (auto &run:plan.runs) loop(i(0),i(int(run.bodies.size())),[&](V n) {
          auto t=plus(base,offset(run,n,[](int j){return j;}));
          when(create_cmp_eq(flag(a.reduce,t),i(0)),[&]{accumulate(run,n,t);});
        });
      }
      {
        auto advancing=get_if_guard(edit,false);
        when(arg(4),[&]{write(a.entered,lane,plus(read(a.entered,lane),i(1)));});
        when(activity(lane,SNodeOpType::is_active),[&]{
          motion(lane,base);
          when(activity(lane,SNodeOpType::is_active),[&]{enqueue(pin,arg(2),index,i(1));});
        });
      }
      publish(index,lane);
    }
  }
  void selective(V k,V lane) {
    auto base=read(a.base,lane);
    when(create_cmp_lt(arg(1),i(gather_mode)),[&] {
      when(activity(lane,SNodeOpType::is_active),[&]{motion(lane,base);});
    });
    when(create_cmp_eq(arg(1),i(gather_mode)),[&]{gather(k,lane,base);});
    when(create_cmp_eq(arg(1),i(wake_mode)),[&]{wake(lane,base);});
  }
