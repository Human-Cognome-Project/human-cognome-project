// Included inside Local. A fixed range is a surviving list with the
// same key and identical encoded rows, even if the edit regenerated it.
bool unchanged_rows(int key,RowBank::Range r) const {
  auto it=lists.find(key);
  if (it==lists.end()) return true;
  const auto &v=it->second;
  if (int(v.size())!=r.length ||
      !std::equal(v.begin(),v.end(),p.words.begin()+rows+r.offset)) return false;
  if (!wide || !weights.count(key)) return true;
  auto &w=weights.at(key);
  return std::equal(w.begin(),w.end(),p.words.begin()+weightsBase+r.offset);
}

bool fullPass{},baseline=std::getenv("HCP_FIRST_FIT");
int fixed{},nodes{},released{},moved{},displaced{},untouched{},relocated{},rewritten{};
struct Block { int key,start,n; };

// A contiguous list can occupy the front of any sufficiently large
// hole. For feasibility only the remaining lengths matter. Try the
// largest lists first and skip symmetric branches. A budget hit is
// inconclusive and can never cause a capacity refusal.
bool fit(const std::vector<Block> &anchors,std::vector<Block> &loose,int budget) {
  std::vector<RowBank::Range> holes;
  int pos=0;
  for (auto &a:anchors) {
    if (a.start>pos) holes.push_back({pos,a.start-pos});
    pos=a.start+a.n;
  }
  if (pos<totals-rows) holes.push_back({pos,totals-rows-pos});
  std::sort(loose.begin(),loose.end(),[](auto a,auto b){
    return a.n!=b.n ? a.n>b.n : a.key<b.key;
  });
  std::sort(holes.begin(),holes.end(),[](auto a,auto b){
    return a.length!=b.length ? a.length<b.length : a.offset<b.offset;
  });
  auto solve=[&](auto &&self,std::size_t j)->bool {
    if (j==loose.size()) return true;
    if (!budget) return false;
    --budget;
    ++nodes;
    auto &item=loose[j];
    for (auto it=holes.begin();it!=holes.end() && budget;++it) {
      if (it->length<item.n || std::any_of(holes.begin(),it,[&](auto h){
            return h.length==it->length;
          })) continue;
      item.start=it->offset;
      it->offset+=item.n;
      it->length-=item.n;
      if (self(self,j+1)) return true;
      it->offset-=item.n;
      it->length+=item.n;
    }
    return false;
  };
  if (!solve(solve,0)) {
    if (!released && budget) fixed=-1;
    return false;
  }
  if (!released) fixed=1;
  bank.lists.clear();
  gaps.clear();
  for (auto h:holes) if (h.length) gaps.emplace(h.offset,h.length);
  for (auto a:anchors) bank.lists.emplace(a.key,RowBank::Range{a.start,a.n});
  for (auto a:loose) bank.lists.emplace(a.key,RowBank::Range{a.start,a.n});
  return true;
}

bool repair() {
  std::vector<Block> anchors,loose;
  for (auto &[key,r]:p.bank.lists)
    if (unchanged_rows(key,r)) anchors.push_back({key,r.offset,r.length});
  for (auto &[key,v]:lists)
    if (!v.empty() && (!p.bank.lists.count(key) || !unchanged_rows(key,p.bank.lists.at(key))))
      loose.push_back({key,0,int(v.size())});
  std::sort(anchors.begin(),anchors.end(),[](auto a,auto b){return a.start<b.start;});
  if (fit(anchors,loose,4096)) return true;

  // Join neighboring holes by releasing one short intervening list
  // at a time. Prefer the most free space per displaced row.
  while (released<12 && !anchors.empty()) {
    int best=-1,space=0,cost=1;
    for (int j=0;j<int(anchors.size());++j) {
      auto a=anchors[j];
      int left=j ? anchors[j-1].start+anchors[j-1].n : 0;
      int right=j+1<int(anchors.size()) ? anchors[j+1].start : totals-rows;
      int gain=right-left-a.n;
      if (gain*cost>space*a.n) {
        space=gain;
        cost=a.n;
        best=j;
      }
    }
    if (best<0) break;
    loose.push_back(anchors[best]);
    anchors.erase(anchors.begin()+best);
    ++released;
    if (fit(anchors,loose,128)) return true;
  }
  return false;
}

void movement() {
  // Only a fallback can move an unchanged list. Measure before
  // gathering the displaced rows into the edit.
  for (auto &[key,r]:bank.lists) {
    auto it=p.bank.lists.find(key);
    if (it==p.bank.lists.end() || it->second.offset==r.offset) continue;
    ++relocated;
    if (!unchanged_rows(key,it->second)) continue;
    ++moved;
    displaced+=r.length;
    untouched+=!lists.count(key);
    // Field first, last and receiver end. Send begin/end. Response descriptor.
    rewritten+=key<F ? 3 : key<response(0) ? 2 : 1;
  }
}
