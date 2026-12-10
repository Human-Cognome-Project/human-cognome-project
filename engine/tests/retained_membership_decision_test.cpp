#include "retained_membership_fixture.h"
#include "assembly/prepared_occurrence_edit.h"
#include "assembly/prepared_submission.h"
#include "prepared_letter_profile.h"
#include "capture_options.h"
#include "snapshot.h"
#include "hierarchy_entry_trace.h"
#include "engine/transfer.h"
#include "field/cascade_source.h"
#include "field/tick_execution.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>
#include <new>
#include <numeric>
#include <optional>
#include <string_view>

namespace field::testing {
struct TickExecutionAccess {
  static std::unique_ptr<Harness> prepare_growth(const Harness &h, const PreparedCapacity &capacity) {
    return h.prepare_retained_growth(capacity);
  }
  static UpdateResult admit_point(Harness &h, const std::vector<UpdateCommand> &commands,
                                 const PlacementIntrinsic &body, const LiveRefreshSpec &hierarchy) {
    const FrameAnchor start{2, -1, 3};
    return h.stage_current_admission(h.prepared_->generation,commands.data(),commands.size(),&body,1,
        hierarchy,UINT64_MAX,1,UINT64_MAX,true,false,nullptr,0,nullptr,0,nullptr,0,&start);
  }
  static std::vector<std::int32_t> evaluated_points(Harness &h, const TickResult &result) {
    const auto count=result.positions->validated_xyz_bytes/(3*sizeof(float));
    if (!count) return {};
    const auto stride=std::size_t(h.particle_capacity());
    if (count>stride) throw std::runtime_error("point evaluations exceeded the test capacity");
    std::vector<std::int32_t> rows(2*stride);
    engine::readback(*h.tick_execution_->position_work_,rows.data(),rows.size()*sizeof(rows.front()));
    // The second lane holds the evaluated record in each dispatch ordinal.
    return {rows.begin()+stride,rows.begin()+stride+count};
  }
};
}

namespace {
thread_local std::vector<std::int32_t> *point_evaluations{};
thread_local field::Harness **tick_harness{};
struct PointEvaluationCapture {
  explicit PointEvaluationCapture(std::vector<std::int32_t> &rows) { point_evaluations=&rows; }
  ~PointEvaluationCapture() { point_evaluations=nullptr; }
  PointEvaluationCapture(const PointEvaluationCapture &)=delete;
  PointEvaluationCapture &operator=(const PointEvaluationCapture &)=delete;
};
thread_local double *sync_ms{};
thread_local std::size_t refused_allocation_bytes{};
thread_local bool refuse_growth_allocation{};
struct SyncTiming {
  explicit SyncTiming(double &ms) { sync_ms = &ms; }
  ~SyncTiming() { sync_ms = nullptr; }
  SyncTiming(const SyncTiming &) = delete;
  SyncTiming &operator=(const SyncTiming &) = delete;
};
}

void *real_new(std::size_t) __asm__("__real__Znwm");
void *wrap_new(std::size_t) __asm__("__wrap__Znwm");
void *wrap_new(std::size_t bytes) {
  if (refused_allocation_bytes && bytes == refused_allocation_bytes) {
    refused_allocation_bytes = 0;
    throw std::bad_alloc();
  }
  return real_new(bytes);
}

std::unique_ptr<field::Harness> real_growth(const field::Harness *,const field::PreparedCapacity &)
    __asm__("__real__ZNK5field7Harness23prepare_retained_growthERKNS_16PreparedCapacityE");
std::unique_ptr<field::Harness> wrap_growth(const field::Harness *,const field::PreparedCapacity &)
    __asm__("__wrap__ZNK5field7Harness23prepare_retained_growthERKNS_16PreparedCapacityE");
std::unique_ptr<field::Harness> wrap_growth(const field::Harness *h,const field::PreparedCapacity &capacity) {
  if (!std::exchange(refuse_growth_allocation,false)) return real_growth(h,capacity);
  refused_allocation_bytes=capacity.limits()[field::Budget::Participation] *
                          sizeof(field::detail::RelationshipHeader);
  struct Reset {
    ~Reset() { refused_allocation_bytes=0; }
  } reset;
  return real_growth(h,capacity);
}

void real_synchronize(engine::Runtime *) __asm__("__real__ZN6engine7Runtime11synchronizeEv");
void wrap_synchronize(engine::Runtime *) __asm__("__wrap__ZN6engine7Runtime11synchronizeEv");
void wrap_synchronize(engine::Runtime *runtime) {
  if (!sync_ms) return real_synchronize(runtime);
  const auto started = std::chrono::steady_clock::now();
  real_synchronize(runtime);
  *sync_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
}

field::TickResult point_real_tick(field::Harness *,std::uint64_t,const field::Parameters64 &,
    std::uint64_t,std::uint64_t)
    __asm__("__real__ZN5field7Harness13tick_preparedEmRKNS_12Parameters64Emm");
field::TickResult point_wrap_tick(field::Harness *,std::uint64_t,const field::Parameters64 &,
    std::uint64_t,std::uint64_t)
    __asm__("__wrap__ZN5field7Harness13tick_preparedEmRKNS_12Parameters64Emm");
field::TickResult point_wrap_tick(field::Harness *h,std::uint64_t generation,
    const field::Parameters64 &parameters,std::uint64_t tick_work,std::uint64_t geometry_work) {
  auto result=point_real_tick(h,generation,parameters,tick_work,geometry_work);
  if (tick_harness) *tick_harness = h;
  if (point_evaluations && result.status==field::TickStatus::Ok && result.positions)
    *point_evaluations=field::testing::TickExecutionAccess::evaluated_points(*h,result);
  return result;
}

