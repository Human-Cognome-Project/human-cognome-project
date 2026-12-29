// Each side owns a new Program. Only detached comparison snapshots cross
// the boundary. Activity, field decisions and live edits stay on that side.
struct Replay {
  std::vector<std::vector<float>> expected;
  std::size_t step{};
  void check(bool selective,std::vector<float> values) {
    if (!selective) { expected.push_back(std::move(values)); return; }
    auto &reference=expected.at(step++);
    require(values.size()==reference.size(),"paired shape");
    double worst=0;
    for (std::size_t j=0;j<values.size();++j) {
      double error=std::abs(double(values[j])-reference[j]);
      worst=std::max(worst,error);
      if (!(error<=0.0005*(1+std::abs(reference[j]))))
        throw std::runtime_error("paired mismatch step "+std::to_string(step)+" component "+
          std::to_string(j)+" expected "+std::to_string(reference[j])+" got "+std::to_string(values[j]));
    }
    std::cout<<" max_difference="<<worst;
    std::vector<float>().swap(reference);
  }
};

#include "release_validation.inc"

struct DeltaStudy : StudyOwner {
  bool ordered{};
  using StudyOwner::StudyOwner;
  Frame old;
  void add_copies(int pin,int count) {
    auto start=events();
    double ms=milliseconds([&]{require(add(pin,count),"admission failed");});
    std::cout<<"add pin="<<pin<<" copies="<<count<<" ms="<<ms<<" up="<<events().up-start.up<<'\n';
  }
  struct Work {
    Count participants{},credit_tests{},replaced{};
    Count entries{},receivers{},key_tests{},enqueued{},context_only{};
    Count lanes{},body_tests{},evaluated{},responses{},locals{},links{},sources{},vectors{},
          finished{},wakes{},next{},field_tests{},source_tests{},sleeping_sources{},local_tests{},wake_tests{},group_tests{},wake_rows{};
  };

