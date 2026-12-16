#include "capture_options.h"
#include "signal_guard.h"
#include "snapshot.h"
#include "prepared_letter_profile.h"
#include "live_study.h"
#include "live_restart.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <set>
#include <thread>
#include <tuple>

#include "shared_manager.h"

namespace {
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point start) {
  return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
std::string env(const char *name) {
  const char *v = std::getenv(name);
  if (!v || !*v) throw std::invalid_argument(std::string("missing ") + name);
  return v;
}
warm::ObjectKey object(const std::string &s) {
  const auto address = codec::decode_token_id(s);
  if (!address) throw std::invalid_argument("invalid fixture address");
  return {{}, *address};
}
struct ColdSourceHashes {
  std::string core;
  std::string linguistics;
};
const ColdSourceHashes retained_source_hashes{
    "f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121",
    "9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296"};
struct WarmContext {
  warm::Uuid instance;
  std::optional<std::pair<warm::BundleRef,warm::BundleRef>> publications;
  std::optional<warm::BundleRef> composed;
  std::optional<ColdSourceHashes> cold_source_hashes;
  std::optional<warm::BundleRef> seed;
  std::vector<warm::DefinitionSeed> definition_seeds;
};
std::optional<WarmContext> configured_warm_context() {
  const auto *setting = std::getenv("HCP_RETAINED_WARM_CONTEXT");
  if (!setting) return std::nullopt;
  try {
    const auto config = viewport::Json::parse(setting);
    const auto uuid = [](const viewport::Json &value) {
      auto id = warm::Uuid(value.get<std::string>());
      if (id.nil()) throw warm::Error("empty warm identity");
      return id;
    };
    const auto ref = [&](const viewport::Json &value) -> warm::BundleRef {
      return {uuid(value.at("selection")),uuid(value.at("revision"))};
    };
    WarmContext context{};
    context.instance=uuid(config.at("instance"));
    if (config.contains("catalogue") || config.contains("recipe")) {
      auto catalogue = ref(config.at("catalogue"));
      auto recipe = ref(config.at("recipe"));
      if (catalogue.selection==recipe.selection) throw warm::Error("duplicate warm selection");
      context.publications.emplace(std::move(catalogue),std::move(recipe));
    }
    if (config.contains("composed_recipe")) {
      if (context.publications) throw warm::Error("multiple warm publication modes");
      context.composed=ref(config.at("composed_recipe"));
    }
    if (config.contains("seed_recipe")) {
      if (!context.composed) throw warm::Error("seed pin requires a composed publication");
      context.seed=ref(config.at("seed_recipe"));
    }
    if (config.contains("definition_seeds")) {
      const auto &seeds = config.at("definition_seeds");
      if (!context.composed || !seeds.is_array())
        throw warm::Error("definition seeds require a composed publication");
      for (const auto &row : seeds) {
        const auto &exponent = row.at("exponent");
        if (!exponent.is_number_integer() || exponent.get<double>() < INT8_MIN ||
            exponent.get<double>() > INT8_MAX || !row.at("offsets").is_array())
          throw warm::Error("invalid definition seed grid");
        std::vector<warm::ConnectorOffset> offsets;
        for (const auto &position : row.at("offsets")) {
          if (!position.is_array() || position.size()!=3)
            throw warm::Error("seed offset requires three components");
          offsets.push_back(position.get<warm::ConnectorOffset>());
        }
        context.definition_seeds.emplace_back(
            warm::ToolRef{object(row.at("definition").get<std::string>()), uuid(row.at("revision"))},
            exponent.get<std::int8_t>(), offsets);
      }
    }
    if (config.contains("cold_source_hashes")) {
      if (context.publications || context.composed)
        throw warm::Error("source hashes require a fresh cold publication");
      const auto &hashes=config.at("cold_source_hashes");
      context.cold_source_hashes=ColdSourceHashes{hashes.at("core").get<std::string>(),
                                                hashes.at("linguistics").get<std::string>()};
    }
    return context;
  } catch (const std::exception &) {
    throw viewport::UsageError("invalid HCP_RETAINED_WARM_CONTEXT");
  }
}

assembly::ActiveAssembly bind_composed_surface(const assembly::ActiveAssembly &source,
                                               const std::string &path) {
  std::ifstream input(path);
  if (!input) throw viewport::UsageError("could not open composed surface file");
  try {
    using viewport::Json;
    const auto declaration=Json::parse(input);
    const auto pin=[](const Json &row) -> warm::ToolRef {
      const auto key=row.at("definition").get<std::string>();
      const auto split=key.find('/');
      if (split==std::string::npos || !warm::Uuid(key.substr(0,split)).nil())
        throw warm::Error("composed surface requires a shared definition");
      return {object(key.substr(split+1)),warm::Uuid(row.at("revision").get<std::string>())};
    };
    const auto level=[](const Json &row) {
      const auto &value=row.at("level_node");
      if (!value.is_number_integer() || value.get<std::uint64_t>()>INT_MAX)
        throw warm::Error("invalid composed level");
      return value.get<int>();
    };
    const auto array=[](const Json &value) -> const Json & {
      if (!value.is_array()) throw warm::Error("expected composed surface array");
      return value;
    };
    std::vector<assembly::ComposedFieldFormula> formulas;
    for (const auto &row : array(declaration.at("formulas"))) {
      assembly::ComposedFieldFormula formula{pin(row),level(row),row.value("use",std::string{}),{}};
      for (const auto &use : array(row.at("parents")))
        formula.parent_uses.push_back(use.is_null() ? std::nullopt : std::optional{use.get<std::string>()});
      formulas.push_back(std::move(formula));
    }
    std::optional<std::vector<assembly::ComposedFieldFocus>> focus;
    if (declaration.contains("focus")) {
      auto &targets=focus.emplace();
      for (const auto &row : array(declaration.at("focus"))) {
        targets.push_back({pin(row),level(row),row.at("use").get<std::string>()});
      }
    }
    return source.with_composed_field_formulas(std::move(formulas),std::move(focus));
  } catch (const viewport::Json::exception &) {
    throw viewport::UsageError("invalid composed surface JSON");
  } catch (const std::invalid_argument &) {
    throw viewport::UsageError("invalid composed surface definition address");
  } catch (const warm::Error &) {
    throw viewport::UsageError("composed surface does not match the pinned study definitions and roles");
  }
}

using CatalogueRoots = std::vector<std::pair<std::uint64_t,warm::ToolRef>>;
CatalogueRoots catalogue_roots(const warm::Bundle &bundle) {
  CatalogueRoots roots;
  for (const auto &row : bundle.structural_occurrences) {
    if (!row.id.path.empty()) continue;
    const auto tool = std::find_if(bundle.tools.begin(),bundle.tools.end(),
        [&](const auto &definition) { return definition.ref.object==row.definition; });
    if (tool==bundle.tools.end()) throw warm::Error("catalogue root unavailable");
    roots.emplace_back(row.id.entry,tool->ref);
  }
  return roots;
}
void offer_catalogue(const viewport::LiveStudyInput &input, const warm::BundleRef &catalogue,
                     const CatalogueRoots &roots) {
  auto available = viewport::Json::array();
  for (const auto &[entry,ref] : roots)
    available.push_back({{"definition",warm::key(ref.object)},{"revision",ref.revision.str()},{"entry",entry}});
  viewport::write_live_event(input,{{"command","catalogue_available"},
      {"selection",catalogue.selection.str()},{"revision",catalogue.revision.str()},
      {"catalogue",std::move(available)}});
}

int run_selected_catalogue(const viewport::LiveStudyInput &input, warm::SharedManager &manager,
    warm::Bundle selected, viewport::Pin &study_pin, const warm::BundleRef &catalogue,
    const warm::Uuid &owner, const viewport::RetainedRestart *saved,
    std::optional<warm::Exposure> exposure, std::optional<std::uint64_t> chosen,
    Clock::time_point acquisition_started, double selection_wait_ms,
    std::optional<CatalogueRoots> warm_offer = std::nullopt,
    std::optional<assembly::PreparedRestart> seed = std::nullopt,
    std::shared_ptr<const warm::StartingGeometry> starting_geometry = {}) {
  using namespace warm;
  const auto selection = selected.ref;
  const auto roots = selected.selections.size();
  const bool composed = selected.recipe_version == 3;
  const bool point_selection = chosen && selected.focal_fields.empty();
  const auto initial_exposure = point_selection ? std::optional{Exposure::Aggregate} : exposure;
  int code = 0;
  std::exception_ptr failure;
  try {
    if (!input.commands.stopped()) {
      auto logical = assembly::ActiveAssembly::assemble(std::move(selected),owner,false,{},
          saved ? saved->study : Uuid{},
          initial_exposure ? assembly::MembershipBasis::ExposedAndOwning : assembly::MembershipBasis::OwningLetter,
          starting_geometry);
      if (input.composed_surface) logical=bind_composed_surface(logical,*input.composed_surface);
      auto request = [&] {
        if (saved && !seed)
          return viewport::retained_restart_submission(
              std::make_shared<const assembly::ActiveAssembly>(std::move(logical)),*saved,input.path,
              field::PreparedMotion::DirectTarget,input.response,input.rounding);
        if (initial_exposure || composed) {
          const std::vector<std::uint64_t> live = point_selection ? std::vector{*chosen}
                                                                : std::vector<std::uint64_t>{};
          return viewport::retained_population_submission(
              std::make_shared<const assembly::ActiveAssembly>(std::move(logical)),input.path,
              input.insertion_slots,initial_exposure,field::PreparedMotion::DirectTarget,
              field::NumericalProfile::retained(input.rounding),{},point_selection ? &live : nullptr,
              composed,input.response);
        }
        auto aggregate = std::make_shared<const assembly::ActiveAssembly>(logical.expose_all(Exposure::Aggregate));
        return viewport::editable_retained_catalogue_submission(std::move(aggregate),*chosen,input.path);
      }();
      if (seed) request.restart=std::move(seed);
      auto live_input=input;
      if (saved && !live_input.dt) live_input.dt=saved->dt;
      if (saved && saved->population) live_input.insertion_slots=saved->population->insertion_slots;
      viewport::Json metadata{{"kind",(composed || warm_offer)
               ? "retained_warm_to_active" : "retained_cold_to_warm_to_active"},
           {"profile",composed ? "retained-composed" : initial_exposure ? "retained-population" : "retained-catalogue"},
           {"catalogue_selection",catalogue.selection.str()},{"catalogue_revision",catalogue.revision.str()},
           {"selection",selection.selection.str()},{"revision",selection.revision.str()}};
      if (starting_geometry && !starting_geometry->usage().empty()) {
        auto definitions = viewport::Json::array();
        for (const auto &use : starting_geometry->usage())
          definitions.push_back({{"definition",warm::address_text(use.definition.object.address)},
              {"revision",use.definition.revision.str()},{"consumers",use.consumers},
              {"component_bits",use.component_bits},{"payload_bytes",use.payload_bytes},
              {"metadata_bytes",use.metadata_bytes}});
        metadata["definition_seeds"] = {{"definitions",std::move(definitions)},
            {"connectors",starting_geometry->connector_count()},
            {"connector_bytes",starting_geometry->connector_bytes()}};
      }
      if (initial_exposure || composed) {
        metadata["acquisition_and_staging_ms"] = ms(acquisition_started)-selection_wait_ms;
        metadata["requested_roots"] = roots;
      }
      if (warm_offer) {
        offer_catalogue(input,catalogue,*warm_offer);
        warm_offer.reset();
      }
      code = viewport::run_live_study(live_input,std::move(request),"Retained catalogue",metadata,
          {},{},saved ? std::optional(saved->tick) : std::nullopt);
    }
  } catch (const field::CapacityError &e) {
    if (!initial_exposure && !composed) failure=std::current_exception();
    else {
      viewport::write_live_event(input,{{"command","create"},{"status","capacity_exhausted"},
          {"requested_roots",roots},{"failure",{{"budget",field::budget_name(e.failure.budget)},
              {"required",e.failure.required},{"capacity",e.failure.capacity}}}});
      code=1;
    }
  } catch (...) { failure=std::current_exception(); }
  study_pin.release();
  if (failure) std::rethrow_exception(failure);
  viewport::write_live_event(input,{{"command","recipe_release"},
      {"acquisitions",manager.activity().acquisitions},{"releases",manager.activity().releases}});
  return code;
}

int run_catalogue(const viewport::LiveStudyInput &input, warm::SharedManager &manager,
                  const warm::SharedTicket &catalogue, const warm::Uuid &owner,
                  const std::optional<viewport::RetainedRestart> &saved,
                  std::optional<warm::Exposure> exposure, Clock::time_point acquisition_started,
                  bool composed = false) {
  using namespace warm;
  const auto catalogue_consumer = new_uuid();
  auto [acquired,pin] = viewport::acquire_guarded(
      [&] { return manager.acquire(catalogue,catalogue_consumer); },
      [&] { manager.release(catalogue,catalogue_consumer); });
  if (composed && acquired.bundle.recipe_version!=3)
    throw viewport::UsageError("configured composed publication requires warm recipe v3");
  const auto declarations = catalogue_roots(acquired.bundle);
  std::vector<ToolRef> roots;
  for (const auto &[entry,ref] : declarations) roots.push_back(ref);
  offer_catalogue(input,catalogue.ref(),declarations);

  std::optional<std::uint64_t> chosen;
  bool opened = saved.has_value();
  const auto waiting = Clock::now();
  std::string line;
  while (!opened && input.commands.read_line(line)) {
    std::istringstream words(line);
    std::string command, definition, revision, extra;
    if (!(words>>command) || command[0]=='#') continue;
    if (command=="quit" && !(words>>extra)) break;
    const char *status = "invalid_input";
    if (command=="open" && (exposure || composed)) {
      if (!(words>>extra)) {
        opened = true;
        status = "ok";
      }
    } else if (command=="open" && (words>>definition>>revision) && !(words>>extra)) {
      try {
        const Uuid exact(revision);
        for (const auto &[entry,pin] : declarations)
          if (pin.revision==exact && key(pin.object)==definition) {
            chosen = entry;
            break;
          }
        opened = chosen.has_value();
        status = opened ? "ok" : "unavailable";
      } catch (const Error &) {}
    }
    viewport::write_live_event(input,{{"command","open"},{"status",status}});
  }
  const auto selection_wait_ms = ms(waiting);
  if (!opened || input.commands.stopped()) {
    pin.release();
    return 0;
  }

  if (composed) {
    std::optional<assembly::PreparedRestart> seed;
    if (input.transfer_seed) {
      if (!saved) throw viewport::UsageError("seed transfer requires a saved pose");
      const auto source_ticket=manager.configured_ticket(saved->recipe);
      const auto source_consumer=new_uuid();
      auto [original,source_pin]=viewport::acquire_guarded(
          [&] { return manager.acquire(source_ticket,source_consumer); },
          [&] { manager.release(source_ticket,source_consumer); });
      seed=viewport::transfer_folded_seed(*saved,original.bundle,acquired.bundle);
      source_pin.release();
    }
    return run_selected_catalogue(input,manager,std::move(acquired.bundle),pin,
        catalogue.ref(),owner,saved ? &*saved : nullptr,{}, {},acquisition_started,selection_wait_ms,
        std::nullopt,std::move(seed),std::move(acquired.starting_geometry));
  }
  auto recipe = std::move(acquired.bundle);
  recipe.ref = saved ? saved->recipe : BundleRef{new_uuid(),new_uuid()};
  recipe.tools.clear();
  const auto selection = manager.publish_selection(catalogue,catalogue_consumer,std::move(recipe),roots);
  const auto consumer = new_uuid();
  auto [selected,study_pin] = viewport::acquire_guarded(
      [&] { return manager.acquire(selection,consumer); },
      [&] { manager.release(selection,consumer); });
  pin.release();
  return run_selected_catalogue(input,manager,std::move(selected.bundle),study_pin,catalogue.ref(),owner,
      saved ? &*saved : nullptr,exposure,chosen,acquisition_started,selection_wait_ms);
}

int run_warm_catalogue(const viewport::LiveStudyInput &input, const WarmContext &context,
    const viewport::RetainedRestart &saved, const warm::Uuid &actor, const warm::Uuid &owner,
    Clock::time_point acquisition_started, const std::vector<std::string> &requested_letters) {
  using namespace warm;
  const auto &[catalogue_ref,recipe_ref] = *context.publications;
  if (saved.catalogue.selection!=catalogue_ref.selection || saved.catalogue.revision!=catalogue_ref.revision ||
      saved.recipe.selection!=recipe_ref.selection || saved.recipe.revision!=recipe_ref.revision)
    throw viewport::UsageError("checkpoint publications differ from the configured warm authority");
  Toolbox store(env("HCP_WARM_TEST_CONNINFO"),{actor,context.instance,WriterRole::Reader});
  SharedManager manager(store,{object("00"),object("02")},{},{catalogue_ref,recipe_ref});
  const auto acquire = [&](const SharedTicket &ticket, const Uuid &consumer) {
    try {
      return manager.acquire(ticket,consumer);
    } catch (const warm::Error &) {
      throw viewport::UsageError("configured warm publication is unavailable under the owning instance and current source epochs");
    }
  };
  const auto catalogue = manager.configured_ticket(saved.catalogue);
  const auto selection = manager.configured_ticket(saved.recipe);
  const auto catalogue_consumer = new_uuid(), study_consumer = new_uuid();
  auto [selected_bundle,study_pin,declarations] = [&] {
    auto [catalogued,catalogue_pin] = viewport::acquire_guarded(
        [&] { return acquire(catalogue,catalogue_consumer); },
        [&] { manager.release(catalogue,catalogue_consumer); });
    auto [selected,study_pin] = viewport::acquire_guarded(
        [&] { return acquire(selection,study_consumer); },
        [&] { manager.release(selection,study_consumer); });
    viewport::verify_retained_catalogue(saved,catalogued.bundle,requested_letters);
    auto declarations = catalogue_roots(catalogued.bundle);
    catalogue_pin.release();
    return std::tuple{std::move(selected.bundle),std::move(study_pin),std::move(declarations)};
  }();
  return run_selected_catalogue(input,manager,std::move(selected_bundle),study_pin,catalogue.ref(),owner,
      &saved,saved.exposure,std::nullopt,acquisition_started,0,std::move(declarations));
}
}
static int run_capture(const viewport::Options &options, const viewport::LiveStudyInput *live = nullptr,
                       const std::vector<std::string> &letters = {},
                       const std::optional<std::string> &focus_byte = {},
                       const std::optional<viewport::RetainedRestart> &saved = {},
                       std::optional<warm::Exposure> exposure = {}) {
  try {
    using namespace warm;
    using namespace assembly;
    // From here (argument parsing is over) a first SIGINT/SIGTERM is only noted, with no masking,
    // so a hung start-up or stalled acquire still ends on a second signal. Setup and the current
    // tick finish, then the final capture, release and exit 0.
    if (!live) viewport::install_stop_handlers();
    if (!live) std::filesystem::create_directories(options.output);
    engine::InstanceSettings settings;
    settings.cuda = options.cuda;
    settings.read_environment = false;
    settings.cpu_threads = options.cpu_threads;
    // Started before any database work. The engine's own error (for example CUDA requested
    // on a CPU-only Taichi build) carries no deployment details and is the actionable
    // failure: no CPU fallback.
    std::unique_ptr<ActiveSession> started;
    if (!live) {
      try {
        started = std::make_unique<ActiveSession>(settings);
      } catch (const std::exception &e) {
        std::cerr << "viewport letter capture failed: engine startup: " << e.what() << '\n';
        return 1;
      }
      // A CUDA-enabled build can start a CPU runtime when a device is missing.
      // Verify the actual backend before opening the retained sources.
      if (started->on_cuda() != settings.cuda) {
        std::cerr << "viewport letter capture failed: requested backend " << (settings.cuda ? "cuda" : "cpu")
                  << " but the engine runs on " << (started->on_cuda() ? "cuda" : "cpu")
                  << (settings.cuda ? " (no CUDA driver or device available); no fallback is permitted\n" : "\n");
        return 1;
      }
    }
    const auto started_acquisition = Clock::now();
    const auto actor = new_uuid(), owner = new_uuid();
    auto context = live ? configured_warm_context() : std::nullopt;
    if (live && live->composed_surface && (!context || !context->composed))
      throw viewport::UsageError("--composed-surface requires a configured composed warm publication");
    if (live && (live->transfer_seed || live->response!=field::RetainedResponse::CentreOffset) &&
        (!context || !context->composed))
      throw viewport::UsageError("centroid streams and seed transfer require an exact composed publication");
    if (live && live->rounding==field::RetainedRounding::Directional && (!context || !context->composed))
      throw viewport::UsageError("directional rounding requires a composed retained publication");
    if (context && context->composed) {
      if (!letters.empty() || focus_byte || exposure || live->insertion_slots)
        throw viewport::UsageError("composed admission uses the configured warm publication");
      const auto same_pin=[](const BundleRef &a,const BundleRef &b) {
        return a.selection==b.selection && a.revision==b.revision;
      };
      const auto &expected=live->transfer_seed ? context->seed : context->composed;
      if (saved && (!saved->composed() || !expected || !same_pin(saved->recipe,*expected)))
        throw viewport::UsageError("checkpoint publication differs from the configured warm authority");
      Toolbox store(env("HCP_WARM_TEST_CONNINFO"),{actor,context->instance,WriterRole::Reader});
      std::vector<BundleRef> allowed{*context->composed};
      if (live->transfer_seed && expected && !same_pin(*expected,*context->composed))
        allowed.push_back(*expected);
      SharedManager manager(store,{object("00"),object("02")},{},std::move(allowed),
          std::move(context->definition_seeds));
      return run_catalogue(*live,manager,manager.configured_ticket(*context->composed),owner,
          saved,{},started_acquisition,true);
    }
    if (context && context->publications) {
      if (!saved || !saved->compact)
        throw viewport::UsageError("configured warm publications require a compact population checkpoint");
      return run_warm_catalogue(*live,*context,*saved,actor,owner,started_acquisition,letters);
    }
    if (options.prepared_english_pair)
      for (const auto *name : {"HCP_WARM_TEST_CONNINFO", "HCP_CORE_TEST_CONNINFO", "HCP_LING_TEST_CONNINFO"}) {
        const auto *value = std::getenv(name);
        if (!value || !*value) {
          std::cerr << "prepared capture acquisition unavailable: missing " << name << '\n';
          return 1;
        }
      }
    const auto instance = context ? context->instance : new_uuid();
    const auto epoch = new_uuid();
    const auto conn = env("HCP_WARM_TEST_CONNINFO");
    Toolbox store(conn, {actor, instance, WriterRole::Manager});
    if (options.prepared_english_pair && store.schema_version() < 2) {
      std::cerr << "prepared capture acquisition unavailable: owned warm schema v2 required; migration is explicit\n";
      return 1;
    }
    ColdReader core(env("HCP_CORE_TEST_CONNINFO")), ling(env("HCP_LING_TEST_CONNINFO"));
    if (!core.read_only() || !ling.read_only()) throw Error("read-only sources required");
    const auto &hashes = context && context->cold_source_hashes
        ? *context->cold_source_hashes : retained_source_hashes;
    const auto setup = live ? Administrator::Setup::Fresh : Administrator::Setup::Configure;
    Administrator admin(conn);
    admin.configure({{object("00"), BindingKind::Shared, epoch, new_uuid(), "retained-core",
                       hashes.core, {actor}},
                     {object("02"), BindingKind::Shared, epoch, new_uuid(), "retained-linguistics",
                       hashes.linguistics, {actor}}}, setup);
    SharedManager manager(store, {object("00"), object("02")}, [&](const ObjectKey &o) {
      return address_text(o.address).substr(0, 2) == "00" ? core.read(o.address) : ling.read(o.address);
    });
    const bool point_catalogue = exposure || (!letters.empty() && !focus_byte &&
                                                 (!saved || saved->population));
    std::map<ObjectKey, Tool> tools;
    std::function<ToolRef(ObjectKey)> follow = [&](ObjectKey key) -> ToolRef {
      if (tools.count(key)) return tools.at(key).ref;
      const auto record = manager.read(key);
      if (!record) {
        if (point_catalogue) throw viewport::PreparedLetterProfileError(
            "required retained endpoint absent at "+address_text(key.address));
        throw Error("required retained letter endpoint absent");
      }
      Tool t{{key, new_uuid()}, epoch, options.retained_memberships ? "viewport-prepared-retained-english-pair" :
              options.prepared_english_pair ? "viewport-prepared-english-pair" : "viewport-letter-capture-v1", std::optional<RecipeText>(record->notation),
              record->mass, {}, {}, actor};
      tools.emplace(key, t);
      for (const auto &p : record->parents) {
        auto ref = follow({{}, p.address});
        if (!tools.at(ref.object).mass) throw Error("missing parent contribution");
        t.parents.push_back({ref, p.ordinal, p.stored_mass, *tools.at(ref.object).mass});
      }
      if (point_catalogue || address_text(key.address).substr(0, 2) == "02")
        for (const auto &m : record->member_of) t.member_of.push_back(follow({{}, m}));
      tools.at(key) = t;
      return t.ref;
    };
    std::vector<ToolRef> catalogue;
    std::set<ObjectKey> unique_letters;
    for (const auto &address : letters) {
      const auto key = object(address);
      if (!unique_letters.insert(key).second)
        throw viewport::PreparedLetterProfileError("duplicate retained catalogue letter");
      catalogue.push_back(follow(key));
    }
    const auto english = catalogue.empty() ? follow(object("02.00.00.00.03")) : catalogue.front();
    const auto french = options.prepared_english_pair ? english : follow(object("02.01.00.00.03"));
    const auto dutch = options.prepared_english_pair ? english : follow(object("02.00.20.00.1W"));
    Bundle definitions;
    definitions.ref = {new_uuid(), new_uuid()};
    definitions.owner = instance;
    definitions.creator = actor;
    for (const auto &[key, t] : tools) {
      definitions.tools.push_back(t);
      if (t.mass && *t.mass >= 2)
        definitions.geometry.push_back({key, {}, {{{}, !options.prepared_english_pair && key == dutch.object ? 0.25 : 0.125}}});
    }
    auto recipe = [&] {
      if (point_catalogue) {
        std::vector<StructuralLetterRequest> requests;
        // Both alternatives use the same parts-capable recipe. The prepared
        // owner selects its initial exposure independently of that layout.
        for (const auto &root : catalogue)
          requests.push_back({requests.size()+1,root,warm::Exposure::Parts});
        return normalize_structural_letters(std::move(definitions),requests);
      }
      if (!catalogue.empty())
        return viewport::retained_catalogue_recipe(definitions,catalogue,
            focus_byte ? std::optional(object(*focus_byte)) : std::nullopt);
      if (options.retained_memberships) return viewport::prepared_retained_english_pair(definitions,english);
      if (options.prepared_english_pair) return viewport::prepared_english_pair(definitions,english);
      // Test geometry and placements are supplied, not inferred from cold records.
      std::vector<LetterRequest> requests;
      for (std::uint64_t entry = 0; entry < 8; ++entry) {
        const auto ref = entry < 2 ? english : entry < 4 ? french : dutch;
        const bool parts = entry % 2 == 1;
        LetterRequest r{entry, ref, parts ? warm::Exposure::Parts : warm::Exposure::Aggregate,
          {{double(entry / 2) * 0.8 - 1.2, double(entry % 2), 0}, {}}, {}};
        // Expand only the source's ordered character/byte construction.
        const auto &letter = tools.at(ref.object);
        int index = 0;
        for (const auto &p : letter.parents) {
          const auto &character = tools.at(p.target.object);
          const auto bytes = *character.mass == 2 ? 1 : character.parents.size();
          for (std::size_t j = 0; j < bytes; ++j, ++index)
            r.bytes.push_back({{p.ordinal, std::uint32_t(j)},
               {{double(entry / 2) * 40 - 60 + index * 2.0, 10.0 + entry * 3.0, index % 2 ? 1.0 : -1.0}, {0.01, 0, 0}}});
        }
        requests.push_back(std::move(r));
      }
      return normalize_letters(definitions, requests);
    }();
    if (saved) viewport::rebind_retained_revisions(*saved,recipe);
    const auto ticket = manager.publish(recipe);
    if (live && !catalogue.empty())
      return run_catalogue(*live,manager,ticket,owner,saved,exposure,started_acquisition);
    if (live) {
      const auto &ref = ticket.ref();
      viewport::write_live_event(*live,{{"command","recipe_available"},
          {"selection",ref.selection.str()},{"revision",ref.revision.str()}});
      std::string line;
      bool selected = false;
      while (live->commands.read_line(line)) {
        std::istringstream words(line);
        std::string command, selection, revision, trailing;
        if (!(words >> command) || command[0] == '#') continue;
        if (command == "quit" && !(words >> trailing)) return 0;
        const char *status = "invalid_input";
        if (command == "open" && (words >> selection >> revision) && !(words >> trailing)) {
          try {
            const BundleRef requested{Uuid(selection),Uuid(revision)};
            selected = requested.selection == ref.selection && requested.revision == ref.revision;
            status = selected ? "ok" : "unavailable";
          } catch (const warm::Error &) {}
        }
        viewport::write_live_event(*live,{{"command","open"},{"status",status}});
        if (selected) break;
      }
      if (!selected || live->commands.stopped()) return 0;
    }
    const auto consumer = new_uuid();
    // acquire commits the persistent lease before it returns. The handlers are already installed,
    // so a first signal anywhere in that window only sets the flag; the guard is built as soon as
    // acquire returns, setup finishes, the tick-0 capture is the final capture and the pin is
    // released.
    auto [pinned, pin] = viewport::acquire_guarded(
      [&] { return manager.acquire(ticket, consumer); }, [&] { manager.release(ticket, consumer); });
    const auto &pinned_bundle = pinned.bundle;
    auto logical_pin = std::make_shared<const ActiveAssembly>([&] {
      auto input = ActiveAssembly::assemble(pinned_bundle, owner, false);
      if (options.prepared_english_pair) return input;
      return input.focus({{GroupKind::SiblingDefinition, assembly::InputText(key(english.object))}});
    }());
    const auto &logical = *logical_pin;
    if (live) {
      int code = 0;
      std::exception_ptr failure;
      try {
        if (!live->commands.stopped()) {
          auto request = viewport::editable_retained_english_pair_submission(logical_pin,english,live->path);
          code = viewport::run_live_study(*live,std::move(request),
              "Retained English pair",{{"kind","retained_cold_to_warm_to_active"},
              {"profile","prepared-retained-english-pair"},
              {"selection",ticket.ref().selection.str()},{"revision",ticket.ref().revision.str()}},
              1.5,2);
        }
      } catch (...) {
        // The runner's native session has unwound before the checked release.
        failure = std::current_exception();
      }
      pin.release();
      if (failure) std::rethrow_exception(failure);
      viewport::write_live_event(*live,{{"command","recipe_release"},
          {"acquisitions",manager.activity().acquisitions},{"releases",manager.activity().releases}});
      return code;
    }
    ActiveSession &session = *started;
    field::Parameters parameters;
    parameters.dt = float(options.dt);
    field::Parameters64 wide_parameters;
    wide_parameters.dt = options.dt;
    const auto handle = [&] {
      if (!options.prepared_english_pair) return session.submit(logical, parameters);
      auto request = options.retained_memberships
        ? viewport::prepared_retained_english_pair_submission(logical_pin,english)
        : viewport::prepared_english_pair_submission(logical_pin,english);
      auto result = session.submit_prepared(std::move(request),owner);
      if (!result.handle) {
        std::cerr << "prepared capture admission refused: plan=" << int(result.preparation_status)
                  << " publication=" << int(result.publication.status)
                  << " budget=" << field::budget_name(result.failure.budget) << '\n';
        throw Error("prepared admission refused");
      }
      return *result.handle;
    }();
    viewport::Json evidence{{"backend", session.on_cuda() ? "native_cuda" : "native_cpu"}, {"requested_ticks", options.ticks},
      {"dt", options.dt}, {"cpu_threads", settings.cpu_threads.value_or(0)},
      {"every", options.every ? viewport::Json(options.every) : viewport::Json()}, {"pace_ms", options.pace_ms},
      {"source_calls", manager.activity().source_calls}};
    const auto profile_name = options.retained_memberships ? "prepared-retained-english-pair" : "prepared-english-pair";
    if (options.prepared_english_pair) evidence["study_profile"] = profile_name;
    std::uint64_t completed = 0, count = 0;
    viewport::Json first, last;  // Evidence keeps only the first and last captures: bounded for long runs.
    std::optional<Clock::time_point> previous;
    // Returns true when this capture is the last: ticks done, or a stop signal seen (also while pacing).
    const auto capture = [&](bool final) {
      if (previous && options.pace_ms)
        for (const auto due = *previous + std::chrono::milliseconds(options.pace_ms);
             !viewport::stop_requested() && Clock::now() < due;)
          std::this_thread::sleep_for(std::min<Clock::duration>(due - Clock::now(), std::chrono::milliseconds(20)));
      final = final || viewport::stop_requested();
      auto ctx = viewport::context(logical, handle, completed, options.prepared_english_pair
        ? "Retained English pair: explicit prepared profile" : "Retained English/French/Dutch letter study");
      ctx.source = {{"kind", "retained_cold_to_warm_to_active"},
        {"core_export_sha256", "f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121"},
        {"linguistics_export_sha256", "9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296"},
        {"geometry", "supplied: centred sphere radius 0.25 for Dutch aggregate, 0.125 otherwise"},
        {"parameters", {{"dt", parameters.dt}, {"gravity", parameters.gravity},
          {"contact_stiffness", parameters.contact_stiffness}, {"reach_strength", parameters.reach_strength}}}};
      if (options.prepared_english_pair) {
        ctx.source["study_profile"] = profile_name;
        ctx.source["geometry"] = "supplied: centred sphere radius 0.125; root units 1";
        ctx.source["parameters"] = {{"dt",wide_parameters.dt},{"gravity",wide_parameters.gravity},
          {"contact_stiffness",wide_parameters.contact_stiffness},{"reach_strength",wide_parameters.reach_strength}};
        ctx.source["export_identity"] = "configured provenance; not a fresh source fingerprint";
        ctx.source["recipe_pin"] = {{"selection",std::string(logical.shared_recipe().ref.selection.str())},
          {"revision",std::string(logical.shared_recipe().ref.revision.str())}};
        auto pins = viewport::Json::array();
        for (const auto &t : logical.shared_recipe().tools) {
          pins.push_back({{"object",key(t.ref.object)},{"revision",std::string(t.ref.revision.str())},
            {"epoch",std::string(t.epoch.str())}});
          if (options.retained_memberships)
            pins.back()["mass"] = t.mass ? viewport::Json(std::to_string(*t.mass)) : viewport::Json();
        }
        ctx.source["tool_pins"] = std::move(pins);
      }
      const auto report_start = Clock::now();
      const auto report = viewport::observe(session, owner, handle, options.intent_work_limit
        ? std::optional<viewport::IntentRequest>{{options.prepared_english_pair ? wide_parameters.gravity : parameters.gravity,
            *options.intent_work_limit}} : std::nullopt);
      const auto report_ms = ms(report_start);
      const auto start = Clock::now();
      // One coherent value (one study, generation and tick) is written to every file of this capture.
      const auto value = viewport::snapshot(report, ctx);
      const std::filesystem::path out(options.output);
      std::filesystem::path written;
      if (completed == 0) viewport::write_atomic((written = out / "letter-study-tick0.json").string(), value);
      if (final) viewport::write_atomic((written = out / "letter-study.json").string(), value);
      // latest.json only for a watched run (--every); otherwise the files are the fixed two.
      if (options.every) viewport::write_atomic((written = out / "latest.json").string(), value);
      last = {{"tick", completed}, {"particles", value["particles"].size()},
        {"report_ms", report_ms}, {"export_ms", ms(start)}, {"bytes", std::filesystem::file_size(written)}};
      if (!count++) first = last;
      previous = Clock::now();
      return final;
    };
    bool final = capture(false);  // Tick 0 (already final if stopped before the first tick).
    while (!final) {
      if (options.prepared_english_pair) {
        const auto tick = session.tick_prepared(handle,owner,wide_parameters,1000000000,1000000);
        if (tick.status != field::TickStatus::Ok) {
          std::cerr << "prepared capture tick refused: status=" << int(tick.status)
                    << " budget=" << field::budget_name(tick.failure.budget) << '\n';
          return 1;
        }
        completed = session.completed_ticks(handle);
      } else {
        session.tick(handle, parameters);
        ++completed;
      }
      final = completed == options.ticks || viewport::stop_requested();
      if (final || viewport::captures_at(completed, options)) final = capture(final);
    }
    pin.release();
    if (options.retained_memberships) {
      evidence["warm_activity"] = {{"publications",manager.activity().publications},
        {"acquisitions",manager.activity().acquisitions},{"releases",manager.activity().releases}};
      const auto demand = session.demand(handle,owner);
      evidence["native_demand"] = {{"fields_loaded",demand.fields_loaded},{"edges_loaded",demand.edges_loaded},
        {"force_requests",demand.force_requests},{"force_evaluations",demand.force_evaluations},
        {"force_zero_response",demand.force_zero_response}};
    }
    evidence["ticks"] = completed;
    evidence["stopped_by_signal"] = completed < options.ticks;
    evidence["capture_count"] = count;
    evidence["captures"] = count > 1 ? viewport::Json::array({first, last}) : viewport::Json::array({last});
    viewport::write((std::filesystem::path(options.output) / "native-evidence.json").string(), evidence);
    std::cout << evidence.dump(2) << '\n';
    return 0;
  } catch (const viewport::LiveOutputStopped &) {
    return 0;
  } catch (const viewport::LiveOutputError &e) {
    std::cerr << e.what() << '\n';
    return 1;
  } catch (const viewport::PreparedLetterProfileError &e) {
    // This type contains only fixed profile diagnostics, never source/SQL text.
    std::cerr << e.what() << '\n';
    return 1;
  } catch (const viewport::UsageError &e) {
    std::cerr << e.what() << '\n';
    return 1;
  } catch (...) {
    // Source/SQL exceptions can carry deployment details: keep public output generic. The engine
    // fork throws bare strings from some calls; catching everything here guarantees the stack
    // unwinds (destructors and guards run) instead of std::terminate.
    std::cerr << (live ? "retained live study failed; check the fresh warm v2 store and read-only sources\n"
                       : "viewport letter capture failed; check owned output path, fixture configuration and retained endpoints\n");
    return 1;
  }
}

