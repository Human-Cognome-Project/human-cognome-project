#pragma once

#include "comparison.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>

namespace comparison::coherence {

// All masses and products in this bounded family have small integer
// weights. Accumulate in double on the observed poses, including sleepers.
// Allow for either direct sums or subtracting and restoring an anchor.
template<class Visit>
inline void inspect_centres(const State &state,Visit visit) {
  for (auto &[key,p]:state.fields) {
    Count mass=0;
    std::array<double,3> sum{},largest{};
    for (auto &[id,ordinal,w]:p.ordered) {
      mass+=w;
      const auto &x=state.bodies.at(id).xyz;
      for (int a=0;a<3;++a) {
        sum[a]+=double(w)*x[a];
        largest[a]=std::max(largest[a],std::abs(double(x[a])));
      }
    }
    require(mass && mass==p.mass,key+" mass");
    for (int a=0;a<3;++a) {
      auto bound=(p.ordered.size()+4)*std::numeric_limits<float>::epsilon()*largest[a];
      double mean=sum[a]/mass;
      visit(key,a,sum[a],mean,p.xyz[a]-mean,bound);
    }
  }
}

inline void centres(const State &state) {
  inspect_centres(state,[](const std::string &key,int,double,double,double error,double bound) {
    require(std::abs(error)<=bound,key+" weighted centre");
  });
}

// Compare logical identities and multiplicities, retaining the ordered
// response roles within a body. Each side has its own numerical history.
inline void inventory(const State &ref,const State &actual) {
  require(ref.bodies.size()==actual.bodies.size() && ref.fields.size()==actual.fields.size(),
          "body or field count");
  for (auto &[key,p]:ref.fields) {
    auto &q=actual.fields.at(key);
    require(p.mass==q.mass && p.sources==q.sources &&
            std::is_permutation(p.ordered.begin(),p.ordered.end(),q.ordered.begin(),q.ordered.end()),
            key+" source, ordinal or share");
  }
  for (auto &[id,b]:ref.bodies) {
    const auto &c=actual.bodies.at(id);
    require(b.divisor==c.divisor && b.rows.size()==c.rows.size(),name(id)+" response count");
    for (std::size_t i=0;i<b.rows.size();++i) {
      auto &x=b.rows[i],&y=c.rows[i];
      require(x.field==y.field && x.self==y.self && x.contextual==y.contextual &&
              x.pair_target==y.pair_target && x.numerator==y.numerator &&
              x.denominator==y.denominator,name(id)+" role or share");
    }
  }
}

inline float publish(float x) {
  std::uint32_t bits;
  std::memcpy(&bits,&x,sizeof bits);
  if (bits&1u) bits=(bits&2u) ? bits+1 : bits-1;
  std::memcpy(&x,&bits,sizeof x);
  return x;
}

// Local history is a change of child mean relative to its own parent.
// Use ordinal order for this one- or two-child construction.
inline XYZ relative(const State &state,const Id &root,const std::string &key) {
  XYZ result{};
  auto n=state.fields.at(key).mass;
  for (int a=0;a<3;++a) {
    auto offset=[&](unsigned j) {
      return state.bodies.at({root.entry,{j}}).xyz[a]-state.bodies.at(root).xyz[a];
    };
    auto first=offset(0);
    result[a]=n==1 ? first : first+(offset(1)-first)/2;
  }
  return result;
}

inline void motion(const State &prev,const State &next,bool all,bool native) {
  for (auto &[id,b]:next.bodies) {
    const auto &old=prev.bodies.at(id);
    XYZ carry{};
    if (!id.path.empty()) {
      Id root{id.entry,{}};
      for (int a=0;a<3;++a)
        carry[a]=next.bodies.at(root).xyz[a]-prev.bodies.at(root).xyz[a];
    }
    bool active=all || old.pending || carry!=XYZ{};
    require(b.evaluated==active && (!native || b.carry==carry),name(id)+" evaluation or carry");
    if (active) {
      XYZ sum{};
      for (auto &row:old.rows)
        for (int a=0;a<3;++a) sum[a]+=float(row.numerator)*row.offset[a];
      for (int a=0;a<3;++a) {
        float correction=sum[a]/old.divisor;
        if (carry[a]) correction+=carry[a];
        float target=old.xyz[a]+correction;
        require((!native || target==b.target[a]) && b.xyz[a]==publish(target),
                name(id)+" completed target or publication");
      }
    } else require(b.xyz==old.xyz,name(id)+" sleeper moved");

  }
}

inline void tick(const State &prev,const State &next,bool all,bool native) {
  motion(prev,next,all,native);
  for (auto &[id,b]:next.bodies) {
    const auto &old=prev.bodies.at(id);
    bool wake=b.xyz!=old.xyz;
    if (!id.path.empty()) {
      Id root{id.entry,{}};
      wake|=next.bodies.at(root).xyz!=prev.bodies.at(root).xyz;
    }
    for (auto &row:b.rows) {
      auto &centre=next.fields.at(row.field).xyz;
      wake|=centre!=prev.fields.at(row.field).xyz;
      if (row.self) {
        auto x=relative(prev,id,row.field),y=relative(next,id,row.field);
        for (int a=0;a<3;++a)
          require(y[a]-x[a]==row.offset[a],name(id)+" local history");
        wake|=row.offset!=XYZ{} || old.rows.back().offset!=XYZ{};
      } else for (int a=0;a<3;++a)
        require(row.offset[a]==centre[a]-b.xyz[a],name(id)+" displacement");
    }
    require(b.pending==wake,name(id)+" next wake");
  }
  if (native) for (auto &[key,p]:next.fields) {
    if (key.find("ordinal/")==0) continue;
    bool dirty=all;
    for (auto &[id,w]:p.sources) dirty|=prev.bodies.at(id).xyz!=next.bodies.at(id).xyz;
    require(p.dirty==dirty,key+" unexpected or missing gather");
  }
}

} // namespace comparison::coherence
