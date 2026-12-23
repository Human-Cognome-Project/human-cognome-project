// Diagnostic only. Reconstruct the final list values from synchronized
// device readback. Never consult the proposed lists or allocator flags.
struct RangeAudit {
  struct Image {
    int offset{},divisor{};
    std::vector<int> packed,credits;
  };
  std::map<int,Image> prior;
  void observe(const Plan &plan,const std::vector<float> &v) {
    auto word=[&](int j){return int(composition::bits(v.at(diagnostic+3*F+j)));};
    std::map<int,Image> now;
    int moved=0,displaced=0,relocated=0,rewritten=0;
    for (auto &[key,r]:plan.bank.lists) {
      auto &x=now[key];
      x.offset=r.offset;
      int weighted=r.length;
      if (key<F) {
        int h=fields+FW*key;
        require(word(h+First)==r.offset && word(receivers+key)==r.offset+r.length,"field interval");
        weighted=word(h+Last)-r.offset;
      } else if (key<F+slots) {
        require(word(starts+key-F)==r.offset && word(ends+key-F)==r.offset+r.length,"send interval");
      } else {
        int t=key-F-slots;
        int head=int(composition::bits(v.at(ordinary+14*t+12)));
        int first=word(rows+r.offset);
        require((head&rowMask)==r.offset && first>>lengthShift==r.length,"response interval");
        x.divisor=(head>>rowBits)+(wide ? ((first>>10)&255)*(1<<lowBits) : 0);
      }
      require(weighted>=0 && weighted<=r.length,"weighted interval");
      int sum=0;
      for (int j=0;j<r.length;++j) {
        auto row=word(rows+r.offset+j);
        x.packed.push_back(row);
        if (j<weighted) {
          int w=wide ? word(weightsBase+r.offset+j) : (row>>10)&255;
          require(w>0 && w<=exactMass-sum,"observed credit");
          sum+=w;
          x.credits.push_back(w);
        }
      }
      if (key>=F+slots) require(x.divisor==sum,"observed divisor");
      auto it=prior.find(key);
      if (it==prior.end() || it->second.offset==x.offset) continue;
      ++relocated;
      auto &old=it->second;
      if (x.packed==old.packed && x.credits==old.credits && x.divisor==old.divisor) {
        ++moved;
        displaced+=r.length;
        rewritten+=key<F ? 3 : key<F+slots ? 2 : 1;
      }
    }
    std::cout<<"observed relocated="<<relocated<<" moved="<<moved
             <<" displaced="<<displaced<<" rewritten="<<rewritten<<'\n';
    prior=std::move(now);
  }
};
