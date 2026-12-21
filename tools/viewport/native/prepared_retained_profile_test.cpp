#include "prepared_letter_profile.h"
#include "composed_projection_fixture.h"
#include "assembly/prepared_study_owner.h"
#include "engine/snode_tree_owner.h"
#include "prepared_fixture.h"
#include "retained_membership_fixture.h"
#include "snapshot.h"
#include "field/cascade_source.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>
#include <tuple>

namespace {
void check(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
bool same(const assembly::FieldKey &a, const assembly::FieldKey &b) {
  return a.kind == b.kind && a.object == b.object;
}
template<class F> void rejects(F f) {
  bool refused = false;
  try { f(); } catch (const viewport::PreparedLetterProfileError &) { refused = true; }
  check(refused,"unsupported membership input accepted");
}
void composed_budget() {
  using namespace assembly;
  using field::Budget;
  const auto owner=warm::new_uuid();
  auto source=std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(composed_fixture::separated(warm::new_uuid(),owner,warm::new_uuid()),
                              owner,false));
  const auto submission=[&] {
    return viewport::retained_population_submission(source,field::HostPath::CpuDirect,0,{},
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
  };
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  ActiveSession session(settings);
  auto low=submission();
  auto limits=low.capacity.limits();
  limits[Budget::Participation]=1;
  low.capacity=field::PreparedCapacity(limits,low.capacity.profile(),low.capacity.hierarchy_mode(),
                                      field::PreparedMotion::DirectTarget);
  const auto refused=session.submit_prepared(std::move(low),owner);
  check(!refused.handle && refused.failure.budget==Budget::Participation &&
        refused.failure.required>refused.failure.capacity && refused.failure.capacity==1,
        "composed submission must report a true participation shortfall");
  const auto result=session.submit_prepared(submission(),owner);
  check(result.handle.has_value(),"composed retry failed");
  const auto &handle=*result.handle;
  const auto before=viewport::observe(session,owner,handle);
  PreparedComposedEdit edit;
  edit.entry=7;
  edit.expected_generation=*before.prepared_generation;
  edit.paths={{},{0},{1},{0,0}};
  edit.placement_work=1;
  const auto exhausted=session.exchange_composed(handle,owner,edit).publication;
  const auto after=viewport::observe(session,owner,handle);
  check(exhausted.status==field::UpdateStatus::CapacityExhausted &&
        exhausted.failure.budget==Budget::PlacementWork && exhausted.failure.capacity==1 &&
        exhausted.failure.required>1 && !exhausted.claims.sampled &&
        after.tick==before.tick && after.prepared_generation==before.prepared_generation &&
        after.body_records.size()==before.body_records.size(),
        "constrained composed exchange changed the published generation");
  for (std::size_t i=0;i<before.body_records.size();++i)
    check(field::detail::same_handle(before.body_records[i],after.body_records[i]),
          "constrained composed exchange changed an existing claim");
  edit.placement_work=UINT64_MAX;
  const auto retried=session.exchange_composed(handle,owner,edit).publication;
  check(retried.status==field::UpdateStatus::Ok &&
        retried.generation==edit.expected_generation+1 && retried.claims.particles_peak==4,
        "composed exchange retry failed");
  std::cout << "PASS: composed admission and exchange refused genuine capacity shortfalls and retried\n";
}
void point_targets() {
  using namespace assembly;
  const auto owner=warm::new_uuid(), epoch=warm::new_uuid();
  warm::Bundle recipe;
  recipe.ref={warm::new_uuid(),warm::new_uuid()};
  recipe.owner=recipe.creator=owner;
  recipe.recipe_version=3;
  recipe.nodes={{-1,warm::ScaleRole::Root,1.}};
  for (int i=0;i<6;++i) {
    const auto object=letter_fixture::object(letter_fixture::floor_address(3000+i));
    recipe.tools.push_back({{object,warm::new_uuid()},epoch,"point-target-control",{},1,{},{},owner});
    if (i<3) {
      recipe.structural_occurrences.push_back({{std::uint64_t(i+1),{}},object,0});
      recipe.selections.push_back({std::uint64_t(i+1),warm::Exposure::Aggregate,{}});
    }
  }
  recipe.tools[0].member_of={recipe.tools[3].ref,recipe.tools[4].ref,recipe.tools[5].ref};
  recipe.tools[1].member_of={recipe.tools[3].ref};
  auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(std::move(recipe),owner,false));
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  for (const auto profile : {field::NumericalProfile::retained(),field::NumericalProfile::trial()}) {
    ActiveSession session(settings);
    auto request=viewport::retained_population_submission(source,field::HostPath::CpuDirect,0,{},
        field::PreparedMotion::DirectTarget,profile);
    auto &pose=request.restart.emplace();
    for (const auto &body : request.bindings.bodies)
      pose.positions.push_back({body.occurrence.source,body.definition,1.,
          {body.occurrence.source.entry==2 ? 18. : 2.,0.,0.}});
    const auto admitted=session.submit_prepared(std::move(request),owner);
    check(admitted.handle.has_value(),"geometry-free point restore failed");
    const auto &handle=*admitted.handle;
    const auto before=viewport::observe(session,owner,handle);
    const auto x=[](const auto &state,std::size_t i) {
      return state.report.particle_value(state.body_records.at(i).record);
    };
    check(before.body_records.size()==3 && x(before,0)==2 && x(before,2)==2 &&
          before.body_records[0].record!=before.body_records[2].record,
          "co-located points lost separate claims");
    const auto &report=before.report;
    const auto body_scalars=profile.wide() ? report.particles64.size() : report.particles.size();
    check(body_scalars==std::size_t(field::kPositionComponents)*report.prepared.capacity &&
          report.determined.empty() && report.determined64.empty(),
          "ordinary body observation must carry three position lanes");
    std::uint64_t local_weight=0, remote_weight=0;
    const std::string_view recipient=before.report.prepared.particles[0].occurrence.id;
    for (const auto &row : before.report.prepared.participation) {
      if (row.occurrence!=recipient) continue;
      const auto centre=before.report.group_value(row.group);
      check(centre==2 || centre==10,"unexpected terminal point in geometry-free control");
      (centre==2 ? local_weight : remote_weight)+=row.exact_count;
    }
    check(local_weight==3 && remote_weight==1,"coincident target weights were lost");
    field::Parameters64 parameters;
    parameters.dt=1;
    const auto tick=session.tick_prepared(handle,owner,parameters);
    const auto after=viewport::observe(session,owner,handle);
    check(tick.status==field::TickStatus::Ok && x(after,0)==4 && x(after,2)==2,
          "point tick did not publish the weighted average");
    std::cout << "point_targets,wide=" << profile.wide() << ",xyz=4,coincident_weight=3 PASS\n";
  }
}
void invalid_point_target() {
  using namespace assembly;
  const auto owner=warm::new_uuid(), epoch=warm::new_uuid();
  warm::Bundle recipe;
  recipe.ref={warm::new_uuid(),warm::new_uuid()};
  recipe.owner=recipe.creator=owner;
  recipe.recipe_version=3;
  recipe.nodes={{-1,warm::ScaleRole::Root,1.}};
  constexpr int bodies=7, shared=7, first_distant=8;
  for (int i=0;i<12;++i) {
    const auto object=letter_fixture::object(letter_fixture::floor_address(3000+i));
    recipe.tools.push_back({{object,warm::new_uuid()},epoch,"invalid-point-control",
        {},i==1?2U:1U,{},{},owner});
    if (i<bodies) {
      recipe.structural_occurrences.push_back({{std::uint64_t(i+1),{}},object,0});
      recipe.selections.push_back({std::uint64_t(i+1),warm::Exposure::Aggregate,{}});
    }
  }
  for (int i=0;i<3;++i)
    recipe.tools[i].member_of={recipe.tools[shared].ref};
  // Each distant centroid has a finite midpoint. Only body 3 adds all four
  // distant offsets, overflowing FP32 on X while its other lanes stay finite.
  for (int i=0;i<4;++i) {
    recipe.tools[2].member_of.push_back(recipe.tools[first_distant+i].ref);
    recipe.tools[3+i].member_of={recipe.tools[first_distant+i].ref};
  }
  const auto shared_field=warm::key(recipe.tools[shared].ref.object);
  auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(std::move(recipe),owner,false));
  for (auto path : {field::HostPath::CpuDirect,field::HostPath::BulkCopy}) {
    engine::InstanceSettings settings;
    settings.read_environment=false;
    settings.cpu_threads=2;
    ActiveSession session(settings);
    auto request=viewport::retained_population_submission(source,path,0,{},
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
    const std::array<field::FrameAnchor,3> starts{{{0,0,0},{8,4,-4},{20,-4,12}}};
    auto &restart=request.restart.emplace();
    for (const auto &body : request.bindings.bodies) {
      const auto index=body.occurrence.source.entry-1;
      restart.positions.push_back({body.occurrence.source,body.definition,1.,
          index<starts.size() ? starts[index] : field::FrameAnchor{std::ldexp(1.f,127),0,0}});
    }
    const auto admitted=session.submit_prepared(std::move(request),owner);
    check(admitted.handle.has_value(),"invalid target control admission failed");
    const auto &handle=*admitted.handle;
    const auto prior=viewport::observe(session,owner,handle);
    const auto &faulting_body=prior.body_records.at(2);
    const auto first=session.tick_prepared(handle,owner,{});
    check(first.status==field::TickStatus::Ok && first.completed_ticks==1 &&
          first.positions && first.positions->invalid==1 && first.positions->changed==6 &&
          first.positions->validated_xyz_bytes==84 && first.positions->published_xyz_bytes==72 &&
          first.positions->delivered_bytes==100,"position-local fault blocked completion or miscounted results");
    const auto updates=session.position_updates(handle,owner,first);
    bool valid=false, invalid=false;
    for (std::size_t i=0;i<updates.size();++i) {
      const auto row=updates.at(i);
      if (field::detail::same_handle(row.body,prior.body_records[0]))
        valid=row.xyz==std::optional{std::array{4.5f,0.5f,0.5f}};
      if (field::detail::same_handle(row.body,faulting_body))
        invalid=!row.xyz;
    }
    check(valid && invalid,"completed batch lost the valid move or the failing identity");
    const auto after=viewport::observe(session,owner,handle);
    const auto &r=after.report;
    for (int axis=0;axis<3;++axis)
      check(r.particle_value(axis*r.prepared.capacity+after.body_records[2].record)==starts[2][axis],
            "the entire invalid triple must be retained");
    const auto field=std::find_if(r.prepared.groups.begin(),r.prepared.groups.end(),
        [&](const auto &group){ return group.value==shared_field; });
    check(field!=r.prepared.groups.end(),"shared field absent");
    const auto slot=std::size_t(field-r.prepared.groups.begin());
    const auto stride=r.prepared.groups.size();
    check(r.group_value(slot)==10.375 && r.group_value(stride+slot)==0.375 &&
          r.group_value(2*stride+slot)==2.375 && r.group_value(3*stride+slot)==4,
          "centroid did not use valid changes and the invalid member's retained share");
    const auto second=session.tick_prepared(handle,owner,{});
    check(second.status==field::TickStatus::Ok && second.completed_ticks==2 &&
          second.positions && !second.positions->invalid,"second point tick did not complete without faults");
    // The six unit-weight targets give offset sums of 3*2^126, 10.375 and
    // -27.625 in FP32. Apply them to C's retained start and round for publication.
    constexpr std::array recovered_xyz{0x1p125f,-0x1.22aaacp1f,0x1.d95558p2f};
    const auto recovered=session.position_updates(handle,owner,second);
    bool woke=false;
    for (std::size_t i=0;i<recovered.size();++i) {
      const auto row=recovered.at(i);
      if (field::detail::same_handle(row.body,faulting_body))
        woke=row.xyz==std::optional{recovered_xyz};
    }
    check(woke,"changed incident fields did not publish the expected recovery for the faulting body");
    bool stale=false;
    try { session.position_updates(handle,owner,first); }
    catch (const std::invalid_argument &) { stale=true; }
    check(stale,"reused output storage accepted a historical completion");
  }
}
void composed_field_uses() {
  using namespace assembly;
  const auto owner=warm::new_uuid(), epoch=warm::new_uuid();
  for (auto path : {field::HostPath::CpuDirect,field::HostPath::BulkCopy}) {
    engine::InstanceSettings settings;
    settings.read_environment=false;
    settings.cpu_threads=2;
    ActiveSession session(settings);
    const auto open=[&](const auto &source,const std::vector<double> &starts) {
      auto request=viewport::retained_population_submission(source,path,0,{},
          field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
      auto &restart=request.restart.emplace();
      for (const auto &body : request.bindings.bodies) {
        const auto x=starts.at(restart.positions.size());
        restart.positions.push_back({body.occurrence.source,body.definition,
            request.bindings.layout.at(body.node).units,{x,0,0}});
      }
      const auto admitted=session.submit_prepared(std::move(request),owner);
      check(admitted.handle.has_value(),"explicit composed field admission failed");
      return *admitted.handle;
    };
    for (bool ascii : {true,false}) {
      warm::Bundle recipe;
      recipe.ref={warm::new_uuid(),warm::new_uuid()};
      recipe.owner=recipe.creator=owner;
      recipe.recipe_version=3;
      recipe.nodes={{-1,warm::ScaleRole::Root,1.},{0,warm::ScaleRole::PrimaryStep,64.}};
      const auto add=[&](int address,std::uint64_t mass) {
        const auto obj=letter_fixture::object(letter_fixture::floor_address(address));
        recipe.tools.push_back({{obj,warm::new_uuid()},epoch,"composed-field-use",{},mass,{},{},owner});
        return recipe.tools.back().ref;
      };
      const auto en=add(3000,ascii?2:4), fr=add(3001,ascii?2:4);
      const auto literal=add(3002,ascii?2:4), other=ascii?literal:add(3003,4);
      const auto byte=ascii?literal:add(3004,2);
      const auto edge=[](const auto &pin,std::uint32_t ordinal,std::uint64_t count) {
        return warm::Parent{pin,ordinal,{},count};
      };
      recipe.tools[0].parents={edge(literal,0,ascii?2:4)};
      recipe.tools[1].parents={edge(other,0,ascii?2:4)};
      if (!ascii) {
        const auto en_tail=add(3005,2), fr_tail=add(3006,2);
        recipe.tools[2].parents={edge(byte,0,2),edge(en_tail,1,2)};
        recipe.tools[3].parents={edge(byte,0,2),edge(fr_tail,1,2)};
      }
      const auto en_group=add(3007,1), fr_group=add(3008,1);
      recipe.tools[0].member_of={en_group};
      recipe.tools[1].member_of={fr_group};
      if (ascii) recipe.focal_fields={{warm::FieldKind::ParentValue,literal.object}};
      for (std::uint64_t n : {1,2}) {
        recipe.selections.push_back({n,warm::Exposure::Aggregate,{}});
        recipe.structural_occurrences.push_back({{n,{}},(n==1?en:fr).object,1});
        recipe.structural_occurrences.push_back({{n,{0}},(n==1?literal:other).object,ascii?0:1});
        if (!ascii) recipe.structural_occurrences.push_back({{n,{0,0}},byte.object,0});
      }
      auto source=ActiveAssembly::assemble(std::move(recipe),owner,false);
      const auto folded=std::make_shared<const ActiveAssembly>(source.with_composed_field_formulas({
          {en,1,{},{{"symbol"}}},
          {fr,1,{},{{"symbol"}}},
          {byte,0,"encoding",{}}}));
      const auto handle=open(folded,{0,8});
      const auto inspect=[&] {
        return viewport::observe(session,owner,handle,{},viewport::ResponseRequest{100000});
      };
      const auto field_rows=[&](const viewport::CompletedState &state,const warm::ToolRef &pin,
                                std::string_view use,int level) {
        const auto &groups=state.report.prepared.groups;
        std::vector<std::uint64_t> shares;
        for (const auto &row : state.report.prepared.participation) {
          const auto &g=groups.at(row.group);
          if (g.value==warm::key(pin.object) && g.use==use && g.level_node==level)
            shares.push_back(row.exact_count);
        }
        return shares;
      };
      const auto before=inspect();
      check(field_rows(before,literal,"symbol",1)==
                (ascii?std::vector<std::uint64_t>{2,2}:std::vector<std::uint64_t>{4}),
            "symbol fields did not use the original exact shares");
      check(field_rows(before,en_group,{},1).size()==1 &&
            field_rows(before,fr_group,{},1).size()==1,
            "explicit surface lost language membership");
      check(field_rows(before,byte,"encoding",0).empty(),
            "folded byte contributed to the working surface");
      check(field_rows(before,byte,{},1).empty(),
            "structural byte gained an extra numerical row");
      const auto tick=session.tick_prepared(handle,owner,{});
      check(tick.status==field::TickStatus::Ok,"explicit surface did not tick");
      const auto advanced=inspect();
      check(advanced.response_trace.at("status")=="ok","explicit surface response trace unavailable");
      if (ascii) {
        const auto &groups=advanced.report.prepared.groups;
        const auto shared=std::find_if(groups.begin(),groups.end(),[&](const auto &g){
          return g.use=="symbol" && g.value==warm::key(literal.object);
        });
        check(shared!=groups.end(),"shared symbol field was not bound");
        const auto record=std::size_t(shared-groups.begin());
        check(advanced.report.prepared.focal_groups==std::vector<int>{int(record)},
              "inherited parent focal key did not follow its declared symbol field");
        check(advanced.report.group_value(field::kCenM*groups.size()+record)==4 &&
              tick.positions && tick.positions->changed==2,
              "shared symbol did not run the numerical target and centroid");
        const auto comparison=std::find_if(advanced.comparisons.begin(),advanced.comparisons.end(),
            [&](const auto &node){return std::size_t(node.field.record)==record;});
        check(comparison!=advanced.comparisons.end(),"shared symbol was missing its native comparison");
        const auto &trace=advanced.response_trace;
        const auto &packets=trace.at("packets");
        const auto packet=std::find_if(packets.begin(),packets.end(),[&](const auto &p){
          return p.at("comparison")==std::to_string(comparison->comparison);
        });
        check(packet!=packets.end(),"shared symbol was missing its response packet");
        int symbol_reads=0;
        for (const auto &row : trace.at("rows")) {
          if (row.at("child")!=packet->at("slot")) continue;
          check(row.at("numerator")=="2" && row.at("source_mass")==4 &&
                row.at("production_eligible")==true,"shared symbol packet read had the wrong weight");
          ++symbol_reads;
        }
        check(symbol_reads==2,"each occurrence must read the shared symbol once");
        for (const std::string use : {"buyer","seller"}) {
          const auto split=std::make_shared<const ActiveAssembly>(source.restart().with_composed_field_formulas({
              {en,1,{},{{"buyer"}}}, {fr,1,{},{{"seller"}}}},
              std::vector<ComposedFieldFocus>{{literal,1,use}}));
          const auto split_handle=open(split,{0,8});
          const auto state=viewport::observe(session,owner,split_handle,{},viewport::ResponseRequest{100000});
          const auto &foci=state.report.prepared.focal_groups;
          check(foci.size()==1 && state.report.prepared.groups.at(foci.front()).use==use,
                "exact focal role selected more than its own field");
          check(state.report.group_value(field::kCenX*state.report.prepared.groups.size()+foci.front())==
                    (use=="buyer" ? 0. : 8.),"camera target crossed distinct roles");
          check(field_rows(state,literal,"buyer",1)==std::vector<std::uint64_t>{2} &&
                field_rows(state,literal,"seller",1)==std::vector<std::uint64_t>{2},
                "observation focus changed the distinct role shares");
          const auto still=session.tick_prepared(split_handle,owner,{});
          check(still.status==field::TickStatus::Ok && still.positions && !still.positions->changed,
                "distinct non-language roles crossed in the numerical target");
        }
      } else {
        check(tick.positions && !tick.positions->changed,"folded distinct symbols crossed through their byte");
        const auto exchange=[&](std::uint64_t entry,std::vector<warm::OccurrencePath> paths) {
          PreparedComposedEdit edit;
          edit.entry=entry;
          edit.expected_generation=*inspect().prepared_generation;
          edit.paths=std::move(paths);
          const auto result=session.exchange_composed(handle,owner,edit);
          check(result.publication.status==field::UpdateStatus::Ok,"field use was lost across composed exposure");
        };
        exchange(1,{{},{0},{0,0}});
        check(field_rows(inspect(),byte,"encoding",0)==std::vector<std::uint64_t>({2,2}),
              "first encoding use missed the folded branch");
        exchange(2,{{},{0},{0,0}});
        const auto expanded=inspect();
        check(field_rows(expanded,byte,"encoding",0)==std::vector<std::uint64_t>({2,2}) &&
              field_rows(expanded,byte,{},1).empty(),
              "explicit encoding used the wrong level or repeated a folded term");
        const auto motion=session.tick_prepared(handle,owner,{});
        check(motion.status==field::TickStatus::Ok && motion.positions && motion.positions->changed==2,
              "only exposed bytes should move in the encoding control");
        exchange(1,{});
        exchange(2,{});
        const auto refolded=inspect();
        check(field_rows(refolded,byte,"encoding",0).empty() &&
              field_rows(refolded,literal,"symbol",1)==std::vector<std::uint64_t>{4},
              "refold preserved an encoding term or lost the symbol");
      }
    }
  }
  std::cout << "PASS: composed field use resolved exact symbol and encoding rows on CPU direct and bulk\n";
}
void shared_fields(bool cuda,bool omit_last) {
  using namespace assembly;
  using warm::OccurrenceId;
  const auto owner=warm::new_uuid(),epoch=warm::new_uuid();
  warm::Bundle recipe;
  recipe.ref={warm::new_uuid(),warm::new_uuid()};
  recipe.owner=recipe.creator=owner;
  recipe.recipe_version=3;
  recipe.nodes={{-1,warm::ScaleRole::Root,1.},{0,warm::ScaleRole::PrimaryStep,2.}};
  const auto define=[&](std::uint64_t mass) {
    const auto object=letter_fixture::object(letter_fixture::floor_address(3300+recipe.tools.size()));
    recipe.tools.push_back({{object,warm::new_uuid()},epoch,"shared-field",{},mass,{},{},owner});
    return recipe.tools.back().ref;
  };
  const auto f=define(1),g=define(1),unit=define(1);
  recipe.tools.back().member_of={f};
  const auto hidden=define(1);
  recipe.tools.back().member_of={g};
  for (std::uint64_t entry : {1,2,3}) {
    const unsigned count=entry==1 ? 2 : entry==2 ? 8 : 1;
    const auto root=define(count);
    recipe.structural_occurrences.push_back({{entry,{}},root.object,1});
    const auto &part=entry==3 ? hidden : unit;
    for (unsigned i=0;i<count;++i) {
      recipe.tools.back().parents.push_back({part,i,{},1});
      // All eight ordinals remain pinned even when only seven have paths.
      if (!(omit_last && entry==2 && i==7))
        recipe.structural_occurrences.push_back({{entry,{i}},part.object,entry==1 ? 0 : 1});
    }
    recipe.selections.push_back({entry,warm::Exposure::Aggregate,{}});
  }
  recipe.selections.front()={1,warm::Exposure::Parts,{{1,{}},{1,{0}},{1,{1}}}};
  recipe.focal_fields={{warm::FieldKind::Membership,f.object}};
  auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(std::move(recipe),owner,false));
  auto request=viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
  auto &pose=request.restart.emplace();
  for (const auto &body : request.bindings.bodies) {
    const auto &id=body.occurrence.source;
    const double x=id.entry==1 ? (id.path.empty()?1.:2.*id.path.front()) : 6.;
    pose.positions.push_back({id,body.definition,request.bindings.layout.at(body.node).units,{x,0.,0.}});
  }
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=cuda;
  ActiveSession session(settings);
  check(session.on_cuda()==cuda,"requested shared-field backend unavailable");
  const auto opened=session.submit_prepared(std::move(request),owner);
  check(opened.handle.has_value(),"mixed-zoom admission refused");
  auto handle=*opened.handle;
  const auto observe=[&] {
    return viewport::observe(session,owner,handle,{},viewport::ResponseRequest{1000000});
  };
  const auto exchange=[&](std::uint64_t entry,unsigned count) {
    PreparedComposedEdit edit{entry,*observe().prepared_generation,{}};
    if (count) edit.paths.push_back({});
    for (unsigned i=0;i<count;++i) edit.paths.push_back({i});
    check(session.exchange_composed(handle,owner,edit).publication.status==field::UpdateStatus::Ok,
          "shared-field exposure change refused");
  };
  const auto verify=[&](unsigned left,unsigned right) {
    const auto state=observe();
    const auto &report=state.report;
    const auto &groups=report.prepared.groups;
    const auto &trace=state.response_trace;
    check(trace.at("status")=="ok","shared response trace refused");
    int field=-1;
    for (const auto &node : state.comparisons) {
      const auto &group=groups.at(node.field.record);
      check(group.value!=warm::key(g.object) && group.value!=warm::key(hidden.object),
            "retained detail alone activated G");
      if (group.value==warm::key(f.object)) {
        check(field<0,"multiple F packets across zooms");
        field=node.field.record;
      }
      if (!left && !right)
        check(group.value!=warm::key(unit.object),"folded ordinal activated a unit field");
    }
    if (!left && !right) {
      check(field<0 && report.prepared.focal_groups.empty() && trace.at("rows").size()==3,
            "last close retained targets, divisor rows or focus");
      return;
    }
    if (omit_last && field>=0)
      std::cout << "omitted=7 mass=" << report.group_value(field::kCenM*groups.size()+field)
                << " x=" << report.group_value(field::kCenX*groups.size()+field) << '\n';
    check(field>=0 && report.prepared.focal_groups==std::vector<int>{field} &&
          report.group_value(field::kCenM*groups.size()+field)==10 &&
          report.group_value(field::kCenX*groups.size()+field)==5,"expected one mass-10 field at X=5");
    std::map<std::string,std::uint64_t> expected,actual;
    for (std::uint64_t entry : {1,2}) {
      const auto opened=entry==1 ? left : right;
      const unsigned total=entry==1 ? 2 : 8;
      if (opened<total) expected[occurrence_text(handle.study,{entry,{}},3)]=total-opened;
      for (unsigned i=0;i<opened;++i) expected[occurrence_text(handle.study,{entry,{i}},3)]=1;
    }
    for (const auto &row : report.prepared.participation)
      if (row.group==field)
        check(actual.emplace(std::string(row.occurrence),row.exact_count).second,"duplicate F source");
    check(actual==expected,"wrong partial or repeated ordinal shares");
    for (const auto &node : state.comparisons) {
      if (node.field.record!=field) continue;
      for (const auto &packet : trace.at("packets")) {
        if (packet.at("comparison")!=std::to_string(node.comparison)) continue;
        for (const auto &row : trace.at("rows")) {
          if (row.at("child")!=packet.at("slot")) continue;
          const int record=row.at("body").at("record");
          const auto body=std::find_if(report.prepared.particles.begin(),report.prepared.particles.end(),
              [&](const auto &p) { return p.occurrence.slot==record; });
          check(body!=report.prepared.particles.end(),"missing receiver");
          const auto id=std::string(body->occurrence.id);
          check(row.at("source_mass")==10 && row.at("numerator")==std::to_string(expected.at(id)) &&
                row.at("delta").at(0)==5.-report.particle_value(record),"incorrect shared-field read");
          expected.erase(id);
        }
      }
    }
    check(expected.empty(),"an eligible receiver missed the shared point");
    std::cout << "open=(" << left << "," << right << ") sources=" << actual.size()
              << " mass=10 moment=50 x=5\n";
  };
  verify(2,0);
  if (omit_last) {
    exchange(1,0); verify(0,0);
    const auto before=observe();
    PreparedComposedEdit retry{1,*before.prepared_generation,{{},{0},{1}}};
    retry.placement_work=1;
    const auto refused=session.exchange_composed(handle,owner,retry).publication;
    const auto after=observe();
    check(refused.status==field::UpdateStatus::CapacityExhausted &&
          refused.failure.budget==field::Budget::PlacementWork &&
          before.prepared_generation==after.prepared_generation && before.tick==after.tick &&
          std::equal(before.body_records.begin(),before.body_records.end(),
                     after.body_records.begin(),after.body_records.end(),field::detail::same_handle),
          "failed first open changed the folded study");
    verify(0,0);
    retry.placement_work=UINT64_MAX;
    check(session.exchange_composed(handle,owner,retry).publication.status==field::UpdateStatus::Ok,
          "first open retry refused");
    verify(2,0);
    exchange(2,7); verify(2,7);
    exchange(2,0); verify(2,0);
    return;
  }
  exchange(2,3); verify(2,3);
  exchange(2,8); verify(2,8);
  exchange(1,0); verify(0,8);
  exchange(2,0); verify(0,0);
  const auto held=session.tick_prepared(handle,owner,{});
  check(held.status==field::TickStatus::Ok && held.positions && !held.positions->changed,
        "dormant fields moved folded bodies");
  exchange(2,8); verify(0,8);
  exchange(1,2); verify(2,8);
  const auto resumed=session.tick_prepared(handle,owner,{});
  check(resumed.status==field::TickStatus::Ok && resumed.positions && resumed.positions->changed,
        "reopened sources remained asleep");

  // Distinct poses rule out passing by retaining a single folded position.
  // Both designated whole positions are deliberately outside the mean.
  auto selected=source->shared_recipe().selections;
  selected[1]={2,warm::Exposure::Parts,{{2,{}}}};
  for (unsigned i=0;i<8;++i) selected[1].parts.push_back({2,{i}});
  auto distributed=viewport::retained_population_submission(
      std::make_shared<const ActiveAssembly>(source->select_composed(std::move(selected))),
      field::HostPath::BulkCopy,0,{},field::PreparedMotion::DirectTarget,
      field::NumericalProfile::retained(),{},nullptr,true);
  const std::array<double,8> points{1,3,5,5,7,7,9,11};
  auto &restart=distributed.restart.emplace();
  for (const auto &body : distributed.bindings.bodies) {
    const auto &id=body.occurrence.source;
    const auto x=id.path.empty() ? 40. : id.entry==1 ? 2.*id.path.front() : points.at(id.path.front());
    restart.positions.push_back({id,body.definition,distributed.bindings.layout.at(body.node).units,{x,0.,0.}});
  }
  const auto restored=session.restore_prepared(handle,std::move(distributed),owner);
  if (!restored.handle)
    throw std::runtime_error("distributed restore refused, plan " +
        std::to_string(int(restored.preparation_status)) + ", publication " +
        std::to_string(int(restored.publication.status)) + ", budget " + field::budget_name(restored.failure.budget));
  handle=*restored.handle;
  verify(2,8);
}

// Only entry 1 can expose the unit. Each of eight other entries has a
// million leaves but just one occurrence. Half of its mass is eligible.
void folded_capacity(bool cuda) {
  using namespace assembly;
  const auto owner=warm::new_uuid(),epoch=warm::new_uuid();
  warm::Bundle recipe;
  recipe.ref={warm::new_uuid(),warm::new_uuid()};
  recipe.owner=recipe.creator=owner;
  recipe.recipe_version=3;
  recipe.nodes={{-1,warm::ScaleRole::Root,1.}};
  const auto define=[&](std::uint64_t mass) {
    const auto object=letter_fixture::object(letter_fixture::floor_address(3400+recipe.tools.size()));
    recipe.tools.push_back({{object,warm::new_uuid()},epoch,"folded-capacity",{},mass,{},{},owner});
    return recipe.tools.back().ref;
  };
  const auto group=define(1),left=define(1);
  recipe.tools.back().member_of={group};
  const auto right=define(1);
  recipe.tools.back().member_of={group};
  const auto unit=define(1);
  recipe.tools.back().member_of={left,right};
  const auto other=define(1),first=define(1);
  recipe.tools.back().parents={{unit,0,{},1}};
  const auto pair=define(2);
  recipe.tools.back().parents={{unit,0,{},1},{other,1,{},1}};
  constexpr std::uint64_t half=1u<<19;
  auto top=pair;
  for (std::uint64_t mass=2;mass<=half;mass*=2) {
    const auto child=top;
    top=define(2*mass);
    recipe.tools.back().parents={{child,0,{},mass},{child,1,{},mass}};
  }
  for (std::uint64_t entry=1;entry<=9;++entry) {
    recipe.structural_occurrences.push_back({{entry,{}},entry==1 ? first.object : top.object,0});
    recipe.selections.push_back({entry,warm::Exposure::Aggregate,{}});
  }
  recipe.structural_occurrences.push_back({{1,{0}},unit.object,0});
  auto source=ActiveAssembly::assemble(std::move(recipe),owner,false).with_composed_field_formulas({
      {unit,0,"selected",{}},{pair,0,{},{{"selected"},std::nullopt}}});
  auto request=viewport::retained_population_submission(
      std::make_shared<const ActiveAssembly>(std::move(source)),field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
  check(request.capacity.limits()[field::Budget::Particles]==10,
        "hidden construction requested child particles");
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=cuda;
  ActiveSession session(settings);
  check(session.on_cuda()==cuda,"requested folded-capacity backend unavailable");
  const auto opened=session.submit_prepared(std::move(request),owner);
  check(opened.handle.has_value(),"fully folded opening refused");
  const auto handle=*opened.handle;
  const auto observe=[&] { return viewport::observe(session,owner,handle); };
  const auto before=observe();
  check(before.comparisons.size()==2 && before.report.prepared.participation.size()==9,
        "retained detail opened comparisons");
  PreparedComposedEdit edit{1,*before.prepared_generation,{{0}}};
  check(session.exchange_composed(handle,owner,edit).publication.status==field::UpdateStatus::Ok,
        "capacity did not cover newly eligible entries");
  const auto active=observe();
  const auto &report=active.report.prepared;
  check(active.body_records.size()==9 && active.comparisons.size()==5 && report.participation.size()==44,
        "incorrect active field or share count");
  for (const auto &pin : {unit,left,right,group}) {
    std::map<std::string,std::uint64_t> expected,actual;
    expected.emplace(occurrence_text(handle.study,{1,{0}},3),1);
    for (std::uint64_t i=2;i<=9;++i) expected.emplace(occurrence_text(handle.study,{i,{}},3),half);
    for (const auto &row : report.participation) {
      const auto &field=report.groups.at(row.group);
      if (field.value!=warm::key(pin.object)) continue;
      check(field.use==(pin==unit ? "selected" : "") &&
            actual.emplace(std::string(row.occurrence),row.exact_count).second,
            "duplicate or incorrectly resolved hidden field");
    }
    check(actual==expected,"hidden ordinal or membership closure lost its exact half share");
  }
  edit.expected_generation=*active.prepared_generation;
  edit.paths.clear();
  check(session.exchange_composed(handle,owner,edit).publication.status==field::UpdateStatus::Ok,
        "capacity did not cover retiring the other entries' shares");
  const auto closed=observe();
  check(closed.comparisons.size()==2 && closed.report.prepared.participation.size()==9,
        "last close left folded detail live");
  std::cout << "folded_capacity bodies=9 participation=9,44,9 eligible_per_cover=" << half << '\n';
}

void composed_restart_cover() {
  using namespace assembly;
  const auto owner=warm::new_uuid();
  auto recipe=composed_fixture::single_level_cover(warm::new_uuid(),owner,warm::new_uuid());
  const warm::OccurrenceId root{7,{}}, a{7,{0}}, b{7,{1}};
  recipe.selections.front().parts={a,b};
  const auto source=std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(std::move(recipe),owner,false));
  const auto submission=[](std::shared_ptr<const ActiveAssembly> selected) {
    return viewport::retained_population_submission(std::move(selected),field::HostPath::CpuDirect,0,{},
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
  };
  const auto restart=[&](warm::RecipeTable<warm::OccurrenceId> parts) {
    auto selections=source->shared_recipe().selections;
    selections.front().parts=std::move(parts);
    auto request=submission(std::make_shared<const ActiveAssembly>(source->select_composed(std::move(selections))));
    auto &pose=request.restart.emplace();
    pose.frame=request.bindings.frame_anchor;
    for (const auto &body : request.bindings.bodies)
      pose.positions.push_back({body.occurrence.source,body.definition,
          request.bindings.layout.at(body.node).units,{double(pose.positions.size()),0.,0.}});
    return request;
  };
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  ActiveSession session(settings);
  const auto fresh=session.submit_prepared(submission(source),owner);
  check(fresh.handle.has_value(),"complete child-only selection refused at fresh admission");
  const auto &handle=*fresh.handle;
  field::Parameters64 parameters;
  parameters.dt=0.000001;
  const auto tick=[&](const ExecutionHandle &active) {
    return session.tick_prepared(active,owner,parameters).status==field::TickStatus::Ok;
  };
  check(tick(handle),"child-only selection failed its ordinary tick");
  const auto before=viewport::observe(session,owner,handle);
  const auto check_bodies=[&](const ActiveReport &report,const warm::OccurrenceId &first,
                             const warm::OccurrenceId &second) {
    const auto &bodies=report.prepared.particles;
    check(bodies.size()==2 && std::string_view(bodies[0].occurrence.id)==occurrence_text({handle.study,first},3) &&
        std::string_view(bodies[1].occurrence.id)==occurrence_text({handle.study,second},3) &&
        bodies[0].exact_mass==2 && bodies[1].exact_mass==2,
        "ready selection lost its two exact mass-two occurrences");
  };
  check_bodies(before.report,a,b);
  auto incomplete=restart({a});
  check(incomplete.bindings.bodies.size()==1 && incomplete.bindings.bodies.front().mass==2,
        "incomplete restart control must request exactly one mass-two body");
  const auto resources=incomplete.resources;
  const auto refused=session.restore_prepared(handle,std::move(incomplete),owner);
  check(!refused.handle && refused.preparation_status==detail::AdmissionPlanStatus::InvalidInput &&
        refused.publication.status==field::UpdateStatus::InvalidInput && resources->result().charged_work==0,
        "uncovered restart must refuse before native preparation");
  session.accept(before.report,owner);
  const auto after=viewport::observe(session,owner,handle);
  const auto &previous_edges=before.report.prepared.participation;
  const auto &current_edges=after.report.prepared.participation;
  const auto edge_key=[](const Participation &row) {
    return std::tie(row.occurrence,row.slot,row.group,row.parent_value,row.ordinal,row.exact_count,row.share);
  };
  check(after.report.particles==before.report.particles && after.report.groups==before.report.groups &&
        std::equal(before.body_records.begin(),before.body_records.end(),after.body_records.begin(),
                   after.body_records.end(),field::detail::same_handle) &&
        std::equal(previous_edges.begin(),previous_edges.end(),current_edges.begin(),current_edges.end(),
                   [&](const auto &x,const auto &y) { return edge_key(x)==edge_key(y); }),
        "refused restart changed the completed execution");
  check(tick(handle) && session.completed_ticks(handle)==2,"execution could not tick after refused restart");
  const auto restored=session.restore_prepared(handle,restart({root,a}),owner);
  check(restored.handle && !session.ready(handle) && session.completed_ticks(*restored.handle)==0,
        "restart with the folded remainder did not publish a new generation at tick zero");
  check_bodies(viewport::observe(session,owner,*restored.handle).report,root,a);
  std::cout << "PASS: direct composed restart preserves the live cover on refusal and accepts the folded remainder\n";
}

void composed_siblings(bool cuda) {
  using namespace assembly;
  using field::UpdateStatus;
  using field::testing::PreparedFixtureAccess;
  const auto owner=warm::new_uuid();
  auto recipe=composed_fixture::separated(warm::new_uuid(),owner,warm::new_uuid());
  recipe.nodes.resize(1);
  for (auto &row : recipe.structural_occurrences) row.node=0;
  recipe.selections.front()={7,warm::Exposure::Parts,{{7,{}},{7,{0}},{7,{0,0}},{7,{0,1}}}};
  auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(std::move(recipe),owner,false));
  auto request=viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
  PreparedRestart start;
  for (const auto &body : request.bindings.bodies) {
    const auto &id=body.occurrence.source;
    const double x=id.path.empty() ? 10. : id.path==warm::OccurrencePath{0,0} ? 15. : 12.;
    start.positions.push_back({id,body.definition,1.,{x,0.,0.}});
  }

  // Use the prepared owner directly to supply the two translated FP32 poses
  // through the existing test fixture, without a tick or a production setter.
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=cuda;
  engine::Runtime runtime(settings);
  check(runtime.on_cuda()==cuda,"requested sibling backend unavailable");
  using namespace taichi::lang;
  auto root=std::make_unique<SNode>(0,SNodeType::root);
  root->insert_children(SNodeType::place).dt=PrimitiveType::i32;
  request.bindings.layout.front().node.layout=root.get();
  engine::SNodeTreeOwner layout;
  layout.program=&runtime.program();
  layout.node=runtime.program().add_snode_tree(std::move(root),false);
  const auto &cap=request.capacity;
  field::Harness h(runtime,field::PreparedCapacity(cap.limits(),cap.profile(),cap.hierarchy_mode(),
                                                   cap.motion(),true),request.path);
  auto prepared=detail::PreparedStudyOwner::prepare(h,source,warm::new_uuid(),request.bindings,
      request.resources,request.plan_work,request.metadata_work);
  check(bool(prepared.owner),"sibling owner preparation failed");
  auto &study=*prepared.owner;
  const auto handle=study.handle();
  check(study.bootstrap(owner,handle,UINT64_MAX,1,UINT64_MAX,&start).status==UpdateStatus::Ok,
        "sibling bootstrap failed");
  const auto record=[&](const warm::OccurrencePath &path) {
    const auto rows=study.associations(owner,handle).read();
    for (std::size_t i=0;i<rows.bodies.size();++i)
      if (rows.body(i).source.occurrence.path==path) return rows.body(i).claim.record;
    throw std::runtime_error("missing sibling path");
  };
  const auto edit=[&](std::vector<warm::OccurrencePath> paths) {
    return study.exchange_composed(owner,handle,{7,study.generation(),std::move(paths)}).publication;
  };
  const auto x=[&](const warm::OccurrencePath &path) {
    h.inspect_prepared();
    return h.particle(field::kPosX,record(path));
  };
  check(edit({}).status==UpdateStatus::Ok && edit({{},{0,0}}).status==UpdateStatus::Ok &&
        study.bodies(owner,handle).size()==2 && x({0,0})==15.f,
        "returning child lost its hidden connector at 10 + 2 + 3");
  const std::vector<warm::OccurrencePath> all{{},{0},{0,0},{0,1}};
  check(edit(all).status==UpdateStatus::Ok && x({0})==12.f,"hidden connector offset was consumed");

  constexpr float large=0x1.fp127f;
  PreparedFixtureAccess::inject_position_value(h,record({0}),0.f);
  PreparedFixtureAccess::inject_position_value(h,record({0,0}),large);
  check(edit({{},{0},{0,1}}).status==UpdateStatus::Ok,"could not fold A");
  PreparedFixtureAccess::inject_position_value(h,record({0}),0x1p124f);
  PreparedFixtureAccess::inject_position_value(h,record({0,1}),0x1.4p124f);
  check(edit({{},{0}}).status==UpdateStatus::Ok,"dormant A vetoed folding B");

  const std::vector<warm::OccurrencePath> open_a{{},{0},{0,0}};
  const auto before=viewport::observe(study,owner,handle);
  const auto refused=edit(open_a);
  const auto after=viewport::observe(study,owner,handle);
  check(refused.status==UpdateStatus::InvalidNumerics && !refused.claims.sampled &&
        before.tick==after.tick && before.prepared_generation==after.prepared_generation &&
        before.report.particles==after.report.particles && before.report.groups==after.report.groups &&
        std::equal(before.body_records.begin(),before.body_records.end(),
                   after.body_records.begin(),after.body_records.end(),field::detail::same_handle),
        "overflowing A was accepted or changed the completed study");
  PreparedFixtureAccess::inject_position_value(h,record({0}),0.f);
  check(edit(open_a).status==UpdateStatus::Ok && x({0,0})==large,
        "valid retry lost A's saved offset");
  check(edit(all).status==UpdateStatus::Ok && x({0,1})==0x1p122f,
        "folding B did not save its exact offset");
  std::cout << "PASS: hidden connector, isolated sibling fold, FP32 overflow refusal and retry\n";
}

void composed_organizers(bool cuda,field::HostPath path) {
  using namespace assembly;
  const auto owner=warm::new_uuid();
  auto recipe=composed_fixture::single_level_cover(warm::new_uuid(),owner,warm::new_uuid());
  const auto shared_glyph=warm::key(recipe.tools[1].ref.object);
  const auto upper=warm::key(recipe.tools[5].ref.object);
  const std::vector<warm::StructuralOccurrence> first(recipe.structural_occurrences.begin(),
      recipe.structural_occurrences.end());
  for (auto row : first) {
    row.id.entry=9;
    recipe.structural_occurrences.push_back(std::move(row));
  }
  recipe.selections.front()={7,warm::Exposure::Aggregate,{}};
  recipe.selections.push_back({9,warm::Exposure::Parts,{{9,{}},{9,{0}},{9,{1}}}});
  const auto source=std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(std::move(recipe),owner,false));
  auto request=viewport::retained_population_submission(source,path,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
  auto &start=request.restart.emplace();
  for (const auto &body : request.bindings.bodies) {
    const auto &id=body.occurrence.source;
    const double x=id.entry==7 ? -2. : id.path.empty() ? 3. : 5.-4.*id.path.front();
    start.positions.push_back({id,body.definition,1.,{x,0.,0.}});
  }
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=cuda;
  ActiveSession session(settings);
  check(session.on_cuda()==cuda,"requested organizer backend unavailable");
  const auto admitted=session.submit_prepared(std::move(request),owner);
  check(admitted.handle.has_value(),"composed organizer opening failed");
  const auto &handle=*admitted.handle;
  const auto id=[&](std::uint64_t entry,warm::OccurrencePath path={}) {
    return occurrence_text(handle.study,{entry,std::move(path)},3);
  };
  const auto observe=[&] {
    return viewport::observe(session,owner,handle,std::nullopt,viewport::ResponseRequest{1000000});
  };
  const auto claim=[](const auto &state,const std::string &key) {
    const auto &rows=state.report.prepared.particles;
    const auto at=std::find_if(rows.begin(),rows.end(),[&](const auto &body) {
      return std::string_view(body.occurrence.id)==key;
    });
    check(at!=rows.end(),"missing composed organizer particle");
    return state.body_records.at(at-rows.begin());
  };
  const auto field_record=[](const auto &state,GroupKind kind,const std::string &object,
                              const std::string &organizer={}) {
    const auto &groups=state.report.prepared.groups;
    for (const auto &node : state.comparisons) {
      const auto &group=groups.at(node.field.record);
      if (group.kind==kind && (object.empty() || group.value==object) && group.organizer==organizer)
        return node.field.record;
    }
    throw std::runtime_error("missing composed organizer field");
  };
  const auto shares=[](const auto &state,int field) {
    std::map<std::string,std::uint64_t> result;
    for (const auto &row : state.report.prepared.participation)
      if (row.group==field) result[row.occurrence]+=row.exact_count;
    return result;
  };
  const auto folded=observe();
  const auto upper_record=field_record(folded,GroupKind::Membership,upper);
  const std::map<std::string,std::uint64_t> upper_shares{{id(7),4},{id(9,{0}),2},{id(9,{1}),2}};
  check(shares(folded,upper_record)==upper_shares,"opening doubled a distributed upper share");
  const auto other_field=field_record(folded,GroupKind::ParentValue,{},id(9));
  const auto other_claim=claim(folded,id(9,{0}));
  const auto root=claim(folded,id(7));
  PreparedComposedEdit edit{7,*folded.prepared_generation,{{},{0},{1}}};
  check(session.exchange_composed(handle,owner,edit).publication.status==field::UpdateStatus::Ok,
        "composed organizer expansion failed");
  const auto expanded=observe();
  check(field::detail::same_handle(root,claim(expanded,id(7))) &&
        expanded.report.particle_value(root.record)==folded.report.particle_value(root.record),
        "zero-residual organizer lost its accepted claim or position");
  check(field::detail::same_handle(other_claim,claim(expanded,id(9,{0}))) &&
        field_record(expanded,GroupKind::ParentValue,{},id(9))==other_field,
        "selective expansion changed the other organizer");
  const auto x=[&](const auto &state,const std::string &key) {
    return float(state.report.particle_value(claim(state,key).record));
  };
  for (unsigned ordinal : {0,1})
    check(x(expanded,id(7,{ordinal}))==x(folded,id(7)),"first disclosure missed its donor");
  const auto member=field_record(expanded,GroupKind::ParentValue,{},id(7));
  const auto glyph=field_record(expanded,GroupKind::SiblingDefinition,shared_glyph);
  check(member!=other_field && shares(expanded,member)==
        std::map<std::string,std::uint64_t>{{id(7,{0}),2},{id(7,{1}),2}} &&
        shares(expanded,glyph)==std::map<std::string,std::uint64_t>{{id(7,{0}),2},{id(9,{0}),2}} &&
        shares(expanded,upper_record)==std::map<std::string,std::uint64_t>{
            {id(7,{0}),2},{id(7,{1}),2},{id(9,{0}),2},{id(9,{1}),2}},
        "shared glyph, preferred member or exact upper sources differ");
  const auto &responses=expanded.response_trace;
  check(responses.at("status")=="ok","composed response observation refused");
  const auto &rows=responses.at("rows");
  check(std::count_if(rows.begin(),rows.end(),[&](const auto &row) {
    return row.at("body").at("record")==root.record && row.at("kind")=="preferred_point" &&
        row.at("numerator")=="4" && row.at("denominator")=="4" && row.at("source_mass")==4. &&
        row.at("delta") == viewport::Json::array({0.,0.,0.});
  })==1,"a newly opened organizer needs one full-mass self row with zero initial displacement");
  const auto upper_comparison=std::find_if(expanded.comparisons.begin(),expanded.comparisons.end(),
      [&](const auto &node) { return node.field.record==upper_record; });
  check(upper_comparison!=expanded.comparisons.end(),"missing upper comparison");
  const auto &packets=responses.at("packets");
  const auto upper_packet=std::find_if(packets.begin(),packets.end(),[&](const auto &packet) {
    return packet.at("comparison")==std::to_string(upper_comparison->comparison);
  });
  check(upper_packet!=packets.end(),"missing upper response packet");
  const auto member_record=claim(expanded,id(7,{0})).record;
  check(std::count_if(rows.begin(),rows.end(),[&](const auto &row) {
    return row.at("body").at("record")==member_record && row.at("kind")=="local" &&
        row.at("parent")==upper_packet->at("slot") && row.at("numerator")=="2" &&
        row.at("denominator")=="2" && row.at("source_mass")==8.;
  })==1,"distributed member lost its exact upper response");
  field::Parameters64 parameters;
  parameters.dt=0.000001;
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "ordinary composed organizer tick failed");
  const auto advanced=observe();
  edit.expected_generation=*advanced.prepared_generation;
  edit.paths.clear();
  check(session.exchange_composed(handle,owner,edit).publication.status==field::UpdateStatus::Ok,
        "composed organizer refold failed");
  const auto refolded=observe();
  check(field::detail::same_handle(root,claim(refolded,id(7))) &&
        refolded.report.particle_value(root.record)==advanced.report.particle_value(root.record) &&
        shares(refolded,upper_record)==upper_shares,
        "refold changed accepted organizer state or upper source counts");
  // Fold a previously spread pair, then let the covering organizer move.
  const auto parent=claim(refolded,id(9));
  const auto left=x(refolded,id(9,{0}))-x(refolded,id(9));
  const auto right=x(refolded,id(9,{1}))-x(refolded,id(9));
  check(left!=right && left!=0 && right!=0,"expected two distinct live offsets");
  PreparedComposedEdit close{9,*refolded.prepared_generation,{}};
  check(session.exchange_composed(handle,owner,close).publication.status==field::UpdateStatus::Ok,
        "second organizer refold failed");
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "folded organizer tick failed");
  const auto moved=observe();
  PreparedComposedEdit reopen{9,*moved.prepared_generation,{{},{0},{1}}};
  reopen.hierarchy_work=1;
  const auto refused=session.exchange_composed(handle,owner,reopen).publication;
  const auto unchanged=observe();
  const auto origin=x(moved,id(9));
  check(refused.status==field::UpdateStatus::CapacityExhausted &&
        refused.failure.budget==field::Budget::CascadeWork && !refused.claims.sampled &&
        moved.prepared_generation==unchanged.prepared_generation && moved.tick==unchanged.tick &&
        moved.report.particles==unchanged.report.particles && moved.report.groups==unchanged.report.groups &&
        moved.response_trace==unchanged.response_trace &&
        std::equal(moved.body_records.begin(),moved.body_records.end(),
                   unchanged.body_records.begin(),unchanged.body_records.end(),field::detail::same_handle) &&
        *moved.prepared_generation==close.expected_generation+1 && moved.tick==refolded.tick+1 &&
        moved.body_records.size()==2 && field::detail::same_handle(parent,claim(moved,id(9))) &&
        origin!=x(refolded,id(9)),"late refusal did not preserve the moved folded state");
  reopen.hierarchy_work=UINT64_MAX;
  check(session.exchange_composed(handle,owner,reopen).publication.status==field::UpdateStatus::Ok,
        "redisclosure retry failed");
  const auto restored=observe();
  const auto a=x(restored,id(9,{0})),b=x(restored,id(9,{1}));
  check(restored.tick==moved.tick && *restored.prepared_generation==reopen.expected_generation+1 &&
        field::detail::same_handle(parent,claim(restored,id(9))) && x(restored,id(9))==origin &&
        a==origin+left && b==origin+right,"redisclosure lost the accepted parent-relative offsets");
  const auto preferred=field_record(restored,GroupKind::ParentValue,{},id(9));
  check(shares(restored,upper_record)==upper_shares &&
        shares(restored,preferred)==std::map<std::string,std::uint64_t>{{id(9,{0}),2},{id(9,{1}),2}} &&
        restored.report.group_value(field::kCenX*restored.report.prepared.groups.size()+preferred)==
            (a+b)*0.5f,"reopened field did not read restored positions and exact shares");
  std::cout << "PASS: organizer X " << x(refolded,id(9)) << " -> " << origin
            << ", restored offsets " << left << ", " << right << " after refusal and retry\n";
}

