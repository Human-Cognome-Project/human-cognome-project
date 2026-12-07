#include "snapshot.h"
#include "capture_options.h"
#include "live_restart.h"

#include <unistd.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cerrno>
#include <cstdarg>
#include <csignal>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <thread>

#include "membership_fixture.h"
#include "composed_projection_fixture.h"
#include "origin_reference.h"

#ifdef HCP_TEST_CHECKPOINT_IO_FAULTS
namespace {
enum class CheckpointFault { None, DirectoryOpen, DirectorySync };
std::atomic<CheckpointFault> checkpoint_fault{CheckpointFault::None};
}
extern "C" int __real_open(const char *,int,...);
extern "C" int __real_fsync(int);
extern "C" int __wrap_open(const char *path,int flags,...) {
  if ((flags & O_DIRECTORY) && checkpoint_fault == CheckpointFault::DirectoryOpen) {
    errno = EACCES;
    return -1;
  }
  if (flags & O_CREAT) {
    std::va_list args;
    va_start(args,flags);
    const auto mode=va_arg(args,mode_t);
    va_end(args);
    return __real_open(path,flags,mode);
  }
  return __real_open(path,flags);
}
extern "C" int __wrap_fsync(int fd) {
  struct stat info{};
  if (checkpoint_fault == CheckpointFault::DirectorySync &&
      ::fstat(fd,&info) == 0 && S_ISDIR(info.st_mode)) {
    errno = EIO;
    return -1;
  }
  return __real_fsync(fd);
}
#endif

namespace {
int checks = 0;
void check(bool ok, const char *label) {
  ++checks;
  if (!ok) throw std::runtime_error(label);
}
template<class F> void rejects(F fn, const char *label) {
  try { fn(); } catch (const std::exception &) { check(true, label); return; }
  check(false, label);
}
void pin_snapshot_equivalence() {
  using namespace assembly;
  ActiveReport detached;
  viewport::CaptureContext detached_context;
  viewport::Json before;
  {
    membership_fixture::Fixture fixture;
    const auto owner = warm::new_uuid();
    const auto local = origin_reference::local_input(fixture.base.owner,owner);
    const auto recipe = normalize_letters(fixture.base,
        {fixture.request(fixture.english,0,warm::Exposure::Aggregate),
         fixture.request(fixture.english,1,warm::Exposure::Parts)});
    const auto source = ActiveAssembly::assemble(recipe,owner,true,local);
    const auto legacy = origin_reference::produce(source.origins());
    engine::InstanceSettings settings;
    settings.read_environment = false; settings.cpu_threads = 1;
    ActiveSession session(settings);
    field::Parameters p; p.gravity = p.contact_stiffness = p.reach_strength = 0;
    const auto handle = session.submit(source,p);
    auto report = session.report(handle,owner);
    auto context = viewport::context(source,handle,0,"shared/local provenance");
    const auto actual = viewport::snapshot(report,context);
    auto reference = report;
    reference.origins.clear();
    for (const auto &old : legacy) reference.origins.push_back(origin_reference::checked(old));
    check(actual == viewport::snapshot(reference,context),"complete snapshot agrees with checked legacy provenance values");
    check(report.origins.size() == 5 && actual.at("particles").size() == 3,
          "hidden alternatives and repeated occurrences survive shared/local migration");
    bool saw_shared = false, saw_local = false;
    for (const auto &particle : actual.at("particles")) {
      const auto id = particle.at("id").get<std::string>();
      const auto old = std::find_if(legacy.begin(),legacy.end(),
          [&](const auto &v) { return occurrence_text(v.occurrence) == id; });
      check(old != legacy.end() && particle.at("definition") == warm::key(old->definition),
            "serialized definition agrees with independent legacy key");
      std::string label;
      for (const auto &tool : recipe.tools)
        if (tool.ref.object == old->definition && tool.notation)
          label.assign(tool.notation->data(),tool.notation->size());
      check(particle.at("label") == label,"shared and local labels preserve legacy lookup behavior");
      if (old->local) {
        saw_local = true;
        check(origin_reference::same_local(old->local,local.values.front().ref),
              "local object owner and version remain complete");
      } else {
        saw_shared = true;
        check(old->shared && !old->shared->revision.nil(),"shared revision remains complete");
      }
    }
    check(saw_shared && saw_local,"native snapshot exercises both provenance families");
    for (std::size_t i=0; i<report.origins.size(); ++i) {
      auto no_pin = report; no_pin.origins[i].shared.reset(); no_pin.origins[i].local.reset();
      rejects([&] { viewport::snapshot(no_pin,context); },"all origins, including hidden alternatives, require a pin");
      auto dual = report;
      dual.origins[i].shared = legacy.front().shared;
      dual.origins[i].local = local.values.front().ref;
      rejects([&] { viewport::snapshot(dual,context); },"ambiguous shared/local provenance refused");
    }
    auto mismatch = report;
    mismatch.prepared.particles.front().occurrence.definition = warm::key(local.values.front().ref.object);
    rejects([&] { viewport::snapshot(mismatch,context); },"legacy encoded occurrence key must match its full pin");
    mismatch = report;
    const auto active = std::string(mismatch.prepared.particles.front().occurrence.id);
    for (auto &origin : mismatch.origins)
      if (occurrence_text(origin.occurrence) == active) origin.shared->object = fixture.french;
    rejects([&] { viewport::snapshot(mismatch,context); },"a different valid shared key cannot silently replace legacy definition");
    mismatch = report;
    for (auto &origin : mismatch.origins) if (origin.local) origin.local->object = local.source.object;
    rejects([&] { viewport::snapshot(mismatch,context); },"a different valid local key cannot silently replace legacy definition");
    detached = std::move(report); detached_context = std::move(context); before = actual;
  } // Source assembly, native session and Runtime all die here.
  check(viewport::snapshot(detached,detached_context) == before,
        "complete detached snapshot and pins survive source and native owner teardown");
  for (const auto &scale : detached.prepared.scales)
    check(!scale.node.layout,"detached provenance has no native layout lifetime dependency");
}

std::string slurp(const std::string &path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), {});
}

