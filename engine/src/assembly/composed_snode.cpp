#include "assembly/composed_snode.h"

#include "engine/snode_tree_owner.h"
#include "field/composed_kernels.h"
#include "taichi/rhi/common/host_memory_pool.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cmath>
#include <cstring>
#include <limits>
#include <random>
#include <set>

namespace assembly {
namespace {
using namespace taichi::lang;
using namespace field::composed;
using Code=engine::CompiledKernel;
using Id=warm::OccurrenceId;
using Key=warm::ObjectKey;
using Frame=ComposedFrame;
static_assert(int(Frame::Source)==int(ReadRole::Source) && int(Frame::Preferred)==int(ReadRole::Preferred) &&
              int(Frame::Context)==int(ReadRole::Context));

void require(bool ok,const char *message) {
  if (!ok) throw ComposedRefusal(message);
}
int index_of(std::size_t size) {
  require(size<INT_MAX,"SNode index range");
  return int(size);
}
int bits(float x) { int v; std::memcpy(&v,&x,sizeof v); return v; }
float real32(int v) { float x; std::memcpy(&x,&v,sizeof x); return x; }
Id child(Id parent,unsigned ordinal) { parent.path.push_back(ordinal); return parent; }

struct Tree:Banks {
  std::vector<Id> ids;
  std::map<Id,int> slots;
  // Temporary upload only. No host sources, readers or projection rows.
  std::vector<int> construct(SNode &root,const warm::Bundle &b,const std::optional<Id> &focus) {
    std::map<Key,int> pins;
    for (auto &t:b.tools) pins.emplace(t.ref.object,index_of(pins.size()));
    std::vector<int> definitions,targets,members;
    for (auto &t:b.tools) {
      std::set<int> closure;
      auto collect=[&](auto &&visit,const warm::Tool &tool)->void {
        for (auto &ref:tool.member_of) {
          auto id=pins.at(ref.object);
          if (closure.insert(id).second) visit(visit,b.tools.at(id));
        }
      };
      collect(collect,t);
      // Naming-only tools need no physical mass.
      definitions.insert(definitions.end(),{int(t.mass.value_or(0)),index_of(targets.size()),
          index_of(t.parents.size()),index_of(members.size()),index_of(members.size()+closure.size())});
      members.insert(members.end(),closure.begin(),closure.end());
      for (auto &edge:t.parents) targets.push_back(pins.at(edge.target.object));
    }
    std::map<Key,double> radii;
    for (auto &g:b.geometry) if (!g.spheres.empty()) radii.emplace(g.object,g.spheres.front().radius);
    std::map<Id,const warm::StructuralOccurrence *> declared;
    for (auto &row:b.structural_occurrences) declared.emplace(row.id,&row);
    for (auto &s:b.selections) ids.push_back({s.entry,{}});
    std::vector<int> levels;
    for (auto &node:b.nodes)
      levels.push_back(node.role==warm::ScaleRole::Root || node.role==warm::ScaleRole::PrimaryStep
                       ? index_of(levels.size()) : levels.at(node.parent));

    int width=PathWords;
    if (focus) {
      require(declared.count(*focus),"unknown primary focus");
      primary.units=b.nodes.at(declared.at(*focus)->node).units.value();
      primary.pitch=std::numeric_limits<double>::infinity();
      width=Active;
    }
    // Warm validates the construction DAG. Count worst-case parcel visits
    // once per definition, including the undeclared suffixes. No leaf
    // binding, field list or expanded occurrence tree is uploaded.
    struct Bound { std::size_t leaves{},links{}; int depth{}; };
    std::vector<Bound> bounds(pins.size());
    auto measure=[&](auto &&visit,int pin)->Bound {
      auto &r=bounds.at(pin);
      if (r.depth) return r;
      auto d=definitions.data()+DefWords*pin;
      require(d[Mass]>0 && d[Mass]<=1<<24,"non-physical constituent mass");
      r.leaves=d[Width]?0:1;
      for (int j=0;j<d[Width];++j) {
        auto part=visit(visit,targets.at(d[First]+j));
        r.leaves+=part.leaves;
        r.links+=part.links;
        index_of(r.links);
        r.depth=std::max(r.depth,part.depth);
      }
      r.links+=r.leaves*(2u+d[End]-d[Groups]);
      index_of(r.links);
      ++r.depth;
      return r;
    };
    roots=index_of(ids.size());
    int depth=0;
    std::vector<int> data,addresses;
    std::size_t capacity=0;
    std::uint64_t mass=0;
    for (std::size_t j=0;j<ids.size();++j) {
      auto id=ids[j];
      slots.emplace(id,index_of(j));
      auto &row=*declared.at(id);
      int pin=pins.at(row.definition);
      auto &t=b.tools.at(pin);
      require(t.mass && *t.mass<=1u<<24,"non-physical definition mass");
      mass+=*t.mass;
      require(mass<=1u<<24,"outside exact FP32 mass domain");
      int parent=index_of(declared.size());
      if (!id.path.empty()) {
        auto p=id;
        p.path.pop_back();
        parent=slots.at(p);
      }
      auto k=definitions.data()+DefWords*pin;
      if (id.path.empty()) {
        auto bound=measure(measure,pin);
        depth=std::max(depth,bound.depth);
        capacity+=bound.links;
      }
      // At most one local donation, self read and closure per live slot.
      capacity+=2+k[End]-k[Groups];
      index_of(capacity);
      auto radius=radii.at(row.definition)*b.nodes.at(row.node).units.value();
      require(radius>0 && std::isfinite(radius) && float(radius)==radius,"unsupported sphere radius");
      if (focus) {
        primary.pitch=std::min(primary.pitch,radius/primary.units);
        primary.max_radius=std::max(primary.max_radius,radius);
      }
      data.resize((j+1)*width);
      int *p=data.data()+j*width;
      p[Pin]=pin;
      p[Level]=levels.at(row.node);
      p[Incoming]=id.path.empty()?0:index_of(id.path.back());
      p[Children]=index_of(addresses.size());
      p[Parent]=parent;
      p[Radius]=bits(float(radius));
      for (auto &edge:t.parents) {
        auto next=child(id,edge.ordinal);
        bool present=declared.count(next);
        addresses.push_back(index_of(present?ids.size():declared.size()));
        if (present) ids.push_back(std::move(next));
      }
    }
    require(ids.size()==declared.size(),"incomplete tree");
    auto n=index_of(ids.size());
    local=index_of(3*b.tools.size());
    defs.allocate(root,DefWords,index_of(b.tools.size()));
    edges.allocate(root,1,index_of(targets.size()));
    groups.allocate(root,1,index_of(members.size()));
    Banks::addresses.allocate(root,1,index_of(addresses.size()));
    stack.allocate(root,StepWords,depth);
    if (focus) {
      primary.focus=slots.at(*focus);
      primary.allocate(root,n+1);
    }
    paths.allocate(root,width,n+1); // sentinel for root carry
    fields.allocate(root,FieldWords,index_of(std::size_t(local)+n));
    links.allocate(root,LinkWords,index_of(capacity));
    counters.allocate(root,1,Counters);
    data.resize(std::size_t(n+1)*width);
    data.insert(data.end(),definitions.begin(),definitions.end());
    data.insert(data.end(),targets.begin(),targets.end());
    data.insert(data.end(),members.begin(),members.end());
    data.insert(data.end(),addresses.begin(),addresses.end());
    index_of(data.size());
    return data;
  }
};

} // namespace

bool ComposedSNode::supports(const warm::Bundle &b) {
  if (b.recipe_version!=3 || !b.contacts.empty() || !b.focal_fields.empty()) return false;
  std::map<Key,const warm::Tool *> tools;
  for (auto &t:b.tools) tools.emplace(t.ref.object,&t);
  auto zero=[](auto &v){return !v.x && !v.y && !v.z;};
  std::set<Key> spheres;
  for (auto &g:b.geometry)
    if (zero(g.centroid) && g.spheres.size()==1 && zero(g.spheres.front().centre))
      spheres.insert(g.object);
  // A missing child row reserves no physical slot. Traversal still
  // visits that edge, using its target and share from the validated pin.
  bool composed=false;
  for (auto &o:b.structural_occurrences) {
    if (!spheres.count(o.definition)) return false;
    composed|=!tools.at(o.definition)->parents.empty();
  }
  return composed;
}

struct ComposedSNode::Impl {
  warm::Uuid owner,study;
  // The guarded acquisition outlives us. select_composed shares this
  // exact declaration. A copied or rebuilt publication is not a view.
  const warm::Bundle &pin;
  engine::Runtime runtime;
  engine::SNodeTreeOwner tree;
  Tree a;
  Kernels kernels;
  engine::SNodeTreeOwner::Drain drain{tree};
  std::set<Id> live;
  std::mt19937 random{137};
  int generation{},words{};
  std::uint64_t ticks{};

