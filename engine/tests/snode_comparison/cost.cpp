// Linux test executable only. Observe engine calls at the link boundary.
#include "comparison.h"
#include "prepared_metrics.h"
#include "taichi/codegen/compiled_kernel_data.h"
#include <chrono>
#include <iomanip>
#include <set>
#include <sys/resource.h>
#include <unordered_map>

using namespace taichi::lang;
using namespace comparison;
namespace {
using Clock=std::chrono::steady_clock;
cost::Events calls;
Clock::time_point start;
std::set<SNodeTree *> trees;
double elapsed(Clock::time_point t) {
  return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
struct CompileTimer {
  Clock::time_point t=Clock::now();
  ~CompileTimer() { ++calls.compile; calls.compile_us+=elapsed(t); }
};

// Count only scalar C++ allocations issued by linked objects during the
// requested host scope. Separate accounting replay from timing.
thread_local bool tracking=false;
thread_local std::unordered_map<void *,std::size_t> active;
thread_local Count bytes{},peak{};
void forget(void *p) {
  if (!tracking) return;
  tracking=false;
  auto found=active.find(p);
  if (found!=active.end()) {
    bytes-=found->second;
    active.erase(found);
  }
  tracking=true;
}
}

void real_sync(Program *p)
    __asm__("__real__ZN6taichi4lang7Program11synchronizeEv");
void wrap_sync(Program *p)
    __asm__("__wrap__ZN6taichi4lang7Program11synchronizeEv");
void wrap_sync(Program *p) {
  real_sync(p); ++calls.sync;
}
void real_launch(Program *p,const CompiledKernelData &d,LaunchContextBuilder &c)
    __asm__("__real__ZN6taichi4lang7Program13launch_kernelERKNS0_18CompiledKernelDataERNS0_20LaunchContextBuilderE");
void wrap_launch(Program *p,const CompiledKernelData &d,LaunchContextBuilder &c)
    __asm__("__wrap__ZN6taichi4lang7Program13launch_kernelERKNS0_18CompiledKernelDataERNS0_20LaunchContextBuilderE");
void wrap_launch(Program *p,const CompiledKernelData &d,LaunchContextBuilder &c) {
  bool lazy=!d.get_handle();
  real_launch(p,d,c);
  ++calls.launch;
  calls.registrations+=lazy && d.get_handle().has_value();
  calls.program=p;
  calls.code=&d;
}
const CompiledKernelData & real_compile(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k)
    __asm__("__real__ZN6taichi4lang7Program14compile_kernelERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE");
const CompiledKernelData & wrap_compile(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k)
    __asm__("__wrap__ZN6taichi4lang7Program14compile_kernelERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE");
const CompiledKernelData & wrap_compile(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k) {
  CompileTimer timer;
  return real_compile(p,c,caps,k);
}
CompiledKernelBorrow real_borrow(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k)
    __asm__("__real__ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE");
CompiledKernelBorrow wrap_borrow(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k)
    __asm__("__wrap__ZN6taichi4lang7Program21compile_kernel_borrowERKNS0_13CompileConfigERKNS0_22DeviceCapabilityConfigERKNS0_6KernelE");
CompiledKernelBorrow wrap_borrow(Program *p,const CompileConfig &c,const DeviceCapabilityConfig &caps,const Kernel &k) {
  CompileTimer timer;
  return real_borrow(p,c,caps,k);
}
SNodeTree * real_add(Program *p,std::unique_ptr<SNode> n,bool only)
    __asm__("__real__ZN6taichi4lang7Program14add_snode_treeESt10unique_ptrINS0_5SNodeESt14default_deleteIS3_EEb");
SNodeTree * wrap_add(Program *p,std::unique_ptr<SNode> n,bool only)
    __asm__("__wrap__ZN6taichi4lang7Program14add_snode_treeESt10unique_ptrINS0_5SNodeESt14default_deleteIS3_EEb");
SNodeTree * wrap_add(Program *p,std::unique_ptr<SNode> n,bool only) {
  auto tree=real_add(p,std::move(n),only);
  if (cost::profiling) {
    trees.insert(tree);
    ++calls.layouts;
  }
  return tree;
}
void real_destroy(Program *p,SNodeTree *t)
    __asm__("__real__ZN6taichi4lang7Program18destroy_snode_treeEPNS0_9SNodeTreeE");
void wrap_destroy(Program *p,SNodeTree *t)
    __asm__("__wrap__ZN6taichi4lang7Program18destroy_snode_treeEPNS0_9SNodeTreeE");
void wrap_destroy(Program *p,SNodeTree *t) {
  trees.erase(t);
  real_destroy(p,t);
}
void real_upload(Ndarray &a,const void *v,std::size_t n)
    __asm__("__real__ZN6engine6uploadERN6taichi4lang7NdarrayEPKvm");
void wrap_upload(Ndarray &a,const void *v,std::size_t n)
    __asm__("__wrap__ZN6engine6uploadERN6taichi4lang7NdarrayEPKvm");
void wrap_upload(Ndarray &a,const void *v,std::size_t n) {
  real_upload(a,v,n); calls.up+=n;
}
void real_download(Ndarray &a,void *v,std::size_t n)
    __asm__("__real__ZN6engine8readbackERN6taichi4lang7NdarrayEPvm");
void wrap_download(Ndarray &a,void *v,std::size_t n)
    __asm__("__wrap__ZN6engine8readbackERN6taichi4lang7NdarrayEPvm");
void wrap_download(Ndarray &a,void *v,std::size_t n) {
  real_download(a,v,n); calls.down+=n;
}
void * real_allocate(std::size_t n)
    __asm__("__real__Znwm");
void * wrap_allocate(std::size_t n)
    __asm__("__wrap__Znwm");
void * wrap_allocate(std::size_t n) {
  void *p=real_allocate(n);
  if (tracking) {
    tracking=false;
    active.emplace(p,n);
    peak=std::max(peak,bytes+=n);
    tracking=true;
  }
  return p;
}
void real_release(void *p)
    __asm__("__real__ZdlPv");
void wrap_release(void *p)
    __asm__("__wrap__ZdlPv");
void wrap_release(void *p) {
  forget(p); real_release(p);
}
void real_sized(void *p,std::size_t n)
    __asm__("__real__ZdlPvm");
void wrap_sized(void *p,std::size_t n)
    __asm__("__wrap__ZdlPvm");
void wrap_sized(void *p,std::size_t n) {
  forget(p); real_sized(p,n);
}

namespace comparison::cost {
Events events() { return calls; }
void allocations(bool begin,const char *label) {
  if (!audit) return;
  tracking=false;
  if (!begin) std::cout<<"heap "<<label<<" live="<<bytes<<" peak="<<peak<<'\n';
  active.clear();
  bytes=peak=0;
  tracking=begin;
}
void mark(const char *phase) {
  if (!profiling) return;
  double us=elapsed(start);
  std::cout<<"cost "<<phase<<" us="<<us<<" compile_us="<<calls.compile_us
           <<" compile="<<calls.compile<<" layouts="<<calls.layouts
           <<" launch="<<calls.launch<<" sync="<<calls.sync
           <<" up="<<calls.up<<" down="<<calls.down<<'\n';
  calls={};
  start=Clock::now();
}
void sample(engine::Runtime &runtime,const char *phase) {
  if (!profiling) return;
  std::vector<SNode *> nodes;
  auto collect=[&](auto &&visit,SNode *node)->void {
    if (node->type==SNodeType::place) return;
    nodes.push_back(node);
    for (const auto &child:node->ch) visit(visit,child.get());
  };
  Count roots=0;
  auto &impl=*static_cast<LlvmProgramImpl *>(runtime.program().get_program_impl());
  for (auto *tree:trees) {
    collect(collect,tree->root());
    roots+=impl.snode_root_backing_record(tree->id()).extent_bytes;
  }
  prepared_test::Metrics metrics(runtime,std::move(nodes));
  const auto s=metrics.sample();
  const auto cache=impl.compiler_ownership_counts(SIZE_MAX);
  rusage self{};
  getrusage(RUSAGE_SELF,&self);
  std::cout<<"sample "<<phase<<" rss_peak_kib="<<self.ru_maxrss
           <<" roots="<<roots<<" trees="<<s.trees<<" snodes="<<s.snodes
           <<" pool="<<s.pool.reserved_bytes<<" requested="<<s.pool.requested_bytes
           <<" runtime="<<s.requested<<" lists="<<s.chunks<<" elements="<<s.elements
           <<" pending="<<cache.pending_objects<<" loaded="<<cache.loaded_objects<<std::endl;
  calls={}; // Keep the instrumentation's own synchronization out of the next phase.
  start=Clock::now();
}

Study workload(const std::string &which);
int sparse(bool cuda);
int run(int argc,char **argv) {
  require(argc==7,"workers, workload, bulk/direct/cuda, selective/all, check/tree/prepared, ticks");
  int workers=std::stoi(argv[1]),ticks=std::stoi(argv[6]);
  std::string transfer=argv[3],mode=argv[4],side=argv[5];
  require((workers==1 || workers==2) && ticks>=0,"invalid CPU count or tick count");
  direct=transfer=="direct";
  cuda=transfer=="cuda";
  require(direct || cuda || transfer=="bulk","unknown host path");
  bool all=mode=="all";
  require(all || mode=="selective","unknown tick mode");
  if (std::string_view(argv[2])=="sparse") {
    require(side=="prepared" && workers==2 && !direct && ticks==0 && !all,
            "sparse control uses 2 sparse bulk/cuda selective prepared 0");
    profiling=true;
    start=Clock::now();
    return sparse(cuda);
  }
  packed=std::string_view(argv[2])=="packed";
  auto study=workload(argv[2]);
  for (int i=0;i<ticks;++i) study.actions.push_back({"advance",{},Outcome::Applied,{},true});
  warm::validate(study.input.bundle);
  std::cout<<std::setprecision(9)<<"workload "<<argv[2]<<" "<<transfer<<" "<<mode<<" "<<side
           <<" workers="<<workers<<" definitions="<<study.input.bundle.tools.size()
           <<" listed="<<study.input.bundle.structural_occurrences.size()<<std::endl;
  audit=side=="check";
  profiling=!audit;
  calls={};
  start=Clock::now();
  if (side=="tree") direct_live(study,workers,all,false);
  else if (side=="prepared") reference(study.input,{workers,all,{}},&study);
  else {
    require(audit,"unknown measurement side");
    auto tree=direct_live(study,workers,all,false);
    auto ref=reference(study.input,{workers,all,{}},&study);
    compare(ref,tree,tree.size()-1,false);
    for (std::size_t i=0;i<ref.size();++i) {
      require(ref[i].generation==tree[i].generation && ref[i].tick==tree[i].tick,"epoch mismatch");
      for (auto &[id,b]:ref[i].bodies) {
        auto &item=tree[i].bodies.at(id);
        // Refused and identical edits retain the previous direct publication.
        // Evaluated IDs describe an advancing dispatch only.
        bool dispatched=i && study.actions.at(i-1).tick;
        require(b.pending==item.pending && (!dispatched || b.evaluated==item.evaluated),
                "work mismatch frame "+std::to_string(i)+" "+name(id));
      }
    }
    std::cout<<"matched frames="<<tree.size()<<std::endl;
  }
  mark("retire");
  return 0;
}
}  // namespace comparison::cost