void composed_boundaries(bool cuda, bool member_self, viewport::Json *physical=nullptr,
                         field::TickMode mode=field::TickMode::Selective, bool geometry=false) {
  using namespace assembly;
  using warm::OccurrenceId;
  using viewport::Json;
  using XYZ = field::FrameAnchor;
  const auto owner = warm::new_uuid(), epoch = warm::new_uuid();
  warm::Bundle recipe;
  recipe.ref = {warm::new_uuid(),warm::new_uuid()};
  recipe.owner = recipe.creator = owner;
  recipe.recipe_version = 3;
  recipe.nodes = {{-1,warm::ScaleRole::Root,1.}};
  const auto define = [&](std::uint64_t mass, std::vector<warm::Parent> members = {}) {
    const auto object = letter_fixture::object(letter_fixture::floor_address(3100+recipe.tools.size()));
    recipe.tools.push_back({{object,warm::new_uuid()},epoch,"composed-boundary-observation",
                            {},mass,{},{},owner});
    recipe.tools.back().parents.assign(members.begin(),members.end());
    return recipe.tools.back().ref;
  };
  const auto byte0 = define(2), byte1 = define(2), byte2 = define(2);
  if (physical) {
    // One extra partial response on B makes the combined partial mass
    // different from both one and two full level targets.
    const auto partial=define(1);
    recipe.tools.front().member_of={partial};
  }
  const std::vector<warm::Parent> bytes{{byte0,0,{},2},{byte1,1,{},2},{byte2,2,{},2}};
  const auto whole_a = define(1), whole_p = define(1);
  const auto tile_a = define(6,bytes);
  recipe.tools.back().member_of = {whole_a};
  const auto tile_b = define(6,bytes);
  const auto parent = define(12,{{tile_a,0,{},6},{tile_b,1,{},6}});
  recipe.tools.back().member_of = {whole_p};
  const auto point_a = define(6);
  recipe.tools.back().member_of = {whole_a};
  const auto point_p = define(12);
  recipe.tools.back().member_of = {whole_p};
  recipe.focal_fields = {{warm::FieldKind::Membership,whole_p.object}};
  const OccurrenceId p{7,{}}, a{7,{0}}, b{7,{1}}, a0{7,{0,0}}, a1{7,{0,1}}, a2{7,{0,2}};
  const OccurrenceId outer_a{8,{}}, outer_p{9,{}};
  recipe.structural_occurrences = {{p,parent.object,0},{a,tile_a.object,0},{b,tile_b.object,0},
      {a0,byte0.object,0},{a1,byte1.object,0},{a2,byte2.object,0},
      {{7,{1,0}},byte0.object,0},{{7,{1,1}},byte1.object,0},{{7,{1,2}},byte2.object,0},
      {outer_a,point_a.object,0},{outer_p,point_p.object,0}};
  recipe.selections = {{7,warm::Exposure::Parts,{p,a,a0,a1,a2,b}},
      {8,warm::Exposure::Aggregate,{}},{9,warm::Exposure::Aggregate,{}}};
  if (physical) {
    recipe.contacts={{a,b},{a0,a1},{a1,a2}};
    // B's folded last byte belongs to a second level, even though its
    // shared packet first opens in A at the root level.
    recipe.nodes.push_back({0,warm::ScaleRole::PrimaryStep,1.});
    for (auto &row : recipe.structural_occurrences)
      if (row.id==OccurrenceId{7,{1,2}}) row.node=1;
  }
  const auto source = std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(std::move(recipe),owner,false));
  const auto motion = physical ? field::PreparedMotion::ComposedNeighbourTargets : field::PreparedMotion::DirectTarget;
  const auto spans = physical ? std::vector<float>{2,1,1} : std::vector<float>{};
  auto request = viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
      motion,field::NumericalProfile::retained(),{},nullptr,true,spans);
  if (physical) {
    bool refused=false;
    try {
      (void)viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
          motion,field::NumericalProfile::retained(),{},nullptr,true,{2,1});
    } catch (const warm::Error &) { refused=true; }
    check(refused,"a missing span silently became a point target");
  }
  request.tick_mode=mode;
  request.bindings.composed_member_self = member_self;
  // Reuse the held-child pose with both equal-mass tiles initially centred at A's accepted start.
  constexpr float start_a = 5.4618053436279296875f;
  const std::map<OccurrenceId,double> start{{p,0},{a,start_a},{b,physical ? float(start_a+4) : start_a},
      {a0,float(start_a-2.875)},{a1,float(start_a-0.2916666865348816)},{a2,float(start_a+2.8125)},
      {outer_a,12-start_a},{outer_p,-2}};
  auto &restart = request.restart.emplace();
  for (const auto &body : request.bindings.bodies) {
    const auto &id = body.occurrence.source;
    check(request.bindings.layout.at(body.node).units == 1, "boundary readback requires unit-scale connectors");
    restart.positions.push_back({id,body.definition,1.,{start.at(id),0.,0.}});
  }
  check(restart.positions.size() == start.size(), "composed startup lost a selected occurrence");

  engine::InstanceSettings settings;
  settings.read_environment = false;
  settings.cpu_threads = 2;
  settings.cuda = cuda;
  ActiveSession session(settings);
  check(session.on_cuda() == cuda, "requested native backend is unavailable");
  const auto opened = session.submit_prepared(std::move(request),owner);
  if (!opened.handle)
    throw std::runtime_error("composed boundary admission refused, plan " +
        std::to_string(int(opened.preparation_status)) + ", publication " +
        std::to_string(int(opened.publication.status)) + ", budget " + field::budget_name(opened.failure.budget));
  const auto handle = *opened.handle;
  const auto observe = [&] {
    auto state = viewport::observe(session,owner,handle,{},viewport::ResponseRequest{1000000});
    check(state.response_trace.at("status") == "ok" && state.report.numerical_profile.retained_float(),
          "composed response extraction did not observe a completed retained pose");
    return state;
  };
  const auto claim = [&](const viewport::CompletedState &state, const OccurrenceId &id) {
    const auto key = occurrence_text({handle.study,id},3);
    const auto &bodies = state.report.prepared.particles;
    const auto it = std::find_if(bodies.begin(),bodies.end(),[&](const auto &body) {
      return std::string_view(body.occurrence.id) == key;
    });
    check(it != bodies.end(), "composed boundary lost an occurrence");
    return state.body_records.at(it-bodies.begin());
  };
  const auto position = [&](const viewport::CompletedState &state, const OccurrenceId &id) {
    const auto slot = claim(state,id).record;
    XYZ xyz{};
    for (int axis = 0; axis < 3; ++axis)
      xyz[axis] = state.report.particle_value(axis*state.report.prepared.capacity+slot);
    return xyz;
  };
  const auto minus = [](const XYZ &x, const XYZ &y) {
    return XYZ{x[0]-y[0],x[1]-y[1],x[2]-y[2]};
  };
  auto previous = observe();
  for (const auto &[id,x] : start)
    check(position(previous,id) == XYZ{x,0,0}, "composed startup changed the supplied pose");
  if (geometry) {
    PreparedComposedEdit fold{7,*previous.prepared_generation,{}};
    check(session.exchange_composed(handle,owner,fold).publication.status==field::UpdateStatus::Ok,
          "nested fold refused");
    check(session.tick_prepared(handle,owner,{}).status==field::TickStatus::Ok,
          "folded parent movement refused");
    PreparedComposedEdit open{7,fold.expected_generation+1,{{},{0},{0,0},{0,1},{0,2},{1}}};
    check(session.exchange_composed(handle,owner,open).publication.status==field::UpdateStatus::Ok,
          "nested reopen refused");
    const auto restored=observe();
    const auto origin=float(position(restored,p)[0]);
    check(origin!=start.at(p) && field::detail::same_handle(claim(previous,p),claim(restored,p)),
          "nested fold lost or did not move its root");
    const auto translated=[&](const OccurrenceId &child,const OccurrenceId &parent,float x) {
      const float offset=float(start.at(child))-float(start.at(parent));
      check(offset!=0 && position(restored,child)==XYZ{x+offset,0,0},
            "nested redisclosure missed the current construction parent");
      return x+offset;
    };
    const auto tile=translated(a,p,origin);
    translated(b,p,origin);
    for (const auto &child : {a0,a1,a2}) translated(child,a,tile);
    std::cout << "PASS: moved root, two tiles and three nested offsets at X " << origin << '\n';
    return;
  }
  const std::map<OccurrenceId,std::uint64_t> masses{{p,12},{a,6},{b,6},{a0,2},{a1,2},{a2,2},
      {outer_a,6},{outer_p,12}};
  for (const auto &[id,mass] : masses) {
    const auto record = claim(previous,id).record;
    const auto &bodies = previous.report.prepared.particles;
    const auto it = std::find_if(bodies.begin(),bodies.end(),[&](const auto &body) {
      return body.occurrence.slot == record;
    });
    check(it != bodies.end() && it->exact_mass == mass, "composed fixture lost an exact source mass");
  }
  Json ticks = Json::array();
  std::map<OccurrenceId,XYZ> pending{{p,{}},{a,{}}};
  Json pending_ticks;
  Json held_tick;
  field::Parameters64 params;
  params.dt = 1e-6;
  for (int step = 0; step < 3; ++step) {
    const auto tick = previous.tick + 1;
    const auto result = session.tick_prepared(handle,owner,params);
    check(result.status == field::TickStatus::Ok && result.completed_ticks == tick &&
              result.positions && !result.positions->invalid,
          "composed boundary failed to publish a valid tick");
    auto current = observe();
    check(current.tick == tick && previous.tick + 1 == tick &&
              current.prepared_generation == previous.prepared_generation,
          "composed boundary changed study generation or missed a publication");
    const auto boundary = [&](const OccurrenceId &receiver,const std::vector<OccurrenceId> &members,
                              const XYZ &outer_before,const XYZ &outer_after,std::uint64_t member_mass) {
      const auto read_local = [&](const viewport::CompletedState &state) {
        const auto origin = position(state,receiver);
        std::vector<XYZ> local;
        XYZ centre{};
        for (const auto &member : members) {
          local.push_back(minus(position(state,member),origin));
          for (int axis = 0; axis < 3; ++axis)
            centre[axis] += local.back()[axis] / members.size();
        }
        return std::make_pair(local,centre);
      };
      const auto [before,centre_before] = read_local(previous);
      const auto [after,centre_after] = read_local(current);
      const auto delta = minus(centre_after,centre_before);
      const auto &expected_self = pending.at(receiver);
      const auto body = claim(previous,receiver);
      check(field::detail::same_handle(body,claim(current,receiver)), "tick replaced an organizer claim");
      const auto x = position(previous,receiver);
      const auto &trace = previous.response_trace;
      Json rows = Json::array();
      std::array<float,3> sum{};
      std::uint64_t weight = 0, preferred = 0;
      for (const auto &row : trace.at("rows")) {
        if (row.at("body").at("record") != body.record) continue;
        const auto packet_id = row.at("parent");
        const auto &packets = trace.at("packets");
        const auto packet = std::find_if(packets.begin(),packets.end(),[&](const auto &item) {
          return item.at("slot") == packet_id;
        });
        check(packet != packets.end(), "response packet is missing");
        const auto node = std::find_if(previous.comparisons.begin(),previous.comparisons.end(),
            [&](const auto &n) { return packet->at("comparison") == std::to_string(n.comparison); });
        check(node != previous.comparisons.end(), "response comparison is missing");
        const auto &groups = previous.report.prepared.groups;
        const auto &group = groups.at(node->field.record);
        const auto share = std::stoull(row.at("numerator").get<std::string>());
        const auto d = row.at("delta").get<XYZ>();
        const bool self = row.at("kind") == "preferred_point";
        XYZ selected{};
        for (int axis = 0; axis < 3; ++axis) {
          selected[axis] = previous.report.group_value(axis*groups.size()+node->field.record);
          if (group.kind==GroupKind::PhysicalNeighbour)
            selected[axis]=row.at("packet_target").at(axis).get<double>();
          const float expected = member_self && self ? float(expected_self[axis])
              : float(selected[axis])-float(x[axis]);
          check(expected == d[axis], "response did not read the expected completed source");
          sum[axis] += float(share)*float(d[axis]);
        }
        if (self) {
          check(share == masses.at(receiver) && row.at("source_mass") == member_mass,
                "native organizer lost its one full-mass member row");
          ++preferred;
        }
        weight += share;
        auto &entry = rows.emplace_back(Json{{"kind",row.at("kind")},{"field",group.value},{"use",group.use},
            {"weight",share},{"source_mass",row.at("source_mass")},
            {"packet_in_enclosing",minus(selected,outer_before)},{"offset",d}});
        if (member_self && self)
          entry["member_source_ticks"] = pending_ticks;
      }
      check(preferred == 1 && weight == (receiver == p || physical ? 24 : 18),
            "native boundary has an unexpected receiving divisor");
      const auto carry = minus(outer_after,outer_before);
      const auto publication = position(current,receiver);
      XYZ requested{};
      for (int axis = 0; axis < 3; ++axis) {
        float value = float(x[axis]) + (sum[axis]/float(weight) + float(carry[axis]));
        requested[axis] = value;
        std::uint32_t bits;
        std::memcpy(&bits,&value,sizeof(bits));
        bits = (bits + ((bits >> 1) & 1U)) & 0xfffffffeU;
        std::memcpy(&value,&bits,sizeof(bits));
        check(publication[axis] == value, "selected packets and accepted outer carry did not reproduce publication");
      }
      if (member_self) {
        const auto weighted_centre = [&](const std::vector<XYZ> &local, int axis) {
          const float anchor = float(local.front()[axis]);
          float sum = 0;
          for (std::size_t i = 0; i < local.size(); ++i)
            sum += float(masses.at(members[i])) * (float(local[i][axis]) - anchor);
          return anchor + sum/float(member_mass);
        };
        auto &next = pending.at(receiver);
        for (int axis = 0; axis < 3; ++axis)
          next[axis] = weighted_centre(after,axis) - weighted_centre(before,axis);
      }
      return Json{{"selected_packet_tick",previous.tick},{"receiving_tick",tick},
          {"member_positions_before",before},{"member_positions_after",after},
          {"member_centre_before",centre_before},{"member_centre_after",centre_after},
          {"member_change_in_enclosing_units",delta},{"connector_scale",1},
          {"enclosing_start",minus(x,outer_before)},{"rows",rows},{"weight",weight},
          {"accepted_outer_carry",carry},{"requested_in_study",requested},
          {"published_in_study",publication},{"published_in_enclosing",minus(publication,outer_after)}};
    };
    ticks.push_back({{"tick",tick},
        {"parent",boundary(p,{a,b},{},{},12)},
        {"tile_a",boundary(a,{a0,a1,a2},position(previous,p),position(current,p),6)},
        {"tile_b_enclosing_before",minus(position(previous,b),position(previous,p))},
        {"tile_b_enclosing_after",minus(position(current,b),position(current,p))}});
    if (physical) {
      // Independently replay the native reads against this tick's start.
      // The fixture is collinear, so the pair direction is exactly +/-1.
      const auto x=[&](const OccurrenceId &id) { return float(position(previous,id)[0]); };
      const auto accepted=[&](const OccurrenceId &id) { return float(position(current,id)[0]); };
      const auto &trace=previous.response_trace;
      const std::map<OccurrenceId,std::string> labels{{p,"P"},{a,"A"},{b,"B"},{a0,"0"},{a1,"1"},
          {a2,"2"},{outer_a,"outerA"},{outer_p,"outerP"}};
      for (const auto &[id,label] : labels) {
        const auto m=masses.at(id);
        const bool organizer=id==p || id==a;
        const float carry=(id==a || id==b) ? accepted(p)-x(p) :
            (id==a0 || id==a1 || id==a2) ? accepted(a)-x(a) : 0;
        auto rows=Json::array();
        std::size_t whole=0, partial=0, self=0, links=0;
        float sum=0;
        for (const auto &row : trace.at("rows")) {
          if (row.at("body").at("record")!=claim(previous,id).record) continue;
          const auto slot=row.at("child").get<int>();
          const auto packet=std::find_if(trace.at("packets").begin(),trace.at("packets").end(),
              [&](const auto &v) { return v.at("slot")==slot; });
          check(packet!=trace.at("packets").end(),"missing mixed packet");
          const auto &nodes=previous.comparisons;
          const auto node=std::find_if(nodes.begin(),nodes.end(),[&](const auto &n) {
            return packet->at("comparison")==std::to_string(n.comparison);
          });
          check(node!=nodes.end(),"missing mixed field");
          const auto &groups=previous.report.prepared.groups;
          const auto &group=groups.at(node->field.record);
          const auto share=std::stoull(row.at("numerator").get<std::string>());
          check(row.at("extraction_valid")==true && row.at("denominator")==std::to_string(m),
                "invalid mixed response");
          const float d=row.at("delta")[0].get<float>();
          const float target=row.at("packet_target")[0].get<float>();
          std::string kind="point";
          Json details=Json::object();
          if (group.kind==GroupKind::PhysicalNeighbour) {
            ++links;
            kind="link";
            const auto &pairs=source->shared_recipe().contacts;
            std::size_t i=0;
            while (i<pairs.size() && group.value!=occurrence_text(handle.study,pairs[i].a,3)+" / "+
                  occurrence_text(handle.study,pairs[i].b,3)) ++i;
            check(i<pairs.size() && (id==pairs[i].a || id==pairs[i].b),"unknown mixed link");
            const auto peer=id==pairs[i].a ? pairs[i].b : pairs[i].a;
            details={{"peer",labels.at(peer)},{"span",spans[i]},
                {"accepted_gap",std::abs(accepted(peer)-accepted(id))-spans[i]}};
            const float distance=std::abs(x(peer)-x(id));
            const float step=float(masses.at(peer))/float(m+masses.at(peer))*(distance-spans[i]);
            check(distance>0 && share==m && target==x(id)+(x(peer)>x(id)?step:-step),
                  "wrong contact target in moving frame");
          } else {
            check(target==previous.report.group_value(node->field.record),"point became a contact");
          }
          if (row.at("kind")=="preferred_point") {
            ++self;
            kind="self";
            check(share==m && organizer,"wrong member self");
          } else {
            check(d==target-x(id),"mixed offset differs from target");
            if (share==m) ++whole;
            else ++partial;
          }
          sum+=float(share)*d;
          details.update(Json{{"kind",kind},{"share",share},{"target",kind=="self"?x(id)+d:target},{"offset",d}});
          rows.push_back(std::move(details));
        }
        check(self==std::size_t(organizer) && links==(id==a1 ? 2u : id==p || id==outer_a || id==outer_p ? 0u : 1u),
              "mixed link or self row count changed");
        check(partial==(id==b?4u:0u),"unexpected folded share count");
        const auto levels=id==b ? 2u : 0u;
        const auto divisor=m*(1+whole+levels);
        if (id==b) check(divisor==42,"folded shares must count as two level targets");
        if (id==a1) check(divisor==14,"middle byte must count both links and one self");
        const float request=x(id)+(sum/float(divisor)+carry);
        std::uint32_t bits;
        std::memcpy(&bits,&request,sizeof(bits));
        bits=(bits+((bits>>1)&1U))&0xfffffffeU;
        float expected;
        std::memcpy(&expected,&bits,sizeof(bits));
        check(accepted(id)==expected,"mixed average and parent carry did not reproduce publication");
        (*physical)[std::to_string(tick)][label]={{"start",x(id)},{"rows",rows},{"self_mass",m},
            {"offset_numerator",sum},{"levels",levels},{"divisor",divisor},{"local_request",x(id)+sum/float(divisor)},
            {"carry",carry},{"request",request},{"accepted",accepted(id)}};
      }
    }
    pending_ticks = {previous.tick,current.tick};
    previous = std::move(current);
    if (member_self && step == 0) {
      check(pending.at(p) != XYZ{}, "the control did not create an input to hold and retry");
      const auto refused = session.tick_prepared(handle,owner,params,0);
      check(refused.status == field::TickStatus::CapacityExhausted &&
                refused.failure.budget == field::Budget::TickWork && refused.completed_ticks == tick &&
                observe().response_trace == previous.response_trace,
            "a refused tick changed the completed response ledger");
      auto stopped_params = params;
      stopped_params.dt = 0;
      const auto stopped = session.tick_prepared(handle,owner,stopped_params);
      auto held = observe();
      check(stopped.status == field::TickStatus::Ok && held.tick == tick + 1,
            "zero-duration tick did not complete");
      for (const auto &[id,mass] : masses)
        check(position(held,id) == position(previous,id), "zero-duration tick moved a retained member");
      held_tick = held.tick;
      previous = std::move(held);
    }
  }
  if (physical) return;
  if (member_self) {
    std::cout << Json{{"backend",previous.backend},{"ticks",ticks},{"held_tick",held_tick},
        {"stop",{{"reason","scripted_tick_limit"},{"tick",previous.tick}}}}.dump(2) << '\n';
    return;
  }
  const auto pa = position(previous,a), pb = position(previous,b), pp = position(previous,p);
  const auto point = position(previous,a2);
  const auto a_local = minus(point,pa), a_to_p = minus(pa,pp), b_to_p = minus(pb,pp);
  const auto &responses = previous.response_trace.at("rows");
  const auto p_record = claim(previous,p).record;
  const auto parent_target = std::find_if(responses.begin(),responses.end(),[&](const auto &row) {
    return row.at("body").at("record") == p_record && row.at("kind") == "preferred_point";
  });
  check(parent_target != responses.end(), "same-pose parent packet is unavailable");
  const auto member_offset = [&](const OccurrenceId &id) {
    const auto record = claim(previous,id).record;
    const auto found = std::find_if(responses.begin(),responses.end(),[&](const auto &row) {
      return row.at("body").at("record") == record && row.at("kind") == "local" &&
          row.at("parent") == parent_target->at("parent");
    });
    check(found != responses.end(), "same-pose sibling did not read the shared packet");
    return found->at("delta").get<XYZ>();
  };
  const auto native_a_from_b = minus(member_offset(b),member_offset(a));
  XYZ in_parent{}, in_b{}, back_in_a{};
  for (int axis = 0; axis < 3; ++axis) {
    in_parent[axis] = float(a_to_p[axis]) + float(a_local[axis]);
    in_b[axis] = float(in_parent[axis]) - float(b_to_p[axis]);
    back_in_a[axis] = (float(b_to_p[axis]) + float(in_b[axis])) - float(a_to_p[axis]);
  }
  check(in_b == minus(point,pb) && back_in_a == a_local, "sibling read through the shared parent lost retained coordinates");
  for (int axis = 0; axis < 3; ++axis)
    check(float(a_local[axis]) + float(native_a_from_b[axis]) == in_b[axis],
          "sibling conversion differs from the two native offsets to the shared packet");
  // Translate this completed pose as a readback control using one representable base unit.
  const auto translated = [](const XYZ &x) { return XYZ{float(x[0]+1),x[1],x[2]}; };
  check(minus(translated(pa),translated(pp)) == a_to_p && minus(translated(pb),translated(pp)) == b_to_p,
        "rigid translation changed a tile connector");
  for (const auto &id : {a0,a1,a2}) {
    const auto byte = position(previous,id);
    check(minus(translated(byte),translated(pa)) == minus(byte,pa),
          "rigid translation changed a byte's local position");
  }
  Json out = {{"backend",previous.backend},{"ticks",ticks},
      {"sibling_read",{{"tick",previous.tick},{"source_path",a2.path},{"destination_path",b.path},
          {"entry",a.entry},{"a_to_parent",a_to_p},{"b_to_parent",b_to_p},
          {"native_a_from_b",native_a_from_b},{"rigid_translation_control",{1,0,0}},
          {"a_scale",1},{"b_scale",1},{"in_a",a_local},{"in_parent",in_parent},
          {"in_b",in_b},{"back_in_a",back_in_a}}},
      {"stop",{{"reason","scripted_tick_limit"},{"tick",previous.tick}}}};
  std::cout << out.dump(2) << '\n';
}

