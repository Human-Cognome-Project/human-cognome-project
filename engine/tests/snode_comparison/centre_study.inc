// Observe the same residuals as the strict regression. Only a finite
// shared X residual on a tick can be logged instead of stopping. Neither
// the reference nor these host diagnostics enter the native calculation.
void study_centres(const Plan &plan,const State &s,const std::vector<float> &data,
                   const State *previous) {
  int flags=0;
  auto precision=std::cout.precision(17);
  coherence::inspect_centres(s,[&](const std::string &key,int axis,double sum,double mean,
                                   double error,double bound) {
    auto &p=s.fields.at(key);
    if (previous && s.tick && !axis)
      require(p.ordered==previous->fields.at(key).ordered,key+" source order");
    auto &fields=plan.shape.fields;
    auto field=std::find_if(fields.begin(),fields.end(),[&](auto &f){return f.key==key;});
    require(field!=fields.end(),"missing centre field");
    if (axis || field->organizer || !std::isfinite(error)) {
      require(std::abs(error)<=bound,key+" weighted centre");
      return;
    }
    bool flag=std::abs(error)>bound;
    require(!flag || s.tick,key+" initial weighted centre");
    flags+=flag;
    if (!previous) return;
    auto j=momentBase+3*plan.ranks.at(key);
    float anchor=data.at(j),high=data.at(j+1),low=data.at(j+2);
    require(std::isfinite(low) && p.xyz[0]==anchor+high/p.mass,"shared centre publication");
    std::cout<<"moment tick="<<s.tick<<" field="<<key.substr(key.size()-2)<<" mass="<<p.mass;
    for (auto &[id,ordinal,w]:p.ordered) {
      auto x=s.bodies.at(id).xyz[0];
      std::cout<<" source="<<name(id)<<"@"<<ordinal<<"x"<<w<<"="<<x;
      if (s.tick) std::cout<<" dx="<<x-previous->bodies.at(id).xyz[0];
    }
    std::cout<<" anchor="<<anchor<<" high="<<high<<" low="<<low<<" centre="<<p.xyz[0]
             <<" sum="<<sum<<" mean="<<mean<<" error="<<error<<" bound="<<bound
             <<" flag="<<flag<<'\n';
  });
  std::cout.precision(precision);
  if (!previous) return;
  auto group=letter_fixture::object(letter_fixture::floor_address(3007));
  auto extra=membership(group);
  if (s.fields.count(extra)) {
    auto &p=s.fields.at(extra);
    std::map<Id,Count> expected{{{7,{0}},1},{{7,{0,1}},1},{{9,{}},2},{{11,{}},1}};
    require(p.mass==5 && p.sources==expected && p.ordered.size()==4,"additional membership shares");
    for (auto &[id,ordinal,w]:p.ordered)
      require(!ordinal && w==expected.at(id),"additional source ordinal");
    for (auto &[id,b]:s.bodies) {
      int reads=0;
      for (auto &r:b.rows) if (r.field==extra) {
        require(!r.contextual && !r.self && r.numerator==expected.at(id) &&
                r.denominator==b.rows.front().denominator,"additional response");
        ++reads;
      }
      require(reads==int(expected.count(id)),"additional participation");
    }
  }
  std::cout.precision(17);
  int contacts=0,pending=0;
  double minimum=1e30,relative=0;
  require(s.bodies.size()==6,"centre study roster");
  for (auto &[id,b]:s.bodies) {
    require(std::isfinite(b.xyz[0]) && !b.xyz[1] && !b.xyz[2],"expected collinear frame");
    pending+=b.pending;
    for (auto &[other,q]:s.bodies) if (id<other) {
      double gap=double(q.xyz[0])-b.xyz[0];
      double surface=std::abs(gap)-2*spanRadius;
      minimum=std::min(minimum,surface);
      contacts+=surface==0;
      if (s.tick) {
        double before=double(previous->bodies.at(other).xyz[0])-previous->bodies.at(id).xyz[0];
        relative=std::max(relative,std::abs(gap-before));
      }
    }
  }
  require(minimum>=0,"negative observed surface gap");
  std::cout<<"frame tick="<<s.tick<<" flags="<<flags<<" pending="<<pending
           <<" gap="<<minimum<<" contacts="<<contacts<<" relative="<<relative;
  for (auto &[id,b]:s.bodies) std::cout<<' '<<name(id)<<'='<<b.xyz[0];
  std::cout<<'\n';
  std::cout.precision(precision);
}
