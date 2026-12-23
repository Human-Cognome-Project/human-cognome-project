// Detached one-step counterfactual. Derive the fresh moments from the
// accepted positions, retain native FP32 response order and publication,
// and remove common translation by comparing every pair of next positions.
struct RelationStep {
  double vector_error{},response_error{},relative_error{},opposite{};
  int first=-1,second=-1;
  double actual{},fresh{};
  RelationStep(DeltaStudy &s,const Frame &now) {
    std::vector<double> sums(s.keys.size()),weights(s.keys.size());
    auto x=[&](Occupant h){return s.cell(s.old,h.base)[0];};
    for (auto h:s.slots) if (h.id)
      for (auto e:s.defs[h.pin]->recipe.edges) {
        sums[e.field]+=double(x(h))*e.weight;
        weights[e.field]+=e.weight;
      }
    std::vector<float> reference;
    for (int j=0;j<s.active;++j) {
      auto h=s.slots[j];
      require(h.id,"relation lane");
      float used=0,reduced=0;
      double exact=0,total=0;
      for (auto e:s.defs[h.pin]->recipe.edges) {
        auto k=e.field;
        require(weights[k]==s.packet(s.old,k)[3],"relation mass");
        double delta=sums[k]/weights[k]-x(h);
        float input=s.packet(s.old,k)[0]-x(h);
        vector_error=std::max(vector_error,std::abs(input-delta));
        exact+=delta*e.weight;
        total+=e.weight;
        used+=float(e.weight)*input;
        float centre=float(sums[k])/float(weights[k]);
        reduced+=float(e.weight)*(centre-x(h));
      }
      used/=float(total);
      exact/=total;
      response_error=std::max(response_error,std::abs(used-exact));
      if (used*exact<0) opposite=std::max(opposite,std::abs(exact));
      reference.push_back(coherence::publish(x(h)+reduced/float(total)));
      for (int k=0;k<j;++k) {
        double gap=double(s.cell(now,h.base)[0])-s.cell(now,s.slots[k].base)[0];
        double expected=double(reference[j])-reference[k];
        if (std::abs(gap-expected)>relative_error) {
          relative_error=std::abs(gap-expected);
          first=k; second=j; actual=gap; fresh=expected;
        }
      }
    }
  }
};

