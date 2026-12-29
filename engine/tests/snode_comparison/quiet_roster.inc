// Optional audit for the live, extra-membership roster. All comparisons
// use the accepted XYZs. Never supply the reference mean to the session.
void roster_centres(const Plan &plan,const State &s,bool report) {
  coherence::inspect_centres(s,[&](const std::string &key,int axis,double,double mean,
                                   double error,double bound) {
    if (std::abs(error)<=bound) return;
    auto &fields=plan.shape.fields;
    auto field=std::find_if(fields.begin(),fields.end(),[&](auto &f){return f.key==key;});
    require(field!=fields.end() && !field->organizer && std::isfinite(error),
            key+" weighted centre");
    if (report)
      std::cout<<"centre flag tick="<<s.tick<<" generation="<<s.generation
               <<" field="<<key<<" axis="<<axis<<" published="<<s.fields.at(key).xyz[axis]
               <<" mean="<<mean<<" error="<<error<<" bound="<<bound<<'\n';
  });
}

// Read the actual notice interval passed to frontier_patch, including
// any invitations to lanes which already had pending work.
std::set<int> roster_notices(const std::vector<int> &packet) {
  int start=(localEdit ? 6 : 5)+packet.at(1)+packet.at(2);
  std::set<int> result;
  for (int j=0;j<packet.at(3);++j)
    require(result.insert(packet.at(start+j)).second,"duplicate edit notice");
  return result;
}

// Verify cache contents independently of the live lane set. Launches
// count calls, while the device queue can be empty even for a live walk.
using WalkCounts=std::array<int,maxWalks>;

void roster_walks(const Plan &plan,const std::vector<Definition> &pins,
                  const WalkCounts &launched,bool advance) {
  WalkCounts users{},expected{};
  for (auto &[entry,lane]:plan.lanes) {
    auto &definition=pins.at(lane.pin-1);
    require(definition.pin==plan.shape.branches.at({entry,{}})->ref,"walk definition");
    ++users.at(lane.pin-1);
  }
  for (std::size_t i=0;i<pins.size();++i) {
    for (std::size_t j=0;j<i;++j)
      require(!(pins[j].pin==pins[i].pin),"duplicate traversal");
    require(pins[i].live==users.at(i),"walk dispatch count");
    expected[i]=users[i]!=0;
  }
  if (advance) {
    auto valid=[&](const WalkCounts &calls){return calls==expected;};
    require(valid(launched),"stale walk dispatch");
    for (std::size_t i=0;i<pins.size();++i) if (!users[i]) {
      auto stale=launched;
      ++stale[i];
      require(!valid(stale),"accepted stale dispatch control");
      std::cout<<"negative stale dispatch rejected pin="<<i+1<<'\n';
    }
  }
  std::cout<<"walks users=";
  for (std::size_t i=0;i<pins.size();++i) std::cout<<(i ? "," : "")<<users[i];
  if (advance) {
    std::cout<<" launches=";
    for (std::size_t i=0;i<pins.size();++i) std::cout<<(i ? "," : "")<<launched[i];
  }
  std::cout<<'\n';
}

// Check the seed against existing claims. The solver reports the last
// blocker, which can differ from the first after multiple contacts.
void roster_admission(const Plan &plan,const State &before,const Id &id,
                      const XYZ &request,const XYZ &accepted,const XYZ &published,
                      int blocker,int hits) {
  auto &ticket=plan.lanes.at(id.entry);
  require(id.path.empty() && ticket.id==plan.generation && plan.claims.at(id)==ticket.id,
          "admission ownership");
  require(request==XYZ{float(id.entry),1,0},"admission seed");
  bool occupied=false;
  for (auto &[other,b]:before.bodies) {
    double d2=0;
    for (int d=0;d<3;++d) {
      double dx=double(request[d])-b.xyz[d];
      d2+=dx*dx;
    }
    if (d2<4.*spanRadius*spanRadius) {
      occupied=true;
      if (hits==1) require(plan.cell.at(other)==blocker,"admission blocker");
    }
  }
  bool blocked=blocker>=0;
  if (plan.claims.size()==before.bodies.size()+1)
    require(occupied==blocked,"single admission conflict");
  require(blocked==(hits>0) && (!occupied || blocked) && (blocked || accepted==request),
          "admission fit");
  auto valid=[&](const XYZ &pose){return pose==accepted;};
  require(valid(published),"admission publication");
  if (blocked) {
    require(!valid(request),"accepted unfitted publication control");
    std::cout<<"negative unfitted publication rejected entry="<<id.entry<<'\n';
  }
  std::cout<<"admitted "<<id.entry<<" lane="<<ticket.address<<" pin="<<ticket.pin
           <<" owner="<<ticket.id<<" blocked="<<blocked<<'\n';
}

