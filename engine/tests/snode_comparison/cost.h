#pragma once
#include <cstddef>
#include <cstdint>

namespace engine { class Runtime; }
namespace comparison::cost {
#ifdef HCP_COST
enum class Publication { Base, Late, Joined };
inline bool cuda{},direct{},profiling{},packed{},audit{};
struct Events {
  std::uint64_t launch{},sync{},up{},down{},layouts{},compile{};
  double compile_us{};
  std::uint64_t registrations{};
  const void *program{},*code{};
};
Events events();
void mark(const char *phase);
void sample(engine::Runtime &runtime,const char *phase);
void allocations(bool begin,const char *label);
int traversal(int argc,char **argv);
int exchange(int argc,char **argv);
int run(int argc,char **argv);
#else
inline constexpr bool cuda=false,direct=false,profiling=false,packed=false;
inline void mark(const char *) {}
inline void sample(engine::Runtime &,const char *) {}
inline void allocations(bool,const char *) {}
#endif
}  // namespace comparison::cost
