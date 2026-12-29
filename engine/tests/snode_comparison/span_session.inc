// Inside Session. Only the comparison transfers the claim trace. The
// accepted coordinates stay on device for publication and the next step.
Code stageSpan,solveSpan,acceptSpan;
struct Blocked:std::runtime_error {
  Blocked():std::runtime_error("no clear placement on the allowed ray") {}
};
bool restoring{};
const bool replaceChild=std::getenv("HCP_SPAN_REPLACE")!=nullptr;
const bool retainChild=replaceChild || std::getenv("HCP_SPAN_RETAIN")!=nullptr;
std::mt19937 random{137};
using Roster=std::map<int,Id>;
std::vector<float> placement;
int installedSlot=-1;
static void vector(std::ostream &out,const XYZ &x) {
  out<<x[0]<<','<<x[1]<<','<<x[2];
}
XYZ result(int t,int off=3) const {
  int j=2+claimWords*t+off;
  return {placement.at(j),placement.at(j+1),placement.at(j+2)};
}
void solve(int mode,const Roster &active,const std::vector<int> *stage=nullptr) {
  int end=2+claimWords*N;
  int counts=end+traceWords*N;
  bool replay=replaceChild && traceWords==blockerWords;
  placement.resize(replay ? replay_start()+replayWords*N : counts+(retainChild ? 2 : 0)+(replaceChild ? 2 : 0));
  installedSlot=-1;
  int watched=traceWords ? N : -1;
  if (traceWords && !stage)
    for (auto &[slot,id]:active) if (id==Id{7,{0}}) watched=slot;
  double ms=milliseconds([&]{transport(solveSpan,placement,false,mode,watched);});
  int failure=int(placement.front());
  std::cout<<"fit ms="<<ms<<" passes="<<placement[1]<<" claims="<<active.size()
           <<" self_hits="<<(failure<0)<<'\n';
  if (retainChild)
    std::cout<<"return searches="<<placement[counts]<<" matches="<<placement[counts+1]<<'\n';
  if (replaceChild)
    std::cout<<"cycle attempts="<<placement[counts+2]<<" rechecks="<<placement[counts+3]<<'\n';
  if (traceWords && watched!=N && (failure==N+1 || (traceWords==blockerWords && mode==2))) {
    auto child=active.at(watched);
    auto parent=above(child);
    std::cout<<"watch parent="<<name(parent)<<" slot="<<plan->cell.at(parent)
             <<" child="<<name(child)<<" slot="<<watched<<'\n';
    for (int j=0;j<int(placement[1]);++j) {
      auto row=placement.data()+end+j*traceWords;
      if (row[3]<0) continue;
      if (failure==N+1) require(row[7]==0,"failure during provisional pass");
      int blocker=int(row[2]);
      std::cout<<"pass "<<j+1<<" parent_request="<<row[0]<<" parent_fit="<<row[1]
               <<" blocker="<<(blocker<0 ? "none" : name(active.at(blocker)))
               <<" child_held="<<row[3]<<" delta="<<row[4]<<" child_request="<<row[5]
               <<" next_hold="<<row[6];
      if (traceWords==blockerWords && row[10]>=0)
        std::cout<<" trial="<<row[8]<<" trial_blocker="<<(row[9]<0 ? "none" : name(active.at(int(row[9]))))
                 <<" hits="<<row[10];
      std::cout<<'\n';
    }
  }
  if (replay && placement[counts+2]>0) {
    auto blocker=[&](int slot){return slot<0 ? std::string("none") : name(active.at(slot));};
    int number=0;
    for (auto &[slot,id]:active) {
      auto row=placement.data()+replay_start()+replayWords*slot;
      if (!row[0]) continue;
      std::cout<<"recheck "<<++number<<" body="<<name(id)<<" slot="<<slot<<" original=";
      vector(std::cout,{row[2],row[3],row[4]});
      std::cout<<" blocker="<<blocker(int(row[1]))<<" replay=";
      vector(std::cout,result(slot));
      std::cout<<" blocker="<<blocker(int(placement[2+claimWords*slot+2]))
               <<" changed="<<(row[0]<0)<<'\n';
      if (row[0]<0) std::cout<<"first changed="<<name(id)<<'\n';
    }
    if (!failure) installedSlot=int(placement[counts+4]);
  }
  if (failure==N+2) {
    std::cout<<"replacement changed earlier fit"<<std::endl;
    throw Blocked{};
  }
  if (failure==N+1) {
    std::cout<<"unresolved stationary set"<<std::endl;
    throw Blocked{};
  }
  for (int hold:{1,0}) for (auto &[t,id]:active) {
    auto pos=2+claimWords*t;
    if (int(placement[pos])!=hold) continue;
    int blocker=int(placement[pos+2]);
    auto raw=result(t,6);
    if (!failure && blocker<0) {
      auto expected=raw;
      if (!stage && !hold) for (auto &v:expected) v=coherence::publish(v);
      if (!hold || stage) require(result(t)==expected,"free request changed");
    }
    std::cout<<"claim "<<name(id)<<" slot="<<t<<" stationary="<<hold<<" request=";
    vector(std::cout,raw);
    std::cout<<" accepted=";
    vector(std::cout,result(t));
    if (blocker>=0) {
      std::cout<<" blocker="<<name(active.at(blocker))<<" hits="<<placement[pos+1];
      if (stage) {
        XYZ direction;
        for (int d=0;d<3;++d) std::memcpy(&direction[d],&stage->at(t*stageWords+8+d),4);
        std::cout<<" direction=";
        vector(std::cout,direction);
      }
    }
    std::cout<<'\n';
  }
  if (failure) {
    if (failure<0) std::cout<<"stale self claim slot="<<-failure-1<<std::endl;
    else std::cout<<"no fit slot="<<failure-1<<" mode="<<mode<<std::endl;
    throw Blocked{};
  }
  double gap=std::numeric_limits<double>::infinity();
  for (auto &[i,id]:active) for (auto &[j,other]:active) if (i<j) {
    auto x=result(i),y=result(j);
    double sum=0;
    for (int d=0;d<3;++d) {
      double dx=double(x[d])-y[d];
      sum+=dx*dx;
    }
    gap=std::min(gap,std::sqrt(sum)-2*spanRadius);
  }
  require(gap>=0,"rounded span overlap");
  std::cout<<"surface minimum="<<gap<<'\n';
}
void preflight(const Plan &p,const Local *local=nullptr) {
  // Compile exactly the geometry the bounded fixture declares. A
  // different scale or an extended shape must never use this fast path.
  auto zero=[](auto &v){return v.x==0 && v.y==0 && v.z==0;};
  auto &b=p.input.bundle;
  require(b.nodes.size()==1 && b.nodes.front().units==1.,"span frame");
  for (auto &row:b.structural_occurrences) {
    auto g=std::find_if(b.geometry.begin(),b.geometry.end(),
                        [&](auto &x){return x.object==row.definition;});
    require(!row.node && g!=b.geometry.end() && zero(g->centroid) && g->spheres.size()==1 &&
            zero(g->spheres.front().centre) && g->spheres.front().radius==spanRadius,"unsupported span");
  }
  Roster active;
  std::vector<int> packet(stageWords*N);
  auto generator=random;
  for (auto &[id,t]:p.cell) {
    auto &shape=local ? local->part(id.entry).shape : p.shape;
    auto h=t*stageWords;
    bool existing=plan && plan->claims.count(id);
    bool live=shape.masses.count(id);
    if (live) active.emplace(t,id);
    packet[h]=live ? (existing ? 1 : 2) : 0;
    packet[h+1]=id.path.empty() ? N : p.cell.at(above(id));
    packet[h+2]=int(packet.size()/2);
    if (local && local->donor.count(t)) {
      auto [first,last]=local->donor.at(t);
      for (int j=first;j<last;++j)
        packet.insert(packet.end(),{local->placement.at(2*j)&1023,local->placement.at(2*j+1)});
    } else if (!local) {
      auto at=bodies+BW*t;
      for (int j=p.words[at+DonorBegin];j<p.words[at+DonorEnd];++j)
        packet.insert(packet.end(),{p.words.at(rows+3*j),p.words.at(rows+3*j+1)});
    }
    packet[h+3]=int(packet.size()/2);
    if (live && !existing) {
      if (!plan || !plan->lanes.count(id.entry)) {
        packet[h+4]=1;
        for (int d=0;d<3;++d) packet[h+5+d]=int(composition::bits(p.input.pose.at(id)[d]));
      }
      if (plan || !restoring) {
        // A new disclosure has no approach. Generate a replayable
        // nonzero fallback, used only when the original span is blocked.
        int axis=generator()%3;
        packet[h+8+axis]=int(composition::bits(generator()%2 ? 1.f : -1.f));
      }
    }
  }
  transport(stageSpan,packet,true,int(packet.size()));
  solve(1,active,&packet);
  random=generator;
}