namespace {
using namespace assembly;
using namespace assembly::detail;
using field::Budget;
void check(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }
using namespace retained_membership_fixture;
void plan_checks(const Input &input) {
  const auto cap = capacity();
  auto plan = input.build(input.bindings,cap);
  check(plan.status == AdmissionPlanStatus::Ok && plan.plan,"six-comparison chain refused");
  const auto hierarchy = plan.plan->hierarchy();
  check(plan.plan->commands().size() == 20 && hierarchy.node_count == 6 &&
        hierarchy.child_count == 5 && hierarchy.contribution_count == 12,"decision demand differs from exact source");
  std::map<int,int> rows;
  for (const auto &c : plan.plan->commands()) if (c.operation == field::UpdateOp::InsertParticipation) {
    check(c.exact_count == 2 && c.share == 1,"membership diamond was double-counted or NULL used as a denominator");
    ++rows[c.second.command];
  }
  check(rows.size() == 6,"missing source field");
  for (const auto &row : rows) check(row.second == 2,"occurrences merged or inherited memberships duplicated");
  auto invalid = input.bindings;
  invalid.comparisons[4].children.clear();
  invalid.comparisons[5].children = {3,4}; // Both children cover the whole cohort.
  auto refused = input.build(invalid,cap);
  check(refused.status == AdmissionPlanStatus::InvalidInput && !refused.plan,"overlapping fork accepted");
  invalid = input.bindings; invalid.comparisons[3].children.clear();
  refused = input.build(invalid,cap);
  check(refused.status == AdmissionPlanStatus::InvalidInput && !refused.plan,"independent roots accepted");
  invalid = input.bindings; invalid.comparisons.resize(2);
  refused = input.build(invalid,cap);
  check(refused.status == AdmissionPlanStatus::InvalidInput && !refused.plan,"membership comparisons silently omitted");
  auto reordered = input.bindings;
  std::swap(reordered.comparisons[2].field,reordered.comparisons[3].field);
  std::swap(reordered.comparisons[2].comparison,reordered.comparisons[3].comparison);
  auto reordered_plan = input.build(reordered,cap);
  check(reordered_plan.status == AdmissionPlanStatus::Ok && reordered_plan.plan,
        "equal-cohort ordering was incorrectly inferred from membership ancestry");
  for (auto budget : {Budget::Fields,Budget::CascadeNodes,Budget::CascadeLinks,Budget::CascadeLevels}) {
    auto short_limits = cap.limits(); --short_limits[budget];
    refused = input.build(input.bindings,field::PreparedCapacity(short_limits,cap.profile()));
    check(refused.status == AdmissionPlanStatus::CapacityExhausted && refused.failure.budget == budget &&
          !refused.plan,"one-short decision capacity did not identify its exhausted resource");
  }
  // An English-membership focus is supported with NULL naming mass; retaining
  // the existing ParentValue focus is an explicit proposal, not an engine limit.
  auto alternate = std::make_shared<const ActiveAssembly>(input.source->focus(
    {{GroupKind::Membership,InputText(warm::key(input.groups[1]))}}));
  auto alternative = input.bindings;
  alternative.source = {alternate->owner(),alternate->study(),alternate->generation(),alternate->shared_recipe().ref};
  alternative.focus = {{GroupKind::Membership,input.groups[1]}};
  auto other = StructuralAdmissionPlan::build(*alternate,alternative,cap,resources(),10000000);
  check(other.status == AdmissionPlanStatus::Ok && other.plan,"positive membership focus demanded a naming mass");
  std::cout << "membership_decision_plan,source=fixture_only,fields=6,participations=12,commands=20,nodes=6,links=5,rounds=6"
    << ",plan_work=" << plan.work.charged << ",metadata_peak=" << plan.reservation.peak_bytes
    << ",focus_alternative=valid,order_alternative=valid,overlap_forest_omission=refused,short_capacities=4 PASS\n";
}
void native_check(const Input &input, int workers, field::HostPath path) {
  engine::InstanceSettings settings; settings.read_environment = false; settings.cpu_threads = workers;
  ActiveSession session(settings);
  check(!session.on_cuda(),"actual CPU backend required");
  PreparedStudySubmission request{input.source,input.bindings,capacity(),resources()};
  for (auto &layout : request.bindings.layout) layout.node.layout = nullptr;
  request.path = path; request.plan_work = request.metadata_work = 10000000;
  request.placement_work = 100000000; request.placement_cells = 65536; request.hierarchy_work = 1000000;
  handoff_trace::Calls calls;
  PreparedSubmissionResult result;
  { handoff_trace::Scope trace(calls); result = session.submit_prepared(request,input.source->owner()); }
  check(result.handle && calls.combined == 1 && !calls.standalone,"native decision did not use one existing combined bootstrap");
  const auto handle = *result.handle;
  const auto before = viewport::observe(session,input.source->owner(),handle);
  check(before.body_records.size() == 2 && before.comparisons.size() == 6 && before.tick == 0,
        "incomplete decision observation");
  std::map<std::string,int> addresses;
  for (const auto &body : request.bindings.bodies) addresses.emplace(occurrence_text(body.occurrence),body.address);
  for (std::size_t i=0; i<before.body_records.size(); ++i) {
    const auto &claim = before.body_records[i]; const auto &p = before.report.prepared.particles[i];
    check(claim.context && claim.incarnation && claim.record == p.occurrence.slot &&
          claim.address == addresses.at(std::string(p.occurrence.id)) && p.exact_mass == 2,"source occurrence lost its actual full claim");
    const auto stride = std::size_t(before.report.prepared.capacity);
    check(before.report.particles64[field::kMass*stride+claim.record] == 1.5 &&
          before.report.particles64[field::kRadius*stride+claim.record] == 0.125,
          "native body changed supplied physical mass or intrinsic geometry");
  }
  const auto &report = before.report;
  for (std::size_t i=0; i<before.comparisons.size(); ++i) {
    const auto &node = before.comparisons[i];
    const auto &field = report.prepared.groups.at(node.field.record);
    check(node.field.context && node.field.incarnation && node.field.address == int(i) &&
          node.comparison == 100+i && node.level == (i ? 1 : 0) && node.retained_fraction_bits == 52 &&
          node.child_count == (i ? 1U : 0U) && field.kind == input.bindings.fields[i].field.kind &&
          field.value == warm::key(input.bindings.fields[i].field.object),
          "comparison identity, actual claim, precision or explicit dependency choice changed");
  }
  check(report.prepared.scales.size() == 1 && report.prepared.scales[0].units == 1 &&
        !report.prepared.scales[0].node.layout,"comparison rounds became conceptual scale or leaked native layout");
  check(std::count_if(report.prepared.groups.begin(),report.prepared.groups.end(),
    [](const Group &g) { return g.kind == GroupKind::Membership; }) == 4,
    "missing inherited membership field in native mapping");
  check(report.prepared.focal_groups.size() == 1,"decision focus count changed");
  const auto &focus = report.prepared.groups.at(report.prepared.focal_groups[0]);
  check(focus.kind == GroupKind::ParentValue && focus.value == warm::key(input.bindings.fields[1].field.object),
        "proposal changed existing structural focus");
  for (std::size_t i=0; i<report.prepared.groups.size(); ++i)
    check(report.groups64[field::kCenM*report.prepared.groups.size()+i] == 3,
          "selected cohort physical mass differs from two supplied masses");
  for (const auto &g : input.groups)
    check(!input.source->shared_recipe().tools.at(input.fixture.tools.at(g)).mass,
          "native observation filled an unknown source naming mass");
  field::Parameters64 parameters; parameters.dt = 0.1;
  const auto tick = session.tick_prepared(handle,input.source->owner(),parameters,1000000000,1000000);
  const auto after = viewport::observe(session,input.source->owner(),handle);
  check(tick.status == field::TickStatus::Ok && after.tick == 1 && after.prepared_generation == tick.generation,
        "decision fixture did not complete a native tick");
  for (std::size_t i=0; i<before.body_records.size(); ++i)
    check(field::detail::same_handle(before.body_records[i],after.body_records[i]),"tick changed a published source claim");
  const auto demand = session.demand(handle,input.source->owner());
  check(demand.fields_loaded == 6 && demand.edges_loaded == 12,"native ledger did not retain deduplicated complete participation");
  check(demand.force_requests == 12 && demand.force_evaluations == 2 && demand.force_zero_response == 10,
        "equal-coverage unary ancestors added independent force responses");
  std::cout << "membership_decision_native,source=fixture_only,retained_tick=unqualified,workers=" << workers
    << ",claims=2,comparisons=6,combined_commits=" << calls.combined << ",standalone_installs=" << calls.standalone
    << ",completed_tick=" << after.tick << ",fields_loaded=" << demand.fields_loaded
    << ",edges_loaded=" << demand.edges_loaded << ",metadata_peak=" << request.resources->result().peak_bytes
    << ",force_requests=" << demand.force_requests << ",force_evaluations=" << demand.force_evaluations
    << ",zero_responses=" << demand.force_zero_response
    << ",scratch_capacity=" << request.capacity.limits()[Budget::ScratchBytes]
    << ",prior_scratch_capacity=" << prepared_owner_fixture::capacity().limits()[Budget::ScratchBytes] << " PASS\n";
}

void independent_fields(ActiveSession &session, field::HostPath path, warm::Exposure exposure) {
  using namespace letter_fixture;
  Fixture fixture;
  const auto is_parts = exposure == warm::Exposure::Parts;
  const auto byte_a = fixture.byte('A');
  const auto byte_b = fixture.byte('B');
  const auto b = fixture.add(object("02.00.00.00.04"),"B",2,{byte_b});
  for (const auto &pin : {byte_b,b})
    fixture.base.geometry.push_back({pin.object,{},{{{},0.5}}});
  const auto eng = fixture.add(object("02.00.00.00.00"),"English",0);
  const auto en_alphabet = fixture.add(object("02.00.00.00.01"),"English alphabet",0);
  const auto fre = fixture.add(object("02.01.00.00.00"),"French",0);
  const auto fr_alphabet = fixture.add(object("02.01.00.00.01"),"French alphabet",0);
  const auto bytes = fixture.add(object("00.00.01.00.01"),"Bytes",0);
  fixture.tool(fixture.base,byte_a.object).member_of = {bytes};
  fixture.tool(fixture.base,en_alphabet.object).member_of = {eng};
  fixture.tool(fixture.base,fr_alphabet.object).member_of = {fre};
  fixture.tool(fixture.base,fixture.english).member_of = {en_alphabet};
  fixture.tool(fixture.base,fixture.french).member_of = {fr_alphabet};
  fixture.tool(fixture.base,b.object).member_of = {en_alphabet};
  auto recipe = normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),exposure},
       {2,fixture.ref(fixture.french),exposure},{3,b,exposure}});
  const auto owner = recipe.owner;
  auto source = std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(
      std::move(recipe),owner,false,{}, {}, MembershipBasis::ExposedAndOwning));
  const auto &stored = source->shared_recipe();
  AdmissionBindings binding;
  binding.source = {owner,source->study(),source->generation(),stored.ref};
  for (const auto &node : stored.nodes)
    binding.layout.push_back({{nullptr,node.parent,static_cast<assembly::ScaleRole>(node.role)},node.parent<0 ? 1. : 64.});
  for (const auto &row : stored.structural_occurrences) {
    if (row.id.path.empty() == is_parts) continue;
    const auto i = fixture.tools.at(row.definition);
    const auto &definition = fixture.base.tools[i];
    const int sparse_addresses[]{2,0,6};
    const auto address=is_parts ? int(binding.bodies.size()) : sparse_addresses[binding.bodies.size()];
    binding.bodies.push_back({{source->study(),row.id},definition.ref,row.node,1,
        address,double(*definition.mass),{i+1,1,true}});
  }
  const auto rows = is_parts ? 17 : 12;
  const auto fields = is_parts ? 10 : 9;
  auto limits = capacity().limits();
  limits[Budget::Potential] = is_parts ? 3 : 8;
  limits[Budget::Particles] = is_parts ? 3 : 5;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = fields;
  limits[Budget::Participation] = limits[Budget::CascadeCoverage] =
      limits[Budget::CascadeReferences] = limits[Budget::LiveResponses] = rows+(is_parts ? 0 : 8);
  limits[Budget::Focus] = limits[Budget::Contacts] = limits[Budget::GeometryWork] =
      limits[Budget::CascadeLinks] = 0;
  limits[Budget::CascadeLevels] = 1;
  limits[Budget::BootstrapCommands] = 3+fields+rows;
  if (!is_parts) limits[Budget::Batch] = 5;
  limits[Budget::PlacementCells] = 1;
  const auto make_request = [&](field::BudgetDemand d) {
    PreparedStudySubmission request{source,binding,
        field::PreparedCapacity(d,field::NumericalProfile::trial(),
                                field::PreparedHierarchyMode::IndependentFields,
                                field::PreparedMotion::DirectTarget),resources()};
    request.path = path;
    request.editable_occurrences = !is_parts;
    return request;
  };
  if (is_parts) {
    auto too_small = limits;
    --too_small[Budget::Participation];
    const auto refusal = session.submit_prepared(make_request(too_small),owner);
    check(!refusal.handle && refusal.failure.budget == Budget::Participation &&
              refusal.failure.required == std::uint64_t(rows),
          "independent admission must refuse one short participation reservation");
  }
  const auto result = session.submit_prepared(make_request(limits),owner);
  if (!result.handle)
    std::cerr << "independent admission status " << int(result.preparation_status)
              << ", publication " << int(result.publication.status)
              << ", budget " << field::budget_name(result.failure.budget) << '\n';
  check(result.handle.has_value(), "selector-free independent admission failed");
  const auto state = viewport::observe(session,owner,*result.handle,{},viewport::ResponseRequest{1000000});
  const auto &report = state.report;
  check(state.tick == 0 && report.prepared.focal_groups.empty() &&
            state.body_records.size() == 3 && state.comparisons.size() == std::size_t(fields) &&
            state.response_trace.at("status") == "ok" &&
            state.response_trace.at("rows").size() == std::size_t(rows),
        "independent admission lost fields, bodies or rows");
  if (!is_parts)
    check(result.address_selection_work>0 && state.body_records[0].address==2 &&
              state.body_records[1].address==0 && state.body_records[2].address==6 &&
              result.descriptor_index_bytes>=limits[Budget::Fields]*sizeof(std::size_t),
          "spare selection changed the declaration order or addresses");

  using EntryCounts = std::map<std::uint64_t,std::uint64_t>;
  using Key = std::pair<GroupKind,std::string>;
  std::map<Key,EntryCounts> expected;
  const auto add = [&](GroupKind kind, const warm::ObjectKey &object, EntryCounts counts) {
    check(expected.emplace(Key{kind,warm::key(object)},std::move(counts)).second,
          "duplicate field in the source reference");
  };
  if (is_parts) {
    add(GroupKind::SiblingDefinition,byte_a.object,{{1,2},{2,2}});
    add(GroupKind::SiblingDefinition,byte_b.object,{{3,2}});
    add(GroupKind::ParentValue,object(floor_address(4)),{{1,1},{2,1},{3,1}});
    add(GroupKind::ParentValue,object(floor_address(1)),{{1,1},{2,1}});
    add(GroupKind::ParentValue,object(floor_address(2)),{{3,1}});
    add(GroupKind::Membership,bytes.object,{{1,2},{2,2}});
  } else {
    add(GroupKind::SiblingDefinition,fixture.english,{{1,2}});
    add(GroupKind::SiblingDefinition,fixture.french,{{2,2}});
    add(GroupKind::SiblingDefinition,b.object,{{3,2}});
    add(GroupKind::ParentValue,byte_a.object,{{1,2},{2,2}});
    add(GroupKind::ParentValue,byte_b.object,{{3,2}});
  }
  for (const auto &pin : {eng,en_alphabet}) add(GroupKind::Membership,pin.object,{{1,2},{3,2}});
  for (const auto &pin : {fre,fr_alphabet}) add(GroupKind::Membership,pin.object,{{2,2}});
  std::map<std::string,std::uint64_t> entries;
  for (const auto &origin : report.origins)
    entries.emplace(occurrence_text(origin.occurrence),origin.occurrence.source.entry);
  std::map<std::uint64_t,field::FrameAnchor> positions;
  std::map<int,std::uint64_t> native_entries;
  const auto capacity = report.prepared.capacity;
  for (const auto &body : report.prepared.particles) {
    field::FrameAnchor x{};
    for (int axis=0; axis<3; ++axis) {
      x[axis] = report.particles64[(field::kPosX+axis)*capacity+body.occurrence.slot];
      check(std::abs(x[axis]) <= 0.5, "seed escaped the accepted spread");
    }
    const auto entry = entries.at(std::string(body.occurrence.id));
    check(body.exact_mass == 2 && positions.emplace(entry,x).second &&
              native_entries.emplace(body.occurrence.slot,entry).second,
          "independent admission changed a physical identity or mass");
  }
  check(positions.at(1) != positions.at(2), "fresh population was seeded at one point");
  std::map<int,std::string> packet_comparisons;
  for (const auto &packet : state.response_trace.at("packets"))
    packet_comparisons.emplace(packet.at("slot").get<int>(),packet.at("comparison").get<std::string>());
  std::map<std::string,EntryCounts> counts;
  for (const auto &row : state.response_trace.at("rows")) {
    check(row.at("kind") == "local" && row.at("child") == row.at("parent") &&
              row.at("denominator") == "2" && row.at("production_eligible") == true,
          "independent field response must read its own source packet and coverage");
    const auto &comparison = packet_comparisons.at(row.at("child").get<int>());
    const auto entry = native_entries.at(row.at("body").at("record").get<int>());
    counts[comparison][entry] += std::stoull(row.at("numerator").get<std::string>());
  }
  std::map<std::uint64_t,field::FrameAnchor> target_moments;
  EntryCounts receiving_mass;
  for (const auto &node : state.comparisons) {
    const auto slot = node.field.record;
    const auto &group = report.prepared.groups[slot];
    const auto at = expected.find({group.kind,group.value});
    check(at != expected.end() && !node.child_count, "unexpected field or child link");
    check(counts.at(std::to_string(node.comparison)) == at->second,
          "published field has incorrect source rows");
    std::uint64_t mass = 0;
    field::FrameAnchor moment{};
    for (const auto &[entry,count] : at->second) {
      mass += count;
      for (int axis=0; axis<3; ++axis) moment[axis] += count*positions.at(entry)[axis];
    }
    const auto size = report.prepared.groups.size();
    check(report.groups64[field::kCenM*size+slot] == mass, "field mass differs from exact coverage");
    for (int axis=0; axis<3; ++axis)
      check(std::abs(report.groups64[(field::kCenX+axis)*size+slot]-moment[axis]/mass) < 1e-15,
            "native centroid differs from its source positions");
    for (const auto &[entry,count] : at->second) {
      receiving_mass[entry] += count;
      for (int axis=0; axis<3; ++axis)
        target_moments[entry][axis] += count*(moment[axis]/mass);
    }
    expected.erase(at);
  }
  check(expected.empty(), "a derived field was omitted");
  field::Parameters64 parameters;
  parameters.gravity = 0;
  const auto tick = session.tick_prepared(*result.handle,owner,parameters);
  check(tick.status == field::TickStatus::Ok && tick.completed_ticks == 1 &&
            tick.geometry_work == 0 && tick.generation == state.report.prepared_generation,
        "independent field owner must tick with zero contact work");
  const auto moved = viewport::observe(session,owner,*result.handle);
  check(moved.report.demand.target_rows==std::uint64_t(rows) && !moved.report.demand.force_requests,
        "the first target tick did not read the complete field ledger");
  const auto check_targets = [&](const auto &step, const auto &moments) {
    for (const auto &[record,entry] : native_entries)
      for (int axis=0; axis<3; ++axis)
        check(std::abs(step.report.particles64[(field::kPosX+axis)*capacity+record]-
                       moments.at(entry)[axis]/receiving_mass.at(entry)) < 1e-15,
              "direct target omitted an exact receiving share or used an incorrect field centre");
  };
  check_targets(moved,target_moments);
  std::cout << "independent_field_admission,parts=" << is_parts << ",bodies=3,fields=" << fields << ",rows="
            << rows << ",geometry_work=" << tick.geometry_work << " PASS\n";
  if (is_parts) {
    auto replay = make_request(limits);
    replay.source = std::make_shared<const ActiveAssembly>(source->restart());
    replay.bindings.source.study = replay.source->study();
    replay.bindings.source.generation = replay.source->generation();
    for (auto &body : replay.bindings.bodies)
      body.occurrence.study = replay.source->study();
    const auto replayed = session.submit_prepared(std::move(replay),owner);
    check(replayed.handle.has_value(),"direct-target replay did not open");
    const auto observe = [&](const ExecutionHandle &handle) { return viewport::observe(session,owner,handle); };
    check(session.tick_prepared(*replayed.handle,owner,parameters).status==field::TickStatus::Ok,
          "direct-target replay did not establish the moving state");
    const auto moving = observe(*replayed.handle);
    check(moving.report.particles64==moved.report.particles64 &&
          moving.report.groups64==moved.report.groups64,
          "timestep comparison did not start from the same moving state");

    std::map<std::uint64_t,field::FrameAnchor> next_moments;
    const auto stride = moved.report.prepared.groups.size();
    for (const auto &node : moved.comparisons)
      for (const auto &[entry,weight] : counts.at(std::to_string(node.comparison)))
        for (int axis=0; axis<3; ++axis)
          next_moments[entry][axis] += weight*moved.report.groups64[(field::kCenX+axis)*stride+node.field.record];
    const auto ordinary = session.tick_prepared(*result.handle,owner,parameters);
    parameters.dt = viewport::parse_live_dt("1e-160");
    const auto tiny = session.tick_prepared(*replayed.handle,owner,parameters);
    const auto ordinary_state = observe(*result.handle);
    const auto tiny_state = observe(*replayed.handle);
    check(ordinary.status==field::TickStatus::Ok && tiny.status==field::TickStatus::Ok &&
          ordinary.completed_ticks==2 && tiny.completed_ticks==2 &&
          ordinary_state.report.particles64!=moved.report.particles64 &&
          ordinary_state.report.particles64==tiny_state.report.particles64,
          "positive timesteps published different XYZ or refused the target");
    check_targets(tiny_state,next_moments);

    parameters.dt = 0;
    const auto held = session.tick_prepared(*result.handle,owner,parameters);
    check(held.status==field::TickStatus::Ok && held.completed_ticks==3 &&
          observe(*result.handle).report.particles64==ordinary_state.report.particles64,
          "zero-duration target tick changed a body position or retained motion");
    std::cout << "direct_target_timestep,ordinary=1,tiny=1e-160,matched_xyz=1,zero_hold=1 PASS\n";
    return;
  }

  const auto &handle=*result.handle;
  const auto before=viewport::observe(session,owner,handle);
  PreparedOccurrenceEdit edit{{source->study(),{10,{}}},true};
  edit.clone_from=OccurrenceKey{source->study(),{1,{}}};
  const field::FrameAnchor insertion_point{0.75,0,0};
  edit.insertion_point=insertion_point;
  edit.expected_generation=*before.prepared_generation;
  // Get an exact preparation witness without queuing an edit. Then stop the
  // descriptor scatter partway through and retry against the same ledger.
  edit.hierarchy_work=0;
  const auto no_preflight=session.edit_prepared(handle,owner,edit);
  check(!no_preflight.queued && no_preflight.publication.status==field::UpdateStatus::CapacityExhausted &&
            no_preflight.publication.failure.budget==Budget::CascadeWork &&
            no_preflight.preparation.status==PreparationStatus::Ok && no_preflight.preparation.charged>0,
        "short native preflight published the edit or lost its preparation work");
  edit.hierarchy_work=UINT64_MAX;
  edit.preparation_work=no_preflight.preparation.charged-1;
  const auto short_preparation=session.edit_prepared(handle,owner,edit);
  const auto before_retry=viewport::observe(session,owner,handle);
  check(!short_preparation.queued &&
            short_preparation.preparation.status==PreparationStatus::WorkExhausted &&
            short_preparation.preparation.next_required==no_preflight.preparation.charged &&
            before_retry.tick==before.tick && before_retry.prepared_generation==before.prepared_generation &&
            before_retry.body_records.size()==before.body_records.size() &&
            before_retry.report.particles64==before.report.particles64 &&
            before_retry.report.groups64==before.report.groups64,
        "a partial descriptor advanced the committed tick, generation, or values");
  edit.preparation_work=no_preflight.preparation.charged;
  auto queued=session.edit_prepared(handle,owner,edit);
  check(queued.queued && queued.publication.status==field::UpdateStatus::Ok &&
            queued.publication.generation==edit.expected_generation &&
            queued.preparation.charged==edit.preparation_work,
        "independent insertion was not queued against the completed generation");
  const auto short_tick=session.tick_prepared(handle,owner,parameters,tick.required_work-1,0);
  const auto refused=viewport::observe(session,owner,handle);
  check(short_tick.status==field::TickStatus::CapacityExhausted &&
            short_tick.failure.budget==Budget::TickWork &&
            short_tick.failure.required==tick.required_work &&
            short_tick.failure.capacity+1==short_tick.failure.required &&
            !short_tick.insertion && refused.tick==before.tick &&
            refused.prepared_generation==before.prepared_generation &&
            refused.body_records.size()==before.body_records.size() &&
            refused.report.particles64==before.report.particles64 &&
            refused.report.groups64==before.report.groups64,
        "short tick published part of the pending insertion");
  const auto retry=session.tick_prepared(handle,owner,parameters);
  const auto admitted=viewport::observe(session,owner,handle);
  const auto position_of=[&](const viewport::CompletedState &sample,std::uint64_t entry) {
    const auto identity=occurrence_text(source->study(),{entry,{}});
    const auto &particles=sample.report.prepared.particles;
    const auto found=std::find_if(particles.begin(),particles.end(),
        [&](const auto &body) {return std::string_view(body.occurrence.id)==identity;});
    check(found!=particles.end(),"inserted identity missing from completed report");
    field::FrameAnchor point{};
    for (int axis=0;axis<3;++axis)
      point[axis]=sample.report.particles64[(field::kPosX+axis)*capacity+found->occurrence.slot];
    return point;
  };
  const auto sibling_mass=[&](const viewport::CompletedState &sample) {
    const auto &groups=sample.report.prepared.groups;
    for (const auto &node : sample.comparisons) {
      const auto record=node.field.record;
      if (groups[record].kind==GroupKind::SiblingDefinition && groups[record].value==warm::key(fixture.english))
        return sample.report.groups64[field::kCenM*groups.size()+record];
    }
    throw std::runtime_error("inserted sibling field missing");
  };
  check(retry.status==field::TickStatus::Ok && retry.insertion &&
            retry.insertion->status==field::UpdateStatus::Ok && admitted.tick==2 &&
            admitted.body_records.size()==4 && admitted.body_records.back().address==1 &&
            position_of(admitted,10)==insertion_point && sibling_mass(admitted)==4,
        "retry did not admit one occurrence at its requested point and lowest spare address");
  parameters.gravity=field::Parameters64{}.gravity;
  parameters.dt=1e-6;
  const auto next=session.tick_prepared(handle,owner,parameters);
  const auto after=viewport::observe(session,owner,handle);
  check(next.status==field::TickStatus::Ok && !next.insertion && after.tick==3 &&
            after.body_records.size()==4 && sibling_mass(after)==4 &&
            position_of(after,10)!=insertion_point,
        "N+1 did not use the inserted mass exactly once");
  edit.occurrence.source.entry=11;
  edit.expected_generation=*after.prepared_generation;
  edit.preparation_work=UINT64_MAX;
  check(session.edit_prepared(handle,owner,edit).queued,"second sparse insertion was not queued");
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "second sparse insertion tick failed");
  const auto second=viewport::observe(session,owner,handle);
  check(second.body_records.size()==5 && second.body_records.back().address==3 &&
            position_of(second,11)==insertion_point && sibling_mass(second)==6,
        "second insertion must use the next free sparse address");
  std::cout << "independent_insertion_retry,short_by=1,descriptor_refusal_retry=1,admission_tick=2,next_tick=3,"
            << "sparse_addresses=1/3,address_selection_work=" << result.address_selection_work << " PASS\n";
}

