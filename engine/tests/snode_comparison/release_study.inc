// Keep the same live population while varying native reservation and
// request size. The mixed shape remains the separate end-to-end test.
void study_releases(DeltaStudy &s) {
  constexpr int live=10240;
  s.seed_mode=1;
  s.control_isolated=false;
  s.tool(s.catalog,1);
  s.tool(s.catalog,1);
  require(s.define({},5),"release leaf");
  auto apply=[&](std::string name) {
    s.apply(name);
    s.old=s.observed();
    s.run(true,true);
    auto now=s.observed();
    auto work=s.inspect(now,true);
    s.verify(s.old,now,true,false);
    require(work.sources==Count(s.active) && work.finished==1 && s.masses[0]==5*Count(s.active),
            "release union");
    s.boundary(name,work,now);
    s.touched.clear();
    s.previous=std::move(now);
    s.identity();
  };
  s.add_copies(0,live);
  apply("admit");
  for (int count:{1,31,9799}) {
    std::vector<Ticket> tickets;
    for (int j=0;j<count;++j) {
      int k=(17+7919*j)%live;
      tickets.push_back({s.slots[k].id,k,0});
    }
    require(s.release_batch(tickets) && s.active==live-count,"scattered release");
    apply("drop");
    s.add_copies(0,count);
    apply("restore");
    require(s.active==live && s.bodies==live,"restored roster");
  }
}
