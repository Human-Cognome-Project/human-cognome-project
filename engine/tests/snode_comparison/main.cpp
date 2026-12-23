#include "comparison.h"
#include "letter_projection_fixture.h"
#include <iostream>
#include <cstring>
#include <iomanip>
#include <sstream>

namespace comparison {
Input fixture(bool hidden, bool reverse) {
  Input input;
  auto &b = input.bundle;
  // Stable test pins across worker counts. Changes to construction or
  // selection get a distinct revision, while pose changes are live inputs.
  const auto pin = [](int n) {
    return warm::Uuid("00000000-0000-4000-8000-" + std::to_string(100000000000LL+n));
  };
  const auto epoch = pin(1);
  b.owner = b.creator = pin(2);
  b.ref = {pin(3),pin(4+2*int(reverse)+int(hidden))};
  b.recipe_version = 3;
  b.nodes = {{-1,warm::ScaleRole::Root,1.}};
  auto define = [&](Count m, std::vector<warm::Parent> children={}) {
    auto key = letter_fixture::object(letter_fixture::floor_address(3400+b.tools.size()));
    auto revision = pin(10+int(b.tools.size())+(reverse ? 10 : 0));
    b.tools.push_back({{key,revision},epoch,"direct-comparison",{},m,{},{},b.owner});
    b.tools.back().parents.assign(children.begin(),children.end());
    return b.tools.back().ref;
  };
  auto f = define(1), a = define(1), part = define(1);
  b.tools.back().member_of = {f};
  b.focal_fields = {{warm::FieldKind::Membership,f.object}};
  auto c = define(2,{{reverse ? part : a,0,{},1},{reverse ? a : part,1,{},1}});
  const auto parts = b.tools.back().parents;
  auto p = define(2,{{c,0,{},2}});
  for (Count lane : {7,9}) {
    b.structural_occurrences.push_back({{lane,{}},p.object,0});
    b.structural_occurrences.push_back({{lane,{0}},c.object,0});
    for (const auto &edge : parts)
      b.structural_occurrences.push_back({{lane,{0,edge.ordinal}},edge.target.object,0});
  }
  Id child{7,{0,reverse ? 0u : 1u}};
  b.selections = {{7,warm::Exposure::Parts,{{7,{}}}},{9,warm::Exposure::Aggregate,{}}};
  if (!hidden) b.selections.front().parts.push_back({7,{0}});
  b.selections.front().parts.push_back(child);
  input.pose = {{{7,{}},{10,0,0}},{{7,{0}},{12,0,0}},{child,{15,0,0}},{{9,{}},{30,0,0}}};
  warm::validate(b);
  return input;
}

std::uint32_t bits(float x) {
  std::uint32_t v;
  std::memcpy(&v,&x,sizeof(v));
  return v;
}
void equal(const std::string &label,float expected,float actual) {
  auto diff = bits(expected)^bits(actual);
  if (!diff) return;
  int bit=31;
  while (!(diff & (1u<<bit))) --bit;
  std::ostringstream text;
  text << std::setprecision(9);
  text << label << " first differing bit " << bit << " expected " << expected
       << " (0x" << std::hex << bits(expected) << ") observed " << std::dec
       << actual << " (0x" << std::hex << bits(actual) << ")";
  throw std::runtime_error(text.str());
}
void equal(const std::string &label,const XYZ &expected,const XYZ &actual) {
  for (int a=0;a<3;++a) equal(label+"."+std::string(1,"xyz"[a]),expected[a],actual[a]);
}
std::string short_key(const std::string &key) {
  for (std::string prefix:{"definition/","membership/","ordinal/"})
    if (key.find(prefix)==0) return prefix+short_key(key.substr(prefix.size()));
  return key.substr(key.find('/')==36 ? 37 : 0);
}
void compare(const Trace &ref,const Trace &tree,std::size_t steps,bool check_work) {
  require(ref.size()==tree.size() && tree.size()==steps+1,"tick inventory");
  for (std::size_t t=0;t<ref.size();++t) {
    std::string prefix="tick "+std::to_string(t)+" ";
    const auto &a=ref[t], &b=tree[t];
    require(a.bodies.size()==b.bodies.size() && a.fields.size()==b.fields.size(),prefix+"inventory");
    for (auto &[key,x] : a.fields) {
      auto &y=b.fields.at(key);
      auto label=prefix+key;
      require(x.sources==y.sources,label+" exact sources");
      require(x.ordered==y.ordered,label+" ordered sources/ordinals");
      equal(label+" mass",x.mass,y.mass);
      equal(label+" centre",x.xyz,y.xyz);
      if (check_work) {
        std::cout << prefix << short_key(key) << " centre=" << y.xyz[0] << " mass=" << y.mass
                  << " dirty=" << y.dirty << " scatter=" << y.scattered;
        if (!t) for (const auto &[id,ordinal,n]:y.ordered)
          std::cout << " " << name(id) << "[" << ordinal << "]*" << n;
        std::cout << '\n';
      }
    }
    for (auto &[id,x] : a.bodies) {
      const auto &y=b.bodies.at(id);
      auto label=prefix+name(id);
      equal(label+" divisor",x.divisor,y.divisor);
      if (check_work) {
        require(x.evaluated==y.evaluated,label+" evaluation expected "+std::to_string(x.evaluated)+" observed "+std::to_string(y.evaluated));
        require(x.pending==y.pending,label+" next wake expected "+std::to_string(x.pending)+" observed "+std::to_string(y.pending));
        std::cout << label << " evaluated=" << y.evaluated << " pending=" << y.pending;
      }
      // Rebuild the reference target from the production observation in
      // its original order. The candidate reports carry and target from IR.
      if (t && check_work && x.evaluated) {
        auto &prev=ref[t-1].bodies.at(id);
        XYZ carry{}, sum{};
        const float weight=prev.divisor;
        Id parent=id;
        while (!parent.path.empty()) {
          parent.path.pop_back();
          if (!a.bodies.count(parent)) continue;
          for (int k=0;k<3;++k)
            carry[k]=a.bodies.at(parent).xyz[k]-ref[t-1].bodies.at(parent).xyz[k];
          break;
        }
        equal(label+" carry",carry,y.carry);
        for (auto &row:prev.rows) {
          for (int k=0;k<3;++k) sum[k]+=float(row.numerator)*row.offset[k];
        }
        require(weight>0,label+" divisor");
        XYZ raw;
        for (int k=0;k<3;++k) {
          float offset=sum[k]/weight;
          if (carry[k]!=0) offset+=carry[k];
          raw[k]=prev.xyz[k]+offset;
        }
        equal(label+" requested",raw,y.target);
        std::cout << " divisor=" << weight << " carry=" << carry[0] << " raw=" << raw[0];
      }
      equal(label+" publication",x.xyz,y.xyz);
      require(x.rows.size()==y.rows.size(),label+" ordered response count");
      if (check_work) std::cout << " x=" << y.xyz[0] << " inputs";
      for (std::size_t j=0;j<x.rows.size();++j) {
        const auto &r=x.rows[j], &v=y.rows[j];
        auto tag=label+" operand "+std::to_string(j)+" "+r.field;
        require(r.field==v.field && r.self==v.self && r.contextual==v.contextual,
                tag+" role or field "+v.field);
        equal(tag+" link target",r.pair_target,v.pair_target);
        require(r.numerator==v.numerator && r.denominator==v.denominator,tag+" exact fraction");
        equal(tag,r.offset,v.offset);
        if (check_work) std::cout << " " << short_key(v.field) << (v.self?"[self]":v.contextual?"[context]":"")
                                  << "*" << v.numerator << "/" << v.denominator << "@" << v.offset[0];
        if (check_work && v.field.find("pair/")==0) std::cout << "->" << v.pair_target[0];
      }
      if (check_work) std::cout << '\n';
    }
  }
}
float self(const State &state,Id id) {
  for (auto &r : state.bodies.at(id).rows) if (r.self) return r.offset[0];
  throw std::runtime_error("missing self");
}
// Trial diagnostics can change on a discarded attempt. Only committed
// poses, ordered inputs, field values and outstanding work must survive.
void check_preserved(const State &before,const State &after) {
  compare({before},{after},0,false);
  for (const auto &[id,b] : before.bodies)
    require(b.pending==after.bodies.at(id).pending,name(id)+" pending changed");
}

void disappearing_carry(const Trace &trace,const Input &input) {
  const Id p{7,{}}, other{9,{}};
  const auto b=input.bundle.selections.front().parts.back();
  const auto key=membership(input.bundle.focal_fields.front().object);
  const auto &one=trace[1].bodies.at(b), &two=trace[2].bodies.at(b);
  constexpr float u=0x1p-20f;
  // In units of an FP32 ulp at 10, (3 + 8 + 0 + 3)/4 = 3.5.
  // Carry -4 holds B on tick one. Without it, +3.5 rounds to +4.
  require(one.evaluated && one.pending && two.evaluated,"lost carry recheck");
  equal("prior carry",-4*u,one.carry[0]);
  equal("held child",10-22*u,one.xyz[0]);
  equal("held F",10-19*u,trace[1].fields.at(key).xyz[0]);
  equal("carry ended",XYZ{},two.carry);
  equal("reevaluated child",10-18*u,two.xyz[0]);
  equal("updated F",10-17*u,trace[2].fields.at(key).xyz[0]);
  equal("next self",4*u,self(trace[2],p));
  require(!trace[1].bodies.at(other).pending && !trace[2].bodies.at(other).evaluated &&
          trace[2].bodies.at(other).pending && trace[3].bodies.at(other).evaluated,
          "folded entry must sleep through motion then wake on field change");
  const auto &six=trace[6].bodies.at(b), &seven=trace[7].bodies.at(b);
  require(!six.pending && seven.evaluated && seven.pending,"renewed carry missed sleeping B");
  equal("renewed carry",-2*u,seven.carry[0]);
  equal("renewed carry held B",six.xyz,seven.xyz);
  for (int tick : {9,10,11}) {
    const auto &folded=trace[tick].bodies.at(other);
    require(!folded.evaluated && !folded.pending,"unaffected entry woke");
  }
  equal("final recheck carry",XYZ{},trace[10].bodies.at(b).carry);
  equal("unchanged recheck",trace[9].bodies.at(b).xyz,trace[10].bodies.at(b).xyz);
  require(trace[10].bodies.at(b).evaluated && !trace[10].bodies.at(b).pending &&
          !trace[11].bodies.at(b).evaluated && !trace[11].bodies.at(b).pending,
          "unchanged recheck did not sleep");
}

Trace exercise(const std::string &label,const Input &input,int threads,const std::vector<bool> &steps) {
  Trace selective;
  for (bool all : {false,true}) {
    std::cout << label << " CPU workers=" << threads << " all=" << all << std::endl;
    Schedule schedule{threads,all,steps,label=="carry-retry"};
    const auto tree=direct(input,schedule);
#ifndef HCP_CONTACT_REFERENCE
    if (input.spans.empty())
#endif
    {
      const auto ref=reference(input,schedule);
      compare(ref,tree,steps.size(),true);
    }
    if (all) compare(selective,tree,steps.size(),false);
    else selective=tree;
  }
  return selective;
}

Trace run(const std::string &label,const Input &input,int threads,const std::vector<bool> &steps) {
  auto selective=exercise(label,input,threads,steps);
  const Id p{7,{}}, other{9,{}};
  auto child=input.bundle.selections.front().parts.back();
  auto &one=selective.at(1), &two=selective.at(2);
  const auto &f=selective.front().fields.at(membership(input.bundle.focal_fields.front().object));
  require(f.sources==std::map<Id,Count>{{child,1},{other,1}} && f.mass==2,"shared F cover");
  if (label=="expiry") {
    require(self(one,p)!=0 && self(two,p)==0 && two.bodies.at(p).pending,"self expiry");
    for (auto &[id,b] : two.bodies) equal("cancellation",one.bodies.at(id).xyz,b.xyz);
    auto &three=selective.at(3);
    require(!two.bodies.at(child).pending && three.bodies.at(child).evaluated &&
            three.bodies.at(child).carry[0]!=0 && three.bodies.at(p).xyz!=two.bodies.at(p).xyz,
            "expired change must wake P and carry sleeping B");
    require(!two.bodies.at(other).pending && !three.bodies.at(other).evaluated,
            "folded contributor should sleep through tick three");
  } else if (label=="carry-end") {
    disappearing_carry(selective,input);
  } else if (label=="descendant") {
    require(!one.bodies.at(p).pending && !two.bodies.at(p).evaluated &&
            two.bodies.at(child).evaluated,"awake descendant did not select its entry");
  } else if (label=="hold" || label=="carry-hold") {
    require(self(one,p)!=0 && self(one,p)==self(two,p),"hold consumed self");
    for (auto &[id,b] : two.bodies) equal("hold",one.bodies.at(id).xyz,b.xyz);
  } else if (label=="open" || label=="hidden") {
    require(two.bodies.at(p).xyz!=input.pose.at(p) && two.bodies.at(other).xyz!=input.pose.at(other),
            "both entries must move");
  }
  return selective;
}
}  // namespace comparison