void parts_insertion(ActiveSession &session, field::HostPath path, bool short_reserve) {
  letter_fixture::Fixture fixture;
  constexpr auto exposure=warm::Exposure::Parts;
  auto recipe=normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),exposure},{2,fixture.ref(fixture.accented),exposure}});
  const auto owner=recipe.owner;
  const auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(
      std::move(recipe),owner,false,{}, {}, MembershipBasis::ExposedAndOwning));
  auto request=viewport::retained_population_submission(source,path,1);
  auto limits=request.capacity.limits();
  check(limits[Budget::Particles]==5 && limits[Budget::Participation]==15 &&
        limits[Budget::Batch]==8,"parts reserve must include every body and row in the largest root");
  if (short_reserve) {
    --limits[Budget::Particles];
    request.capacity=field::PreparedCapacity(limits,request.capacity.profile(),request.capacity.hierarchy_mode());
  }
  const auto submitted=session.submit_prepared(std::move(request),owner);
  check(submitted.handle.has_value(),"editable parts submission failed");
  const auto &handle=*submitted.handle;
  const auto observe=[&] {
    return viewport::observe(session,owner,handle,{},viewport::ResponseRequest{1000000});
  };
  field::Parameters64 parameters;
  parameters.gravity=0;
  const auto first=session.tick_prepared(handle,owner,parameters);
  check(first.status==field::TickStatus::Ok && first.completed_ticks==1,"parts seed tick failed");
  const auto before=observe();
  check(before.body_records.size()==3 && before.native_participation_rows==9 &&
        before.response_trace.at("status")=="ok","wrong initial parts cohort");
  const auto check_unchanged=[](const auto &published,const auto &observed) {
    check(observed.tick==published.tick && observed.prepared_generation==published.prepared_generation &&
        std::equal(published.body_records.begin(),published.body_records.end(),
                   observed.body_records.begin(),observed.body_records.end(),field::detail::same_handle) &&
        std::equal(published.report.origins.begin(),published.report.origins.end(),
                   observed.report.origins.begin(),observed.report.origins.end(),
                   [](const auto &a,const auto &b) { return a.occurrence==b.occurrence && a.shared==b.shared; }) &&
        observed.native_participation_rows==published.native_participation_rows &&
        observed.response_trace==published.response_trace &&
        observed.report.particles64==published.report.particles64 &&
        observed.report.groups64==published.report.groups64,
        "parts request changed the committed cohort");
  };
  const field::FrameAnchor point{0.75,0,0};
  const auto check_repeat=[&](const auto &published,std::uint64_t entry,std::uint64_t original,
                              std::uint64_t different) {
    PreparedOccurrenceEdit repeat{{source->study(),{entry,{}}},true};
    repeat.insertion_point=point;
    repeat.expected_generation=*published.prepared_generation;
    repeat.clone_from=OccurrenceKey{source->study(),{original,{}}};
    const auto matching=session.edit_prepared(handle,owner,repeat);
    check(matching.publication.status==field::UpdateStatus::NoChange && !matching.queued &&
          matching.publication.generation==repeat.expected_generation,
          "matching parts template did not report no change");
    check_unchanged(published,observe());
    repeat.clone_from=OccurrenceKey{source->study(),{different,{}}};
    const auto mismatched=session.edit_prepared(handle,owner,repeat);
    check(mismatched.publication.status==field::UpdateStatus::InvalidInput && !mismatched.queued &&
          mismatched.publication.generation==repeat.expected_generation,
          "different parts template did not report invalid input");
    check_unchanged(published,observe());
  };
  check_repeat(before,1,1,2);
  PreparedOccurrenceEdit edit{{source->study(),{10,{}}},true};
  edit.clone_from=OccurrenceKey{source->study(),{2,{}}};
  edit.insertion_point=point;
  edit.expected_generation=*before.prepared_generation;
  const auto queued=session.edit_prepared(handle,owner,edit);
  check_unchanged(before,observe());
  if (short_reserve) {
    const auto &failure=queued.publication.failure;
    check(!queued.queued && queued.publication.status==field::UpdateStatus::CapacityExhausted &&
          failure.budget==Budget::Particles && failure.required==5 && failure.capacity==4,
          "one short body reserve did not refuse the complete root");
    const auto next=session.tick_prepared(handle,owner,parameters);
    check(next.status==field::TickStatus::Ok && !next.insertion && observe().body_records.size()==3,
          "capacity refusal left a pending parts insertion");
    return;
  }
  check(queued.queued && queued.publication.status==field::UpdateStatus::Ok,
        "coincident parts insertion did not queue");
  const auto refused=session.tick_prepared(handle,owner,parameters,first.required_work-1,0);
  check(refused.status==field::TickStatus::CapacityExhausted && refused.failure.budget==Budget::TickWork &&
        !refused.insertion,"one short tick did not refuse before parts publication");
  check_unchanged(before,observe());
  const auto retry=session.tick_prepared(handle,owner,parameters);
  const auto at_n=observe();
  check(retry.status==field::TickStatus::Ok && retry.insertion &&
        retry.insertion->status==field::UpdateStatus::Ok && at_n.tick==2 &&
        *at_n.prepared_generation==*before.prepared_generation+1 &&
        at_n.body_records.size()==5 && at_n.native_participation_rows==15,
        "retry did not publish both paths and all rows in one generation");
  const auto position=[&](const auto &sample,int record) {
    field::FrameAnchor out{};
    for (int axis=0; axis<3; ++axis)
      out[axis]=sample.report.particles64[(field::kPosX+axis)*limits[Budget::Particles]+record];
    return out;
  };
  for (std::uint32_t part=0;part<2;++part) {
    const warm::OccurrencePath path{0,part};
    const auto pinned=std::find_if(before.report.origins.begin(),before.report.origins.end(),
        [&](const auto &row) { return row.occurrence.source==warm::OccurrenceId{2,path}; });
    const auto inserted=std::find_if(at_n.report.origins.begin(),at_n.report.origins.end(),
        [&](const auto &row) { return row.occurrence.source==warm::OccurrenceId{10,path}; });
    check(pinned!=before.report.origins.end() && inserted!=at_n.report.origins.end() &&
          inserted->shared==pinned->shared && position(at_n,at_n.body_records[3+part].record)==point,
          "parts insertion changed a pin or missed its exact starting point");
  }
  check_repeat(at_n,10,2,1);
  parameters.gravity=field::Parameters64{}.gravity;
  parameters.dt=1e-6;
  const auto next=session.tick_prepared(handle,owner,parameters);
  const auto after=observe();
  check(next.status==field::TickStatus::Ok && !next.insertion && after.tick==3 &&
        after.prepared_generation==at_n.prepared_generation &&
        after.native_participation_rows==15 && after.body_records.size()==5 &&
        position(after,after.body_records[3].record)!=point && position(after,after.body_records[4].record)!=point,
        "N+1 did not use parts mass exactly once");
  std::cout << "retained_parts_insertion,template_repeats=declared_and_inserted,short_tick_retry=1,"
            << "paths=2,added_rows=6,admission_tick=2,next_tick=3 PASS\n";
}

