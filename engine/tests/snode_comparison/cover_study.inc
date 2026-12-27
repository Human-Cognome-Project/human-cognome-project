namespace cover {
#include "span_native.inc"
struct Full {};
struct StudyBudget : std::runtime_error {
  using std::runtime_error::runtime_error;
};
// F also marks the last send in a group. Count the complete active
// key set before assigning new ranks, without widening that encoding.
void check_fields(std::size_t required) {
  if (required>F && std::getenv("HCP_QUIET_ROSTER"))
    throw StudyBudget("field budget required="+std::to_string(required)+
                      " available="+std::to_string(F));
}
void check_rows(int required) {
  if (required>totals-rows)
    throw StudyBudget("row budget required="+std::to_string(required)+
                      " available="+std::to_string(totals-rows));
}
// Packed lists contain one send for every field source, one receiver
// per contextual relationship and a response for each body reading.
struct RowUse {
  int sources{},contexts{},responses{};
  explicit RowUse(const Shape &shape) {
    for (auto &f:shape.fields) {
      sources+=int(f.sources.size());
      contexts+=int(f.contextual.size());
    }
    for (auto &[id,reads]:shape.reads) responses+=int(reads.size());
  }
  int size() const { return 2*sources+contexts+responses; }
};
struct WidthChange : std::runtime_error {
  Count contribution;
  explicit WidthChange(Count n):std::runtime_error("wider rows required"),contribution(n) {}
};
int free_slot(std::set<int> &used,int capacity) {
  for (int j=0;j<capacity;++j) if (used.insert(j).second) return j;
  throw Full{};
}
Id above(Id id) { require(!id.path.empty(),"root has no parent"); id.path.pop_back(); return id; }
using Claims=std::map<Id,Count>;
#include "cover_fragments.inc"
// Key each variable list by the address of its range header. Reuse
// surviving intervals before filling holes. The address survives a
// reorder, but never implies that the old contents are still current.
struct RowBank {
  struct Range { int offset,length; };
  std::map<int,Range> lists;
  void want(int header,int length) {
    if (length) lists.emplace(header,Range{-1,length});
  }
  bool place(const RowBank *old,int capacity) {
    std::map<int,int> occupied;
    if (old) for (auto &[h,r]:lists) {
      auto it=old->lists.find(h);
      if (it!=old->lists.end() && it->second.length>=r.length) {
        r.offset=it->second.offset;
        occupied.emplace(r.offset,r.length);
      }
    }
    int cursor=0;
    std::map<int,int> gaps;
    for (auto [start,n]:occupied) {
      if (cursor<start) gaps.emplace(cursor,start-cursor);
      cursor=start+n;
    }
    if (cursor<capacity) gaps.emplace(cursor,capacity-cursor);
    for (auto &[h,r]:lists) if (r.offset<0) {
      auto it=gaps.begin();
      while (it!=gaps.end() && it->second<r.length) ++it;
      if (it==gaps.end()) {
        // Fragmentation alone must never refuse a fitting edit.
        cursor=0;
        for (auto &item:lists) {
          item.second.offset=cursor;
          cursor+=item.second.length;
        }
        if (cursor>capacity) throw Full{};
        return false;
      }
      r.offset=it->first;
      if (it->second>r.length) gaps.emplace(r.offset+r.length,it->second-r.length);
      gaps.erase(it);
    }
    return true;
  }
};

struct Plan {
  RowBank bank;
  std::map<int,int> gaps;
  int usedRows{};
  // Only validity is derivable from successful transitions. The offset
  // (including a saved zero) stays on the device.
  std::vector<std::uint8_t> folded;
  static_assert(width<=8);
  bool saved(int t) const {return folded.at(t/width)&(1u<<(t%width));}
  void remember(int t,bool returning,bool active) {
    auto mask=1u<<(t%width);
    if (active) folded.at(t/width)&=~mask;
    else if (returning && t%width) folded.at(t/width)|=mask;
  }
  using Group=std::map<Count,const comparison::Field *>;
  std::map<std::string,Group> suppliers;
  std::map<int,std::string> names;
  void link(Count e,const Fragment &fragment,bool add) {
    for (auto &f:fragment.shape.fields) {
      if (add) suppliers[f.key][e]=&f;
      else if (auto &g=suppliers.at(f.key);g.erase(e) && g.empty()) suppliers.erase(f.key);
    }
  }
  Input input;
  Fragments parts;
  HostWork work;
  Index index;
  std::map<int,Count> occupants;
  Shape shape;
  std::map<Count,Ticket> lanes;
  std::map<Id,int> cell;
  Claims claims;
  std::map<std::string,int> ranks;
  std::map<std::string,Count> packets;
  std::vector<int> words;
  Count generation;
  int affected{};
  Index catalog(const Plan *old) {
    Index result;
    work.catalog=milliseconds([&]{
      result=std::make_shared<Catalog>(input,old ? old->index.get() : nullptr);
    });
    return result;
  }
  explicit Plan(Input in,const Plan *old,bool selection=false,bool optimize=sharedHost):
      input(std::move(in)),
      index(optimize ? (selection ? old->index : catalog(old)) : nullptr),
      shape(frontier ? combine(input,parts,old ? &old->parts : nullptr,index.get(),work)
                                           : Shape(input)),words(localEdit ? limit : rows),generation(old ? old->generation+1 : 1) {
    folded.resize(slots);
    auto begin=Timer::now();
    if (!localEdit) for (int t=0;t<N;++t) words[bodies+BW*t+Parent]=N;
    std::set<int> used;
    for (auto e:shape.entries) if (old && old->lanes.count(e)) {
      lanes.emplace(e,old->lanes.at(e));
      int lane=lanes.at(e).address;
      folded[lane]=old->folded[lane];
      used.insert(lane);
    }
    for (auto e:shape.entries) if (!lanes.count(e))
      lanes.emplace(e,Ticket{generation,free_slot(used,slots),-1});
    std::map<Count,std::set<Id>> paths;
    if (!index) for (auto &row:input.bundle.structural_occurrences) paths[row.id.entry].insert(row.id);
    for (auto &[e,handle]:lanes) {
      int address=width*handle.address;
      if (index) {
        occupants.emplace(handle.address,e);
        auto &records=index->records.at(e);
        if (records.size()>width) throw Full{};
        for (auto &row:records) cell.emplace(row.id,address++);
      } else {
        if (paths.at(e).size()>width) throw Full{};
        for (auto &id:paths.at(e)) cell.emplace(id,address++);
      }
    }
    work.index=std::chrono::duration<double,std::milli>(Timer::now()-begin).count();
    begin=Timer::now();
    check_fields(shape.fields.size());
    if (localEdit) {
      require(input.bundle.focal_fields.empty(),"local exchange needs unrestricted fields");
      for (auto &[e,f]:parts) link(e,*f,true);
      return;
    }
    used.clear();
    std::map<std::string,const comparison::Field *> before;
    for (auto &f:shape.fields) if (old && old->ranks.count(f.key)) {
      ranks.emplace(f.key,old->ranks.at(f.key));
      used.insert(ranks.at(f.key));
      packets.emplace(f.key,old->packets.at(f.key));
    }
    if (old) for (auto &f:old->shape.fields) before.emplace(f.key,&f);
    std::set<Id> wake;
    auto notify=[&](const comparison::Field &f) {
      if (f.organizer) wake.insert(*f.organizer);
      for (auto &[id,o,w]:f.sources) wake.insert(id);
      wake.insert(f.contextual.begin(),f.contextual.end());
    };
    if (old) for (auto &f:old->shape.fields) if (!ranks.count(f.key)) notify(f);
    auto cursor=[&]{return (int(words.size())-rows)/3;};
    auto append=[&](int index,Count weight,Count tag) {
      require(weight<=INT_MAX && tag<=INT_MAX,"bounded fixture encoding");
      words.insert(words.end(),{index,int(weight),int(tag)});
      // Only the dense path uploads these triplets as-is.
      if (!frontier && int(words.size())>limit) throw Full{};
    };
    for (auto &f:shape.fields) {
      if (!ranks.count(f.key)) {
        ranks.emplace(f.key,free_slot(used,F));
        packets.emplace(f.key,generation);
      }
      auto previous=before.count(f.key) ? before.at(f.key) : nullptr;
      bool replace=!previous || previous->sources!=f.sources;
      if (replace || previous->contextual!=f.contextual) {
        if (previous) notify(*previous);
        notify(f);
      }
      int k=fields+FW*ranks.at(f.key);
      words[k+Owner]=f.organizer ? cell.at(*f.organizer) : N;
      words[k+First]=cursor();
      for (auto &[id,ordinal,w]:f.sources) append(cell.at(id),w,ordinal);
      words[k+Last]=cursor();
      words[k+Replace]=replace;
      affected+=replace;
    }
    auto rank=[&](const Reading &r){return ranks.at(shape.fields.at(r.field).key);};
    for (auto &[id,t]:cell) {
      int b=bodies+BW*t;
      words[b+Parent]=id.path.empty() ? N : cell.at(above(id));
      words[b+Ancestor]=N;
      for (auto p=id;!p.path.empty();) {
        p=above(p);
        if (shape.masses.count(p) && words[b+Ancestor]==N) words[b+Ancestor]=cell.at(p);
      }
      if (old) remember(t,old->claims.count(id),shape.masses.count(id));
      // First disclosure in the single-level fixture. Credit each
      // terminal parcel to its finest old representative. Saved edges
      // take precedence on the device, even when their value is zero.
      if (old && old->lanes.count(id.entry) && !old->claims.count(id) &&
          (id.path.empty() || shape.masses.count(id)) &&
          (!index || parts.at(id.entry)!=old->parts.at(id.entry)) && !old->saved(t)) {
        std::map<Id,Count> donors;
        auto visit=[&](auto &&walk,Id part,const warm::Tool &tool)->void {
          ++work.donors;
          if (tool.parents.empty()) {
            while (!old->claims.count(part)) {
              require(!part.path.empty(),"missing donor");
              part=above(part);
            }
            add_mass(donors[part],*tool.mass);
          }
          for (auto &edge:tool.parents) {
            auto &tools=input.bundle.tools;
            auto next=std::find_if(tools.begin(),tools.end(),[&](auto &t){return t.ref==edge.target;});
            require(next!=tools.end(),"missing pinned part");
            walk(walk,child(part,edge),*next);
          }
        };
        visit(visit,id,*shape.branches.at(id));
        words[b+DonorBegin]=cursor();
        for (auto &[donor,mass]:donors) append(old->cell.at(donor),mass,0);
        words[b+DonorEnd]=cursor();
      }
      if (!shape.masses.count(id)) continue;
      bool continuing=old && old->claims.count(id);
      claims.emplace(id,continuing ? old->claims.at(id) : generation);
      words[b+Live]=1;
      words[b+Wake]=!continuing || wake.count(id) || old->ancestor(id)!=words[b+Ancestor];
      if (!old || !old->lanes.count(id.entry)) for (int d=0;d<3;++d)
        words[b+SeedX+d]=int(composition::bits(input.pose.at(id)[d]));
      auto &reads=shape.reads.at(id);
      std::stable_sort(reads.begin(),reads.end(),[&](auto x,auto y){return rank(x)<rank(y);});
      words[b+Begin]=cursor();
      for (auto &r:reads) append(rank(r),r.weight,r.self ? composition::self :
          r.contextual ? composition::context : composition::source);
      words[b+End]=cursor();
    }
    work.ledger=std::chrono::duration<double,std::milli>(Timer::now()-begin).count();
  }
  int ancestor(Id id) const {
    while (!id.path.empty()) {
      id=above(id);
      if (claims.count(id)) return cell.at(id);
    }
    return N;
  }
  // Lay out non-overlapping row ranges. Compare only the active records
  // and headers, leaving stale tails inaccessible behind their new ends.
  std::vector<int> patch(const Plan *old,int numPins) {
    work.scratch=int(words.size())-rows;
    auto flat=std::move(words);
    if (!old) words.resize(limit);
    else if (!index) words=old->words;
    // For a shared host, compare each distinct destination once.
    // Publish the log to the one mirror after successful dispatch.
    const auto &prior=index && old ? old->words : words;
    int cursor=0;
    auto reserve=[&](int header,int fixed,int count) {
      work.payload+=count;
      if (!compact) return fixed;
      if (stableRows) {
        if (!count) return 0;
        auto r=bank.lists.at(header);
        require(count==r.length && r.offset>=0 && r.offset+count<=totals-rows,"allocated range");
        return r.offset;
      }
      cursor+=count;
      if (cursor>totals-rows) throw Full{};
      return cursor-count;
    };
    std::vector<int> edits,geometry,changed,wakes,placement;
    auto put=[&](int index,int value) {
      ++work.written;
      if (prior.at(index)!=value) {
        edits.insert(edits.end(),{index,value});
        if (!this->index || !old) words[index]=value;
      }
    };
    auto row_at=[&](int offset,int address,int weight,int tag) {
      put(rows+offset,pack(address,weight,tag));
      if (wide) put(weightsBase+offset,weight);
    };
    auto copy=[&](int header,int offset,int capacity) {
      auto length=flat[header+1]-flat[header];
      require(length>=0 && length<=capacity,"comparison row budget");
      put(header,offset);
      put(header+1,offset+length);
      for (int j=0;j<length;++j) {
        int r=rows+3*(flat[header]+j);
        row_at(offset+j,flat.at(r),flat.at(r+1),flat.at(r+2));
      }
      return offset+length;
    };
    using Row=std::array<int,3>;
    std::map<Count,std::vector<Row>> sends;
    for (auto &f:shape.fields) {
      auto k=ranks.at(f.key);
      field_mass(f);
      if (stableRows) bank.want(fields+FW*k+First,int(f.sources.size()+f.contextual.size()));
      for (auto &[id,o,w]:f.sources) sends[id.entry].push_back({cell.at(id),int(w),k});
    }
    if (stableRows) {
      for (auto &[e,h]:lanes) bank.want(starts+h.address,int(sends[e].size()));
      for (auto &[id,t]:cell) {
        int h=bodies+BW*t;
        bank.want(h+Begin,flat[h+End]-flat[h+Begin]);
      }
      if (!bank.place(old ? &old->bank : nullptr,totals-rows)) std::cout<<"repacked\n";
    }
    for (auto &f:shape.fields) {
      auto k=ranks.at(f.key);
      auto header=fields+FW*k;
      put(header+Owner,flat[header+Owner]);
      auto offset=reserve(header+First,fieldBase+k*(slots+16),int(f.sources.size()+f.contextual.size()));
      int capacity=compact ? int(f.sources.size()+f.contextual.size()) : slots+16;
      int end=copy(header+First,offset,capacity);
      for (auto &id:f.contextual) {
        require(end<offset+capacity,"context budget");
        put(rows+end++,cell.at(id));
      }
      put(receivers+k,end);
      if (flat[header+Replace]) changed.push_back(k);
    }
    int participant=0;
    for (int pin=1;pin<=numPins;++pin) {
      for (auto &[e,h]:lanes) if (h.pin==pin) {
        int lane=h.address;
        put(members+participant++,lane);
        put(2*lane,h.pin);
        if (!old || !old->parts.count(e) || parts.at(e)!=old->parts.at(e)) {
          geometry.push_back(lane);
          put(2*lane+1,flat[2*lane+1]);
        }
        auto &v=sends[e];
        int offset=reserve(starts+lane,sendBase+lane*sendMax,int(v.size()));
        if (compact) put(starts+lane,offset);
        require(compact || v.size()<=sendMax,"source row budget");
        for (std::size_t j=0;j<v.size();++j) {
          auto row=v[j];
          if (j+1==v.size() || v[j+1][2]!=row[2]) row[2]+=F;
          row_at(offset,row[0],row[1],row[2]);
          ++offset;
        }
        put(ends+lane,offset);
      }
    }
    for (auto &[id,t]:cell) {
      int h=bodies+BW*t;
      if (flat[h+Wake]) wakes.push_back(t);
      // Fresh seeds are read only once. Clearing them on a later
      // edit would make the first disclosure scale with prior arrivals.
      if (lanes.at(id.entry).id==generation)
        for (int d:{SeedX,SeedY,SeedZ}) put(h+d,flat[h+d]);
      if (!old || !old->parts.count(id.entry) || parts.at(id.entry)!=old->parts.at(id.entry)) {
        for (int d:{Live,Parent}) put(h+d,flat[h+d]);
        int begin=donor_end(placement);
        for (int j=flat[h+DonorBegin];j<flat[h+DonorEnd];++j) {
          int r=rows+3*j;
          append_donor(placement,flat.at(r),flat.at(r+1));
        }
        put(h+DonorBegin,donor_end(placement)==begin ? 0 : begin);
        put(h+DonorEnd,donor_end(placement)==begin ? 0 : donor_end(placement));
      }
      if (!flat[h+Live]) continue;
      copy(h+Begin,reserve(h+Begin,t*readMax,flat[h+End]-flat[h+Begin]),compact ? flat[h+End]-flat[h+Begin] : readMax);
      int divisor=response_total(shape.reads.at(id));
      if (parts.at(id.entry)->shape.branches.size()==1 &&
          parts.at(id.entry)->own.bundle.structural_occurrences.size()==1) {
        auto *tool=shape.branches.at(id);
        require(tool->parents.empty() && shape.reads.at(id).size()==1+tool->member_of.size() &&
                divisor==int(*tool->mass*(1+tool->member_of.size())),"leaf response pattern");
        for (auto &r:shape.reads.at(id)) require(!r.self && !r.contextual && r.weight==*tool->mass,"leaf role");
      } else put(totals+t,divisor);
    }
    // A retiring slot is unreachable until a fresh admission. Any
    // unlisted cells in a shorter replacement must also be inactive.
    for (auto &[e,h]:lanes) if (h.id==generation) {
      int present=0;
      if (index) present=int(index->records.at(e).size());
      else for (auto &row:input.bundle.structural_occurrences) present+=row.id.entry==e;
      for (int j=present;j<width;++j) {
        auto base=bodies+BW*(h.address*width+j);
        put(base+Live,0);
        put(base+Parent,N);
        put(base+DonorBegin,0);
        put(base+DonorEnd,0);
      }
    }
    std::vector<int> result{int(edits.size()/2),int(geometry.size()),int(changed.size()),int(wakes.size()),
                            old && lanes.size()<old->lanes.size() ? participant : 0};
    result.insert(result.end(),geometry.begin(),geometry.end());
    result.insert(result.end(),changed.begin(),changed.end());
    result.insert(result.end(),wakes.begin(),wakes.end());
    result.insert(result.end(),placement.begin(),placement.end());
    result.insert(result.end(),edits.begin(),edits.end());
    std::cout<<"placement bytes="<<placement.size()*sizeof(int)
             <<" capacity="<<placement.capacity()*sizeof(int)<<'\n';
    std::cout<<"patch reprojected="<<work.projected<<" geometry="<<geometry.size()
             <<" replaced="<<changed.size()<<" changed_words="<<edits.size()/2
             <<" wake_rows="<<wakes.size()<<" participants="<<participant<<" sends=";
    std::size_t total=0;
    for (auto &item:sends) total+=item.second.size();
    std::cout<<total<<'\n';
    return result;
  }

};

#include "cover_local.inc"

struct Definition {
  warm::ToolRef pin;
  int count;
  Code walk;
  int live{},proposed{};
};
// Optional allocation replay. Observe only host construction before
// dispatch. Unwind the scope even if the proposed cover is rejected.
struct EditHeap {
  bool measuring{};
  explicit EditHeap(bool enabled) {
    measuring=enabled && std::getenv("HCP_EDIT_HEAP");
    if (measuring) {
      require(!std::getenv("HCP_HOST_HEAP") && !audit,"one heap probe at a time");
      audit=true;
      allocations(true,"proposal");
    }
  }
  void finish() {
    if (!measuring) return;
    allocations(false,"proposal");
    audit=measuring=false;
  }
  ~EditHeap() { finish(); }
};

#include "centre_study.inc"
#include "quiet_roster.inc"

struct Session {
  engine::Runtime &r;
  Cells &c;
  bool all;
  int traceWords;
  bool quietRoster{};
  WalkCounts launched{};
  std::set<int> notices;
  std::unique_ptr<Plan> plan;
  std::vector<Definition> pins;
  Code install,gather,commit,observe,inspect;
  Count tick{};
  Session(engine::Runtime &r,Cells &c):r(r),c(c),all(true),traceWords(0) {
    solveSpan=Placement(r,c).solve(true,0,false,false);
  }
  Session(engine::Runtime &r,Cells &c,bool all,int trace):r(r),c(c),all(all),traceWords(trace),
    install(frontier ? Frontier(r,c).patch() : EmitCover(r,c).install()),
    gather(frontier ? Frontier(r,c).finish_pending() : EmitCover(r,c).gather()),
    observe(EmitCover(r,c).observe(false)),inspect(EmitCover(r,c).observe(true)) {
    if (!frontier) commit=EmitCover(r,c).commit();
    if (fit) {
      stageSpan=Placement(r,c).stage();
      solveSpan=Placement(r,c).solve(all,traceWords,retainChild,replaceChild);
      acceptSpan=Placement(r,c).accept();
    }
  }
  void launch(Code &code,std::initializer_list<int> args) {
    auto ctx=code.make_context();
    int index=0;
    for (auto v:args) ctx.set_arg_int({index++},v);
    code.launch(ctx);
    r.synchronize();
  }
  template<class T> void transport(Code &code,std::vector<T> &data,bool send,int length,int traceSlot=-1) {
    int n=int(data.size());
    auto bytes=n*sizeof(T);
    auto ctx=code.make_context();
    std::unique_ptr<Ndarray> buffer;
    if (direct) ctx.set_arg_external_array_with_shape({0},reinterpret_cast<uintptr_t>(data.data()),bytes,{n});
    else {
      buffer=std::make_unique<Ndarray>(&r.program(),send ? PrimitiveType::i32 : PrimitiveType::f32,
                                       std::vector<int>{n});
      if (send) engine::upload(*buffer,data.data(),bytes);
      ctx.set_arg_ndarray({0},*buffer);
    }
    if (length) ctx.set_arg_int({1},length);
    if (traceSlot>=0) ctx.set_arg_int({2},traceSlot);
    code.launch(ctx);
    r.synchronize();
    if (!direct && !send) engine::readback(*buffer,data.data(),bytes);
  }
#include "span_session.inc"
  bool current(Ticket h) const {
    if (plan->index) {
      auto it=plan->occupants.find(h.address);
      if (it==plan->occupants.end()) return false;
      auto &t=plan->lanes.at(it->second);
      return t.id==h.id && t.pin==h.pin;
    }
    for (auto &[e,t]:plan->lanes)
      if (h.address==t.address && h.id==t.id && h.pin==t.pin) return true;
    return false;
  }
  // Detached allocation replay, independent of runtime and trace storage.
  // Reconstruct a fresh dense roster, then retain it across a selection.
  void heap_probe(const Input &proposed) const {
    auto bind=[&](Plan &p,const Plan *previous) {
      for (auto &[e,h]:p.lanes) {
        h.pin=plan->lanes.at(e).pin;
        p.words[h.address*2]=h.pin;
        p.words[h.address*2+1]=!previous;
      }
      return p.patch(previous,int(pins.size()));
    };
    // Edited poses reside on the device. This detached sizing pass only
    // needs a seed for each current path, never an observation.
    Input seed=plan->input;
    for (auto &[id,mass]:plan->shape.masses) seed.pose.try_emplace(id,XYZ{});
    audit=true;
    for (bool pair:{false,true}) {
      auto label=pair ? "coexist" : "standing";
      allocations(true,label);
      auto prior=std::make_unique<Plan>(seed,nullptr);
      bind(*prior,nullptr);
      prior->folded=plan->folded;
      if (pair) {
        auto next=std::make_unique<Plan>(proposed,prior.get(),true);
        auto delta=bind(*next,prior.get());
        allocations(false,label);
      } else allocations(false,label);
    }
    audit=false;
  }
  void publish(Local &edit,EditHeap &probe,const Action *action=nullptr) {
    edit.prepare(int(pins.size()));
    probe.finish();
    if (action && edit.repacked && edit.baseline && std::getenv("HCP_COMPARE_RANGES")) {
      // Rebuild the same proposal on the same committed ranges. This
      // packet is never dispatched. Keep its allocation sample separate.
      EditHeap comparison(true);
      Local trial(*plan,plan.get());
      trial.baseline=false;
      trial.project(*action);
      trial.prepare(int(pins.size()),true);
      require(trial.payload==edit.payload && trial.repacked,"different repair input");
    }
    if (fit) preflight(edit.p,&edit);
    if (quietRoster) notices=roster_notices(edit.packet);
    transport(install,edit.packet,true,int(edit.packet.size()));
    launch(gather,{1,int(tick+edit.generation)});
    if (!edit.selecting() && plan) edit.p.words=std::move(plan->words);
    edit.commit();
  }
  void local_heap(const Action &action) const {
    Input seed=plan->input;
    for (auto &[id,m]:plan->shape.masses) seed.pose.try_emplace(id,XYZ{});
    audit=true;
    for (bool pair:{false,true}) {
      auto label=pair ? "coexist" : "standing";
      allocations(true,label);
      auto state=std::make_unique<Plan>(seed,nullptr);
      for (auto &[e,h]:state->lanes) h.pin=plan->lanes.at(e).pin;
      {
        Local admission(*state,nullptr);
        admission.prepare(int(pins.size()));
        admission.commit();
        state->folded=plan->folded;
      }
      if (pair) {
        Local proposal(*state,state.get());
        proposal.project(action);
        proposal.prepare(int(pins.size()));
        allocations(false,label);
      } else allocations(false,label);
    }
    audit=false;
  }
  void expose(const Action &action) {
    if (std::getenv("HCP_HOST_HEAP") && action.label=="select") local_heap(action);
    EditHeap probe(true);
    Local edit(*plan,plan.get());
    edit.project(action);
    publish(edit,probe,&action);
  }
  // Count the union of cached and requested roots. Idle code still
  // occupies its slot. Check the whole batch before staging any users.
  void check_walk_budget(const Plan &next) const {
    std::array<const warm::ToolRef *,maxWalks> roots{};
    int n=0;
    for (auto &p:pins) roots.at(n++)=&p.pin;
    for (auto &[entry,lane]:next.lanes) {
      auto &ref=next.shape.branches.at({entry,{}})->ref;
      int j=0;
      while (j<n && !(*roots[j]==ref)) ++j;
      if (j<n) continue;
      if (n==pinLimit) throw StudyBudget("definition budget");
      roots.at(n++)=&ref;
    }
  }
  double publish_ms{};
  void edit(Input in,bool selection=false) {
    EditHeap probe(frontier && selection);
    std::unique_ptr<Plan> next;
    auto validation=milliseconds([&]{warm::validate(in.bundle);});
    if (selection && std::getenv("HCP_HOST_HEAP")) heap_probe(in);
    auto host=validation+milliseconds([&] {
      next=std::make_unique<Plan>(std::move(in),plan.get(),selection);
    });
    auto &b=next->input.bundle;
    // A roster addition can activate a definition already present in
    // the catalogue but never used in this study. Check the
    // validated projection before touching dispatch counts or compiling.
    if (frontier && !wide && plan && !selection && next->lanes.size()>plan->lanes.size()) {
      Count largest=0;
      for (auto &field:next->shape.fields)
        for (auto &[id,ordinal,w]:field.sources) largest=std::max(largest,w);
      for (auto &[id,rr]:next->shape.reads)
        for (auto &r:rr) largest=std::max(largest,r.weight);
      if (largest>255) {
        // Unsupported arithmetic cannot be cured by a wider column.
        for (auto &field:next->shape.fields) field_mass(field);
        for (auto &[id,rr]:next->shape.reads) response_total(rr);
        throw WidthChange{largest};
      }
    }
    if (frontier) check_walk_budget(*next);
    // Check the complete proposal before staging users, compiling a
    // walk or consuming a placement direction. Local selection checks
    // its changed lists against the retained bank in Local::allocate.
    if (quietRoster) check_rows(RowUse(next->shape).size());
    auto initial=pins.size();
    auto calls=events();
    auto compile=milliseconds([&]{
      // Stage counts until admission succeeds. An exhausted bank
      // cannot change the dispatch bounds of the current roster.
      for (auto &p:pins) p.proposed=0;
      for (auto &[entry,t]:next->lanes) {
        auto e=entry;
        int count=0;
        const warm::Tool *tool;
        if (next->index) {
          count=int(next->index->records.at(e).size());
          tool=next->shape.branches.at({e,{}});
        } else {
          auto root=std::find_if(b.structural_occurrences.begin(),b.structural_occurrences.end(),
              [&](auto &row){return row.id.entry==e && row.id.path.empty();});
          for (auto &row:b.structural_occurrences) count+=row.id.entry==e;
          next->work.tested+=int(b.structural_occurrences.size());
          tool=&*std::find_if(b.tools.begin(),b.tools.end(),[&](auto &v){return v.ref.object==root->definition;});
        }
        int h=0;
        while (h<int(pins.size()) && !(pins[h].pin==tool->ref)) ++h;
        if (h==int(pins.size())) {
          require(!frontier || h<pinLimit,"walk preflight mismatch");
          std::vector<int> parents;
          if (frontier) for (auto &[id,t]:next->cell) if (id.entry==e)
            parents.push_back(id.path.empty() ? -1 : next->cell.at(above(id))%width);
          pins.push_back({tool->ref,count,frontier ? Frontier(r,c).walk(h+1,parents,*tool)
                                                 : EmitCover(r,c).walk(h+1,count)});
        }
        ++pins[h].proposed;
        require(count==pins[h].count,"different declaration domain");
        t.pin=h+1;
        next->words[t.address*2]=t.pin;
        next->words[t.address*2+1]=t.id==next->generation;
      }
    });
    require(events().compile-calls.compile==pins.size()-initial,"walk compile count");
    if (localEdit) {
      Local edit(*next,plan.get());
      publish(edit,probe);
    } else if (frontier) {
      std::vector<int> delta;
      auto flat=next->words.capacity()*sizeof(int);
      if (fit) preflight(*next);
      auto patch_ms=milliseconds([&]{delta=next->patch(plan.get(),int(pins.size()));});
      if (verifyPatch) {
        Plan replay(next->input,plan.get(),false,false);
        for (auto &[e,h]:replay.lanes) {
          h.pin=next->lanes.at(e).pin;
          replay.words[h.address*2]=h.pin;
          replay.words[h.address*2+1]=h.id==replay.generation;
        }
        require(delta==replay.patch(plan.get(),int(pins.size())),"control packet mismatch");
        std::cout<<"verified donors="<<replay.work.donors<<" retained="<<next->work.donors<<'\n';
      }
      auto &w=next->work;
      std::cout<<"host validation="<<validation<<" projection="<<w.projection<<" merge="<<w.merge
               <<" catalog="<<w.catalog<<" index="<<w.index<<" ledger="<<w.ledger<<" row_tests="<<w.tested
               <<" donors="<<w.donors<<" destinations="<<w.written<<" payload="<<w.payload
               <<" scratch_words="<<w.scratch<<" bank="<<totals-rows
             <<" flat_capacity="<<flat<<" packet_capacity="<<delta.capacity()*sizeof(int)<<'\n';
      std::cout<<"transfer bytes="<<delta.size()*sizeof(int)<<" patch_ms="<<patch_ms<<'\n';
      probe.finish();
      if (quietRoster) notices=roster_notices(delta);
      transport(install,delta,true,int(delta.size()));
      launch(gather,{1,int(tick+next->generation)});
      if (next->index && plan) {
        next->words=std::move(plan->words);
        for (auto j=delta.size()-2*delta.front();j<delta.size();j+=2)
          next->words.at(delta[j])=delta[j+1];
      }
    } else {
      transport(install,next->words,true,int(next->words.size()));
      launch(gather,{0,0});
      launch(commit,{});
    }
    for (auto &p:pins) p.live=p.proposed;
    auto release=milliseconds([&]{plan=std::move(next);});
    std::cout<<"retired_ms="<<release<<'\n';
    std::cout<<"binding host_ms="<<host<<" pin_ms="<<compile<<" paths="<<plan->cell.size()
             <<" fields="<<plan->ranks.size()<<" affected="<<plan->affected
             <<" bytes="<<plan->words.size()*4<<" pins="<<pins.size()<<'\n';
  }
  void advance(bool confined=false) {
    auto before=events();
    if (frontier) {
      int start=0,stamp=int(tick+plan->generation+1);
      if (quietRoster) launched.fill(0);
      for (auto &d:pins) if (d.live) {
        launch(d.walk,{all,start,d.live,stamp});
        if (quietRoster) ++launched.at(&d-pins.data());
        start+=d.live;
      }
      if (fit) {
        Roster active;
        for (auto &[id,m]:plan->shape.masses) active.emplace(plan->cell.at(id),id);
        solve(confined ? 3 : 2,active);
        launch(acceptSpan,{all,stamp});
      }
      publish_ms=milliseconds([&]{launch(gather,{0,stamp});});
    } else {
      for (auto &d:pins) launch(d.walk,{all});
      launch(gather,{1,all});
      launch(commit,{});
    }
    auto after=events();
    require(after.compile==before.compile && after.up==before.up && (fit || after.down==before.down),
            "unexpected tick compile or transfer");
    ++tick;
    if (fit && installedSlot>=0)
      std::cout<<"replacement committed tick="<<tick<<" slot="<<installedSlot<<'\n';
  }
  std::vector<float> read(bool check) {
    int n=check ? int(plan->words.size()) : 0;
    std::vector<float> data(check ? diagnostic+F*3+n+queueAudit : ordinary);
    if (check && studyCentre) data.resize(momentBase+3*F);
    transport(check ? inspect : observe,data,false,n);
    return data;
  }
  // Expand actual visit stamps against the checked committed ledger.
  // No instrumentation read is required to advance the next tick.
  void report_work(const State &old,const State &s,const std::vector<float> &v) const {
    std::set<Count> visited;
    for (auto &[e,h]:plan->lanes) {
      if (v.at(ordinary+14*h.address*width+13)==tick+plan->generation) visited.insert(e);
    }
    int impulses=0;
    int paths=0,responses=0,rows_read=0,vectors=0,local=0,scatter=0,commit_rows=0;
    for (auto &[id,t]:plan->cell) paths+=visited.count(id.entry);
    for (auto &[id,b]:s.bodies) {
      if (b.evaluated) {
        require(visited.count(id.entry),"evaluation outside native list");
        responses+=int(b.rows.size());
        commit_rows+=b.carry!=XYZ{} || b.xyz!=old.bodies.at(id).xyz;
      }
    }
    for (auto &f:plan->shape.fields) {
      auto &p=s.fields.at(f.key);
      std::set<Count> senders;
      for (auto &[id,o,w]:p.ordered) {
        rows_read+=visited.count(id.entry);
        if (old.bodies.at(id).xyz!=s.bodies.at(id).xyz) senders.insert(id.entry);
      }
      if (f.organizer) {
        if (p.dirty) {
          local+=int(p.ordered.size());
          for (auto state:{&old,&s}) {
            bool active=false;
            for (auto &r:state->bodies.at(*f.organizer).rows)
              active|=r.self && r.field==f.key && r.offset!=XYZ{};
            if (active) { ++impulses; break; }
          }
        }
      } else vectors+=int(senders.size());
      if (p.xyz!=old.fields.at(f.key).xyz)
        scatter+=int(f.sources.size()+f.contextual.size()+f.organizer.has_value());
    }
    std::set<Count> scheduled;
    for (auto &[id,b]:s.bodies) if (b.pending) scheduled.insert(id.entry);
    std::cout<<"wake attempts="<<scatter+commit_rows+impulses<<" queued="<<scheduled.size()
             <<" history="<<impulses<<'\n';
    std::cout<<"visited lanes="<<visited.size()<<" paths="<<paths<<" responses="<<responses
             <<" sources="<<rows_read<<" vectors="<<vectors<<" local="<<local
             <<" scatter="<<scatter<<" commits="<<commit_rows<<'\n';
  }
  State capture(const std::vector<float> &v,bool check,const State *previous=nullptr) const {
    auto xyz=[&](int j){return XYZ{v.at(j),v.at(j+1),v.at(j+2)};};
    State s;
    s.tick=tick;
    s.generation=plan->generation;
    s.bodies_claimed=plan->claims;
    s.fields_claimed=plan->packets;
    auto &shape=plan->shape;
    if (check && frontier) {
      if (localEdit) warm::validate(plan->input.bundle);
      verify_fragments(shape,plan->ranks);
      if (localEdit) {
        std::vector<int> expected(N),used(totals-rows);
        int occupied=0;
        for (auto &[key,r]:plan->bank.lists) for (int j=0;j<r.length;++j) {
          require(!used.at(r.offset+j)++,"overlapping lists");
          ++occupied;
        }
        require(occupied==plan->usedRows,"row count");
        for (auto [pos,n]:plan->gaps) for (int j=0;j<n;++j)
          require(!used.at(pos+j)++,"overlapping free intervals");
        require(std::count(used.begin(),used.end(),0)==0,"lost capacity");
        for (auto &[id,claim]:plan->claims) {
          auto t=plan->cell.at(id);
          auto range=plan->bank.lists.at(Local::response(t));
          auto &rr=shape.reads.at(id);
          int total=response_total(rr);
          expected[t]=Local::descriptor(range,rr.size(),total);
          if (wide) require(((plan->words.at(rows+range.offset)>>10)&255)==((total-1)>>lowBits),
                            "stale response high bits");
        }
        for (int t=0;t<N;++t)
          require(int(composition::bits(v.at(ordinary+14*t+12)))==expected[t],"stale response header");
      }
    }
    auto witness=[&](int j){return frontier ? v.at(j)==tick+plan->generation : v.at(j)!=0;};
    if (check) for (int j=0;j<int(plan->words.size());++j)
      require(frontier ? int(composition::bits(v.at(diagnostic+3*F+j)))==plan->words[j]
                        : v.at(diagnostic+3*F+j)==float(plan->words[j]),"native binding mismatch");
    for (auto &f:shape.fields) {
      auto &p=s.fields[f.key];
      auto k=plan->ranks.at(f.key);
      p.xyz=xyz(4*k);
      p.mass=v.at(4*k+3);
      p.ordered=f.sources;
      for (auto &[id,o,w]:p.ordered) p.sources[id]+=w;
      if (check) p.dirty=witness(ordinary+14*N+k);
    }
    for (auto &[id,t]:plan->cell) {
      int j=ordinary+14*t;
      if (check) {
        require(bool(v.at(j+11))==plan->saved(t),"saved edge validity");
        if (v.at(j+11)) s.saved.emplace(id,xyz(j+6));
        if (!localEdit) require(v.at(j+12)==shape.masses.count(id),"native participation");
      }
      if (!shape.masses.count(id)) continue;
      auto &b=s.bodies[id];
      b.xyz=xyz(4*F+3*t);
      if (!check) continue;
      b.target=xyz(j);
      b.carry=xyz(j+3);
      b.evaluated=witness(j+9);
      b.pending=v.at(j+10);
      for (auto row:shape.reads.at(id)) {
        auto &key=localEdit ? plan->names.at(int(row.field)) : shape.fields.at(row.field).key;
        XYZ delta=xyz(diagnostic+3*plan->ranks.at(key));
        if (!row.self) for (int d=0;d<3;++d) delta[d]=s.fields.at(key).xyz[d]-b.xyz[d];
        b.rows.push_back({key,row.weight,shape.masses.at(id),delta,row.self,row.contextual});
        b.divisor+=row.weight;
      }
    }
    if (check && frontier) {
      std::set<std::pair<int,int>> expected;
      for (auto &[id,b]:s.bodies) if (b.pending) {
        auto &h=plan->lanes.at(id.entry);
        expected.emplace(h.pin,h.address);
      }
      int base=diagnostic+3*F+limit;
      for (int p=0;p<pinLimit;++p) {
        int length=int(v.at(base+p));
        require(length>=0 && length<=slots,"queue bound");
        for (int j=0;j<length;++j)
          require(expected.erase({p+1,int(v.at(base+pinLimit+p*slots+j))}),"duplicate or stale work");
      }
      require(expected.empty(),"missing work");
    }
    if (studyCentre) study_centres(*plan,s,v,previous);
    else if (quietRoster) roster_centres(*plan,s,previous!=nullptr);
    else coherence::centres(s);
    return s;
  }
};

XYZ relative_mean(const State &s,const Id &owner,const std::string &key) {
  auto &p=s.fields.at(key);
  auto x=s.bodies.at(owner).xyz;
  XYZ result{};
  for (int d=0;d<3;++d) {
    auto origin=s.bodies.at(std::get<0>(p.ordered.front())).xyz[d]-x[d];
    float sum=0;
    for (auto &[id,o,w]:p.ordered) sum+=float(w)*((s.bodies.at(id).xyz[d]-x[d])-origin);
    result[d]=origin+sum/p.mass;
  }
  return result;
}

void check_tick(const State &before,const State &after,bool all) {
  coherence::inventory(before,after);
  require(after.tick==before.tick+1 && before.saved==after.saved,"tick or dormant geometry");
  std::set<std::string> dirty;
  for (auto &[id,b]:after.bodies) {
    auto &old=before.bodies.at(id);
    XYZ carry{};
    for (Id p=id;!p.path.empty();) {
      p=above(p);
      if (!before.bodies.count(p)) continue;
      for (int d=0;d<3;++d)
        carry[d]=after.bodies.at(p).xyz[d]-before.bodies.at(p).xyz[d];
      break;
    }
    bool moved=b.xyz!=old.xyz;
    bool wake=moved || carry!=XYZ{};
    require(b.evaluated==(all || old.pending || carry!=XYZ{}),name(id)+" dispatch");
    if (b.evaluated) {
      require(carry==b.carry,name(id)+" carry");
      for (int d=0;d<3;++d) {
        float sum=0;
        for (auto &r:old.rows) sum+=float(r.numerator)*r.offset[d];
        float raw=old.xyz[d]+(sum/old.divisor+carry[d]);
        require(raw==b.target[d] && (fit || coherence::publish(raw)==b.xyz[d]),name(id)+" motion");
      }
    } else require(!moved,"sleeper moved");
    int j=0;
    for (auto &r:b.rows) {
      auto &prior=old.rows.at(j++);
      wake|=before.fields.at(r.field).xyz!=after.fields.at(r.field).xyz;
      if (r.self) {
        auto x=relative_mean(before,id,r.field),y=relative_mean(after,id,r.field);
        for (int d=0;d<3;++d) require(y[d]-x[d]==r.offset[d],"history");
        wake|=prior.offset!=XYZ{} || r.offset!=XYZ{};
        if (prior.offset!=XYZ{}) dirty.insert(r.field);
      }
      if (moved && !r.contextual) dirty.insert(r.field);
    }
    require(b.pending==wake,name(id)+" wake");
  }
  for (auto &[key,p]:after.fields) require(p.dirty==(all || dirty.count(key)),key+" gather");
}

void check_edit(const State &old,const State &s) {
  require(old.tick==s.tick,"edit consumed tick");
  auto origin=[&](auto &&visit,const Id &id)->XYZ {
    if (old.bodies.count(id)) return old.bodies.at(id).xyz;
    XYZ x{};
    if (old.saved.count(id) || (!s.bodies.count(id) && !id.path.empty())) {
      x=visit(visit,above(id));
      if (old.saved.count(id)) for (int d=0;d<3;++d) x[d]+=old.saved.at(id)[d];
    } else {
      // Independent check from nested body masses. Subtract each live
      // descendant from its nearest live ancestor to avoid double credit.
      std::map<Id,Count> shares;
      Count covered=0;
      for (auto &[part,b]:old.bodies) {
        if (part.entry!=id.entry || part.path.size()<=id.path.size() ||
            !std::equal(id.path.begin(),id.path.end(),part.path.begin())) continue;
        auto m=b.rows.front().denominator;
        shares[part]=m;
        auto p=above(part);
        while (!(p==id) && !shares.count(p)) p=above(p);
        if (p==id) covered+=m;
        else shares.at(p)-=m;
      }
      Count total=s.bodies.count(id) ? s.bodies.at(id).rows.front().denominator : covered;
      require(total && total>=covered,"donor cover");
      if (total>covered) {
        auto p=above(id);
        while (!old.bodies.count(p)) p=above(p);
        shares[p]=total-covered;
      }
      for (auto &[part,m]:shares)
        for (int d=0;d<3;++d) x[d]+=m*old.bodies.at(part).xyz[d];
      for (auto &v:x) v/=total;
    }
    return x;
  };
  // A hidden child retains its local edge only while the occurrence
  // still has a live cover. The root itself need not be exposed.
  auto retained=[&](Count entry) {
    auto first=s.bodies.lower_bound({entry,{}});
    return first!=s.bodies.end() && first->first.entry==entry;
  };
  for (auto &[id,x]:s.saved) require(retained(id.entry),"retired dormant edge");
  for (auto &[id,x]:old.saved) if (retained(id.entry) && !s.bodies.count(id))
    require(s.saved.count(id) && s.saved.at(id)==x,"lost dormant edge "+name(id));
  for (auto &[id,b]:s.bodies) {
    require(!s.saved.count(id),"active dormant edge");
    if (old.bodies.count(id)) {
      require(s.bodies_claimed.at(id)==old.bodies_claimed.at(id) &&
              (!old.bodies.at(id).pending || b.pending),"claim or pending lost");
    } else require(b.pending,"new receiver asleep");
    auto first=old.bodies.lower_bound({id.entry,{}});
    bool newEntry=id.path.empty() && (first==old.bodies.end() || first->first.entry!=id.entry);
    if (!newEntry && (!fit || old.bodies.count(id))) require(b.xyz==origin(origin,id),name(id)+" edit origin");
    for (auto &row:b.rows) if (row.self) {
      XYZ expected{};
      if (old.fields.count(row.field) && old.fields.at(row.field).ordered==s.fields.at(row.field).ordered)
        for (auto &prior:old.bodies.at(id).rows) if (prior.self) expected=prior.offset;
      require(row.offset==expected,"edit history");
    }
  }
  for (auto &[id,b]:old.bodies) if (!id.path.empty() && retained(id.entry) && !s.bodies.count(id)) {
    require(s.saved.count(id),"missing folded edge "+name(id));
    auto base=origin(origin,above(id));
    for (int d=0;d<3;++d) require(b.xyz[d]-base[d]==s.saved.at(id)[d],"folded edge");
  }
  for (auto &[key,p]:s.fields) {
    bool same=old.fields.count(key);
    if (same) require(old.fields_claimed.at(key)==s.fields_claimed.at(key),"field claim");
    require(p.dirty==(!same || old.fields.at(key).ordered!=p.ordered),"edit invalidation");
  }
}

// Detached controls use the same edit checker. Never restore offsets
// to a released lane, even when an obsolete offset has value zero.
void check_group_edit(const Plan &plan,const State &old,const State &s) {
  auto reject=[&](const Id &id) {
    State stale=s;
    stale.saved[id]={};
    try { check_edit(old,stale); }
    catch (const std::runtime_error &e) {
      if (std::string(e.what())!="retired dormant edge") throw;
      std::cout<<"negative retired offset rejected "<<name(id)<<'\n';
      return;
    }
    throw std::runtime_error("accepted retired offset");
  };
  for (auto &[id,b]:old.bodies)
    if (!id.path.empty() && !plan.lanes.count(id.entry)) { reject(id); return; }
  for (auto &[id,x]:old.saved)
    if (!plan.lanes.count(id.entry)) { reject(id); return; }
}

template<class F> void measure_phase(std::string stage,F fn) {
  auto a=events();
  double ms=milliseconds(fn);
  auto b=events();
  std::cout<<"phase "<<stage<<" ms="<<ms<<" compile="<<b.compile-a.compile
           <<" compile_us="<<b.compile_us-a.compile_us<<" launch="<<b.launch-a.launch
           <<" sync="<<b.sync-a.sync<<" up="<<b.up-a.up<<" down="<<b.down-a.down<<'\n';
}

void display(const State &s,const Plan &plan) {
  std::cout<<"state tick="<<s.tick<<" generation="<<s.generation;
  for (auto &use:plan.input.bundle.selections)
    std::cout<<' '<<use.entry<<(use.exposure==warm::Exposure::Aggregate ? "=fold" : "=parts");
  std::cout<<'\n';
  auto show=[](XYZ x){std::cout<<x[0]<<','<<x[1]<<','<<x[2];};
  for (auto &[id,b]:s.bodies) {
    std::cout<<"pose "<<name(id)<<' '; show(b.xyz); std::cout<<'\n';
  }
  for (auto &[key,p]:s.fields) {
    std::cout<<"point "<<key<<" mass="<<p.mass<<" centre="; show(p.xyz);
    for (auto &[id,o,w]:p.ordered) std::cout<<' '<<name(id)<<':'<<o<<'x'<<w;
    std::cout<<'\n';
  }
}

Paths parse(std::istringstream &line) {
  Paths paths;
  for (std::string token;line>>token;) {
    warm::OccurrencePath path;
    if (token!=".") {
      std::replace(token.begin(),token.end(),'/',' ');
      std::istringstream parts(token);
      for (unsigned n;parts>>n;) path.push_back(n);
      require(parts.eof() && !path.empty(),"path");
    }
    paths.push_back(path);
  }
  return paths;
}

bool unchanged(const Plan &plan,const Action &action) {
  auto it=plan.parts.find(action.entry);
  if (it==plan.parts.end()) return false;
  auto &use=it->second->own.bundle.selections.front();
  if (action.paths.empty()) return use.exposure==warm::Exposure::Aggregate;
  if (use.exposure!=warm::Exposure::Parts || action.paths.size()!=use.parts.size()) return false;
  for (std::size_t j=0;j<use.parts.size();++j)
    if (action.paths[j]!=use.parts[j].path) return false;
  return true;
}

void select(Input &in,Count entry,const Paths &paths) {
  for (auto &use:in.bundle.selections) if (use.entry==entry) {
    use.exposure=paths.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
    use.parts.clear();
    for (auto &p:paths) use.parts.push_back({entry,p});
    return;
  }
  throw std::runtime_error("unknown occurrence");
}

// Re-key only the validated declaration tree. Tools and geometry already
// belong to the pinned bundle. Admission supplies a new root seed.
void admit_group(Input &in,const std::vector<warm::StructuralOccurrence> &rows,Count entry) {
  for (auto row:rows) {
    row.id.entry=entry;
    in.bundle.structural_occurrences.push_back(row);
  }
  in.bundle.selections.push_back({entry,warm::Exposure::Aggregate,{}});
  in.pose[{entry,{}}]={float(entry),1,0};
}

// The second acquired recipe supplies a new root definition. These
// occurrences need an exact assembled publication to survive a save.
void admit(Input &in,const Input &late,Count e,bool related=false) {
  auto &b=in.bundle;
  require(e && b.owner==late.bundle.owner && std::none_of(b.selections.begin(),b.selections.end(),
          [e](auto &use){return use.entry==e;}),"late entry");
  auto &source=late.bundle;
  auto leaf=std::find_if(source.tools.begin(),source.tools.end(),[&](auto &tool){
    return tool.ref.object==source.structural_occurrences.at(0).definition;
  });
  require(leaf!=source.tools.end(),"missing late root");
  auto &t=*leaf;
  for (auto &group:t.member_of)
    require(std::any_of(b.tools.begin(),b.tools.end(),[&](auto &x){return x.ref==group;}),
            "secondary membership revision");
  if (std::none_of(b.tools.begin(),b.tools.end(),[&](auto &x){return x.ref==t.ref;})) {
    b.tools.push_back(t);
    b.geometry.push_back(late.bundle.geometry.at(0));
  }
  auto key=t.ref.object;
  if (related) {
    // Same leaf domain as 11, part of the existing membership group.
    for (auto &row:b.structural_occurrences) if (row.id.entry==11) key=row.definition;
  }
  b.structural_occurrences.push_back({{e,{}},key,0});
  b.selections.push_back({e,warm::Exposure::Aggregate,{}});
  in.pose[{e,{}}]={float(e),1,0};
}
bool retire(Session &live,Input &in,std::vector<Ticket> tickets) {
  if (!composition::validate_releases(tickets,slots,true,[&](Ticket t){return live.current(t);}))
    return false;
  auto &b=in.bundle;
  auto removable=[&](Count e) {
    if (!std::getenv("HCP_DEMAND")) return e>=17;
    return e!=7 && e!=9 && e!=11 && e!=13;
  };
  if (live.plan->index) {
    std::set<Count> gone;
    for (auto h:tickets) {
      auto e=live.plan->occupants.at(h.address);
      require(removable(e),"retire transient");
      gone.insert(e);
      in.pose.erase({e,{}});
    }
    auto prune=[&](auto &v,auto entry){
      v.erase(std::remove_if(v.begin(),v.end(),[&](auto &row){return gone.count(entry(row));}),v.end());
    };
    prune(b.selections,[](auto &row){return row.entry;});
    prune(b.structural_occurrences,[](auto &row){return row.id.entry;});
    return true;
  }
  for (auto h:tickets) {
    Count e=0;
    for (auto &[id,t]:live.plan->lanes) if (t.address==h.address) e=id;
    require(removable(e),"retire transient");
    auto erase=[&](auto &v,auto match){v.erase(std::remove_if(v.begin(),v.end(),match),v.end());};
    erase(b.selections,[&](auto &row){return row.entry==e;});
    erase(b.structural_occurrences,[&](auto &row){return row.id.entry==e;});
    in.pose.erase({e,{}});
  }
  return true;
}

void controls(Study &study,const Trace &trace,int workers,bool all) {
  auto compare_control=[&](const Trace &control,const char *label) {
    require(control.size()==trace.size(),"reference length");
    for (std::size_t j=0;j<trace.size();++j) {
      auto &x=trace[j],&y=control[j];
      std::cout<<"control "<<label<<" frame="<<j<<std::flush;
      coherence::inventory(y,x);
      require(x.tick==y.tick,"reference tick");
      double worst=0,range=0;
      for (auto &[id,b]:x.bodies) {
        auto &other=y.bodies.at(id);
        require(b.pending==other.pending,"reference pending "+name(id));
        for (auto &[other_id,p]:x.bodies) for (int d=0;d<3;++d) {
          double dx=double(b.xyz[d])-p.xyz[d],dy=double(other.xyz[d])-y.bodies.at(other_id).xyz[d];
          range=std::max(range,std::abs(dx));
          worst=std::max(worst,std::abs(dx-dy));
        }
      }
      std::cout<<" max_relative_error="<<worst<<" extent="<<range<<std::endl;
    }
  };
  compare_control(direct_live(study,workers,all,false),"live");
  compare_control(reference(study.input,{workers,all,{}},&study),"prepared");
}

// Apply only to a detached copy of the acquired fixture. Never write
// the modified definitions to Warm or to a checkpoint.
void weight_case(Input &start,std::string variant) {
  auto &b=start.bundle;
  const bool uniform=variant=="20" || variant=="21" || variant=="42" || variant=="43" || variant=="129" || variant=="40000";
  const bool boundary=variant=="255" || variant=="256";
  const bool split=variant=="524287" || variant=="524288" || variant=="524289";
  require(uniform || boundary || split || variant=="511" || variant=="512" || variant=="1","weight case");
  const std::array<Count,7> a{123,43,40,19,24,83,59},b512{123,43,40,20,23,83,60};
  const std::array<Count,7> low{255,85,85,42,43,170,127},high{256,86,85,43,43,171,128};
  int matched=0;
  for (auto &t:b.tools) {
    if (uniform && t.mass) {
      Count scale=std::stoi(variant);
      require(*t.mass<=std::numeric_limits<Count>::max()/scale,"fixture scale");
      *t.mass*=scale;
    }
    for (unsigned j=0;j<a.size();++j)
      if (t.ref.object==letter_fixture::object(letter_fixture::floor_address(3000+j))) {
        ++matched;
        if (split) {
          // 512 copies of the 511 vector and 513 of the 512 vector
          // give 2^19. Exchange one copy to test either neighbor.
          int delta=std::stoi(variant)-(1<<19);
          t.mass=(512-delta)*a[j]+(513+delta)*b512[j];
        }
        if (boundary) t.mass=(variant=="255" ? low : high)[j];
        if (variant=="511" || variant=="512") t.mass=(variant=="511" ? a : b512)[j];
      }
  }
  require(matched==7,"weight fixture pins");
  for (auto &t:b.tools) for (auto &edge:t.parents) {
    auto target=std::find_if(b.tools.begin(),b.tools.end(),[&](auto &q){return q.ref==edge.target;});
    require(target!=b.tools.end() && target->mass,"weight target");
    edge.contribution=*target->mass;
    if (edge.stored_mass) edge.stored_mass=target->mass;
  }
  warm::validate(b);
}

#include "cover_range_audit.inc"
#include "shared_field.inc"
#include "continuity.inc"

// Reject malformed operator input before any part of a batch can be
// applied. The regression driver also has deliberate faults and probes.
bool allowed(const Plan &p,const std::string &command,bool writable,bool quiet) {
  std::istringstream in(command);
  std::string op,token;
  in>>op;
  if (op=="tick" || op=="observe" || op=="quit" || (op=="checkpoint" && writable))
    return !(in>>token);
  auto group=[&](Count e) {
    return p.lanes.count(e) && p.index && p.index->records.at(e).size()>1;
  };
  if (op=="branch" && quiet && branch_enabled()) {
    Count entry;
    std::string id;
    if (!(in>>id) || in>>token) return false;
    std::istringstream number(id);
    return number>>entry && entry && std::to_string(entry)==id && !p.lanes.count(entry) &&
           p.lanes.size()<std::size_t(slots);
  }
  if (op=="group" && quiet) {
    Count source,entry;
    std::string a,b;
    if (!(in>>a>>b) || in>>token) return false;
    std::istringstream ids(a+" "+b);
    return ids>>source>>entry && std::to_string(source)==a && std::to_string(entry)==b &&
           group(source) && entry && !p.lanes.count(entry) && p.lanes.size()<std::size_t(slots);
  }
  if (op!="add" && op!="related" && op!="drop" && op!="select") return false;
  std::set<Count> entries;
  while (in>>token) {
    Count e;
    std::istringstream number(token);
    if (!(number>>e) || !e || std::to_string(e)!=token || !entries.insert(e).second) return false;
    if (op=="select") {
      if (quiet ? !group(e) : (e!=7 && e!=9)) return false;
      auto proposed=p.input;
      std::ostringstream text;
      std::set<std::string> choices{"."};
      for (auto &row:proposed.bundle.structural_occurrences)
        if (row.id.entry==e && !row.id.path.empty())
          choices.insert(name(row.id).substr(std::to_string(e).size()+1));
      while (in>>token) {
        if (!choices.count(token)) return false;
        text<<token<<' ';
      }
      std::istringstream paths(text.str());
      try {
        select(proposed,e,parse(paths));
        warm::validate(proposed.bundle);
        Shape check(proposed);
      } catch (const warm::Error &) { return false; }
        catch (const Uncovered &) { return false; }
      return true;
    }
    if (op=="drop") {
      if (!p.lanes.count(e) || e==7 || e==9 || e==11 || e==13) return false;
    } else if (p.lanes.count(e) || p.lanes.size()+entries.size()>std::size_t(slots)) return false;
  }
  return !entries.empty();
}
int drive(int argc,char **argv) {
  require(argc==8 || argc==9,"workers exchange backend policy save/restore/joined path schedule [next V5]");
  int workers=std::stoi(argv[1]);
  std::string mode=argv[3],policy=argv[4],phase=argv[5],path=argv[6],schedule=argv[7];
  cuda=mode=="cuda";
  direct=mode=="direct";
  bool demand=std::getenv("HCP_DEMAND");
  auto experiment=std::getenv("HCP_CONTINUITY");
  bool interactive=std::getenv("HCP_STUDY");
  require(demand || !(experiment || interactive),"study needs public fixture");
  Continuity continuity(experiment ? experiment : "v5");
  bool shared=std::getenv("HCP_SHARED_FIELD"),joined=phase=="joined";
  bool all=policy=="all",restore=phase=="restore" || joined,thin=schedule=="thin",control=schedule=="control";
  require((workers==1 || workers==2) && (direct || cuda || mode=="bulk") &&
          (all || policy=="selective") && (restore || phase=="save") &&
          (thin || control || schedule=="full"),"exchange arguments");
  require(!demand || (!shared && !joined && (restore || argc==8)),"on-demand phase");
  require((!joined && argc==8) || ((shared || demand) && restore && schedule=="full" &&
          (argc==8 || path!=argv[8])),"shared restart arguments");
  std::cout<<std::setprecision(9)<<"exchange "<<mode<<" workers="<<workers<<" "<<policy<<" "<<phase<<'\n';
  std::shared_ptr<void> lease,late_lease;
  configure();
  std::cout<<"frontier="<<frontier<<" slots="<<slots<<'\n';
  Input pin,start;
  require(!(shared || demand) || (frontier && schedule=="full" && !std::getenv("HCP_NESTED_START") &&
          !std::getenv("HCP_RESPONSE_CASE")),"shared fixture mode");
  fit=std::getenv("HCP_SPAN");
  auto quiet=std::getenv("HCP_QUIET_ROSTER");
  auto automatic=std::getenv("HCP_AUTO_WALKS");
  require(!fit || (demand && stableRows && !parallelFinish && (slots==6 || (quiet && automatic)) &&
                   std::getenv("HCP_WIDE_ROWS")
                   && !experiment),"span comparison requires ordinary V5, wide stable or local layout");
  if (quiet) {
    auto child=std::getenv("HCP_SPAN_CHILD"),first=std::getenv("HCP_SPAN_FIRST");
    require(std::string(quiet)=="observe" && fit && interactive &&
            !std::getenv("HCP_SPAN_RETAIN") && !std::getenv("HCP_SPAN_REPLACE") &&
            !std::getenv("HCP_CENTRE_STUDY") && !std::getenv("HCP_SPAN_PROBES") &&
            !std::getenv("HCP_RIGID_CONTROL") &&
            (restore ? !child && !first : child && std::string(child)=="changed" &&
                                           first && std::string(first)=="9"),
            "expected default quiet roster start or ordinary restore");
  }
  require(!automatic || (quiet && std::string(automatic)=="1" && !std::getenv("HCP_FIVE_WALKS")),
          "automatic walks require the quiet comparison without a manual override");
  RosterCache cache;
  if (demand && restore) measure_phase("restore",[&]{start=restore_roster(path,cache);});
  else {
    measure_phase("acquire",[&]{pin=acquire_live(joined ? Publication::Joined : Publication::Base,lease);});
    if (restore) measure_phase("restore",[&]{start=restore_live(pin,path);});
    else start=pin;
    if (demand) cache={pin.bundle,lease};
  }
  if (quiet) {
    measure_phase("capacity",[&]{
      auto requested=declarations(start.bundle);
      if (automatic) {
        auto count=authorized_walks(requested);
        require(count && count<=maxWalks,"authorized roots exceed comparison audit storage");
        pinLimit=int(count);
      } else {
        // A fixed control needs room only for the current frame.
        std::set<warm::ObjectKey> roots;
        for (auto &[id,ref]:requested) if (id.path.empty()) roots.insert(ref.object);
        require(roots.size()<=std::size_t(pinLimit),"definition budget: required="+
                std::to_string(roots.size())+" available="+std::to_string(pinLimit));
      }
    });
  }
  queueAudit=frontier ? pinLimit*(slots+1) : 0;
  if (quiet)
    std::cout<<"walk_slots="<<pinLimit<<" queue_bytes="<<sizeof(int)*(queueAudit+1)
             <<" queue_audit_bytes="<<sizeof(float)*queueAudit<<'\n';
  // First-tick claim controls use the base exposure and real response
  // rows. Assign positions by identity before varying lane order.
  int traceWords=0;
  if (auto test=std::getenv("HCP_SPAN_CHILD")) {
    std::string transition=test;
    bool moves=transition=="moves";
    const std::map<std::string,float> blockers{
      {"second",.75f},{"lower",.75f-0x1p-23f},{"upper",.75f+0x1p-23f},
      {"middle",.8125f},{"touch",.875f}};
    auto blocker=blockers.find(transition);
    bool replay=transition=="changed" || transition=="adjacent";
    if (blocker!=blockers.end() || replay) traceWords=blockerWords;
    if (transition=="alternate") traceWords=passWords;
    bool nearby=transition=="nearby";
    require(fit && !restore && (!interactive || quiet) && (moves || transition=="holds" || traceWords || nearby),
            "expected a fresh span child control");
    if (replay) {
      float x=transition=="changed" ? .5f : .5f+0x1p-23f;
      start.pose={{{7,{}},{0,0,0}},{{7,{0}},{.875f,0,0}},{{7,{0,1}},{-23.375f,0,0}},
                  {{9,{}},{7.5f,0,0}},{{11,{}},{-30.125f,0,0}},{{13,{}},{x,0,0}}};
      if (auto order=std::getenv("HCP_SPAN_FIRST")) {
        std::string first=order;
        require(first=="7" || first=="9" || first=="11","expected first entry 7, 9 or 11");
        auto &uses=start.bundle.selections;
        auto it=std::find_if(uses.begin(),uses.end(),[&](auto &use){return std::to_string(use.entry)==first;});
        require(it!=uses.end(),"missing first entry");
        std::rotate(uses.begin(),it,it+1);
      }
    } else if (blocker!=blockers.end())
      start.pose={{{7,{}},{0,0,0}},{{7,{0}},{1.125f,0,0}},{{7,{0,1}},{-14.625f,0,0}},
                  {{9,{}},{6.5f,0,0}},{{11,{}},{-30.875f,0,0}},{{13,{}},{blocker->second,0,0}}};
    else if (traceWords || nearby)
      start.pose={{{7,{}},{0,0,0}},{{7,{0}},{1,0,0}},{{7,{0,1}},{-19,0,0}},
                  {{9,{}},{7,0,0}},{{11,{}},{nearby ? -30.25f : -30.5f,0,0}},{{13,{}},{80,0,0}}};
    else start.pose={{{7,{}},{0,0,0}},{{7,{0}},{2,0,0}},{{7,{0,1}},{16,0,0}},
                {{9,{}},{moves ? 3.f : 2.5f,0,0}},{{11,{}},{moves ? -33.5f : -25.5f,0,0}},
                {{13,{}},{1,0,0}}};
  }
  if (auto option=std::getenv("HCP_CENTRE_STUDY")) {
    auto child=std::getenv("HCP_SPAN_CHILD");
    require(std::string(option)=="observe" && child &&
            (std::string(child)=="changed" || std::string(child)=="adjacent"),
            "centre observation requires a fresh six-body replay");
    studyCentre=true;
  }
  // Native admission fixture. The extra nested entries are part of the
  // initial recipe, never a late leaf admission or a V5 publication.
  bool nested=std::getenv("HCP_NESTED_START")!=nullptr;
  if (nested) {
    require(!restore && !control && slots>=7,"nested start");
    for (int j=4;j<slots;++j) {
      Count e=13+j;
      for (auto row:pin.bundle.structural_occurrences) if (row.id.entry==7) {
        row.id.entry=e;
        start.bundle.structural_occurrences.push_back(row);
      }
      start.bundle.selections.push_back({e,warm::Exposure::Aggregate,{}});
      start.pose[{e,{}}]={float(e),0,0};
    }
  }
  auto weights=std::getenv("HCP_RESPONSE_CASE");
  if (weights) {
    require(!restore && !control && (slots==6 || (nested && std::string(weights)=="40000")),"weight fixture");
    weight_case(start,weights);
  }
  bool recipeWide=std::any_of(start.bundle.tools.begin(),start.bundle.tools.end(),
                              [](const auto &t){return t.mass && *t.mass>255;});
  wide=frontier && (std::getenv("HCP_WIDE_ROWS") || recipeWide);
  bool restart=false;
  std::cout<<"recipe_wide="<<recipeWide<<" configured_wide="<<wide<<'\n';
  weightsBase=limit;
  if (wide) limit+=totals-rows;
  momentBase=diagnostic+3*F+limit+queueAudit;
  if (quiet)
    std::cout<<"capacity rows="<<totals-rows<<" row_bytes="<<2*sizeof(int)*(totals-rows)
             <<" fields="<<F<<'\n';
  std::cout<<"weight_column="<<(limit-weightsBase)*sizeof(int)<<'\n';
  Study study;
  study.input=start;
  Trace trace;
  profiling=true;
  {
    engine::InstanceSettings settings;
    settings.cuda=cuda;
    settings.cpu_threads=workers;
    settings.read_environment=true;
    std::unique_ptr<engine::Runtime> runtime;
    measure_phase("runtime",[&]{runtime=std::make_unique<engine::Runtime>(settings);});
    auto &r=*runtime;
    require(r.on_cuda()==cuda && r.cpu_threads()==workers,"backend mismatch");
    engine::SNodeTreeOwner tree;
    tree.program=&r.program();
    auto root=std::make_unique<SNode>(0,SNodeType::root);
    Cells c(*root);
    measure_phase("tree",[&]{
      tree.node=tree.program->add_snode_tree(std::move(root),false);
      r.synchronize();
    });
    engine::SNodeTreeOwner::Drain drain(tree);
    std::unique_ptr<Session> session;
    measure_phase("common",[&]{session=std::make_unique<Session>(r,c,all,traceWords);});
    auto &live=*session;
    live.restoring=restore;
    live.quietRoster=quiet!=nullptr;
    if (fit && std::getenv("HCP_SPAN_PROBES")) live.span_probes();
    measure_phase("initial",[&]{live.edit(start);});
    if (fit && std::getenv("HCP_RIGID_CONTROL")) {
      require(!restore && !interactive,"standalone translation control");
      auto before=live.capture(live.read(true),true);
      auto code=Placement(r,c).translation();
      for (auto &row:before.bodies.at({7,{}}).rows) if (row.self) {
        int k=live.plan->ranks.at(row.field);
        live.launch(code,{k});
        // Only this test packet has been reduced. Read its candidate
        // before commit, independently of the unchanged active frame.
        auto candidate=live.read(true);
        for (int d=0;d<3;++d) {
          require(candidate.at(4*k+d)==before.fields.at(row.field).xyz[d]+(d==0),
                  "common displacement");
          require(candidate.at(diagnostic+3*k+d)==0,"rigid local change");
        }
        std::cout<<"rigid centre_shift=1 self_change=0"<<std::endl;
        return 0;
      }
      throw std::runtime_error("missing organizer");
    }
    if (restore && (continuity.offsets || continuity.history)) measure_phase("owner_restore",[&]{
      auto fresh=live.capture(live.read(true),true);
      Continuity("v5").check(fresh);
      continuity.apply(path,live,fresh);
    });
    RangeAudit auditRanges;
    State previous;
    std::vector<float> last;
    auto snapshot=[&](bool advance,bool refused,bool final) {
      if (thin && !final) return;
      std::vector<float> data,diagnostics;
      measure_phase("observe",[&]{data=live.read(false);});
      auto view=live.capture(data,false);
      display(view,*live.plan);
      measure_phase("audit",[&]{diagnostics=live.read(true);});
      require(std::equal(data.begin(),data.end(),diagnostics.begin()),"read-only observation");
      auto state=live.capture(diagnostics,true,final || refused ? nullptr : &previous);
      if (fit && !refused && !final) {
        for (auto &[id,b]:state.bodies) {
          auto t=live.plan->cell.at(id);
          if (quiet && !advance && !previous.bodies.empty() && id.path.empty() &&
              live.plan->lanes.at(id.entry).id==state.generation)
            roster_admission(*live.plan,previous,id,live.result(t,6),live.result(t),b.xyz,
                             int(live.placement.at(2+claimWords*t+2)),int(live.placement.at(2+claimWords*t+1)));
          require(b.xyz==live.result(t),"accepted span publication");
          if (advance && b.evaluated) {
            require(b.target==live.result(t,6),"raw span request");
            std::cout<<"carry "<<name(id)<<' ';
            Session::vector(std::cout,b.carry);
            std::cout<<'\n';
          }
        }
      }
      if (shared || (demand && !interactive) || quiet) check_shared(live.plan->input.bundle,state);
      if (localEdit && std::getenv("HCP_RANGE_AUDIT")) auditRanges.observe(*live.plan,diagnostics);
      if (!last.empty()) {
        if (refused || final) {
          // The audit includes pending bits, local history, queue lengths
          // and every queue entry. Ownership and clocks live on the host.
          require(last.size()==diagnostics.size() &&
                  std::memcmp(last.data(),diagnostics.data(),last.size()*sizeof(float))==0,
                  "refusal or observation wrote state");
          if ((traceWords || quiet) && refused) {
            require(previous.tick==state.tick && previous.generation==state.generation &&
                    previous.bodies_claimed==state.bodies_claimed &&
                    previous.fields_claimed==state.fields_claimed,"refusal changed ownership");
            int queued=0;
            for (int j=0;j<pinLimit;++j) queued+=int(diagnostics.at(diagnostic+3*F+limit+j));
            std::cout<<"preserved tick="<<state.tick<<" generation="<<state.generation
                     <<" bodies="<<state.bodies_claimed.size()<<" fields="<<state.fields_claimed.size()
                     <<" queued="<<queued<<" audit_bytes="<<diagnostics.size()*sizeof(float)<<'\n';
          }
        } else if (advance) {
          check_tick(previous,state,all);
          if (frontier) live.report_work(previous,state,diagnostics);
        }
        else {
          check_edit(previous,state);
          if (quiet) check_group_edit(*live.plan,previous,state);
        }
      } else if (!thin) {
        continuity.check(state);
        require(!state.tick && state.bodies.size()==start.pose.size(),"fresh operating frame");
        for (auto &[id,b]:state.bodies) {
          require(b.xyz==start.pose.at(id) && b.pending,"admission pose or first use");
        }
      }
      if (weights && !nested) std::cout<<"response9="<<state.bodies.at({9,{}}).divisor<<'\n';
      if (quiet && !final && !refused) {
        check_shared(live.plan->input.bundle,state,3007);
        roster_frame(*live.plan,state,previous,advance,live.notices,diagnostics,live.pins,live.launched);
      }
      if (live.tick && (!interactive || quiet)) {
        auto &isolated=state.bodies.at({13,{}});
        require(!isolated.pending && (!advance || isolated.evaluated==(live.tick==1 || all)),"unrelated wake");
      }
      int evaluated=0,pending=0,dirty=0;
      for (auto &[id,b]:state.bodies) {
        evaluated+=b.evaluated;
        pending+=b.pending;
        std::cout<<"audit "<<name(id)<<" claim="<<state.bodies_claimed.at(id)
                 <<" evaluated="<<b.evaluated<<" pending="<<b.pending;
        for (auto &row:b.rows)
          std::cout<<' '<<row.field<<':'<<(row.self ? "self" : row.contextual ? "context" : "source")
                   <<':'<<row.numerator<<'/'<<row.denominator<<'@'<<row.offset[0];
        std::cout<<'\n';
      }
      for (auto &[key,p]:state.fields) dirty+=p.dirty;
      for (auto &[id,x]:state.saved) std::cout<<"saved "<<name(id)<<' '<<x[0]<<','<<x[1]<<','<<x[2]<<'\n';
      std::cout<<"work tick="<<live.tick<<" evaluated="<<evaluated<<" pending="<<pending
               <<" dirty="<<dirty<<" saved="<<state.saved.size()<<std::endl;
      last=std::move(diagnostics);
      previous=std::move(state);
      if (control && !final) trace.push_back(previous);
    };
    snapshot(false,false,false);
    std::optional<Input> late;
    std::optional<Ticket> released;
    unsigned saves=0;
    std::cout<<"ready"<<std::endl;
    for (std::string command;std::getline(std::cin,command);) {
      std::istringstream line(command);
      std::string op;
      if (!(line>>op)) continue;
      if (interactive && !allowed(*live.plan,command,(!restore || argc==9) && std::getenv("HCP_ROSTER_WRITER"),live.quietRoster)) {
        std::cout<<"refused command or capacity, state unchanged"<<std::endl;
        continue;
      }
      if (op=="quit") break;
      if (studyCentre) require(op=="tick" || op=="observe","centre observation commands");
      if (op=="observe") { snapshot(false,true,false); continue; }
      std::cout<<"request "<<command<<std::endl;
      auto begin=Timer::now();
      bool advance=op=="tick",refused=false;
      Action action;
      action.label=op;
      action.tick=advance;
      if (demand && (op=="checkpoint" || op=="stale-source")) {
        require(!restore || argc==9,"missing new checkpoint prefix");
        auto calls=events();
        bool stale=op=="stale-source",refused=false;
        auto &input=live.plan->input;
        auto output=(restore ? std::string(argv[8]) : path)+"."+std::to_string(saves+1)+".v5";
        require(!std::filesystem::exists(output),"checkpoint already exists");
        try {
          measure_phase("resolve",[&]{cache.resolve(declarations(input.bundle),stale);});
        } catch (const warm::Stale &e) {
          if (!stale || std::string(e.what())!="publication head differs from requested revision") throw;
          refused=true;
        }
        require(refused==stale,"source revision refusal");
        if (!refused) {
          measure_phase("save",[&]{save_live(input,cache.recipe,previous,output);});
          if (continuity.offsets || continuity.history)
            measure_phase("owner_save",[&]{continuity.save(output,previous);});
          if (interactive) std::cout<<"saved checkpoint "<<output<<'\n';
          ++saves;
        }
        auto now=events();
        require(now.compile==calls.compile && now.launch==calls.launch && now.sync==calls.sync &&
                now.up==calls.up && now.down==calls.down && previous.tick==live.tick &&
                previous.generation==live.plan->generation && previous.bodies_claimed==live.plan->claims &&
                previous.fields_claimed==live.plan->packets,"checkpoint changed live state");
        snapshot(false,true,false);
        std::cout<<"checkpoint saves="<<saves<<" refused="<<refused<<std::endl;
        continue;
      }
      if (fit && !interactive && op=="zero-self") {
        // Detached diagnostic command. Replace only the specified
        // organizer's pending displacement before the next walk.
        Count entry;
        require(bool(line>>entry),"zero-self entry");
        bool found=false;
        for (auto &row:previous.bodies.at({entry,{}}).rows) if (row.self) {
          std::vector<int> packet{N+live.plan->ranks.at(row.field),0,0,0};
          auto code=InstallState(live.r,live.c).compile();
          live.transport(code,packet,true,1);
          std::cout<<"removed self="<<row.offset[0]<<" weight="<<row.numerator
                   <<" divisor="<<previous.bodies.at({entry,{}}).divisor<<'\n';
          found=true;
        }
        require(found,"missing self");
        last=live.read(true);
        previous=live.capture(last,true);
        continue;
      }
      if (advance || (fit && op=="confined")) {
        try {
          measure_phase("tick",[&]{live.advance(!advance);});
          advance=true;
        } catch (const Session::Blocked &) {
          snapshot(false,true,false);
          std::cout<<"refused tick="<<live.tick<<std::endl;
          continue;
        }
        if (frontier) std::cout<<"publish_ms="<<live.publish_ms<<'\n';
      }
      else {
        bool pressure=op=="select" && nested && std::getenv("HCP_PRESSURE");
        bool selection=op=="select" || op=="invalid" || op=="exhaust";
        if (selection) {
          require(bool(line>>action.entry),"entry");
          action.paths=parse(line);
          if (op=="invalid") action.expected=Outcome::Incomplete;
        }
        bool same=sharedHost && !verifyPatch && op=="select" && unchanged(*live.plan,action);
        Input candidate;
        auto copy=milliseconds([&]{if (!same && !(localEdit && selection)) candidate=live.plan->input;});
        std::cout<<"copy_ms="<<copy<<'\n';
        if (same) {
          // Advance just the request stamp so the last tick's witnesses
          // cannot masquerade as new evaluations. Leave pending work live.
          ++live.plan->generation;
          std::cout<<"unchanged\n";
        } else if (selection) {
          if (!localEdit) select(candidate,action.entry,action.paths);
        } else {
          require(!control,"roster outside paired control");
          if (op=="group" && quiet) {
            Count source,entry;
            require(bool(line>>source>>entry),"group source and entry");
            admit_group(candidate,live.plan->index->records.at(source),entry);
          } else if (op=="branch" && quiet && branch_enabled()) {
            Count entry;
            require(bool(line>>entry),"branch entry");
            measure_phase("catalogue",[&]{
              admit_group(candidate,branch_tree(declarations(candidate.bundle),entry),entry);
            });
          } else if (op=="add" || op=="related" || op=="mix" || op=="budget") {
            if (!late) measure_phase("late",[&]{late=acquire_live(Publication::Late,late_lease);});
            for (Count e;line>>e;) admit(candidate,*late,e,op=="related" || (op=="mix" && e%2));
          } else if (op=="drop" || op=="stale" || op=="duplicate") {
            std::vector<Ticket> batch;
            if (op=="stale") {
              auto h=released.value();
              bool reused=false;
              for (auto &[entry,t]:live.plan->lanes)
                reused|=h.address==t.address && h.pin==t.pin && h.id!=t.id;
              require(reused,"expected same-address reuse");
              std::cout<<"stale address="<<h.address<<" generation="<<h.id<<'\n';
              batch.push_back(h);
            }
            else for (Count e;line>>e;) batch.push_back(live.plan->lanes.at(e));
            require(!batch.empty(),"empty retirement");
            auto lastTicket=batch.back();
            auto removal=milliseconds([&]{refused=!retire(live,candidate,std::move(batch));});
            std::cout<<"retire_ms="<<removal<<'\n';
            if (!refused) released=lastTicket;
          } else throw std::runtime_error("unknown command");
        }
        auto dispatch=[&]{
          std::array<std::pair<int,int>,maxWalks> counts{};
          for (std::size_t j=0;j<live.pins.size();++j)
            counts.at(j)={live.pins[j].live,live.pins[j].proposed};
          return counts;
        };
        auto before=events();
        auto cached=live.pins.size();
        auto counts=frontier ? dispatch() : decltype(dispatch()){};
        std::optional<std::mt19937> directions;
        if (quiet) directions=live.random;
        try {
          if (!refused && !same) measure_phase("edit",[&]{
            if (localEdit && selection) live.expose(action);
            else if (op=="add" && frontier && !wide) {
              auto calls=events();
              auto generation=live.plan->generation;
              std::vector<std::pair<int,int>> dispatch;
              for (auto &p:live.pins) dispatch.emplace_back(p.live,p.proposed);
              try {
                live.edit(std::move(candidate));
              } catch (const WidthChange &change) {
                require(!control && !restore && !thin && !nested && !weights &&
                        live.plan->lanes.size()==start.bundle.selections.size(),
                        "width change requires a saveable full study");
                auto after=events();
                require(after.compile==calls.compile && after.launch==calls.launch &&
                        after.up==calls.up && after.down==calls.down && after.sync==calls.sync &&
                        live.pins.size()==dispatch.size(),"width refusal dispatched");
                for (std::size_t j=0;j<dispatch.size();++j)
                  require(dispatch[j]==std::make_pair(live.pins[j].live,live.pins[j].proposed),
                          "width refusal changed dispatch");
                require(live.tick==previous.tick && live.plan->generation==generation &&
                        live.plan->claims==previous.bodies_claimed &&
                        live.plan->packets==previous.fields_claimed,"width refusal changed claims");
                std::cout<<"width request contribution="<<change.contribution
                         <<" bits=8 pins="<<live.pins.size()<<" tick="<<live.tick<<'\n';
                refused=restart=true;
              }
            } else live.edit(std::move(candidate),selection);
            if (quiet && released) require(!live.current(*released),"released ticket still current");
          });
        } catch (const StudyBudget &limitReached) {
          if (!interactive) throw;
          auto after=events();
          require(after.compile==before.compile && after.launch==before.launch &&
                  after.sync==before.sync && after.up==before.up && after.down==before.down &&
                  live.pins.size()==cached && dispatch()==counts,"budget refusal changed dispatch");
          if (directions) {
            require(*directions==live.random,"budget refusal consumed placement direction");
            std::cout<<"placement direction unchanged\n";
          }
          std::cout<<"budget cached="<<cached<<" live/proposed=";
          for (std::size_t j=0;j<cached;++j)
            std::cout<<(j ? "," : "")<<counts[j].first<<'/'<<counts[j].second;
          std::cout<<" saves="<<saves<<" compile=0 launch=0 sync=0 up=0 down=0 request_ms="
                   <<std::chrono::duration<double,std::milli>(Timer::now()-begin).count()<<'\n';
          snapshot(false,true,false);
          std::cout<<"refused "<<limitReached.what()<<std::endl;
          continue;
        } catch (const Session::Blocked &) {
          snapshot(false,true,false);
          std::cout<<"refused edit tick="<<live.tick<<std::endl;
          continue;
        } catch (const warm::Error &) {
          require(op=="invalid","unexpected Warm refusal");
          refused=true;
        } catch (const Uncovered &) {
          require(op=="invalid","unexpected incomplete cover");
          refused=true;
        } catch (const Full &) {
          require(op=="budget" || op=="exhaust" || pressure,"unexpected capacity refusal");
          std::cout<<"capacity refused\n";
          refused=true;
        }
        if (!pressure) require(refused==(restart || op=="invalid" || op=="stale" || op=="duplicate" || op=="budget" || op=="exhaust"),"edit outcome");
      }
      if (!advance)
        std::cout<<"request_ms="<<std::chrono::duration<double,std::milli>(Timer::now()-begin).count()
                 <<" refused="<<refused<<'\n';
      if (control) study.actions.push_back(action);
      snapshot(advance,refused,false);
      if (restart) break;
    }
    snapshot(false,false,true);
    if (demand) require(!restart,"use the width recovery control for narrow admission");
    else if (!shared)
      require(live.plan->lanes.size()==start.bundle.selections.size(),"remove transient entries before save");
    if (!demand && (!restore || argc==9) && !nested && !weights) {
      bool active=shared && live.plan->lanes.count(17);
      std::shared_ptr<void> guard;
      Input other;
      if (shared && active!=joined)
        measure_phase("catalogue",[&]{other=acquire_live(active ? Publication::Joined : Publication::Base,guard);});
      auto &recipe=shared && active!=joined ? other.bundle : pin.bundle;
      measure_phase("save",[&]{save_live(live.plan->input,recipe,previous,restore ? argv[8] : path);});
    }
    std::cout<<"completed tick="<<live.tick<<" pins="<<live.pins.size()
             <<" cell="<<tree.node->root()->cell_size_bytes<<std::endl;
    sample(r,"end");
    if (control) {
      audit=true;
      measure_copy(live.plan->input,"input");
      measure_copy(live.plan->shape,"shape");
      measure_copy(live.plan->words,"words");
      measure_copy(live.plan->cell,"cells");
      measure_copy(live.plan->ranks,"ranks");
      measure_copy(live.plan->claims,"claims");
      measure_copy(live.plan->packets,"packets");
      measure_copy(live.plan->lanes,"lanes");
      audit=false;
    }
  }
  profiling=false;
  if (control) controls(study,trace,workers,all);
  // Only signal retry after the V5 writer succeeded and the live
  // runtime has drained. The harness owns the unpublished request.
  return restart ? 75 : 0;
}
} // namespace cover