int main(int argc,char **argv) try {
  using namespace comparison;
#ifdef HCP_COST
  if (argc>2 && std::string(argv[2])=="exchange") return cost::exchange(argc,argv);
  if (argc>3 && std::string(argv[2])=="traversal") return cost::traversal(argc,argv);
  if (argc>3) return cost::run(argc,argv);
#endif
  require(argc==2 || argc==3,"supply CPU workers and optional case");
  auto threads=std::stoi(argv[1]);
  std::cout << std::setprecision(9);
  require(threads==1 || threads==2,"expected one or two workers");
  if (argc==3) {
#ifndef HCP_CONTACT_REFERENCE
#ifdef HCP_COST
    cost::cuda=std::string(argv[2])=="reuse-cuda";
#endif
    if (cost::cuda || std::string(argv[2])=="reuse" || std::string(argv[2])=="reuse-ir") {
      reuse(threads,std::string(argv[2])=="reuse-ir");
      return 0;
    }
    if (std::string(argv[2])=="live") live(threads);
    else
#endif
      phase_two(argv[2],threads);
    return 0;
  }
  auto open=fixture(false,false), hidden=fixture(true,false);
  corrections(open,threads,-1,18);
  corrections(hidden,threads,-1,19);
  corrections(open,threads,-4,15);
  run("open",open,threads,{true,true});
  run("hidden",hidden,threads,{true,true});
  auto swapped=fixture(false,true);
  swapped.pose.at({7,{0,0}})[1]=-3;
  swapped.pose.at({9,{}})[2]=5;
  run("hold",swapped,threads,{true,false,true});
  swapped.pose.at({7,{0,0}})={8,0,0};
  swapped.pose.at({9,{}})={14,0,0};
  run("descendant",swapped,threads,{true,true});
  // Exact neighbours of 10 on the retained FP32 lattice.
  constexpr float unit=0x1p-19f;
  auto b=hidden.bundle.selections.front().parts.back();
  hidden.pose.at(b)[0]=10-6*unit;
  hidden.pose.at({9,{}})[0]=10-unit;
  run("expiry",hidden,threads,{true,true,true});
  hidden.pose.at(b)[0]=10-11*unit;
  hidden.pose.at({9,{}})[0]=10-8*unit;
  const auto clean=run("carry-end",hidden,threads,std::vector<bool>(11,true));
  const auto retry=run("carry-retry",hidden,threads,{true,true});
  check_preserved(clean[2],retry[2]);
  for (const auto &[id,body] : clean[2].bodies)
    require(body.evaluated==retry[2].bodies.at(id).evaluated,name(id)+" retry selection");
  const auto hold=run("carry-hold",hidden,threads,{true,false,true});
  require(hold[3].bodies.at(b).evaluated,"resume skipped B");
  equal("resume carry",XYZ{},hold[3].bodies.at(b).carry);
  check_preserved(clean[2],hold[3]);
} catch (const std::exception &error) {
  std::cerr << "snode comparison: " << error.what() << '\n';
  return 1;
}
