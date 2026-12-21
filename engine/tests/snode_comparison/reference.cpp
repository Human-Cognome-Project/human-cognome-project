#include "comparison.h"
#include "prepared_fixture.h"
#include <iostream>
#include "prepared_letter_profile.h"
#include "snapshot.h"
#include "assembly/prepared_study_owner.h"
#include "engine/snode_tree_owner.h"
#include "engine/transfer.h"
#include "field/activity.h"
#include "field/cascade_source.h"
#include "field/tick_execution.h"

namespace field::testing {
// Observe the actual committed native selection and the just-consumed list.
// position publication clears the status row but leaves the evaluated IDs.
struct TickExecutionAccess {
  static engine::CompiledKernel reader(engine::Runtime &r, Harness &h) {
    using namespace taichi::lang;
    IRBuilder b;
    auto out = b.create_ndarray_arg_load({0}, PrimitiveType::i32, 1, 0);
    auto loop = b.create_range_for(b.get_int32(0), b.get_int32(h.particle_capacity()), false, r.cpu_threads());
    {
      auto scope = b.get_loop_guard(loop);
      auto p = b.get_loop_index(loop);
      auto active = h.activity_->particle_activity.active(b,p);
      b.create_global_store(b.create_external_ptr(out,{p}),b.create_cast(active,PrimitiveType::i32));
    }
    return engine::CompiledKernel(r,"observe_pending",b.extract_ir(),{engine::Param::array(PrimitiveType::i32)});
  }
  static std::vector<bool> evaluated(Harness &h, std::size_t n) {
    std::vector<int> work(2*h.particle_capacity());
    engine::readback(*h.tick_execution_->position_work_,work.data(),work.size()*sizeof(int));
    std::vector<bool> seen(h.particle_capacity());
    for (std::size_t i=0;i<n;++i) {
      int id = work.at(seen.size()+i);
      comparison::require(!seen.at(id),"duplicate evaluation");
      seen[id] = true;
    }
    return seen;
  }
};
}