// Isolated geometry checks on the same solver, before the first live
// admission. Only scratch is touched. The last held cell starts at zero.
void span_probes() {
  auto place=[&](std::vector<std::pair<XYZ,XYZ>> arrivals,bool sleeper=false) {
    Roster ids;
    std::vector<int> packet(stageWords*N);
    for (int t=0;t<int(arrivals.size());++t) {
      ids.emplace(t,Id{Count(t+1),{}});
      auto h=stageWords*t;
      packet[h]=2;
      packet[h+1]=N;
      packet[h+4]=1;
      for (int d=0;d<3;++d) {
        packet[h+5+d]=int(composition::bits(arrivals[t].first[d]));
        packet[h+8+d]=int(composition::bits(arrivals[t].second[d]));
      }
    }
    if (sleeper) {
      ids.emplace(N-1,Id{99,{}});
      packet[(N-1)*stageWords]=1;
    }
    transport(stageSpan,packet,true,int(packet.size()));
    solve(1,ids,&packet);
  };
  // Scale #584 by an exact power of two into the compiled sphere frame.
  float a=7.682291031f,b=8.960315704f;
  for (float shift:{0.f,2.f}) {
    place({{{(a+shift)/8,0,0},{-1,0,0}},{{(b+shift)/8,0,0},{1,0,0}}});
    auto first=result(0)[0]*8,second=result(1)[0]*8;
    require(first==a+shift && second==a+2+shift,"A-B contact or translation");
    std::cout<<"pair A="<<first<<" B="<<second<<" gap="<<second-first-2<<'\n';
  }
  place({{{.125f,0,0},{1,0,0}}},true);
  require(result(0)[0]==.25f && result(N-1)==XYZ{},"last sleeper");
  place({{{0,0,0},{}},{{.375f,0,0},{}},{{.75f,0,0},{}},{{.0625f,0,0},{1,0,0}}});
  require(result(3)[0]==1 && placement[2+claimWords*3+1]>=3,"multiple blockers");
  place({{{0,0,0},{}},{{0,.125f,0},{1,0,0}}});
  auto x=result(1)[0];
  require(double(x)*x+.015625>=.0625 && x<.2165065f,"oblique rounded contact");
  std::cout<<"span probes passed\n";
}
