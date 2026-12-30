#include "function_assembly.h"

// Check identity as well as total weight against the independently
// enumerated reciprocal inventory, before and after the #545 additions.
void hierarchy(Assembly &reader, const Json &study, const std::string &label) {
  auto alphabet=study.at("alphabet").get<Addresses>();
  auto input=reader.assemble(alphabet);
  Shape shape(input);
  auto fields=inspect(shape);
  std::map<Address, Addresses> groups;
  for (auto &edge:study.at(label)) groups[edge[0]].push_back(edge[1]);
  Weights expected, actual;
  for (Count i=0;i<alphabet.size();++i) {
    std::set<Address> seen;
    auto walk=[&](auto &&self, const Address &id)->void {
      for (auto &group:groups[id]) if (seen.insert(group).second) {
        expected[membership(object(group))][{i,{}}]=shape.masses.at({i,{}});
        self(self, group);
      }
    };
    walk(walk, alphabet[i]);
  }
  size_t n=0;
  for (const auto &f:fields) if (f.first.find("membership/")==0) {
    actual.insert(f);
    n+=f.second.size();
  }
  require(actual==expected, "ancestry contributor mismatch");
  std::cout<<label<<" roots="<<alphabet.size()<<" groups="<<actual.size()
           <<" shares="<<n<<"\n";
}

void verify_paths(const Assembly &reader, const Json &study, const Json &ledger) {
  const auto functions=function_directory(study);
  for (auto &example:study.at("examples")) {
    auto roles=example.at("roles").get<Addresses>();
    auto uses=example.at("uses").get<Addresses>();
    // A differing pin on a second alternative must prevent projection.
    std::map<Address,Tool> changed;
    for (const auto &id:roles) changed.emplace(id,reader.tools.at(id));
    changed.at(roles.at(1)).parents.at(0).target.revision=new_uuid();
    bool refused=false;
    try {
      common_input(reader.tools.at(example.at("glyph")),changed,functions);
    } catch (const warm::Error &e) {
      refused=std::string(e.what()).find("ambiguous ordered inputs")==0;
    }
    require(refused,"conflicting role accepted");
    for (size_t i=0;i<roles.size();++i) {
      auto &t=reader.tools.at(uses.at(i));
      std::set<Address> expected{roles[i]}, actual;
      if (!ledger.is_null()) {
        // The shared seed moves the original local inventory onto each
        // selected use. Check both reviewed examples against October.
        auto &entries=ledger.at("entries");
        bool english=example.at("glyph")==entries.at("linguistics:en:002D");
        require(english || example.at("glyph")==entries.at("linguistics:he:05F4"),
                "unknown alternative fixture");
        expected.insert(entries.at(english ? "language:en" : "language:he"));
        expected.insert(entries.at(english ? "punctuation:en" :
                                   (i==0 ? "alphabet:he" : "punctuation:he")));
      }
      for (auto &ref:t.member_of) actual.insert(address(ref));
      require(parents(t)==Addresses{roles[i]} && actual==expected &&
              t.member_of.size()==expected.size(), "inconsistent role selection");
    }
    require(parents(reader.tools.at(example.at("all")))==uses, "composite order");
    uses.at(0)=uses.at(1);
    require(parents(reader.tools.at(example.at("changed")))==uses, "one changed slot");
  }
  for (auto &root:study.at("roots")) {
    auto &glyph=reader.tools.at(root.at("glyph"));
    auto roles=root.at("roles").get<Addresses>();
    std::set<Address> groups;
    for (auto &ref:glyph.member_of) groups.insert(address(ref));
    require(groups.count(root.at("language")) && glyph.mass.value()==root.at("mass"),
            "glyph language or mass");
    require(parents(glyph)==(roles.size()==1 ? roles : Addresses{}), "additive alternatives");
    auto shared=common_input(glyph,reader.tools,functions);
    for (auto &role:roles) {
      auto &tool=reader.tools.at(role);
      require(same_input(shared,tool.parents),"different ordered input");
      require(groups.count(role) && tool.mass==glyph.mass &&
              parents(tool)==root.at("inputs").get<Addresses>(), "function inputs");
    }
  }
}

