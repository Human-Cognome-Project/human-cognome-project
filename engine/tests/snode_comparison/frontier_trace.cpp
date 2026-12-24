// Standalone reader for paired snode_cost exchange full logs. No runtime
// or private inputs. Keep clock and declaration checks separate from drift.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Point=std::array<double,3>;
Point parse(std::string text) {
  std::replace(text.begin(),text.end(),',',' ');
  std::istringstream in(text);
  // Undo the nine-digit log rendering before differencing in double.
  Point p;
  for (double &x:p) {
    float v;
    if (!(in>>v) || !std::isfinite(v)) throw std::runtime_error("coordinate");
    x=v;
  }
  return p;
}
struct Frame {
  int tick{},evaluated{},pending{},attempts{},queued{};
  std::map<std::string,Point> poses,centres;
  std::vector<std::string> ledger;
  std::vector<std::string> members;
  double fresh{};
  bool next(std::ifstream &in,int scale=1,bool retry=false) {
    // Normalize only the exact integer ledger. Fresh centres below
    // still use the actual masses from the current trace.
    auto units=[&](const std::string &text) {
      int w=std::stoi(text);
      if (w<=0 || w%scale) throw std::runtime_error("nonintegral scaled share");
      return std::to_string(w/scale);
    };
    *this=Frame{};
    for (std::string line;std::getline(in,line);) {
      std::istringstream row(line);
      std::string tag,key;
      row>>tag>>key;
      if (tag=="state") {
        // Across a fresh process, generation and local claims restart.
        // Preserve exposure and the relative clock checked below.
        if (!retry) ledger.push_back(line);
        else {
          std::string generation,token;
          row>>generation;
          std::map<std::uint64_t,std::string> exposure;
          while (row>>token) {
            auto pos=token.find('=');
            auto entry=std::stoull(token.substr(0,pos));
            if (!entry || token.substr(0,pos)!=std::to_string(entry) || pos==std::string::npos ||
                !exposure.emplace(entry,token.substr(pos)).second)
              throw std::runtime_error("invalid or duplicate exposure ID");
          }
          if (exposure.empty()) throw std::runtime_error("missing exposures");
          for (auto &[entry,mode]:exposure) ledger.push_back(std::to_string(entry)+mode);
        }
        tick=std::stoi(key.substr(5));
      } else if (tag=="pose") {
        std::string xyz;
        row>>xyz;
        if (!poses.emplace(key,parse(xyz)).second) throw std::runtime_error("duplicate pose ID");
      } else if (tag=="audit") {
        std::string claim,work,wake,text;
        row>>claim>>work>>wake;
        evaluated+=std::stoi(work.substr(10));
        pending+=std::stoi(wake.substr(8));
        ledger.push_back(retry ? key : key+" "+claim);
        auto first=ledger.size();
        while (row>>text) {
          auto reading=text.substr(0,text.find('@'));
          auto weight=reading.rfind(':')+1,slash=reading.find('/',weight);
          if (!weight || slash==std::string::npos) throw std::runtime_error("response weight");
          ledger.push_back(reading.substr(0,weight)+units(reading.substr(weight,slash-weight))+
                           "/"+units(reading.substr(slash+1)));
        }
        // Field ranks may change at reacquisition. Structural source
        // order in each point remains significant.
        if (retry) std::sort(ledger.begin()+first,ledger.end());
      } else if (tag=="point") {
        std::string mass,where,part;
        row>>mass>>where;
        auto p=parse(where.substr(7));
        centres.emplace(key,p);
        ledger.push_back(key+" mass="+units(mass.substr(5)));
        Point sum{};
        double n=0;
        while (row>>part) {
          auto at=part.rfind('x')+1;
          ledger.push_back(part.substr(0,at)+units(part.substr(at)));
          auto id=part.substr(0,part.find(':'));
          if (key.find("membership/")==0 && key.substr(key.size()-3)==".mU")
            members.push_back(id);
          auto &x=poses.at(id);
          int w=std::stoi(part.substr(part.rfind('x')+1));
          n+=w;
          for (int d=0;d<3;++d) sum[d]+=x[d]*w;
        }
        if (!n || n!=std::stod(mass.substr(5))) throw std::runtime_error("mass");
        for (int d=0;d<3;++d) fresh=std::max(fresh,std::abs(sum[d]/n-p[d]));
      } else if (tag=="wake") {
        std::string lanes;
        row>>lanes;
        attempts=std::stoi(key.substr(9));
        queued=std::stoi(lanes.substr(7));
      } else if (tag=="work") {
        if (poses.empty() || centres.empty()) throw std::runtime_error("partial trace");
        return true;
      }
    }
    if (!ledger.empty()) throw std::runtime_error("incomplete final frame");
    return false;
  }
};
double length(const Point &x,const Point &y) {
  return std::hypot(x[0]-y[0],x[1]-y[1],x[2]-y[2]);
}
}

