# gawk -f quiet-auto.awk on the quiet-auto.sh logs (see QUIET-AUTO.md).
# Model the two optional pins by occurrence, including an idle fourth
# walk that stays cached until restart. Native checks cover field rows,
# actual notices, queue membership, full-span fits and FP32 motion.
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function val(word) { return substr(word,index(word,"=")+1) }
function sample(label,ms,c, k,n) {
  k=backend OFS label
  n=++samples[k]
  elapsed[k][n]=ms+0
  compile[k][n]=c/1000
}
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
function has(id) { return fourth==id || fifth==id }
function leaf() { return has(17) || has(27) }
function group() { return has(21) || has(23) }
function roots() { return 3+leaf()+group() }
function declarations() { return 14+leaf()+3*group() }
function bodies() { return 6+leaf()+2*has(23)+(opened ? 3 : has(21)) }
# Starting assignments are local to the reader process, independent of
# the writer's assignment. The first three pins are 3000, 3003 and 3010.
function start(name,p4,p5,tick,commands) {
  pin4[name]=p4
  pin5[name]=p5
  saved[name]=tick
  order[name]=commands
}
BEGIN {
  OFS=","
  start("base",0,0,0,"add 17;tick")
  start("extended",0,0,0,"add 17;tick")
  start("direct-five",17,23,1,"tick")
  start("direct-reuse",23,27,3,"tick")
  start("five",23,0,2,"add 17;tick;checkpoint")
  start("reuse",17,23,1,"tick;drop 17;tick;add 27;tick;checkpoint")
  start("reuse-check",23,27,3,"tick")
  start("idle",23,0,2,"drop 23;add 17;tick;checkpoint")
  start("idle-check",17,0,1,"tick")
  start("reverse",17,0,1,"branch 21;select 21 . 0 1;tick;checkpoint")
  start("reverse-check",17,21,1,"tick")
  start("reverse-idle",17,0,1,"drop 17;branch 21;select 21 . 0 1;tick;checkpoint")
  start("reverse-idle-check",21,0,1,"tick")
}
BEGINFILE {
  role=FILENAME
  sub(/^.*\//,"",role)
  sub(/^(siblings|nested)-/,"",role)
  check(role in order,"unknown process")
  fourth=pin4[role]
  fifth=pin5[role]
  opened=has(21)
  cached=roots()
  capacity=role=="base" ? 4 : 5
  commands=split(order[role],command,";")
  action="initial"
  steps=ticks=saves=assemblies=installs=edits=requests=stale=visits=0
  fits=surfaces=walks=frames=done=config=restart=claims=0
  sources=sizing=plan=common=runtime=tree=states=work=exchanges=0
  owner4=owner5=1
}
/^exchange / {
  backend=$2 val($3)
  direct=$2=="direct"
  exchanges++
}
/^centre flag|^refused |^snode comparison:/ { check(0,"unexpected failure") }
/^V5 / {
  check(val($2)==saved[role] && $3=="local_tick=0" && val($4)==bodies(),"restart")
  restart++
}
/^manager capacity_/ {
  check(!config && $2==(sources==0 ? "capacity_base" : sources==1 ? "capacity_leaf" : "capacity_check"),"source order")
  sources++
  sample($2,val($3),0)
}
/^catalogues=/ {
  check(sources==2 && val($1)==capacity-2 && val($2)==capacity &&
        val($3)==roots() && val($4)==declarations(),"trusted roots")
  plan++
}
/^walk_slots=/ {
  check(sizing==1 && val($1)==capacity && val($2)==4+28*capacity && val($3)==28*capacity,"queue storage")
  config++
}
/^request / {
  action=substr($0,9)
  check(action==command[++steps],"command order")
  if ($2=="drop") fourth=0
  if (action=="add 27") { fourth=27; owner4=3 }
  if (action=="add 17" || action=="branch 21") {
    if (cached==3) { fourth=$3; owner4=2 }
    else { fifth=$3; owner5=fourth ? 2 : 3 }
    cached++
  }
  if ($2=="select") opened=1
}
/^state / {
  states++
  check(/ 7=parts / && / 9=fold / && (/ 23=parts/)==has(23) && (/ 21=/)==has(21) &&
        (/ 17=fold/)==has(17) && (/ 27=fold/)==has(27),"exposure")
  if (has(21)) check(index($0,opened ? " 21=parts" : " 21=fold"),"21 exposure")
  paths=""
}
/^pose 2[13]( |\/)/ { paths=paths " " $2 }
/^work / {
  work++
  check(paths==(has(23) ? " 23 23/1" : opened ? " 21 21/0 21/1" : has(21) ? " 21" : "") &&
        $6=="saved=0","active paths or stale offsets")
}
/^entries / {
  check(val($2)==roots()+1 && val($3)==declarations(),"live roster")
  check(NF==7+(fourth!=0)+(fifth!=0),"entry count")
  if (fourth) check(index($0 " "," " fourth "=4/4/" owner4 " "),"fourth owner")
  if (fifth) check(index($0 " "," " fifth "=" (owner5==3 ? 4 : 5) "/5/" owner5 " "),"fifth owner")
}
/^walks / {
  tail=(cached>=4 ? "," (fourth!=0) : "") (cached==5 ? "," (fifth!=0) : "")
  check(val($2)=="2,1,1" tail,"walk users")
  if (action=="tick") check(val($3)=="1,1,1" tail,"walk launches")
  walks++
}
/^roster / {
  check(val($4)==11+group()+256*leaf() && val($5)==5+2*group() && val($6)==cached,"mass or cache")
  check(val($14)==(fourth ? fourth : "-") && NF==10+capacity,"fourth queue")
  if (capacity==5) check(val($15)==(fifth ? fifth : "-"),"fifth queue")
  frames++
}
/^fit / {
  check(!claims && val($4)==bodies(),"claim count")
  claims=val($4)
  fits++
}
/^surface / { check($2~/^minimum=[0-9]/ && val($2)+0>=0,"overlap"); surfaces++ }
/^negative stale dispatch rejected pin=4$/ { stale++ }
/^visited / { visits++ }
/^phase / {
  p=$2
  new_walk=(p=="edit" && (action=="add 17" || action=="branch 21"))
  check(val($4)==(p=="common" ? 7 : p=="initial" ? cached : new_walk),"compilation")
  if (p=="capacity") {
    check(sources==3 && plan==1 && $6=="launch=0" && $7=="sync=0" && $8=="up=0" && $9=="down=0","capacity work")
    sizing++
  }
  if (p=="runtime" || p=="tree" || p=="common") check(config==1,"late sizing")
  if (p=="runtime") runtime++
  if (p=="tree") tree++
  if (p=="common") common++
  if (direct) check($8=="up=0" && $9=="down=0","direct transfers")
  else if (p=="observe") check($9=="down=1088","display transfer")
  else if (p=="audit") {
    bytes=val($9)-28*capacity
    check(bytes==8504 || bytes==10808,"audit transfer")
  }
  if (p=="initial" || p=="edit" || p=="tick") {
    check(claims==bodies() && common==1,"missing fit")
    check(direct || $9=="down=1736","fit transfer")
    check((p=="initial" && !steps) || (p=="tick" && action=="tick") ||
          (p=="edit" && action~/^(drop|add|branch|select) /),"command phase")
    pairs[p]+=claims*(claims-1)/2
    claims=0
    launches=p=="tick" ? roots()+3 : 4
    check(val($6)==launches && val($7)==launches,"phase launches")
    if (p=="initial") { installs++; label=role "-initial" }
    if (p=="tick") {
      check($8=="up=0" && action=="tick","tick transfer")
      label=role "-tick-" (++ticks)
    }
    if (p=="edit") {
      edit_label=role "-" action
      sub(/ \..*/,"",edit_label)
      gsub(/ /,"-",edit_label)
      label=edit_label
      edit_compile=val($5)
      edits++
    }
    sample(label,val($3),val($5))
  } else sample(p,val($3),val($5))
}
/^request_ms=/ {
  check($2=="refused=0","edit outcome")
  sample("request-" edit_label,val($1),edit_compile)
  requests++
}
/^assembly / {
  check($2=="reused=0" && val($3)==roots()+1 && val($4)==roots() &&
        val($5)==9+leaf() && val($6)==declarations(),"published roster")
  assemblies++
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { check(val($2)==ticks && val($3)==cached,"final clock or cache"); done++ }
ENDFILE {
  check(exchanges==1 && runtime==1 && tree==1 && common==1,"startup")
  check(states==work && states>=fits,"incomplete observation")
  check(steps==commands && restart==1 && config==1 && done==1,"incomplete process")
  check(installs==1 && ticks==(role=="reuse" ? 3 : 1) && visits==ticks &&
        stale==(role=="idle" || role=="reverse-idle" || role=="reuse"),"advances")
  check(fits==installs+edits+ticks && requests==edits && frames==fits &&
        walks==fits && surfaces==fits && !claims,"fit and dispatch counts")
  check(saves==(order[role]~/checkpoint/) && assemblies==saves,"save count")
}
END {
  if (failed) exit 1
  printf "XYZ pairs initial=%d edit=%d tick=%d\n",pairs["initial"],pairs["edit"],pairs["tick"] > "/dev/stderr"
  print "backend","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in samples)
    printf "%s,%d,%.6f,%.6f\n",k,samples[k],median(elapsed[k]),median(compile[k])
}
