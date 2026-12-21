#include "bindings.h"
#include "composed_projection_fixture.h"
#include <iostream>

namespace comparison {
namespace {
struct Recipe : Input {
  warm::Uuid epoch=warm::new_uuid();
  explicit Recipe(bool zoom=false) {
    bundle.ref={warm::new_uuid(),warm::new_uuid()};
    bundle.owner=bundle.creator=warm::new_uuid();
    bundle.recipe_version=3;
    bundle.nodes={{-1,warm::ScaleRole::Root,1.}};
    if (zoom) bundle.nodes.push_back({0,warm::ScaleRole::PrimaryStep,2.});
  }
  warm::ToolRef define(Count mass,std::vector<warm::Parent> parts={}) {
    auto object=letter_fixture::object(letter_fixture::floor_address(3100+bundle.tools.size()));
    bundle.tools.push_back({{object,warm::new_uuid()},epoch,"cross-branch",{},mass,{},{},bundle.owner});
    bundle.tools.back().parents.assign(parts.begin(),parts.end());
    return bundle.tools.back().ref;
  }
};

}  // namespace

Input role_input() {
  Recipe in;
  auto &b=in.bundle;
  const auto f=in.define(1),m=in.define(1);
  b.tools.back().member_of={f};
  const Id a{1,{}},c{2,{}};
  b.structural_occurrences={{a,f.object,0},{c,m.object,0}};
  b.selections={{1,warm::Exposure::Aggregate,{}},{2,warm::Exposure::Aggregate,{}}};
  using K=warm::FieldKind;
  b.focal_fields={{K::SiblingDefinition,f.object},{K::Membership,f.object}};
  in.pose={{a,{2,0,0}},{c,{7,0,0}}};
  warm::validate(b);
  return in;
}

namespace {
void roles(int threads) {
  auto in=role_input();
  const Id a{1,{}},c{2,{}};
  using K=warm::FieldKind;
  const auto &f=in.bundle.tools.front().ref,&m=in.bundle.tools.back().ref;
  const auto def=identity(K::SiblingDefinition,warm::key(f.object));
  const auto member=membership(f.object);
  const auto other=identity(K::SiblingDefinition,warm::key(m.object));
  for (const auto &state:exercise("roles",in,threads,{true})) {
    require(state.fields.size()==3,"overlapping definition/membership");
    for (const auto &key:{def,other,member}) {
      auto id=key==def ? a : c;
      auto &point=state.fields.at(key);
      require(point.ordered==std::vector<Source>{{id,0,1}} && point.mass==1 &&
              point.xyz==in.pose.at(id),"role centre or source");
    }
    require(state.bodies.at(a).rows.at(0).field==def && state.bodies.at(c).rows.at(0).field==other &&
            state.bodies.at(c).rows.at(1).field==member,"role response");
  }
}

void shared(unsigned left,unsigned right,bool missing,int threads) {
  Recipe input(true);
  auto &b=input.bundle;
  const auto f=input.define(1), g=input.define(1), unit=input.define(1);
  b.tools.back().member_of={f};
  const auto hidden=input.define(1);
  b.tools.back().member_of={g};
  for (Count entry:{1,2,3}) {
    unsigned count=entry==1 ? 2 : entry==2 ? 8 : 1;
    unsigned exposed=entry==1 ? left : entry==2 ? right : 0;
    auto root=input.define(count);
    Id id{entry,{}};
    b.structural_occurrences.push_back({id,root.object,1});
    input.pose[id]={entry==1 ? 1.f : 6.f,0,0};
    b.selections.push_back({entry,warm::Exposure::Aggregate,{}});
    auto &use=b.selections.back();
    if (exposed) use={entry,warm::Exposure::Parts,{id}};
    for (unsigned i=0;i<count;++i) {
      const auto &pin=entry==3 ? hidden : unit;
      b.tools.back().parents.push_back({pin,i,{},1});
      if (missing && i==7) continue;
      Id part{entry,{i}};
      b.structural_occurrences.push_back({part,pin.object,entry==1 ? 0 : 1});
      if (i<exposed) {
        use.parts.push_back(part);
        input.pose[part]={entry==1 ? 2.f*i : 6.f,0,0};
      }
    }
  }
  if (left || right) b.focal_fields={{warm::FieldKind::Membership,f.object}};
  warm::validate(b);
  auto trace=exercise("shared-"+std::to_string(left)+"-"+std::to_string(right)+
                      (missing?"-omitted":""),input,threads,{true,true});
  for (const auto &state:trace) {
    require(!state.fields.count(membership(g.object)) && !state.fields.count(identity(warm::FieldKind::SiblingDefinition,warm::key(hidden.object))),
            "dormant G opened");
    if (!left && !right) {
      require(state.fields.size()==3 && !state.fields.count(membership(f.object)),"last close");
      for (const auto &[id,body]:state.bodies)
        require(body.rows.size()==1 && body.divisor==body.rows.front().denominator,"remaining divisor");
    }
  }
  require(!trace[2].bodies.at({3,{}}).evaluated && !trace[2].bodies.at({3,{}}).pending,
          "dormant G branch entered motion");
  if (!left && !right) {
    for (const auto &[id,body]:trace[2].bodies)
      require(!body.evaluated && !body.pending && body.xyz==input.pose.at(id),"last close woke a body");
    return;
  }
  const auto &point=trace[0].fields.at(membership(f.object));
  std::map<Id,Count> expected;
  for (Count e:{1,2}) {
    const unsigned total=e==1 ? 2 : 8, open=e==1 ? left : right;
    if (open<total) expected[{e,{}}]=total-open;
    for (unsigned i=0;i<open;++i) expected[{e,{i}}]=1;
  }
  float moment=0;
  for (const auto &[id,n]:point.sources) moment+=float(n)*input.pose.at(id)[0];
  require(point.sources==expected && point.mass==10 && moment==50 && point.xyz[0]==5,"shared cover");
  std::cout<<"F sources="<<expected.size()<<" mass=10 moment=50 x=5\n";
}

// Two membership routes reach the same point. The organizer receives F
// without supplying it. The third source stays asleep during a dirty poll.
void symmetric(int threads,bool linked) {
  Recipe in;
  auto &r=in.bundle;
  const auto f=in.define(1), left=in.define(1);
  r.tools.back().member_of={f};
  const auto right=in.define(1);
  r.tools.back().member_of={f};
  const auto unit=in.define(1);
  r.tools.back().member_of={left,right};
  // Distinct sibling points keep both children moving on the second
  // ordinary tick. In the linked case the pair itself does that work.
  const auto peer=linked ? unit : in.define(1);
  if (!linked) r.tools.back().member_of={left,right};
  const auto root=in.define(2,{{unit,0,{},1},{peer,1,{},1}});
  r.tools.back().member_of={f};
  const auto other=in.define(1);
  r.tools.back().member_of={f};
  const Id p{1,{}},a{1,{0}},b{1,{1}},c{2,{}};
  r.structural_occurrences={{p,root.object,0},{a,unit.object,0},{b,peer.object,0},{c,other.object,0}};
  r.selections={{1,warm::Exposure::Parts,{p,a,b}},{2,warm::Exposure::Aggregate,{}}};
  r.focal_fields={{warm::FieldKind::Membership,f.object}};
  if (linked) {
    r.contacts={{a,b}};
    in.spans={2};
  }
  const float extent=linked ? 4.f : 5.f;
  in.pose={{p,{}},{a,{-extent,0,0}},{b,{extent,0,0}},{c,{}}};
  warm::validate(r);
  const auto trace=exercise(linked ? "fixed-centre" : "context",in,threads,{true,true});
  const auto &two=trace[2];
  const auto key=membership(f.object);
  const auto &point=two.fields.at(key);
  require(point.sources==std::map<Id,Count>{{a,1},{b,1},{c,1}} && point.mass==3 &&
          point.dirty && !two.bodies.at(c).evaluated,"dirty F lost sleeping source");
  unsigned receivers=0;
  for (const auto &row:two.bodies.at(p).rows)
    receivers+=row.field==key && row.contextual && row.numerator==2;
  require(receivers==1,"whole must receive without contributing");
  if (linked) {
    const auto &pair=trace[1].fields.at("pair/1/0/to/1/1");
    require(pair.dirty && pair.scattered && pair.xyz==XYZ{} && trace[1].bodies.at(a).xyz!=in.pose.at(a) &&
            trace[1].bodies.at(a).pending && trace[1].bodies.at(b).pending,
            "dirty pair with stationary centre lost a wake");
    in.pose[b]=in.pose[a];
    for (bool all:{false,true}) {
      auto refused=direct(in,{threads,all,{true},false,true});
      require(refused.size()==1,"published coincident pair");
      for (const auto &row:refused.front().bodies.at(a).rows)
        if (row.field==pair_key(a,b)) require(row.pair_target==in.pose[a],"expected finite target");
    }
  }
}

void large(int threads) {
  using namespace composed_fixture;
  Input in;
  auto &b=in.bundle;
  const auto owner=warm::new_uuid();
  b=folded(owner,owner,warm::new_uuid());
  expand(b,b.tools[7].ref,2);
  warm::validate(b);
  in.pose[{folded_entry,{}}]={6,0,0};
  for (const auto &id:b.selections.back().parts) in.pose[id]={2,0,0};
  const auto key=membership(b.tools[8].ref.object);
  const std::map<Id,Count> expected{{{folded_entry,{}},8*share},{{expanded_entry,{0}},2*share},
      {{expanded_entry,{1}},4*share},{{expanded_entry,{0,0,0,0,0,0}},share},
      {{expanded_entry,{0,0,0,0,0,1}},share}};
  // Check integer bindings before generating any floating-point operations.
  std::map<Id,Count> bound;
  Count total=0;
  for (const auto &field:Shape(in).fields) if (field.key==key)
    for (const auto &[id,ordinal,mass]:field.sources) {
      bound[id]+=mass;
      total+=mass;
    }
  require(bound==expected && total==16*share,"large exact shares");
  const auto trace=exercise("large",in,threads,{true,true});
  const auto &p=trace.front().fields.at(key);
  require(p.sources==expected && p.mass==float(total),"large field publication");
  require(trace.front().fields.at(membership(b.tools[10].ref.object)).sources==expected,
          "repeated membership credited twice");
  std::cout<<"Z9 exact="<<total<<" sources="<<p.sources.size()<<"\n";
}

void contacts(int threads) {
  Recipe in;
  auto &r=in.bundle;
  const auto u=in.define(2),v=in.define(2),w=in.define(2),partial=in.define(1);
  r.tools.front().member_of={partial};
  const std::vector<warm::Parent> bytes{{u,0,{},2},{v,1,{},2},{w,2,{},2}};
  const auto whole_a=in.define(1),whole_p=in.define(1),tile=in.define(6,bytes);
  r.tools.back().member_of={whole_a};
  const auto sibling=in.define(6,bytes);
  const auto root=in.define(12,{{tile,0,{},6},{sibling,1,{},6}});
  r.tools.back().member_of={whole_p};
  auto qa=in.define(6);
  r.tools.back().member_of={whole_a};
  auto qp=in.define(12);
  r.tools.back().member_of={whole_p};
  const Id p{7,{}},a{7,{0}},b{7,{1}},x{7,{0,0}},y{7,{0,1}},z{7,{0,2}},o{8,{}},q{9,{}};
  r.nodes.push_back({0,warm::ScaleRole::PrimaryStep,1.});
  r.structural_occurrences={{p,root.object,0},{a,tile.object,0},{b,sibling.object,0},
      {x,u.object,0},{y,v.object,0},{z,w.object,0},{{7,{1,0}},u.object,0},
      {{7,{1,1}},v.object,0},{{7,{1,2}},w.object,1},{o,qa.object,0},{q,qp.object,0}};
  r.selections={{7,warm::Exposure::Parts,{p,a,x,y,z,b}},
      {8,warm::Exposure::Aggregate,{}},{9,warm::Exposure::Aggregate,{}}};
  r.focal_fields={{warm::FieldKind::Membership,whole_p.object}};
  r.contacts={{a,b},{x,y},{y,z}};
  in.spans={2,1,1};
  constexpr float start=5.4618053436279296875f;
  in.pose={{p,{}},{a,{start,0,0}},{b,{start+4,0,0}},{x,{start-2.875f,0,0}},
      {y,{float(start-0.2916666865348816),0,0}},{z,{start+2.8125f,0,0}},
      {o,{12-start,0,0}},{q,{-2,0,0}}};
  warm::validate(r);
  const auto trace=exercise("pairs",in,threads,{true,false,true,true});
  const auto &first=trace.at(1).bodies;
  require(first.at(a).divisor==24 && first.at(b).divisor==42 && first.at(y).divisor==14,
          "mixed target levels");
  require(first.at(a).xyz[0]==7.682291031f && first.at(b).xyz[0]==8.960315704f &&
          first.at(y).xyz[0]==7.516616821f,"mixed publication");
  std::vector<float> targets;
  for (const auto &row:trace.front().bodies.at(y).rows)
    if (row.field.find("pair/")==0) targets.push_back(row.pair_target[0]);
  require(targets==std::vector<float>{4.378472328f,6.222222328f},"completed pair poses");
  require(trace[2].bodies.at(y).xyz==first.at(y).xyz &&
          trace[4].bodies.at(y).xyz[0]==7.914365768f,"mixed hold and resume");
  for (const auto &id:{a,p}) {
    unsigned count=0;
    for (const auto &row:first.at(id).rows) count+=row.contextual;
    require(count==1,"missing contextual whole");
  }
  std::cout<<"mixed divisors=24,42,14\n";
}
}  // namespace

void phase_two(const std::string &which,int threads) {
  if (which=="roles") roles(threads);
  else if (which=="fields") {
    shared(2,0,false,threads);
    shared(2,3,false,threads);
    shared(2,8,false,threads);
    shared(0,0,false,threads);
    shared(0,8,false,threads);
  } else if (which=="omitted") {
    shared(2,0,true,threads);
    shared(2,7,true,threads);
  } else if (which=="large") large(threads);
  else if (which=="context") symmetric(threads,false);
  else if (which=="pairs") {
    symmetric(threads,true);
    contacts(threads);
  }
  else throw std::runtime_error("unknown comparison");
}
}  // namespace comparison