void independent_exchange(ActiveSession &session, field::HostPath path, field::PreparedMotion motion) {
  letter_fixture::Fixture fixture;
  constexpr auto parts=warm::Exposure::Parts, aggregate=warm::Exposure::Aggregate;
  auto recipe=normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),parts},{2,fixture.ref(fixture.accented),parts},
       {3,fixture.ref(fixture.french),parts}});
  if (motion==field::PreparedMotion::DirectTarget) recipe.geometry.clear();
  const auto owner=recipe.owner;
  const auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(
      std::move(recipe),owner,false,{}, {}, MembershipBasis::ExposedAndOwning));
  auto request=viewport::retained_population_submission(source,path,1,aggregate,motion);
  const auto capacity=request.capacity.limits()[Budget::Particles];
  const auto submission=session.submit_prepared(std::move(request),owner);
  check(submission.handle.has_value(),"prepared independent alternate did not open");
  const auto &handle=*submission.handle;
  const auto observe=[&] {
    return viewport::observe(session,owner,handle,{},viewport::ResponseRequest{1000000});
  };
  auto initial=observe();
  check(initial.report.prepared_exposure==aggregate && initial.body_records.size()==3,
        "aggregate did not open as the selected exposure");
  PreparedOccurrenceEdit insert{{source->study(),{10,{}}},true};
  insert.clone_from=OccurrenceKey{source->study(),{2,{}}};
  insert.insertion_point=field::FrameAnchor{0.75,0,0};
  insert.expected_generation=*initial.prepared_generation;
  check(session.edit_prepared(handle,owner,insert).queued,"exchange owner did not queue insertion");
  PreparedOccurrenceEdit remove{{source->study(),{1,{}}},false};
  remove.expected_generation=*initial.prepared_generation;
  check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Unsupported,
        "removal overwrote a pending insertion");
  PreparedLodEdit pending{parts,*initial.prepared_generation};
  check(session.lod_prepared(handle,owner,pending).publication.status==field::UpdateStatus::Unsupported,
        "exchange overwrote a pending insertion");
  field::Parameters64 parameters;
  parameters.dt=1e-6;
  auto inserted=session.tick_prepared(handle,owner,parameters);
  check(inserted.status==field::TickStatus::Ok && inserted.insertion &&
        inserted.insertion->status==field::UpdateStatus::Ok && inserted.completed_ticks==1,
        "pending insertion failed after blocked exchange");
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "inserted aggregate did not tick");
  auto extra=insert;
  extra.occurrence.source.entry=11;
  extra.expected_generation=*observe().prepared_generation;
  check(session.edit_prepared(handle,owner,extra).queued,
        "startup hint prevented admission into prepared backing");
  const auto second_copy=session.tick_prepared(handle,owner,parameters);
  check(second_copy.status==field::TickStatus::Ok && second_copy.insertion &&
        second_copy.insertion->status==field::UpdateStatus::Ok && observe().body_records.size()==5,
        "admission beyond the startup hint did not publish");
  remove.occurrence.source.entry=11;
  remove.expected_generation=*observe().prepared_generation;
  check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Ok &&
        observe().body_records.size()==4,"added copy could not be removed");

  struct RootState { std::size_t bodies{}; double mass{}; std::array<double,6> moment{}; };
  const auto roots=[&](const viewport::CompletedState &sample) {
    std::map<std::uint64_t,RootState> by_root;
    const auto &particles=sample.report.particles64;
    for (const auto &body : sample.report.prepared.particles) {
      const auto origin=std::find_if(sample.report.origins.begin(),sample.report.origins.end(),[&](const auto &row) {
        return occurrence_text(row.occurrence)==std::string_view(body.occurrence.id);
      });
      check(origin!=sample.report.origins.end(),"published exchange body has no origin");
      const auto record=body.occurrence.slot;
      const bool point=motion==field::PreparedMotion::DirectTarget;
      const auto mass=point ? double(body.exact_mass) : particles[field::kMass*capacity+record];
      auto &root=by_root[origin->occurrence.source.entry];
      ++root.bodies;
      root.mass+=mass;
      for (int axis=0;axis<3;++axis) {
        root.moment[axis]+=mass*particles[(field::kPosX+axis)*capacity+record];
        if (!point) root.moment[3+axis]+=mass*particles[(field::kVelX+axis)*capacity+record];
      }
    }
    return by_root;
  };
  const auto exchange=[&](warm::Exposure desired) {
    const auto before=observe();
    const auto previous_roots=roots(before);
    PreparedLodEdit edit{desired,*before.prepared_generation};
    edit.placement_work=0;
    const auto check_refusal=[&](const field::UpdateResult &refused,Budget budget) {
      const auto preserved=observe();
      check(refused.status==field::UpdateStatus::CapacityExhausted &&
            refused.failure.budget==budget && preserved.tick==before.tick &&
            preserved.prepared_generation==before.prepared_generation &&
            preserved.report.prepared_exposure==before.report.prepared_exposure &&
            std::equal(before.body_records.begin(),before.body_records.end(),
                       preserved.body_records.begin(),preserved.body_records.end(),field::detail::same_handle) &&
            preserved.response_trace==before.response_trace &&
            preserved.report.particles64==before.report.particles64 &&
            preserved.report.groups64==before.report.groups64,"refused exchange changed published state");
    };
    check_refusal(session.lod_prepared(handle,owner,edit).publication,Budget::PlacementWork);
    edit.placement_work=UINT64_MAX;
    edit.hierarchy_work=0;
    const auto late=session.lod_prepared(handle,owner,edit).publication;
    check_refusal(late,Budget::CascadeWork);
    check(late.exchange_record_visits==before.body_records.size() && late.placement_synchronizations==1,
          "late refusal did not stage the outgoing cohort in one batch");
    edit.hierarchy_work=UINT64_MAX;
    const auto changed=session.lod_prepared(handle,owner,edit).publication;
    const auto after=observe();
    if (changed.status!=field::UpdateStatus::Ok)
      std::cerr << "exposure update status=" << int(changed.status)
                << " budget=" << field::budget_name(changed.failure.budget)
                << " required=" << changed.failure.required
                << " capacity=" << changed.failure.capacity << '\n';
    check(changed.status==field::UpdateStatus::Ok && after.tick==before.tick &&
          *after.prepared_generation==*before.prepared_generation+1 &&
          after.report.prepared_exposure==desired && after.response_trace.at("status")=="ok",
          "exposure retry did not publish once");
    check(changed.exchange_record_visits==before.body_records.size() &&
          changed.placement_synchronizations==1,
          "point exchange did not reduce the outgoing cohort in one batch");
    edit.expected_generation=*after.prepared_generation;
    const auto repeated=session.lod_prepared(handle,owner,edit).publication;
    check(repeated.status==field::UpdateStatus::NoChange &&
          repeated.generation==*after.prepared_generation &&
          observe().prepared_generation==after.prepared_generation,
          "repeating the current exposure published twice");
    const auto next_roots=roots(after);
    check(next_roots.size()==4 && next_roots.size()==previous_roots.size() &&
          next_roots.at(10).bodies==(desired==parts ? 2u : 1u),
          "exposure lost the inserted root or one of its parts");
    for (const auto &[entry,root] : next_roots) {
      const auto &old=previous_roots.at(entry);
      check(root.mass==old.mass,"exchange changed root mass");
      for (std::size_t i=0;i<root.moment.size();++i)
        check(std::abs(old.moment[i]-root.moment[i])<1e-14,"exchange changed root centre or momentum");
    }
  };
  exchange(parts);
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "exchanged parts did not tick");
  exchange(aggregate);
  check(session.tick_prepared(handle,owner,parameters).status==field::TickStatus::Ok,
        "restored aggregate did not tick");
  std::cout << "independent_exposure_exchange,direct=" << (motion==field::PreparedMotion::DirectTarget)
            << ",both_directions=1,refusal_retry=1,live_clone=1 PASS\n";
}