int viewport::run_retained_live_study(const LiveStudyInput &input,const std::vector<std::string> &letters,
                                      const std::optional<std::string> &focus_byte,
                                      const std::optional<std::string> &load_file,
                                      std::optional<warm::Exposure> exposure) {
  Options options;
  options.prepared_english_pair = true;
  options.retained_memberships = true;
  if (!load_file) return run_capture(options,&input,letters,focus_byte,{},exposure);
  auto saved=read_retained_restart(*load_file);
  if (saved.composed()) {
    const auto context=configured_warm_context();
    if (!context || !context->composed)
      throw UsageError("composed restart requires a configured warm publication");
    return run_capture(options,&input,letters,focus_byte,std::move(saved),{});
  }
  if (saved.packed) {
    const auto context=configured_warm_context();
    if (context && context->publications) {
      if (focus_byte) throw UsageError("requested catalogue differs from the restart file");
      const auto restored_exposure = saved.exposure;
      return run_capture(options,&input,letters,{},std::move(saved),restored_exposure);
    }
    read_retained_recovery(saved);
    for (const auto &object : saved.packed->selectors)
      saved.letters.push_back(warm::address_text(object.address));
  }
  if ((!letters.empty() && letters!=saved.letters) || (focus_byte && focus_byte!=saved.focus_byte))
    throw UsageError("requested catalogue differs from the restart file");
  const std::optional loaded{std::move(saved)};
  return run_capture(options,&input,loaded->letters,loaded->focus_byte,loaded,
                     loaded->population ? std::optional{loaded->exposure} : std::nullopt);
}

int viewport_letter_capture(int argc, char **argv) {
  try {
    return run_capture(viewport::parse_options(std::vector<std::string>(argv + 1, argv + argc)));
  } catch (const viewport::UsageError &e) {
    std::cerr << e.what() << '\n' << viewport::usage();
    return 2;
  }
}
