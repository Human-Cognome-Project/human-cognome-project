// The proposal owns only changed relationships. Roster changes start
// from a fully validated Plan. A selection borrows the committed Plan
// until native publication succeeds. Neither mutates it on exhaustion.
struct Local {
  using Field=comparison::Field;
  using Part=std::shared_ptr<const Fragment>;
  Plan &p;
  const Plan *old;
  Count entry{},generation;
  Part replacement;
  std::map<std::string,int> ranks;
  std::map<std::string,Field> updates;
  std::map<std::string,const Field *> before;
  std::set<std::string> closed;
  std::set<Count> lanes,geometry;
  std::set<Id> wake;
  std::map<Id,std::vector<Reading>> reads;
  std::map<int,std::vector<int>> lists;
  RowBank bank;
  std::map<int,int> writes;
  std::vector<int> changed,headers,packet;
  std::map<int,std::pair<int,int>> donor;
  int scanned{},pieces{},sources{},walked{},visited{},compared{},payload{};
  double copy{},validation{},projection{},merge{},ledger{},patch{};
  bool selecting() const {return old==&p;}
  const Fragment &part(Count e) const {return replacement && e==entry ? *replacement : *p.parts.at(e);}
  static int send(int lane) {return F+lane;}
  static int response(int t) {return F+slots+t;}
  std::vector<int> placement;
  int restored{};
  std::map<int,std::vector<int>> weights;
  void append(int key,int t,Count weight,Count tag) {
    lists[key].push_back(pack(t,weight,tag));
    if (wide) weights[key].push_back(int(weight));
  }
  // Only wide responses need their sum before allocation. Equal
  // credit vectors imply equal low bits. Retain the total for binding.
  std::map<int,int> totalsByKey;
  static int descriptor(RowBank::Range range,std::size_t length,int total) {
    require(range.offset>=0 && range.offset+range.length<=rowMask &&
            length==std::size_t(range.length),"response header");
    // The low part is one-based so even a multiple of 2^19 at
    // offset zero remains active. Wide rows have eight spare bits.
    if (wide) total=1+((total-1)&lowMask);
    require(total<=INT_MAX>>rowBits,"response header sum");
    return range.offset+(total<<rowBits);
  }

