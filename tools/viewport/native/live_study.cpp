#include "prepared_letter_profile.h"
#include "live_study.h"
#include "capture_options.h"
#include "letter_projection_fixture.h"
#include <filesystem>
#include <iostream>

namespace {
enum class Preset { EditableEnglish, WholeFieldEnglish, UnicodeI, Retained };
void help() {
  std::cout << "viewport_live_study [--dt X] [--pace-ms MS] [--paused] [--threads N] [--direct | --cuda] [--whole-field | --unicode-i | --retained] [--letter ADDRESS] [--exposure aggregate|parts] [--focus-byte ADDRESS] [--composed-surface FILE] [--load FILE] [--response-work-limit N] [--commands FILE] [--watch-dir DIR]\n"
      "Commands: dt [X]; run [MS]; pause; observe; list; add ENTRY [TEMPLATE_ENTRY]; add ENTRY DEFINITION REVISION; remove ENTRY; lod aggregate|parts; tick [N [GEOMETRY_WORK]]; quit\n"
      "--dt X sets simulation time per tick (fresh default 1). dt X changes subsequent ticks.\n"
      "--pace-ms MS starts a paced run (1..86400000 ms). Interactive terminals start at 250 ms by default.\n"
      "--paused starts in step mode. Scripts and pipes start paused unless --pace-ms is given.\n"
      "run [MS] starts or resumes the clock. pause holds state. tick 1 takes one step.\n"
      "The fixture English-pair catalogue declares entries 2 and 10. Both start live.\n"
      "For the English pair, a new root entry copies a declared template (default 2) within capacity.\n"
      "--unicode-i selects the fixed í cohort. Use lod parts and lod aggregate to exchange C3 AD and í.\n"
      "The fixed cohort reports unsupported for add and remove.\n"
      "--retained runs the shared publishing owner on a fresh dedicated warm v2 database.\n"
      "Use open SELECTION REVISION with the offered retained recipe pin.\n"
      "With --retained, repeat --letter ADDRESS to offer a catalogue and use open DEFINITION REVISION.\n"
      "With --exposure aggregate|parts, use bare open to start all requested letters with independent fields.\n"
      "For an acquired v3 recipe, set HCP_RETAINED_WARM_CONTEXT with instance and composed_recipe pins and use bare open.\n"
      "--composed-surface FILE declares the field roles and optional role-qualified focus for that study.\n"
      "Use expand ENTRY PATH [PATH ...] and refold ENTRY on that live study. A dot selects the root path.\n"
      "Use save FILE and load FILE for composed V5 checkpoints with ordinary bindings. A fresh receiver uses --load FILE with the same composed_recipe pin.\n"
      "--seed-from FILE transfers a verified folded tick-zero pose to a new scale on the same pinned composition.\n"
      "--centroid-streams cohesion|both selects distance-dependent responses for a composed retained study.\n"
      "--retained-rounding nearest-even|directional selects completed-coordinate rounding for a composed retained study.\n"
      "--retained-frame-transport published|requested selects the displacement inherited from each organizer.\n"
      "Retained populations publish direct targets.\n"
      "--cuda requests CUDA for ordinary retained FP32 populations with bulk transfers.\n"
      "--watch-dir DIR publishes the latest completed observation for the browser.\n"
      "Use lod aggregate or lod parts to exchange their exposure at the current completed tick.\n"
      "With --exposure, --insertion-slots N requests extra initial backing for insert ENTRY TEMPLATE [X Y Z].\n"
      "Every exposed body of the new root enters at the supplied point, which defaults to the origin.\n"
      "With --letter, --focus-byte ADDRESS selects a shared direct byte of the declared roots.\n"
      "In that catalogue, bare add ENTRY uses a declared or remembered template. New entries require a selector.\n";
  std::cout << "Retained catalogues accept save FILE and load FILE. Use --retained --load FILE to mount a saved study.\n";
}
}
int main(int argc, char **argv) {
  try {
    engine::InstanceSettings settings; settings.read_environment=false; settings.cpu_threads=1;
    auto path=field::HostPath::BulkCopy;
    std::string command_file;
    std::vector<std::string> letters;
    std::optional<std::string> focus_byte;
    std::optional<std::string> load_file;
    std::optional<std::string> composed_surface;
    std::optional<std::string> watch_snapshot;
    std::optional<warm::Exposure> exposure;
    std::optional<std::uint64_t> insertion_slots;
    std::optional<double> dt;
    std::optional<std::chrono::milliseconds> period;
    bool paused=false;
    bool transfer_seed=false;
    auto response=field::RetainedResponse::CentreOffset;
    std::optional<field::RetainedRounding> rounding;
    std::optional<field::RetainedFrameTransport> frame_transport;
    Preset preset=Preset::EditableEnglish;
    std::optional<viewport::ResponseRequest> responses;
    for (int i=1; i<argc; ++i) {
      const std::string arg=argv[i];
      if (arg == "--help") { help(); return 0; }
      if (arg == "--direct") path=field::HostPath::CpuDirect;
      else if (arg == "--cuda") settings.cuda=true;
      else if (arg == "--whole-field" || arg == "--unicode-i" || arg == "--retained") {
        const auto selected=arg=="--whole-field" ? Preset::WholeFieldEnglish :
            arg=="--unicode-i" ? Preset::UnicodeI : Preset::Retained;
        if (preset!=Preset::EditableEnglish && preset!=selected)
          throw std::invalid_argument("select one study profile");
        preset=selected;
      }
      else if (arg == "--letter" && i+1<argc) letters.emplace_back(argv[++i]);
      else if (arg == "--exposure" && i+1<argc && !exposure) {
        const std::string level=argv[++i];
        if (level == "aggregate") exposure=warm::Exposure::Aggregate;
        else if (level == "parts") exposure=warm::Exposure::Parts;
        else throw std::invalid_argument("--exposure expects aggregate or parts");
      }
      else if (arg == "--focus-byte" && i+1<argc && !focus_byte) focus_byte=argv[++i];
      else if (arg == "--insertion-slots" && i+1<argc && !insertion_slots)
        insertion_slots=viewport::parse_count("--insertion-slots",argv[++i],0,UINT64_MAX);
      else if ((arg == "--load" || arg == "--seed-from") && i+1<argc && !load_file) {
        load_file=argv[++i];
        transfer_seed=arg=="--seed-from";
      }
      else if (arg=="--centroid-streams" && i+1<argc && response==field::RetainedResponse::CentreOffset) {
        const std::string value=argv[++i];
        if (value=="cohesion") response=field::RetainedResponse::Cohesion;
        else if (value=="both") response=field::RetainedResponse::CohesionAndSeparation;
        else throw std::invalid_argument("--centroid-streams expects cohesion or both");
      }
      else if (arg=="--retained-rounding" && i+1<argc && !rounding) {
        const std::string_view value=argv[++i];
        if (value=="nearest-even") rounding=field::RetainedRounding::NearestEven;
        else if (value=="directional") rounding=field::RetainedRounding::Directional;
        else throw std::invalid_argument("--retained-rounding expects nearest-even or directional");
      }
      else if (arg=="--retained-frame-transport" && i+1<argc && !frame_transport) {
        const std::string_view value=argv[++i];
        if (value=="published") frame_transport=field::RetainedFrameTransport::Published;
        else if (value=="requested") frame_transport=field::RetainedFrameTransport::Requested;
        else throw std::invalid_argument("--retained-frame-transport expects published or requested");
      }
      else if (arg == "--composed-surface" && i+1<argc && !composed_surface) composed_surface=argv[++i];
      else if (arg == "--response-work-limit" && i+1<argc)
        responses=viewport::ResponseRequest{viewport::parse_count("--response-work-limit",argv[++i],0,UINT64_MAX)};
      else if (arg == "--dt" && i+1<argc && !dt)
        dt=viewport::parse_live_dt(argv[++i]);
      else if (arg == "--pace-ms" && i+1<argc && !period)
        period=std::chrono::milliseconds(viewport::parse_count("--pace-ms",argv[++i],1,86400000));
      else if (arg == "--paused") paused=true;
      else if (arg == "--threads" && i+1<argc)
        settings.cpu_threads=int(viewport::parse_count("--threads",argv[++i],1,1024));
      else if (arg == "--commands" && i+1<argc) command_file=argv[++i];
      else if (arg == "--watch-dir" && i+1<argc && !watch_snapshot) {
        const std::filesystem::path directory=argv[++i];
        if (!std::filesystem::is_directory(directory))
          throw std::invalid_argument("--watch-dir requires an existing directory");
        watch_snapshot=(directory/"latest.json").string();
      }
      else throw std::invalid_argument("unknown or incomplete option");
    }
    if (!letters.empty() && preset!=Preset::Retained) throw std::invalid_argument("--letter requires --retained");
    if (settings.cuda && (preset!=Preset::Retained || path!=field::HostPath::BulkCopy))
      throw std::invalid_argument("--cuda requires --retained with bulk transfers");
    if (load_file && preset!=Preset::Retained) throw std::invalid_argument("--load requires --retained");
    if (response!=field::RetainedResponse::CentreOffset && preset!=Preset::Retained)
      throw std::invalid_argument("--centroid-streams requires --retained");
    if (rounding && preset!=Preset::Retained)
      throw std::invalid_argument("--retained-rounding requires --retained");
    if (frame_transport && preset!=Preset::Retained)
      throw std::invalid_argument("--retained-frame-transport requires --retained");
    if (composed_surface && (preset!=Preset::Retained || load_file))
      throw std::invalid_argument("--composed-surface requires a fresh retained composed study");
    if (focus_byte && letters.empty() && !load_file) throw std::invalid_argument("--focus-byte requires a retained letter catalogue");
    if (exposure && (preset!=Preset::Retained || letters.empty() || focus_byte || load_file))
      throw std::invalid_argument("--exposure requires --retained and --letter, without --focus-byte or --load");
    if (insertion_slots && !exposure && (letters.empty() || focus_byte))
      throw std::invalid_argument("--insertion-slots requires an ordinary retained catalogue");
    viewport::ignore_live_sigpipe();
    viewport::LiveCommandInput input(command_file,preset==Preset::Retained);
    viewport::LiveStudyInput run{input,std::cout,settings,path,responses};
    run.dt=dt;
    run.insertion_slots=insertion_slots.value_or(0);
    run.composed_surface=std::move(composed_surface);
    run.watch_snapshot=std::move(watch_snapshot);
    run.response=response;
    run.rounding=rounding.value_or(field::RetainedRounding::NearestEven);
    run.frame_transport=frame_transport.value_or(field::RetainedFrameTransport::Published);
    run.transfer_seed=transfer_seed;
    if (period) run.period=*period;
    run.running=!paused && (period || (command_file.empty() && isatty(STDIN_FILENO)));
    if (preset==Preset::Retained) {
#ifdef HCP_HAS_RETAINED_LIVE_STUDY
      return viewport::run_retained_live_study(run,letters,focus_byte,load_file,exposure);
#else
      throw std::invalid_argument("retained studies require the warm integration build");
#endif
    }
    letter_fixture::Fixture fixture;
    const bool unicode=preset==Preset::UnicodeI;
    const bool whole_field=preset==Preset::WholeFieldEnglish;
    const char *profile=unicode ? "live-unicode-exchange" :
        whole_field ? "whole-field-english-pair" : "editable-english-pair";
    const char *label=unicode ? "Fixed Unicode í fixture" : "Editable English-pair fixture";
    auto request=[&] {
      if (unicode) {
        const auto endpoint=fixture.ref(fixture.accented);
        return viewport::unicode_i_submission(std::move(fixture.base),endpoint,warm::new_uuid(),path);
      }
      const auto english=fixture.ref(fixture.english);
      if (whole_field) {
        const auto membership=fixture.add(letter_fixture::object("02.00.00.00.00"),"English",0);
        fixture.base.tools.at(fixture.tools.at(fixture.english)).member_of={membership};
        const auto assembled=assembly::ActiveAssembly::assemble(
            viewport::whole_english_pair(std::move(fixture.base),english,membership),warm::new_uuid(),false);
        auto source=std::make_shared<const assembly::ActiveAssembly>(assembled.expose_all(warm::Exposure::Aggregate));
        return viewport::whole_english_pair_submission(std::move(source),english,membership,path);
      }
      auto source=std::make_shared<const assembly::ActiveAssembly>(assembly::ActiveAssembly::assemble(
          viewport::prepared_english_pair(std::move(fixture.base),english),warm::new_uuid(),false));
      return viewport::editable_english_pair_submission(std::move(source),english,path);
    }();
    return viewport::run_live_study(run,std::move(request),label,
        {{"kind","fixture_only"},{"profile",profile}},unicode?4.:2.,unicode?4:2);
  } catch (const std::exception &error) { std::cerr << "live study: " << error.what() << '\n'; return 1; }
}
