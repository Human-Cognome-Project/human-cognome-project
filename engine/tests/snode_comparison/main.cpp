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
  return key.substr(key.find('/')==36 ? 37 : 0);
}
void compare(const Trace &ref,const Trace &tree,const Schedule &schedule,bool check_work) {
  require(ref.size()==tree.size() && tree.size()==schedule.advance.size()+1,"tick inventory");
  for (std::size_t t=0;t<ref.size();++t) {
    std::string prefix="tick "+std::to_string(t)+" ";
    const auto &a=ref[t], &b=tree[t];
    require(a.bodies.size()==b.bodies.size() && a.fields.size()==b.fields.size(),prefix+"inventory");
    for (auto &[key,x] : a.fields) {
      auto &y=b.fields.at(key);
      auto label=prefix+key;
      require(x.sources==y.sources,label+" exact sources");
      equal(label+" mass",x.mass,y.mass);
      equal(label+" centre",x.xyz,y.xyz);
      if (check_work) std::cout << prefix << short_key(key) << " centre=" << y.xyz[0]
                                << " mass=" << y.mass << '\n';
    }
    for (auto &[id,x] : a.bodies) {
      const auto &y=b.bodies.at(id);
      auto label=prefix+name(id);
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
        float weight=0;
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
          weight+=float(row.numerator);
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
        require(r.field==v.field && r.self==v.self,tag+" role or field "+v.field);
        require(r.numerator==v.numerator && r.denominator==v.denominator,tag+" exact fraction");
        equal(tag,r.offset,v.offset);
        if (check_work) std::cout << " " << short_key(v.field) << (v.self?"[self]":"")
                                  << "*" << v.numerator << "/" << v.denominator << "@" << v.offset[0];
      }
      if (check_work) std::cout << '\n';
    }
  }
}
float self(const State &state,Id id) {
  for (auto &r : state.bodies.at(id).rows) if (r.self) return r.offset[0];
  throw std::runtime_error("missing self");
}
// Characterize the reference's disappearing carry separately. Both paths
// must match within each mode. No other case permits a numerical mode split.
void disappearing_carry(const Trace &selective,const Trace &all,const Input &input) {
  compare({selective[0],selective[1]},{all[0],all[1]},{1,false,{true}},false);
  const auto b=input.bundle.selections.front().parts.back();
  const auto key=warm::key(input.bundle.focal_fields.front().object);
  const auto &one=selective[1].bodies.at(b);
  const auto &sleeping=selective[2].bodies.at(b), &awake=all[2].bodies.at(b);
  constexpr float u=0x1p-20f;
  // In units of an FP32 ulp at 10, (3 + 8 + 0 + 3)/4 = 3.5.
  // Carry -4 holds B on tick one. Without it, +3.5 rounds to +4.
  equal("prior carry",-4*u,one.carry[0]);
  equal("carry ended",0,awake.carry[0]);
  equal("held child",10-22*u,one.xyz[0]);
  equal("reevaluated child",10-18*u,awake.xyz[0]);
  equal("all F",10-17*u,all[2].fields.at(key).xyz[0]);
  if (sleeping.evaluated) {
    compare(selective,all,{1,false,{true,true}},false);
    return;
  }
  require(!one.pending && awake.evaluated,"carry selection");
  equal("sleeping child",10-22*u,sleeping.xyz[0]);
  equal("selective F",10-19*u,selective[2].fields.at(key).xyz[0]);
  for (auto &[id,body]:selective[2].bodies)
    if (!(id==b)) equal(name(id),body.xyz,all[2].bodies.at(id).xyz);
  std::cout << "observed mode difference at tick 2 " << name(b)
            << " skipped vs evaluated, X 0x" << std::hex << bits(sleeping.xyz[0])
            << " vs 0x" << bits(awake.xyz[0]) << std::dec << '\n';
}

void run(const std::string &label,const Input &input,int threads,const std::vector<bool> &steps) {
  Trace selective;
  for (bool all : {false,true}) {
    std::cout << label << " CPU workers=" << threads << " all=" << all << std::endl;
    Schedule schedule{threads,all,steps};
    const auto tree=direct(input,schedule);
    const auto ref=reference(input,schedule);
    compare(ref,tree,schedule,true);
    if (all && label=="carry-end") disappearing_carry(selective,tree,input);
    else if (all) compare(selective,tree,schedule,false);
    else selective=tree;
  }
  const Id p{7,{}}, other{9,{}};
  auto child=input.bundle.selections.front().parts.back();
  auto &one=selective.at(1), &two=selective.at(2);
  const auto &f=selective.front().fields.at(warm::key(input.bundle.focal_fields.front().object));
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
    require(!one.bodies.at(other).pending && !two.bodies.at(other).evaluated,"sleeping entry");
  } else if (label=="descendant") {
    require(!one.bodies.at(p).pending && !two.bodies.at(p).evaluated &&
            two.bodies.at(child).evaluated,"awake descendant did not select its entry");
  } else if (label=="hold") {
    require(self(one,p)!=0 && self(one,p)==self(two,p),"hold consumed self");
    for (auto &[id,b] : two.bodies) equal("hold",one.bodies.at(id).xyz,b.xyz);
  } else {
    require(two.bodies.at(p).xyz!=input.pose.at(p) && two.bodies.at(other).xyz!=input.pose.at(other),
            "both entries must move");
  }
}
}  // namespace comparison

int main(int argc,char **argv) try {
  using namespace comparison;
  require(argc==2,"supply CPU workers");
  auto threads=std::stoi(argv[1]);
  std::cout << std::setprecision(9);
  require(threads==1 || threads==2,"expected one or two workers");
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
  run("carry-end",hidden,threads,{true,true});
} catch (const std::exception &error) {
  std::cerr << "snode comparison: " << error.what() << '\n';
  return 1;
}