  Local(Plan &plan,const Plan *prior):p(plan),old(prior),generation(prior ? prior->generation+1 : 1) {
    if (old) {
      ranks=old->ranks;
      for (auto &f:old->shape.fields) before.emplace(f.key,&f);
    }
  }
  void project(const Action &action) {
    entry=action.entry;
    Input slice;
    // The only mutable Warm property here is one selection in a
    // validated v3 recipe with no focal filters, contacts or sublevels.
    copy=milliseconds([&]{
      slice=Fragment::slice(p.input,p.index->selection.at(entry),p.index.get());
      auto &use=slice.bundle.selections.front();
      use.exposure=action.paths.empty() ? warm::Exposure::Aggregate : warm::Exposure::Parts;
      use.parts.clear();
      for (auto &path:action.paths) use.parts.push_back({entry,path});
    });
    validation=milliseconds([&]{
      std::set<Id> seen;
      for (auto &id:slice.bundle.selections.front().parts)
        if (!p.cell.count(id) || !seen.insert(id).second) throw Uncovered();
    });
    projection=milliseconds([&]{
      replacement=std::make_shared<Fragment>(std::move(slice),p.index->tools);
    });
  }
  // Compare the edited occurrence's contribution and opening condition
  // before walking any other supplier. A folded supplier is still indexed.
  void merge_one() {
    lanes.insert(entry);
    geometry.insert(entry);
    std::map<std::string,std::pair<const Field *,const Field *>> keys;
    auto &prior=*p.parts.at(entry);
    for (auto &f:prior.shape.fields) keys[f.key].first=&f;
    for (auto &f:replacement->shape.fields) keys[f.key].second=&f;
    for (auto &[key,pair]:keys) {
      auto [a,b]=pair;
      ++scanned;
      if (a && b && a->sources==b->sources && a->contextual==b->contextual &&
          prior.open.count(key)==replacement->open.count(key)) continue;
      Plan::Group group;
      if (p.suppliers.count(key)) group=p.suppliers.at(key);
      if (b) group[entry]=b;
      else group.erase(entry);
      bool active=false;
      for (auto &[e,f]:group) active|=f->organizer.has_value() || part(e).open.count(key);
      pieces+=int(group.size());
      if (!active) {
        if (before.count(key)) closed.insert(key);
        continue;
      }
      auto &result=updates[key];
      result.key=key;
      for (auto &[e,f]:group) {
        if (f->organizer) result.organizer=f->organizer;
        result.sources.insert(result.sources.end(),f->sources.begin(),f->sources.end());
        result.contextual.insert(f->contextual.begin(),f->contextual.end());
      }
    }
  }
  void affected() {
    if (selecting()) merge_one();
    else {
      for (auto &[e,h]:p.lanes) {
        lanes.insert(e);
        if (!old || !old->lanes.count(e)) geometry.insert(e);
      }
      for (auto &f:p.shape.fields) updates.emplace(f.key,f);
      for (auto &[key,f]:before) if (!updates.count(key)) closed.insert(key);
    }
    auto notify=[&](const Field &f,bool membership) {
      auto add=[&](const Id &id) {
        wake.insert(id);
        if (membership && p.lanes.count(id.entry)) lanes.insert(id.entry);
      };
      if (f.organizer) add(*f.organizer);
      for (auto &[id,o,w]:f.sources) add(id);
      for (auto &id:f.contextual) add(id);
    };
    for (auto &key:closed) {
      notify(*before.at(key),true);
      lists[ranks.at(key)].clear();
      ranks.erase(key);
    }
    std::set<int> used;
    for (auto &[key,k]:ranks) used.insert(k);
    auto bind=[&](const std::string &key) {
      if (!ranks.count(key)) ranks.emplace(key,free_slot(used,F));
    };
    // Keep the same rank assignment as the full projection, including
    // ordinal fields ordered by their numeric organizer path.
    std::vector<const Field *> fresh;
    for (auto &[key,f]:updates) if (!ranks.count(key)) fresh.push_back(&f);
    check_fields(ranks.size()+fresh.size());
    auto category=[](const Field &f) {
      return f.organizer ? 2 : f.key.find("definition/")==0 ? 0 : f.key.find("ordinal/")==0 ? 1 : 3;
    };
    std::sort(fresh.begin(),fresh.end(),[&](auto a,auto b){
      if (category(*a)!=category(*b)) return category(*a)<category(*b);
      return a->organizer ? *a->organizer<*b->organizer : a->key<b->key;
    });
    for (auto f:fresh) bind(f->key);
    for (auto &[key,f]:updates) {
      auto k=ranks.at(key);
      auto *prev=before.count(key) ? before.at(key) : nullptr;
      bool replace=!prev || prev->sources!=f.sources;
      if (replace) changed.push_back(k);
      if (replace || prev->contextual!=f.contextual) {
        if (prev) notify(*prev,false);
        notify(f,!prev);
      }
      auto &v=lists[k];
      field_mass(f);
      for (auto &[id,o,w]:f.sources) append(k,p.cell.at(id),w,o);
      for (auto &id:f.contextual) v.push_back(p.cell.at(id));
      sources+=int(f.sources.size());
    }
  }

