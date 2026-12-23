// Per-occurrence projection cache for the single-level exchange fixture.
// A fragment includes potential contributions even for closed keys. Its
// lifetime includes the tool storage referenced by its Shape.
using Tools=decltype(warm::Bundle::tools);
using Pinned=std::shared_ptr<const Tools>;

// Only admission appends definitions. Older fragments retain the exact
// allocation they borrowed, even across a roster change or a refusal.
struct Catalog {
  Pinned tools;
  std::map<Count,std::vector<warm::StructuralOccurrence>> records;
  explicit Catalog(const Input &in,const Catalog *prior) {
    tools=prior && prior->tools->size()==in.bundle.tools.size()
        ? prior->tools : std::make_shared<const Tools>(in.bundle.tools);
    for (auto &row:in.bundle.structural_occurrences) records[row.id.entry].push_back(row);
    for (auto &[e,v]:records)
      std::sort(v.begin(),v.end(),[](auto &a,auto &b){return a.id<b.id;});
  }
};
using Index=std::shared_ptr<const Catalog>;
struct HostWork {
  int donors{},projected{},tested{},written{},payload{};
  double projection{},merge{},catalog{},index{},ledger{};
};

struct Fragment {
  Pinned tools;
  Input own;
  std::set<std::string> open;
  Shape shape;
  static Input slice(const Input &in,std::size_t j,const Catalog *index) {
    auto &use=in.bundle.selections.at(j);
    auto entry=use.entry;
    Input out;
    auto &b=out.bundle;
    b.recipe_version=3;
    b.nodes=in.bundle.nodes;
    if (index) {
      b.selections.push_back(use);
      auto &rows=index->records.at(entry);
      b.structural_occurrences.assign(rows.begin(),rows.end());
      return out;
    }
    b.tools=in.bundle.tools;
    for (auto &use:in.bundle.selections) if (use.entry==entry) b.selections.push_back(use);
    for (auto &row:in.bundle.structural_occurrences)
      if (row.id.entry==entry) b.structural_occurrences.push_back(row);
    return out;
  }
  Fragment(const Input &in,std::size_t j,const Catalog *index):
      tools(index ? index->tools : nullptr),own(slice(in,j,index)),shape(own,&open,tools.get()) {}
};
using Fragments=std::map<Count,std::shared_ptr<const Fragment>>;

Shape combine(const Input &in,Fragments &parts,const Fragments *old,const Catalog *index,HostWork &work) {
  require(in.bundle.nodes.size()==1 && in.bundle.contacts.empty(),"single-level comparison");
  Shape s(in,Shape::Empty{});
  std::set<std::string> active;
  auto begin=Timer::now();
  std::size_t j=0;
  for (auto &use:in.bundle.selections) {
    auto entry=use.entry;
    auto &p=parts[entry];
    if (old && old->count(entry)) {
      auto &prior=old->at(entry);
      auto &last=prior->own.bundle.selections.front();
      // The commands cannot replace a live declaration or its pin.
      if (last.exposure==use.exposure && last.parts==use.parts) p=prior;
    }
    if (!p) {
      work.projection+=milliseconds([&]{p=std::make_shared<Fragment>(in,j,index);});
      ++work.projected;
    }
    ++j;
    active.insert(p->open.begin(),p->open.end());
    s.entries.push_back(entry);
    s.masses.insert(p->shape.masses.begin(),p->shape.masses.end());
    s.branches.insert(p->shape.branches.begin(),p->shape.branches.end());
  }
  // Keep the declared field order on initial admission. The owner
  // preserves continuing ranks and assigns the free ones on edits.
  std::map<std::pair<int,std::string>,comparison::Field> shared;
  std::map<Id,comparison::Field> local;
  for (auto &[e,p]:parts) for (auto &f:p->shape.fields) {
    if (f.organizer) { local.emplace(*f.organizer,f); continue; }
    if (!active.count(f.key)) continue;
    int kind=f.key.find("definition/")==0 ? 0 : f.key.find("ordinal/")==0 ? 1 : 3;
    auto &g=shared[{kind,f.key}];
    g.key=f.key;
    g.sources.insert(g.sources.end(),f.sources.begin(),f.sources.end());
    g.contextual.insert(f.contextual.begin(),f.contextual.end());
  }
  for (int role:{0,1,2,3}) {
    if (role==2) for (auto &[id,f]:local) s.fields.push_back(std::move(f));
    for (auto &[key,f]:shared) if (key.first==role) s.fields.push_back(std::move(f));
  }
  for (std::size_t j=0;j<s.fields.size();++j) {
    auto &f=s.fields[j];
    if (f.organizer) s.reads[*f.organizer].push_back({j,s.masses.at(*f.organizer),true});
    for (auto &id:f.contextual) s.reads[id].push_back({j,s.masses.at(id),false,true});
    for (auto &[id,o,w]:f.sources) s.reads[id].push_back({j,w});
  }
  work.merge=std::chrono::duration<double,std::milli>(Timer::now()-begin).count()-work.projection;
  return s;
}

// Diagnostic only. Rewalk all original pins without the fragment cache.
void verify_fragments(const Shape &s) {
  Shape control(s.input);
  require(control.masses==s.masses && control.fields.size()==s.fields.size(),"fragment inventory");
  for (std::size_t j=0;j<s.fields.size();++j) {
    const auto &x=control.fields[j],&y=s.fields[j];
    require(x.key==y.key && x.organizer==y.organizer && x.contextual==y.contextual &&
            x.sources==y.sources,"fragment shares "+x.key);
  }
}