int main(int argc,char **argv) try {
  if (argc!=3 && argc!=4) throw std::runtime_error("control candidate [scale|retry|boundary|shared|resume]");
  std::string mode=argc==4 ? argv[3] : "1";
  bool resume=mode=="resume";
  bool boundary=mode=="boundary",shared=resume || mode=="shared",retry=mode=="retry";
  bool relative=retry || shared || boundary;
  int scale=relative ? 1 : std::stoi(mode);
  if (scale<1) throw std::runtime_error("positive mass scale required");
  std::ifstream control(argv[1]),candidate(argv[2]);
  int frames=0,first_centre=-1,first_pose=-1,at=-1,ev_a=0,ev_b=0,wake_a=0,wake_b=0,last=-1;
  double gap=0,vector=0,common=0,fresh_a=0,fresh_b=0;
  Frame a,b;
  if (retry) for (auto in:{&control,&candidate}) {
    std::string line;
    while (std::getline(*in,line) && line!="request add 17") {}
    if (!*in) throw std::runtime_error("missing late addition");
  }
  int start=0;
  double internal=0,translation=0;
  std::vector<double> changes;
  int attempts_a=0,attempts_b=0,queued_a=0,queued_b=0;
  while (a.next(control,1,relative)) {
    if (!frames && relative) start=a.tick;
    a.tick-=start;
    if (!b.next(candidate,scale,relative) || a.tick!=b.tick || a.ledger!=b.ledger || a.poses.size()!=b.poses.size())
      throw std::runtime_error("selection, claim, field, ordinal, weight or response role");
    if (boundary && a.poses!=b.poses) throw std::runtime_error("checkpoint pose");
    if (shared) {
      if (a.members.empty() || a.members!=b.members) throw std::runtime_error("shared sources");
      double delta=0;
      for (int d=0;d<3;++d) {
        auto shift=[&](const std::string &id){return b.poses.at(id)[d]-a.poses.at(id)[d];};
        double mean=0;
        for (auto &i:a.members) {
          mean+=shift(i);
          for (auto &j:a.members)
            delta=std::max(delta,std::abs(shift(i)-shift(j)));
        }
        translation=std::max(translation,std::abs(mean/a.members.size()-shift("13")));
      }
      internal=std::max(internal,delta);
      if (resume) changes.push_back(delta);
    }
    if (a.tick>last && a.tick) {
      attempts_a+=a.attempts; attempts_b+=b.attempts;
      queued_a+=a.queued; queued_b+=b.queued;
      ev_a+=a.evaluated; ev_b+=b.evaluated;
      wake_a+=a.pending; wake_b+=b.pending;
    }
    last=a.tick;
    ++frames;
    fresh_a=std::max(fresh_a,a.fresh);
    fresh_b=std::max(fresh_b,b.fresh);
    if (a.centres!=b.centres && first_centre<0) first_centre=a.tick;
    if (a.poses!=b.poses && first_pose<0) first_pose=a.tick;
    for (int d=0;d<3;++d) {
      double lo=0,hi=0,sum=0;
      for (auto &[id,x]:a.poses) {
        auto dx=b.poses.at(id)[d]-x[d];
        sum+=dx;
        lo=std::min(lo,dx);
        hi=std::max(hi,dx);
      }
      // Entry 13 is the identical stationary reference on both sides.
      common=std::max(common,std::abs(sum/a.poses.size()));
      if (hi-lo>vector) { vector=hi-lo; at=a.tick; }
    }
    for (auto &[i,x]:a.poses) for (auto &[j,y]:a.poses) if (i<j)
      gap=std::max(gap,std::abs(length(x,y)-length(b.poses.at(i),b.poses.at(j))));
  }
  if (!frames || (boundary && frames!=1) || b.next(candidate)) throw std::runtime_error("trace length");
  std::cout<<std::setprecision(10)<<frames<<','<<last<<','<<first_centre<<','<<first_pose<<','
           <<vector<<','<<at<<','<<gap<<','<<common<<','<<fresh_a<<','<<fresh_b<<','
           <<ev_a<<','<<ev_b<<','<<wake_a<<','<<wake_b;
  if (shared) std::cout<<','<<internal<<','<<translation;
  if (resume) {
    // Boundary, first advance, exposure edit and (first leg only)
    // retirement after eight advances. Each edit is a separate frame.
    if (frames!=18 && frames!=19) throw std::runtime_error("resume schedule");
    std::cout<<','<<changes[0]<<','<<changes[1]<<','<<changes[2]<<',';
    if (frames==19) std::cout<<changes[10];
    std::cout<<','<<attempts_a<<','<<attempts_b<<','<<queued_a<<','<<queued_b;
  }
  std::cout<<'\n';
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
