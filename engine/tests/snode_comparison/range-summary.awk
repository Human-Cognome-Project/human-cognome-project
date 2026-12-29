# Extract one row per accepted change, excluding the setup at ten slots.
# Run separately on each complete log. Headers describe unchanged movement.
BEGIN {
  OFS=","
  print "request","path","payload","fallback","full","fixed","nodes","released","relocated","moved","displaced","untouched","rewritten","headers","compared","written","bytes","capacity","patch_ms","peak","edit_ms"
}
function readkeys(    i,v) {
  for (i=2;i<=NF;i++) {
    split($i,v,"=")
    data[v[1]]=v[2]
  }
}
function record(    path) {
  readkeys()
  path=$1
  line[path]=(n-skip) OFS path OFS data["payload"] OFS data["repacked"] OFS data["full_pass"] OFS data["fixed"] OFS data["nodes"] OFS data["released"] OFS data["relocated"] OFS data["moved"] OFS data["displaced"] OFS data["untouched"] OFS data["rewritten"] OFS data["headers"] OFS data["compared"] OFS data["written"] OFS data["bytes"] OFS data["packet_capacity"] OFS data["patch"]
}
/^request select / {n++; path=""; delete line; delete peak; ms=""}
/^local |^shadow / {path=$1; record()}
/^heap proposal / {readkeys(); peak[path]=data["peak"]}
/^phase edit / {readkeys(); ms=data["ms"]}
/^request_ms=/ && n>skip {
  if ($NF=="refused=1") {refused++; next}
  if (!("local" in line)) {repeats++; next}
  if (ms=="") exit 1
  print line["local"],peak["local"],ms
  if ("shadow" in line) print line["shadow"],peak["shadow"],""
  accepted++
}
/^completed tick=2 / {complete=1}
END {
  if (!complete || n-skip!=accepted+repeats+refused) exit 1
  print "changes=" accepted,"repeats=" 0+repeats,"refused=" 0+refused > "/dev/stderr"
}