void retained_checkpoint_size(const std::filesystem::path &dir, const membership_fixture::Fixture &fixture) {
  constexpr std::size_t maximum_bytes = 8 * 1024 * 1024;
  const auto request = fixture.request(fixture.english, 1, warm::Exposure::Parts);
  const auto recipe_request = assembly::StructuralLetterRequest{request.entry, request.letter, request.exposure};
  auto recipe = assembly::normalize_structural_letters(fixture.base, {recipe_request});
  const auto &root = recipe.structural_occurrences.at(0);
  const auto tool = std::find_if(recipe.tools.begin(), recipe.tools.end(),
      [&](const auto &candidate) { return candidate.ref.object == root.definition; });
  check(tool != recipe.tools.end(), "restart fixture has a pinned definition");
  viewport::CompletedState state{};
  state.tick = 10;
  auto &report = state.report;
  report.numerical_profile = field::NumericalProfile::trial();
  report.handle.study = warm::new_uuid();
  report.prepared.scales.resize(recipe.nodes.size());
  report.prepared.scales.at(root.node).units = 64.;

  constexpr double longer = -0.12345678901234568;
  constexpr double shorter = -0.1234567890123456;
  constexpr std::uint64_t first_clone = 9007199254740993;
  constexpr std::uint64_t reserve = 1 << 18;
  check(viewport::Json(longer).dump().size()==viewport::Json(shorter).dump().size()+1,
        "boundary witness changes one emitted digit");
  const auto populate = [&](std::size_t clones, std::size_t short_coordinates) {
    check(clones<=reserve && short_coordinates<=3*(clones+1),"boundary fixture exceeded its reserve");
    const auto bodies=clones+1;
    report.origins.clear();
    report.prepared.particles.clear();
    report.prepared_clones.clear();
    report.prepared.capacity=int(bodies);
    report.particles64.assign(field::kParticleFieldCount*bodies,0.);
    for (std::size_t i=0; i<bodies; ++i) {
      const auto entry=i ? first_clone+i-1 : root.id.entry;
      const assembly::OccurrenceKey key{report.handle.study,{entry,{}}};
      report.origins.push_back({key,tool->ref,std::nullopt});
      auto &body=report.prepared.particles.emplace_back().occurrence;
      body.id=assembly::occurrence_text(key);
      body.slot=int(i);
      body.study_node=root.node;
      if (i) report.prepared_clones.push_back({entry,root.id.entry});
      for (std::size_t axis=0; axis<3; ++axis)
        report.particles64[(field::kPosX+axis)*bodies+i]=axis*bodies+i<short_coordinates ? shorter : longer;
    }
  };

  const auto file = (dir / "restart.json").string();
  const auto save = [&] {
    viewport::save_retained_restart(file,state,recipe,recipe.ref,0.1,reserve,viewport::PopulationCheckpoint::V4);
  };
  // Reuse the historical inline writer's shape for one V3 fixture.
  populate(0,0);
  recipe.focal_fields.push_back({warm::FieldKind::ParentValue,tool->parents.front().target.object});
  viewport::save_retained_restart(file,state,recipe,recipe.ref,0.1);
  auto legacy=viewport::Json::parse(slurp(file));
  check(legacy.at("version")==2,"focused save still emits V2");
  legacy["version"]=3;
  legacy["population"]={{"insertion_slots",0},{"clones",viewport::Json::array()}};
  legacy["structure"]["focus"]=viewport::Json::array();
  recipe.focal_fields.clear();
  viewport::write_atomic(file,legacy);
  const auto previous=viewport::read_retained_restart(file);
  const auto inline_pose=viewport::prepare_retained_restart(previous,recipe);
  check(previous.population && !previous.compact && inline_pose.positions.size()==1 &&
        inline_pose.positions.front().position==field::FrameAnchor{longer,longer,longer},
        "inline V3 population remains readable");

  populate(1,0);
  save();
  const auto one=std::filesystem::file_size(file);
  populate(2,0);
  save();
  const auto two=std::filesystem::file_size(file);
  check(two>one && two<maximum_bytes,"cannot size V4 clone rows");
  const auto row_bytes=two-one;
  const auto added=(maximum_bytes-two)/row_bytes+1;
  const auto trimmed=two+added*row_bytes-maximum_bytes;
  // The clone ids all have the same width. Shorten emitted XYZ tokens to
  // reach the exact byte ceiling while leaving all bindings intact.
  populate(2+added,trimmed);
  save();
  check(std::filesystem::file_size(file)==maximum_bytes,"V4 accepts the exact byte limit");
  const auto checkpoint=slurp(file);

  report.particles64.front()=longer;
  state.tick=11;
  bool size_refused=false;
  try {
    save();
  } catch (const viewport::UsageError &error) {
    size_refused=std::string_view(error.what())=="restart file exceeds the 8388608 byte limit";
  }
  check(size_refused,"one more emitted V4 byte is refused");
  check(slurp(file)==checkpoint,"oversized V4 save preserves the prior checkpoint bytes");
  {
    const auto saved=viewport::read_retained_restart(file);
    const auto pose=viewport::prepare_retained_restart(saved,recipe);
    check(saved.compact && !saved.packed && saved.tick==10 && pose.positions.size()==3+added &&
          pose.positions.front().position==field::FrameAnchor{shorter,longer,longer} &&
          pose.positions.back().occurrence.entry==first_clone+1+added &&
          pose.positions.back().definition==tool->ref,
          "the preserved V4 checkpoint resolves its original XYZ and clone bindings");
  }

  const auto packed = (dir / "restart.packed").string();
  const auto save_packed = [&] { viewport::save_retained_restart(packed,state,recipe,recipe.ref,0.1,0); };
  constexpr std::size_t large_clones = 210000;
  populate(large_clones,0);
  report.particles64.front() = -0.0;
  report.particles64[report.prepared.capacity] = std::numeric_limits<double>::denorm_min();
  save_packed();
  check(std::filesystem::file_size(packed)>maximum_bytes,"packed restart crosses the former whole-file limit");
  {
    auto saved = viewport::read_retained_restart(packed);
    const auto pose = viewport::prepare_retained_restart(saved,recipe);
    check(saved.packed && saved.packed->wide && saved.revisions.is_null() &&
          saved.population->insertion_slots==0 && saved.population->clones.size()==large_clones &&
          pose.positions.size()==large_clones+1 &&
          std::signbit(pose.positions.front().position[0]) &&
          pose.positions.front().position[1]==std::numeric_limits<double>::denorm_min() &&
          pose.positions.back().occurrence.entry==first_clone+large_clones-1,
          "packed FP64 restores sign, small values and wide clone bindings");
    viewport::read_retained_recovery(saved);
    check(saved.packed->selectors == std::vector<warm::ObjectKey>{root.definition} &&
          saved.revisions.size()==recipe.tools.size(),
          "packed fresh recovery decodes the shared exact pins");
  }
  const auto before = slurp(packed);
  const auto child = ::fork();
  check(child>=0,"start bounded partial-write witness");
  if (child==0) {
    const rlimit maximum{4096,4096};
    std::signal(SIGXFSZ,SIG_IGN);
    if (::setrlimit(RLIMIT_FSIZE,&maximum)!=0) ::_exit(2);
    ++state.tick;
    try { save_packed(); } catch (const viewport::UsageError &) { ::_exit(0); }
    ::_exit(1);
  }
  int child_status{};
  check(::waitpid(child,&child_status,0)==child && WIFEXITED(child_status) && WEXITSTATUS(child_status)==0 &&
        slurp(packed)==before,"partial packed write preserves the previous checkpoint bytes");
  check(viewport::read_retained_restart(packed).tick==11,"the preserved packed file reloads");

  populate(1,0);
  report.particles.assign(report.particles64.begin(),report.particles64.end());
  report.particles64.clear();
  report.particles.front()=-0.0f;
  report.particles[report.prepared.capacity]=std::numeric_limits<float>::denorm_min();
  report.numerical_profile=field::NumericalProfile::retained();
  const auto fp32=(dir / "narrow.packed").string();
  viewport::save_retained_restart(fp32,state,recipe,recipe.ref,0.1,reserve);
  const auto saved = viewport::read_retained_restart(fp32);
  const auto pose = viewport::prepare_retained_restart(saved,recipe);
  check(saved.packed && !saved.packed->wide && pose.positions.size()==2 &&
        std::signbit(pose.positions.front().position[0]) &&
        pose.positions.front().position[1]==std::numeric_limits<float>::denorm_min() &&
        pose.positions.back().occurrence.entry==first_clone,
        "packed FP32 preserves its published bits and unsigned entry");
  const auto damaged=(dir / "damaged.packed").string();
  auto bytes=slurp(fp32);
  bytes.back()^=1;
  std::ofstream(damaged,std::ios::binary).write(bytes.data(),std::streamsize(bytes.size()));
  bool corrupt=false;
  try {
    (void)viewport::read_retained_restart(damaged);
  } catch (const viewport::UsageError &error) {
    corrupt=std::string_view(error.what())=="packed checkpoint payload checksum differs";
  }
  check(corrupt,"packed reader refuses a changed coordinate bit");
}

