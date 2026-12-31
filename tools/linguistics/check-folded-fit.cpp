// Read-only audit. Reconstruct requests from each achieved frame, never
// advance a pose. Compile with -ffp-contract=off to match strict CPU IR.
#include "json.hpp"
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <vector>

namespace {
using Json=nlohmann::json;
using Point=std::array<float,3>;
using Rows=std::vector<Point>;
struct Link { size_t field, slot; int weight; };

float publish(float x) {
  uint32_t word;
  std::memcpy(&word,&x,4);
  word=(word+((word>>1)&1u))&~1u;
  std::memcpy(&x,&word,4);
  return x;
}

bool overlap(Point a,Point b,double span) {
  double x=double(a[0])-b[0], y=double(a[1])-b[1], z=double(a[2])-b[2];
  return x*x+y*y+z*z < span*span;
}
void check(bool ok,const std::string &what) {
  if (!ok) throw std::runtime_error(what);
}

void verify(const std::string &arm) {
  auto meta=Json::parse(std::ifstream(arm+".json"));
  auto start=Json::parse(std::ifstream("start.json"));
  auto entries=meta.at("entries").get<std::vector<size_t>>();
  size_t n=entries.size(), m=meta.at("fields").size();
  std::vector<double> radius;
  for (auto i:entries) radius.push_back(start.at("roots").at(i).at("radius"));
  std::map<int,size_t> index;
  std::vector<int> total(m), divisor(n);
  std::vector<size_t> anchor(m,n);
  for (size_t k=0;k<m;++k) index.emplace(meta.at("fields")[k][0],k);
  std::vector<Link> links;
  for (auto &l:meta.at("links")) {
    size_t k=index.at(l[0]), i=l[1];
    int weight=l[3];
    if (!total[k]) anchor[k]=i;
    total[k]+=weight;
    divisor.at(i)+=weight;
    links.push_back({k,i,weight});
  }
  for (size_t k=0;k<m;++k)
    check(total[k]>0 && total[k]==meta.at("fields")[k][3],"source mass");
  for (int d:divisor) check(d>0,"empty read");

  std::ifstream data(arm+".f32",std::ios::binary);
  std::ofstream requests(arm+".requests",std::ios::binary);
  requests.exceptions(std::ios::failbit|std::ios::badbit);
  static_assert(sizeof(Point)==12);
  Rows p(n),c(m),prior(n),q(n);
  int ticks=meta.at("ticks");
  long long fixed=0,blocked=0;
  std::vector<char> stationary(n);
  for (int tick=0;tick<=ticks;++tick) {
    std::string label=arm+" tick "+std::to_string(tick);
    data.read(reinterpret_cast<char *>(p.data()),12*n);
    data.read(reinterpret_cast<char *>(c.data()),12*m);
    check(bool(data),label+" incomplete frame");
    for (size_t i=0;i<n;++i) {
      for (float x:p[i]) if (!std::isfinite(x) || x!=publish(x))
        throw std::runtime_error(label+" invalid position "+std::to_string(entries[i]));
      stationary[i]=tick && q[i]==prior[i];
    }
    size_t witnesses=0;
    // Stationary spans precede every mover. A clear request must land
    // exactly, and every displaced request needs an earlier held span.
    for (size_t i=0;i<n;++i) {
      bool hit=false;
      for (size_t j=0;j<i;++j) {
        if (overlap(p[i],p[j],radius[i]+radius[j]))
          throw std::runtime_error(label+" overlap "+std::to_string(entries[i])+" "+std::to_string(entries[j]));
        if (tick && !hit && overlap(q[i],p[j],radius[i]+radius[j])) hit=true;
      }
      if (!tick) continue;
      if (!hit && !stationary[i]) for (size_t j=i+1;j<n;++j)
        if (stationary[j] && overlap(q[i],p[j],radius[i]+radius[j])) { hit=true; break; }
      if (stationary[i] ? p[i]!=prior[i] : hit!=(p[i]!=q[i]))
        throw std::runtime_error(label+" unexpected fit "+std::to_string(entries[i]));
      fixed+=stationary[i];
      blocked+=hit;
      if ((tick==1 || tick==10) && hit) {
        // A request clear under the opposite visit order could not have
        // produced this result with these same achieved poses.
        bool opposite=false;
        for (size_t j=0;j<n;++j)
          if ((j>i || stationary[j]) && overlap(q[i],p[j],radius[i]+radius[j])) { opposite=true; break; }
        witnesses+=!opposite;
      }
    }
    if (tick==1 || tick==10) std::cout<<arm<<" tick "<<tick<<" order witnesses "<<witnesses<<std::endl;
    Rows offset(m);
    for (auto [k,i,w]:links)
      for (int d=0;d<3;++d) offset[k][d]+=w*(p[i][d]-p[anchor[k]][d]);
    for (size_t k=0;k<m;++k) for (int d=0;d<3;++d)
      if (p[anchor[k]][d]+offset[k][d]/total[k]!=c[k][d])
        throw std::runtime_error(label+" field "+std::to_string(k));
    if (tick==ticks) break;
    // Motion follows the native per-body list from its newest link.
    q.assign(n,Point{});
    for (auto it=links.rbegin();it!=links.rend();++it) {
      auto [k,i,w]=*it;
      for (int d=0;d<3;++d) q[i][d]+=w*(c[k][d]-p[i][d]);
    }
    for (size_t i=0;i<n;++i) for (int d=0;d<3;++d) {
      q[i][d]=publish(p[i][d]+q[i][d]/divisor[i]);
      if (!std::isfinite(q[i][d])) throw std::runtime_error(label+" nonfinite request");
    }
    requests.write(reinterpret_cast<const char *>(q.data()),12*n);
    prior=p;
  }
  check(data.peek()==EOF,"extra frame");
  requests.close();
  std::cout<<arm<<" checked frames "<<ticks+1<<" stationary "<<fixed<<" blocked "<<blocked
           <<" clear movers "<<n*ticks-fixed-blocked<<'\n';
}
} // namespace

int main(int argc,char **argv) try {
  check(argc==2,"expected arm");
  verify(argv[1]);
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