  void pass(int phase,bool audit=false,bool pairs=false) {
    require(!directory.dirty,"stale roster");
    for (int n=0;n<int(defs.size());++n) if (directory.count[n]) {
      auto first=directory.start[n],end=directory.start[n+1];
      if (pairs)
        defs[n]->trace(r,first,end,phase==2,defs,!a.retained(),a.retained());
      else defs[n]->call(r,StudyOwner::edits,phase,first,end,audit);
    }
  }
  struct Cost { double ms{}; Count launches{},sync{}; };
  Cost roster,formation,publish,wake,removal,admission,snapshot;
  template<class F> Cost measure(F f) {
    auto start=events();
    double ms=milliseconds(f);
    auto end=events();
    return {ms,end.launch-start.launch,end.sync-start.sync};
  }
  static void include(Cost &total,Cost part) {
    total.ms+=part.ms;
    total.launches+=part.launches;
    total.sync+=part.sync;
  }
  bool add(int pin,int copies) {
    bool ok=false;
    auto cost=measure([&]{ok=StudyOwner::add(pin,copies);});
    if (ok) include(admission,cost);
    return ok;
  }
  bool retire(Ticket ticket) {
    bool ok=false;
    auto cost=measure([&]{ok=StudyOwner::retire(ticket);});
    if (ok) include(removal,cost);
    return ok;
  }
  // Validate the complete request before changing either owner. A valid
  // batch fits the existing edit array (five u64 words per arena slot).
  // The ordered experiment may reorder the supplied ticket vector.
  bool release_batch(std::vector<Ticket> &tickets) {
    require(!a.retained() || a.rebuild(),"release requires edit reconstruction");
    if (tickets.empty() || tickets.size()>std::size_t(active)) return false;
    bool valid=true;
    auto validation=measure([&] {
      valid=validate_releases(tickets,capacity,ordered,[&](Ticket h){return current(h);});
    });
    if (!valid) return false;
    std::vector<Count> batch;
    auto stage=measure([&] {
      batch.reserve(5*tickets.size());
      for (auto h:tickets) batch.insert(batch.end(),{0,Count(h.address),0,0,0});
    });
    auto before=events();
    auto release=measure([&]{mutate(batch);});
    auto after=events();
    auto commit=measure([&]{for (auto h:tickets) release_slot(h);});
    require(after.up-before.up==batch.size()*sizeof(Count) && after.down==before.down &&
            release.launches==1 && release.sync==1,"batch transfer");
    for (auto cost:{validation,stage,release,commit}) include(removal,cost);
    std::cout<<"release rows="<<tickets.size()<<" validate_ms="<<validation.ms
             <<" stage_ms="<<stage.ms<<" release_ms="<<release.ms<<" commit_ms="<<commit.ms
             <<" up="<<after.up-before.up<<" down="<<after.down-before.down
             <<" launch="<<release.launches<<" sync="<<release.sync<<std::endl;
    return true;
  }
  Frame observed() {
    Frame frame;
    include(snapshot,measure([&]{frame=capture();}));
    return frame;
  }
  void retire_to(int left) {
    if (a.corrected) {
      std::vector<Ticket> tickets;
      for (int j=active-1;j>=left;--j) tickets.push_back({slots[j].id,j,slots[j].pin});
      require(release_batch(tickets),"D release");
      return;
    }
    removal=measure([&] {
      for (int j=active-1;j>=left;--j)
        require(StudyOwner::retire({slots[j].id,j,slots[j].pin}),"retirement");
    });
  }
  void run(bool init,bool audit,Frame *before_finish=nullptr) {
    if (!a.selective()) { tick(init,audit,audit && !init); return; }
    if (init && a.rebuild()) {
      roster=measure([&]{pass(2,audit); r.synchronize();});
      formation=measure([&]{pass(gather_mode,audit); r.synchronize();});
    } else if (init && a.retained()) {
      // #609 combines initial deposits with local initialization.
      roster=measure([&]{pass(2,audit); r.synchronize();});
    } else pass(init ? 2 : 3,audit,a.retained() && audit);
    if (!a.retained()) pass(gather_mode,audit,audit && !init);
    if (before_finish) *before_finish=observed();
    auto ctx=finish.make_context();
    ctx.set_arg_int({0},keys.size());
    if (a.rebuild()) ctx.set_arg_int({1},init);
    if (init && a.retained()) {
      publish=measure([&]{finish.launch(ctx); r.synchronize();});
      wake=measure([&]{pass(wake_mode,audit); r.synchronize();});
    } else {
      finish.launch(ctx);
      pass(wake_mode,a.retained() && audit);
      r.synchronize();
    }
  }
  // Reconstruct each warrant from observations, independently of the
  // compiled groups and packet flags. Audit output is never a work input.
  Work inspect(const Frame &now,bool init) {
    Work w;
    std::vector<bool> dirty(keys.size(),!a.selective()),different(keys.size());
    for (auto [key,value]:touched) dirty[key]=true;
    auto differs=[](const float *x,const float *y) {
      return !std::equal(x,x+3,y);
    };
    auto moved=[&](int t){return differs(cell(old,t),cell(now,t));};
    if (!init && !a.retained()) for (auto &h:slots) if (h.id) {
      auto &d=defs[h.pin]->recipe;
      for (int j=0;j<d.size();++j) if (moved(h.base+j)) {
        auto &p=d.parts[j];
        for (int k=p.begin;k<p.end;++k)
          if (d.edges[k].role==source) dirty[d.edges[k].field]=true;
      }
    }
    if (a.retained()) for (auto &def:defs) {
      if (def->audit.empty()) continue;
      auto offset=def->trace_size();
      for (auto i=offset;i<def->audit.size();i+=pair_words)
        if (def->audit[i]) dirty.at(def->audit[i+1]>>32)=true;
    }
    for (int k=0;k<int(keys.size());++k) {
      different[k]=differs(packet(old,k),packet(now,k));
      require(dirty[k]==finished(now,k),"incorrect dirty field");
      if (a.selective()) require(different[k]==changed(now,k),"incorrect field delta");
      if (!dirty[k]) require(!different[k],"clean field changed");
      w.finished+=dirty[k];
    }
    for (int lane=0;lane<capacity;++lane) if (auto h=slots[lane];h.id) {
      auto &def=*defs[h.pin];
      auto &d=def.recipe;
      bool selected=!a.selective() || activity(old)[lane];
      bool needed=false,next=false,receiver=false;
      w.lanes+=selected;
      w.body_tests+=selected*d.size();
      for (int j=0;j<d.size();++j) {
        int t=h.base+j;
        auto &p=d.parts[j];
        int prior=a.selective() ? pending(old,t) : 0;
        bool carry=!init && j && moved(h.base+p.parent);
        bool eval=!init && (!a.selective() || prior || carry);
        bool fresh=previous.ids.empty() || previous.ids[lane]!=h.id;
        bool reduce=p.width && (!a.selective() || (init ? fresh : moved(t)));
        if (!init) for (int z=0;z<p.width;++z) reduce|=moved(h.base+p.start+z);
        auto x=cell(old,t),y=cell(now,t);
        bool mean=j && differs(cell(old,h.base+p.parent)+12,cell(now,h.base+p.parent)+12);
        bool self_changed=differs(x+15,y+15);
        bool field=false,credited=false;
        for (int k=p.begin;k<p.end;++k) {
          auto &e=d.edges[k];
          if (e.role==source || e.role==context) {
            field|=different[e.field];
          }
          if (e.role==source) credited|=different[e.field];
          bool contributes=init ? (a.rebuild() ? dirty[e.field] : fresh) : moved(t);
          if (e.role==source && (a.retained() ? contributes : dirty[e.field])) {
            ++w.sources;
            if (!eval && !init) ++w.sleeping_sources;
          }
        }
        if (a.selective()) {
          receiver|=field;
          w.context_only+=field && !credited;
          int ran=selected ? proof(now,t) : 0;
          require(ran==int(eval)+2*int(reduce),"wrong evaluation or reduction");
          int expected=init ? prior : moved(t)*displaced+carry*incoming+self_changed*history;
          if (mean) expected|=neighbour_mean;
          if (field) expected|=shared;
          if (pending(now,t)!=expected)
            throw std::runtime_error("pending lane "+std::to_string(lane)+" j "+std::to_string(j)+
              " prior "+std::to_string(prior)+" expected "+std::to_string(expected)+
              " saw "+std::to_string(pending(now,t)));
          needed|=prior!=0;
          next|=expected!=0;
          w.wakes+=mean || field || self_changed;
          w.next+=expected!=0;
        }
        w.evaluated+=eval;
        w.responses+=eval*(p.end-p.begin);
        w.local_tests+=selected && p.width;
        w.wake_rows+=field && a.selective();
        w.locals+=reduce;
        w.links+=reduce*p.width;
      }
      if (a.selective()) {
        require(needed==bool(activity(old)[lane]) && next==bool(activity(now)[lane]),"work bit");
        if (a.retained()) {
          auto row=entries(now,lane),prior=entries(old,lane);
          require(row[0]-prior[0]==int(init || selected) && row[1]-prior[1]==int(receiver),
                  "native activity range");
          w.entries+=init || selected;
          w.receivers+=receiver;
          w.enqueued+=next;
          if (receiver) w.wake_tests+=def.wake_tests;
          if (a.rebuild() && init) {
            bool match=false;
            for (auto &credit:def.credits) if (dirty[credit.first]) {
              match=true;
              ++w.replaced;
            }
            require(entries(now,capacity)[lane]-entries(old,capacity)[lane]==int(match),"rebuild participant");
            if (match) {
              ++w.participants;
              w.group_tests+=def.group_tests;
              w.field_tests+=def.credits.size();
              for (auto &p:d.parts) {
                bool any=false;
                int sources=0;
                for (int k=p.begin;k<p.end;++k) if (d.edges[k].role==source) {
                  any|=dirty[d.edges[k].field];
                  ++sources;
                }
                if (any) w.source_tests+=sources;
              }
            }
          } else if (init || selected) w.field_tests+=def.credits.size();
          continue;
        }
        // Counts before the per-source dirty filter, including repeated
        // rows, and definition-level gather tests before filtering.
        w.field_tests+=def.credits.size();
        w.wake_tests+=def.wake_tests;
        if (std::any_of(def.credits.begin(),def.credits.end(),[&](auto &c){return dirty[c.first];}))
          w.group_tests+=def.group_tests;
        for (auto &p:d.parts) {
          bool any=false;
          int sources=0;
          for (int k=p.begin;k<p.end;++k) if (d.edges[k].role==source) {
            any|=dirty[d.edges[k].field];
            ++sources;
          }
          if (any) w.source_tests+=sources;
        }
      } else w.source_tests+=d.sources;
      for (auto &credit:def.credits) w.vectors+=dirty[credit.first];
    }
    if (a.retained()) {
      for (std::size_t n=0;n<defs.size();++n)
        if (directory.count[n]) {
          w.key_tests+=defs[n]->receiver_keys;
          if (a.rebuild() && init) w.credit_tests+=defs[n]->credits.size();
        }
      if (!a.rebuild() || !init) w.source_tests=w.sources;
    }
    return w;
  }
  // No observer, transfers, diagnostic counters or recompilation in a
  // timed window. Preserve the window order, including slow first samples.
  void time(const std::string &label,int windows=3,int length=5,bool init=false) {
    auto before=events();
    std::vector<double> values;
    for (int n=0;n<windows;++n)
      values.push_back(milliseconds([&]{for (int j=0;j<length;++j) run(init,false);})/length);
    auto after=events();
    int occupied=std::count_if(directory.count.begin(),directory.count.end(),[](int n){return n>0;});
    int launches=1+occupied*(a.retained() ? 2 : a.selective() ? 3 : 1),sync=1;
    require(after.launch-before.launch==Count(windows*length*launches) &&
            after.sync-before.sync==Count(windows*length*sync) &&
            after.compile==before.compile && after.registrations==before.registrations &&
            after.up==before.up && after.down==before.down,"unexpected timing traffic");
    std::cout<<"timing "<<label<<" live="<<active<<" bodies="<<bodies
             <<" launches="<<launches<<" sync="<<sync<<" length="<<length<<" ms=";
    for (auto value:values) std::cout<<value<<",";
    std::cout<<std::endl;
    identity();
  }
  void pause_and_retry() {
    auto keep=capture();
    auto before=events();
    require(attempt(false,bodies)==Held && attempt(true,0)==Refused &&
            events().launch==before.launch,"hold or refusal dispatched");
    auto after=capture();
    require(keep.ids==after.ids && keep.data==after.data,"lost pending change");
    std::cout<<"held then refused, state preserved"<<std::endl;
  }
  enum Decision { Held,Refused,Advanced };
  Decision attempt(bool advance,int allowance) {
    if (!advance) return Held;
    if (allowance<bodies) return Refused;
    run(false,true);
    return Advanced;
  }
  void show(int lane,int j) {
    int t=slots[lane].base+j;
    auto x=cell(old,t),y=cell(previous,t);
    std::cout<<"body lane="<<lane<<" j="<<j<<" x="<<x[0]<<" next="<<y[0]
             <<" mean="<<y[12]<<" self="<<y[15];
    bool ran=!a.selective() || (activity(old)[lane] && (proof(previous,t)&1));
    if (ran) std::cout<<" carry="<<y[9]<<" target="<<y[6];
    if (a.selective()) std::cout<<" prior="<<pending(old,t)<<" pending="<<pending(previous,t);
    std::cout<<std::endl;
  }
  void input(int lane,int ordinal,float x,bool impulse) {
    auto &h=slots.at(lane);
    auto &d=defs[h.pin]->recipe;
    require(h.id && (!impulse || d.parts.at(ordinal).width),"fixture row");
    Count ticket=Count(lane);
    if (a.retained() && impulse) {
      require(!directory.dirty,"impulse during membership edit");
      ticket|=Count(directory.start[h.pin])<<32;
    }
    mutate({ticket,Count(h.base+ordinal),bits(x)},false,impulse ? 3 : 2);
  }
  void apply(const std::string &label) {
    auto start=events();
    double mass_ms=milliseconds([&]{publish_masses();});
    auto compact=measure([&]{directory.refresh(r);});
    auto end=events();
    snapshot={};
    std::cout<<"edit "<<label<<" touched="<<touched.size()<<" scan="<<directory.high
             <<" mass_ms="<<mass_ms<<" compact_ms="<<compact.ms
             <<" compact_launch="<<compact.launches<<" compact_sync="<<compact.sync<<" up="<<end.up-start.up
             <<" down="<<end.down-start.down<<" launches="<<end.launch-start.launch<<" sync="<<end.sync-start.sync<<'\n';
  }
  void trim_report(const Frame &now);
  void boundary(const std::string &label,const Work &w,const Frame &now) {
    if (!a.retained()) return;
    auto vectors=initial_vectors(old,now);
    if (a.rebuild()) require(w.replaced==vectors && w.finished==touched.size(),"rebuild width");
    std::cout<<"boundary "<<label<<" live="<<active<<" bodies="<<bodies<<" fields="<<keys.size()
             <<" touched="<<touched.size()<<" rebuilt="<<(a.rebuild() ? w.finished : 0)
             <<" roster="<<w.entries<<" credits="<<w.credit_tests<<" participants="<<w.participants
             <<" groups="<<w.group_tests<<" tested="<<w.source_tests<<" reads="<<w.sources
             <<" vectors="<<vectors<<" receivers="<<w.receivers;
    auto cost=[](const char *name,Cost c) {
      std::cout<<" "<<name<<"_ms="<<c.ms<<" "<<name<<"_launch="<<c.launches<<" "<<name<<"_sync="<<c.sync;
    };
    cost("add",admission); cost("snapshot",snapshot);
    cost("remove",removal); cost("roster",roster); cost("form",formation);
    cost("finish",publish); cost("wake",wake);
    std::cout<<std::endl;
    removal=admission={};
  }
  int previous_fields{};
  void checked(Replay &replay,const std::string &label,bool init=false) {
    old=observed();
    double init_ms=0;
    if (init) init_ms=milliseconds([&]{run(true,true);});
    else require(attempt(true,bodies)==Advanced,"advance refused");
    auto now=observed();
    auto w=inspect(now,init);
    if (init) boundary(label,w,now);
    if (label=="trim" && a.retained()) {
      if (a.rebuild()) require(w.finished==11 && keys.size()==13 && w.participants==440 &&
                              w.sources==1710,"mixed reconstruction");
      trim_report(now);
    }
    auto counts=verify(old,now,init,!init);
    if (init) for (int k=0;k<int(keys.size());++k) {
      auto it=touched.find(k);
      bool updated=it!=touched.end() && it->second!=masses[k];
      auto index=std::size_t(capacity+18*budget+6*(k+1));
      int prior=0;
      if (!previous.ids.empty() && index<=previous.data.size() &&
          k<previous_fields) prior=int(packet(previous,k)[5]);
      require(packet(now,k)[5]==prior+int(updated),"wrong mass publication on edit");
    }
    previous_fields=int(keys.size());
    if (a.retained()) w.vectors=counts.vectors;
    if (!init && !a.retained()) require(counts.vectors==w.vectors,"publication count");
    if (a.retained() && label=="pulse" && bodies==1000180) {
      auto prior=moment(old,1),after=moment(now,1);
      double first=double(prior[0])+prior[3],last=double(after[0])+after[3];
      require(masses[1]==1637696 && packet(now,1)[3]==1637696 &&
              first==(seed_mode==4 ? 3275392 : 0) && last==first+8,"exact F ledger");
      std::cout<<"exact F mass="<<Count(masses[1])<<" before="<<Count(first)<<" after="<<Count(last)<<std::endl;
    }
    if (a.retained() && label=="pulse") {
      bool opposed=packet(now,1)[0]==packet(old,1)[0];
      require(w.sources==(opposed ? 30 : 15) && w.vectors==(opposed ? 18 : 9) &&
              w.finished==9 && w.evaluated==(opposed ? 10 : 5),"impulse work");
      if (opposed) require(counts.net_zero==9 && !w.receivers,"opposing net");
    }
    if (a.retained() && label=="propagate" && bodies==1000180)
      require(w.evaluated==1000179,"missing propagation");
    if (a.selective() && label=="sleep")
      require(!w.evaluated && !w.locals && !w.sources && !w.vectors && !w.finished && !w.next,"not quiet");
    std::vector<float> state;
    state.reserve(9*bodies+4*keys.size());
    for (auto &h:slots) if (h.id)
      for (int j=0;j<defs[h.pin]->recipe.size();++j) {
        auto y=cell(now,h.base+j);
        state.insert(state.end(),y,y+3);
        state.insert(state.end(),y+12,y+18);
      }
    for (int k=0;k<int(keys.size());++k) {
      auto q=packet(now,k);
      state.insert(state.end(),q,q+4);
    }
    std::cout<<"check "<<label<<" live="<<active<<" bodies="<<bodies<<" fields="<<keys.size()
             <<" selected="<<w.lanes<<" body_tests="<<w.body_tests<<" eval="<<w.evaluated
             <<" terms="<<w.responses<<" reductions="<<w.locals<<" local_reads="<<w.links
             <<" local_tests="<<w.local_tests<<" group_tests="<<w.group_tests
             <<" wake_tests="<<w.wake_tests<<" wake_rows="<<w.wake_rows<<" init_ms="<<init_ms
             <<" packet_tests="<<w.field_tests<<" source_tests="<<w.source_tests
             <<" sources="<<w.sources<<" sleepers="<<w.sleeping_sources<<" vectors="<<w.vectors
             <<" finished="<<w.finished<<" wakes="<<w.wakes<<" pending="<<w.next
             <<" F_changed="<<(a.selective() && changed(now,1))
             <<" F_visits="<<(finished(now,1) ? packet(now,1)[4] : 0)
             <<" F_mass="<<packet(now,1)[3]<<" F_x="<<packet(now,1)[0];
    if (a.retained()) {
      auto m=moment(now,1);
      std::cout<<" motion_entries="<<w.entries<<" receiver_entries="<<w.receivers
               <<" key_tests="<<w.key_tests<<" queued="<<w.enqueued<<" contextual="<<w.context_only
               <<" corrections="<<(!init && a.corrected ? initial_vectors(old,now) : 0)
               <<" held_moments="<<counts.held_moments<<" net_zero="<<counts.net_zero
               <<" moment_error="<<counts.moment_error<<" centre_error="<<counts.centre_error
               <<" F_high="<<m[0]<<" F_low="<<m[3];
    }
    replay.check(a.selective(),std::move(state));
    std::cout<<std::endl;
    for (auto &d:defs) std::vector<Count>().swap(d->audit);
    identity();
    touched.clear();
    previous=std::move(now);
  }
};

