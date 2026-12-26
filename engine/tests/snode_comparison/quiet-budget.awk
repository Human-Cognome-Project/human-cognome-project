# Read the full quiet-budget.sh logs. A checkpoint retains live
# definitions, while a process also retains walks without users.
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function val(word) { return substr(word,index(word,"=")+1) }
function sample(label,ms,c, k,n) {
  k=backend OFS variant OFS label
  n=++samples[k]
  elapsed[k][n]=ms+0
  compile[k][n]=c/1000
}
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
function bodies() { return 6+2*part+(leaf!=0)+short_root+copy }
function roots() { return 3+part+(leaf!=0)+short_root }
function declarations() { return 14+3*(part+short_root+(copy>0))+(leaf!=0) }
BEGIN { OFS="," }
BEGINFILE {
  file=FILENAME
  sub(/^.*\//,"",file)
  split(file,r,"-")
  variant=r[1]
  role=r[2]
  rev=variant=="reverse"
  check(rev || variant=="siblings" || variant=="nested","unknown start")
  live=role=="live"
  idle=role=="idle"
  restored=role=="restored"
  first=role=="five"
  reuse=role=="reuse"
  last=role=="survivors"
  continued=role=="continued"
  check(live || idle || restored || (!rev && (first || reuse || last || continued)),"unknown process")
  wide=first || reuse || last
  add=rev ? "branch 21" : "add 17"
  remove=rev ? "drop 17" : "drop 23"
  order=live ? add (rev ? ";tick" : ";group 23 25;select 25 . 0 1;tick;checkpoint") :
        idle ? remove ";" add ";checkpoint;" add :
        restored ? add ";tick" :
        first ? "add 17;tick;checkpoint" :
        reuse ? "tick;drop 17;tick;add 27;tick;checkpoint" : "tick"
  commands=split(order,command,";")
  part=!rev && !restored
  short_root=0
  copy=continued ? 3 : 0
  leaf=last ? 27 : reuse || (rev && !restored) ? 17 : 0
  cached=roots()
  action="initial"
  steps=ticks=saves=assemblies=refusals=preserved=compared=0
  budget=expect_refusal=installs=edits=requests=stale=visits=0
  fits=surfaces=walks=frames=done=config=restart=claims=0
}
/^exchange / { backend=$2 val($3) }
/^walk_slots=/ {
  check(val($1)==4+wide && val($2)==116+28*wide && val($3)==112+28*wide,"queue storage")
  config++
}
/^V5 / {
  check(val($2)==(restored ? 0 : last ? 3 : continued || reuse || rev ? 1 : 2) &&
        $3=="local_tick=0" && val($4)==bodies(),"restart")
  restart++
}
/^request / {
  action=substr($0,9)
  check(action==command[++steps] && !expect_refusal,"command order")
  expect_refusal=(live || idle) && action==add
  if (expect_refusal) next
  if (action=="drop 23") part=0
  if (action=="drop 17") leaf=0
  if (action=="group 23 25") copy=1
  if (action=="select 25 . 0 1") copy=3
  if (action=="add 17") leaf=17
  if (action=="add 27") leaf=27
  if (action=="branch 21") short_root=1
}
/^budget / {
  check(expect_refusal && $2=="cached=4" && val($3)=="2/2,1/1,1/1," (idle ? "0/0" : "1/1") &&
        val($4)==saves && / compile=0 launch=0 sync=0 up=0 down=0 /,"dispatch on exhaustion")
  sample(role "-reject-" saves,val($10),0)
  budget++
}
/^preserved / && expect_refusal {
  check($2=="tick=0" && val($3)==1+idle && val($4)==bodies() && val($6)==5-idle,"preservation")
  preserved++
}
/^refused / {
  check(expect_refusal && $0=="refused definition budget" && preserved==budget,"wrong refusal")
  expect_refusal=0
  refusals++
}
/^checkpoint bytes unchanged$/ { compared++ }
/^state / {
  check(/ 7=parts / && / 9=fold / && (/ 23=parts/)==part && (/ 25=/)==(copy>0) &&
        (/ 17=fold/)==(leaf==17) && (/ 27=fold/)==(leaf==27) && (/ 21=fold/)==short_root,"exposure")
  paths=""
}
/^pose 2[35]( |\/)/ { paths=paths " " $2 }
/^work / {
  check(paths==(part ? " 23 23/1" : "") (copy==3 ? " 25 25/0 25/1" : copy ? " 25" : "") &&
        $6=="saved=0","paths or offsets")
}
/^entries / {
  check(val($2)==4+part+short_root+(leaf!=0)+(copy>0) && val($3)==declarations(),"declarations")
  if (part) check(index($0,reuse ? " 23=5/5/1" : " 23=4/4/1"),"23 lane or pin")
  if (leaf==17) check(index($0," 17=" (first ? "5/5/2" : restored ? "4/4/2" : "4/4/1")),"17 ownership")
  if (leaf==27) check(index($0,reuse ? " 27=4/4/3" : " 27=5/5/1"),"27 ownership")
  if (copy) check(index($0,continued ? " 25=5/4/1" : " 25=5/4/2"),"25 ownership")
}
/^walks / {
  users=roots()==3 ? (cached==4 ? "2,1,1,0" : "2,1,1") :
        cached==5 ? (leaf ? "2,1,1,1,1" : "2,1,1,0,1") : "2,1,1," (1+(copy>0))
  check(val($2)==users,"walk users")
  if (action=="tick")
    check(val($3)==(cached==5 ? (leaf ? "1,1,1,1,1" : "1,1,1,0,1") : "1,1,1,1"),"walk launches")
  walks++
}
/^roster / {
  branches=part+short_root+(copy>0)
  check(val($4)==11+branches+256*(leaf!=0) && val($5)==5+2*branches && val($6)==cached,"field mass or cache")
  q4=val($14)
  fourth=reuse ? leaf : part ? 23 : short_root ? 21 : leaf
  fifth=reuse ? 23 : leaf
  check(copy ? q4=="23,25" || q4=="25,23" : q4==(fourth ? fourth : "-"),"fourth queue")
  if (wide) check(val($15)==(fifth ? fifth : "-"),"fifth queue")
  frames++
}
/^fit / {
  check(!claims && $4~/^claims=[0-9]+$/ && val($4)==bodies(),"claim count")
  claims=val($4)
  fits++
}
/^surface / { check($2~/^minimum=[0-9]/ && val($2)+0>=0,"overlap"); surfaces++ }
/^negative stale dispatch rejected pin=4$/ { stale++ }
/^visited / { visits++ }
/^phase / {
  p=$2
  new_walk=(p=="edit" && (restored || first))
  check(val($4)==(p=="common" ? 7 : p=="initial" ? cached : new_walk),"compilation")
  if (p=="initial" || p=="edit" || p=="tick") {
    check(!expect_refusal && claims==bodies(),"missing fit")
    claims=0
    launches=p=="tick" ? roots()+3 : 4
    check(val($6)==launches && val($7)==launches,"phase launches")
    if (p=="initial") { installs++; label=role "-initial" }
    if (p=="tick") {
      check($8=="up=0" && action=="tick","tick transfer")
      label=role "-tick-" (++ticks)
    }
    if (p=="edit") {
      cached+=new_walk
      edit_label=role "-" action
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
  check($2=="reused=0" && val($3)==(idle ? 4 : 6) && val($4)==roots() &&
        val($5)==9+(leaf!=0) && val($6)==declarations(),"published roster")
  assemblies++
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { check(val($2)==ticks && val($3)==cached,"final clock or cache"); done++ }
ENDFILE {
  check(steps==commands && restart==1 && config==1 && done==1,"missing process evidence")
  check(!expect_refusal && budget==live+2*idle && budget==refusals &&
        compared==budget && preserved==budget,"refusal checks")
  check(installs==1 && ticks==(reuse ? 3 : !idle) && visits==ticks && stale==reuse,"advance checks")
  check(fits==installs+edits+ticks && requests==edits && frames==fits &&
        walks==fits && surfaces==fits && !claims,"fit and dispatch counts")
  check(saves==idle+first+reuse+(live && !rev) && assemblies==saves,"save count")
}
END {
  if (failed) exit 1
  print "backend","start","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in samples)
    printf "%s,%d,%.6f,%.6f\n",k,samples[k],median(elapsed[k]),median(compile[k])
}
