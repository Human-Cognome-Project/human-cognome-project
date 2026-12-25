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

void roster_frame(const Plan &plan,const State &s,const State &before,bool advance,
                  const std::set<int> &notices,const std::vector<float> &data,
                  const std::vector<Definition> &pins) {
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
      if (added)
        require(id.path.empty() && b.xyz==XYZ{float(id.entry),1,0},"admission seed");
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
  if (!advance) {
    std::map<int,int> live;
    for (auto &[entry,lane]:plan.lanes) {
      auto &definition=pins.at(lane.pin-1);
      require(definition.pin==plan.shape.branches.at({entry,{}})->ref,"walk definition");
      for (int j=0;j<lane.pin-1;++j)
        require(!(pins[j].pin==definition.pin),"duplicate traversal");
      ++live[lane.pin];
    }
    require(live.size()==pins.size(),"unused walk");
    for (auto &[pin,n]:live) require(pins.at(pin-1).live==n,"walk dispatch count");
  }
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