namespace comparison {
Trace reference(const Input &input, const Schedule &schedule,const Study *study) {
  using namespace taichi::lang;
  using Access = field::testing::TickExecutionAccess;
  auto owner = input.bundle.owner;
  auto source = std::make_shared<const assembly::ActiveAssembly>(
      assembly::ActiveAssembly::assemble(input.bundle,owner,false));
#ifdef HCP_CONTACT_REFERENCE
  auto request = viewport::retained_population_submission(source,cost::direct ? field::HostPath::CpuDirect : field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::ComposedNeighbourTargets,field::NumericalProfile::retained(),
      {},nullptr,true,input.spans);
#else
  require(input.spans.empty(),"contact case requires #584 reference");
  auto request = viewport::retained_population_submission(source,cost::direct ? field::HostPath::CpuDirect : field::HostPath::BulkCopy,0,{},
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},nullptr,true);
#endif
  auto &bindings = request.bindings;
  auto &restart = request.restart.emplace();
  if (!study || !study->fresh) for (const auto &body : bindings.bodies) {
    const auto &id = body.occurrence.source;
    const auto &x = input.pose.at(id);
    restart.positions.push_back({id,body.definition,bindings.layout.at(body.node).units,{x[0],x[1],x[2]}});
  }
  engine::InstanceSettings settings;
  settings.read_environment = false;
  settings.cpu_threads = schedule.threads;
  cost::mark("projection");
  settings.cuda=cost::cuda;
  engine::Runtime runtime(settings);
  require(runtime.on_cuda()==cost::cuda && runtime.cpu_threads()==schedule.threads,"reference backend");
  cost::mark("runtime");
  // The main-branch session API has no tick mode switch. Use its prepared
  // owner directly with the same declared spaces and owned XYZ.
  engine::SNodeTreeOwner layout;
  layout.program = &runtime.program();
  auto root = std::make_unique<SNode>(0,SNodeType::root);
  std::vector<SNode *> spaces{root.get()};
  bindings.layout.front().node.layout = root.get();
  for (std::size_t i=1;i<bindings.layout.size();++i) {
    auto &node=bindings.layout[i].node;
    spaces.push_back(&spaces.at(node.parent)->dense(Axis(0),1));
    node.layout=spaces.back();
  }
  for (auto *space:spaces)
    if (space->ch.empty()) space->insert_children(SNodeType::place).dt = PrimitiveType::i32;
  layout.node = layout.program->add_snode_tree(std::move(root),false);
  cost::mark("layout");
  auto &cap = request.capacity;
  field::Harness h(runtime,field::PreparedCapacity(cap.limits(),cap.profile(),cap.hierarchy_mode(),cap.motion(),true),request.path);
  h.set_tick_mode(schedule.all ? field::TickMode::AllLoaded : field::TickMode::Selective);
  auto built = assembly::detail::PreparedStudyOwner::prepare(h,source,warm::new_uuid(),bindings,
      request.resources,request.plan_work,request.metadata_work);
  require(bool(built.owner),"reference plan "+std::to_string(int(built.status)));
  auto &run = *built.owner;
  auto handle = run.handle();
  auto opened = run.bootstrap(owner,handle,request.placement_work,request.placement_cells,
                              request.hierarchy_work,study && study->fresh ? nullptr : &restart);
  require(opened.status==field::UpdateStatus::Ok,"bootstrap "+std::to_string(int(opened.status)));
  cost::mark("initialize");
  auto reader = Access::reader(runtime,h);
  Ndarray mask(&runtime.program(),PrimitiveType::i32,{h.particle_capacity()});
  std::map<Id,engine::RecordHandle> claims;
  std::map<std::string,engine::RecordHandle> field_claims;
  auto capture = [&](std::size_t step,bool edit=false) {
    cost::allocations(true,"observation");
    auto state = viewport::observe(run,owner,handle,{},viewport::ResponseRequest{1000000});
    auto &trace = state.response_trace;
    require(trace.at("status")=="ok" && state.tick==step,"reference observation");
    auto ctx = reader.make_context();
    ctx.set_arg_ndarray({0},mask);
    reader.launch(ctx);
    runtime.synchronize();
    std::vector<int> pending(h.particle_capacity());
    engine::readback(mask,pending.data(),pending.size()*sizeof(int));
    const auto seen = Access::evaluated(h,step && !edit ? h.demand().particles_evaluated : 0);
    State out;
    auto view = run.associations(owner,handle);
    auto rows = view.read();
    decltype(claims) current;
    decltype(field_claims) active;
    std::map<int,Id> bodies;
    std::map<std::string,Id> paths;
    for (std::size_t i=0;i<rows.bodies.size();++i) {
      const auto body = rows.body(i);
      const auto &id = body.source.occurrence;
      auto slot = body.claim.record;
      require(field::detail::same_handle(claims.emplace(id,body.claim).first->second,body.claim),"body reuse");
      current.emplace(id,body.claim);
      bodies.emplace(slot,id);
      paths.emplace(assembly::occurrence_text({handle.study,id},3),id);
      auto &item = out.bodies[id];
      for (int a=0;a<3;++a) item.xyz[a]=state.report.particle_value(a*h.particle_capacity()+slot);
      item.pending = pending.at(slot);
      item.evaluated = seen.at(slot);
    }
    std::map<int,std::string> fields, packets;
    for (auto &node : state.comparisons) {
      auto slot = node.field.record;
      auto &g = state.report.prepared.groups.at(slot);
      using K=warm::FieldKind;
      auto key=identity(g.kind==assembly::GroupKind::SiblingDefinition ? K::SiblingDefinition :
                        g.kind==assembly::GroupKind::ParentValue ? K::ParentValue : K::Membership,
                        g.value,g.use,g.organizer.empty() ? "" : name(paths.at(g.organizer)));
#ifdef HCP_CONTACT_REFERENCE
      if (g.kind==assembly::GroupKind::PhysicalNeighbour) {
        auto split=g.value.find(" / ");
        key=pair_key(paths.at(g.value.substr(0,split)),paths.at(g.value.substr(split+3)));
      }
#endif
      require(field::detail::same_handle(field_claims.emplace(key,node.field).first->second,node.field),"field reuse");
      active.emplace(key,node.field);
      fields.emplace(slot,key);
      require(!out.fields.count(key),"duplicate prepared field "+key);
      auto &point = out.fields[key];
      for (int a=0;a<3;++a) point.xyz[a]=state.report.group_value(a*h.field_capacity()+slot);
      point.mass = state.report.group_value(3*h.field_capacity()+slot);
      for (auto &p : trace.at("packets"))
        if (p.at("comparison")==std::to_string(node.comparison)) packets.emplace(p.at("slot").get<int>(),key);
    }
    for (const auto &edge : state.report.prepared.participation) {
      auto &point=out.fields.at(fields.at(edge.group));
      point.sources[bodies.at(edge.slot)] += edge.exact_count;
      point.ordered.emplace_back(bodies.at(edge.slot),edge.ordinal,edge.exact_count);
    }
    for (auto &row : trace.at("rows")) {
      const auto &id=bodies.at(row.at("body").at("record").get<int>());
      auto &body = out.bodies.at(id);
      body.rows.push_back({packets.at(row.at("parent").get<int>()),
          std::stoull(row.at("numerator").get<std::string>()),
          std::stoull(row.at("denominator").get<std::string>()),
          row.at("delta").get<XYZ>(), row.at("kind")=="preferred_point"});
      auto &r=body.rows.back();
      r.contextual=!r.self && !out.fields.at(r.field).sources.count(id);
      if (r.field.find("pair/")==0) r.pair_target=row.at("packet_target").get<XYZ>();
      body.divisor+=float(r.numerator);
    }
#ifdef HCP_CONTACT_REFERENCE
    // Independent fixture oracle. Only folded B has partial readings.
    for (auto &[id,body]:out.bodies) {
      unsigned whole=1,partial=0;
      for (const auto &r:body.rows) if (!r.self) {
        if (r.numerator==r.denominator) ++whole;
        else ++partial;
      }
      require(partial==(id==Id{7,{1}} ? 4u : 0u),"partial level inventory");
      body.divisor=float(body.rows.front().denominator)*float(whole+(partial ? 2 : 0));
    }
#endif
    claims.swap(current);
    field_claims.swap(active);
    cost::allocations(false,"observation");
    cost::mark("observe");
    if (study) {
      out.generation=run.generation();
      out.tick=step;
      std::cout<<"prepared generation="<<run.generation()<<" tick="<<step;
      for (auto &[id,b]:out.bodies)
        std::cout<<" "<<name(id)<<"@"<<claims.at(id).record<<"="<<b.xyz[0]<<","<<b.xyz[1]<<","<<b.xyz[2];
      std::cout<<std::endl;
    }
    cost::mark("log");
    return out;
  };
  Trace result{capture(0)};
  cost::mark("trace");
  cost::sample(runtime,"start");
  if (study) {
    using Status=field::UpdateStatus;
    std::size_t tick=0;
    for (const auto &action:study->actions) {
      std::cout<<"prepared "<<action.label<<std::endl;
      const auto generation=run.generation();
      for (auto &[id,x]:action.inject)
        field::testing::PreparedFixtureAccess::inject_position_value(h,claims.at(id).record,x);
      cost::mark("control");
      if (action.tick) {
        field::Parameters64 params{};
        params.dt=1e-6;
        auto result=run.tick(owner,handle,params);
        require(result.status==field::TickStatus::Ok && result.completed_ticks==++tick,"live tick");
      } else {
        auto result=run.exchange_composed(owner,handle,{action.entry ? action.entry : input.bundle.selections.front().entry,generation,action.paths}).publication;
        auto expected=action.expected==Outcome::Applied ? Status::Ok :
                      action.expected==Outcome::Unchanged ? Status::NoChange :
                      action.expected==Outcome::Incomplete ? Status::InvalidInput : Status::InvalidNumerics;
        require(result.status==expected && run.generation()==generation+(expected==Status::Ok),
                action.label+" prepared edit status "+std::to_string(int(result.status)));
      }
      cost::mark(action.tick ? "tick" : "edit");
      result.push_back(capture(tick,!action.tick));
      cost::mark("trace");
      if (!action.tick) cost::sample(runtime,action.label.c_str());
      if (action.expected!=Outcome::Applied) check_preserved(result.at(result.size()-2),result.back());
    }
  }
  for (std::size_t step=1;step<=schedule.advance.size();++step) {
    field::Parameters64 params{};
    params.dt = schedule.advance[step-1] ? 1 : 0;
    if (schedule.retry_second && step==2) {
      const auto refused = run.tick(owner,handle,params,0);
      require(refused.status==field::TickStatus::CapacityExhausted &&
              refused.failure.budget==field::Budget::TickWork && refused.completed_ticks==1,
              "expected a tick work refusal before the recheck");
      check_preserved(result.back(),capture(1));
    }
    auto tick = run.tick(owner,handle,params);
    require(tick.status==field::TickStatus::Ok && tick.completed_ticks==step,"reference tick");
    result.push_back(capture(step));
  }
  cost::sample(runtime,"end");
  return result;
}
}  // namespace comparison
