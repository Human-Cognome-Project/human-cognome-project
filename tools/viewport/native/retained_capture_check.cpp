// Readback-only acceptance checker. Captures never become admission inputs.
#include "json.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
#include <vector>

namespace {
using Json = nlohmann::json;
using Pins = std::map<std::string,Json>;
constexpr const char *profile = "prepared-retained-english-pair";
const std::string shared = "00000000-0000-0000-0000-000000000000/";
void need(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
Json read(const std::filesystem::path &path) {
  std::ifstream in(path); need(bool(in),"missing evidence file");
  return Json::parse(in);
}
void composed_admission(const std::filesystem::path &path) {
  std::ifstream in(path);
  need(bool(in),"missing composed study events");
  std::vector<Json> events;
  std::string line;
  while (std::getline(in,line)) events.push_back(Json::parse(line));
  const std::vector<std::string> sequence{"catalogue_available","open","open","create","tick","recipe_release"};
  need(events.size()==sequence.size(),"composed open should reject once before creating the study");
  for (std::size_t i=0;i<sequence.size();++i)
    need(events[i].at("command")==sequence[i],"unexpected composed operator event order");
  const auto &created=events[3], &ticked=events[4], &released=events[5];
  need(events[1].at("status")=="invalid_input" && events[2].at("status")=="ok" &&
       released.at("acquisitions")==1 && released.at("releases")==1 &&
       created.at("actual_backend")=="native_cpu" &&
       created.at("observation").at("source").at("profile")=="retained-composed",
       "missing configured warm acquisition or native CPU release");
  const auto study=created.at("observation").at("capture").at("study").get<std::string>();
  const std::string expanded=study+"/18446744073709551615", folded=study+"/7";
  constexpr std::uint64_t s=9007199254740993;
  std::array<std::string,7> branch{expanded};
  for (std::size_t i=1;i<branch.size();++i) branch[i]=branch[i-1]+"/0";
  const auto sibling=expanded+"/1", second_leaf=branch[5]+"/1";
  struct Mass { std::uint64_t residual, receiving; };
  const std::map<std::string,Mass> masses{
      {folded,{8*s,8*s}}, {expanded,{8*s,8*s}}, {branch[1],{2*s,4*s}},
      {branch[2],{0,2*s}}, {branch[3],{2*s,2*s}}, {branch[4],{0,2*s}},
      {branch[5],{0,2*s}}, {branch[6],{s,s}}, {second_leaf,{s,s}}, {sibling,{4*s,4*s}}};
  using Field=std::tuple<int,std::string,int,std::string,std::string>;
  using Share=std::pair<std::string,unsigned>;
  using Shares=std::map<Share,std::uint64_t>;
  const auto field=[](int kind,char suffix,int level,std::string owner={}) {
    return Field{kind,shared+"00.00.00.00.Z"+suffix,level,{},std::move(owner)};
  };
  // Fixture ledger from the declared construction and membership pins.
  // Upper membership credits the same-level organizer for its covered shares.
  const std::map<Field,Shares> expected{
      {field(0,'1',0),{{{folded,0},8*s},{{expanded,0},8*s}}},
      {field(0,'2',1),{{{branch[1],0},2*s}}},
      {field(0,'4',1),{{{branch[3],0},2*s}}},
      {field(0,'7',3),{{{branch[6],0},s},{{second_leaf,0},s}}},
      {field(0,'2',5),{{{sibling,0},4*s}}},
      {field(1,'2',0),{{{folded,0},4*s},{{folded,1},4*s},{{expanded,0},4*s},{{expanded,1},4*s}}},
      {field(1,'3',1),{{{branch[1],1},2*s}}},
      {field(1,'5',1),{{{branch[3],0},2*s}}},
      {field(1,'3',5),{{{sibling,0},2*s},{{sibling,1},2*s}}},
      {field(1,'1',0,expanded),{{{branch[1],0},4*s},{{sibling,1},4*s}}},
      {field(1,'2',1,branch[1]),{{{branch[2],0},2*s}}},
      {field(1,'3',1,branch[2]),{{{branch[3],0},2*s}}},
      {field(1,'4',1,branch[3]),{{{branch[4],0},2*s}}},
      {field(1,'5',3,branch[4]),{{{branch[5],0},2*s}}},
      {field(1,'6',3,branch[5]),{{{branch[6],0},s},{{second_leaf,1},s}}},
      {field(2,'8',0),{{{folded,0},8*s},{{expanded,0},8*s}}},
      {field(2,'8',1),{{{branch[1],0},4*s}}},
      {field(2,'8',3),{{{branch[4],0},2*s}}},
      {field(2,'9',3),{{{branch[6],0},s},{{second_leaf,0},s}}},
      {field(2,'A',3),{{{branch[5],0},2*s}}},
      {field(2,'B',3),{{{branch[5],0},2*s}}},
      {field(2,'8',5),{{{sibling,0},4*s}}}};
  const auto total=[](const Shares &rows) {
    std::uint64_t n=0;
    for (const auto &[key,count] : rows) n+=count;
    return n;
  };
  for (const auto *event : {&created,&ticked}) {
    const auto tick=event==&created ? 0 : 1;
    const auto &snapshot=event->at("observation");
    need(event->at("status")=="ok" && event->at("completed_tick")==tick &&
         snapshot.at("source").at("kind")=="retained_warm_to_active" &&
         snapshot.at("numerics").at("profile")=="retained_f32","wrong native tick or precision");
    std::vector<int> levels;
    for (const auto &focus : snapshot.at("frame").at("focal_fields")) {
      const auto level=focus.at("level_node").get<int>();
      need(focus.at("kind")=="membership" && focus.at("value")==shared+"00.00.00.00.Z8" &&
           focus.at("mass")==float(total(expected.at(field(2,'8',level)))),
           "incorrect focal membership identity or mass");
      levels.push_back(level);
    }
    need(levels==std::vector<int>{0,1,3,5} &&
         snapshot.at("bindings").at(1).at("level")==snapshot.at("bindings").at(5).at("level"),
         "focus must distinguish sibling primary levels at the same depth");
    std::set<std::string> sources;
    for (const auto &row : event->at("source_occurrences")) {
      const auto id=row.at("id").get<std::string>();
      const auto mass=masses.at(id);
      need(sources.insert(id).second && row.at("represented_mass")==std::to_string(mass.residual) &&
           row.at("exact_mass")==std::to_string(mass.receiving),
           "source occurrence residual or declared receiving mass differs");
      if (id==second_leaf)
        need(row.at("node")==4 && row.at("units")==47.25 && row.at("level_node")==3 &&
             row.at("parent").at("id")==branch[5] &&
             row.at("parent").at("ordinal")==1 && row.at("parent").at("exact_share")==std::to_string(s),
             "deep occurrence lost its exact construction or scale");
    }
    need(sources.size()==masses.size(),"missing declared active identities");
    std::map<std::string,int> particles;
    for (const auto &p : snapshot.at("particles")) {
      const auto id=p.at("id").get<std::string>();
      need(p.at("exposure")==(id==folded ? "aggregate" : "parts") &&
           p.at("exact_mass")==std::to_string(masses.at(id).receiving) &&
           particles.emplace(id,p.at("slot").get<int>()).second,
           "native body differs from the declared receiving occurrence");
    }
    need(particles.size()==masses.size(),"missing active native particles");
    std::map<int,Field> fields;
    std::map<std::string,Field> comparisons;
    for (const auto &row : event->at("live_fields")) {
      const Field identity{row.at("kind").get<int>(),row.at("object").get<std::string>(),
                           row.at("level_node").get<int>(),row.value("use",""),row.value("organizer","")};
      need(expected.count(identity) && row.at("mass")==float(total(expected.at(identity))) &&
           fields.emplace(row.at("record").get<int>(),identity).second &&
           comparisons.emplace(row.at("comparison").get<std::string>(),identity).second,
           "duplicate native field record or incorrect FP32 field mass");
    }
    std::map<Field,Shares> actual;
    for (const auto &edge : event->at("participation")) {
      const auto id=edge.at("occurrence").get<std::string>();
      const auto record=edge.at("field_record").get<int>();
      const auto ordinal=edge.at("ordinal").get<unsigned>();
      const auto count=std::stoull(edge.at("exact_count").get<std::string>());
      need(particles.count(id) && count && count<=masses.at(id).receiving &&
           edge.at("exact_count")==std::to_string(count) &&
           actual[fields.at(record)].emplace(Share{id,ordinal},count).second,
           "duplicate or oversized native share");
    }
    need(fields.size()==expected.size() && actual==expected,
         "native ledger differs from the fixture's exact sources by occurrence and ordinal");
    const auto &trace=snapshot.at("response_trace");
    need(trace.at("status")=="ok","preferred points were not observed");
    std::map<int,Field> packets;
    for (const auto &row : trace.at("packets"))
      need(packets.emplace(row.at("slot").get<int>(),comparisons.at(row.at("comparison").get<std::string>())).second,
           "duplicate packet slot");
    std::set<std::string> organizers;
    for (const auto &row : trace.at("rows")) {
      if (row.at("kind")!="preferred_point") continue;
      const auto &identity=packets.at(row.at("child").get<int>());
      const auto &owner=std::get<4>(identity);
      need(!owner.empty() && organizers.insert(owner).second && row.at("child")==row.at("parent") &&
           row.at("body").at("record")==particles.at(owner) &&
           row.at("numerator")==std::to_string(total(expected.at(identity))) &&
           row.at("denominator")==std::to_string(masses.at(owner).receiving) &&
           row.at("source_mass")==float(total(expected.at(identity))),
           "preferred point differs from the organizer's exact member shares");
    }
    need(organizers==std::set<std::string>(branch.begin(),branch.end()-1),
         "missing occurrence-scoped preferred points");
  }
  const auto &before=created.at("observation"), &after=ticked.at("observation");
  need(before.at("execution").at("body_records")==after.at("execution").at("body_records"),
       "native body claims changed across the ordinary tick");
  bool moved=false;
  for (std::size_t i=0;i<masses.size();++i)
    moved |= before.at("particles").at(i).at("position")!=after.at("particles").at(i).at("position");
  need(moved,"the composed tick did not publish a position change");
  std::cout << "Verified composed open retry, 10 native records and 32 exact shares across 22 fields, "
               "including six preferred points at ticks zero and one.\n";
}
bool positive(const Json &j) {
  if (!j.is_string()) return false;
  const auto value = j.get<std::string>();
  return !value.empty() && std::all_of(value.begin(),value.end(),[](char c) { return c >= '0' && c <= '9'; }) &&
      value.find_first_not_of('0') != std::string::npos;
}
Pins pins(const Json &rows) {
  need(rows.is_array() && !rows.empty(),"empty tool pins");
  Pins out;
  for (const auto &p : rows) {
    const auto object = p.at("object").get<std::string>();
    need(object.find(shared) == 0 && p.at("revision").is_string() && p.at("epoch").is_string(),"invalid shared pin");
    need(out.emplace(object,p).second,"duplicate tool pin");
  }
  return out;
}
void claim(const Json &h, int address, int record) {
  need(positive(h.at("context")) && positive(h.at("incarnation")) &&
       h.at("address") == address && h.at("record") == record,"incomplete or wrong native claim");
}
Json qualify(const Json &before, const Json &after, const Json &activity, const Json &warm) {
  need(warm.at("schema") == 2 && warm.at("roots") == 2 && warm.at("leases") == 0 &&
       warm.at("bundles").size() == 1,"wrong warm publication or unreleased lease");
  const auto &bundle = warm.at("bundles").at(0);
  const auto &pin = after.at("source").at("recipe_pin");
  need(bundle.at("selection") == pin.at("selection") && bundle.at("revision") == pin.at("revision") &&
       bundle.at("head") == pin.at("revision") && bundle.at("version") == 2,"recipe pin differs from warm publication");
  const auto actual = pins(warm.at("tools"));
  need(actual == pins(after.at("source").at("tool_pins")),"capture tool pins differ from warm definitions");
  std::map<std::string,Json> definitions;
  for (const auto &d : warm.at("definitions"))
    need(d.at("selection") == pin.at("selection") && d.at("bundle_revision") == pin.at("revision") &&
         definitions.emplace(d.at("object").get<std::string>(),d.at("revision")).second,"wrong bundle definition pin");
  need(definitions.size() == actual.size(),"incomplete bundle definition pins");
  for (const auto &[object,p] : actual) need(definitions.at(object) == p.at("revision"),"wrong definition revision");
  const auto english = shared + "02.00.00.00.03", byte = shared + "00.00.00.00.23";
  need(actual.at(english).at("mass") == "2","retained English exact mass changed");
  for (const auto *address : {"02.00.00.00.01","02.00.00.00.00","02.00.zz.00.00","02.0z.zz.00.00"})
    need(actual.at(shared+address).at("mass").is_null(),"unknown naming mass was filled");
  std::set<std::pair<std::string,std::string>> edges;
  for (const auto &m : warm.at("memberships")) {
    const auto from = m.at("object").get<std::string>(), to = m.at("group").get<std::string>();
    need(m.at("revision") == actual.at(from).at("revision") &&
         m.at("group_revision") == actual.at(to).at("revision") && edges.emplace(from,to).second,
         "unmatched membership pins");
  }
  const auto alpha = shared+"02.00.00.00.01", en = shared+"02.00.00.00.00",
    germanic = shared+"02.00.zz.00.00", indo = shared+"02.0z.zz.00.00";
  need(edges == std::set<std::pair<std::string,std::string>>{
       {english,alpha},{english,en},{alpha,en},{en,germanic},{germanic,indo}},"wrong retained membership closure");
  bool parent = false;
  for (const auto &p : warm.at("parents")) if (p.at("object") == english) {
    need(!parent && p.at("parent") == byte && p.at("ordinal") == 0 &&
         p.at("stored_mass").is_null() && p.at("contribution") == "2","retained English parent changed");
    parent = true;
  }
  need(parent,"missing retained English parent");
  need(activity.at("study_profile") == profile && activity.at("backend") == "native_cpu" &&
       activity.at("ticks") == 1 && activity.at("requested_ticks") == 1 &&
       activity.at("capture_count") == 2 && activity.at("stopped_by_signal") == false &&
       activity.at("warm_activity") == Json{{"publications",1},{"acquisitions",1},{"releases",1}},
       "incomplete actual acquisition/tick/release cycle");
  need(activity.at("native_demand") == Json{{"fields_loaded",6},{"edges_loaded",12},{"force_requests",12},
       {"force_evaluations",2},{"force_zero_response",10}},"wrong deduplicated cohort behavior");
  Json mapped = Json::array();
  for (const auto *capture : {&before,&after}) {
    const auto &v = *capture, &exec = v.at("execution"), &c = v.at("capture");
    const auto tick = capture == &before ? "0" : "1";
    need(v.at("schema") == "hcp-study-snapshot" && v.at("version") == 1 &&
         v.at("numerics") == Json{{"profile","trial_f64"},{"storage_bits",64},
           {"body_fraction_bits",52},{"field_fraction_bits",52}},"wrong snapshot/numerical profile");
    need(v.at("source").at("kind") == "retained_cold_to_warm_to_active" &&
         v.at("source").at("study_profile") == profile && v.at("source") == after.at("source"),"source pins changed across tick");
    need(c.at("study").is_string() && c.at("session") == before.at("capture").at("session") &&
         c.at("study") == before.at("capture").at("study") &&
         c.at("generation") == before.at("capture").at("generation") &&
         c.at("tick") == tick && c.at("phase") == (capture == &before ? "published_seeded" : "post_tick"),
         "capture identity/tick mismatch");
    need(exec.at("backend") == "native_cpu" && exec.at("mode") == "installed_hierarchy" &&
         positive(exec.at("prepared_generation")) &&
         exec.at("completed_tick") == tick,"missing installed native generation/tick");
    const auto &particles = v.at("particles"), &bodies = exec.at("body_records"), &nodes = exec.at("comparisons");
    need(particles.size() == 2 && bodies.size() == 2 && nodes.size() == 6,"incomplete native capture");
    need(bodies == before.at("execution").at("body_records") &&
         nodes == before.at("execution").at("comparisons"),"native claims changed across tick");
    std::set<std::string> occurrences;
    std::set<int> records;
    for (std::size_t i=0; i<2; ++i) {
      const auto &p = particles.at(i), &h = bodies.at(i);
      const auto id = p.at("id").get<std::string>(), study = c.at("study").get<std::string>();
      const auto first = id == study+"/10", second = id == study+"/2";
      need((first || second) && occurrences.insert(id).second && records.insert(p.at("slot").get<int>()).second &&
           p.at("definition") == english && p.at("exact_mass") == "2" && p.at("mass") == 1.5 &&
           p.at("radius") == 0.125 && p.at("exposure") == "aggregate" && p.at("binding") == 0,
           "wrong retained occurrence mapping or intrinsics");
      claim(h,second ? 40 : 41,p.at("slot").get<int>());
      if (capture == &after) mapped.push_back({{"occurrence",id},{"claim",h}});
    }
    for (std::size_t i=0; i<6; ++i) {
      const auto &n = nodes.at(i);
      claim(n.at("field"),int(i),int(i));
      need(n.at("comparison") == std::to_string(100+i) && n.at("level") == (i ? 1 : 0) &&
           n.at("calculation_bits") == 64 && n.at("storage_bits") == 64 && n.at("fraction_bits") == 52,
           "wrong comparison identity/precision");
    }
    const auto &focus = v.at("frame").at("focal_fields");
    need(focus.size() == 1 && focus.at(0).at("kind") == "parent_value" &&
         focus.at(0).at("value") == byte && focus.at(0).at("mass") == 3,"wrong ParentValue focus");
  }
  // A tick may advance the numeric generation when coverage changes. It must
  // remain the observed generation of that capture, never a fixed seed value.
  need(std::stoull(after.at("execution").at("prepared_generation").get<std::string>()) >=
       std::stoull(before.at("execution").at("prepared_generation").get<std::string>()),"native generation regressed");
  return {{"profile",profile},{"outcome","verified_retained_source_to_tick"},{"retained_tick_qualified",true},
    {"pinned_recipe",pin},{"tool_pins",after.at("source").at("tool_pins")},{"actual_claims",mapped},
    {"comparisons",after.at("execution").at("comparisons")},
    {"native_generation",after.at("execution").at("prepared_generation")},{"completed_tick","1"},
    {"warm_leases",0},{"warm_activity",activity.at("warm_activity")},{"native_demand",activity.at("native_demand")},
    {"lease_release","verified_after_acquisition"}};
}
}
int main(int argc, char **argv) {
  try {
    if (argc==3 && std::string_view(argv[1])=="--composed-admission") {
      composed_admission(argv[2]);
      return 0;
    }
    need(argc == 2,"supply evidence directory");
    const std::filesystem::path dir(argv[1]);
    const auto before = read(dir/"capture/letter-study-tick0.json"), after = read(dir/"capture/letter-study.json"),
      activity = read(dir/"capture/native-evidence.json"), warm = read(dir/"warm-after.json");
    auto value = qualify(before,after,activity,warm);
    // Corrupt real readbacks in memory. Missing pins/claims/ticks/releases must
    // never be qualified by a plausible-looking producer exit or final capture.
    int controls = 0;
    for (int i=0; i<9; ++i) {
      auto bad = after, bad_activity = activity, bad_warm = warm;
      if (i == 0) bad["source"]["recipe_pin"]["revision"] = "wrong";
      if (i == 1) bad["source"]["tool_pins"][0]["revision"] = "wrong";
      if (i == 2) bad["execution"]["body_records"][0]["incarnation"] = "0";
      if (i == 3) bad["execution"]["comparisons"][5]["comparison"] = "999";
      if (i == 4) bad["execution"]["prepared_generation"] = nullptr;
      if (i == 5) bad["execution"]["completed_tick"] = "0";
      if (i == 6) bad_warm["leases"] = 1;
      if (i == 7) bad_activity["warm_activity"]["acquisitions"] = 0;
      if (i == 8) for (auto &p : bad_warm["tools"])
        if (p.at("object") == shared+"02.00.00.00.00") p["mass"] = "1";
      bool refused = false;
      try { qualify(before,bad,bad_activity,bad_warm); } catch (const std::exception &) { refused = true; }
      need(refused,"corrupt evidence accepted"); ++controls;
    }
    value["corrupt_readback_controls"] = controls;
    std::ofstream out(dir/"qualification.json"); out << value.dump(2) << '\n';
    need(bool(out),"cannot write qualification");
    std::cout << "Verified acquired retained pins, two full native claims, six comparisons, tick 1 and lease release; "
              << controls << " corrupt readbacks refused.\n";
    return 0;
  } catch (const std::exception &e) { std::cerr << "retained acceptance: " << e.what() << '\n'; return 1; }
}