  void disclose(const Id &id,int t) {
    auto &v=placement;
    int begin=donor_end(v);
    std::map<Id,Count> credit;
    auto descend=[&](auto &&visit,Id path,const warm::Tool &tool)->void {
      ++walked;
      if (tool.parents.empty()) {
        while (!old->claims.count(path)) path=above(path);
        add_mass(credit[path],*tool.mass);
      }
      for (auto &edge:tool.parents) {
        auto &tools=*p.index->tools;
        auto it=std::find_if(tools.begin(),tools.end(),[&](auto &q){return q.ref==edge.target;});
        require(it!=tools.end(),"missing pinned donor");
        visit(visit,child(path,edge),*it);
      }
    };
    descend(descend,id,*part(id.entry).shape.branches.at(id));
    Count sum=0;
    for (auto &[path,mass]:credit) {
      add_mass(sum,mass);
      append_donor(v,old->cell.at(path),mass);
    }
    donor[t]={begin,donor_end(v)};
  }
  void relationships() {
    for (auto e:lanes) {
      auto &s=part(e).shape;
      auto &out=lists[send(p.lanes.at(e).address)];
      for (auto &f:s.fields) if (ranks.count(f.key)) {
        for (auto &[id,o,w]:f.sources)
          append(send(p.lanes.at(e).address),p.cell.at(id),w,ranks.at(f.key));
        if (!f.sources.empty()) out.back()+=F<<18;
      }
      for (auto &record:p.index->records.at(e)) {
        ++visited;
        auto &id=record.id;
        int t=p.cell.at(id);
        bool live=s.masses.count(id);
        if (selecting() && e==entry && !old->claims.count(id) && (id.path.empty() || live)) {
          if (old->saved(t)) ++restored;
          else disclose(id,t);
        }
        if (!live) {
          if (selecting() && old->claims.count(id)) lists[response(t)].clear();
          continue;
        }
        if (!old || !old->claims.count(id)) wake.insert(id);
        else if (selecting() && e==entry) {
          int parent=N;
          for (Id a=id;!a.path.empty();) {
            a=above(a);
            if (s.masses.count(a)) { parent=p.cell.at(a); break; }
          }
          if (parent!=old->ancestor(id)) wake.insert(id);
        }
        auto &v=reads[id];
        for (auto row:s.reads.at(id)) {
          auto &key=s.fields.at(row.field).key;
          if (!ranks.count(key)) continue;
          row.field=ranks.at(key);
          v.push_back(row);
        }
        std::stable_sort(v.begin(),v.end(),[](auto a,auto b){return a.field<b.field;});
        if (p.index->records.at(e).size()==1) {
          auto &tool=*s.branches.at(id);
          require(tool.parents.empty() && v.size()==1+tool.member_of.size(),"leaf pattern");
          for (auto &row:v) require(!row.self && !row.contextual && row.weight==*tool.mass,"leaf credit");
        }
        for (auto &row:v) append(response(t),int(row.field),row.weight,
            row.self ? composition::self : row.contextual ? composition::context : composition::source);
        require(!v.empty() && v.size()<=rowMask,"response interval");
        int &first=lists.at(response(t)).front();
        first|=int(v.size())<<lengthShift;
        if (wide) {
          int total=response_total(v);
          first|=((total-1)>>lowBits)<<10;
          totalsByKey.emplace(response(t),total);
        }
      }
    }
  }
  void put(int index,int value) {
    ++compared;
    if ((old ? old->words.at(index) : 0)!=value)
      require(writes.emplace(index,value).second,"duplicate book destination");
  }
  std::map<int,int> gaps;
  bool repacked{};
#include "cover_relocation.inc"
  void release(int begin,int count) {
    if (!count) return;
    auto right=gaps.lower_bound(begin);
    if (right!=gaps.end() && begin+count==right->first) {
      count+=right->second;
      right=gaps.erase(right);
    }
    if (right!=gaps.begin()) {
      auto left=std::prev(right);
      if (left->first+left->second==begin) {
        begin=left->first;
        count+=left->second;
        gaps.erase(left);
      }
    }
    gaps.emplace(begin,count);
  }
  void allocate() {
    // Stage the free intervals, never a copy of unrelated live lists.
    if (selecting()) gaps=p.gaps;
    else gaps.emplace(0,totals-rows);
    payload=selecting() ? p.usedRows : 0;
    for (auto &[k,v]:lists) {
      int n=int(v.size());
      payload+=n;
      if (!selecting() || !p.bank.lists.count(k)) continue;
      auto r=p.bank.lists.at(k);
      payload-=r.length;
      if (n<=r.length) {
        if (n) bank.lists.emplace(k,RowBank::Range{r.offset,n});
        release(r.offset+n,r.length-n);
      } else release(r.offset,r.length);
    }
    if (payload>totals-rows) {
      if (std::getenv("HCP_QUIET_ROSTER")) check_rows(payload);
      std::cout<<"needed="<<payload<<" available="<<totals-rows<<'\n';
      throw Full{};
    }
    for (auto &[k,v]:lists) if (!v.empty() && !bank.lists.count(k)) {
      int n=int(v.size());
      auto it=gaps.begin();
      while (it!=gaps.end() && it->second<n) ++it;
      if (it==gaps.end()) {
        // Fragmentation. Rebind surviving pointers, copying rows only
        // for ranges which actually moved.
        repacked=true;
        if (selecting() && !baseline && repair()) return;
        fullPass=true;
        bank.lists.clear();
        for (auto &[key,r]:p.bank.lists) if (!lists.count(key)) bank.want(key,r.length);
        for (auto &[key,values]:lists) bank.want(key,int(values.size()));
        bank.place(nullptr,totals-rows);
        gaps.clear();
        release(payload,totals-rows-payload);
        return;
      }
      int start=it->first,left=it->second-n;
      gaps.erase(it);
      release(start+n,left);
      bank.lists.emplace(k,RowBank::Range{start,n});
    }
  }
  void place() {
    allocate();
    if (selecting() && repacked) movement();
    for (auto &[key,r]:bank.lists) {
      require(r.offset>=0 && r.offset+r.length<=totals-rows,"range outside bank");
      if (!lists.count(key)) {
        if (r.offset==p.bank.lists.at(key).offset) continue;
        require(repacked,"unexpected relocation");
        auto it=p.words.begin()+rows+p.bank.lists.at(key).offset;
        lists[key].assign(it,it+r.length);
        if (wide) {
          auto w=p.words.begin()+weightsBase+p.bank.lists.at(key).offset;
          weights[key].assign(w,w+r.length);
        }
      }
      auto &v=lists.at(key);
      require(int(v.size())==r.length,"list exceeds range");
      int end=r.offset;
      end+=r.length;
      if (key<F) {
        int h=fields+FW*key;
        auto &name=names.at(key);
        auto &f=updates.count(name) ? updates.at(name) : *before.at(name);
        put(h+Owner,f.organizer ? p.cell.at(*f.organizer) : N);
        put(h+First,r.offset);
        put(h+Last,r.offset+int(f.sources.size()));
        put(receivers+key,end);
      } else if (key<response(0)) {
        int lane=key-F;
        put(starts+lane,r.offset);
        put(ends+lane,end);
      } else {
        int t=key-response(0);
        auto e=p.occupants.at(t/width);
        auto &id=p.index->records.at(e).at(t%width).id;
        auto &rr=reads.count(id) ? reads.at(id) : p.shape.reads.at(id);
        auto cached=totalsByKey.find(key);
        int total=cached==totalsByKey.end() ? response_total(rr) : cached->second;
        headers.insert(headers.end(),{t,descriptor(r,rr.size(),total)});
      }
      int pos=r.offset;
      for (int value:v) put(rows+pos++,value);
      if (wide) {
        pos=r.offset;
        // A context-only tail has no weight and is never gathered.
        for (int weight:weights[key]) put(weightsBase+pos++,weight);
      }
    }
    if (!selecting() && old) for (auto &[id,claim]:old->claims)
      if (!p.lanes.count(id.entry)) headers.insert(headers.end(),{old->cell.at(id),0});
  }
  std::map<int,std::string> names;
  void encode(int pins) {
    for (auto &[key,k]:ranks) names.emplace(k,key);
    place();
    int n=0;
    if (!selecting()) for (int pin=1;pin<=pins;++pin)
      for (auto &[e,t]:p.lanes) if (t.pin==pin) {
        put(members+n++,t.address);
        put(2*t.address,t.pin);
      }
    std::vector<int> notices;
    for (auto &id:wake) if (p.lanes.count(id.entry) && part(id.entry).shape.masses.count(id))
      notices.push_back(p.cell.at(id));
    int retire=old && old->lanes.size()>p.lanes.size() ? n : 0;
    packet={0,int(geometry.size()),int(changed.size()),int(notices.size()),retire,int(headers.size()/2)};
    packet.resize(6+geometry.size());
    for (auto *v:{&changed,&notices,&headers,&placement}) packet.insert(packet.end(),v->begin(),v->end());
    int j=6;
    for (auto e:geometry) {
      auto addr=p.lanes.at(e).address;
      auto &records=p.index->records.at(e);
      put(2*addr+1,!selecting());
      packet[j++]=int(packet.size());
      packet.insert(packet.end(),{addr,int(records.size())});
      for (auto &row:records) {
        auto &id=row.id;
        int t=p.cell.at(id);
        bool live=part(e).shape.masses.count(id);
        XYZ seed{};
        if (!selecting() && live) seed=p.input.pose.at(id);
        int first=0,last=0;
        if (donor.count(t)) {
          first=donor.at(t).first;
          last=donor.at(t).second;
        }
        packet.insert(packet.end(),{int(live),id.path.empty() ? N : p.cell.at(above(id)),
            int(composition::bits(seed[0])),int(composition::bits(seed[1])),int(composition::bits(seed[2])),
            first,last});
      }
    }
    packet[0]=int(writes.size());
    for (auto [k,x]:writes) packet.insert(packet.end(),{k,x});
  }