void roster_frame(const Plan &plan,const State &s,const State &before,bool advance,
                  const std::set<int> &notices,const std::vector<float> &data,
                  const std::vector<Definition> &pins,const WalkCounts &launched) {
  auto group=[](int n){return membership(letter_fixture::object(letter_fixture::floor_address(n)));};
  auto &u=s.fields.at(group(3006)),&v=s.fields.at(group(3007));
  bool edit=!advance && !before.bodies.empty();
  bool idle=advance && std::none_of(before.bodies.begin(),before.bodies.end(),
                                  [](auto &item){return item.second.pending;});
  require(s.bodies_claimed.size()==s.bodies.size(),"retired claim");
  std::set<int> expected;
  std::string pending,evaluated,direct;
  auto append=[](std::string &list,const Id &id) {
    if (!list.empty()) list+=',';
    list+=name(id);
  };
  for (auto &[id,b]:s.bodies) {
    if (b.pending) append(pending,id);
    if (b.evaluated) append(evaluated,id);
    if (idle) require(b.xyz==before.bodies.at(id).xyz && !b.pending,"idle movement or wake");
    if (edit) {
      bool added=!before.bodies.count(id);
      if (added) require(s.bodies_claimed.at(id)==s.generation,"fresh disclosure claim");
      bool notify=added;
      for (auto &row:b.rows) notify|=s.fields.at(row.field).dirty;
      if (notify) {
        append(direct,id);
        expected.insert(plan.cell.at(id));
      }
      bool retained=!added && before.bodies.at(id).pending;
      require(!b.evaluated && b.pending==(notify || retained),
              "roster edit dispatch "+name(id));
    }
  }
  if (edit) require(expected==notices,"roster notice interval");
  if (edit) for (auto &[id,b]:before.bodies) if (!s.bodies.count(id)) {
    bool folded=plan.lanes.count(id.entry);
    require(plan.cell.count(id)==folded && !plan.claims.count(id) &&
            !plan.shape.reads.count(id),"inactive occurrence");
    for (auto &[key,field]:s.fields) require(!field.sources.count(id),"inactive source");
    std::cout<<(folded ? "folded " : "retired ")<<name(id)
             <<" owner="<<before.bodies_claimed.at(id)<<'\n';
  }
  if (!advance) {
    std::cout<<"entries count="<<plan.lanes.size()
             <<" declarations="<<plan.input.bundle.structural_occurrences.size();
    for (auto &[entry,h]:plan.lanes) {
      std::cout<<' '<<entry<<'='<<h.address<<'/'<<h.pin<<'/'<<h.id;
      if (h.id==plan.generation)
        require(!plan.folded.at(h.address),"new lane inherited offsets");
    }
    std::cout<<'\n';
  }
  RowUse use(plan.shape);
  int packedRows=0;
  for (auto &[header,list]:plan.bank.lists) packedRows+=list.length;
  require(packedRows==use.size() && (!localEdit || packedRows==plan.usedRows),"packed relationship count");
  std::cout<<"bank used="<<packedRows<<" available="<<totals-rows
           <<" sources="<<use.sources<<" sends="<<use.sources<<" contexts="<<use.contexts
           <<" responses="<<use.responses<<" bodies="<<s.bodies.size()<<" fields="<<s.fields.size()<<'\n';
  roster_walks(plan,pins,launched,advance);
  auto base=diagnostic+3*F+limit;
  std::cout<<"roster tick="<<s.tick<<" generation="<<s.generation
           <<" mU="<<u.mass<<" mV="<<v.mass<<" pins="<<pins.size()
           <<" notices="<<(direct.empty() ? "-" : direct)
           <<" evaluated="<<(evaluated.empty() ? "-" : evaluated)
           <<" pending="<<(pending.empty() ? "-" : pending)
           <<" idle="<<idle;
  // capture() has checked each actual (pin,lane) against pending bodies.
  for (int j=0;j<pinLimit;++j) {
    std::cout<<" q"<<j+1<<'=';
    int n=int(data.at(base+j));
    if (!n) std::cout<<'-';
    for (int k=0;k<n;++k) {
      auto lane=int(data.at(base+pinLimit+j*slots+k));
      std::cout<<(k ? "," : "")<<plan.occupants.at(lane);
    }
  }
  std::cout<<'\n';
}
