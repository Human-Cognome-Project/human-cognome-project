# gawk -f span-centre.awk {base,extra}/*/*.observe > runs.csv
# Report attempts separately from committed frames, without feeding back a reference.
function check(ok) {
  if (!ok) {
    print FILENAME ":" FNR ": inconsistent centre trace " $0 > "/dev/stderr"
    bad=1
    exit 1
  }
}
function number(x) {sub(/^[^=]*=/,"",x); return x+0}
function absval(x) {return x<0 ? -x : x}
function median(a,    n,v) {
  n=asort(a,v)
  return n ? (v[int((n+1)/2)]+v[int((n+2)/2)])/2 : "-"
}
BEGIN {
  OFS=","
  OFMT="%.10g"
  print "fixture,backend,layout,policy,first,start,rule,strict,observed,ticks,refusals,passes1,passes2,maxLater,replacements,minGap,contactsLast,pendingLast,childMinusParent,leafMinus9,maxChange1,maxChange2,maxChangeLast,maxLinkedLast,flags,solveMs,tickMs"
}
BEGINFILE {
  check(split(FILENAME,id,"[/.-]")==8)
  extra=(id[1]=="extra")
  step=t=refused=preserved=changed=exhausted=replacements=attempts=0
  frames=finished=flags=wakes=fits=later=moments=0
  trace=""
  check(id[8]=="observe")
  file=FILENAME
  sub(/observe$/,"strict",file)
  strict=""
  committed=0
  while ((getline line < file)>0) {
    if (line~/^phase tick /) committed++
    if (line~/^completed /) strict=committed ? "completed" : "refused"
    if (line~/^snode comparison: .* weighted centre$/) {
      split(line,p," ")
      strict=substr(p[3],length(p[3])-1) "@" committed
    }
  }
  check(!close(file) && strict!="")
  delete passes; delete solve; delete cost
  delete x; delete rel
  gap=1e30
}
/^exchange / {check($2 number($3)==id[2] && $4==id[4])}
/^request tick$/ {step++}
/^fit / && step {
  check($4=="claims=6" && $5=="self_hits=0")
  fits++
  passes[step]=number($3)
  if (step>2 && passes[step]>later) later=passes[step]
  solve[step]=number($2)
}
/^cycle / && step {attempts+=number($2)}
/^replacement committed / {replacements++}
/^replacement changed earlier fit$/ {changed++}
/^unresolved stationary set$/ {exhausted++}
/^refused tick=/ {check($2=="tick=0"); refused++}
/^preserved tick=0 / {check($5=="fields=9" && $6=="queued=4"); preserved++}
/^phase tick / {
  check(++t==step && $4=="compile=0")
  if (t>1) cost[t]=number($3)
}
/^wake / {wakes++}
/^moment / {
  moments++
  check(number($2)==t && number($NF)==(absval(number($(NF-2)))>number($(NF-1))))
  if (number($NF)) {
    trace=trace (trace ? "+" : "") substr($3,7) "@" t
    flags++
  }
}
/^frame / {
  check(number($2)==t && frames++==t && NF==13)
  check(number($3)==flags && moments==(extra ? 8 : 7))
  flags=moments=0
  pending=number($4)
  if (number($5)<gap) gap=number($5)
  contacts=number($6)
  rel[t]=number($7)
  linked=0
  for (j=1;j<=6;j++) {
    y[j]=number($(7+j))
    for (k=1;t && k<j && j<=5;k++) {
      change=absval((y[j]-y[k])-(x[j]-x[k]))
      if (change>linked) linked=change
    }
  }
  for (j=1;j<=6;j++) x[j]=y[j]
  check(gap>=0 && pending>=0 && pending<=6 && (t || pending==6))
  if (!t) check(x[1]==0 && x[2]==0.875 && x[3]==-23.375 && x[4]==7.5 &&
                x[5]==-30.125 && x[6]==(id[6]=="changed" ? 0.5 : 0.5+2^-23))
}
/^completed / {check(number($2)==t); finished++}
ENDFILE {
  if (bad) exit 1
  check(frames==t+1 && fits==step && step==t+refused && wakes==t)
  check(finished==1)
  check(attempts==changed+replacements && (refused || t==38))
  if (refused) {
    check(!extra && t==0 && refused==2 && preserved==3 && (changed==2 || exhausted==2))
    result=changed ? "changed-fit" : "pass-limit"
  } else result="completed"
  print id[1],id[2],id[3],id[4],id[5],id[6],id[7],strict,result,t,refused,
        passes[1],passes[2],later,replacements,gap,contacts,pending,
        x[2]-x[1],x[3]-x[4],rel[1],rel[2],rel[t],linked,trace,median(solve),median(cost)
}
