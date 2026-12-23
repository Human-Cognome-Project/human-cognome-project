# Compare planner counters with synchronized installed values for each
# accepted change. Exclude setup from totals, but check it too.
function keys(dest,   j,p) {
  delete dest
  for(j=2;j<=NF;j++) {
    split($j,p,"=")
    dest[p[1]]=p[2]
  }
}
/^request select / {n++; cmd=$0}
/^local / && n {keys(a); active=1; up=-1}
/^phase edit / && active {keys(b); up=b["up"]}
/^observed / && active {
  active=0
  keys(o)
  if (up!=a["bytes"] || up<0) {bad=1; print "transfer mismatch",n > "/dev/stderr"}
  if(n<=skip) next
  changes++
  bytes+=up
  moved+=o["moved"]
  rows+=o["displaced"]
  declared+=a["moved"]
  counted+=a["displaced"]
  fixed+=a["fixed"]==1
  if(a["fixed"]==1 && o["moved"]) false_fixed++
  if(a["moved"]!=o["moved"] || a["displaced"]!=o["displaced"] ||
     a["rewritten"]!=o["rewritten"] || (a["repacked"] && a["relocated"]!=o["relocated"]) ||
     (a["fixed"]==1 && o["moved"])) {
    errors++
    print "difference",n-skip,cmd,a["moved"],o["moved"],a["displaced"],o["displaced"]
  }
}
/^completed tick=2 / {done=1}
END {
  print "checked",changes,bytes,declared,moved,counted,rows,fixed+0,false_fixed+0,errors+0
  if (bad || !done || active || (!report && errors) || changes!=expected) exit 1
}