  int largest_credit() const {
    int largest=0;
    for (int j=0;j<donor_end(placement);++j)
      largest=std::max(largest,wide ? placement[2*j+1] : (placement[j]>>10)&255);
    return largest;
  }
  void prepare(int pins,bool shadow=false) {
    merge=milliseconds([&]{affected();});
    ledger=milliseconds([&]{relationships();});
    patch=milliseconds([&]{encode(pins);});
    if (!shadow) std::cout<<"placement bytes="<<placement.size()*sizeof(int)
             <<" capacity="<<placement.capacity()*sizeof(int)<<" restored="<<restored<<" donor_max="<<largest_credit()<<'\n';
    std::cout<<(shadow ? "shadow" : "local")<<" copy="<<copy<<" validation="<<validation<<" projection="<<projection
             <<" merge="<<merge<<" ledger="<<ledger<<" patch="<<patch<<" keys="<<scanned
             <<" pieces="<<pieces<<" fields="<<updates.size()<<" closed="<<closed.size()
             <<" sources="<<sources<<" lanes="<<lanes.size()<<" paths="<<visited
             <<" receivers="<<reads.size()<<" donors="<<walked<<" lists="<<bank.lists.size()
             <<" fixed="<<fixed<<" nodes="<<nodes<<" released="<<released<<" full_pass="<<fullPass
             <<" relocated="<<relocated<<" moved="<<moved<<" displaced="<<displaced
             <<" untouched="<<untouched<<" rewritten="<<rewritten
             <<" repacked="<<repacked<<" holes="<<gaps.size()<<" payload="<<payload<<" compared="<<compared<<" written="<<writes.size()
             <<" headers="<<headers.size()/2<<" wake="<<packet[3]<<" replaced="<<changed.size()
             <<" bytes="<<packet.size()*sizeof(int)<<" packet_capacity="<<packet.capacity()*sizeof(int)<<'\n';
  }

