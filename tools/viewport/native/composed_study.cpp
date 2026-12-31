#include "assembly/composed_snode.h"
#include "capture_options.h"
#include "engine/device.h"
#include "live_restart.h"
#include <sstream>
#include <cstdlib>

namespace viewport {
namespace {
using Selection=warm::RecipeTable<warm::Selection>;
using Active=assembly::ActiveAssembly;
using Frame=assembly::ComposedFrame;

warm::Selection &entry(Selection &uses,std::uint64_t id) {
  for (auto &s:uses) if (s.entry==id) return s;
  throw UsageError("unknown composed entry");
}

// The V5 codec checks the manifest, revisions, path bindings and XYZ.
// No submission or placement is constructed by the decoder.
assembly::ComposedPose decode(const Active &source,const RetainedRestart &saved,Selection &uses) {
  auto &b=source.shared_recipe();
  if (!saved.composed() || saved.study!=source.study() || saved.packed->wide ||
      saved.catalogue.selection!=b.ref.selection || saved.catalogue.revision!=b.ref.revision ||
      saved.packed->space.size()!=b.nodes.size())
    throw UsageError("expected this study's exact FP32 composed V5");
  auto state=prepare_retained_restart(saved,b);
  if (state.frame!=field::FrameAnchor{}) throw UsageError("unsupported V5 frame");
  for (std::size_t i=0;i<b.nodes.size();++i) {
    auto &s=saved.packed->space[i];
    if (s.node.parent!=b.nodes[i].parent || s.node.role!=assembly::ScaleRole(b.nodes[i].role) ||
        s.units!=b.nodes[i].units.value()) throw UsageError("V5 node mismatch");
  }
  for (auto &s:uses) s={s.entry,warm::Exposure::Aggregate,{}};
  std::map<warm::OccurrenceId,int> nodes;
  for (auto &o:b.structural_occurrences) nodes.emplace(o.id,o.node);
  for (auto &row:*saved.packed->disclosed) {
    if (!nodes.count(row.id) || nodes.at(row.id)!=int(row.node)) throw UsageError("V5 disclosure mismatch");
    auto &s=entry(uses,row.id.entry);
    s.exposure=warm::Exposure::Parts;
    s.parts.push_back(row.id);
  }
  assembly::ComposedPose result;
  for (auto &p:state.positions) {
    auto &x=p.position;
    if (!nodes.count(p.occurrence) || p.units!=b.nodes.at(nodes.at(p.occurrence)).units ||
        !result.emplace(p.occurrence,std::array<float,3>{float(x[0]),float(x[1]),float(x[2])}).second)
      throw UsageError("V5 position mismatch");
  }
  return result;
}

// Detached values for the existing snapshot and V5 writers. Report slots
// preserve native path addresses across exposure changes.
CompletedState capture_frame(const Active &active,const assembly::ComposedSNode &owner,
                             const Frame &frame,const assembly::ExecutionHandle &handle,Json &event) {
  CompletedState state{};
  state.tick=frame.tick;
  state.backend=owner.on_cuda()?"native_cuda":"native_cpu";
  auto &r=state.report;
  r.handle=handle;
  r.recipe_version=3;
  r.direct_targets=true;
  r.numerical_profile=field::NumericalProfile::retained();
  r.prepared.capacity=frame.paths;
  r.particles.resize(3*frame.paths);
  r.groups.resize(field::kGroupFieldCount);
  auto &b=active.shared_recipe();
  for (auto &node:b.nodes)
    r.prepared.scales.push_back({{nullptr,node.parent,assembly::ScaleRole(node.role)},node.units.value()});
  auto text=[&](int slot){return assembly::occurrence_text(handle.study,owner.identity(slot),3);};
  for (auto key:{"live_occurrences","source_occurrences","live_fields","participation","receivers"})
    event[key]=Json::array();
  std::map<warm::OccurrenceId,assembly::ProjectedOccurrence> exposed;
  for (std::size_t i=0;i<active.projected_occurrence_count();++i) {
    auto row=active.projected_occurrence(i);
    if (!row.active) continue;
    auto &binding=*row.composition;
    Json source{{"id",assembly::occurrence_text(row.key,3)},{"node",row.node},
        {"definition",warm::key(row.definition.object)},{"revision",row.definition.revision.str()},
        {"level_node",binding.level_node},{"units",binding.units},
        {"represented_mass",std::to_string(binding.represented_mass)},
        {"exact_mass",std::to_string(binding.exact_mass)}};
    if (binding.parent) source["parent"]={{"id",assembly::occurrence_text(binding.parent->occurrence,3)},
        {"ordinal",binding.parent->ordinal},{"exact_share",std::to_string(binding.parent->share)}};
    event["source_occurrences"].push_back(std::move(source));
    exposed.emplace(row.key.source,row);
  }
  if (exposed.size()!=frame.bodies.size()) throw std::logic_error("SNode disclosure mismatch");
  for (auto &body:frame.bodies) {
    auto j=body.slot;
    auto &row=exposed.at(owner.identity(j));
    auto &tool=b.tools.at(body.definition);
    if (!(tool.ref==row.definition)) throw std::logic_error("SNode pin mismatch");
    auto id=text(j);
    assembly::PreparedParticle particle{};
    particle.occurrence.id=id;
    particle.occurrence.definition=warm::key(tool.ref.object);
    particle.occurrence.study_node=row.node;
    particle.occurrence.slot=j;
    particle.exact_mass=tool.mass.value();
    r.prepared.particles.push_back(std::move(particle));
    r.origins.push_back({row.key,tool.ref,{}});
    for (int d=0;d<3;++d) r.particles[d*frame.paths+j]=body.position[d];
    state.body_records.push_back({1,std::uint64_t(body.claim),j,j});
    event["live_occurrences"].push_back({{"id",id},{"context",1},{"incarnation",body.claim},
        {"address",j},{"record",j},{"definition_slot",body.definition},{"span_radius",body.radius}});
  }
  for (auto &field:frame.fields) {
    Json row{{"record",field.slot},{"comparison",std::to_string(field.slot+1)},{"kind",int(field.kind)},
        {"object",warm::key(b.tools.at(field.definition).ref.object)},{"mass",field.mass},
        {"position",field.centre}};
    if (field.organizer>=0) {
      row["organizer"]=text(field.organizer);
      row["level_node"]=exposed.at(owner.identity(field.organizer)).composition->level_node;
    }
    event["live_fields"].push_back(std::move(row));
  }
  for (auto &link:frame.links) {
    auto mass=exposed.at(owner.identity(link.body)).composition->exact_mass;
    if (link.role==Frame::Source)
      event["participation"].push_back({{"occurrence",text(link.body)},{"field_record",link.field},
          {"ordinal",link.ordinal},{"exact_count",std::to_string(link.weight)},{"share",float(link.weight)/mass}});
    event["receivers"].push_back({{"occurrence",text(link.body)},{"field_record",link.field},
        {"role",link.role==Frame::Source?"source":link.role==Frame::Preferred?"preferred":"context"},
        {"numerator",std::to_string(link.weight)},{"denominator",std::to_string(mass)}});
  }
  return state;
}
} // namespace

int run_composed_snode(const LiveStudyInput &input,const Active &source,
                       const RetainedRestart *saved,const Json &metadata) {
  auto uses=source.shared_recipe().selections;
  assembly::ComposedPose poses;
  if (saved) poses=decode(source,*saved,uses);
  auto active=std::make_unique<Active>(source.select_composed(uses));
  try {
    active->require_complete_composed_cover();
  } catch (const warm::Error &) {
    if (saved) throw;
    write_live_event(input,Json{{"command","create"},{"status","invalid_input"},
                                {"requested_roots",uses.size()}});
    return 1;
  }
  if (input.settings.cuda && !engine::cuda_available())
    throw UsageError("CUDA requested but this build and driver expose no usable device");
  std::optional<warm::OccurrenceId> focus;
  if (const char *value=std::getenv("HCP_COMPOSED_PRIMARY")) {
    std::string id(value);
    auto slash=id.find('/');
    focus=warm::OccurrenceId{parse_count("primary entry",id.substr(0,slash),0,UINT64_MAX),
        composed_path(slash==std::string::npos?".":id.substr(slash+1))};
  }
  assembly::ComposedSNode owner(input.settings,source.owner(),*active,saved?&poses:nullptr,focus);
  assembly::ExecutionHandle handle{warm::new_uuid(),source.study(),source.generation()};
  auto dt=input.dt.value_or(field::Parameters64{}.dt);
  auto period=input.period;
  bool running=input.running,rejected=false;
  auto emit=[&](Json event) {
    auto frame=owner.observe();
    auto state=capture_frame(*active,owner,frame,handle,event);
    CaptureContext context{handle,frame.tick,"Retained catalogue",{},metadata};
    for (auto &body:frame.bodies) {
      auto &id=owner.identity(body.slot);
      auto &tool=source.shared_recipe().tools.at(body.definition);
      context.occurrences.emplace(assembly::occurrence_text(handle.study,id,3),DisplayContext{
          active->exposure(id.entry)==warm::Exposure::Parts?"parts":"aggregate",
          assembly::occurrence_text(handle.study,{id.entry,{}},3),
          tool.notation?std::string(*tool.notation):""});
    }
    context.source["parameters"]["dt"]=dt;
    context.source["motion"]="direct_target";
    context.source["owner"]="composed_snode";
    event["motion"]="direct_target";
    event["actual_backend"]=state.backend;
    event["dt"]=dt;
    event["running"]=running;
    event["pace_ms"]=period.count();
    event["generation"]=frame.generation;
    event["completed_tick"]=frame.tick;
    event["native_work"]={{"traversals",frame.traversals},{"children_visited",frame.children_visited},{"paths",frame.paths},
        {"centroids",frame.fields.size()},{"target_rows",frame.links.size()}};
    if (frame.focus>=0) {
      auto &primary=event["native_work"]["primary"];
      primary={{"focus",frame.focus},{"units",frame.units},{"pitch",frame.pitch},{"visits",Json::array()}};
      for (auto v:frame.visits)
        primary["visits"].push_back({{"slot",v.slot},{"cell",v.cell},{"motion",v.motion},
                                     {"motion_cell_active",v.occupied}});
    }
    event["observation"]=snapshot(state,context);
    if (input.responses) event["response_trace_status"]="unsupported";
    if (input.watch_snapshot) write_atomic(*input.watch_snapshot,event.at("observation"),{},JsonLayout::Compact);
    write_live_event(input,event);
  };
  Json created{{"command","create"},{"status","ok"},
      {"host_path",input.path==field::HostPath::BulkCopy?"bulk":"direct"}};
  if (owner.on_cuda()) {
    const auto device=engine::bound_cuda_device();
    if (!device.bound) throw UsageError("composed CUDA device unavailable");
    created["device"]={{"name",device.name},{"visible_index",device.visible_index},
        {"compute_capability",{device.compute_capability_major,device.compute_capability_minor}},
        {"total_bytes",device.total_bytes}};
  }
  if (saved) created["saved_tick"]=saved->tick;
  emit(std::move(created));
  auto due=LiveClock::now()+period;
  std::string line;
  while (!input.commands.stopped()) {
    auto read=running && LiveClock::now()>=due?LiveRead::Deadline:
        input.commands.read_until(line,running?std::optional{due}:std::nullopt);
    if (read==LiveRead::Closed) break;
    if (read==LiveRead::Deadline) line="tick";
    std::istringstream words(line);
    std::string command,arg,extra;
    if (!(words>>command) || command[0]=='#') continue;
    words>>arg;
    if (command=="quit" && arg.empty()) break;
    Json event{{"command",command},{"status","ok"}};
    try {
      if (command=="expand" || command=="refold") {
        event["native_claims"]={{"sampled",false}};
        auto next=uses;
        auto &s=entry(next,parse_count("entry",arg,0,UINT64_MAX));
        s.parts.clear();
        s.exposure=command=="expand"?warm::Exposure::Parts:warm::Exposure::Aggregate;
        while (words>>extra) s.parts.push_back({s.entry,composed_path(extra)});
        if (s.parts.empty()!=(command=="refold")) throw UsageError("expected expand ENTRY PATH ... or refold ENTRY");
        auto &old=entry(uses,s.entry);
        if (old.exposure==s.exposure && old.parts==s.parts) {
          event["status"]="no_change";
        } else {
          auto candidate=std::make_unique<Active>(source.select_composed(next));
          owner.select(*candidate);
          active.swap(candidate);
          uses.swap(next);
        }
      } else if (words>>extra) throw UsageError("unexpected argument");
      else if (command=="tick") {
        auto ticks=arg.empty()?1:parse_count("tick",arg,1,1000000);
        std::uint64_t done=0;
        for (;done<ticks && !input.commands.stopped();++done) {
          input.commands.check_consumer();
          owner.tick();
        }
        event["ticks"]=done;
        event["automatic"]=read==LiveRead::Deadline;
      } else if (command=="save" && !arg.empty()) {
        Json unused;
        auto state=capture_frame(*active,owner,owner.observe(),handle,unused);
        auto &pin=source.shared_recipe();
        if (save_retained_restart(arg,state,pin,pin.ref,dt,{},PopulationCheckpoint::Packed,active.get())
            !=CheckpointSave::Saved) {
          rejected=true;
          event["status"]="durability_unconfirmed";
        }
        event["saved_tick"]=state.tick;
      } else if (command=="load" && !arg.empty()) {
        auto v5=read_retained_restart(arg);
        auto next=uses;
        auto positions=decode(source,v5,next);
        auto candidate=std::make_unique<Active>(source.select_composed(next));
        owner.select(*candidate,&positions);
        active.swap(candidate);
        uses.swap(next);
        dt=v5.dt;
        event["saved_tick"]=v5.tick;
      } else if (command=="dt") {
        if (!arg.empty()) dt=parse_live_dt(arg);
      } else if (command=="run") {
        if (!arg.empty()) period=std::chrono::milliseconds(parse_count("run",arg,1,86400000));
        running=true;
        due=LiveClock::now()+period;
      } else if (command=="pause" && arg.empty()) running=false;
      else if ((command!="observe" && command!="list") || !arg.empty())
        throw UsageError("unsupported composed SNode command");
    } catch (const UsageError &e) {
      rejected=true;
      event["status"]="invalid_input";
      event["message"]=e.what();
    } catch (const warm::Error &e) {
      rejected=true;
      event["status"]="invalid_input";
      event["message"]=e.what();
    }
    emit(std::move(event));
    if (read==LiveRead::Deadline) due=LiveClock::now()+period;
  }
  return rejected?1:0;
}
} // namespace viewport