void point_invalidation(ActiveSession &session,const warm::Uuid &owner,
    const ExecutionHandle &handle,const viewport::CompletedState &after_removal) {
  const auto survivor=after_removal.body_records.front();
  check(survivor.record==1 && after_removal.report.prepared.capacity>survivor.record,
        "point invalidation needs a live record beside the vacated record 0");
  const auto &report=after_removal.report;
  const std::array<double,3> xyz{
      report.particle_value(survivor.record),
      report.particle_value(report.prepared.capacity+survivor.record),
      report.particle_value(2*report.prepared.capacity+survivor.record)};
  for (double dt : {0.,1.}) {
    for (bool invalidates : {true,false}) {
      field::Parameters64 parameters;
      parameters.dt=dt;
      std::vector<std::int32_t> evaluated;
      const auto tick=[&] {
        PointEvaluationCapture capture(evaluated);
        return session.tick_prepared(handle,owner,parameters);
      }();
      check(tick.status==field::TickStatus::Ok && tick.positions &&
            !tick.positions->changed && !tick.positions->invalid,
            "one-point invalidation changed or invalidated accepted XYZ");
      const auto expected=invalidates ? std::vector<std::int32_t>{survivor.record}
                                      : std::vector<std::int32_t>{};
      check(evaluated==expected,"point target evaluated a vacant or unexpected record");
      const auto state=viewport::observe(session,owner,handle);
      const auto &current=state.report;
      const auto &demand=current.demand;
      check(state.body_records.size()==1 && field::detail::same_handle(state.body_records.front(),survivor),
            "point invalidation changed the surviving claim");
      check(demand.particles_exposed==1 && demand.particles_evaluated==expected.size() &&
            demand.particles_skipped==1-expected.size() &&
            demand.native_particle_entries==expected.size() &&
            demand.invalidation_particle_visits==expected.size(),
            "point invalidation or stable tick reported the wrong particle demand");
      check(demand.target_rows==2*expected.size() && !demand.centroid_reduction_edges &&
            !demand.centroids_recomputed && !demand.particles_moved,
            "point invalidation changed response or centroid work");
      std::cout << "retained_point_tick,dt=" << dt << ",transition=" << invalidates
                << ",slots=" << report.prepared.capacity << ",exposed=" << demand.particles_exposed
                << ",evaluated=" << demand.particles_evaluated << ",tick_ms=" << demand.tick_ms << '\n';
      check(current.prepared.participation.size()==2,"point invalidation changed participation");
      double max_mass=0;
      for (const auto &edge : current.prepared.participation) {
        check(edge.slot==survivor.record && edge.exact_count==4,
              "point invalidation changed the surviving shares");
        max_mass=std::max(max_mass,current.group_value(field::kCenM*current.prepared.groups.size()+edge.group));
      }
      check(max_mass==4 && current.particle_value(survivor.record)==xyz[0] &&
            current.particle_value(current.prepared.capacity+survivor.record)==xyz[1] &&
            current.particle_value(2*current.prepared.capacity+survivor.record)==xyz[2],
            "point invalidation changed accepted XYZ or field mass");
    }
  }
  std::cout << "PASS: point invalidation evaluated record 1 with two target rows; stable ticks were quiet\n";
}

void independent_removal(ActiveSession &session, field::HostPath path) {
  letter_fixture::Fixture fixture;
  constexpr auto parts=warm::Exposure::Parts, aggregate=warm::Exposure::Aggregate;
  for (const bool fixed : {true,false}) {
    auto recipe=normalize_structural_letters(fixture.base,
        {{1,fixture.ref(fixture.english),parts},{2,fixture.ref(fixture.accented),parts},
         {3,fixture.ref(fixture.french),parts}});
    const auto owner=recipe.owner;
    const auto source=std::make_shared<const ActiveAssembly>(ActiveAssembly::assemble(
        std::move(recipe),owner,false,{}, {}, MembershipBasis::ExposedAndOwning));
    const std::vector<std::uint64_t> live{1,2};
    auto request=viewport::retained_population_submission(source,path,0,aggregate,
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},&live);
    const auto opening = request.capacity.limits()[Budget::OpeningCommands];
    const auto potential = request.capacity.limits()[Budget::Potential];
    if (fixed) {
      request.editable_occurrences=false;
      const std::vector<PreparedRootClone> clones{{10,1},{11,1}};
      const auto restored=viewport::retained_population_submission(source,path,0,aggregate,
          field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),clones,&live);
      const auto hinted=viewport::retained_population_submission(source,path,2,aggregate,
          field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},&live);
      const auto actual=restored.capacity.limits()[Budget::Particles];
      check(actual>request.capacity.limits()[Budget::Particles] &&
            actual<hinted.capacity.limits()[Budget::Particles] &&
            restored.lod_alternative->initial_clones.size()==2,
            "restored planning used the largest template for saved copies");
    } else {
      auto &pose=request.restart.emplace();
      for (const auto &body : request.bindings.bodies) {
        if (body.occurrence.source.entry==3) continue;
        pose.positions.push_back({body.occurrence.source,body.definition,
            request.bindings.layout.at(body.node).units,{0.,0.,0.}});
      }
    }
    const auto submitted=session.submit_prepared(std::move(request),owner);
    if (!submitted.handle)
      throw std::runtime_error(std::string(fixed ? "fixed" : "editable") +
          " zero-slot submission refused (preparation " + std::to_string(int(submitted.preparation_status)) +
          ", publication " + std::to_string(int(submitted.publication.status)) +
          ", budget " + field::budget_name(submitted.failure.budget) +
          ", required " + std::to_string(submitted.failure.required) +
          ", capacity " + std::to_string(submitted.failure.capacity) + ")");
    const auto &handle=*submitted.handle;
    const auto observe=[&] { return viewport::observe(session,owner,handle); };
    if (!fixed)
      check(session.tick_prepared(handle,owner,{}).status==field::TickStatus::Ok,
            "initial point tick failed");
    const auto initial=observe();
    const auto first=occurrence_text({source->study(),{1,{}}});
    const auto second=occurrence_text({source->study(),{2,{}}});
    const auto id=[](const auto &state,std::size_t index) {
      return std::string_view(state.report.prepared.particles.at(index).occurrence.id);
    };
    check(initial.body_records.size()==2 && id(initial,0)==first && id(initial,1)==second,
          "wrong zero-slot starting population");
    const auto opening_used = initial.body_records.size() + initial.comparisons.size() + initial.native_participation_rows;
    if (initial.command_workspace_slots != opening || opening != opening_used)
      throw std::runtime_error("folded definitions enlarged the opening command workspace (backing " +
          std::to_string(initial.command_workspace_slots) + ", planned " + std::to_string(opening) +
          ", used " + std::to_string(opening_used) + ", fields " + std::to_string(initial.comparisons.size()) +
          ", rows " + std::to_string(initial.native_participation_rows) + ")");

    PreparedOccurrenceEdit remove{{source->study(),{1,{}}},false};
    remove.expected_generation=*initial.prepared_generation;
    const auto started = std::chrono::steady_clock::now();
    double edit_sync_ms = 0;
    const auto result = [&] {
      SyncTiming timing(edit_sync_ms);
      return session.edit_prepared(handle,owner,remove);
    }();
    const auto edit_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    const auto after=observe();
    if (fixed) {
      check(result.publication.status==field::UpdateStatus::Unsupported &&
            after.prepared_generation==initial.prepared_generation && after.tick==initial.tick &&
            after.body_records.size()==2 && id(after,0)==first && id(after,1)==second &&
            std::equal(initial.body_records.begin(),initial.body_records.end(),
                       after.body_records.begin(),field::detail::same_handle),
            "fixed population changed after removal refusal");
      PreparedLodEdit exchange{parts,*after.prepared_generation};
      const auto exchange_started = std::chrono::steady_clock::now();
      double exchange_sync_ms = 0;
      const auto changed = [&] {
        SyncTiming timing(exchange_sync_ms);
        return session.lod_prepared(handle,owner,exchange).publication;
      }();
      const auto exchange_ms = std::chrono::duration<double,std::milli>(
          std::chrono::steady_clock::now()-exchange_started).count();
      const auto expanded=observe();
      check(changed.status==field::UpdateStatus::Ok && expanded.report.prepared_exposure==parts &&
            expanded.command_workspace_slots > initial.command_workspace_slots &&
            expanded.reserved_native_bytes > initial.reserved_native_bytes,
            "explicit exchange did not grow command backing for the requested transaction");
      check(session.tick_prepared(handle,owner,{}).status==field::TickStatus::Ok,
            "tick failed after command workspace growth");
      std::cout << "retained_exchange,open_commands=" << initial.command_workspace_slots
                << ",expanded_commands=" << expanded.command_workspace_slots
                << ",open_bytes=" << initial.reserved_native_bytes
                << ",expanded_bytes=" << expanded.reserved_native_bytes
                << ",synchronizations=" << changed.synchronizations
                << ",synchronization_ms=" << exchange_sync_ms
                << ",elapsed_ms=" << exchange_ms << '\n';
      continue;
    }
    check(result.publication.status==field::UpdateStatus::Ok && after.tick==initial.tick &&
          *after.prepared_generation==*initial.prepared_generation+1 &&
          after.body_records.size()==1 && id(after,0)==second &&
          field::detail::same_handle(after.body_records.front(),initial.body_records.back()),
          "zero-slot removal did not preserve the surviving root");
    check(initial.body_records.front().record==0,"point removal needs a hole at record 0");
    const auto survivor = after.body_records.front().record;
    for (std::size_t axis=0; axis<3; ++axis) {
      const auto i = axis * after.report.prepared.capacity + survivor;
      check(after.report.particle_value(i)==initial.report.particle_value(i),
            "single removal changed survivor XYZ");
    }
    const auto contributions = [&](const auto &state) {
      std::map<int,std::uint64_t> rows;
      for (const auto &row : state.report.prepared.participation)
        if (row.occurrence==second) rows.emplace(row.group,row.exact_count);
      return rows;
    };
    check(!contributions(initial).empty() && contributions(initial)==contributions(after),
          "single removal changed survivor exact participation");
    check(after.command_workspace_slots == initial.command_workspace_slots &&
          after.reserved_native_bytes == initial.reserved_native_bytes,
          "single removal reserved backing for a possible whole exchange");
    std::cout << "retained_open_edit,potential=" << potential
              << ",open_bodies=" << initial.body_records.size()
              << ",open_fields=" << initial.comparisons.size()
              << ",open_rows=" << initial.native_participation_rows
              << ",open_commands=" << initial.command_workspace_slots
              << ",open_bytes=" << initial.reserved_native_bytes
              << ",edit_bodies=" << after.body_records.size()
              << ",edit_fields=" << after.comparisons.size()
              << ",edit_rows=" << after.native_participation_rows
              << ",removal_commands=" << 1 + initial.native_participation_rows - after.native_participation_rows +
                   initial.comparisons.size() - after.comparisons.size()
              << ",edit_commands=" << after.command_workspace_slots
              << ",edit_bytes=" << after.reserved_native_bytes
              << ",edit_synchronizations=" << result.publication.synchronizations
              << ",edit_synchronization_ms=" << edit_sync_ms
              << ",edit_ms=" << edit_ms << '\n';
    point_invalidation(session,owner,handle,after);
    const auto stable=observe();

    PreparedOccurrenceEdit insert{{source->study(),{10,{}}},true};
    insert.expected_generation=*stable.prepared_generation;
    insert.clone_from=remove.occurrence;
    insert.insertion_point=field::FrameAnchor{};
    remove.occurrence.source.entry=2;
    remove.expected_generation=*stable.prepared_generation;
    check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Unsupported,
          "last live root removal was allowed");
    check(session.edit_prepared(handle,owner,insert).queued,
          "zero initial reserve prevented admission into prepared backing");
    field::Parameters64 parameters;
    parameters.dt=1e-6;
    const auto tick=session.tick_prepared(handle,owner,parameters);
    const auto advanced=observe();
    check(tick.status==field::TickStatus::Ok && tick.insertion &&
          tick.insertion->status==field::UpdateStatus::Ok && advanced.tick==stable.tick+1 &&
          *advanced.prepared_generation==*stable.prepared_generation+1 &&
          advanced.report.numerical_profile.retained_float() &&
          advanced.body_records.size()==2 && id(advanced,0)==second &&
          id(advanced,1)==occurrence_text(insert.occurrence) &&
          field::detail::same_handle(advanced.body_records.front(),initial.body_records.back()),
          "zero-hint population did not admit the new copy and tick with the survivor");
    check(tick.positions && tick.positions->generation==*stable.prepared_generation &&
          tick.generation==*advanced.prepared_generation,
          "queued insertion did not retain the completed numerical generation");
    const auto delivered = session.position_updates(handle,owner,tick);
    check(delivered.size()==tick.positions->changed+tick.positions->invalid,
          "queued insertion hid completed position rows from the operator");
    for (std::size_t i=0; i<delivered.size(); ++i)
      check(field::detail::same_handle(delivered.at(i).body,stable.body_records.front()),
            "queued insertion delivered a position for a newly admitted body");
  }
  std::cout << "independent_removal,fixed_refusal=1,zero_slots=1,last_root_refusal=1,next_tick=1 PASS\n";
}

