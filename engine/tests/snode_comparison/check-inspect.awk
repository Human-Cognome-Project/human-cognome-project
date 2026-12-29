# Compare a single watched frame against the full unfiltered audit.
# Inputs in order: poses, ordered bindings, rows, detail, display.
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function address(path) { sub(/\/.*/,"",path); return path }
function watched(path) { return address(path)==a || address(path)==b }
function val(s) {return substr(s,index(s,"=")+1)}
function key(s) {sub(/\/00000000-0000-0000-0000-000000000000\//,"/",s); return s}
# Decode native signed FP32 words, independently rounding a completed
# request to the retained grid before checking its printed value.
function number(w,round, sign,e,m) {
  if (w<0) w+=4294967296
  if (round && w%2) w+=(w%4==3 ? 1 : -1)
  sign=w>=2147483648 ? -1 : 1
  e=int(w/8388608)%256
  m=w%8388608
  check(e<255,"nonfinite audit word")
  return sign*(e ? 1+m/8388608 : m/8388608)*2^((e ? e : 1)-127)
}
function xyz(start,round, i,w,out) {
  for(i=0;i<3;i++) {
    w=$(start+i)
    out=out (i ? "," : "") (w==-2147483648 ? "-0" : sprintf("%.9g",number(w,round)))
  }
  return out
}
function expect(line) {expected[line]++}
ARGIND==1 {
  if (watched($1)) {
    pose[$1]=xyz(5,0)
    bodies[address($1)]++
  }
  next
}
ARGIND==2 && $1=="B" && watched($2) {
  split($3,parts,"/")
  if ($2 !~ /\//) pins[address($2)]=parts[2]
  next
}
ARGIND==3 && key($2)==field {
  if ($1=="S") {
    sources++
    mass+=$5
    if (watched($3)) {
      expect("share " $3 " ordinal=" $4 " weight=" $5)
      totals[address($3)]+=$5
    }
  }
  if ($1=="R" && watched($3)) {
    check(!$4,"shared self response")
    expect("read " $3 ($5 ? " context" : " source") " weight=" $6 " body_mass=" $7)
  }
  next
}
ARGIND==4 && $1=="C" && key($2)==field {
  check(number($3,0)==mass,"field mass")
  centre=xyz(4,0)
  next
}
ARGIND==4 && $1=="T" && watched($2) {
  request[$2]=" requested=" xyz(4,1) " hits=" $3
  next
}
ARGIND==5 {
  if (FNR==1) {
    check(centre!="" && sources,"missing audit field")
    expect("field " field " tick=" tick " sources=" sources " mass=" mass " centre=" centre)
    for (p in pose) {
      check((p in request)==step,"wrong tick trace")
      expect("pose " p " xyz=" pose[p] request[p])
    }
  }
  if ($1=="object") {
    id=$2
    check(watched(id) && !seen[id]++,"unexpected object")
    mode=(id==a ? modeA : modeB)
    check(mode==$3,"exposure")
    check(mode==(bodies[id]>1 ? "expanded" : bodies[id] ? "folded" : "absent"),"active poses")
    if (bodies[id]) check(val($4)==pins[id],"root pin")
    next
  }
  sub(/^ +/,"")
  check(expected[$0]-- > 0,"unmatched report line " $0)
}
END {
  if (failed) exit 1
  check(seen[a] && seen[b],"missing objects")
  for (line in expected) check(!expected[line],"missing line " line)
  check((modeA=="absent" ? !totals[a] : totals[a]>0) &&
        (modeB=="absent" ? !totals[b] : totals[b]>0),"missing or stale share")
  print FILENAME,"sources=" sources,"mass=" mass,"left=" totals[a]+0,"right=" totals[b]+0
}