  void commit() {
    auto &s=p.shape;
    if (selecting()) {
      auto &prior=*p.parts.at(entry);
      for (auto &row:p.index->records.at(entry))
        p.remember(p.cell.at(row.id),prior.shape.masses.count(row.id),replacement->shape.masses.count(row.id));
      p.link(entry,prior,false);
      p.link(entry,*replacement,true);
      p.input.bundle.selections.at(p.index->selection.at(entry))=replacement->own.bundle.selections.front();
      for (auto &[id,m]:prior.shape.masses) if (!replacement->shape.masses.count(id)) {
        s.reads.erase(id);
        s.masses.erase(id);
        p.claims.erase(id);
      }
      for (auto &[id,t]:prior.shape.branches) s.branches.erase(id);
      s.branches.insert(replacement->shape.branches.begin(),replacement->shape.branches.end());
      s.masses.insert(replacement->shape.masses.begin(),replacement->shape.masses.end());
      p.parts.at(entry)=replacement;
      auto &v=s.fields;
      v.erase(std::remove_if(v.begin(),v.end(),[&](auto &f){
        return closed.count(f.key) || updates.count(f.key);
      }),v.end());
      for (auto &[key,f]:updates) v.push_back(std::move(f));
    }
    for (auto &[id,v]:reads) {
      s.reads[id]=std::move(v);
      p.claims.emplace(id,old && old->claims.count(id) ? old->claims.at(id) : generation);
    }
    for (auto &key:closed) p.packets.erase(key);
    for (auto &[key,k]:ranks)
      p.packets.emplace(key,old && old->packets.count(key) ? old->packets.at(key) : generation);
    p.ranks=std::move(ranks);
    p.names=std::move(names);
    p.generation=generation;
    p.affected=int(changed.size());
    p.usedRows=payload;
    p.gaps=std::move(gaps);
    if (!selecting() || repacked) p.bank=std::move(bank);
    else {
      for (auto &[k,v]:lists) p.bank.lists.erase(k);
      p.bank.lists.merge(bank.lists);
    }
    for (auto [j,x]:writes) p.words.at(j)=x;
    if (std::getenv("HCP_LAYOUT_TRACE")) {
      std::cout<<"ranges";
      for (auto &[k,r]:p.bank.lists) std::cout<<" "<<k<<"/"<<r.offset<<"/"<<r.length;
      std::cout<<'\n';
    }
    std::cout<<"resident bodies="<<p.claims.size()<<" paths="<<p.cell.size()
             <<" fields="<<p.ranks.size()<<" book="<<p.words.size()*sizeof(int)<<'\n';
  }
};
