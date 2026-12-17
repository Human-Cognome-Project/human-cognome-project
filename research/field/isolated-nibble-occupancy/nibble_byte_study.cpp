#include "capture_options.h"
#include "letter_projection_fixture.h"
#include "live_study.h"
#include "prepared_letter_profile.h"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <string_view>

namespace {
warm::Uuid definition_revision(unsigned slot) {
  std::ostringstream text;
  text << "00000000-0000-4000-8000-" << std::setfill('0') << std::setw(12) << slot;
  return warm::Uuid(text.str());
}

warm::Bundle isolated_bytes(const std::vector<unsigned> &bytes) {
  letter_fixture::Fixture floor;
  for (unsigned value=0; value<256; ++value) floor.byte(value);
  // Give each fixture definition a stable revision for comparisons between
  // the batch and the singleton recipes. Addresses and ordered tools come
  // from the encoding-floor fixture.
  std::map<warm::ObjectKey,warm::ToolRef> pins;
  for (unsigned slot=0; slot<=272; ++slot) {
    if (slot==16) continue;
    auto id=letter_fixture::object(letter_fixture::floor_address(slot));
    pins.emplace(id,warm::ToolRef{id,definition_revision(slot)});
  }
  auto recipe=std::move(floor.base);
  recipe.recipe_version=3;
  recipe.tools.erase(std::remove_if(recipe.tools.begin(),recipe.tools.end(),[&](const auto &tool) {
    return !pins.count(tool.ref.object);
  }),recipe.tools.end());
  recipe.geometry.clear();
  for (auto &tool : recipe.tools) {
    tool.ref=pins.at(tool.ref.object);
    for (auto &parent : tool.parents) parent.target=pins.at(parent.target.object);
  }
  recipe.nodes={{-1,warm::ScaleRole::Root,1.}};
  for (const auto value : bytes) {
    const auto owner_node=int(recipe.nodes.size());
    recipe.nodes.push_back({0,warm::ScaleRole::PrimaryStep,2.});
    const auto member_node=int(recipe.nodes.size());
    recipe.nodes.push_back({owner_node,warm::ScaleRole::PrimaryStep,1.});
    // Independent level IDs supply case-specific comparison scopes. The
    // units, ordered child pins and mass convention are shared.
    const warm::OccurrenceId owner{value,{}}, high{value,{0}}, low{value,{1}};
    const auto object=[](unsigned slot) {return letter_fixture::object(letter_fixture::floor_address(slot));};
    recipe.structural_occurrences.push_back({owner,object(value+17),owner_node});
    recipe.structural_occurrences.push_back({high,object(value>>4),member_node});
    recipe.structural_occurrences.push_back({low,object(value&15),member_node});
    recipe.selections.push_back({value,warm::Exposure::Parts,{owner,high,low}});
  }
  return recipe;
}

void verify_contact(std::istream &evidence) {
  constexpr double start=0.5+0x1p-20;
  std::string line;
  std::size_t tick=0;
  while (std::getline(evidence,line)) {
    const auto sample=viewport::Json::parse(line);
    if (sample.at("status")!="ok" || sample.at("completed_tick")!=tick)
      throw std::runtime_error("occupancy probe did not complete its sample");
    const auto &particles=sample.at("observation").at("particles");
    const auto member=[&](char ordinal) -> const viewport::Json & {
      const auto at=std::find_if(particles.begin(),particles.end(),[&](const auto &body) {
        const auto id=body.at("id").template get<std::string>();
        const auto aggregate=body.at("aggregate").template get<std::string>();
        return id==aggregate + '/' + ordinal;
      });
      if (at==particles.end() || at->at("exact_mass")!="1")
        throw std::runtime_error("occupancy probe lost its nibble occurrence");
      return *at;
    };
    const auto offset=tick==0 ? start : 0.5;
    if (member('0').at("position")!=viewport::Json::array({-offset,0,0}) ||
        member('1').at("position")!=viewport::Json::array({offset,0,0}))
      throw std::runtime_error("ordinary tick did not publish the two touching centres");
    ++tick;
  }
  if (tick!=3) throw std::runtime_error("occupancy probe requires tick zero and two advances");
}

std::vector<unsigned> select(std::string_view name) {
  if (name=="DD") return {0xdd};
  if (name=="D0") return {0xd0};
  if (name!="all") throw std::invalid_argument("expected all, DD or D0");
  std::vector<unsigned> result(256);
  std::iota(result.begin(),result.end(),0u);
  return result;
}
}

int main(int argc,char **argv) {
  try {
    if ((argc!=4 && argc!=5) || (std::string_view(argv[2])!="cpu" && std::string_view(argv[2])!="cuda"))
      throw std::invalid_argument("usage: nibble_byte_study all|DD|D0 cpu|cuda COMMANDS [--near|--verify-contact]");
    const auto mode=argc==5 ? std::string_view(argv[4]) : std::string_view{};
    const bool verify=mode=="--verify-contact";
    if (verify && std::string_view(argv[1])=="all")
      throw std::invalid_argument("contact verification expects a singleton");
    const bool near=mode=="--near" || verify;
    if (argc==5 && !near) throw std::invalid_argument("expected --near or --verify-contact");
    const double start=near ? 0.5+0x1p-20 : 1.0;
    auto recipe=isolated_bytes(select(argv[1]));
    const auto owner=warm::new_uuid();
    auto source=std::make_shared<const assembly::ActiveAssembly>(
        assembly::ActiveAssembly::assemble(std::move(recipe),owner,false));
    const auto rounding=field::RetainedRounding::Directional;
    const auto response=field::RetainedResponse::CohesionAndSeparation;
    auto request=viewport::retained_population_submission(source,field::HostPath::BulkCopy,0,{},
        field::PreparedMotion::DirectTarget,field::NumericalProfile::retained(rounding),
        {},nullptr,true,response);
    auto &starts=request.restart.emplace().positions;
    for (const auto &body : request.bindings.bodies) {
      const auto &id=body.occurrence.source;
      const auto x=id.path.empty() ? 0. : id.path.front()==0 ? -start : start;
      starts.push_back({id,body.definition,request.bindings.layout.at(body.node).units,{x,0,0}});
    }
    engine::InstanceSettings settings;
    settings.read_environment=false;
    settings.cpu_threads=2;
    settings.cuda=std::string_view(argv[2])=="cuda";
    viewport::LiveCommandInput commands(argv[3],false);
    std::stringstream captured;
    auto &output=verify ? static_cast<std::ostream &>(captured) : std::cout;
    viewport::LiveStudyInput study{commands,output,settings,field::HostPath::BulkCopy,{}};
    study.dt=1e-6;
    study.rounding=rounding;
    study.response=response;
    const auto result=viewport::run_live_study(study,std::move(request),"Isolated ordered bytes",
        {{"kind","fixture_only"},{"selection",argv[1]},{"byte_units",2},{"nibble_units",1},{"initial_nibble_offset",start}});
    if (verify && result==0) verify_contact(captured);
    return result;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