  void trace_pool(const char *stage) const {
    const auto *trace=std::getenv("HCP_COMPOSED_TRACE_MASK");
    if (!a.primary.mask || runtime.on_cuda() || !trace || std::strcmp(trace,"1")) return;
    auto stats=HostMemoryPool::get_instance().statistics();
    std::fprintf(stderr,"pool %s rows=%d requested=%zu cursor=%zu reserved=%zu\n",stage,
                 a.primary.index.rows-1,std::size_t(stats.requested_bytes),stats.cursor_bytes,stats.reserved_bytes);
  }
  void launch(Code &code,std::vector<int> *data=nullptr,std::initializer_list<int> args={}) {
    auto ctx=code.make_context();
    int j=0;
    if (data) ctx.set_arg_external_array_with_shape({j++},reinterpret_cast<uintptr_t>(data->data()),
        data->size()*sizeof(int),{index_of(data->size())});
    for (auto n:args) ctx.set_arg_int({j++},n);
    code.launch(ctx);
    tree.synchronize();
  }
  Impl(const engine::InstanceSettings &settings,const warm::Uuid &caller,const ActiveAssembly &source,
       const std::optional<Id> &focus)
      :owner(caller),study(source.study()),pin(source.shared_recipe()),runtime(settings) {
    require(runtime.on_cuda()==settings.cuda,"requested and actual SNode backends differ");
    require(source.owner()==owner && !pin.owner.nil() && supports(pin),"unsupported SNode publication");
    tree.program=&runtime.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    auto data=a.construct(*root,pin,focus);
    std::size_t size=focus?a.ids.size()*SampleWords:0;
    for (auto b:{a.counters,a.paths,a.fields,a.links}) size+=std::size_t(b.rows)*b.width;
    words=index_of(size);
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    tree.synchronize();
    kernels.compile(runtime,a);
    launch(kernels.install,&data);
    trace_pool("installed");
  }
  void commit(bool edit) {
    std::vector<int> result(1);
    launch(kernels.fit,&result,{edit});
    require(result.front()!=-1,"primary focus must be exposed");
    require(result.front()!=-2,"primary cell outside study extent");
    require(result.front()!=-3,"primary cell collision");
    require(!result.front(),"SNode full-span fit refused");
    launch(kernels.traverse);
    launch(kernels.publish,nullptr,{edit,generation+int(edit)});
    if (edit) ++generation;
    else ++ticks;
  }
  Frame read() {
    std::vector<int> data(words);
    launch(kernels.observe,&data);
    trace_pool("observed");
    Frame frame;
    frame.tick=ticks;
    frame.generation=generation;
    frame.paths=index_of(a.ids.size());
    frame.traversals=data[Traversals];
    frame.children_visited=data[Visits];
    auto paths=data.data()+Counters;
    auto fields=paths+a.paths.rows*a.paths.width;
    auto links=fields+a.fields.rows*FieldWords;
    auto samples=links+a.links.rows*LinkWords;
    frame.focus=a.primary.focus;
    frame.units=a.primary.units;
    frame.pitch=a.primary.pitch;
    for (int j=0;j<frame.paths;++j) {
      auto t=paths+j*a.paths.width;
      int *xyz,claim;
      if (a.primary.mask) {
        auto s=samples+j*SampleWords;
        if (!s[Present]) continue;
        auto address=[&](int k){return std::int64_t(std::uint32_t(s[k]));};
        frame.visits.push_back({j,address(AddressSeen),s[Moved]?address(MotionSeen):-1,
                                bool(s[StillOccupied])});
        xyz=s+Position;
        claim=s[Incarnation];
      } else {
        if (!t[Active]) continue;
        xyz=t+X;
        claim=t[Claim];
      }
      frame.bodies.push_back({j,t[Pin],claim,real32(t[Radius]),
          {real32(xyz[0]),real32(xyz[1]),real32(xyz[2])}});
    }
    for (int k=0;k<a.fields.rows;++k) {
      auto p=fields+k*FieldWords;
      if (!p[Open]) continue;
      int owner=k-a.local;
      frame.fields.push_back({k,owner<0?k/3:paths[owner*a.paths.width+Pin],owner<0?-1:owner,
          p[Total],owner<0?warm::FieldKind(k%3):warm::FieldKind::ParentValue,
          {real32(p[Centre]),real32(p[Centre+1]),real32(p[Centre+2])}});
    }
    for (int j=0;j<data[Used];++j) {
      auto p=links+j*LinkWords;
      frame.links.push_back({p[Field],p[Body],p[Ordinal],p[Weight],Frame::Role(p[Role])});
    }
    return frame;
  }
};

ComposedSNode::ComposedSNode(const engine::InstanceSettings &settings,const warm::Uuid &owner,
                             const ActiveAssembly &source,const ComposedPose *restore,
                             std::optional<Id> focus)
    :impl_(std::make_unique<Impl>(settings,owner,source,focus)) {
  select(source,restore);
}
ComposedSNode::~ComposedSNode()=default;
bool ComposedSNode::on_cuda() const { return impl_->runtime.on_cuda(); }

void ComposedSNode::select(const ActiveAssembly &source,const ComposedPose *restore) {
  auto &s=*impl_;
  require(source.study()==s.study && source.owner()==s.owner && &source.shared_recipe()==&s.pin &&
          !source.local() && !source.has_composed_field_formulas(),"different SNode authority");
  source.require_complete_composed_cover();
  require(s.generation<INT_MAX,"SNode generation exhausted");
  std::set<Id> active;
  auto rng=s.random;
  std::uniform_real_distribution<float> unit(-.5f,.5f);
  std::vector<int> packet(7*s.a.ids.size());
  for (std::size_t j=0;j<source.projected_occurrence_count();++j) {
    auto o=source.projected_occurrence(j);
    if (!o.active) continue;
    auto &id=o.key.source;
    active.insert(id);
    auto p=packet.data()+7*s.a.slots.at(id);
    p[0]=!restore && s.live.count(id)?1:2;
    if (restore) {
      require(restore->count(id),"V5 missing active pose");
      for (int d=0;d<3;++d) p[1+d]=bits(restore->at(id)[d]);
    } else if (p[0]==2) {
      if (!s.generation && id.path.empty()) for (int d=0;d<3;++d) {
        float x=unit(rng)*float(o.composition->units);
        auto word=unsigned(bits(x));
        p[1+d]=int((word+((word>>1)&1u))&~1u);
      }
      p[4+rng()%3]=bits(rng()%2?1.f:-1.f);
    }
  }
  require(!restore || active.size()==restore->size(),"V5 has inactive poses");
  s.launch(s.kernels.stage,&packet,{restore!=nullptr});
  s.commit(true);
  s.live=std::move(active);
  s.random=rng;
  if (restore) s.ticks=0;
}
void ComposedSNode::tick() {
  impl_->launch(impl_->kernels.motion);
  impl_->commit(false);
}
ComposedFrame ComposedSNode::observe() const {return impl_->read();}
const Id &ComposedSNode::identity(int slot) const {return impl_->a.ids.at(slot);}
} // namespace assembly
