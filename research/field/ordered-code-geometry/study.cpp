#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

#include "capture_options.h"
#include "engine/device.h"
#include "field/prepared_storage.h"
#include "field/tick_execution.h"
#include "opposition.h"
#include "projection.h"
#include "snapshot.h"

namespace field::testing {
struct TickExecutionAccess {
  static UpdateResult admit(Harness &h,const std::vector<UpdateCommand> &commands,
                            const std::vector<PlacementIntrinsic> &bodies,
                            const std::vector<FrameAnchor> &starts,const LiveRefreshSpec &spec) {
    return h.stage_current_admission(h.prepared_storage().generation,commands.data(),commands.size(),
        bodies.data(),bodies.size(),spec,UINT64_MAX,1,UINT64_MAX,true,true,
        nullptr,0,nullptr,0,nullptr,0,starts.data());
  }
  static void attach_projection(Harness &h,ordered_codes::Projection &projection,
                                ordered_codes::OrderedOpposition *opposition,const float &sideways) {
    auto &tick=*h.tick_execution_;
    tick.code_geometry_work_=projection.work_bound();
    if (opposition) {
      tick.code_geometry_work_+=opposition->work_bound;
      tick.code_geometry_projection_=[&projection,opposition,&sideways,groups=h.group_array_.get()](
          auto &accepted,auto &candidate,auto &work) {
        opposition->apply(accepted,candidate,work,*groups,sideways);
        projection(accepted,candidate,work);
      };
    } else {
      tick.code_geometry_projection_=std::ref(projection);
    }
  }
};
}