void command_growth_limits(const engine::InstanceSettings &settings, field::HostPath path) {
  letter_fixture::Fixture fixture;
  constexpr auto parts=warm::Exposure::Parts, aggregate=warm::Exposure::Aggregate;
  auto recipe=normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),parts},{2,fixture.ref(fixture.accented),parts}});
  const auto owner=recipe.owner;
  const auto source=std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(std::move(recipe),owner,false,{}, {}, MembershipBasis::ExposedAndOwning));
  struct Measurement {
    std::size_t slots{};
    std::uint64_t command_work{}, allocation_work{};
  };
  const auto run = [&](std::uint64_t work, std::size_t fail_bytes,
                       Budget expected, std::uint64_t expected_required) -> Measurement {
    auto request=viewport::retained_population_submission(source,path,0,aggregate,
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
    request.opening_extent.reset();  // Exercise command-only growth on the installed binding.
    const auto byte_limit=request.resources->budget().bytes;
    auto resources=std::make_shared<ReservationDomain>(ReservationBudget{byte_limit,work});
    request.resources=resources;
    ActiveSession session(settings);
    const auto submitted=session.submit_prepared(std::move(request),owner);
    check(submitted.handle.has_value(),"command budget control failed to open");
    const auto &handle=*submitted.handle;
    const auto observe=[&] { return viewport::observe(session,owner,handle); };
    const auto before=observe();
    const auto opened_work=resources->result().charged_work;
    PreparedLodEdit edit{parts,*before.prepared_generation};
    refused_allocation_bytes=fail_bytes;
    const auto updated=session.lod_prepared(handle,owner,edit).publication;
    const auto injection_remaining=refused_allocation_bytes;
    refused_allocation_bytes=0;
    check(!injection_remaining,"allocator fault did not reach the requested byte count");
    const auto after=observe();
    if (expected==Budget::Count) {
      check(updated.status==field::UpdateStatus::Ok &&
            after.report.prepared_exposure==parts &&
            after.command_workspace_slots > before.command_workspace_slots,
            "exact command transaction refused");
      return {after.command_workspace_slots,
              opened_work+after.command_workspace_slots*sizeof(field::UpdateCommand),
              resources->result().charged_work};
    }

    const auto &failure=updated.failure;
    check(updated.status==field::UpdateStatus::CapacityExhausted && failure.budget==expected &&
          failure.required==expected_required && failure.allocation &&
          std::string_view(failure.allocation)==(fail_bytes ? "prepared-update-resolved-handles" : "retained-edit-commands") &&
          (fail_bytes ? !failure.capacity_known : failure.capacity_known && failure.capacity==work),
          "command allocation refusal did not identify its resource and required amount");
    check(after.prepared_generation==before.prepared_generation && after.tick==before.tick &&
          after.report.prepared_exposure==aggregate &&
          after.command_workspace_slots==before.command_workspace_slots &&
          after.report.particles==before.report.particles && after.report.groups==before.report.groups &&
          std::equal(before.body_records.begin(),before.body_records.end(),
                     after.body_records.begin(),after.body_records.end(),field::detail::same_handle),
          "command allocation refusal changed the installed execution");
    PreparedOccurrenceEdit remove{{source->study(),{1,{}}},false};
    remove.expected_generation=*after.prepared_generation;
    check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Ok,
          "smaller edit could not reuse the live execution after command refusal");
    const auto edited=observe();
    check(edited.body_records.size()==1 &&
          field::detail::same_handle(edited.body_records.front(),before.body_records.back()) &&
          session.tick_prepared(handle,owner,{}).status==field::TickStatus::Ok,
          "smaller retry lost the surviving claim or could not tick");
    return {};
  };
  const auto exact=run(UINT64_MAX,0,Budget::Count,0);
  run(exact.allocation_work,0,Budget::Count,0);
  run(exact.command_work-1,0,Budget::OwnerAllocationWork,exact.command_work);
  const auto resolved_bytes=exact.slots*sizeof(engine::RecordHandle);
  run(UINT64_MAX,resolved_bytes,Budget::HostAllocationBytes,resolved_bytes);
  std::cout << "command_growth_limits,commands=" << exact.slots
            << ",owner_command_work_limit=" << exact.command_work
            << ",owner_edit_work_limit=" << exact.allocation_work
            << ",allocator_requested=" << resolved_bytes << ",allocator_capacity=unknown,smaller_retry=1 PASS\n";
}

void retained_binding_growth(const engine::InstanceSettings &settings, field::HostPath path) {
  letter_fixture::Fixture fixture;
  constexpr auto aggregate = warm::Exposure::Aggregate;
  auto recipe = normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),aggregate}, {2,fixture.ref(fixture.english),aggregate}});
  const auto owner = recipe.owner;
  const auto source = std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(std::move(recipe),owner,false,{}, {},MembershipBasis::ExposedAndOwning));
  auto request = viewport::retained_population_submission(source,path,0,std::nullopt,
      field::PreparedMotion::DirectTarget,field::NumericalProfile::retained());
  auto limits = request.capacity.limits();
  limits[Budget::Potential] = 1 << 22;
  limits[Budget::Batch] = 3;
  const auto capacity = [&](const auto &shape) {
    return field::PreparedCapacity(shape,field::NumericalProfile::retained(),
        field::PreparedHierarchyMode::IndependentFields,field::PreparedMotion::DirectTarget,true);
  };
  request.capacity = capacity(limits);
  ActiveSession session(settings);
  const auto submitted = session.submit_prepared(std::move(request),owner);
  if (!submitted.handle)
    throw std::runtime_error("retained growth fixture refused opening (preparation " +
        std::to_string(int(submitted.preparation_status)) + ", publication " +
        std::to_string(int(submitted.publication.status)) + ", budget " +
        field::budget_name(submitted.failure.budget) + ")");
  field::Harness *installed = nullptr;
  tick_harness = &installed;
  const auto initial = session.tick_prepared(*submitted.handle,owner,{});
  tick_harness = nullptr;
  check(initial.status == field::TickStatus::Ok && installed && initial.positions && initial.positions->changed,
        "retained growth fixture did not publish changed positions");
  std::vector<field::TickPositionUpdate> completed;
  const auto first_output = installed->position_updates(initial);
  for (std::size_t i=0; i<first_output.size(); ++i) completed.push_back(first_output.at(i));
  check(completed.size()==initial.positions->changed+initial.positions->invalid,
        "initial position result row count disagrees with its tick");
  const auto verify_completed = [&](const field::Harness &h, const field::TickResult &tick) {
    const auto output = h.position_updates(tick);
    check(output.size()==completed.size(),"retained growth lost completed position rows");
    for (std::size_t i=0; i<output.size(); ++i) {
      const auto row = output.at(i);
      const auto &before = completed[i];
      check(field::detail::same_handle(row.body,before.body) &&
            row.xyz.has_value()==before.xyz.has_value() &&
            (!row.xyz || std::memcmp(row.xyz->data(),before.xyz->data(),3*sizeof(float))==0),
            "retained growth changed a completed position identity or XYZ");
    }
  };

  limits[Budget::Particles] += 3;
  limits[Budget::Fields] += 4;
  limits[Budget::Participation] += 7;
  limits[Budget::CascadeNodes] = limits[Budget::Fields];
  limits[Budget::CascadeReferences] = limits[Budget::CascadeCoverage] =
      limits[Budget::LiveResponses] = limits[Budget::Participation];
  limits[Budget::References] = limits[Budget::Particles] + 3*limits[Budget::Fields] +
      8*limits[Budget::Participation];
  limits[Budget::TickWork] = INT64_MAX;
  const auto formula = [](const field::PreparedCapacity &c) {
    return field::detail::PreparedStorage::required_scratch(c.limits(),false,c.profile(),
        c.hierarchy_mode(),c.motion(),c.owned_positions());
  };
  const auto measured = [](const field::detail::PreparedStorage &s) {
    std::optional<std::size_t> tick, placement;
    for (const auto &entry : s.manifest) {
      if (std::string_view(entry.name)=="tick-native-metadata-measured") tick = entry.bytes;
      if (std::string_view(entry.name)=="placement-native-metadata-measured") placement = entry.bytes;
    }
    check(tick && placement,"growth fixture requires both native charge entries");
    return *tick+*placement;
  };
  const auto &installed_storage = installed->prepared_storage();
  const auto installed_formula = formula(installed_storage.capacity);
  const auto installed_measured = measured(installed_storage);
  const auto staged_formula = formula(capacity(limits));
  auto staged = field::testing::TickExecutionAccess::prepare_growth(*installed,capacity(limits));
  const auto staged_measured = measured(staged->prepared_storage());
  staged.reset();
  const auto combined = installed_formula+staged_formula+installed_measured+staged_measured;
  auto too_small = limits;
  too_small[Budget::ScratchBytes] = combined-1;
  check(too_small[Budget::ScratchBytes]>=installed_formula+installed_measured+staged_formula &&
        too_small[Budget::ScratchBytes]>=staged_formula+staged_measured,
        "short overlap budget must admit each binding and pass the preflight estimate");
  bool refused = false;
  try {
    field::testing::TickExecutionAccess::prepare_growth(*installed,capacity(too_small));
  } catch (const field::CapacityError &error) {
    const auto &failure = error.failure;
    refused = failure.budget == Budget::ScratchBytes && failure.required == combined &&
        failure.capacity == too_small[Budget::ScratchBytes] && failure.allocation &&
        std::string_view(failure.allocation) == "retained-growth-overlap";
  }
  check(refused && installed->ready() && installed->prepared_storage().generation == initial.generation &&
        installed->prepared_storage().completed_ticks == initial.completed_ticks,
        "retained growth overlap refusal changed the installed execution");

  verify_completed(*installed,initial);
  limits[Budget::ScratchBytes] = combined;
  staged = field::testing::TickExecutionAccess::prepare_growth(*installed,capacity(limits));
  verify_completed(*staged,initial);
  const auto compare = [&] {
    installed->inspect_prepared();
    staged->inspect_prepared();
    const auto &old = installed->prepared_storage();
    const auto &next = staged->prepared_storage();
    check(old.generation == next.generation && old.completed_ticks == next.completed_ticks &&
          old.inspection_counts == next.inspection_counts &&
          old.particles.context() == next.particles.context() && old.fields.context() == next.fields.context() &&
          old.particles.generation() == next.particles.generation() && old.fields.generation() == next.fields.generation(),
          "retained growth changed activity, claims or completed tick provenance");
    const auto compare_prefix = [&](const auto &a, const auto &b, std::size_t columns) {
      auto old_stride = a.size()/columns, stride = b.size()/columns;
      for (std::size_t column = 0; column < columns; ++column)
        check(std::equal(a.begin()+column*old_stride,a.begin()+(column+1)*old_stride,b.begin()+column*stride),
              "retained growth changed a stored numerical lane");
    };
    compare_prefix(installed->particle_data,staged->particle_data,field::kPositionComponents);
    compare_prefix(installed->group_data,staged->group_data,field::kGroupFieldCount);
    compare_prefix(old.inspection_state,next.inspection_state,2);
    const auto verify_activity = [&](std::size_t count, std::size_t offset, std::size_t new_offset) {
      check(std::equal(old.inspection_flags.begin()+offset,old.inspection_flags.begin()+offset+count,
                       next.inspection_flags.begin()+new_offset),
            "retained growth changed a native activity bit");
    };
    verify_activity(installed->particle_capacity(),0,0);
    verify_activity(installed->field_capacity(),installed->particle_capacity(),staged->particle_capacity());
    check(std::equal(old.particle_headers.begin(),old.particle_headers.end(),
                     next.particle_headers.begin(),field::detail::same_handle) &&
          std::equal(old.field_headers.begin(),old.field_headers.end(),
                     next.field_headers.begin(),field::detail::same_handle) &&
          std::equal(old.source_masses.begin(),old.source_masses.end(),next.source_masses.begin()) &&
          std::equal(old.source_counts.begin(),old.source_counts.begin()+old.live.edges,next.source_counts.begin()),
          "retained growth changed a handle or exact source weight");
    const auto &prior = installed->inspect_live_responses(UINT64_MAX);
    const auto &after = staged->inspect_live_responses(UINT64_MAX);
    check(prior.status == field::CascadeStatus::Ok && after.status == field::CascadeStatus::Ok &&
          prior.responses && prior.responses == after.responses,
          "retained growth changed the response inventory");
    for (std::size_t lane=0; lane<2; ++lane)
      check(std::equal(prior.fractions.begin()+lane*prior.capacity,
                       prior.fractions.begin()+lane*prior.capacity+prior.responses,
                       after.fractions.begin()+lane*after.capacity),
            "retained growth changed exact response fractions");
  };
  compare();
  // The ordinary generated admission can now claim a third body while the
  // original binding stays at two. Use the same exact contribution pattern.
  const auto &old = installed->prepared_storage();
  const auto &hierarchy = installed->inspect_live_hierarchy();
  std::vector<field::UpdateCommand> commands(1);
  const auto incoming_mass = old.source_masses[old.edges.front().first.record];
  commands.front().operation = field::UpdateOp::DefineParticle;
  commands.front().address = 4096;
  commands.front().exact_mass = incoming_mass;
  std::vector<field::LiveRefreshNode> nodes;
  std::vector<field::LiveRefreshContribution> contributions;
  for (std::size_t i=0; i<hierarchy.node_count; ++i) {
    auto &node = nodes.emplace_back();
    static_cast<field::CascadeNode &>(node) = hierarchy.nodes[hierarchy.order[i]];
    node.cohort_begin = contributions.size();
    const auto command = commands.size();
    for (std::size_t row=0; row<old.live.edges; ++row) {
      const auto &edge = old.edges[row];
      if (!field::detail::same_handle(edge.second,node.field)) continue;
      contributions.push_back({field::UpdateRef::existing(edge.first),{old.generation,row,edge.ordinal},-1});
      if (commands.size()!=command) continue;
      auto &add = commands.emplace_back();
      add.operation = field::UpdateOp::InsertParticipation;
      add.first = field::UpdateRef::pending(0);
      add.second = field::UpdateRef::existing(node.field);
      add.position = old.live.edges + command - 1;
      add.ordinal = edge.ordinal;
      add.share = edge.share;
      add.exact_count = old.source_counts[row];
    }
    check(commands.size()==command+1,"growth fixture field has no exact source cohort");
    contributions.push_back({field::UpdateRef::pending(0),{},int(command)});
    node.cohort_count = contributions.size()-node.cohort_begin;
  }
  const field::LiveRefreshSpec refresh{nodes.data(),nodes.size(),nullptr,0,contributions.data(),contributions.size()};
  const field::PlacementIntrinsic incoming{0,0,double(incoming_mass),0,{1,1,true}};
  const auto short_edit = field::testing::TickExecutionAccess::admit_point(*installed,commands,incoming,refresh);
  check(short_edit.status==field::UpdateStatus::CapacityExhausted && short_edit.failure.budget==Budget::Particles &&
        short_edit.failure.required==3 && short_edit.failure.capacity==2,
        "third body did not require more physical claims");
  const auto edit = field::testing::TickExecutionAccess::admit_point(*staged,commands,incoming,refresh);
  if (edit.status!=field::UpdateStatus::Ok)
    throw std::runtime_error("grown edit failed (publication " + std::to_string(int(edit.status)) +
        ", budget " + field::budget_name(edit.failure.budget) +
        ", required " + std::to_string(edit.failure.required) + ", capacity " + std::to_string(edit.failure.capacity) + ")");
  staged->inspect_prepared();
  const auto &grown = staged->prepared_storage();
  check(std::equal(old.particle_headers.begin(),old.particle_headers.end(),
                   grown.particle_headers.begin(),field::detail::same_handle) &&
        std::equal(old.source_counts.begin(),old.source_counts.begin()+old.live.edges,grown.source_counts.begin()),
        "grown admission changed a surviving claim or exact contribution");
  for (int axis=0; axis<field::kPositionComponents; ++axis)
    for (const auto &body : old.particle_headers)
      check(installed->particle(axis,body.record)==staged->particle(axis,body.record),
            "grown admission changed surviving XYZ before the tick");
  // A queued insertion advances the delivered tick's generation after the
  // numerical phase. The position payload still belongs to that earlier phase.
  auto delivered = initial;
  delivered.insertion = edit;
  delivered.generation = edit.generation;
  verify_completed(*staged,delivered);
  const auto edited_tick = staged->tick_prepared(edit.generation,{});
  check(edit.claims.sampled && edit.claims.particles_before==2 && edit.claims.particles_after==3 &&
        staged->present_particles()==3 && installed->present_particles()==2 &&
        installed->prepared_storage().generation==initial.generation &&
        edited_tick.status==field::TickStatus::Ok && edited_tick.completed_ticks==initial.completed_ticks+1 &&
        staged->demand().particles_evaluated==3,
        "grown edit failed to publish a new claim on the staged binding");
  const auto installed_tick = session.tick_prepared(*submitted.handle,owner,{});
  check(installed_tick.status==field::TickStatus::Ok && installed_tick.completed_ticks==initial.completed_ticks+1,
        "installed execution could not tick after the refused overlap");
  const auto typed = [](const auto &storage) {
    const auto layout = field::detail::PreparedStorage::workspace_layout(storage.capacity.limits(),
        storage.capacity.profile(),storage.capacity.hierarchy_mode(),storage.capacity.motion(),
        storage.capacity.owned_positions());
    return std::accumulate(layout.begin(),layout.end(),std::uint64_t{},
                           [](auto bytes,const auto &entry) { return bytes+entry.bytes; });
  };
  const auto old_bytes = typed(installed->prepared_storage());
  const auto new_bytes = typed(staged->prepared_storage());
  std::cout << "retained_binding_growth,potential=" << limits[Budget::Potential]
            << ",opening_bodies=" << installed->particle_capacity() << ",grown_bodies=" << staged->particle_capacity()
            << ",opening_fields=" << installed->field_capacity() << ",grown_fields=" << staged->field_capacity()
            << ",opening_rows=" << installed->participation_capacity() << ",grown_rows=" << staged->participation_capacity()
            << ",opening_typed=" << old_bytes << ",staged_typed_peak=" << old_bytes+new_bytes
            << ",scratch_formula_pair=" << installed_formula+staged_formula
            << ",installed_measured=" << installed_measured << ",staged_measured=" << staged_measured
            << ",scratch_required=" << combined << ",scratch_refused=" << too_small[Budget::ScratchBytes]
            << ",completed_positions=" << completed.size() << ",positions_after_insertion=" << completed.size()
            << ",edit_bodies=" << staged->present_particles() << ",next_tick=" << edited_tick.completed_ticks
            << ",evaluated=" << staged->demand().particles_evaluated << " PASS\n";
}

