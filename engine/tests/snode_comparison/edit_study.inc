// Isolate #609's reduction error. The normal verify() guard is also
// executed in the diagnostic replay. Only that named failure may be
// reported and followed past its first occurrence, on the old path.
void survivor(DeltaStudy &s,const std::string &shape,bool diagnostic) {
  s.control_isolated=false;
  s.seed_mode=1;
  s.tool(s.catalog,1);
  s.tool(s.catalog,1);
  require(s.define({},5) && s.keys.size()==1,"D definition");
  int count=shape=="direct" ? 1 : 2048;
  constexpr float start=2.f+0x1p-14f;
  s.add_copies(0,count);
  std::vector<Count> seed;
  for (int j=0;j<count;++j) seed.insert(seed.end(),{Count(j),Count(s.slots[j].base),bits(start)});
  s.mutate(seed,false,2);
  auto survivor=s.slots[0].id;
  double previous_sum=0;
  auto step=[&](std::string label,bool init) {
    if (init) s.apply(label);
    s.old=s.observed();
    Frame before_finish;
    s.run(init,true,&before_finish);
    auto now=s.observed();
    require(s.slots[0].id==survivor,"changed survivor");
    auto y=s.cell(now,0),x=s.cell(s.old,0),p=s.packet(now,0),m=s.moment(now,0);
    double sum=0;
    for (auto &slot:s.slots) if (slot.id) {
      auto v=s.cell(now,slot.base);
      require(v[0]==y[0] && !v[1] && !v[2],"nonuniform D");
      sum+=5.*v[0];
    }
    require(p[3]==5*s.active && !p[1] && !p[2] && !m[1] && !m[2] && !m[4] && !m[5],"D mass or axis");
    auto work=s.inspect(now,init);
    if (init) s.boundary(label,work,now);
    bool failed=false;
    try {
      s.verify(s.old,now,init,!init);
    } catch (const std::runtime_error &e) {
      if (std::string(e.what())!="retained moment drift") throw;
      failed=true;
      if (!diagnostic) {
        std::cout<<"guard "<<label<<" "<<e.what()<<std::endl;
        throw;
      }
    }
    std::cout.precision(17);
    std::cout<<"survivor "<<label<<" live="<<s.active<<" mass="<<p[3]
             <<" sum="<<sum<<" prior="<<previous_sum<<" buffer="<<before_finish.data[before_finish.data.size()-2]
             <<" add_error="<<before_finish.data.back()
             <<" high="<<m[0]<<" low="<<m[3]<<" error="<<double(m[0])+m[3]-sum
             <<" centre="<<p[0]<<" reference="<<sum/p[3]<<" x="<<y[0]<<" dx="<<y[0]-x[0]
             <<" reason="<<s.pending(s.old,0)<<" next="<<s.pending(now,0)
             <<" evaluated="<<work.evaluated<<" sources="<<work.sources
             <<" finished="<<work.finished<<" guard_failed="<<failed<<std::endl;
    if (s.a.rebuild() || shape=="direct") {
      require(p[0]==start && y[0]==start && double(m[0])+m[3]==sum,"D drift");
      if (!init) require(!s.pending(now,0) && !work.sources,"perpetual D wake");
    }
    previous_sum=sum;
    s.previous=std::move(now);
    s.touched.clear();
    s.defs[0]->audit.clear();
    s.identity();
  };
  step("admit",true);
  auto reduce=[&](int left) {
    s.retire_to(left);
    step(left==1 ? "final" : "half",true);
  };
  if (shape=="split") reduce(1024);
  if (count>1) reduce(1);
  for (int i=1;i<=5;++i) step("tick"+std::to_string(i),false);
}

void DeltaStudy::trim_report(const Frame &now) {
  std::vector<Total> sums(keys.size());
  for (auto h:slots) if (h.id) {
    auto &d=defs[h.pin]->recipe;
    for (int j=0;j<d.size();++j) {
      auto &p=d.parts[j];
      auto x=cell(now,h.base+j);
      for (int k=p.begin;k<p.end;++k) if (d.edges[k].role==source) {
        auto e=d.edges[k];
        auto &t=sums[e.field];
        t.mass+=e.weight;
        ++t.visits;
        for (int axis=0;axis<3;++axis) t.sum[axis]+=double(x[axis])*e.weight;
      }
    }
  }
  auto digits=std::cout.precision(17);
  for (int k=0;k<int(keys.size());++k) {
    auto &t=sums[k];
    auto m=moment(now,k),q=packet(now,k);
    require(t.mass==masses[k] && q[3]==float(t.mass),"trim mass");
    double err=0,centre=0;
    for (int axis=0;axis<3;++axis) {
      err=std::max(err,std::abs(double(m[axis])+m[axis+3]-t.sum[axis]));
      centre=std::max(centre,std::abs(q[axis]-(t.mass ? t.sum[axis]/t.mass : 0)));
    }
    std::cout<<"trim field key="<<k<<" touched="<<touched.count(k)<<" mass="<<Count(t.mass)
             <<" sources="<<t.visits<<" moment_error="<<err<<" centre_error="<<centre<<std::endl;
  }
  std::cout.precision(digits);
}

void trim(DeltaStudy &s,Replay &replay,int first) {
  require(first==13 && s.active==10240 && s.directory.count.at(6)==9800,"mixed trim input");
  auto original=s.slots;
  auto start=original[first+1].base;
  auto width=9799*s.defs[6]->recipe.size();
  auto spaces=s.vacant;
  require(spaces.emplace(start,width).second,"trim extent");
  auto before=events();
  if (s.a.corrected) {
    std::vector<Ticket> tickets;
    for (int j=first+9799;j>first;--j) tickets.push_back({s.slots[j].id,j,6});
    require(s.release_batch(tickets),"mixed batch");
  } else s.removal=s.measure([&] {
    for (int j=first+9799;j>first;--j)
      require(s.StudyOwner::retire({s.slots[j].id,j,6}),"mixed retirement");
  });
  auto after=events();
  require(s.active==441 && s.directory.count[6]==1 && s.vacant==spaces &&
          s.bodies==1000180-width && after.up-before.up==9799*5*sizeof(Count) &&
          after.down==before.down && s.removal.launches==(s.a.corrected ? 1 : 9799) &&
          s.removal.sync==s.removal.launches,"mixed retirement totals");
  for (int j=0;j<s.capacity;++j) {
    auto h=s.slots[j];
    bool removed=j>first && j<=first+9799;
    require(removed ? !h.id : h.id==original[j].id && h.pin==original[j].pin &&
            h.base==original[j].base,"mixed survivor");
  }
  std::cout<<"space start="<<start<<" length="<<width<<" free="<<s.budget-s.bodies
           <<" up="<<after.up-before.up<<" down="<<after.down-before.down<<std::endl;
  s.apply("trim");
  s.checked(replay,"trim",true);
}
