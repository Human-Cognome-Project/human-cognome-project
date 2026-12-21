// Use #586's actual allocation fixture, including its refusal and fold
// assertions. Its original main has an implicit return and is never called.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main unused_centroid_suite
#include "retained_centroid_targets_test.cpp"
#undef main
#pragma GCC diagnostic pop
#include "cost.h"

namespace {
engine::Runtime *measured{};
}

using Refresh=field::UpdateResult(field::Harness *,std::uint64_t,
    const field::UpdateCommand *,std::size_t,const field::LiveRefreshSpec &,std::uint64_t);
Refresh real_refresh __asm__("__real__ZN5field7Harness22refresh_live_hierarchyEmPKNS_13UpdateCommandEmRKNS_15LiveRefreshSpecEm");
Refresh wrap_refresh __asm__("__wrap__ZN5field7Harness22refresh_live_hierarchyEmPKNS_13UpdateCommandEmRKNS_15LiveRefreshSpecEm");
field::UpdateResult wrap_refresh(field::Harness *h,std::uint64_t generation,
    const field::UpdateCommand *commands,std::size_t n,const field::LiveRefreshSpec &spec,
    std::uint64_t limit) {
  auto result=real_refresh(h,generation,commands,n,spec,limit);
  if (measured) {
    const char *phase=result.status==field::UpdateStatus::CapacityExhausted ? "refused" :
                       spec.frame_count ? "expanded" : "refolded";
    comparison::cost::mark(phase);
    comparison::cost::sample(*measured,phase);
  }
  return result;
}

namespace comparison::cost {
int sparse(bool use_cuda) {
  engine::InstanceSettings settings;
  settings.read_environment=false;
  settings.cpu_threads=2;
  settings.cuda=use_cuda;
  engine::Runtime runtime(settings);
  check(runtime.on_cuda()==use_cuda,"sparse backend");
  mark("runtime");
  measured=&runtime;
  control(runtime,Control::FrameAllocation,8);
  measured=nullptr;
  mark("retire");
  sample(runtime,"end");
  return 0;
}
}  // namespace comparison::cost
