#include "assembly/composed_snode.h"

#include "engine/snode_tree_owner.h"
#include "field/composed_kernels.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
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
  std::vector<int> construct(SNode &root,const warm::Bundle &b) {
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
    std::vector<int> data;
    std::size_t capacity=0;
    std::uint64_t mass=0;
    std::vector<std::size_t> inherited;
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
      auto count=k[End]-k[Groups];
      inherited.push_back(count+(id.path.empty()?0:inherited.at(parent)));
      // Definition, incoming ordinal, local child, local self, contextual
      // memberships and every possible inherited group on each leaf.
      capacity+=4+count+(t.parents.empty()?inherited.back():0);
      index_of(capacity);
      auto radius=radii.at(row.definition)*b.nodes.at(row.node).units.value();
      require(radius>0 && std::isfinite(radius) && float(radius)==radius,"unsupported sphere radius");
      data.resize((j+1)*PathWords);
      int *p=data.data()+j*PathWords;
      p[Pin]=id.path.empty()?pin:-1;
      p[Children]=index_of(ids.size());
      p[Parent]=parent;
      p[Radius]=bits(float(radius));
      for (auto &edge:t.parents) ids.push_back(child(id,edge.ordinal));
    }
    require(ids.size()==declared.size(),"incomplete tree");
    auto n=index_of(ids.size());
    local=index_of(3*b.tools.size());
    defs.allocate(root,DefWords,index_of(b.tools.size()));
    edges.allocate(root,1,index_of(targets.size()));
    groups.allocate(root,1,index_of(members.size()));
    paths.allocate(root,PathWords,n+1); // sentinel for root carry
    fields.allocate(root,FieldWords,index_of(std::size_t(local)+n));
    links.allocate(root,LinkWords,index_of(capacity));
    counters.allocate(root,1,Counters);
    data.resize(std::size_t(n+1)*PathWords);
    data.insert(data.end(),definitions.begin(),definitions.end());
    data.insert(data.end(),targets.begin(),targets.end());
    data.insert(data.end(),members.begin(),members.end());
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
  std::map<Id,int> nodes;
  for (auto &o:b.structural_occurrences) nodes.emplace(o.id,o.node);
  // One conceptual layer per parent step. Same-level residuals,
  // unlisted branches and point-only declarations keep their own route.
  bool composed=false;
  for (auto &o:b.structural_occurrences) {
    if (!spheres.count(o.definition)) return false;
    auto &node=b.nodes.at(o.node);
    auto &tool=*tools.at(o.definition);
    unsigned ordinal=0;
    for (auto &edge:tool.parents) {
      if (edge.ordinal!=ordinal++) return false;
      auto found=nodes.find(child(o.id,edge.ordinal));
      if (node.role!=warm::ScaleRole::PrimaryStep || found==nodes.end() ||
          found->second!=node.parent || tools.at(edge.target.object)->mass!=edge.contribution)
        return false;
      composed=true;
    }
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

  void launch(Code &code,std::vector<int> *data=nullptr,std::initializer_list<int> args={}) {
    auto ctx=code.make_context();
    int j=0;
    if (data) ctx.set_arg_external_array_with_shape({j++},reinterpret_cast<uintptr_t>(data->data()),
        data->size()*sizeof(int),{index_of(data->size())});
    for (auto n:args) ctx.set_arg_int({j++},n);
    code.launch(ctx);
    tree.synchronize();
  }
  Impl(const engine::InstanceSettings &settings,const warm::Uuid &caller,const ActiveAssembly &source)
      :owner(caller),study(source.study()),pin(source.shared_recipe()),runtime(settings) {
    require(!runtime.on_cuda() && source.owner()==owner && !pin.owner.nil() && supports(pin),"unsupported SNode publication");
    tree.program=&runtime.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    auto data=a.construct(*root,pin);
    std::size_t size=0;
    for (auto b:{a.counters,a.paths,a.fields,a.links}) size+=std::size_t(b.rows)*b.width;
    words=index_of(size);
    tree.node=tree.program->add_snode_tree(std::move(root),false);
    tree.synchronize();
    kernels.compile(runtime,a);
    launch(kernels.install,&data);
  }
  void commit(bool edit) {
    std::vector<int> result(1);
    launch(kernels.fit,&result,{edit});
    require(!result.front(),"SNode full-span fit refused");
    launch(kernels.traverse);
    launch(kernels.publish,nullptr,{edit,generation+int(edit)});
    if (edit) ++generation;
    else ++ticks;
  }
  Frame read() {
    std::vector<int> data(words);
    launch(kernels.observe,&data);
    Frame frame;
    frame.tick=ticks;
    frame.generation=generation;
    frame.paths=index_of(a.ids.size());
    frame.traversals=data[Traversals];
    frame.children_visited=data[Visits];
    auto paths=data.data()+Counters;
    auto fields=paths+a.paths.rows*PathWords;
    auto links=fields+a.fields.rows*FieldWords;
    for (int j=0;j<frame.paths;++j) {
      auto t=paths+j*PathWords;
      if (t[Active]) frame.bodies.push_back({j,t[Pin],t[Claim],real32(t[Radius]),
          {real32(t[X]),real32(t[X+1]),real32(t[X+2])}});
    }
    for (int k=0;k<a.fields.rows;++k) {
      auto p=fields+k*FieldWords;
      if (!p[Open]) continue;
      int owner=k-a.local;
      frame.fields.push_back({k,owner<0?k/3:paths[owner*PathWords+Pin],owner<0?-1:owner,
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
                             const ActiveAssembly &source,const ComposedPose *restore)
    :impl_(std::make_unique<Impl>(settings,owner,source)) {
  select(source,restore);
}
ComposedSNode::~ComposedSNode()=default;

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
      if (id.path.empty()) for (int d=0;d<3;++d) {
        float x=unit(rng)*float(o.composition->units);
        auto word=unsigned(bits(x));
        p[1+d]=int((word+((word>>1)&1u))&~1u);
      }
      p[4+rng()%3]=bits(rng()%2?1.f:-1.f);
    }
  }
  require(!restore || active.size()==restore->size(),"V5 has inactive poses");
  for (auto &id:s.a.ids) {
    if (id.path.empty()) require(active.count(id),"SNode exposure requires its root");
    else if (active.count(id)) {
      auto p=id;
      p.path.pop_back();
      require(active.count(p),"SNode exposure requires its parent");
    }
  }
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