void check_roles(const Shape &shape, const Addresses &roots, const Json &study,
                 bool expanded) {
  auto fields=inspect(shape);
  auto entry=[&](const Address &a) {
    auto at=std::find(roots.begin(),roots.end(),a);
    require(at!=roots.end(), "unmounted fixture");
    return Count(at-roots.begin());
  };
  for (auto &example:study.at("examples")) {
    auto roles=example.at("roles").get<Addresses>();
    auto uses=example.at("uses").get<Addresses>();
    Count m=example.at("mass");
    auto check=[&](const Id &id, const std::vector<size_t> &positions, bool available=false) {
      Count total=available ? m : m*positions.size();
      require(shape.masses.at(id)==total, "body mass");
      std::cout<<name(id)<<" mass="<<total<<" sent/received=";
      for (size_t j=0;j<roles.size();++j) {
        auto &field=fields.at(membership(object(roles[j])));
        auto weight=field.count(id) ? field.at(id) : 0;
        require(weight==(available ? m : m*std::count(positions.begin(),positions.end(),j)),
                "role attribution");
        std::cout<<(j ? "," : "")<<weight;
      }
      auto language=membership(object(example.at("language")));
      require(fields.at(language).at(id)==total, "language weight");
      std::cout<<" language="<<total<<"\n";
    };
    check({entry(example.at("glyph")),{}}, {}, true);
    for (size_t j=0;j<uses.size();++j) check({entry(uses[j]),{}},{j});
    for (auto label:{"all","changed"}) {
      auto i=entry(example.at(label));
      std::vector<size_t> order;
      for (unsigned j=0;j<uses.size();++j) {
        size_t role=j==0 && std::string(label)=="changed" ? 1 : j;
        order.push_back(role);
        if (expanded) check({i,{j}},{role});
      }
      if (!expanded) check({i,{}},order);
    }
  }
}


// Input-specific assertions live outside the native walk. Trace actual
// pins and ordered Core dependencies, including repeated byte positions.
void controls(const Assembly &a, const Json &study, const Input &input, bool shared) {
  std::map<Address, Json> glyphs;
  for (auto &row:study.at("roots")) glyphs.emplace(row.at("glyph"),row);
  auto at=[&](const char *key)->const Json & {
    return glyphs.at(study.at("controls").at(key));
  };
  auto &en=at("linguistics:en:0041"), &fr=at("linguistics:fr:0041");
  require(en.at("glyph")!=fr.at("glyph") && en.at("inputs")==fr.at("inputs") &&
          (en.at("roles")==fr.at("roles"))==shared && en.at("language")!=fr.at("language") &&
          en.at("class")==fr.at("class") && en.at("class")==study.at("classes").at("L"),
          "common letter control");
  auto &sign=at("linguistics:he:05F4");
  require(sign.at("inputs")!=at("linguistics:he:0022").at("inputs"), "distinct quotes");
  for (auto &[key,id]:study.at("controls").items()) {
    auto &row=glyphs.at(id);
    std::cout<<key<<" glyph="<<id<<" language="<<row.at("language")
             <<" class="<<row.value("class","unassigned")<<"\n";
    for (auto &f:row.at("roles")) {
      auto &tool=a.tools.at(f);
      std::cout<<"  "<<f<<" mass="<<tool.mass.value()<<" inputs=";
      for (auto &p:parents(tool)) std::cout<<p<<" ";
      std::cout<<"groups=";
      for (auto &g:tool.member_of) std::cout<<address(g)<<" ";
      std::cout<<"\n";
    }
  }
  auto bytes=[&](const Address &id) {
    auto result=parents(a.tools.at(id));
    std::cout<<id<<" bytes=";
    for (auto &p:result) {
      auto &byte=a.tools.at(p);
      require(byte.parents.size()==2 && byte.mass==2, "missing nibbles");
      std::cout<<byte.notation.value()<<" ";
    }
    std::cout<<"\n";
    return result;
  };
  auto repeated=bytes(at("linguistics:el:1F3C").at("inputs")[0]);
  require(repeated.size()==3 && repeated[1]==repeated[2], "repeated byte");
  require(bytes(study.at("four_byte")).size()==4, "four-byte control");

  auto invalid=input.bundle;
  for (auto &t:invalid.tools) if (address(t.ref)==sign.at("glyph")) {
    for (auto &f:sign.at("roles"))
      t.parents.push_back({a.tools.at(f).ref, unsigned(t.parents.size()), {}, t.mass.value()});
  }
  try {
    validate(invalid);
  } catch (const Error &e) {
    require(std::string(e.what())=="construction mass mismatch","wrong failure");
    std::cout<<"additive alternatives rejected: "<<e.what()<<"\n";
    return;
  }
  throw Error("accepted additive alternatives");
}

