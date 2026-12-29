// Independent fixture oracle for a group with direct leaf members.
// Charge each declared occurrence to the nearest disclosed ancestor,
// including repeated uses of the same definition at distinct ordinals.
void check_shared(const warm::Bundle &b,const State &s,int number=3006) {
  auto object=[](int n){return letter_fixture::object(letter_fixture::floor_address(n));};
  std::map<warm::ObjectKey,const warm::Tool *> tools;
  for (auto &t:b.tools) tools.emplace(t.ref.object,&t);
  auto &group=tools.at(object(number))->ref;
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
  Count total=0;
  for (auto &[id,w]:expected) total+=w;
  require(field.sources==expected && field.ordered.size()==expected.size() &&
          field.mass==total,"shared contribution ledger");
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
  if (number!=3006) return;
  auto leaf=object(3011);
  auto own=identity(warm::FieldKind::SiblingDefinition,warm::key(leaf));
  std::map<Id,Count> siblings;
  Count divisor=0;
  for (auto &row:b.structural_occurrences) if (row.definition==leaf) {
    auto id=row.id;
    auto w=masses.at(id);
    auto &body=s.bodies.at(id);
    require(siblings.emplace(id,w).second && expected.at(id)==w &&
            body.rows.size()==2 && body.divisor==2*w,"late definition");
    for (auto &r:body.rows)
      require((r.field==own || r.field==key) && !r.self && !r.contextual &&
              r.numerator==w && r.denominator==w,"late response");
    divisor=2*w;
  }
  if (siblings.empty()) require(!s.fields.count(own),"retired definition");
  else {
    auto &p=s.fields.at(own);
    require(p.sources==siblings && p.ordered.size()==siblings.size(),"shared definition");
    for (auto &[id,ordinal,w]:p.ordered)
      require(!ordinal && siblings.at(id)==w,"definition ordinal");
  }
  std::cout<<"shared mass="<<field.mass<<" sources="<<field.ordered.size()
           <<" late_divisor="<<divisor<<'\n';
}
