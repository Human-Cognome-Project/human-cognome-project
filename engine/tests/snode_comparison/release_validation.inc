// Both the isolated host measurement and the native owner use these
// checks. The caller lends a mutable request, never the live ledger.
template<class Row,class Current>
bool validate_releases(std::vector<Row> &tickets,int capacity,bool ordered,Current current) {
  if (ordered) {
    for (auto h:tickets) if (!current(h)) return false;
    std::sort(tickets.begin(),tickets.end(),[](auto a,auto b){return a.address<b.address;});
    return std::adjacent_find(tickets.begin(),tickets.end(),
      [](auto a,auto b){return a.address==b.address;})==tickets.end();
  }
  std::vector<bool> seen(capacity);
  for (auto h:tickets) {
    if (!current(h) || seen[h.address]) return false;
    seen[h.address]=true;
  }
  return true;
}