void study_relations(DeltaStudy &s) {
  s.control_isolated=false;
  s.seed_mode=1;
  s.tool(s.catalog,1);
  s.tool(s.catalog,1);
  // D alone. U and J share A. J and E share B. All four definitions
  // also carry their ordinary whole-definition shares.
  require(s.define({},5) && s.define({},5,{0}) && s.define({},5,{0,1}) &&
          s.define({},5,{1}) && s.keys.size()==6,"relation definitions");
  for (int n=0;n<4;++n) {
    auto &d=*s.defs[n];
    std::cout<<"shares pin="<<n;
    std::set<int> fields;
    for (auto e:d.recipe.edges) {
      require(e.role==source && e.weight==5 && fields.insert(e.field).second,"probe share");
      std::cout<<" "<<e.field<<"/"<<e.weight;
    }
    std::cout<<'\n';
  }
  auto step=[&](int t) {
    bool init=!t;
    if (init) s.apply("relation");
    s.old=s.capture();
    Frame scratch;
    bool sample=t==1 && s.directory.count[0];
    s.run(init,true,sample ? &scratch : nullptr);
    auto now=s.capture();
    auto work=s.inspect(now,init);
    auto counts=s.verify(s.old,now,init,!init);
    if (init) {
      s.boundary("relation",work,now);
      for (int k=0;k<int(s.keys.size());++k) {
        auto m=s.moment(now,k),old=s.moment(s.old,k);
        std::cout<<"ledger "<<k<<" rebuilt="<<s.finished(now,k)<<" mass="<<s.packet(now,k)[3]
                 <<" before="<<double(old[0])+old[3]<<" after="<<double(m[0])+m[3]<<'\n';
      }
    }
    if (sample) std::cout<<"scratch high="<<scratch.data[scratch.data.size()-2]
                         <<" low="<<scratch.data.back()<<'\n';
    auto x=[&](int j){return s.cell(now,s.slots[j].base)[0];};
    std::cout<<"frame "<<t<<" eval="<<work.evaluated<<" wakes="<<work.wakes
             <<" pending="<<work.next<<" reads="<<work.sources<<" vectors="<<counts.vectors;
    for (int j=0;j<s.active;++j) {
      auto p=s.cell(now,s.slots[j].base);
      require(!p[1] && !p[2],"non-axial response");
      std::cout<<" x"<<j<<"="<<p[0];
    }
    if (s.directory.count[0]) {
      auto m=s.moment(now,0);
      std::cout<<" D="<<s.packet(now,0)[0]<<" moment="<<double(m[0])+m[3];
      if (t) for (int j=1;j<5;++j) require(x(j)==x(0),"lost coincidence");
    }
    if (t) {
      RelationStep r(s,now);
      std::cout<<" vector="<<r.vector_error<<" response="<<r.response_error
               <<" relative="<<r.relative_error<<" opposite="<<r.opposite;
      if (r.first>=0) std::cout<<" pair="<<10*r.first+r.second<<" actual="<<r.actual<<" fresh="<<r.fresh;
    }
    std::cout<<'\n';
    s.previous=std::move(now);
    s.touched.clear();
    for (auto &d:s.defs) d->audit.clear();
  };
  auto clear=[&] {
    std::vector<Ticket> tickets;
    for (int j=0;j<s.active;++j) tickets.push_back({s.slots[j].id,j,s.slots[j].pin});
    if (!tickets.empty()) require(s.release_batch(tickets),"replace trial");
  };
  auto series=[&](std::string name,int shift,int ticks) {
    std::cout<<"series "<<name<<" shift="<<shift<<" probe="<<int(s.a.probe)<<std::endl;
    for (int t=0;t<=ticks;++t) step(t);
    s.identity();
  };
  std::cout.precision(17);
  for (int shift:{0,2}) {
    auto isolated=[&](int mask) {
      clear();
      s.add_copies(0,5);
      for (int j=0;j<5;++j) s.input(j,0,shift+((mask>>j)&1 ? -2 : 1),false);
    };
    for (int i=0;i<5;++i) for (int j=i+1;j<5;++j) {
      int mask=(1<<i)|(1<<j);
      isolated(mask);
      series("D"+std::to_string(mask),shift,1001);
    }
    auto group=[&](float u,float j) {
      clear();
      s.add_copies(1,3);
      s.add_copies(2,2);
      for (int k=0;k<5;++k) s.input(k,0,k<3 ? u : j,false);
    };
    auto extra=[&](float e) {
      int lane=s.active;
      s.add_copies(3,1);
      s.input(lane,0,e,false);
    };
    group(shift,shift);
    extra(shift-3); extra(shift+3);
    series("symmetric",shift,1001);
    group(shift+1,shift-2);
    extra(shift+4);
    series("early",shift,1001);

    // Rebind at the specified common tick-one position. No observation
    // supplies an input. Compare an isolated replacement at the same X.
    float common=shift-0.2000000476837158203125f;
    for (std::string name:{"reset","late","equal"}) {
      isolated(3);
      series("before_"+name,shift,1);
      for (int j=0;j<5;++j)
        require(s.cell(s.previous,s.slots[j].base)[0]==common,"unexpected rebind position");
      if (name=="reset") {
        clear();
        s.add_copies(0,5);
        for (int j=0;j<5;++j) s.input(j,0,common,false);
      } else {
        group(common,common);
        extra(name=="late" ? shift+4 : common);
      }
      series(name,shift,1001);
    }

    // Add only E. Neither A nor either original definition is rebuilt.
    for (std::string name:{"attach","near"}) {
      group(shift+1,shift-2);
      series("before_"+name,shift,32);
      extra(name=="attach" ? shift+4 : shift-0.5f);
      series(name,shift,1001);
    }
  }
}
