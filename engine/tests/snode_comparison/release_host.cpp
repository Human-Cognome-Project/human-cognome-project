// Standalone Linux host diagnostic. Time the standard containers.
// Separately count bytes and resident pages using a fresh anonymous
// mapping as the vector<bool> backing. No Taichi arena at these sizes.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>
#include "release_validation.inc"

struct Claim { std::uint64_t id; int address,pin; };
static void *mapping;
static std::size_t bytes;

template<class T> struct Mapped {
  using value_type=T;
  Mapped()=default;
  template<class U> Mapped(const Mapped<U> &) {}
  T *allocate(std::size_t n) {
    bytes=n*sizeof(T);
    mapping=mmap(nullptr,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (mapping==MAP_FAILED) throw std::bad_alloc();
    return static_cast<T *>(mapping);
  }
  void deallocate(T *p,std::size_t n) { munmap(p,n*sizeof(T)); }
};

template<class F> double elapsed(F f) {
  using Clock=std::chrono::steady_clock;
  auto start=Clock::now();
  f();
  return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}

int main() {
  constexpr int live=10240;
  std::vector<Claim> slots;
  for (int i=0;i<live;++i) slots.push_back({(1ULL<<40)+i,i,i%4});
  auto current=[&](Claim h) {
    return h.address>=0 && h.address<live && slots[h.address].id==h.id &&
           slots[h.address].pin==h.pin;
  };
  auto page=sysconf(_SC_PAGESIZE);
  if (page<=0) return 1;
  std::cout<<"capacity,count,bitmap_bytes,page_bytes,resident_pages,request_bytes,init_us,bitmap_us,sort_us\n";
  for (int capacity:{live,65536,1048576,16777216,1000000000}) {
    std::vector<bool,Mapped<bool>> cold(capacity);
    std::vector<unsigned char> pages((bytes+page-1)/page);
    if (mincore(mapping,bytes,pages.data())) return 1;
    auto resident=std::count_if(pages.begin(),pages.end(),[](int p){return p&1;});
    if (cold.capacity()!=8*bytes || std::count(cold.begin(),cold.end(),true)) return 1;
    for (int count:{1,31,9799}) {
      std::vector<Claim> input;
      for (int j=0;j<count;++j) input.push_back(slots[(17+7919*j)%live]);
      std::cout<<capacity<<","<<count<<","<<bytes<<","<<page<<","<<resident<<","<<count*sizeof(Claim);
      for (int trial=0;trial<3;++trial) {
        std::vector<double> samples;
        for (int repeat=0;repeat<9;++repeat) {
          auto request=input;
          samples.push_back(elapsed([&] {
            if (trial==0) {
              std::vector<bool> init(capacity);
              // Make the zeroed storage observable inside the timer.
              asm volatile("" : : "g"(&init) : "memory");
              if (init.capacity()!=8*bytes) throw std::runtime_error("bitmap size");
            } else if (!validate_releases(request,capacity,trial==2,current)) {
              throw std::runtime_error("valid request");
            }
          }));
        }
        std::sort(samples.begin(),samples.end());
        std::cout<<","<<samples[4];
      }
      std::cout<<std::endl;
    }
  }
}