namespace ordered_codes {
namespace {
using namespace field;
using viewport::Json;
constexpr std::string_view snapshot_sha="4408fd55e8884efa6a1b575b7e317aea17bdea922b09fab193cf9f7f65456dc8";

void require(bool value,const char *why) {
  if (!value) throw std::runtime_error(why);
}

struct Token {
  std::string spelling;
  std::uint64_t mass;
  std::map<unsigned,std::string> parents;
};
struct Sample {
  std::map<std::string,Token> tokens;
  std::map<std::string,std::string> widths;
  std::set<std::pair<std::string,std::string>> members;
};

Sample read_sample(const char *path) {
  std::ifstream input(path);
  std::string line;
  require(bool(std::getline(input,line)) && line==std::string("snapshot\t")+std::string(snapshot_sha),
      "the sample does not pin the retained Cold snapshot");
  Sample out;
  while (std::getline(input,line)) {
    std::istringstream row(line);
    std::vector<std::string> cells;
    for (std::string cell;std::getline(row,cell,'\t');) cells.push_back(std::move(cell));
    if (cells.at(0)=="token") {
      require(cells.size()==4 && out.tokens.emplace(cells[1],Token{cells[2],std::stoull(cells[3]),{}}).second,
          "duplicate Cold definition");
    } else if (cells[0]=="parent") {
      require(cells.size()==5,"malformed Cold parent");
      require(out.tokens.at(cells[1]).parents.emplace(std::stoul(cells[2]),cells[3]).second,
          "duplicate Cold parent ordinal");
      if (cells[4]!="\\N")
        require(std::stoull(cells[4])==out.tokens.at(cells[3]).mass,"stored Cold parent mass disagrees");
    } else if (cells[0]=="member_of") {
      require(cells.size()==3 && out.widths.emplace(cells[1],cells[2]).second,"unexpected additional code membership");
    } else {
      require(cells.size()==3 && cells[0]=="members" && out.members.emplace(cells[1],cells[2]).second,
          "invalid reciprocal Cold membership");
    }
  }
  return out;
}

struct Code {
  std::string scalar, definition, width;
  std::vector<std::string> byte_definitions;
  CodeFrame frame;
};

std::vector<Code> occupied_codes(const Sample &sample) {
  std::vector<Code> codes{
      {"U+10AA","00.00.00.03.Zm",{}, {},{}}, {"U+1000","00.00.00.03.X2",{}, {},{}},
      {"U+1F642","00.00.00.1G.Oo",{}, {},{}}, {"U+10000","00.00.00.10.00",{}, {},{}}};
  int next=0;
  for (auto &code : codes) {
    const auto &source=sample.tokens.at(code.definition);
    code.width=sample.widths.at(code.definition);
    require(sample.members.count({code.width,code.definition})==1,"Cold membership is not reciprocal");
    const auto count=source.parents.size();
    require((count==3 && sample.tokens.at(code.width).spelling=="Three-Byte Codes") ||
            (count==4 && sample.tokens.at(code.width).spelling=="Four-Byte Codes"),"invalid width label");
    require(source.mass==2*count,"Cold code mass disagrees with its bytes");
    code.frame.centre=next++;
    std::string encoding;
    for (unsigned slot=0;slot<count;++slot) {
      const auto &definition=source.parents.at(slot);
      const auto &byte=sample.tokens.at(definition);
      require(byte.mass==2 && byte.parents.size()==2,"folded byte mass is not two nibble contributions");
      std::string spelling;
      for (unsigned nibble=0;nibble<2;++nibble) {
        const auto &leaf=sample.tokens.at(byte.parents.at(nibble));
        require(leaf.mass==1 && leaf.parents.empty(),"unexpected base nibble");
        spelling+=leaf.spelling;
      }
      require(spelling==byte.spelling,"Cold byte notation disagrees with its ordered nibbles");
      encoding+=byte.spelling;
      code.byte_definitions.push_back(definition);
      code.frame.bytes.push_back(next++);
    }
    require(encoding==source.spelling,"Cold code notation disagrees with its ordered bytes");
  }
  return codes;
}

struct Receiver { int body; unsigned ordinal; std::uint64_t weight; };
struct Relation { std::string kind, binding; int ordinal; std::vector<Receiver> members; };

std::vector<Relation> relations(const Sample &sample,const std::vector<Code> &codes) {
  std::map<std::string,std::vector<const Code *>> cohorts;
  std::vector<Relation> graph;
  for (const auto &code : codes) {
    cohorts[code.width].push_back(&code);
    for (unsigned slot=1;slot<code.frame.bytes.size();++slot)
      graph.push_back({"adjacent",code.definition,int(slot-1),
          {{code.frame.bytes[slot-1],slot-1,2},{code.frame.bytes[slot],slot,2}}});
  }
  for (const auto &[width,cohort] : cohorts) {
    require(cohort.size()==2,"width cohort requires its two declared sample sources");
    const auto &a=*cohort[0], &b=*cohort[1];
    const auto mass=sample.tokens.at(a.definition).mass;
    require(mass==sample.tokens.at(b.definition).mass,"width cohort has unequal code masses");
    graph.push_back({"width",width,-1,{{a.frame.centre,0,mass},{b.frame.centre,0,mass}}});
    for (unsigned slot=0;slot<a.frame.bytes.size();++slot)
      graph.push_back({"corresponding",width,int(slot),
          {{a.frame.bytes[slot],slot,2},{b.frame.bytes[slot],slot,2}}});
  }
  return graph;
}

using Starts = std::array<FrameAnchor,4>;
Starts start_shape(std::size_t width,bool second) {
  if (width==3) {
    if (second) return {{{-1.4,-0.35,0.25},{0.1,0.98,-0.34},{1.78,-0.12,0.34},{}}};
    return {{{-1.8,0,0},{0,1.02,0},{1.8,0,0.25},{}}};
  }
  if (second) return {{{0.05,0,0},{1.51,1.4,0.31},{2.76,0.02,1.18},{3.22,-1.21,-0.42}}};
  return {{{0,0,0},{2.05,0,0},{2.74,1.93,0},{2.87,2.62,1.93}}};
}

double distance(const FrameAnchor &a,const FrameAnchor &b) {
  return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
}

void place(const std::vector<Code> &codes,std::vector<FrameAnchor> &starts,std::string_view pose) {
  for (std::size_t entry=0;entry<codes.size();++entry) {
    const auto &frame=codes[entry].frame;
    const auto width=frame.bytes.size();
    auto points=start_shape(width,pose=="B");
    if (entry%2) points[1][2]+=0x1.4p-5;
    double shortest=std::numeric_limits<double>::infinity();
    for (std::size_t i=0;i<width;++i)
      for (std::size_t j=i+1;j<width;++j)
        shortest=std::min(shortest,distance(points[i],points[j]));
    require(shortest>byte_span,"starting slots must be separated");
    const double scale=pose=="near" ? (byte_span+0x1p-19)/shortest : 1;
    FrameAnchor anchor{entry%2 ? 4. : -4.,width==3 ? -6. : 6.,0.};
    starts[frame.centre]=anchor;
    for (int axis=0;axis<3;++axis) {
      double mean=0;
      for (std::size_t i=0;i<width;++i) mean+=points[i][axis];
      mean/=double(width);
      for (std::size_t i=0;i<width;++i)
        starts[frame.bytes[i]][axis]=float(anchor[axis]+scale*(points[i][axis]-mean));
    }
  }
}

std::vector<FrameAnchor> isolated_start(bool straight) {
  const float rise=straight ? 0.f : 0.1875f;
  const double axial=std::sqrt(byte_span*byte_span-double(rise)*rise);
  float x=float(axial);
  if (x<axial) x=std::nextafter(x,std::numeric_limits<float>::infinity());
  return {{-x,-rise/3,0},{0,2*rise/3,0},{x,-rise/3,0}};
}

constexpr auto hierarchy=PreparedHierarchyMode::IndependentFields;
constexpr auto motion=PreparedMotion::DirectTarget;
constexpr auto response=RetainedResponse::CohesionAndSeparation;
constexpr std::uint64_t last_loaded_tick=4096;
constexpr float lateral_displacement=0x1p-15f;

PreparedCapacity capacity(engine::Runtime &runtime,std::size_t bodies,std::size_t fields,
                          std::size_t edges) {
  BudgetDemand limits;
  limits[Budget::Potential]=limits[Budget::Particles]=bodies;
  limits[Budget::Fields]=limits[Budget::CascadeNodes]=fields;
  limits[Budget::Participation]=limits[Budget::CascadeReferences]=edges;
  limits[Budget::CascadeCoverage]=limits[Budget::LiveResponses]=edges;
  limits[Budget::CascadeLevels]=limits[Budget::PlacementCells]=1;
  limits[Budget::References]=16*(bodies+fields+edges);
  limits[Budget::Batch]=limits[Budget::OpeningCommands]=limits[Budget::BootstrapCommands]=bodies+fields+edges;
  limits[Budget::PlacementWork]=limits[Budget::CascadeWork]=limits[Budget::TickWork]=1<<20;
  const auto profile=NumericalProfile::retained(RetainedRounding::Directional);
  limits[Budget::ScratchBytes]=detail::PreparedStorage::required_scratch(limits,runtime.on_cuda(),
      profile,hierarchy,motion,true,response)+32*1024*1024;
  return PreparedCapacity(limits,profile,hierarchy,motion,true,response);
}

struct NativeInput {
  std::vector<UpdateCommand> commands;
  std::vector<PlacementIntrinsic> bodies;
  std::vector<LiveRefreshNode> fields;
  std::vector<LiveRefreshContribution> edges;
};

NativeInput prepare(const Sample &sample,const std::vector<Code> &codes,
                    const std::vector<Relation> &graph,int bodies) {
  NativeInput input;
  input.bodies.resize(bodies);
  input.commands.resize(bodies+graph.size());
  const auto add=[&](int body,const std::string &definition,double radius) {
    auto &command=input.commands[body];
    command.operation=UpdateOp::DefineParticle;
    command.address=body;
    command.exact_mass=sample.tokens.at(definition).mass;
    const auto pin=std::distance(sample.tokens.begin(),sample.tokens.find(definition))+1;
    input.bodies[body]={std::uint64_t(body),std::uint64_t(body),double(*command.exact_mass),
        radius,{std::uint64_t(pin),1,true}};
  };
  for (const auto &code : codes) {
    if (code.frame.centre>=0) add(code.frame.centre,code.definition,0);
    for (std::size_t i=0;i<code.frame.bytes.size();++i)
      add(code.frame.bytes[i],code.byte_definitions[i],byte_span/2);
  }
  for (std::size_t f=0;f<graph.size();++f) {
    const auto &relation=graph[f];
    const auto field=bodies+int(f);
    auto &command=input.commands[field];
    command.operation=UpdateOp::DefineField;
    command.address=int(f);
    LiveRefreshNode node;
    node.field_command=field;
    node.comparison=f+1;
    node.calculation=node.storage=engine::numeric::Real::F32;
    node.retained_fraction_bits=23;
    node.units=relation.kind=="width" ? 4.f : float(byte_span);
    node.cohort_begin=input.edges.size();
    node.cohort_count=relation.members.size();
    input.fields.push_back(node);
    for (const auto &member : relation.members) {
      const auto action=int(input.commands.size());
      auto &edge=input.commands.emplace_back();
      edge.operation=UpdateOp::InsertParticipation;
      edge.first=UpdateRef::pending(member.body);
      edge.second=UpdateRef::pending(field);
      edge.position=input.edges.size();
      edge.ordinal=member.ordinal;
      edge.exact_count=member.weight;
      edge.share=1;
      input.edges.push_back({edge.first,{},action});
    }
  }
  return input;
}

Json verify_receivers(Harness &h,const std::vector<Relation> &graph,const NativeInput &input) {
  const auto &state=h.prepared_storage();
  require(state.live.edges==input.edges.size(),"native participation count differs from the code graph");
  std::set<std::pair<int,int>> coverage;
  for (std::size_t i=0;i<state.live.edges;++i) {
    const auto &edge=state.edges[i];
    const auto field=edge.second.address;
    const auto body=edge.first.address;
    const auto &members=graph.at(field).members;
    const auto known=std::find_if(members.begin(),members.end(),[&](auto row) {return row.body==body;});
    require(known!=members.end() && known->ordinal==edge.ordinal && known->weight==state.source_counts[i] &&
            edge.share==1 && coverage.emplace(field,body).second,"native source differs from its pinned slot or width");
  }
  std::vector<int> comparison;
  const auto &tree=h.inspect_live_hierarchy();
  for (const auto &node : tree.nodes) comparison.push_back(int(node.comparison)-1);
  const auto &trace=h.inspect_live_responses(UINT64_MAX);
  require(trace.status==CascadeStatus::Ok && trace.responses==input.edges.size(),"unexpected native receiving count");
  Json rows=Json::array();
  for (std::size_t i=0;i<trace.responses;++i) {
    const auto body=state.particle_headers.at(trace.identities[i]).address;
    const auto field=comparison.at(trace.identities[trace.capacity+i]);
    const auto &relation=graph.at(field);
    const auto receiver=trace.fractions[i];
    const auto denominator=trace.fractions[trace.capacity+i];
    const auto known=std::find_if(relation.members.begin(),relation.members.end(),
        [body](const auto &member) {return member.body==body;});
    const auto mass=std::accumulate(relation.members.begin(),relation.members.end(),std::uint64_t{0},
        [](auto total,const auto &member) {return total+member.weight;});
    require(coverage.erase({field,body})==1 && known!=relation.members.end() &&
        receiver==denominator && receiver==known->weight &&
        trace.values[7*trace.capacity+i]==double(mass),"native receiver changed the expected weight");
    rows.push_back({{"relation",relation.kind},{"binding",relation.binding},{"ordinal",relation.ordinal},
        {"body",body},{"numerator",receiver},{"denominator",denominator},{"inclusive_mass",mass}});
  }
  require(coverage.empty(),"native response missed a prepared source");
  return rows;
}

void verify_first_opposition(const OrderedOpposition &opposition,const std::vector<Point> &start) {
  const auto midpoint=[](const Point &a,const Point &b) {
    return Point{(a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2};
  };
  const auto first=opposition.reading(0), middle=opposition.reading(1), last=opposition.reading(2);
  require(first.before.mass==0 && first.after.mass==4 &&
      first.after.centre==midpoint(start.at(1),start.at(2)),"slot 0 must read both successors");
  require(middle.before.mass==2 && middle.before.centre==start.at(0) &&
      middle.after.mass==2 && middle.after.centre==start.at(2),"slot 1 must read two independent sides");
  require(last.before.mass==4 && last.before.centre==midpoint(start.at(0),start.at(1)) &&
      last.after.mass==0,"slot 2 must read both predecessors");
}

Json split_readback(const OrderedOpposition &opposition) {
  const auto packet=[](const ResponseReading &reading) -> Json {
    if (reading.mass==0) return nullptr;
    return {{"mass",reading.mass},{"centre",reading.centre},{"toward",reading.toward}};
  };
  Json rows=Json::array();
  for (int slot=0;slot<3;++slot) {
    const auto reading=opposition.reading(slot);
    rows.push_back({{"group",packet(reading.group)},{"before",packet(reading.before)},
        {"after",packet(reading.after)},{"displacement",reading.displacement}});
  }
  return rows;
}

void run(const Sample &sample,bool cuda,std::string_view pose,std::uint64_t ticks) {
  const bool isolated=pose=="bent-combined" || pose=="bent-split" || pose=="bent-load" || pose=="straight";
  const bool split=isolated && pose!="bent-combined";
  const bool loaded=pose=="bent-load";
  auto codes=occupied_codes(sample);
  std::vector<Relation> graph;
  if (isolated) {
    codes.resize(1);
    auto &code=codes.front();
    code.frame={-1,{0,1,2}};
    Relation group{"ordered",code.definition,-1,{}};
    for (unsigned slot=0;slot<code.frame.bytes.size();++slot)
      group.members.push_back({code.frame.bytes.at(slot),slot,sample.tokens.at(code.byte_definitions.at(slot)).mass});
    graph.push_back(std::move(group));
  } else {
    graph=relations(sample,codes);
  }
  const int bodies=codes.back().frame.bytes.back()+1;
  std::vector<FrameAnchor> starts(bodies);
  if (isolated) starts=isolated_start(pose=="straight");
  else place(codes,starts,pose);
  const auto input=prepare(sample,codes,graph,bodies);
  const LiveRefreshSpec spec{input.fields.data(),input.fields.size(),nullptr,0,input.edges.data(),input.edges.size()};
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=cuda;
  engine::Runtime runtime(settings);
  require(runtime.on_cuda()==cuda,"requested native backend is unavailable");
  Harness harness(runtime,capacity(runtime,bodies,graph.size(),input.edges.size()));
  harness.set_tick_mode(TickMode::AllLoaded);
  const auto admitted=testing::TickExecutionAccess::admit(harness,input.commands,input.bodies,starts,spec);
  if (admitted.status!=UpdateStatus::Ok) {
    std::cerr << "admission status=" << int(admitted.status) << " budget=" << budget_name(admitted.failure.budget)
              << " required=" << admitted.failure.required << " capacity=" << admitted.failure.capacity << '\n';
    throw std::runtime_error("native code graph admission failed");
  }
  const auto receivers=verify_receivers(harness,graph,input);
  std::vector<int> records(bodies,-1);
  for (const auto &body : harness.prepared_storage().particle_headers)
    if (body.record>=0) records.at(body.address)=body.record;
  std::vector<CodeFrame> native;
  Json definitions=Json::array();
  for (const auto &code : codes) {
    auto frame=code.frame;
    if (frame.centre>=0) frame.centre=records.at(frame.centre);
    for (auto &slot : frame.bytes) slot=records.at(slot);
    native.push_back(std::move(frame));
    const auto &record=sample.tokens.at(code.definition);
    definitions.push_back({{"scalar",code.scalar},{"definition",code.definition},{"width",code.width},
        {"width_name",sample.tokens.at(code.width).spelling},{"mass",record.mass},
        {"notation",record.spelling},{"byte_definitions",code.byte_definitions},
        {"centre_body",code.frame.centre},{"slot_bodies",code.frame.bytes}});
  }
  Json init{{"event","create"},{"actual_backend",cuda ? "native_cuda" : "native_cpu"},{"pose",pose},
      {"snapshot",snapshot_sha},{"byte_span_base",byte_span},{"code_units_base",4},
      {"surface_allowance_base",contact_allowance},{"codes",definitions},{"receivers",receivers}};
  if (isolated) {
    init["opposition"]=split ? "before_and_after" : "combined_peers";
    init["sideways_last_tick"]=loaded ? last_loaded_tick : 0;
    init["sideways_z_per_tick"]=loaded ? lateral_displacement : 0;
  }
  if (cuda) init["device"]=engine::bound_cuda_device().name;
  std::cout << init.dump() << '\n';

  float sideways=0;
  std::optional<OrderedOpposition> opposition;
  if (split) {
    std::array<OrderedSlot,3> slots{};
    for (const auto &member : graph.front().members)
      slots.at(member.ordinal)={records.at(member.body),member.weight};
    const auto &field_rows=harness.prepared_storage().field_headers;
    const auto group=std::find_if(field_rows.begin(),field_rows.end(),
        [](const auto &row) {return row.record>=0 && row.address==0;});
    require(group!=field_rows.end(),"ordered group is missing its native record");
    opposition.emplace(runtime,slots,group->record);
  }
  Projection project(runtime,bodies,native);
  testing::TickExecutionAccess::attach_projection(harness,project,split ? &*opposition : nullptr,sideways);
  harness.inspect_prepared();
  std::vector<Point> published(bodies);
  for (int i=0;i<bodies;++i)
    for (int axis=0;axis<3;++axis)
      published[i][axis]=float(harness.supplied_position(axis,records[i]));
  std::cout << Json{{"tick",0},{"published",published}}.dump() << '\n';
  Parameters64 parameters;
  parameters.dt=1e-6;
  std::vector<int> contacts(codes.size());
  for (std::uint64_t tick=1;tick<=ticks;++tick) {
    sideways=loaded && tick<=last_loaded_tick ? lateral_displacement : 0;
    const auto next=harness.tick_prepared(admitted.generation,parameters);
    if (next.status!=TickStatus::Ok || next.completed_ticks!=tick)
      std::cout << Json{{"event","stop"},{"tick",next.completed_ticks},{"attempted",tick},
          {"reason","tick_refused"},{"status",int(next.status)}}.dump() << '\n';
    require(next.status==TickStatus::Ok && next.completed_ticks==tick,"ordered code tick was refused");
    if (split && tick==1) verify_first_opposition(*opposition,published);
    const auto changes=harness.position_updates(next);
    for (std::size_t row=0;row<changes.size();++row) {
      const auto update=changes.at(row);
      require(update.xyz.has_value(),"native publication contains invalid coordinates");
      published.at(update.body.address)=*update.xyz;
    }
    std::vector<Point> proposed(bodies);
    for (int i=0;i<bodies;++i) proposed[i]=project.proposal(records.at(i));
    const auto &mask=project.contact_masks();
    for (std::size_t i=0;i<codes.size();++i) contacts[i]|=mask[i];
    Json entry{{"tick",tick},{"proposed",proposed},{"published",published},{"projected",mask}};
    if (split) {
      entry["sideways_z"]=sideways;
      entry["readings"]=split_readback(*opposition);
    }
    std::cout << entry.dump() << '\n';
  }
  if (pose=="near")
    require(std::all_of(contacts.begin(),contacts.end(),[](int mask) {return mask!=0;}),
        "close-start control did not exercise the projector for every code");
  std::cout << Json{{"event","stop"},{"tick",ticks},{"reason","scripted_tick_limit"}}.dump() << '\n';
}
}
}

int main(int argc,char **argv) {
  try {
    using namespace ordered_codes;
    require(argc==5,"usage: viewport_ordered_code_geometry COLD_SAMPLE cpu|cuda POSE TICKS");
    const std::string_view backend=argv[2], pose=argv[3];
    require(backend=="cpu" || backend=="cuda","expected cpu or cuda");
    require(pose=="A" || pose=="B" || pose=="near" || pose=="bent-combined" ||
        pose=="bent-split" || pose=="bent-load" || pose=="straight","unrecognized pose");
    run(read_sample(argv[1]),backend=="cuda",pose,viewport::parse_count("ticks",argv[4],1,UINT64_MAX-1));
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
