#include "live_study.h"
#include "live_restart.h"
#include "capture_options.h"
#include "assembly/prepared_occurrence_edit.h"
#include "engine/device.h"
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string_view>

namespace viewport {
namespace {
warm::OccurrencePath composed_path(const std::string &path) {
  if (path==".") return {};
  warm::OccurrencePath out;
  for (std::size_t begin=0;;) {
    const auto end=path.find('/',begin);
    out.push_back(std::uint32_t(parse_count("path ordinal",path.substr(begin,end-begin),0,UINT32_MAX)));
    if (end==std::string::npos) return out;
    begin=end+1;
  }
}
const warm::ToolRef &catalogue_pin(
    const std::vector<assembly::detail::AdmissionBody> &catalogue,
    const std::string &definition, const std::string &revision_text) {
  warm::Uuid revision;
  try {
    revision = warm::Uuid(revision_text);
  } catch (const warm::Error &) {
    throw UsageError("invalid definition revision");
  }
  for (const auto &body : catalogue)
    if (body.occurrence.source.path.empty() && body.definition.revision == revision &&
        warm::key(body.definition.object) == definition)
      return body.definition;
  throw UsageError("definition pin is not in the declared source catalogue");
}
const char *status(field::UpdateStatus value) {
  switch (value) {
    case field::UpdateStatus::Ok: return "ok";
    case field::UpdateStatus::NoChange: return "no_change";
    case field::UpdateStatus::InvalidInput: return "invalid_input";
    case field::UpdateStatus::Stale: return "stale";
    case field::UpdateStatus::CapacityExhausted: return "capacity_exhausted";
    case field::UpdateStatus::Unsupported: return "unsupported";
    case field::UpdateStatus::InvalidNumerics: return "invalid_numerics";
    case field::UpdateStatus::Unready: return "unready";
  }
  return "unknown";
}
const char *status(field::TickStatus value) {
  switch (value) {
    case field::TickStatus::Ok: return "ok";
    case field::TickStatus::Unsupported: return "unsupported";
    case field::TickStatus::Stale: return "stale";
    case field::TickStatus::Unready: return "unready";
    case field::TickStatus::InvalidInput: return "invalid_input";
    case field::TickStatus::InvalidNumerics: return "invalid_numerics";
    case field::TickStatus::CapacityExhausted: return "capacity_exhausted";
  }
  return "unknown";
}
Json insertion_stage(const field::UpdateResult &stage, double elapsed_ms) {
  return {{"status",status(stage.status)},{"elapsed_ms",elapsed_ms},
      {"structure_visits",stage.structural_visits},{"index_visits",stage.index_visits},
      {"hierarchy_nodes",stage.hierarchy_nodes},{"responses",stage.responses},
      {"repair_fields",stage.repair_fields},{"repair_visits",stage.repair_visits}};
}
Json budget_failure(const field::BudgetFailure &failure) {
  Json out{{"budget",field::budget_name(failure.budget)},
           {"required",failure.required_known ? Json(failure.required) : Json(nullptr)},
           {"capacity",failure.capacity_known ? Json(failure.capacity) : Json(nullptr)}};
  if (failure.allocation) out["allocation"] = failure.allocation;
  return out;
}
}

void write_live_event(const LiveStudyInput &input, const Json &event) {
  if (input.commands.interruptible()) input.commands.write_output(event.dump());
  else write_live_output(input.output,event.dump());
}

int run_live_study(const LiveStudyInput &input, assembly::PreparedStudySubmission request,
                   const std::string &label, const Json &source_metadata,
                   std::optional<double> physical_mass, std::optional<std::uint64_t> source_mass,
                   std::optional<std::uint64_t> saved_tick) {
  auto source=request.source;
  const auto recipe_version=source->shared_recipe().recipe_version;
  const bool composed=recipe_version==3;
  const auto catalogue=request.bindings.bodies;
  const bool independent=request.capacity.independent_fields();
  const bool direct_targets=request.capacity.direct_targets();
  const auto response=request.capacity.retained_response();
  const auto profile=request.capacity.profile();
  const bool catalogue_edits=!independent && request.lod_alternative && !request.lod_alternative->initially_live.empty();
  const bool byte_focus=request.capacity.separate_membership_roots();
  auto limits=request.capacity.limits();
  const auto requested_bodies = request.opening_extent ? request.opening_extent->particles
                                                        : limits[field::Budget::Particles];
  auto resources=request.resources;
  std::optional<std::uint64_t> insertion_slots;
  if (independent) insertion_slots=input.insertion_slots;
  std::optional<warm::BundleRef> catalogue_ref;
  if ((catalogue_edits || independent) && source_metadata.contains("catalogue_selection"))
    catalogue_ref=warm::BundleRef{warm::Uuid(source_metadata.at("catalogue_selection").get<std::string>()),
        warm::Uuid(source_metadata.at("catalogue_revision").get<std::string>())};
  const auto startup=LiveClock::now();
  if (input.settings.cuda && !request.capacity.profile().retained_float())
    throw UsageError("CUDA requires an ordinary retained FP32 study");
  if (input.settings.cuda && !engine::cuda_available())
    throw UsageError("CUDA requested but this build and driver expose no usable device");
  assembly::ActiveSession session(input.settings);
  if (input.settings.cuda && !session.on_cuda())
    throw UsageError("CUDA requested but native initialization selected CPU");
  const auto submitted=session.submit_prepared(std::move(request),source->owner());
  const auto startup_ms=std::chrono::duration<double,std::milli>(LiveClock::now()-startup).count();
  const char *backend = session.on_cuda() ? "native_cuda" : "native_cpu";
  if (!submitted.handle) {
    if (independent) {
      const auto &failure = submitted.failure.exhausted() ? submitted.failure : submitted.publication.failure;
      Json rejected{{"command","create"},
          {"status",failure.exhausted() ? "capacity_exhausted" : status(submitted.publication.status)},
          {"actual_backend",backend},
          {"preparation_status",int(submitted.preparation_status)},
          {"requested_roots",source->shared_recipe().selections.size()},
          {"requested_bodies",requested_bodies},{"native_startup_ms",startup_ms}};
      if (failure.exhausted())
        rejected["failure"]={{"budget",field::budget_name(failure.budget)},
            {"required",failure.required},{"capacity",failure.capacity}};
      write_live_event(input,rejected);
      return 1;
    }
    if (saved_tick) throw UsageError(std::string("native CPU restart refused ")+status(submitted.publication.status));
    throw std::runtime_error("CPU study submission failed");
  }
  auto handle=*submitted.handle;
  field::Parameters64 parameters;
  if (input.dt) parameters.dt=*input.dt;
  std::optional<double> last_tick_dt;
  auto period=input.period;
  bool running=input.running;
  std::map<warm::ObjectKey,std::pair<warm::Uuid,std::string>> labels;
  for (const auto &tool : source->shared_recipe().tools)
    if (tool.notation) labels.emplace(tool.ref.object,
        std::pair{tool.ref.revision,std::string(*tool.notation)});
  const auto observe=[&] {
    const auto intent = independent ? std::nullopt :
        std::optional{viewport::IntentRequest{parameters.gravity,1000000}};
    return viewport::observe(session,source->owner(),handle,intent,input.responses);
  };
  const auto emit=[&](Json result) {
    const auto capture_started=LiveClock::now();
    const auto state=observe();
    const auto &active=composed ? session.prepared_source(handle,source->owner()) : *source;
    const auto display_started=LiveClock::now();
    CaptureContext context{handle,state.tick,label,{},source_metadata};
    std::map<std::string,const assembly::Origin *,std::less<>> origins;
    for (const auto &origin : state.report.origins)
      origins.emplace(assembly::occurrence_text(origin.occurrence,recipe_version),&origin);
    for (const auto &body : state.report.prepared.particles) {
      const auto id=std::string_view(body.occurrence.id);
      const auto at=origins.find(id);
      if (at==origins.end() || !at->second->shared)
        throw std::runtime_error("unsupported live display provenance");
      const auto &origin=*at->second;
      const auto notation=labels.find(origin.shared->object);
      const auto &occurrence=origin.occurrence.source;
      const bool parts=composed ? active.exposure(occurrence.entry)==warm::Exposure::Parts :
          state.report.prepared_exposure
          ? *state.report.prepared_exposure==warm::Exposure::Parts : !occurrence.path.empty();
      const auto aggregate=occurrence.path.empty() ? std::string(id)
          : assembly::occurrence_text(origin.occurrence.study,{occurrence.entry,{}});
      context.occurrences.emplace(std::string(id),DisplayContext{parts?"parts":"aggregate",aggregate,
          notation!=labels.end() && notation->second.first==origin.shared->revision ? notation->second.second : ""});
    }
    if (independent) {
      result["observation_timing"]={{"capture_ms",std::chrono::duration<double,std::milli>(
                                         display_started-capture_started).count()},
          {"provenance_ms",std::chrono::duration<double,std::milli>(LiveClock::now()-display_started).count()}};
      result["reservation"]["command_workspace_slots"] = state.command_workspace_slots;
      result["reservation"]["native_inventory_bytes"] = state.reserved_native_bytes;
      result["reservation"]["typed_workspace_bytes"] = state.typed_workspace_bytes;
      result["reservation"]["numerical_array_bytes"] = state.numerical_array_bytes;
      auto &capacities = result["capacities"];
      capacities["particles"] = state.report.prepared.capacity;
      capacities["fields"] = state.report.prepared.groups.size();
      capacities["participation"] = state.participation_capacity;
      capacities["potential_addresses"] = limits[field::Budget::Potential];
    }
    context.source["parameters"]["dt"]=parameters.dt;
    if (composed && profile.retained_float())
      context.source["parameters"]["retained_rounding"]=
          profile.retained_rounding==field::RetainedRounding::Directional ? "directional" : "nearest-even";
    if (response!=field::RetainedResponse::CentreOffset) {
      context.source["parameters"]["centroid_streams"]=
          response==field::RetainedResponse::CohesionAndSeparation ? "both" : "cohesion";
      context.source["parameters"]["centroid_stream_strength"]=field::centroid_stream_strength;
    }
    context.source["last_tick_dt"]=last_tick_dt ? Json(*last_tick_dt) : Json(nullptr);
    result["dt"]=parameters.dt;
    result["pace_ms"]=period.count();
    result["running"]=running;
    auto exposure = state.report.prepared_exposure;
    if (independent && !composed && !exposure) exposure=source->shared_recipe().selections.front().exposure;
    if (exposure) result["exposure"]=*exposure==warm::Exposure::Parts?"parts":"aggregate";
    if (independent) {
      result["motion"]=direct_targets ? "direct_target" : "force_velocity";
      context.source["motion"]=result["motion"];
    }
    result["completed_tick"]=state.tick;
    result["generation"]=*state.prepared_generation;
    result["owner_metadata_bytes"]=resources->result().live_bytes;
    result["owner_setup_peak_bytes"]=resources->result().peak_bytes;
    if (independent && result.contains("admission")) {
      // This context has been filtered to the bodies in the completed report.
      // The aggregate identity is shared by all exposed parts of a root.
      std::set<std::string_view> roots;
      for (const auto &item : context.occurrences)
        roots.insert(item.second.aggregate);
      result["admission"]["admitted_roots"] = roots.size();
      result["admission"]["participation"] = state.native_participation_rows;
    }
    if (byte_focus)
      result["focus"]={{"kind","parent"},{"object",warm::key(source->shared_recipe().focal_fields.front().object)}};
    if (byte_focus || independent) {
      result["live_fields"]=Json::array();
      for (const auto &comparison : state.comparisons) {
        const auto &group=state.report.prepared.groups.at(comparison.field.record);
        Json item{{"comparison",std::to_string(comparison.comparison)},
            {"kind",int(group.kind)},{"object",group.value},{"record",comparison.field.record}};
        if (independent) {
          const auto value = [&](int col) { return state.report.group_value(
              col*state.report.prepared.groups.size()+comparison.field.record); };
          item["mass"] = value(field::kCenM);
          item["position"] = {value(field::kCenX),value(field::kCenY),value(field::kCenZ)};
        }
        if (composed) {
          item["level_node"]=group.level_node;
          if (!group.use.empty()) item["use"]=group.use;
          if (!group.organizer.empty()) item["organizer"]=group.organizer;
        }
        result["live_fields"].push_back(std::move(item));
      }
      if (independent) {
        const auto &demand = state.report.demand;
        result["native_work"]={{"particles",demand.native_particle_entries},
            {"centroids",demand.native_centroid_entries},{"force_requests",demand.force_requests},
            {"target_rows",demand.target_rows},
            {"force_evaluations",demand.force_evaluations},{"centroid_reduction_edges",demand.centroid_reduction_edges},
            {"contact_evaluations",demand.contact_evaluations},{"last_tick_ms",demand.tick_ms}};
      }
    }
    if (composed) {
      const auto &spatial = state.report.spatial_addresses;
      std::set<std::uint64_t> cells;
      std::set<int> owners;
      for (const auto &anchor : spatial.outer) cells.insert(anchor.key);
      for (const auto &member : spatial.local) owners.insert(member.owner);
      result["spatial_addresses"] = {{"outer_cell_exponent", spatial.outer_cell_exponent},
          {"outer_anchors", spatial.outer.size()}, {"occupied_outer_cells", cells.size()},
          {"secondary_spaces", std::count_if(state.report.frame_parents.begin(), state.report.frame_parents.end(),
                                             [](int parent) { return parent >= 0; })},
          {"local_owners", owners.size()}, {"local_slots", spatial.local.size()},
          {"host_bytes", spatial.host_bytes}, {"backend_bytes", spatial.backend_bytes},
          {"readback_bytes", spatial.readback_bytes}};
      if (result.at("command") == "addresses") {
        std::vector<std::string_view> names(state.report.prepared.capacity);
        for (const auto &body : state.report.prepared.particles)
          names.at(body.occurrence.slot) = std::string_view(body.occurrence.id);
        if (result.contains("lookup")) {
          auto &lookup = result["lookup"];
          const auto name = lookup.at("owner").get<std::string>();
          const auto owner = std::find(names.begin(), names.end(), name);
          lookup["members"] = Json::array();
          if (owner != names.end())
            for (const auto record : spatial.members(int(owner - names.begin()), lookup.at("key").get<std::uint32_t>()))
              lookup["members"].push_back(names.at(record));
        } else {
          result["outer"] = Json::array();
          result["local"] = Json::array();
          for (const auto &anchor : spatial.outer)
            result["outer"].push_back({{"id", names.at(anchor.record)}, {"key", std::to_string(anchor.key)},
                                      {"residual", anchor.residual}});
          for (const auto &member : spatial.local)
            result["local"].push_back({{"id", names.at(member.record)}, {"owner", names.at(member.owner)},
                                      {"key", member.key}, {"cell_exponent", member.cell_exponent}});
        }
      }
      result["source_occurrences"]=Json::array();
      for (std::size_t i=0;i<active.projected_occurrence_count();++i) {
        const auto row=active.projected_occurrence(i);
        if (!row.active) continue;
        const auto &binding=*row.composition;
        Json entry{{"id",assembly::occurrence_text(row.key,recipe_version)},
            {"definition",warm::key(row.definition.object)},{"revision",row.definition.revision.str()},
            {"node",row.node},{"level_node",binding.level_node},{"units",binding.units},
            {"represented_mass",std::to_string(binding.represented_mass)},
            {"exact_mass",std::to_string(binding.exact_mass)}};
        if (binding.parent) entry["parent"]={{"id",assembly::occurrence_text(binding.parent->occurrence,recipe_version)},
            {"ordinal",binding.parent->ordinal},{"exact_share",std::to_string(binding.parent->share)}};
        result["source_occurrences"].push_back(std::move(entry));
      }
    }
    if (independent) {
      result["participation"]=Json::array();
      for (const auto &row : state.report.prepared.participation)
        result["participation"].push_back({{"occurrence",row.occurrence},{"field_record",row.group},
            {"ordinal",row.ordinal},{"exact_count",std::to_string(row.exact_count)},{"share",row.share}});
    }
    result["live_occurrences"]=Json::array();
    for (std::size_t i=0; i<state.body_records.size(); ++i) {
      const auto &claim=state.body_records[i];
      Json row{{"id",std::string(state.report.prepared.particles[i].occurrence.id)},
        {"context",claim.context},{"incarnation",claim.incarnation},{"address",claim.address},{"record",claim.record}};
      if (!direct_targets) {
        const auto capacity=state.report.prepared.capacity;
        const auto velocity=[&](int axis) {
          return state.report.particle_value((field::kVelX+axis)*capacity+claim.record);
        };
        row["velocity"]={velocity(0),velocity(1),velocity(2)};
      }
      result["live_occurrences"].push_back(std::move(row));
    }
    result["observation"]=viewport::snapshot(state,context);
    if (input.watch_snapshot)
      viewport::write_atomic(*input.watch_snapshot,result.at("observation"),
                             std::nullopt,JsonLayout::Compact);
    write_live_event(input,result);
  };
  Json available=Json::array();
  for (const auto &entry : catalogue)
    available.push_back({{"entry",entry.occurrence.source.entry},
        {"id",assembly::occurrence_text(entry.occurrence,recipe_version)},
        {"definition",warm::key(entry.definition.object)},{"revision",entry.definition.revision.str()}});
  Json created{{"command","create"},{"status","ok"},{"catalogue",available},
    {"actual_backend",backend},{"host_path",input.path == field::HostPath::BulkCopy ? "bulk" : "direct"},
    {"capacities",{{"particles",limits[field::Budget::Particles]},{"fields",limits[field::Budget::Fields]},
      {"participation",limits[field::Budget::Participation]},{"contacts",limits[field::Budget::Contacts]},
      {"batch",limits[field::Budget::Batch]},{"scratch_bytes",limits[field::Budget::ScratchBytes]}}}};
  if (session.on_cuda()) {
    const auto device = engine::bound_cuda_device();
    created["device"] = {{"name",device.name},{"visible_index",device.visible_index},
        {"compute_capability",{device.compute_capability_major,device.compute_capability_minor}},
        {"total_bytes",device.total_bytes}};
  }
  if (independent) {
    const auto &publication = submitted.publication;
    created["native_startup_ms"] = startup_ms;
    created["admission"]={{"requested_roots",source->shared_recipe().selections.size()},
        {"admitted_bodies",publication.claims.particles_after},{"fields",publication.claims.fields_after},
        {"responses",publication.responses},
        {"structure_visits",publication.structural_visits},{"index_visits",publication.index_visits}};
    created["admission"]["address_selection_work"]=submitted.address_selection_work;
    created["admission"]["owner_metadata_setup_work"]=submitted.metadata_work.charged;
    created["native_claims"]={{"sampled",publication.claims.sampled},
        {"particles_peak",publication.claims.particles_peak},{"fields_peak",publication.claims.fields_peak}};
    created["reservation"]={{"scratch_allowance_bytes",limits[field::Budget::ScratchBytes]},
        {"descriptor_index_bytes",submitted.descriptor_index_bytes},
        {"tick_work_limit",limits[field::Budget::TickWork]}};
    if (composed) {
      auto &capacities=created["capacities"];
      capacities["coverage"]=limits[field::Budget::CascadeCoverage];
      capacities["responses"]=limits[field::Budget::LiveResponses];
      capacities["frame_links"]=limits[field::Budget::CascadeLinks];
    }
  }
  if (physical_mass) created["physical_mass_per_occurrence"] = *physical_mass;
  if (source_mass) created["exact_source_mass_per_occurrence"] = *source_mass;
  if (saved_tick) created["saved_tick"]=*saved_tick;
  created["mass_policy"] = physical_mass
      ? (source_metadata.at("kind")=="fixture_only" ? "baseline_source_mass" : "retained_profile_mass")
      : "definition_source_mass";
  emit(std::move(created));
  bool rejected=false;
  std::string line;
  auto due=LiveClock::now()+period;
  bool handled_command=false;
  while (!input.commands.stopped()) {
    // Service an overdue tick even if a driver continuously queries the study.
    const bool tick_due=running && handled_command && LiveClock::now()>=due;
    const auto read=tick_due ? LiveRead::Deadline :
        input.commands.read_until(line,running ? std::optional{due} : std::nullopt);
    if (read==LiveRead::Closed) break;
    const bool automatic=read==LiveRead::Deadline;
    handled_command=!automatic;
    if (automatic) {
      if (input.commands.stopped()) break;
      due=LiveClock::now()+period;
      line="tick";
    }
    std::istringstream words(line);
    std::string command, argument, extra;
    if (!(words>>command) || command[0] == '#') continue;
    words>>argument; words>>extra;
    try {
      if (command == "quit" && argument.empty()) break;
      if (command == "addresses") {
        if (!composed) throw UsageError("spatial addresses require a composed study");
        Json result{{"command", command}, {"status", "ok"}};
        if (!argument.empty()) {
          std::string trailing;
          if (extra.empty() || words >> trailing) throw UsageError("expected addresses OWNER KEY");
          result["lookup"] = {{"owner", argument}, {"key", parse_count("local address", extra, 0, UINT32_MAX)}};
        }
        emit(std::move(result));
        continue;
      }
      if (command=="expand" || command=="refold") {
        if (!composed) throw UsageError("per-entry exposure requires a composed recipe");
        assembly::PreparedComposedEdit edit;
        edit.entry=parse_count("entry",argument,0,UINT64_MAX);
        if (command=="expand") {
          if (extra.empty()) throw UsageError("expand requires one or more declared paths");
          do { edit.paths.push_back(composed_path(extra)); } while (words>>extra);
        } else if (!extra.empty()) {
          throw UsageError("refold requires only the entry");
        }
        edit.expected_generation=*observe().prepared_generation;
        const auto started=LiveClock::now();
        const auto result=session.exchange_composed(handle,source->owner(),edit);
        const auto &p=result.publication;
        if (p.status!=field::UpdateStatus::Ok && p.status!=field::UpdateStatus::NoChange) rejected=true;
        Json claims{{"sampled",p.claims.sampled}};
        if (p.claims.sampled) {
          const auto &c=p.claims;
          claims["particles"]={{"before",c.particles_before},{"peak",c.particles_peak},{"after",c.particles_after}};
          claims["fields"]={{"before",c.fields_before},{"peak",c.fields_peak},{"after",c.fields_after}};
        }
        emit({{"command",command},{"entry",argument},{"status",status(p.status)},
            {"native_claims",std::move(claims)},{"preparation_work",result.preparation.charged},
            {"preparation_status",int(result.preparation.status)},
            {"exchange",{{"outgoing_record_visits",p.exchange_record_visits},
                         {"placement_synchronizations",p.placement_synchronizations},
                         {"elapsed_ms",std::chrono::duration<double,std::milli>(LiveClock::now()-started).count()}}},
            {"failure",{{"budget",field::budget_name(p.failure.budget)},
                        {"required",p.failure.required},{"capacity",p.failure.capacity}}}});
        continue;
      }
      if (!extra.empty() && command != "add" && command != "tick" && command != "insert")
        throw UsageError("too many command arguments");
      std::string revision, trailing;
      field::FrameAnchor insertion_point{};
      if (command == "add") words>>revision;
      if (command == "insert") {
        words>>std::ws;
        if (!words.eof() && !(words>>insertion_point[0]>>insertion_point[1]>>insertion_point[2]))
          throw UsageError("expected an insertion point of three coordinates");
      }
      if (words>>trailing) throw UsageError("too many command arguments");
      if (command=="dt") {
        if (!argument.empty()) parameters.dt=parse_live_dt(argument);
        emit({{"command",command},{"status","ok"}});
      } else if (command=="run") {
        if (!argument.empty())
          period=std::chrono::milliseconds(parse_count("run period",argument,1,86400000));
        running=true;
        emit({{"command",command},{"status","ok"}});
        due=LiveClock::now()+period;
      } else if (command=="pause" && argument.empty()) {
        running=false;
        emit({{"command",command},{"status","ok"}});
      } else if ((command == "observe" || command == "list") && argument.empty()) {
        emit({{"command",command},{"status","ok"},{"catalogue",available}});
      } else if ((command == "save" || command == "load") && !argument.empty()) {
        if (!catalogue_ref) throw UsageError("position restart requires a retained warm publication");
        if (command=="save") {
          const auto state=observe();
          const auto &selected=composed ? session.prepared_source(handle,source->owner()) : *source;
          const auto saved=save_retained_restart(argument,state,selected.shared_recipe(),*catalogue_ref,
              parameters.dt,insertion_slots,PopulationCheckpoint::Packed,composed ? &selected : nullptr);
          if (saved==CheckpointSave::VisibleDurabilityUnconfirmed) {
            rejected=true;
            emit({{"command",command},{"status","durability_unconfirmed"},{"saved_tick",state.tick},
                  {"checkpoint_visible",true},{"message","new checkpoint is visible but its directory could not be synced"}});
          } else {
            emit({{"command",command},{"status","ok"},{"saved_tick",state.tick}});
          }
        } else {
          const auto saved=read_retained_restart(argument);
          if (saved.catalogue.selection!=catalogue_ref->selection || saved.catalogue.revision!=catalogue_ref->revision)
            throw UsageError("saved catalogue pin differs from the open catalogue");
          if (saved.population.has_value()!=independent)
            throw UsageError("saved profile differs from the open catalogue");
          auto candidate=retained_restart_submission(
              std::make_shared<const assembly::ActiveAssembly>(source->revise({})),saved,input.path,
              direct_targets ? field::PreparedMotion::DirectTarget : field::PreparedMotion::ForceVelocity,
              response,profile.retained_rounding);
          const auto candidate_limits=candidate.capacity.limits();
          auto candidate_source=candidate.source;
          auto candidate_resources=candidate.resources;
          const auto result=session.restore_prepared(handle,std::move(candidate),source->owner());
          if (!result.handle) {
            rejected=true;
            const auto &failure=result.failure;
            Json refusal{{"command",command},
                {"status",failure.exhausted() ? "capacity_exhausted" : status(result.publication.status)},
                {"preparation_status",int(result.preparation_status)},{"saved_tick",saved.tick}};
            if (failure.exhausted())
              refusal["failure"]={{"budget",field::budget_name(failure.budget)},
                  {"required",failure.required},{"capacity",failure.capacity}};
            emit(std::move(refusal));
            continue;
          }
          parameters.dt=saved.dt;
          last_tick_dt.reset();
          handle=*result.handle;
          source=std::move(candidate_source);
          resources=std::move(candidate_resources);
          limits=candidate_limits;
          if (saved.population) insertion_slots=saved.population->insertion_slots;
          emit({{"command",command},{"status","ok"},{"saved_tick",saved.tick}});
        }
      } else if(command == "lod" && (argument=="aggregate" || argument=="parts")) {
        assembly::PreparedLodEdit edit{argument=="parts"?warm::Exposure::Parts:warm::Exposure::Aggregate,*observe().prepared_generation};
        if (!independent) {
          edit.preparation_work=10000000;edit.placement_work=100000000;edit.placement_cells=65536;edit.hierarchy_work=1000000;
        }
        const auto started=LiveClock::now();
        const auto result=session.lod_prepared(handle,source->owner(),edit);
        const auto &p=result.publication;
        if(p.status!=field::UpdateStatus::Ok && p.status!=field::UpdateStatus::NoChange)rejected=true;
        Json claims{{"sampled",p.claims.sampled}};
        if(p.claims.sampled) {
          const auto &c=p.claims;
          claims["particles"]={{"before",c.particles_before},{"peak",c.particles_peak},{"after",c.particles_after}};
          claims["fields"]={{"before",c.fields_before},{"peak",c.fields_peak},{"after",c.fields_after}};
        }
        Json event{{"command",command},{"requested_exposure",argument},{"status",status(p.status)},
          {"native_claims",std::move(claims)},{"preparation_work",result.preparation.charged},
          {"failure",budget_failure(p.failure)}};
        if (independent) event["exchange"]={{"outgoing_record_visits",p.exchange_record_visits},
            {"placement_synchronizations",p.placement_synchronizations},{"synchronizations",p.synchronizations},
            {"elapsed_ms",std::chrono::duration<double,std::milli>(LiveClock::now()-started).count()}};
        emit(std::move(event));
      } else if (command == "tick") {
        const auto ticks=argument.empty() ? 1 : viewport::parse_count("tick",argument,1,1000000);
        const auto geometry_work=extra.empty() ? limits[field::Budget::GeometryWork]
            : viewport::parse_count("geometry work",extra,0,INT64_MAX);
        std::uint64_t completed=0;
        std::optional<field::TickResult> refusal;
        field::TickResult last{};
        Json insertions=Json::array();
        const auto tick_start = LiveClock::now();
        double first_tick_ms = 0;
        for (; completed<ticks && !input.commands.stopped(); ++completed) {
          input.commands.check_consumer();
          const auto result=session.tick_prepared(handle,source->owner(),parameters,
              limits[field::Budget::TickWork],geometry_work);
          if (result.status != field::TickStatus::Ok) {
            refusal=result;
            break;
          }
          last = result;
          if (result.insertion) {
            const auto &published=*result.insertion;
            auto stage=insertion_stage(published,result.insertion_publication_ms);
            stage["tick"]=result.completed_ticks;
            stage["failure"]=budget_failure(published.failure);
            insertions.push_back(std::move(stage));
            if (published.status!=field::UpdateStatus::Ok) rejected=true;
          }
          if (!completed) first_tick_ms =
              std::chrono::duration<double,std::milli>(LiveClock::now()-tick_start).count();
        }
        Json result{{"command",command},{"status",refusal ? status(refusal->status) : completed==ticks ? "ok" : "stopped"},
                    {"requested_ticks",ticks},{"ticks",completed},{"automatic",automatic}};
        if (completed) last_tick_dt=parameters.dt;
        if (!insertions.empty()) result["insertions"]=std::move(insertions);
        if (independent && completed)
          result["last_success"]={{"required_work",last.required_work},
              {"numerical_work_bound",last.numerical_work_bound},{"copy_values",last.copy_values},
              {"geometry_work",last.geometry_work},{"contacts",last.candidate.contacts},
              {"first_tick_ms",first_tick_ms},{"batch_ms",
                  std::chrono::duration<double,std::milli>(LiveClock::now()-tick_start).count()}};
        if (last.positions) {
          const auto &xyz=*last.positions;
          result["last_success"]["positions"]={{"staged_xyz_bytes",0},
              {"validated_xyz_bytes",xyz.validated_xyz_bytes},
              {"published_xyz_bytes",xyz.published_xyz_bytes},
              {"delivered_bytes",xyz.delivered_bytes},
              {"changed",xyz.changed},{"invalid",xyz.invalid}};
        }
        if (refusal && automatic) running=false;
        if (refusal) {
          rejected=true;
          const auto &attempt=*refusal;
          if (attempt.failure.exhausted())
            result["failure"]={{"budget",field::budget_name(attempt.failure.budget)},
                {"required",attempt.failure.required},{"capacity",attempt.failure.capacity}};
          result["attempt"]={{"required_work",attempt.required_work},{"geometry_work",attempt.geometry_work},
              {"current_contacts",attempt.current.contacts},{"candidate_contacts",attempt.candidate.contacts}};
          if (attempt.status==field::TickStatus::Unready) {
            write_live_event(input,result);
            return 1;
          }
        }
        emit(std::move(result));
      } else if (command=="insert" && !argument.empty() && !extra.empty()) {
        const auto entry=viewport::parse_count("entry",argument,0,UINT64_MAX);
        const auto from=viewport::parse_count("template",extra,0,UINT64_MAX);
        assembly::PreparedOccurrenceEdit edit{{source->study(),{entry,{}}},true};
        edit.clone_from=assembly::OccurrenceKey{source->study(),{from,{}}};
        edit.insertion_point=insertion_point;
        edit.expected_generation=*observe().prepared_generation;
        const auto result=session.edit_prepared(handle,source->owner(),edit);
        const auto &publication=result.publication;
        if (publication.status!=field::UpdateStatus::Ok &&
            publication.status!=field::UpdateStatus::NoChange) rejected=true;
        emit({{"command",command},{"entry",entry},{"status",status(publication.status)},
            {"queued",result.queued},{"position",insertion_point},
            {"preparation",{{"status",int(result.preparation.status)},{"work",result.preparation.charged},
                {"next_required",result.preparation.next_required},{"elapsed_ms",result.preparation_ms}}},
            {"preflight",insertion_stage(publication,result.preflight_ms)},
            {"failure",budget_failure(publication.failure)}});
      } else if ((command == "add" || command == "remove") && !argument.empty()) {
        const auto entry=viewport::parse_count("entry",argument,0,UINT64_MAX);
        assembly::PreparedOccurrenceEdit edit{{source->study(),{entry,{}}},command == "add"};
        if (!revision.empty()) {
          edit.definition_pin=catalogue_pin(catalogue,extra,revision);
        } else if (command == "add" && (!extra.empty() || (!catalogue_edits && !independent))) {
          bool declared_entry=false;
          for (const auto &item : catalogue) declared_entry |= item.occurrence.source.entry == entry;
          const auto template_entry=extra.empty() ? (declared_entry ? entry : 2)
              : viewport::parse_count("template",extra,0,UINT64_MAX);
          for (const auto &item : catalogue)
            if (item.occurrence.source.entry == template_entry && item.occurrence.source.path.empty())
              edit.clone_from=item.occurrence;
          if (!edit.clone_from) throw UsageError("template is not in the declared source catalogue");
        }
        if (independent && edit.present) edit.insertion_point=field::FrameAnchor{};
        edit.expected_generation=*observe().prepared_generation;
        if (!independent) {
          edit.preparation_work=10000000; edit.placement_work=100000000;
          edit.placement_cells=65536; edit.hierarchy_work=1000000;
        }
        const auto result=session.edit_prepared(handle,source->owner(),edit);
        const auto code=result.publication.status;
        if (code != field::UpdateStatus::Ok && code != field::UpdateStatus::NoChange) rejected=true;
        Json claims{{"sampled",result.publication.claims.sampled}};
        if (result.publication.claims.sampled) {
          const auto &c=result.publication.claims;
          claims["particles"]={{"before",c.particles_before},{"peak",c.particles_peak},{"after",c.particles_after}};
          claims["fields"]={{"before",c.fields_before},{"peak",c.fields_peak},{"after",c.fields_after}};
        }
        Json event{{"command",command},{"entry",entry},{"status",status(code)},
          {"queued",result.queued},
          {"native_claims",std::move(claims)},
          {"preparation_status",int(result.preparation.status)},
          {"preparation_work",result.preparation.charged}};
        if (result.publication.failure.exhausted())
          event["failure"]=budget_failure(result.publication.failure);
        emit(std::move(event));
      } else throw UsageError("expected dt [X], run [MS], pause, observe, list, insert ENTRY TEMPLATE [X Y Z], add ENTRY [TEMPLATE_ENTRY], add ENTRY DEFINITION REVISION, remove ENTRY, lod aggregate|parts, tick [N [GEOMETRY_WORK]], save FILE, load FILE or quit");
    } catch (const field::CapacityError &error) {
      rejected=true;
      emit({{"command",command},{"status","capacity_exhausted"},
          {"failure",budget_failure(error.failure)}});
    } catch (const UsageError &error) {
      rejected=true; emit({{"command",command},{"status","invalid_input"},{"message",error.what()}});
    }
  }
  return rejected ? 1 : 0;
}
}  // namespace viewport
