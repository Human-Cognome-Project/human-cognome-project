// Read-only operator view. Shared keys have a public, nil scope here.
// Keep the complete key for lookups and shorten only its printed form.
namespace inspect {
std::string label(const std::string &key) {
  return key.substr(0,key.find('/')+1)+key.substr(key.rfind('/')+1);
}

void suggest(const Layout &l,std::istringstream &args) {
  Count n=1;
  args>>std::ws;
  if (!args.eof()) {
    std::string extra;
    if (!(args>>n) || !n || (args>>extra)) {
      std::cout<<"usage: pair [positive index]\n";
      return;
    }
  }
  // Present adjacent distinct expandable contributors, in observed field
  // and source order. Never materialize a quadratic list of combinations.
  Count index=0;
  for (auto &field:l.shape.fields) {
    if (field.organizer) continue;
    std::optional<Count> prior;
    for (auto &source:field.sources) {
      auto entry=std::get<0>(source).entry;
      auto &paths=l.domain.index.records;
      if (prior==entry || paths.at(entry).size()<2) continue;
      if (prior && ++index==n) {
        std::cout<<"pair "<<index<<" of expandable contributors, try pair "<<index+1<<'\n'
                 <<"watch "<<label(field.key)<<' '<<*prior<<' '<<entry<<'\n';
        for (Count id:{*prior,entry}) {
          std::cout<<"select "<<id;
          for (auto &row:paths.at(id))
            std::cout<<' '<<(row.id.path.empty() ? "." : name(row.id).substr(std::to_string(id).size()+1));
          std::cout<<'\n';
        }
        return;
      }
      prior=entry;
    }
  }
  std::cout<<"no such pair, available="<<index<<'\n';
}

struct Watch {
  std::string key;
  Count a{},b{};
  bool set(const Domain &domain,std::istringstream &args) {
    std::string field;
    Count left,right;
    if (!(args>>field)) return false;
    if (field=="off") {
      if (!end_of_command(args)) return false;
      key.clear();
      return true;
    }
    if (!read_entry(args,left) || !read_entry(args,right) || !end_of_command(args) || left==right ||
        !domain.index.records.count(left) || !domain.index.records.count(right)) return false;
    for (auto &item:domain.keys) if (label(item.first)==field) {
      key=item.first;
      a=left;
      b=right;
      return true;
    }
    return false;
  }

  void show(const Resident &live,const State &state) const {
    if (key.empty()) return;
    auto &l=live.layout;
    auto &d=l.domain;
    auto field=state.fields.find(key);
    std::cout<<"field "<<label(key)<<" tick="<<state.tick;
    if (field==state.fields.end()) std::cout<<" closed\n";
    else {
      auto &p=field->second;
      std::cout<<" sources="<<p.ordered.size()<<" mass="<<p.mass<<" centre=";
      Session::vector(std::cout,p.xyz);
      std::cout<<'\n';
    }
    for (auto entry:{a,b}) {
      if (!d.index.records.count(entry)) {
        std::cout<<"object "<<entry<<" absent\n";
        continue;
      }
      auto t=d.cell.at({entry,{}});
      auto &tool=d.index.tools->at(d.header.at(t*PathWords+Pin));
      auto part=l.parts.find(entry);
      std::cout<<"object "<<entry<<' ';
      if (part==l.parts.end()) std::cout<<"absent";
      else std::cout<<(part->second->own.bundle.selections.front().exposure==warm::Exposure::Aggregate
                      ? "folded" : "expanded");
      auto pin=warm::key(tool.ref.object);
      std::cout<<" pin="<<pin.substr(pin.rfind('/')+1);
      if (tool.notation && std::none_of(tool.notation->begin(),tool.notation->end(),
                                       [](unsigned char c){return c<32 || c==127;}))
        std::cout<<" notation="<<std::quoted(std::string(*tool.notation));
      auto origin=d.origins.find(entry);
      if (origin!=d.origins.end()) std::cout<<" source_entry="<<origin->second;
      std::cout<<'\n';
      if (part==l.parts.end()) continue;
      for (auto &row:d.index.records.at(entry)) {
        auto &id=row.id;
        auto body=state.bodies.find(id);
        if (body==state.bodies.end()) continue;
        std::cout<<"  pose "<<name(id)<<" xyz=";
        Session::vector(std::cout,body->second.xyz);
        if (live.native.tickTrace) {
          auto &s=*live.native.session;
          int slot=d.cell.at(id);
          auto q=s.result(slot,6);
          for (float &v:q) v=coherence::publish(v);
          require(s.result(slot)==body->second.xyz,"claim differs from committed pose");
          std::cout<<" requested=";
          Session::vector(std::cout,q);
          std::cout<<" hits="<<s.placement.at(2+claimWords*slot+1);
        }
        std::cout<<'\n';
        for (auto &read:l.shape.reads.at(id)) if (l.shape.fields.at(read.field).key==key)
          std::cout<<"  read "<<name(id)<<(read.contextual ? " context" : " source")
                   <<" weight="<<read.weight<<" body_mass="<<l.shape.masses.at(id)<<'\n';
      }
      if (field!=state.fields.end())
        for (auto &[id,ordinal,share]:field->second.ordered) if (id.entry==entry)
          std::cout<<"  share "<<name(id)<<" ordinal="<<ordinal<<" weight="<<share<<'\n';
    }
  }
};
} // namespace inspect
