#pragma once
#include "comparison.h"
#include <fstream>
#include <set>

namespace comparison {
// Stable identity order for independent, bytewise evidence comparison.
// No coordinates are loaded from this file by the owner.
struct Inventory {
  using Contribution=std::tuple<std::string,Id,unsigned,Count>;
  using Receipt=std::tuple<std::string,Id,bool,bool,Count,Count>;
  std::multiset<std::string> fields;
  std::multiset<Contribution> sources;
  std::multiset<Receipt> reads;
  void save(const std::string &path) const {
    std::ofstream out(path);
    for (auto &key:fields) out<<"F "<<key<<'\n';
    for (auto &[key,id,o,n]:sources)
      out<<"S "<<key<<' '<<name(id)<<' '<<o<<' '<<n<<'\n';
    for (auto &[key,id,self,context,n,m]:reads)
      out<<"R "<<key<<' '<<name(id)<<' '<<self<<' '<<context<<' '<<n<<' '<<m<<'\n';
    out.close();
    require(bool(out),"write relationship evidence");
  }
};
} // namespace comparison
