// Exercise cancellation in native compact order. Admission is the only
// edit. Each advance uses the previous actual frame for verification.
void balance(DeltaStudy &s,const std::string &layout) {
  s.control_isolated=false;
  s.seed_mode=1;
  s.tool(s.catalog,1);
  s.tool(s.catalog,1);
  require(s.define({},5) && s.keys.size()==1,"D definition");
  s.add_copies(0,2048);
  std::vector<Count> seed;
  for (int j=0;j<2048;++j) {
    bool high=layout=="grouped" ? j>=1023 : layout=="reversed" ? j<1025 : (j%2 || j==2046);
    seed.insert(seed.end(),{Count(j),Count(s.slots[j].base),bits(high ? 2.5f : 0.f)});
  }
  s.mutate(seed,false,2);
  s.apply("admit");
  s.previous=s.capture();
  constexpr float target=1.251220703125f;
  int changes=0,transitions=0;
  for (int tick=0;tick<=1001;++tick) {
    bool init=!tick;
    s.old=std::move(s.previous);
    Frame buffer;
    s.run(init,true,&buffer);
    auto now=s.capture();
    // verify() needs the prior IDs only on membership edits. Fresh
    // claims at admission have no previously published frame.
    auto counts=s.verify(s.old,now,init,!init);
    auto work=s.inspect(now,init);
    auto m=s.moment(now,0),p=s.packet(now,0);
    double sum=0;
    float lo=2.5f,hi=0,last=0;
    int reasons=0;
    for (int k=0;k<2048;++k) {
      auto h=s.slots[int(now.data[k])];
      auto x=s.cell(now,h.base);
      require(h.id && x[1]==0 && x[2]==0,"D axis");
      lo=std::min(lo,x[0]);
      hi=std::max(hi,x[0]);
      sum+=5.*x[0];
      reasons|=s.pending(now,h.base);
      if (init && k && last!=x[0]) ++transitions;
      last=x[0];
    }
    require(p[3]==10240 && (!init || (sum==12812.5 && p[0]==target)),"D ledger");
    if (tick==1) require(lo==target && hi==target,"first target");
    if (tick>1 && work.sources) ++changes;
    require(!now.data.back() && !now.data[now.data.size()-2],"unconsumed scratch");
    if (s.a.corrected) {
      require(sum==12812.5 && m[0]==sum && !m[3] && p[0]==target,"D moment drift");
      if (!init) require(lo==target && hi==target && buffer.data.back()==-buffer.data[buffer.data.size()-2],
                         "D cancellation");
      require(work.evaluated==(!init && tick<=2 ? 2048 : 0) &&
              work.sources==(tick<=1 ? 2048 : 0) && counts.vectors==work.sources &&
              work.next==(tick<=1 ? 2048 : 0) &&
              reasons==(init ? admitted|shared : tick==1 ? displaced : 0),"D recheck");
    }
    if (tick<=2 || tick==1001) {
      std::cout.precision(17);
      std::cout<<"balance "<<layout<<" tick="<<tick<<" transitions="<<transitions
               <<" min="<<lo<<" max="<<hi<<" mass="<<p[3]<<" sum="<<sum
               <<" fresh="<<sum/p[3]<<" buffer="<<buffer.data[buffer.data.size()-2]
               <<" correction="<<buffer.data.back()<<" high="<<m[0]<<" low="<<m[3]
               <<" centre="<<p[0]<<" eval="<<work.evaluated<<" pending="<<work.next
               <<" reasons="<<reasons<<" reads="<<work.sources<<" vectors="<<counts.vectors
               <<" corrections="<<(!init && s.a.corrected ? s.initial_vectors(s.old,now) : 0)
               <<" later_moves="<<changes<<std::endl;
    }
    s.touched.clear();
    s.defs[0]->audit.clear();
    s.previous=std::move(now);
  }
  s.identity();
}
void release_checks(DeltaStudy &s,Replay &replay) {
  require(s.capacity==11 && s.active==11,"release fixture");
  std::vector<Ticket> batch;
  auto original=s.slots;
  auto free=s.vacant;
  for (int j:{0,3,6,8}) batch.push_back({original[j].id,j,original[j].pin});
  auto submitted=batch;
  std::swap(submitted[0],submitted[3]);
  std::swap(submitted[1],submitted[2]);
  std::swap(submitted[2],submitted[3]);
  auto refuse=[&](std::vector<Ticket> bad) {
    auto before=s.capture();
    auto counts=s.directory.count;
    auto spaces=s.vacant;
    auto ledger=s.masses;
    auto entries=s.active,size=s.bodies;
    auto start=events();
    require(!s.release_batch(bad),"bad release accepted");
    auto end=events();
    require(start.up==end.up && start.down==end.down && start.launch==end.launch &&
            start.sync==end.sync && !s.directory.dirty && s.touched.empty() &&
            s.directory.count==counts && s.vacant==spaces && s.masses==ledger &&
            s.active==entries && s.bodies==size,"partial release");
    auto now=s.capture();
    require(before.ids==now.ids && before.data==now.data,"refusal disturbed pending state");
  };
  if (s.a.selective()) require(s.pending(s.previous,s.slots[0].base),"need pending work");
  refuse({});
  auto bad=submitted;
  bad.push_back(submitted.front());
  refuse(bad);
  bad=batch;
  ++bad.back().id;
  refuse(bad);
  bad=batch;
  ++bad.back().pin;
  refuse(bad);
  require(s.release_batch(submitted),"valid retry");
  s.apply("release");
  s.checked(replay,"release",true);
  require(s.active==7 && !s.packet(s.previous,5)[3],"D last exit");
  refuse(batch);
  for (auto h:batch) {
    s.add_copies(h.pin,1);
    auto next=s.slots[h.address];
    require(next.id && next.id!=h.id && next.base==original[h.address].base,"slot reuse");
  }
  require(s.vacant==free,"free extents after reuse");
  s.apply("reused");
  s.checked(replay,"reused",true);
  auto live=s.slots[0];
  refuse({{live.id,0,live.pin},batch.back()});
  s.checked(replay,"recheck");
}
