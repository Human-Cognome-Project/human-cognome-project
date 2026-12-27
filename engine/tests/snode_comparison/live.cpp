#include "comparison.h"
#include "composed_projection_fixture.h"
#include <iostream>
#ifdef HCP_COST
#include "shared_manager.h"
#include "signal_guard.h"
#include "live_restart.h"
#include "picosha2.h"
#include <fcntl.h>
#include <unistd.h>
#include <fstream>
#include <filesystem>
#include <set>
#include <chrono>
#include "letter_projection_fixture.h"
#include "roster.h"
#include "live_pin.inc"
#include "study_checkpoint.inc"
#include "roster.inc"
#endif

namespace comparison {
namespace {
const Id root{7,{}},a{7,{0}},b{7,{1}},left{7,{0,0}},right{7,{0,1}};
const Action advance{"advance",{},Outcome::Applied,{},true};

Study cover() {
  Study s;
  const auto owner=warm::new_uuid();
  s.input.bundle=composed_fixture::single_level_cover(owner,owner,warm::new_uuid());
  s.fresh=true;
  // Tick zero of the independent #586 placement. No completed tick
  // observation is used to initialize the candidate.
  s.input.pose={{root,{-.499977529f,-.414967537f,.101352602f}},
                {a,{.391611278f,.467955709f,-.310310215f}},
                {b,{.0149758244f,-.101991609f,-.237093836f}}};
  s.actions={advance,{"same",{{},{0},{1}},Outcome::Unchanged},
      {"incomplete",{{0}},Outcome::Incomplete},{"children",{{0},{1}}},
      {"residual",{{},{0}}},{"redisclose",{{0},{1}}},{"refold"},advance};
  return s;
}

Study hidden() {
  Study s;
  s.input=fixture(false,false);
  s.input.bundle.focal_fields.clear(); // F may close
  s.input.pose[root]={14,0,0};
  s.input.pose[a]={16,0,0};
  s.input.pose[right]={19,0,0};
  s.actions={{"hide-C",{{},{0,1}}},{"fold-B"},
      {"move-P-reopen-B",{{},{0,1}},Outcome::Applied,{{root,16}}},
      {"show-C",{{},{0},{0,1}}},advance};
  return s;
}

Study disclosure(bool low) {
  Study s=hidden();
  auto &use=s.input.bundle.selections.front();
  use.exposure=low ? warm::Exposure::Parts : warm::Exposure::Aggregate;
  use.parts.clear();
  s.input.pose.erase(a);
  s.input.pose.erase(right);
  if (low) {
    use.parts={root,left};
    s.input.pose[left]={11,0,0};
  }
  s.actions={{"first-B",{{},{0,1}}},{"first-C",{{},{0},{0,1}}},
             {"fold-new"},{"return-new",{{},{0,1}},Outcome::Applied,{{root,16}}},advance};
  return s;
}

Study crossing() {
  Study s=hidden();
  auto &r=s.input.bundle;
  r.nodes.push_back({0,warm::ScaleRole::PrimaryStep,2.});
  for (auto &row:r.structural_occurrences) if (row.id.path.size()==2) row.node=1;
  s.actions={{"missing-level",{{},{0,1}},Outcome::Incomplete},{"fold-level",{{},{0}}},
             {"return-level",{{},{0},{0,1}}},advance};
  return s;
}

// A refused edit of 7 must not change the starting selection for 9.
void after_refusal(int threads) {
  auto rejected=crossing();
  rejected.actions.resize(1);
  rejected.actions.push_back({"open-9",{{},{0},{0,1}},Outcome::Applied,{},false,Roster::Keep,9});
  rejected.actions.push_back(advance);
  auto clean=rejected;
  clean.actions.erase(clean.actions.begin());
  for (bool all:{false,true}) {
    auto actual=direct_live(rejected,threads,all,false);
    auto expected=direct_live(clean,threads,all,false);
#ifdef HCP_GEOMETRY_REFERENCE
    auto prepared=reference(rejected.input,{threads,all,{}},&rejected);
    compare(prepared,actual,actual.size()-1,false);
#endif
    check_preserved(actual.front(),actual.at(1));
    actual.erase(actual.begin());
    compare(expected,actual,expected.size()-1,false);
    for (std::size_t i=0;i<expected.size();++i) {
      auto &x=actual[i],&y=expected[i];
      check_preserved(y,x);
      require(x.tick==y.tick && x.generation==y.generation && x.saved==y.saved &&
              x.bodies_claimed==y.bodies_claimed && x.fields_claimed==y.fields_claimed,
              "refusal contaminated next entry");
    }
    require(actual.at(1).bodies.count({9,{0,1}}) && actual.at(1).generation==2,"missing entry 9");
  }
}

constexpr float large=0x1.fp127f;
Study siblings() {
  Study s;
  auto &r=s.input.bundle;
  const auto owner=warm::new_uuid();
  r=composed_fixture::separated(owner,owner,warm::new_uuid());
  r.nodes.resize(1);
  r.focal_fields.clear();
  for (auto &row:r.structural_occurrences) row.node=0;
  r.selections.front()={7,warm::Exposure::Parts,{root,a,left,right}};
  s.input.pose={{root,{10,0,0}},{a,{12,0,0}},{left,{15,0,0}},{right,{12,0,0}}};
  const Paths open{{},{0},{0,0},{0,1}};
  s.actions={{"fold-all"},{"through-C",{{},{0,0}}},{"restore-zero",open},
      {"fold-A",{{},{0},{0,1}},Outcome::Applied,{{a,0},{left,large}}},
      {"fold-sibling",{{},{0}},Outcome::Applied,{{a,0x1p124f},{right,0x1.4p124f}}},
      {"overflow",{{},{0},{0,0}},Outcome::Overflow},
      {"retry-A",{{},{0},{0,0}},Outcome::Applied,{{a,0}}},{"return-B",open}};
  return s;
}

Study growth() {
  Study s;
  s.input=role_input();
  s.grow=true;
  const Action add{"add",{},Outcome::Applied,{},false,Roster::Add};
  s.actions={add,advance,{"remove",{},Outcome::Applied,{},false,Roster::Remove},add,advance};
  return s;
}

void verify(const Study &s,const Trace &trace) {
  if (s.fresh) {
    const auto group=membership(s.input.bundle.tools.at(5).ref.object);
    auto &first=trace.at(1);
    require(first.bodies.at(a).xyz==XYZ{.599766612f,.549807787f,-.46994555f},"#553 survivor");
    for (int i=2;i<=6;++i) {
      auto &frame=trace.at(i);
      require(frame.tick==1 && frame.bodies.at(a).xyz==first.bodies.at(a).xyz &&
              frame.bodies_claimed.at(a)==first.bodies_claimed.at(a),"survivor drift");
      auto &point=frame.fields.at(group);
      Id donor=i==5 ? root : b;
      require(point.sources==std::map<Id,Count>{{a,2},{donor,2}} &&
              point.xyz[0]==(i==5 ? .572864056f : .545961559f),"immediate cover centre");
    }
    require(trace.at(6).bodies.at(b).xyz==first.bodies.at(b).xyz &&
            first.bodies.at(b).xyz[0]==.492156506f,"#553 returning child");
    require(trace.at(7).fields.at(group).sources==std::map<Id,Count>{{root,4}} &&
            trace.at(8).tick==2 && trace.at(8).generation==5,"#553 final cover");
    for (auto &row:trace.at(5).bodies.at(root).rows)
      if (row.self) require(row.offset==XYZ{},"replaced history");
  } else if (s.grow) {
    auto pin=s.input.bundle.tools.front().ref.object;
    auto def=identity(warm::FieldKind::SiblingDefinition,warm::key(pin));
    for (auto &frame:trace)
      require(frame.fields_claimed.at(def)==1 && frame.fields.at(def).xyz[0]==2 &&
              frame.bodies_claimed.at({1,{}})==1,"lost F definition");
    require(trace.at(1).fields.size()==3 && trace.at(3).fields.size()==1 &&
            trace.at(4).fields.at(membership(pin)).xyz[0]==7 &&
            trace.at(4).fields_claimed.at(membership(pin))!=trace.at(1).fields_claimed.at(membership(pin)),
            "F role reuse");
  } else if (s.actions.front().label=="first-B") {
    require(trace.front().saved.empty() && !trace.front().bodies.count(right) &&
            trace.at(1).bodies.at(right).xyz==XYZ{14,0,0} &&
            trace.at(2).bodies.at(a).xyz==XYZ{14,0,0} &&
            trace.at(3).saved.at(right)==XYZ{} && trace.at(3).saved.at(a)==XYZ{} &&
            trace.at(4).bodies.at(right).xyz==XYZ{16,0,0},"first disclosure or zero restoration");
  } else if (s.input.bundle.nodes.size()==2) {
    require(trace.at(1).generation==1 && trace.at(2).saved.at(right)==XYZ{3,0,0} &&
            trace.at(3).bodies.at(right).xyz[0]==19,"declared level crossing");
  } else if (s.input.pose.count({9,{}})) {
    const auto f=membership(s.input.bundle.tools.front().ref.object);
    auto &fold=trace.at(2),&open=trace.at(3);
    require(!fold.fields.count(f) && fold.saved.at(a)==XYZ{2,0,0} &&
            fold.saved.at(right)==XYZ{3,0,0},"last close");
    require(!open.bodies.count(a) && open.bodies.at(right).xyz[0]==21 &&
            open.fields.at(f).xyz[0]==25.5f &&
            open.fields.at(f).sources==std::map<Id,Count>{{right,1},{{9,{}},1}},"reopen F");
    require(trace.at(4).bodies.at(a).xyz[0]==18 && trace.at(4).bodies.at(right).xyz[0]==21 &&
            trace.at(4).bodies_claimed.at(right)==open.bodies_claimed.at(right),"C displaced B");
  } else {
    require(trace.at(1).saved.at(right)==XYZ{} && trace.at(2).bodies.at(left).xyz[0]==15 &&
            trace.at(3).bodies.at(right).xyz[0]==12,"zero offset or hidden origin");
    require(trace.at(6).saved.at(left)[0]==large && trace.at(7).bodies.at(left).xyz[0]==large &&
            trace.at(8).bodies.at(right).xyz[0]==0x1p122f,"dormant overflow or retry");
  }
}

#ifdef HCP_GEOMETRY_REFERENCE
// #586 inject_position_value bypasses packet invalidation. In the overflow
// fixture the root's sole child stays in its cohort through five observations.
// Pin that difference explicitly, then derive the refreshed expectation from
// the *prepared* child alone. Never mutate either captured trace.
void geometry(const Study &s,const Trace &prepared,const Trace &tree) {
  require(prepared.size()==tree.size(),"live observation count");
  for (std::size_t i=0;i<tree.size();++i) {
    const auto &ref=prepared[i];
    require(ref.generation==tree[i].generation && ref.tick==tree[i].tick,"live epoch");
    for (auto &[id,body]:ref.bodies)
      require(body.pending==tree[i].bodies.at(id).pending,"live pending "+name(id));
    if (s.actions.front().label!="fold-all" || i<4) {
      compare({ref},{tree[i]},0,false);
      continue;
    }
    const auto packet=identity(warm::FieldKind::ParentValue,
        warm::key(s.input.bundle.tools.front().ref.object),{},name(root));
    auto expected=ref;
    auto &point=expected.fields.at(packet);
    const auto x=ref.bodies.at(a).xyz;
    require(point.sources==std::map<Id,Count>{{a,2}} && point.xyz==XYZ{12,0,0},
            "prepared injection control changed");
    std::cout<<"sibling injection frame="<<i<<" prepared centre="<<point.xyz[0]
             <<" refreshed expectation="<<x[0]<<std::endl;
    point.xyz=x;
    unsigned rows=0;
    for (auto &row:expected.bodies.at(a).rows) if (row.field==packet) {
      require(row.offset==XYZ{12-x[0],0,0},"prepared injection response changed");
      row.offset={};
      ++rows;
    }
    require(rows==1,"missing injected child response");
    compare({expected},{tree[i]},0,false);
  }
}
#endif

void run_live(const Study &s,int threads) {
  Trace selective;
  for (bool all:{false,true}) {
    std::cout<<"live "<<s.actions.front().label<<" workers="<<threads<<" all="<<all<<std::endl;
    auto tree=direct_live(s,threads,all,false);
    verify(s,tree);
    if (all) compare(selective,tree,tree.size()-1,false);
    else selective=tree;
#ifdef HCP_GEOMETRY_REFERENCE
    if (!s.grow) {
      auto ref=reference(s.input,{threads,all,{}},&s);
      geometry(s,ref,tree);
    }
#else
    if (s.fresh) {
      auto retry=direct_live(s,threads,all,true);
      for (std::size_t i=0;i<tree.size();++i) {
        const auto &x=tree[i],&y=retry.at(i);
        check_preserved(x,y);
        require(x.saved==y.saved && x.generation==y.generation && x.tick==y.tick &&
                x.bodies_claimed==y.bodies_claimed && x.fields_claimed==y.fields_claimed,"retry differs");
      }
    }
#endif
  }
}
}  // namespace
#ifdef HCP_COST
namespace cost {
Study workload(const std::string &which) {
  if (which=="hidden") return hidden();
  if (which=="low" || which=="folded") return disclosure(which=="low");
  if (which=="warm" || which=="restore") {
    using namespace warm;
    require(std::getenv("HCP_RETAINED_WARM_CONTEXT") && std::getenv("HCP_WARM_TEST_CONNINFO"),"missing Warm settings");
    auto context=viewport::Json::parse(std::getenv("HCP_RETAINED_WARM_CONTEXT"));
    const auto &ref=context.at("composed_recipe");
    BundleRef pin{Uuid(ref.at("selection").get<std::string>()),Uuid(ref.at("revision").get<std::string>())};
    Toolbox store(std::getenv("HCP_WARM_TEST_CONNINFO"),
                  {new_uuid(),Uuid(context.at("instance").get<std::string>()),WriterRole::Reader});
    SharedManager manager(store,{{{},codec::decode_token_id("00").value()}},{},{pin});
    auto ticket=manager.configured_ticket(pin);
    auto consumer=new_uuid();
    auto [acquired,lease]=viewport::acquire_guarded(
        [&]{ return manager.acquire(ticket,consumer); },[&]{ manager.release(ticket,consumer); });
    auto s=cover();
    require(acquired.bundle.recipe_version==3 && acquired.bundle.selections.size()==1 &&
            acquired.bundle.selections.front().entry==7,"expected acquired cover");
    s.input.bundle=std::move(acquired.bundle);
    if (which=="restore") {
      auto path=std::getenv("HCP_COMPARISON_V5");
      require(path,"missing folded cover checkpoint");
      auto saved=viewport::read_retained_restart(path);
      require(saved.composed() && saved.packed->disclosed->empty() && saved.tick==2 &&
              saved.dt==1e-6,"expected folded V5 at tick two");
      auto state=viewport::prepare_retained_restart(saved,s.input.bundle);
      require(state.positions.size()==1 && state.positions.front().occurrence==root &&
              state.frame==field::FrameAnchor{},"expected a single root in study coordinates");
      auto &use=s.input.bundle.selections.front();
      use.parts.clear();
      use.exposure=Exposure::Aggregate;
      auto x=state.positions.front().position;
      s.input.pose={{root,{float(x[0]),float(x[1]),float(x[2])}}};
      s.fresh=false;
      s.actions.clear();
    }
    return s;
  }
  if (which=="deep" || which=="packed") {
    using namespace composed_fixture;
    Study s;
    auto owner=warm::new_uuid();
    auto &r=s.input.bundle;
    r=folded(owner,owner,warm::new_uuid());
    expand(r,r.tools[7].ref,2);
    s.input.pose[{folded_entry,{}}]={6,0,0};
    for (auto &id:r.selections.back().parts) s.input.pose[id]={2,0,0};
    return s;
  }
  Study s=hidden();
  s.actions.clear();
  auto &r=s.input.bundle;
  auto &pose=s.input.pose;
  if (which=="wide") {
    auto &p=r.tools.back();
    p.mass=8;
    p.parents.clear();
    r.structural_occurrences={{root,p.ref.object,0}};
    r.selections={{7,warm::Exposure::Parts,{root}}};
    pose={{root,{10,0,0}}};
    for (unsigned i=0;i<8;++i) {
      auto unit=r.tools.at(2).ref;
      p.parents.push_back({unit,i,{},1});
      Id id{7,{i}};
      r.structural_occurrences.push_back({id,unit.object,0});
      r.selections.front().parts.push_back(id);
      pose[id]={float(i),0,0};
    }
    p.ref.revision=warm::new_uuid();
  } else {
    bool mixed=which=="mixed",sleep=which=="sleep";
    require(mixed || sleep || which=="copies2" || which=="copies4" || which=="copies8","unknown case");
    unsigned n=which=="copies2" ? 2 : which=="copies4" ? 4 : 8;
    auto listed=r.structural_occurrences;
    for (unsigned i=2;i<n;++i) {
      Count entry=8+i;
      r.selections.push_back({entry,warm::Exposure::Aggregate,{}});
      if (mixed && i%2) r.structural_occurrences.push_back({{entry,{}},r.tools[1].ref.object,0});
      else for (auto row:listed) if (row.id.entry==7) {
        row.id.entry=entry;
        r.structural_occurrences.push_back(row);
      }
      pose[{entry,{}}]={float(10+i),0,0};
    }
    if (sleep) for (auto &[id,x]:pose) x={10,0,0};
    else s.actions={{"open-9",{{},{0,1}},Outcome::Applied,{},false,Roster::Keep,9},
                    {"close-7"},{"close-9",{},Outcome::Applied,{},false,Roster::Keep,9}};
  }
  r.ref.revision=warm::new_uuid();
  return s;
}
}  // namespace cost
#endif
void live(int threads) {
  after_refusal(threads);
  for (bool low:{false,true}) run_live(disclosure(low),threads);
  for (auto make:{crossing,siblings,growth,cover,hidden}) run_live(make(),threads);
}
}  // namespace comparison
