// Owner-side experiment only. The ordinary V5 path neither opens this
// file nor compiles the installation kernel. All coordinates are FP32
// in the fixture's single root frame. A record is valid even at zero.
struct InstallState:EmitCover {
  using EmitCover::EmitCover;
  Code compile() {
    auto data=create_ndarray_arg_load({0},PrimitiveType::i32,1,0);
    loop(i(0),arg(1),[&](V j) {
      auto get=[&](int d){return create_global_load(create_external_ptr(data,{plus(mul(j,i(4)),i(d))}));};
      auto addr=get(0);
      auto edge=create_cmp_lt(addr,i(N));
      when(edge,[&]{write(c.valid,addr,i(1));});
      for (int d=0;d<3;++d) {
        auto x=create_bit_cast(get(d+1),PrimitiveType::f32);
        when(edge,[&]{write(c.offset[d],addr,x);});
        when(create_cmp_ge(addr,i(N)),[&]{write(a.change[d],minus(addr,i(N)),x);});
      }
    });
    return build("owner_resume",{Param::array(PrimitiveType::i32),integer()});
  }
};

struct Continuity {
  bool offsets{},history{};
  std::map<Id,XYZ> saved;
  std::map<std::string,XYZ> changes;
  explicit Continuity(const std::string &mode) {
    offsets=mode=="offsets" || mode=="both";
    history=mode=="history" || mode=="both";
    require(offsets || history || mode=="v5","expected v5, offsets, history or both");
  }
  // The packed bytes already bind the standard manifest. This additional
  // digest detects mix-ups between trusted owner captures, not authority.
  static std::string digest(const std::string &path) {
    std::ifstream file(path,std::ios::binary);
    require(bool(file),"owner checkpoint");
    std::string bytes{std::istreambuf_iterator<char>(file),{}};
    require(!bytes.empty() && !file.bad(),"owner checkpoint read");
    return picosha2::hash256_hex_string(bytes);
  }
  static std::string cohort(const State &s,const Id &owner,const std::string &field) {
    std::ostringstream key;
    key<<name(owner)<<' '<<field;
    for (auto &[id,ordinal,w]:s.fields.at(field).ordered)
      key<<' '<<name(id)<<':'<<ordinal<<'x'<<w;
    return picosha2::hash256_hex_string(key.str());
  }
  void save(const std::string &path,const State &s) const {
    std::ofstream out(path+".owner");
    out<<"owner1 "<<digest(path)<<' '<<offsets<<' '<<history<<'\n';
    auto record=[&](const std::string &key,XYZ x) {
      out<<key;
      for (auto v:x) out<<' '<<composition::bits(v);
      out<<'\n';
    };
    if (offsets) for (auto &[id,x]:s.saved) record(name(id),x);
    if (history) for (auto &[id,b]:s.bodies) for (auto &r:b.rows)
      if (r.self && r.offset!=XYZ{}) record(cohort(s,id,r.field),r.offset);
    out<<"end\n";
    out.close();
    require(bool(out),"write owner capture");
  }
  void apply(const std::string &path,Session &live,const State &fresh) {
    std::ifstream in(path+".owner");
    std::string version,pin,key;
    bool edges,impulses;
    require(bool(in>>version>>pin>>edges>>impulses) && version=="owner1" &&
            pin==digest(path) && offsets==edges && history==impulses,"owner capture mismatch");
    auto &p=*live.plan;
    std::map<std::string,Id> inactive;
    std::map<std::string,std::string> organizers;
    if (offsets) for (auto &[id,t]:p.cell)
      if (!id.path.empty() && !fresh.bodies.count(id)) inactive.emplace(name(id),id);
    if (history) for (auto &[id,b]:fresh.bodies) for (auto &r:b.rows)
      if (r.self) organizers.emplace(cohort(fresh,id,r.field),r.field);
    std::vector<int> packet;
    while (in>>key && key!="end") {
      XYZ x;
      for (auto &v:x) {
        std::uint32_t bits;
        require(bool(in>>bits),"owner coordinate");
        std::memcpy(&v,&bits,sizeof(v));
        require(std::isfinite(v),"nonfinite owner coordinate");
      }
      if (inactive.count(key)) {
        auto id=inactive.at(key);
        require(saved.emplace(id,x).second,"duplicate offset");
        packet.push_back(p.cell.at(id));
      } else {
        require(organizers.count(key),"unknown offset or changed organizer cohort");
        auto field=organizers.at(key);
        require(changes.emplace(field,x).second,"duplicate history");
        packet.push_back(N+p.ranks.at(field));
      }
      for (auto v:x) packet.push_back(int(composition::bits(v)));
    }
    require(key=="end" && !(in>>key) && in.eof(),"owner capture framing");
    if (!packet.empty()) {
      auto code=InstallState(live.r,live.c).compile();
      live.transport(code,packet,true,int(packet.size()/4));
      for (auto &[id,x]:saved) p.remember(p.cell.at(id),true,false);
    }
    std::cout<<"owner offsets="<<saved.size()<<" histories="<<changes.size()
             <<" payload="<<packet.size()*sizeof(int)<<'\n';
  }
  void check(const State &s) const {
    require(s.saved==saved,"initial dormant state");
    for (auto &[id,b]:s.bodies) for (auto &row:b.rows) if (row.self)
      require(row.offset==(changes.count(row.field) ? changes.at(row.field) : XYZ{}),"initial impulse");
  }
};