void mixed_checkpoint_selection(const std::filesystem::path &dir,
                                const membership_fixture::Fixture &fixture) {
  const auto left=fixture.request(fixture.english,10,warm::Exposure::Aggregate);
  const auto right=fixture.request(fixture.french,20,warm::Exposure::Parts);
  auto recipe=assembly::normalize_structural_letters(fixture.base,
      {{left.entry,left.letter,left.exposure},{right.entry,right.letter,right.exposure}});
  const auto part=std::find_if(recipe.structural_occurrences.begin(),recipe.structural_occurrences.end(),
      [](const auto &row) { return !row.id.path.empty(); });
  check(part!=recipe.structural_occurrences.end(),"mixed fixture has a component definition");
  const auto symbol=part->definition;
  const warm::OccurrenceId head_a{10,{}}, part_a{10,{4}}, head_b{20,{}},
                           parent_b{20,{5}}, part_b{20,{5,0,7}};
  recipe.structural_occurrences.clear();
  for (const auto &row : std::array<warm::StructuralOccurrence,5>{{
           {head_a,fixture.english,0}, {part_a,symbol,1},
           {head_b,fixture.french,0}, {parent_b,fixture.french,1}, {part_b,symbol,2}}})
    recipe.structural_occurrences.push_back(row);
  recipe.nodes.clear();
  recipe.nodes.push_back({-1,warm::ScaleRole::Root});
  recipe.nodes.push_back({0,warm::ScaleRole::PrimaryStep});
  recipe.nodes.push_back({1,warm::ScaleRole::SecondaryCompression});
  // These are format-boundary inputs from a defined space. The letter
  // compiler does not currently admit these paths as a live mixed study.
  viewport::CompletedState state{};
  state.tick=20;
  auto &report=state.report;
  report.handle.study=warm::new_uuid();
  report.numerical_profile=field::NumericalProfile::trial();
  report.prepared.scales={
      {{nullptr,-1,assembly::ScaleRole::Root},3.},
      {{nullptr,0,assembly::ScaleRole::PrimaryStep},19.},
      {{nullptr,1,assembly::ScaleRole::SecondaryCompression},19.}};
  const auto set_rows=[&](std::initializer_list<viewport::PackedOccurrence> active) {
    report.prepared.capacity=int(active.size());
    report.prepared.particles.clear();
    report.origins.clear();
    report.particles64.assign(field::kParticleFieldCount*active.size(),0.);
    int slot=0;
    for (const auto &row : active) {
      const auto definition=std::find_if(recipe.structural_occurrences.begin(),
          recipe.structural_occurrences.end(),[&](const auto &candidate) { return candidate.id==row.id; });
      check(definition!=recipe.structural_occurrences.end(),"mixed fixture has a declared occurrence");
      const auto source=std::find_if(recipe.tools.begin(),recipe.tools.end(),
          [&](const auto &tool) { return tool.ref.object==definition->definition; });
      check(source!=recipe.tools.end(),"mixed fixture has a pinned definition");
      const assembly::OccurrenceKey key{report.handle.study,row.id};
      report.origins.push_back({key,source->ref,std::nullopt});
      auto &body=report.prepared.particles.emplace_back().occurrence;
      body.slot=slot;
      auto id=std::string(key.study.str()) + "/" + std::to_string(row.id.entry);
      for (auto ordinal : row.id.path) id += "/" + std::to_string(ordinal);
      body.id=id;
      body.study_node=int(row.node);
      report.particles64[slot]=double(10+slot);
      ++slot;
    }
  };
  const auto save=[&](const std::string &file) {
    return viewport::save_retained_restart(file,state,recipe,recipe.ref,0.1,0);
  };
  const auto first=(dir/"mixed-first.packed").string();
  set_rows({{part_b,2},{head_a,0}});
  check(save(first)==viewport::CheckpointSave::Saved,"mixed checkpoint saved");
  const auto checkpoint=viewport::read_retained_restart(first);
  const auto prepared=viewport::prepare_retained_restart(checkpoint,recipe);
  check(checkpoint.packed && checkpoint.packed->active.size()==2 &&
        prepared.positions.size()==2 &&
        prepared.positions[0].occurrence==head_a && prepared.positions[0].definition.object==fixture.english &&
        prepared.positions[0].units==3. && prepared.positions[0].position[0]==11. &&
        prepared.positions[1].occurrence==part_b && prepared.positions[1].definition.object==symbol &&
        prepared.positions[1].units==19. && prepared.positions[1].position[0]==10.,
        "mixed replay retains canonical XYZ associations and actual units");
  const auto second=(dir/"mixed-second.packed").string();
  set_rows({{part_a,1},{head_b,0}});
  check(save(second)==viewport::CheckpointSave::Saved,"second same-count selection saved");
  const auto opposite=viewport::read_retained_restart(second);
  const auto alternative=viewport::prepare_retained_restart(opposite,recipe);
  check(alternative.positions.size()==2 && alternative.positions[0].occurrence==part_a &&
        alternative.positions[1].occurrence==head_b &&
        checkpoint.packed->manifest==opposite.packed->manifest,
        "the same template resolves a different selection of equal size");
  auto wrong=checkpoint;
  wrong.packed->active=opposite.packed->active;
  bool wrong_binding=false;
  try {
    (void)viewport::prepare_retained_restart(wrong,recipe);
  } catch (const viewport::UsageError &error) {
    wrong_binding=std::string_view(error.what())=="saved catalogue structure or occurrence bindings differ";
  }
  check(wrong_binding,"same-count substitution fails at the binding gate");
  const auto retry=viewport::prepare_retained_restart(viewport::read_retained_restart(first),recipe);
  check(retry.positions[0].occurrence==head_a && retry.positions[1].occurrence==part_b,
        "valid mixed checkpoint retries after a binding refusal");

  const auto genealogy=(dir/"mixed-genealogy.packed").string();
  set_rows({{head_b,0},{parent_b,1},{part_b,2}});
  check(save(genealogy)==viewport::CheckpointSave::Saved,"genealogy checkpoint saved");
  const auto linked=viewport::read_retained_restart(genealogy);
  const auto linked_pose=viewport::prepare_retained_restart(linked,recipe);
  check(linked_pose.positions.size()==3 && linked_pose.positions[0].occurrence==head_b &&
        linked_pose.positions[1].occurrence==parent_b && linked_pose.positions[2].occurrence==part_b &&
        linked.packed->space[1].node.parent==0 && linked.packed->space[2].node.parent==1 &&
        linked.packed->space[2].node.role==assembly::ScaleRole::SecondaryCompression &&
        linked_pose.positions[1].units==linked_pose.positions[2].units,
        "prior exposed parent and within-level genealogy survive round trip");

#ifdef HCP_TEST_CHECKPOINT_IO_FAULTS
  const auto prior=slurp(genealogy);
  ++state.tick;
  checkpoint_fault=CheckpointFault::DirectoryOpen;
  bool refused=false;
  try { (void)save(genealogy); } catch (const viewport::UsageError &error) {
    refused=std::string_view(error.what())=="checkpoint directory could not be opened";
  }
  checkpoint_fault=CheckpointFault::None;
  check(refused && slurp(genealogy)==prior,"directory-open refusal preserves the last instance");
  checkpoint_fault=CheckpointFault::DirectorySync;
  const auto outcome=save(genealogy);
  checkpoint_fault=CheckpointFault::None;
  check(outcome==viewport::CheckpointSave::VisibleDurabilityUnconfirmed &&
        slurp(genealogy)!=prior && viewport::read_retained_restart(genealogy).tick==state.tick,
        "directory-sync failure reports the already-visible replacement");
  check(save(genealogy)==viewport::CheckpointSave::Saved,"save retries after directory persistence failure");
#endif
}
}
int main() {
  try {
    pin_snapshot_equivalence();
    using namespace assembly;
    using viewport::Json;
    membership_fixture::Fixture f;
    auto a = f.request(f.english, 0, warm::Exposure::Aggregate);
    auto b = f.request(f.english, 1, warm::Exposure::Parts);
    const double offset = 134217728;
    a.aggregate = {{offset / 64, 0, 0}, {1.0 / 64, 0, 0}};
    b.bytes[0].initial = {{offset + 8, 0, 0}, {3, 0, 0}};
    auto logical = ActiveAssembly::assemble(normalize_letters(f.base, {a, b}), warm::new_uuid(), false)
      .focus({{GroupKind::Membership, assembly::InputText(warm::key(f.en))}});
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 1;
    ActiveSession session(settings);
    field::Parameters parameters;
    parameters.gravity = 0;
    parameters.contact_stiffness = 0;
    parameters.reach_strength = 0;
    const auto h = session.submit(logical, parameters);
    auto ctx = viewport::context(logical, h, 0, "Capture \"é\"\n\\");
    auto report = session.report(h, logical.owner());
    auto first = viewport::capture(session, logical.owner(), ctx);
    const auto plain = viewport::observe(session, logical.owner(), h);
    check(plain.intent.is_null(), "legacy intent defaults omitted");
    check(plain.response_trace.is_null(),"legacy response trace defaults omitted");
    for (const auto budget : {std::uint64_t(0),UINT64_MAX}) {
      const auto traced=viewport::observe(session,logical.owner(),h,std::nullopt,viewport::ResponseRequest{budget});
      auto value=viewport::snapshot(traced,ctx);
      check(value.at("response_trace").at("status") == "unavailable" &&
            value.at("response_trace").at("generation").is_null() &&
            value.at("response_trace").at("rows").empty(),"legacy response request remains explicitly unavailable");
      value.erase("response_trace");
      check(value == viewport::snapshot(plain,ctx) && traced.requested_readback_bytes == plain.requested_readback_bytes,
            "legacy response request leaves capture and readback unchanged");
      auto invalid=traced; invalid.response_trace["status"]="budget_refused";
      rejects([&] { viewport::snapshot(invalid,ctx); },"legacy cannot fabricate response budget refusal");
    }
    for (const auto budget : {std::uint64_t(0), UINT64_MAX}) {
      const auto diagnostic = viewport::observe(session, logical.owner(), h, viewport::IntentRequest{parameters.gravity, budget});
      auto value = viewport::snapshot(diagnostic, ctx);
      check(value["intent"]["status"] == "unavailable" && value["intent"]["generation"].is_null() &&
                value["intent"]["rows"].empty() && value["intent"]["work_limit"] == std::to_string(budget),
            "legacy request unavailable even with zero budget");
      check(diagnostic.numeric_copy_bytes == plain.numeric_copy_bytes &&
                diagnostic.requested_readback_bytes == plain.requested_readback_bytes,
            "unavailable request adds no numerical copy/readback");
      value.erase("intent");
      check(value == viewport::snapshot(plain, ctx), "request leaves native capture unchanged");
      auto stale = diagnostic;
      stale.intent["tick"] = "1";
      rejects([&] { viewport::snapshot(stale, ctx); }, "stale unavailable tick");
      stale = diagnostic; stale.intent["frame"][0] = 0;
      rejects([&] { viewport::snapshot(stale, ctx); }, "stale unavailable frame");
      stale = diagnostic; stale.intent["status"] = "budget_refused";
      rejects([&] { viewport::snapshot(stale, ctx); }, "legacy cannot claim budget refusal");
    }
    rejects([&] { viewport::observe(session, warm::new_uuid(), h, viewport::IntentRequest{1, 0}); }, "request requires owner");
    rejects([&] { viewport::observe(session, logical.owner(), h, viewport::IntentRequest{-1, 0}); }, "request rejects negative gravity");
    rejects([&] { viewport::observe(session, logical.owner(), h, viewport::IntentRequest{std::numeric_limits<double>::infinity(), 0}); }, "request rejects infinite gravity");
    check(first["capture"]["phase"] == "published_seeded", "tick-zero phase");
    check(first["frame"]["camera_target"][0] == 4, "tick-zero centroid from current groups");
    check(first["frame"]["reference"][0] == offset, "double reference kept separate");
    check(first["particles"].size() == 2 && std::size_t(report.prepared.capacity) > 2,
          "hidden alternatives and capacity slots absent");
    check(first["particles"][0]["id"] != first["particles"][1]["id"], "distinct occurrences");
    for (const auto &v : first["particles"]) {
      const auto slot = v["slot"].get<int>();
      for (int axis = 0; axis < 3; ++axis)
        check(v["position"][axis] == report.particles[(field::kPosX + axis) * report.prepared.capacity + slot],
              "current scalar coordinate fidelity");
      check(v["radius"] == report.particles[field::kRadius * report.prepared.capacity + slot], "actual radius fidelity");
      check(v["mass"] == 2 && v["exact_mass"] == "2", "mass forms");
    }
    check(first["particles"][0]["level"] != first["particles"][1]["level"], "explicit conceptual levels");
    check(Json::parse(first.dump())["capture"]["label"] == ctx.label, "Unicode/control/quote escaping");
    rejects([&] { viewport::capture(session, warm::new_uuid(), ctx); }, "owner guard");
    auto bad = ctx;
    bad.handle.generation = warm::new_uuid();
    rejects([&] { viewport::snapshot(report, bad); }, "generation mismatch");
    rejects([&] { viewport::capture(session, logical.owner(), bad); }, "stale native handle");
    bad = ctx;
    bad.occurrences.clear();
    rejects([&] { viewport::snapshot(report, bad); }, "missing exposure");
    session.tick(h, parameters);
    ctx.tick = 1;  // Only after synchronous successful tick.
    report = session.report(h, logical.owner());
    const auto moved = viewport::snapshot(report, ctx);
    check(moved["frame"]["camera_target"][0] == 6, "moving post-tick focal centroid");
    check(report.demand.focal_origin[0] == 4 && moved["frame"]["camera_target"][0] != report.demand.focal_origin[0],
          "last integration origin distinct from captured focus");
    check(moved["particles"][0]["position"] != first["particles"][0]["position"], "current rather than publication positions");
    auto modified = report;
    modified.particles[0] = std::nextafter(1.0f, 2.0f);
    modified.frame_anchor[1] = std::nextafter(1.0, 2.0);
    modified.prepared.particles[0].exact_mass = (std::uint64_t(1) << 63) + 3;
    const auto roundtrip = Json::parse(viewport::snapshot(modified, ctx).dump());
    check(roundtrip["frame"]["reference"][1].get<double>() == modified.frame_anchor[1], "f64 round trip");
    check(roundtrip["particles"][0]["exact_mass"] == "9223372036854775811", "large mass string");
    const int slot = modified.prepared.particles[0].occurrence.slot;
    auto wide_report = report;
    wide_report.numerical_profile = field::NumericalProfile::trial(48, 47);
    wide_report.particles64.assign(report.particles.begin(),
                                   report.particles.end());
    wide_report.groups64.assign(report.groups.begin(), report.groups.end());
    wide_report.determined64.assign(report.determined.begin(),
                                    report.determined.end());
    wide_report.particles.clear();
    wide_report.groups.clear();
    wide_report.determined.clear();
    const double precise = 1 + std::ldexp(1., -40);
    wide_report.particles64[slot] = precise;
    const auto wide_json =
        Json::parse(viewport::snapshot(wide_report, ctx).dump());
    check(wide_json["particles"][0]["position"][0].get<double>() == precise &&
              wide_json["numerics"]["storage_bits"] == 64 &&
              wide_json["numerics"]["body_fraction_bits"] == 48,
          "f64 report publication metadata and value round trip");
    wide_report.particles.push_back(0);
    rejects([&] { viewport::snapshot(wide_report, ctx); },
            "mixed float/double report rejected");
    modified.particles[field::kPosX * modified.prepared.capacity + slot] = std::nextafter(1.0f, 2.0f);
    const auto floats = Json::parse(viewport::snapshot(modified, ctx).dump());
    check(floats["particles"][0]["position"][0].get<float>() == std::nextafter(1.0f, 2.0f), "f32 round trip");
    modified.prepared.scales.push_back({{nullptr, 1, ScaleRole::SecondaryCompression}, 64});
    modified.prepared.scales.push_back({{nullptr, 2, ScaleRole::NamingEquivalent}, 64});
    modified.prepared.particles[0].occurrence.study_node = 3;
    check(viewport::snapshot(modified, ctx)["particles"][0]["level"] == 1, "compression/naming inherit conceptual level");
    modified = report;
    modified.particles[field::kRadius * modified.prepared.capacity + slot] = -1;
    rejects([&] { viewport::snapshot(modified, ctx); }, "negative radius");
    modified.particles[field::kRadius * modified.prepared.capacity + slot] = 0;
    check(viewport::snapshot(modified, ctx)["particles"][0]["radius"] == 0, "zero radius preserved");
    modified.particles[slot] = std::numeric_limits<float>::infinity();
    rejects([&] { viewport::snapshot(modified, ctx); }, "nonfinite coordinate");
    modified = report;
    modified.particles.pop_back();
    rejects([&] { viewport::snapshot(modified, ctx); }, "bad array shape");
    modified = report;
    modified.prepared.particles[1].occurrence.slot = slot;
    rejects([&] { viewport::snapshot(modified, ctx); }, "duplicate slots");
    modified = report;
    modified.prepared.focal_groups.clear();
    const auto legacy = viewport::snapshot(modified, ctx);
    check(legacy["frame"]["camera_target"][0] == -offset && legacy["frame"]["target_kind"] == "legacy_origin", "explicit legacy origin");
    modified.prepared.particles.clear();
    ctx.occurrences.clear();
    check(viewport::snapshot(modified, ctx)["particles"].empty(), "empty exposed study");
    const auto revised = logical.revise({});
    const auto refreshed = session.refresh(h, revised, parameters);
    rejects([&] { viewport::capture(session, logical.owner(), viewport::context(logical, h, 1, "old")); }, "refreshed native generation rejects old capture");
    rejects([&] { viewport::observe(session, logical.owner(), h, viewport::IntentRequest{1, 0}); }, "request rejects refreshed generation");
    const auto fresh = viewport::capture(session, logical.owner(), viewport::context(revised, refreshed, 0, "new"));
    check(fresh["capture"]["tick"] == "0" && fresh["frame"]["camera_target"][0] == 4, "refreshed generation gets seeded focus and new capture counter");
    // Atomic latest-file writer: exact final content, no temporary left, never a partial read.
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / ("hcp-viewport-atomic-" + std::to_string(getpid()));
    struct Cleanup {  // Removes the directory even when a check throws.
      fs::path path;
      ~Cleanup() { std::error_code ignored; fs::remove_all(path, ignored); }
    } cleanup{dir};
    fs::remove_all(dir);
    fs::create_directories(dir);
    const auto latest = (dir / "latest.json").string();
    auto entries = [&] { std::vector<std::string> n; for (const auto &e : fs::directory_iterator(dir)) n.push_back(e.path().filename()); return n; };
    auto make_doc = [](int generation) {
      Json v{{"generation", generation}, {"cells", Json::array()}};
      for (int i = 0; i < 4000; ++i) v["cells"].push_back({{"g", generation}, {"i", i}, {"text", "é\"\n\\"}});
      return v;
    };
    viewport::write_atomic(latest, make_doc(1));
    check(entries() == std::vector<std::string>({"latest.json"}), "first atomic write leaves only the target");
    check(slurp(latest) == make_doc(1).dump(2) + "\n", "exact atomic content");
    viewport::write_atomic(latest, make_doc(2));
    check(entries() == std::vector<std::string>({"latest.json"}) && Json::parse(slurp(latest)) == make_doc(2), "replacement leaves only the final content");
    std::atomic<bool> done{false};
    std::atomic<int> reads{0}, torn{0};
    const Json doc_a = make_doc(3), doc_b = make_doc(4), doc_c = make_doc(2);
    std::thread reader([&] {
      while (!done) {
        const auto text = slurp(latest);
        if (text.empty()) { ++torn; continue; }
        const auto v = Json::parse(text, nullptr, false);
        if (v.is_discarded() || (v != doc_a && v != doc_b && v != doc_c)) ++torn;
        ++reads;
      }
    });
    struct Join {  // A throwing write must not leave a joinable thread behind.
      std::atomic<bool> &stop;
      std::thread &thread;
      ~Join() { stop = true; if (thread.joinable()) thread.join(); }
    } join{done, reader};
    for (int i = 0; i < 150; ++i) viewport::write_atomic(latest, i % 2 ? doc_a : doc_b);
    done = true;
    reader.join();
    check(reads > 0 && torn == 0, "concurrent reader never observes partial content");
    check(entries() == std::vector<std::string>({"latest.json"}), "no temporary after repeated writes");
    fs::remove(latest);
    fs::create_directory(latest);  // A directory target makes the rename fail.
    rejects([&] { viewport::write_atomic(latest, doc_a); }, "failed rename reported");
    check(entries() == std::vector<std::string>({"latest.json"}), "failed write removes its temporary");
    rejects([&] { viewport::write_atomic((dir / "missing" / "latest.json").string(), doc_a); }, "missing directory reported");
    retained_checkpoint_size(dir, f);
    mixed_checkpoint_selection(dir, f);
    const auto composed_owner=warm::new_uuid();
    auto incomplete=composed_fixture::single_level_cover(warm::new_uuid(),composed_owner,warm::new_uuid());
    incomplete.selections.front().parts={{7,{0}}};
    const auto incomplete_source=assembly::ActiveAssembly::assemble(std::move(incomplete),composed_owner,false);
    viewport::CompletedState incomplete_state;
    incomplete_state.report.handle.study=incomplete_source.study();
    incomplete_state.report.prepared.particles.resize(1);
    const auto missing_cover=(dir/"missing-cover.v5").string();
    bool refused_cover=false;
    try {
      const auto &recipe=incomplete_source.shared_recipe();
      viewport::save_retained_restart(missing_cover,incomplete_state,recipe,recipe.ref,0.1,0,
          viewport::PopulationCheckpoint::Packed,&incomplete_source);
    } catch (const viewport::UsageError &error) {
      refused_cover=std::string_view(error.what())=="checkpoint disclosure does not cover the pinned composition";
    }
    check(refused_cover && !fs::exists(missing_cover),"composed save refuses an uncovered source before publication");
    const auto explicit_source=incomplete_source.with_composed_field_formulas({});
    const auto existing=(dir/"mixed-first.packed").string();
    const auto original=slurp(existing);
    const auto &recipe=explicit_source.shared_recipe();
    bool refused_surface=false;
    try {
      viewport::save_retained_restart(existing,incomplete_state,recipe,recipe.ref,0.1,0,
          viewport::PopulationCheckpoint::Packed,&explicit_source);
    } catch (const viewport::UsageError &error) {
      refused_surface=std::string_view(error.what())=="V5 cannot save an explicit composed surface";
    }
    check(refused_surface && !original.empty() && slurp(existing)==original,
          "explicit surface save refuses before replacing an existing checkpoint");
    fs::remove_all(dir);
    std::cout << checks << " viewport snapshot checks passed\n";
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "viewport snapshot test: " << e.what() << '\n';
    return 1;
  }
}