void retained_owner_growth(const engine::InstanceSettings &settings, field::HostPath path) {
  letter_fixture::Fixture fixture;
  constexpr auto aggregate = warm::Exposure::Aggregate;
  constexpr auto parts = warm::Exposure::Parts;
  auto recipe = normalize_structural_letters(fixture.base,
      {{1,fixture.ref(fixture.english),parts}, {2,fixture.ref(fixture.english),parts},
       {3,fixture.ref(fixture.accented),parts}});
  const auto owner = recipe.owner;
  const auto source = std::make_shared<const ActiveAssembly>(
      ActiveAssembly::assemble(std::move(recipe),owner,false,{}, {},MembershipBasis::ExposedAndOwning));
  {
    ActiveSession session(settings);
    const std::vector<std::uint64_t> exposed{1};
    auto request = viewport::retained_population_submission(source,path,0,aggregate,
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},&exposed);
    check(request.opening_extent && request.opening_extent->particles==1 &&
          request.capacity.limits()[Budget::Particles]>1,
          "single-root opening did not retain a larger declared catalogue");
    const auto submitted=session.submit_prepared(std::move(request),owner);
    check(submitted.handle.has_value(),"single-particle retained opening was refused");
    const auto state=viewport::observe(session,owner,*submitted.handle);
    check(state.tick==0 && state.report.prepared.capacity==1 && state.body_records.size()==1 &&
          state.comparisons.size()==2 && state.native_participation_rows==2 &&
          session.prepared_source(*submitted.handle,owner).shared_recipe().selections.size()==3,
          "single-particle opening changed the selected exposure or the declared catalogue");
    std::cout << "retained_single_particle_opening,bodies=1,fields=2,rows=2,catalogue=3 PASS\n";
  }
  const auto exact = [](const auto &state) {
    std::map<std::pair<std::string,int>,std::uint64_t> result;
    for (const auto &row : state.report.prepared.participation)
      result.emplace(std::pair{row.occurrence,row.group},row.exact_count);
    return result;
  };
  const auto check_allocation = [](const field::UpdateResult &result) {
    const auto &failure=result.failure;
    check(!refuse_growth_allocation && result.status==field::UpdateStatus::CapacityExhausted &&
          failure.budget==Budget::HostAllocationBytes && failure.allocation &&
          std::string_view(failure.allocation)=="participation-headers" &&
          failure.required_known && failure.required>0 && !failure.capacity_known,
          "staged host allocation failure did not retain the exact allocation");
  };
  enum class Case { Growth, Spare, ScratchRefusal, InsertionAllocation, ExchangeAllocation };
  std::uint64_t exact_hierarchy_work = 0;
  for (const auto test : {Case::Growth,Case::Spare,Case::ScratchRefusal,
                          Case::InsertionAllocation,Case::ExchangeAllocation}) {
    const bool exchange=test==Case::ExchangeAllocation;
    const std::vector<std::uint64_t> exposed=exchange ? std::vector<std::uint64_t>{1,2,3}
                                                     : std::vector<std::uint64_t>{1,2};
    ActiveSession session(settings);
    auto request = viewport::retained_population_submission(source,path,0,aggregate,
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(),{},&exposed);
    check(request.opening_extent && request.opening_extent->particles==exposed.size() &&
          (exchange || (request.opening_extent->fields==2 && request.opening_extent->participation==4 &&
                        request.capacity.limits()[Budget::Particles]>2)),
          "retained planner did not separate the opening exposure from the catalogue");
    if (test==Case::Spare) request.opening_extent=PreparedResidentExtent{3,2,6};
    if (test==Case::ScratchRefusal) {
      auto limits = request.capacity.limits();
      limits[Budget::ScratchBytes] = 32*1024*1024;  // One bound execution fits this fixture.
      request.capacity = field::PreparedCapacity(limits,request.capacity.profile(),
          request.capacity.hierarchy_mode(),request.capacity.motion());
    }
    const auto resources=request.resources;
    auto &pose = request.restart.emplace();
    for (const auto &body : request.bindings.bodies) {
      if (!exchange && body.occurrence.source.entry==3) continue;
      const auto x=double(body.occurrence.source.entry-1);
      pose.positions.push_back({body.occurrence.source,body.definition,
          request.bindings.layout.at(body.node).units,{2*x,4*x,-2*x}});
    }
    const auto submitted = session.submit_prepared(std::move(request),owner);
    if (!submitted.handle)
      throw std::runtime_error("exposure-sized owner fixture refused opening (preparation " +
          std::to_string(int(submitted.preparation_status)) + ", publication " +
          std::to_string(int(submitted.publication.status)) + ", budget " +
          field::budget_name(submitted.failure.budget) + ")");
    const auto &handle = *submitted.handle;
    const auto observe = [&] { return viewport::observe(session,owner,handle); };
    const auto before = observe();
    if (exchange) {
      PreparedLodEdit edit{parts,*before.prepared_generation};
      refuse_growth_allocation=true;
      const auto refused=session.lod_prepared(handle,owner,edit);
      check_allocation(refused.publication);
      const auto after=observe();
      check(after.tick==before.tick && after.prepared_generation==before.prepared_generation &&
            after.report.prepared_exposure==before.report.prepared_exposure &&
            std::equal(before.body_records.begin(),before.body_records.end(),
                       after.body_records.begin(),after.body_records.end(),field::detail::same_handle) &&
            exact(after)==exact(before),"failed detached allocation changed the installed exposure");
      PreparedOccurrenceEdit remove{{source->study(),{3,{}}},false};
      remove.expected_generation=*after.prepared_generation;
      check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Ok &&
            session.tick_prepared(handle,owner,{}).status==field::TickStatus::Ok,
            "smaller edit failed after refusing an exposure exchange");
      std::cout << "retained_exchange_allocation_refusal,required=" << refused.publication.failure.required
                << ",smaller_retry=1 PASS\n";
      continue;
    }
    check(before.report.prepared.capacity==(test==Case::Spare ? 3 : 2) && before.native_participation_rows==4,
          "operator opened with backing for the folded branch");
    const auto opening_host=resources->result().live_bytes;

    PreparedOccurrenceEdit insert{{source->study(),{4,{}}},true};
    insert.expected_generation = *before.prepared_generation;
    insert.clone_from = OccurrenceKey{source->study(),{1,{}}};
    insert.insertion_point = field::FrameAnchor{10,0,0};
    if (test==Case::Growth) {
      for (const auto &[bytes,name] : {std::pair{3*sizeof(detail::AdmissionOccurrenceCommand),
                                               "retained-candidate-occurrences"},
                                      std::pair{6*sizeof(field::LiveRefreshContribution),
                                               "retained-candidate-contributions"}}) {
        refused_allocation_bytes=bytes;
        const auto refused=session.edit_prepared(handle,owner,insert);
        const auto &failure=refused.publication.failure;
        const auto unchanged=observe();
        check(!refused_allocation_bytes && !refused.queued &&
              refused.publication.status==field::UpdateStatus::CapacityExhausted &&
              failure.budget==Budget::HostAllocationBytes && failure.required==bytes &&
              failure.allocation && std::string_view(failure.allocation)==name &&
              unchanged.tick==before.tick && unchanged.prepared_generation==before.prepared_generation &&
              exact(unchanged)==exact(before) && resources->result().live_bytes==opening_host,
              "candidate allocation refusal left scratch or changed the installed execution");
      }
    }
    insert.placement_work=0;
    const auto rejected=session.edit_prepared(handle,owner,insert);
    const auto preserved=observe();
    const auto &failure=rejected.publication.failure;
    check(!rejected.queued && rejected.publication.status==field::UpdateStatus::CapacityExhausted &&
          failure.budget==Budget::PlacementWork && failure.required==11 && failure.capacity==0 &&
          preserved.tick==before.tick && preserved.prepared_generation==before.prepared_generation &&
          exact(preserved)==exact(before),"invalid placement request occupied the pending slot");
    insert.placement_work=UINT64_MAX;
    insert.hierarchy_work=0;
    const auto hierarchy_rejected=session.edit_prepared(handle,owner,insert);
    check(!hierarchy_rejected.queued && hierarchy_rejected.publication.status==field::UpdateStatus::CapacityExhausted &&
          hierarchy_rejected.publication.failure.budget==Budget::CascadeWork &&
          hierarchy_rejected.publication.failure.capacity==0,"invalid hierarchy work occupied the pending slot");
    const auto check_work_refusal = [&](const PreparedOccurrenceEditResult &refused, std::uint64_t budget) {
      const auto &work=refused.publication.failure;
      const auto unchanged=observe();
      check(!refused.queued && refused.publication.status==field::UpdateStatus::CapacityExhausted &&
            work.budget==Budget::CascadeWork && work.capacity==budget && work.required>budget &&
            unchanged.tick==before.tick && unchanged.prepared_generation==before.prepared_generation &&
            exact(unchanged)==exact(before) &&
            std::equal(before.body_records.begin(),before.body_records.end(),
                       unchanged.body_records.begin(),unchanged.body_records.end(),field::detail::same_handle),
            "positive hierarchy budget queued an insertion that could never publish");
      return work.required;
    };
    std::uint64_t next_work = 0;
    if (test==Case::Growth || test==Case::Spare) {
      // The previous 1,971-unit estimate omits work on the candidate ledger.
      for (const auto budget : {1740u,1772u,1900u,1971u,2016u}) {
        insert.hierarchy_work=budget;
        const auto refused=session.edit_prepared(handle,owner,insert);
        next_work=check_work_refusal(refused,budget);
        std::cout << "retained_insertion_hierarchy_preflight,spare=" << (test==Case::Spare)
                  << ",required=" << next_work << ",capacity=" << budget << " PASS\n";
      }
    }
    // Walk the charge boundaries on the proposed extent. Require the same
    // threshold with pre-existing spare backing, then publish at equality.
    if (test==Case::Growth || test==Case::Spare) {
      insert.hierarchy_work=(test==Case::Growth ? next_work : exact_hierarchy_work)-1;
      next_work=check_work_refusal(session.edit_prepared(handle,owner,insert),insert.hierarchy_work);
    }
    insert.hierarchy_work=next_work ? next_work : UINT64_MAX;
    refuse_growth_allocation=test==Case::InsertionAllocation;
    auto queued=session.edit_prepared(handle,owner,insert);
    if (test==Case::Growth)
      while (!queued.queued) {
        insert.hierarchy_work=check_work_refusal(queued,insert.hierarchy_work);
        queued=session.edit_prepared(handle,owner,insert);
      }
    check(queued.queued && refuse_growth_allocation==(test==Case::InsertionAllocation),
          "owner did not queue the request before constructing a replacement");
    const auto queued_host=resources->result().live_bytes;
    if (test==Case::Growth) exact_hierarchy_work=insert.hierarchy_work;
    if (test==Case::Growth || test==Case::Spare) {
      check(queued.publication.structural_visits==exact_hierarchy_work &&
            !queued.publication.upload_bytes && !queued.publication.readback_bytes &&
            !queued.publication.synchronizations,"queue preflight used a different work boundary or native binding");
      std::cout << "retained_insertion_preflight,spare=" << (test==Case::Spare)
                << ",placement_required=11,placement_capacity=0,hierarchy_work=" << exact_hierarchy_work
                << ",same_tick_retry=1 PASS\n";
    }
    const auto first = session.tick_prepared(handle,owner,{});
    check(first.status==field::TickStatus::Ok && first.completed_ticks==1 && first.positions &&
          first.positions->changed==2 && first.insertion,
          "growth interfered with the completed numerical tick");
    const auto delivered = session.position_updates(handle,owner,first);
    check(delivered.size()==2,"queued growth lost completed position rows");
    for (std::size_t i=0; i<delivered.size(); ++i) {
      const auto row=delivered.at(i);
      check(row.xyz==std::optional{std::array{1.f,2.f,-1.f}} &&
            std::any_of(before.body_records.begin(),before.body_records.end(),[&](const auto &body) {
              return field::detail::same_handle(body,row.body);
            }),"queued growth delivered a changed position for the wrong claim");
    }
    const auto after = observe();
    if (test==Case::Growth)
      check(queued_host>resources->result().live_bytes &&
            resources->result().live_bytes>opening_host,
            "publication retained candidate scratch or lost the new occurrence rows");
    check(std::equal(before.body_records.begin(),before.body_records.end(),after.body_records.begin(),
                     field::detail::same_handle),"growth changed a surviving native claim");
    const auto original = exact(before), current = exact(after);
    for (const auto &[key,count] : original)
      check(current.at(key)==count,"queued growth changed a surviving exact contribution");
    if (test==Case::ScratchRefusal || test==Case::InsertionAllocation) {
      const auto &refusal = first.insertion->failure;
      if (test==Case::InsertionAllocation) {
        check_allocation(*first.insertion);
        check(refusal.required==6*sizeof(field::detail::RelationshipHeader),
              "insertion allocation refusal reported the wrong byte count");
      } else
        check(first.insertion->status==field::UpdateStatus::CapacityExhausted &&
              refusal.budget==Budget::ScratchBytes && refusal.allocation &&
              std::string_view(refusal.allocation)=="retained-growth-overlap",
              "staged workspace overlap did not report its scratch budget");
      check(after.prepared_generation==before.prepared_generation && after.report.prepared.capacity==2 &&
            after.body_records.size()==2 && current==original,
            "refused growth replaced the installed binding");
      PreparedOccurrenceEdit remove{{source->study(),{1,{}}},false};
      remove.expected_generation=*after.prepared_generation;
      check(session.edit_prepared(handle,owner,remove).publication.status==field::UpdateStatus::Ok,
            "smaller retained edit failed after growth refusal");
      insert.expected_generation=*observe().prepared_generation;
      check(session.edit_prepared(handle,owner,insert).queued,"smaller insertion did not queue after refusal");
      const auto retry=session.tick_prepared(handle,owner,{});
      check(retry.status==field::TickStatus::Ok && retry.insertion &&
            retry.insertion->status==field::UpdateStatus::Ok && observe().body_records.size()==2,
            "smaller insertion failed on the surviving binding");
      std::cout << "retained_owner_growth_refusal,budget=" << field::budget_name(refusal.budget)
                << ",required=" << refusal.required << ",smaller_retry=1 PASS\n";
    } else {
      check(first.insertion->status==field::UpdateStatus::Ok &&
            *after.prepared_generation==*before.prepared_generation+1 && after.report.prepared.capacity==3 &&
            after.body_records.size()==3 && after.native_participation_rows==6,
            "the owner did not publish the exact grown resident extent");
      const auto next=session.tick_prepared(handle,owner,{});
      check(next.status==field::TickStatus::Ok && observe().report.demand.particles_evaluated==3,
            "the tick after insertion did not use the grown binding");
      std::cout << "retained_owner_growth,opening_bodies=2,opening_fields=2,opening_rows=4,edit_bodies=3,edit_rows=6"
                << ",opening_manifest=" << before.reserved_native_bytes << ",edit_manifest=" << after.reserved_native_bytes
                << ",delivered_positions=2,next_tick_evaluated=3 PASS\n";
      if (test==Case::Growth) {
        PreparedOccurrenceEdit folded{{source->study(),{3,{}}},true};
        folded.expected_generation=*after.prepared_generation;
        folded.insertion_point=field::FrameAnchor{20,0,0};
        const auto field_growth=session.edit_prepared(handle,owner,folded);
        check(field_growth.queued && !field_growth.publication.upload_bytes,
              "opening the folded root did not pass detached source preflight");
        const auto published=session.tick_prepared(handle,owner,{});
        const auto with_folded=observe();
        check(published.status==field::TickStatus::Ok && published.insertion &&
              published.insertion->status==field::UpdateStatus::Ok &&
              with_folded.body_records.size()==4 && with_folded.comparisons.size()>after.comparisons.size(),
              "detached preflight failed to grow the field ledger extent");
        std::cout << "retained_insertion_field_growth,fields_before=" << after.comparisons.size()
                  << ",fields_after=" << with_folded.comparisons.size() << " PASS\n";
      }
    }
  }
}
}
int main(int argc, char **argv) {
  try {
    const bool removal_only=argc==4 && std::string_view(argv[3])=="--independent-removal";
    const bool exchange_only=argc==4 && std::string_view(argv[3])=="--independent-exchange";
    const bool growth_only=argc==4 && std::string_view(argv[3])=="--retained-binding-growth";
    if (argc!=3 && !removal_only && !exchange_only && !growth_only) throw std::runtime_error("workers and path required");
    const auto workers = std::stoi(argv[1]);
    const auto path = std::string(argv[2]) == "direct" ? field::HostPath::CpuDirect : field::HostPath::BulkCopy;
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = workers;
    if (growth_only) {
      retained_binding_growth(settings,path);
      retained_owner_growth(settings,path);
      return 0;
    }
    if (removal_only) {
      {
        ActiveSession session(settings);
        independent_removal(session,path);
      }
      command_growth_limits(settings,path);
      return 0;
    }
    if (exchange_only) {
      ActiveSession session(settings);
      independent_exchange(session,path,field::PreparedMotion::ForceVelocity);
      independent_exchange(session,path,field::PreparedMotion::DirectTarget);
      return 0;
    }
    Input input; plan_checks(input);
    native_check(input,workers,path);
    ActiveSession session(settings);
    independent_fields(session,path,warm::Exposure::Aggregate);
    independent_fields(session,path,warm::Exposure::Parts);
    parts_insertion(session,path,true);
    parts_insertion(session,path,false);
    independent_exchange(session,path,field::PreparedMotion::ForceVelocity);
    independent_exchange(session,path,field::PreparedMotion::DirectTarget);
    return 0;
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
