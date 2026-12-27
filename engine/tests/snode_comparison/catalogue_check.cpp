// Detached comparison against a retained operator capture. No study edits.
#include "bindings.h"
#include "coherence.h"
#include "shared_manager.h"
#include "json.hpp"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>

namespace comparison::catalogue {
using Json=nlohmann::json;
using Timer=std::chrono::steady_clock;
constexpr bool localEdit=true;
template<class F> double milliseconds(F fn) {
  auto begin=Timer::now();
  fn();
  return std::chrono::duration<double,std::milli>(Timer::now()-begin).count();
}
#include "cover_fragments.inc"

warm::ObjectKey prefix(const char *key) {
  return {{},codec::decode_token_id(key).value()};
}

Input acquire() {
  auto env=std::getenv("HCP_RETAINED_WARM_CONTEXT");
  auto connection=std::getenv("HCP_WARM_TEST_CONNINFO");
  require(env && connection,"expected trusted v3 context and dedicated Warm connection");
  auto config=Json::parse(env);
  auto &pin=config.at("composed_recipe");
  warm::Uuid owner(config.at("instance").get<std::string>());
  warm::BundleRef ref{warm::Uuid(pin.at("selection").get<std::string>()),
                      warm::Uuid(pin.at("revision").get<std::string>())};
  warm::Toolbox store(connection,{warm::new_uuid(),owner,warm::WriterRole::Reader});
  warm::SharedManager manager(store,{prefix("00"),prefix("02")},{},{ref});
  auto ticket=manager.configured_ticket(ref);
  auto consumer=warm::new_uuid();
  auto value=manager.acquire(ticket,consumer);
  manager.release(ticket,consumer);
  auto &b=value.bundle;
  require(b.recipe_version==3 && b.owner==owner && b.ref.selection==ref.selection &&
          b.ref.revision==ref.revision && b.focal_fields.empty(),"expected unrestricted v3 publication");
  std::cout<<"roots="<<b.selections.size()<<" paths="<<b.structural_occurrences.size()
           <<" pins="<<b.tools.size()<<" nodes="<<b.nodes.size()<<'\n';
  return {std::move(b),{},{}};
}

using K=warm::FieldKind;
void inventory(const Input &in) {
  // Upper inventory from declared paths, irrespective of current cover.
  // Descendants below a terminal binding have no separate exposure here.
  const auto &b=in.bundle;
  Catalog index(in,nullptr);
  std::map<warm::ObjectKey,const warm::Tool *> tools;
  for (auto &t:b.tools) tools.emplace(t.ref.object,&t);
  std::set<warm::ObjectKey> definitions,ordinal,memberships,roots;
  std::set<Id> organizers;
  auto ancestors=[&](auto &&visit,const warm::Tool &t)->void {
    for (auto &g:t.member_of)
      if (memberships.insert(g.object).second) visit(visit,*tools.at(g.object));
  };
  std::size_t width=0,over=0;
  for (auto &[entry,records]:index.records) {
    width=std::max(width,records.size());
    over+=records.size()>8;
    for (auto &row:records) {
      definitions.insert(row.definition);
      ancestors(ancestors,*tools.at(row.definition));
      if (row.id.path.empty()) roots.insert(row.definition);
      else {
        auto parent=row.id;
        parent.path.pop_back();
        organizers.insert(parent);
        ordinal.insert(row.definition);
      }
    }
  }
  std::cout<<"root_pins="<<roots.size()<<" max_paths="<<width<<" above_eight="<<over
           <<" potential_definition="<<definitions.size()<<" ordinal="<<ordinal.size()
           <<" organizer="<<organizers.size()<<" membership="<<memberships.size()<<'\n';
  Fragments parts;
  HostWork work;
  try {
    combine(in,parts,nullptr,&index,work);
    throw std::runtime_error("review newly supported fragment path");
  } catch (const std::runtime_error &e) {
    require(std::string(e.what())=="single-level comparison" && !work.projected,
            "unexpected fragment outcome");
    std::cout<<"combine="<<e.what()<<" projected="<<work.projected<<'\n';
  }
}

using Key=std::string;
using Contribution=std::tuple<Key,Id,unsigned,Count>;
using Receipt=std::tuple<Key,Id,bool,bool,Count,Count>;
struct Ledger {
  std::multiset<Key> fields;
  std::multiset<Contribution> sources;
  std::multiset<Receipt> reads;
};
template<class T> bool compare_rows(const char *label,const std::multiset<T> &ref,
                                   const std::multiset<T> &candidate) {
  std::vector<T> missing,extra;
  std::set_difference(ref.begin(),ref.end(),candidate.begin(),candidate.end(),std::back_inserter(missing));
  std::set_difference(candidate.begin(),candidate.end(),ref.begin(),ref.end(),std::back_inserter(extra));
  auto duplicates=candidate.size()-std::set<T>(candidate.begin(),candidate.end()).size();
  std::cout<<' '<<label<<'='<<candidate.size()<<'/'<<missing.size()<<'/'<<extra.size()<<'/'<<duplicates;
  return missing.empty() && extra.empty() && !duplicates;
}

void check_frame(const Input &in,const Json &event) {
  // Only pins and exposure enter Shape. The native report is an independent
  // witness. Normalize process-local records to occurrence and field identities.
  Shape shape(in);
  Ledger actual,ref;
  std::size_t contexts=0,singletons=0;
  for (auto &f:shape.fields) {
    actual.fields.insert(f.key);
    contexts+=f.contextual.size();
    singletons+=f.sources.size()==1;
    for (auto &[id,ordinal,n]:f.sources) actual.sources.emplace(f.key,id,ordinal,n);
  }
  for (auto &[id,rows]:shape.reads) for (auto &r:rows)
    actual.reads.emplace(shape.fields.at(r.field).key,id,r.self,r.contextual,r.weight,shape.masses.at(id));

  const auto &shot=event.at("observation");
  auto prefix=shot.at("capture").at("study").get<Key>()+"/";
  std::map<Key,Id> paths;
  for (auto &[id,m]:shape.masses) paths.emplace(prefix+name(id),id);
  std::map<int,Id> bodies;
  State observed;
  for (auto &p:shot.at("particles")) {
    auto id=paths.at(p.at("id"));
    require(bodies.emplace(p.at("slot").get<int>(),id).second &&
            observed.bodies.emplace(id,Body{}).second &&
            p.at("exact_mass")==std::to_string(shape.masses.at(id)),"particle identity or mass");
    observed.bodies.at(id).xyz=p.at("position").get<XYZ>();
    require(p.at("definition")==warm::key(shape.branches.at(id)->ref.object),"particle definition");
  }
  require(observed.bodies.size()==paths.size(),"missing body");
  std::map<int,Key> records,packets;
  std::map<Key,Key> comparisons;
  std::set<std::pair<Key,Id>> donors;
  for (auto &f:event.at("live_fields")) {
    auto owner=f.contains("organizer") ? name(paths.at(f.at("organizer"))) : "";
    auto kind=f.at("kind").get<int>();
    require(kind>=0 && kind<=2,"unrecognized role");
    auto key=identity(K(kind),f.at("object"),f.value("use",""),owner);
    ref.fields.insert(key);
    require(records.emplace(f.at("record").get<int>(),key).second &&
            comparisons.emplace(f.at("comparison").get<Key>(),key).second &&
            observed.fields.emplace(key,Point{}).second,"duplicate native field");
    auto &point=observed.fields.at(key);
    point.xyz=f.at("position").get<XYZ>();
    point.mass=f.at("mass").get<float>();
  }
  for (auto &p:event.at("participation")) {
    auto &field=records.at(p.at("field_record"));
    auto &id=paths.at(p.at("occurrence"));
    donors.emplace(field,id);
    ref.sources.emplace(field,id,p.at("ordinal").get<unsigned>(),std::stoull(p.at("exact_count").get<Key>()));
  }
  auto &trace=shot.at("response_trace");
  require(trace.at("status")=="ok","missing response trace");
  for (auto &packet:trace.at("packets"))
    require(packets.emplace(packet.at("slot").get<int>(),comparisons.at(packet.at("comparison"))).second,
            "duplicate packet");
  std::size_t zero=0;
  for (auto &r:trace.at("rows")) {
    zero+=r.at("delta").get<XYZ>()==XYZ{};
    auto &field=packets.at(r.at("parent"));
    auto &id=bodies.at(r.at("body").at("record"));
    bool self=r.at("kind")=="preferred_point";
    require(self || r.at("kind")=="local","unexpected response role");
    ref.reads.emplace(field,id,self,!self && !donors.count({field,id}),
                      std::stoull(r.at("numerator").get<Key>()),
                      std::stoull(r.at("denominator").get<Key>()));
  }
  std::cout<<event.at("command").get<Key>()<<" tick="<<event.at("completed_tick")
           <<" bodies="<<observed.bodies.size()<<" singleton="<<singletons<<" zero="<<zero;
  bool ok=compare_rows("fields",ref.fields,actual.fields);
  ok&=compare_rows("sources",ref.sources,actual.sources);
  ok&=compare_rows("reads",ref.reads,actual.reads);
  std::cout<<" contexts="<<contexts<<" packed_demand="
           <<2*actual.sources.size()+contexts+actual.reads.size()<<std::endl;
  require(ok,"relationship difference");

  // Keep native XYZ and mass. Supply the independent pinned source rows
  // to the existing FP32 centre audit only after exact ledger comparison.
  for (auto &field:shape.fields) observed.fields.at(field.key).ordered=field.sources;
  double largest=0;
  coherence::inspect_centres(observed,[&](const Key &key,int,double,double,double error,double bound){
    largest=std::max(largest,std::abs(error));
    require(std::abs(error)<=bound,key+" published centre");
  });
  std::cout<<"max_component_error="<<largest<<'\n';
}

// #521 and #522 verification inputs only. No field or body counts supplied.
void check(Input &in,const char *path,bool restore) {
  auto &b=in.bundle;
  auto use=std::find_if(b.selections.begin(),b.selections.end(),[](auto &s){return s.entry==465;});
  require(use!=b.selections.end() && use->exposure==warm::Exposure::Aggregate,"expected folded root");
  auto expand=[&] {
    use->exposure=warm::Exposure::Parts;
    use->parts={{465,{}},{465,{0}},{465,{0,0}}};
  };
  auto second=[&] {use->parts.push_back({465,{0,1}});};
  std::vector<Key> commands;
  if (restore) {
    expand();
    second();
    commands={"create","tick","refold","tick"};
  } else commands={"create","tick","expand","tick","expand","tick","refold","tick"};
  std::ifstream file(path);
  std::string line;
  std::size_t next=0;
  bool pinned=false;
  while (std::getline(file,line)) {
    auto event=Json::parse(line);
    auto command=event.at("command").get<Key>();
    if (command=="catalogue_available") {
      require(event.at("selection")==b.ref.selection.str() &&
              event.at("revision")==b.ref.revision.str(),"capture publication");
      pinned=true;
    }
    if (!event.contains("live_fields")) continue;
    require(pinned && command==commands.at(next) && event.at("status")=="ok","capture order");
    if (command=="expand") {
      if (next==2) expand();
      else second();
    }
    if (command=="refold") *use={465,warm::Exposure::Aggregate,{}};
    check_frame(in,event);
    ++next;
  }
  require(next==commands.size(),"incomplete capture");
}
} // namespace comparison::catalogue

int main(int argc,char **argv) {
  try {
    using namespace comparison::catalogue;
    comparison::require(argc==3,"expected composed and resumed JSONL captures");
    auto in=acquire();
    inventory(in);
    check(in,argv[1],false);
    check(in,argv[2],true);
    return 0;
  } catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}