struct Supply { int count,group; std::vector<int> parts; };

void trim(DeltaStudy &s,Replay &replay,int first);
void release_checks(DeltaStudy &s,Replay &replay);
void delta_run(DeltaStudy &s,Replay &replay,const std::string &shape,const std::vector<Supply> &input) {
  s.control_isolated=false;
  bool active=shape=="active" || shape=="watch" || shape=="trim";
  s.seed_mode=active ? 0 : shape=="translated" ? 4 : input.empty() && shape!="opposed" && shape!="carry" ? 4 : 1;
  s.tool(s.catalog,1);
  s.tool(s.catalog,1);
  require(s.define({},2,{0}) && s.define({},3,{0,1}) && s.define({},1,{1})
          && s.define({},5),"delta leaf");
  int copies=input.empty() ? s.capacity-10 : 1;
  s.add_copies(0,2);
  s.add_copies(1,2);
  s.add_copies(2,2);
  s.add_copies(3,copies);
  auto stage=[&](const std::string &name) {
    s.apply(name);
    s.checked(replay,name,true);
    s.checked(replay,name+"_one");
    s.checked(replay,name+"_two");
    if (active) {
      if (shape=="watch" && name=="pin6") {
        for (int n=3;n<=18;++n) s.checked(replay,"watch"+std::to_string(n));
      } else s.time(name);
    }
  };
  stage("leaves");
  if (shape=="carry") {
    require(s.define({0}),"opposite parents");
    s.add_copies(4,2);
    int lane=s.active-2;
    for (int n=0;n<2;++n) {
      s.input(lane+n,0,n ? 6 : -6,false);
      s.input(lane+n,1,n ? -6 : 6,false);
    }
    s.apply("carry");
    s.checked(replay,"carry",true);
    for (int j=0;j<5;++j) {
      s.checked(replay,"carry"+std::to_string(j+1));
      s.show(lane,0);
      s.show(lane,1);
      int t=s.slots[lane].base+1;
      if (j==0) {
        require(s.cell(s.previous,t)[0]==6 && s.cell(s.previous,t)[9]==4 &&
                (!s.a.selective() || s.pending(s.previous,t)==incoming),"carry cancellation");
        s.pause_and_retry();
      }
      if (j==1) require(s.cell(s.previous,t)[0]==2,"lost recheck");
    }
    return;
  }
  int lane=0;
  for (auto &supply:input) {
    std::vector<int> groups;
    if (supply.group>=0) groups.push_back(supply.group);
    int id=int(s.defs.size());
    require(s.define(supply.parts,0,groups),"late definition");
    lane=s.active;
    s.add_copies(id,supply.count);
    stage("pin"+std::to_string(id));
  }
  if (!input.empty()) {
    if (shape=="watch") return;
    s.add_copies(0,s.capacity-s.active);
    stage("full");
    if (active) {
      s.checked(replay,"after_timing");
      if (shape=="trim") trim(s,replay,lane);
      return;
    }
  } else {
    require(s.define({0,1,0,2},0,{0}),"E");
    s.add_copies(4,2);
    stage("E");
    require(s.define({4}),"nested");
    s.add_copies(5,2);
    stage("nested");
    lane=s.active-1;
  }
  s.checked(replay,"sleep");
  s.time("sleep");
  if (shape=="expiry") {
    // The complete response rounds back to X=2. The self input
    // nevertheless expires, requiring exactly one more evaluation.
    s.input(lane,1,0x1p-22f,true);
    s.pause_and_retry();
    s.checked(replay,"expiry");
    s.show(lane,1);
    int t=s.slots[lane].base+1;
    require(s.cell(s.previous,t)[0]==2 && !s.cell(s.previous,t)[15] &&
            (!s.a.selective() || s.pending(s.previous,t)==history),"expired self lost");
    s.checked(replay,"recheck");
    s.show(lane,1);
    s.checked(replay,"sleep");
    return;
  }
  if (shape=="cycle") {
    // Repeated small changes, forced reversals and free motion.
    for (int n=0;n<288;++n) {
      if (n<256) {
        float amplitude=n<128 ? 5*0x1p-21f : 5.f;
        s.input(lane,1,(n/8)%2 ? -amplitude : amplitude,true);
      }
      if (n==0 || n==128) s.pause_and_retry();
      s.checked(replay,"cycle"+std::to_string(n+1));
      if (s.a.retained() && !n) {
        auto m=s.moment(s.previous,1);
        require(!s.changed(s.previous,1) && m[0]==84 && m[3]==0x1p-18f,"lost sub-ulp change");
      }
      if (n>=128 && n<256 && n%32==31) {
        int where=s.capacity-4;
        auto h=s.slots[where];
        require(s.retire({h.id,where,h.pin}) && s.add(4,1),"cycle replacement");
        s.apply("swap");
        s.checked(replay,"swap"+std::to_string(n+1),true);
      }
    }
    return;
  }
  if (shape=="context") {
    auto h=s.slots[0];
    require(s.retire({h.id,0,h.pin}) && s.add(0,1),"context replacement");
    s.input(0,0,6,false);
    s.apply("replace");
    s.checked(replay,"replace",true);
    // E receives F contextually. Only A and F changed.
    if (s.a.retained())
      require(s.pending(s.previous,s.slots[7].base)==shared &&
              !s.pending(s.previous,s.slots[6].base),"context receiver");
    s.show(7,0);
    s.checked(replay,"context");
    s.show(7,0);
    return;
  }
  s.input(lane,1,5,true);
  if (shape=="opposed") s.input(lane-1,1,-5,true);
  if (shape=="sparse") {
    s.time("pulse",1,1);
    s.checked(replay,"propagate");
    return;
  }
  s.pause_and_retry();
  s.checked(replay,"pulse");
  for (int where:{0,6,lane}) s.show(where,0);
  s.show(lane,1);
  s.show(lane,2);
  bool opposed=shape=="opposed";
  require(s.packet(s.previous,1)[3]>0 && (s.packet(s.previous,1)[0]==s.packet(s.old,1)[0])==opposed,"F cancellation");
  if (s.a.selective()) {
    require(s.pending(s.previous,s.slots[0].base)==(opposed ? 0 : shared) &&
            !s.pending(s.previous,s.slots[6].base),"first sleeper or unrelated wake");
    require(!(s.proof(s.previous,s.slots[lane].base)&1),"sleeping ancestor evaluated");
  }
  s.checked(replay,"propagate");
  s.show(0,0);
  s.checked(replay,"response");
  if (shape=="release") return release_checks(s,replay);
  if (input.empty() && !opposed) {
    auto keep=s.capture();
    require(!s.add(1,1) && s.touched.empty() && !s.directory.dirty,"partial admission");
    auto now=s.capture();
    require(keep.ids==now.ids && keep.data==now.data,"refusal changed state");
    int address=s.capacity-4;
    for (int pin:{1,4,4}) {
      auto old=s.slots[address];
      Ticket stale{old.id,address,old.pin};
      require(s.retire(stale) && s.add(pin,1) && !s.retire(stale) &&
              s.slots[address].base==old.base && s.slots[address].id!=old.id,"address reuse");
      stage("reuse"+std::to_string(old.pin)+"to"+std::to_string(pin));
    }
    if (copies==1) {
      auto d=s.slots[6];
      require(s.retire({d.id,6,d.pin}),"last exit");
      stage("empty");
      require(!s.packet(s.previous,5)[3],"D not empty");
      s.add_copies(3,1);
      stage("return");
    }
  }
}
#include "edit_study.inc"
#include "motion_study.inc"
#include "relation_study.inc"
#include "release_study.inc"
int compare_deltas(engine::InstanceSettings settings,int argc,char **argv) {
  require(argc==9 || argc==10,"delta shape lanes budget fields [diagnostic]");
  int lanes=std::stoi(argv[6]),budget=std::stoi(argv[7]),fields=std::stoi(argv[8]);
  require(lanes>=11 && lanes<=budget && budget<INT_MAX/32 && fields>=10 &&
          fields<INT_MAX/32 && 5LL*lanes+20LL*budget+15LL*fields+2<=INT_MAX,"delta size");
  std::string shape=argv[5];
  bool relations=shape=="relations";
  std::string mode=argv[4];
  bool product=mode=="difference" || mode=="product" || mode=="products";
  bool ordered=mode=="ordered";
  bool releases=shape=="releases";
  require(!product || relations,"product probe needs weight-five relations");
  bool balanced=shape=="grouped" || shape=="reversed" || shape=="interleaved";
  bool probe=balanced || shape=="batch" || shape=="split" || shape=="direct";
  bool diagnostic=argc==10;
  require(!diagnostic || (probe && std::string(argv[9])=="diagnostic"),"unexpected diagnostic");
  std::vector<Supply> inputs;
  if (shape=="translated" || shape=="trim" || shape=="active" || shape=="watch" || shape=="zero" || shape=="sparse") {
    int count,group,width;
    while (std::cin>>count) {
      require(bool(std::cin>>group>>width) && width>0 && width<budget && count>0 &&
              group>=-1 && group<int(inputs.size())+6,"input header");
      Supply supply{count,group,std::vector<int>(width)};
      for (int &pin:supply.parts) require(bool(std::cin>>pin),"missing pin");
      inputs.push_back(std::move(supply));
    }
    require(!inputs.empty() || shape=="sparse","missing study");
  } else require(releases || relations || probe || shape=="release" || shape=="pulse" || shape=="carry" || shape=="expiry" || shape=="opposed" || shape=="cycle" || shape=="context","unknown study");
  Replay replay;
  profiling=true;
  for (bool selective:{false,true}) {
    if ((probe || releases || relations) && !selective) continue;
    engine::Runtime r(settings);
    require(r.on_cuda()==cuda && r.cpu_threads()==settings.cpu_threads,"backend mismatch");
    engine::SNodeTreeOwner tree;
    tree.program=&r.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    bool corrected=selective && (ordered || product || mode=="correct");
    bool rebuild=corrected || (selective && mode=="rebuild");
    bool retained=rebuild || (selective && mode=="retain");
    Arena arena(*root,lanes,budget,fields,selective,retained,rebuild);
    arena.loss_probe=probe || relations;
    if (mode=="difference") arena.probe=Arena::Probe::difference;
    if (mode=="products") arena.probe=Arena::Probe::products;
    if (mode=="product") arena.probe=Arena::Probe::product;
    arena.corrected=corrected;
    double setup=milliseconds([&] {
      tree.node=tree.program->add_snode_tree(std::move(root),false);
      r.synchronize();
    });
    std::cout<<"delta selective="<<selective<<" cuda="<<r.on_cuda()<<" workers="<<r.cpu_threads()
             <<" corrected="<<corrected<<" retained="<<retained<<" rebuild="<<rebuild<<" arena="<<tree.node->root()->cell_size_bytes<<" lanes="<<lanes
             <<" budget="<<budget<<" fields="<<fields<<" setup_ms="<<setup<<std::endl;
    DeltaStudy owner(r,arena,lanes,budget,fields);
    engine::SNodeTreeOwner::Drain drain(tree);
    owner.ordered=ordered;
    if (releases) {
      require(corrected,"release comparison mode");
      study_releases(owner);
      return 0;
    }
    if (relations) {
      require(corrected && !diagnostic,"relations mode");
      study_relations(owner);
      return 0;
    }
    if (probe) {
      require(retained && (!rebuild || !diagnostic),"diagnostics require old arithmetic");
      require(retained && lanes==2048 && budget==2048,"D fixture capacity");
      if (balanced) balance(owner,shape);
      else survivor(owner,shape,diagnostic);
      return 0;
    }
    delta_run(owner,replay,shape,inputs);
  }
  require(replay.step==replay.expected.size(),"unpaired steps");
  std::cout<<"paired steps="<<replay.step<<std::endl;
  return 0;
}
