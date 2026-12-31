// Test fixture for the ordinary ComposedSNode owner. Never publish a variant
// or transplant a checkpoint. Only the selected root visit order can change.
#include "assembly/composed_snode.h"
#include "shared_manager.h"
#include "signal_guard.h"
#include "json.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>

namespace {
using Json = nlohmann::json;
using Frame = assembly::ComposedFrame;
using Point = std::array<float,3>;

void check(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}

void unchanged(const Frame &start, const Frame &frame) {
  check(start.generation == frame.generation && start.paths == frame.paths &&
        start.bodies.size() == frame.bodies.size() && start.fields.size() == frame.fields.size() &&
        start.links.size() == frame.links.size(), "folded inventory changed");
  for (size_t i=0; i<frame.bodies.size(); ++i) {
    auto &a=start.bodies[i], &b=frame.bodies[i];
    check(a.slot==b.slot && a.definition==b.definition && a.claim==b.claim &&
          a.radius==b.radius, "changed occurrence or claim");
  }
  for (size_t i=0; i<frame.fields.size(); ++i) {
    auto &a=start.fields[i], &b=frame.fields[i];
    check(a.slot==b.slot && a.definition==b.definition && a.organizer==b.organizer &&
          a.mass==b.mass && a.kind==b.kind, "changed field");
  }
  for (size_t i=0; i<frame.links.size(); ++i) {
    auto &a=start.links[i], &b=frame.links[i];
    check(a.field==b.field && a.body==b.body && a.ordinal==b.ordinal &&
          a.weight==b.weight && a.role==b.role, "changed contribution");
  }
}

void run(const warm::Bundle &pin, const Json &input, const std::string &arm, int ticks) {
  auto recipe=pin;
  assembly::ComposedPose poses;
  std::map<float,std::vector<size_t>> groups;
  auto &roots=input.at("roots");
  check(recipe.selections.size()==roots.size(), "wrong capture size");
  for (size_t i=0; i<roots.size(); ++i) {
    auto &s=recipe.selections.at(i);
    check(s.entry==i && s.exposure==warm::Exposure::Aggregate, "expected catalogue order");
    poses[{i,{}}]=roots.at(i).at("position").get<Point>();
    groups[roots.at(i).at("radius").get<float>()].push_back(i);
  }
  auto &order=recipe.selections;
  if (arm=="reverse" || arm=="shuffle") {
    recipe.ref={warm::new_uuid(),warm::new_uuid()}; // distinct, test-local declaration
    if (arm=="reverse") std::reverse(order.begin(),order.end());
    else std::shuffle(order.begin(),order.end(),std::mt19937(17));
  } else if (arm=="alternate") {
    // Preserve the entire occupied volume. Assign each pose to a root of equal radius.
    std::mt19937 rng(41);
    auto original=poses;
    for (const auto &group:groups) {
      auto indices=group.second;
      std::shuffle(indices.begin(),indices.end(),rng);
      for (size_t i=0; i<indices.size(); ++i)
        poses.at({group.second[i],{}})=original.at({indices[i],{}});
    }
  } else check(arm=="catalogue", "unknown arm");
  std::vector<size_t> intended;
  for (auto &s:order) intended.push_back(s.entry);
  auto source=assembly::ActiveAssembly::assemble(std::move(recipe),warm::new_uuid(),false);
  auto &declaration=source.shared_recipe();
  engine::InstanceSettings settings;
  settings.cpu_threads=2;
  assembly::ComposedSNode owner(settings,source.owner(),source,&poses);
  check(!owner.on_cuda(), "expected CPU");
  auto start=owner.observe();
  check(start.tick==0 && start.bodies.size()==roots.size(), "unexpected admission");
  Json meta={{"owner","composed_snode"},{"backend","native_cpu"},{"ticks",ticks},
             {"selection",std::string(pin.ref.selection.str())},{"revision",std::string(pin.ref.revision.str())}};
  for (const auto &b:start.bodies) {
    auto &id=owner.identity(b.slot);
    auto &tool=declaration.tools.at(b.definition);
    auto &row=roots.at(id.entry);
    check(id.path.empty() && size_t(b.slot)==meta["entries"].size() &&
          id.entry==intended.at(b.slot) && b.position==poses.at(id) &&
          b.radius==row.at("radius") && tool.mass.value()==row.at("mass") &&
          warm::key(tool.ref.object)==row.at("definition"), "incorrect slot or pose");
    meta["entries"].push_back(id.entry);
  }
  for (auto &f:start.fields) {
    check(f.organizer<0, "unexpected local field");
    meta["fields"].push_back({f.slot,int(f.kind),warm::key(declaration.tools.at(f.definition).ref.object),f.mass});
  }
  for (auto &l:start.links) {
    check(l.role==Frame::Source, "unexpected non-source");
    meta["links"].push_back({l.field,l.body,l.ordinal,l.weight});
  }
  std::ofstream data;
  data.exceptions(std::ios::failbit|std::ios::badbit);
  data.open(arm+".json");
  data<<meta<<'\n';
  data.close();
  data.open(arm+".f32",std::ios::binary);
  auto record=[&](const Frame &frame) {
    for (auto &b:frame.bodies) data.write(reinterpret_cast<const char *>(b.position.data()),12);
    for (auto &f:frame.fields) data.write(reinterpret_cast<const char *>(f.centre.data()),12);
  };
  record(start);
  using Clock=std::chrono::steady_clock;
  double seconds=0;
  for (int tick=1; tick<=ticks; ++tick) {
    check(!viewport::stop_requested(), "interrupted");
    auto before=Clock::now();
    owner.tick();
    seconds+=std::chrono::duration<double>(Clock::now()-before).count();
    auto frame=owner.observe();
    check(frame.tick==unsigned(tick), "tick discontinuity");
    unchanged(start,frame);
    record(frame);
    if (tick==1 || tick==10 || tick%50==0 || tick==ticks) {
      data.flush();
      std::cout<<arm<<" native_cpu tick "<<tick<<" cumulative tick seconds "<<seconds<<std::endl;
    }
  }
  data.close();
}
} // namespace

int main(int argc,char **argv) try {
  check(argc==3 && std::getenv("HCP_WARM_TEST_CONNINFO"), "expected arm, ticks and isolated Warm connection");
  viewport::install_stop_handlers();
  auto input=Json::parse(std::ifstream("start.json"));
  auto &context=input.at("context");
  auto &ref=context.at("composed_recipe");
  warm::BundleRef pin{warm::Uuid(ref.at("selection").get<std::string>()),
                      warm::Uuid(ref.at("revision").get<std::string>())};
  warm::Toolbox store(std::getenv("HCP_WARM_TEST_CONNINFO"),
      {warm::new_uuid(),warm::Uuid(context.at("instance").get<std::string>()),warm::WriterRole::Reader});
  warm::SharedManager manager(store,{{{},*codec::decode_token_id("00")},{{},*codec::decode_token_id("02")}},{},{pin});
  auto ticket=manager.configured_ticket(pin);
  auto consumer=warm::new_uuid();
  auto [acquired,guard]=viewport::acquire_guarded([&]{return manager.acquire(ticket,consumer);},
                                                [&]{manager.release(ticket,consumer);});
  run(acquired.bundle,input,argv[1],std::stoi(argv[2]));
  guard.release();
  return 0;
} catch (const std::exception &error) {
  std::cerr<<"folded comparison: "<<error.what()<<'\n';
  return 1;
}
