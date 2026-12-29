// A standalone comparison witness for the Hot reconstruction experiment.
// Never consumed by a V5 reader. Membership is explicit even for an
// absent entry. A missing entry record or pose is always damage.
namespace hot {
std::string reference(const warm::Bundle &b) {
  return std::string(b.owner.str()+" "+b.ref.selection.str()+" "+b.ref.revision.str());
}
std::string binding(const Domain &d,int t) {
  auto h=d.header.data()+t*PathWords;
  const auto &ref=d.index.tools->at(h[Pin]).ref;
  return name(d.path.at(t))+" "+warm::key(ref.object)+" "+std::string(ref.revision.str())+" "+
         std::to_string(h[Node])+" "+std::to_string(h[Units]);
}

void capture(const std::string &path,const Layout &l,const State &state) {
  auto &d=l.domain;
  std::ostringstream out;
  out<<"comparison-hot-1 "<<reference(l.input.bundle)<<' '<<state.tick<<'\n';
  for (auto &[entry,index]:d.index.selection) {
    out<<"E "<<entry;
    auto it=l.parts.find(entry);
    if (it==l.parts.end()) out<<" absent";
    else {
      auto &use=it->second->own.bundle.selections.front();
      if (use.exposure==warm::Exposure::Aggregate) out<<" folded";
      else {
        out<<" parts";
        for (auto &id:use.parts) out<<' '<<d.cell.at(id);
      }
    }
    out<<'\n';
  }
  for (auto &[id,b]:state.bodies) {
    out<<"X "<<binding(d,d.cell.at(id));
    for (float x:b.xyz) out<<' '<<bits(x);
    out<<'\n';
  }
  auto payload=out.str();
  std::ofstream file(path);
  file<<payload<<picosha2::hash256_hex_string(payload)<<'\n';
  file.close();
  require(bool(file),"Hot witness write");
}

Input reopen(const Input &pin,const Domain &d,const std::string &path) {
  std::ifstream file(path);
  std::string payload;
  auto line=[&](){
    std::string row;
    require(bool(std::getline(file,row)),"missing Hot record");
    payload+=row+"\n";
    return row;
  };
  auto head=line(),prefix="comparison-hot-1 "+reference(pin.bundle)+" ";
  require(head.find(prefix)==0,"Hot reference mismatch");
  Count tick;
  auto end=head.data()+head.size();
  auto parsed=std::from_chars(head.data()+prefix.size(),end,tick);
  require(parsed.ec==std::errc{} && parsed.ptr==end,"Hot clock");
  Input study=pin;
  auto &uses=study.bundle.selections;
  uses.clear();
  std::set<Id> expected;
  for (auto &[entry,index]:d.index.selection) {
    auto row=line(),key="E "+std::to_string(entry)+" ";
    require(row.find(key)==0,"missing Hot membership");
    auto mode=row.substr(key.size());
    if (mode=="absent") continue;
    warm::Selection use{entry,warm::Exposure::Aggregate,{}};
    if (mode=="folded") expected.insert({entry,{}});
    else {
      require(mode.find("parts ")==0,"unknown Hot membership");
      use.exposure=warm::Exposure::Parts;
      std::istringstream parts(mode.substr(6));
      while (parts.peek()!=EOF) {
        int t;
        require(bool(parts>>t) && t>=0 && std::size_t(t)<d.path.size(),"invalid Hot path");
        auto &id=d.path.at(t);
        require(id.entry==entry && expected.insert(id).second,"unexpected Hot disclosure");
        use.parts.push_back(id);
      }
      require(!use.parts.empty(),"empty Hot disclosure");
    }
    uses.push_back(std::move(use));
  }
  require(!expected.empty(),"empty Hot study");
  for (auto &id:expected) {
    auto row=line(),key="X "+binding(d,d.cell.at(id))+" ";
    require(row.find(key)==0,"missing or mismatched Hot pose");
    std::istringstream words(row.substr(key.size()));
    for (auto &x:study.pose[id]) {
      int word;
      require(bool(words>>word) && std::isfinite(real(word)) && !(word&1),"invalid Hot coordinate");
      x=real(word);
    }
    require(words.peek()==EOF,"trailing Hot pose data");
  }
  std::string digest;
  require(std::getline(file,digest) && digest==picosha2::hash256_hex_string(payload) &&
          file.peek()==EOF && !file.bad(),"Hot witness checksum");
  std::cout<<"Hot saved_tick="<<tick<<" local_tick=0 present="<<uses.size()
           <<" absent="<<d.index.selection.size()-uses.size()<<" poses="<<study.pose.size()<<std::endl;
  return study;
}
} // namespace hot