void run(int workers, field::HostPath path) {
  using namespace assembly;
  retained_membership_fixture::Input input;
  const auto english = input.fixture.ref(input.fixture.english);
  const auto &base = input.fixture.base;
  rejects([&] { viewport::prepared_english_pair(base,english); });
  for (int i=0; i<5; ++i) {
    auto bad = base;
    auto &a = bad.tools[input.fixture.tools.at(input.fixture.english)];
    auto &alpha = bad.tools[input.fixture.tools.at(input.groups[0])];
    if (i == 0) a.member_of.pop_back();
    if (i == 1) alpha.mass = 1;
    if (i == 2) alpha.member_of[0].revision = warm::new_uuid();
    if (i == 3) bad.tools[input.fixture.tools.at(input.groups[3])].member_of.push_back(english);
    if (i == 4) bad.tools.erase(bad.tools.begin()+input.fixture.tools.at(input.groups[2]));
    rejects([&] { viewport::prepared_retained_english_pair(bad,english); });
  }
  const auto recipe = viewport::prepared_retained_english_pair(base,english);
  check(recipe.recipe_version == 2 && recipe.selections.size() == 2 && recipe.occurrences.empty(),"unexpected recipe form");
  for (const auto &t : base.tools) {
    bool same = false;
    for (const auto &pin : recipe.tools)
      if (pin.ref == t.ref && pin.epoch == t.epoch && warm::tool_body(pin) == warm::tool_body(t)) same = true;
    check(same,"preset changed supplied definition pins or NULL masses");
  }
  const auto owner = warm::new_uuid();
  auto source = std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(recipe,owner,false));
  auto parts = std::make_shared<const ActiveAssembly>(source->expose_all(warm::Exposure::Parts));
  rejects([&] { viewport::prepared_retained_english_pair_submission(parts,english,path); });

  constexpr std::array<std::pair<std::uint64_t,int>,2> expected_catalogue{{{2,40},{10,41}}};
  const auto check_catalogue = [&](const PreparedStudySubmission &submission) {
    const auto &bodies = submission.bindings.bodies;
    check(bodies.size() == expected_catalogue.size(),"preset catalogue size changed");
    for (std::size_t i=0; i<expected_catalogue.size(); ++i) {
      const auto [entry,address] = expected_catalogue[i];
      const auto &body = bodies[i];
      check(body.occurrence.study == submission.source->study() &&
            body.occurrence.source == warm::OccurrenceId{entry,{}} && body.address == address,
            "preset changed catalogue order or occurrence address");
      check(body.definition == english && body.mass == 1.5 && body.geometry.complete,
            "preset intrinsics changed");
    }
  };
  auto request = viewport::prepared_retained_english_pair_submission(source,english,path);
  check_catalogue(request);
  {
    auto permuted = recipe;
    std::reverse(permuted.structural_occurrences.begin(),permuted.structural_occurrences.end());
    auto alternate = std::make_shared<const ActiveAssembly>(
        ActiveAssembly::assemble(std::move(permuted),owner,false));
    check_catalogue(viewport::prepared_retained_english_pair_submission(alternate,english,path));
  }
  const auto &b = request.bindings, &expected = input.bindings;
  check(b.fields.size() == 6 && b.comparisons.size() == 6 && b.bodies.size() == 2 &&
        b.focus.size() == 1 && same(b.focus[0],expected.focus[0]) &&
        b.layout.size() == 1 && !b.layout[0].node.layout && b.layout[0].units == 1,
        "preset differs from reviewed topology/focus/layout");
  for (std::size_t i=0; i<6; ++i) {
    const auto &n = b.comparisons[i], &e = expected.comparisons[i];
    check(same(b.fields[i].field,expected.fields[i].field) && same(n.field,e.field) && n.comparison == e.comparison &&
          n.level == e.level && n.retained_fraction_bits == e.retained_fraction_bits && n.children == e.children,
          "preset differs from reviewed comparison chain");
  }
  check(request.capacity.limits().values == retained_membership_fixture::capacity().limits().values,
        "preset differs from reviewed finite capacity");
  std::map<std::string,int> addresses;
  for (const auto &[entry,address] : expected_catalogue)
    addresses.emplace(occurrence_text(source->study(),{entry,{}}),address);
  engine::InstanceSettings settings; settings.read_environment = false; settings.cpu_threads = workers;
  ActiveSession session(settings);
  const auto result = session.submit_prepared(std::move(request),owner);
  check(result.handle && session.ready(*result.handle),"retained preset failed native submission");
  const auto before = viewport::observe(session,owner,*result.handle);
  field::Parameters64 parameters; parameters.dt = 0.1;
  const auto tick = session.tick_prepared(*result.handle,owner,parameters,1000000000,1000000);
  const auto after = viewport::observe(session,owner,*result.handle);
  check(tick.status == field::TickStatus::Ok && before.tick == 0 && after.tick == 1 &&
        after.prepared_generation == tick.generation && after.comparisons.size() == 6 && after.body_records.size() == 2,
        "retained preset did not publish/tick/observe complete native state");
  for (std::size_t i=0; i<2; ++i) {
    const auto &h = after.body_records[i];
    const auto &p = after.report.prepared.particles[i].occurrence;
    check(h.context && h.incarnation && h.record == p.slot && h.address == addresses.at(std::string(p.id)) &&
          field::detail::same_handle(h,before.body_records[i]),"retained preset lost full occurrence claim");
  }
  const auto demand = session.demand(*result.handle,owner);
  check(demand.fields_loaded == 6 && demand.edges_loaded == 12 && demand.force_requests == 12 &&
        demand.force_evaluations == 2 && demand.force_zero_response == 10,"preset changed reviewed cohort behavior");
  auto context = viewport::context(*source,*result.handle,1,"Synthetic retained preset control");
  context.source = {{"kind","fixture_only"},{"study_profile","prepared-retained-english-pair"}};
  const auto snapshot = viewport::snapshot(after,context);
  check(snapshot.at("frame").at("focal_fields").size() == 1 &&
        snapshot.at("frame").at("focal_fields").at(0).at("kind") == "parent_value","preset focus changed");
  std::cout << "retained_profile,source=fixture_only,retained_tick=unqualified,claims=2,comparisons=6,"
    "completed_tick=1,participation=12,force_evaluations=2,zero_responses=10 PASS\n";
}
}
int main(int argc, char **argv) {
  try {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if ((argc == 2 || argc == 3) && (mode == "--composed-boundaries" || mode == "--composed-member-self")) {
      const bool cuda = argc == 3 && std::string_view(argv[2]) == "--cuda";
      check(argc == 2 || cuda, "expected an optional --cuda backend");
      composed_boundaries(cuda,mode == "--composed-member-self");
      return 0;
    }
    if (mode=="--composed-siblings") {
      const bool cuda=argc==3 && std::string_view(argv[2])=="--cuda";
      check(argc==2 || cuda,"expected an optional --cuda backend");
      composed_siblings(cuda);
      return 0;
    }
    if (mode=="--composed-geometry") {
      const bool cuda=argc==3 && std::string_view(argv[2])=="--cuda";
      check(argc==2 || cuda,"expected an optional --cuda backend");
      composed_boundaries(cuda,true,nullptr,field::TickMode::Selective,true);
      return 0;
    }
    if (mode=="--composed-neighbours") {
      const bool cuda=argc==3 && std::string_view(argv[2])=="--cuda";
      check(argc==2 || cuda,"expected an optional --cuda backend");
      viewport::Json selective,all;
      composed_boundaries(cuda,true,&selective);
      composed_boundaries(cuda,true,&all,field::TickMode::AllLoaded);
      check(selective==all,"selective mixed trace differs from all-loaded");
      std::cout << viewport::Json{{"backend",cuda?"cuda":"cpu"},{"ticks",selective},
          {"held_tick",2},{"selective_matches_all_loaded",true}}.dump(2) << '\n';
      return 0;
    }
    if (mode=="--shared-fields") {
      const bool cuda=argc==3 && std::string_view(argv[2])=="--cuda";
      check(argc==2 || cuda,"expected an optional --cuda backend");
      shared_fields(cuda,true);
      shared_fields(cuda,false);
      folded_capacity(cuda);
      return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--point-targets") {
      point_targets();
      invalid_point_target();
      composed_field_uses();
      return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--composed-budget") {
      composed_budget();
      return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--composed-restart-cover") {
      composed_restart_cover();
      return 0;
    }
    if (mode=="--composed-organizers") {
      const bool cuda=argc==3 && std::string_view(argv[2])=="--cuda";
      check(argc==2 || cuda,"expected an optional --cuda backend");
      if (!cuda) composed_organizers(false,field::HostPath::CpuDirect);
      composed_organizers(cuda,field::HostPath::BulkCopy);
      return 0;
    }
    if (argc != 3) throw std::runtime_error("workers path required");
    run(std::stoi(argv[1]),std::string(argv[2]) == "direct" ? field::HostPath::CpuDirect : field::HostPath::BulkCopy);
    return 0;
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
