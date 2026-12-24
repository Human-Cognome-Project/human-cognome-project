// Independent fixture oracle. Each direct mU member here is a leaf.
// Charge each declared occurrence to the nearest disclosed ancestor,
// including repeated uses of the same definition at distinct ordinals.
void check_shared(const warm::Bundle &b,const State &s) {
  auto object=[](int n){return letter_fixture::object(letter_fixture::floor_address(n));};
  std::map<warm::ObjectKey,const warm::Tool *> tools;
  for (auto &t:b.tools) tools.emplace(t.ref.object,&t);
  auto &group=tools.at(object(3006))->ref;
  auto key=membership(group.object);
  std::map<Id,Count> expected,masses;
  for (auto &row:b.structural_occurrences) {
    auto &t=*tools.at(row.definition);
    masses[row.id]=t.mass.value();
    if (std::find(t.member_of.begin(),t.member_of.end(),group)==t.member_of.end()) continue;
    require(t.parents.empty(),"expected direct leaf membership");
    auto id=row.id;
    while (!s.bodies.count(id)) id=above(id);
    expected[id]+=t.mass.value();
  }
  auto &field=s.fields.at(key);
  bool present=masses.count({17,{}});
  require(field.sources==expected && field.ordered.size()==expected.size() &&
          field.mass==(present ? 267 : 11),"shared contribution ledger");
  for (auto &[id,ordinal,w]:field.ordered)
    require(!ordinal && expected.at(id)==w,"shared source ordinal");
  for (auto &[id,body]:s.bodies) {
    int reads=0;
    for (auto &r:body.rows) if (r.field==key) {
      require(!r.self && !r.contextual && r.numerator==expected.at(id) &&
              r.denominator==masses.at(id),"shared response");
      ++reads;
    }
    require(reads==int(expected.count(id)),"shared participation");
  }
  Id id{17,{}};
  require(bool(s.bodies.count(id))==present,"late occurrence");
  if (present) {
    auto &body=s.bodies.at(id);
    auto own=identity(warm::FieldKind::SiblingDefinition,warm::key(object(3011)));
    require(expected.at(id)==256 && body.rows.size()==2 && body.divisor==512 &&
            s.fields.at(own).ordered==std::vector<Source>{{id,0,256}},"late definition");
    for (auto &r:body.rows)
      require((r.field==own || r.field==key) && !r.self && !r.contextual &&
              r.numerator==256 && r.denominator==256,"late response");
  }
  std::cout<<"shared mass="<<field.mass<<" sources="<<field.ordered.size()
           <<" late_divisor="<<(present ? s.bodies.at(id).divisor : 0)<<'\n';
}