int main(int argc, char **argv) try {
  require(argc==4 || argc==5,"expected study.json trial warm [shared seed ledger]");
  auto study=Json::parse(std::ifstream(argv[1]));
  std::string db="dbname="+std::string(argv[2]), warm="dbname="+std::string(argv[3]);
  Json ledger;
  if (argc==5) {
    ledger=Json::parse(std::ifstream(argv[4]));
    require(ledger.contains("entries"),"missing shared seed ledger");
  } else {
    Assembly retained("dbname=candidate_core","dbname=candidate_ling",warm);
    Assembly ancestry("dbname=candidate_core",db+"_ancestry",warm);
    hierarchy(retained,study,"before");
    hierarchy(ancestry,study,"ancestry");
  }

  Assembly candidate(db+"_core",db+"_ling",warm);
  Addresses roots;
  for (auto &row:study.at("roots")) roots.push_back(row.at("glyph"));
  for (auto &example:study.at("examples")) {
    for (auto &id:example.at("uses")) roots.push_back(id);
    for (auto label:{"all","changed"}) roots.push_back(example.at(label));
  }
  roots.push_back(study.at("four_byte"));
  auto input=candidate.assemble(roots);
  verify_paths(candidate,study,ledger);
  std::cout<<"verified common inputs="<<study.at("roots").size()<<"\n";
  controls(candidate,study,input,argc==5);
  std::cout<<"candidate pins="<<input.bundle.tools.size()<<" occurrences="
           <<input.bundle.structural_occurrences.size()<<"\n";
  Shape folded(input);
  check_roles(folded,roots,study,false);
  auto fields=inspect(folded);
  for (Count i=0;i<study.at("roots").size();++i) {
    auto &row=study.at("roots").at(i);
    require(fields.at(membership(object(row.at("language")))).at({i,{}})==row.at("mass"),
            "direct language");
    if (row.contains("class")) {
      auto key=membership(object(row.at("class")));
      require(fields.at(key).at({i,{}})==row.at("mass"), "category");
    }
  }

  // Exposure changes only the selected covering paths. Keep every
  // alternative active elsewhere and inspect all fields on the siblings.
  auto expanded=input;
  for (auto &example:study.at("examples")) for (auto label:{"all","changed"}) {
    auto id=example.at(label).get<Address>();
    auto i=std::find(roots.begin(),roots.end(),id)-roots.begin();
    auto &sel=expanded.bundle.selections.at(i);
    sel.exposure=Exposure::Parts;
    for (auto &edge:candidate.tools.at(id).parents)
      sel.parts.push_back({sel.entry,{edge.ordinal}});
  }
  std::cout<<"expanded\n";
  validate(expanded.bundle);
  check_roles(Shape(expanded),roots,study,true);
  auto original=inspect(Shape(expanded));
  for (auto &example:study.at("examples")) {
    auto slot=[&](const char *key) {
      return Count(std::find(roots.begin(),roots.end(),example.at(key).get<Address>())-roots.begin());
    };
    auto a=slot("all"), b=slot("changed");
    for (unsigned j=1;j<example.at("uses").size();++j) {
      for (auto &[key, weights]:original) {
        auto left=weights.find({a,{j}}), right=weights.find({b,{j}});
        require((left==weights.end() && right==weights.end()) ||
                (left!=weights.end() && right!=weights.end() && left->second==right->second),
                "changed sibling contribution");
      }
    }
  }
  std::cout<<"unchanged sibling weights across "<<original.size()<<" fields\n";
  for (auto &tool:expanded.bundle.tools) tool.notation.emplace("different");
  validate(expanded.bundle);
  require(inspect(Shape(expanded))==original, "notation");
  std::cout<<"changed notation, identical source and receiver weights\n";
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"function comparison: "<<e.what()<<"\n";
  return 1;
}
