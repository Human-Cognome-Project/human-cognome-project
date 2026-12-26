# gawk -f quiet-two.awk */{siblings,nested}{,-drop,-survivors}
# The native observer derives the numerical and membership checks from
# the declarations. Check the operator sequence and the requested paths
# independently, including the frame immediately after removing 19.
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function val(word) { return substr(word,index(word,"=")+1) }
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
BEGIN { OFS="," }
BEGINFILE {
  file=FILENAME
  sub(/^.*\//,"",file)
  split(file,r,"-")
  exposure=r[1]
  check(exposure=="siblings" || exposure=="nested","unknown exposure")
  start=(r[2]=="")
  drop=(r[2]=="drop")
  check(start || drop || r[2]=="survivors","unknown process")
  children=(exposure=="siblings" ? "5/1 5/2" : "5/0 5/0/1")
  selection=(exposure=="siblings" ? "1 2" : "0 0/1")
  order=start ? "drop-17 group-19 select-19 group-5 select-5 tick checkpoint" :
        (drop ? "tick drop-19 tick checkpoint" : "tick")
  commands=split(order,command," ")
  stage="initial"
  late=start
  a=drop
  b=open5=!start
  steps=frames=fits=visits=saves=done=assemblies=negative=entries=walks=restores=0
}
/^exchange / { spec=$2 val($3) }
/^request / {
  stage=$2
  if ($2=="select" || $2=="drop") stage=stage "-" $3
  if ($2=="group") stage=stage "-" $4
  check(command[++steps]==stage,"command order")
  if (stage=="drop-17") late=0
  if (stage=="group-19") { check($3==7,"source for 19"); a=1 }
  if (stage=="group-5") { check($3==19,"source for 5"); b=1 }
  if (stage=="select-19") check($0=="request select 19 . 0 0/1","source exposure")
  if (stage=="select-5") {
    check($0=="request select 5 . " selection,"second exposure")
    open5=1
  }
  if (stage=="drop-19") a=0
}
/^V5 / {
  check(val($2)==(start || drop ? 1 : 2) && $3=="local_tick=0","restart clock")
  check(val($4)==(start ? 7 : (drop ? 12 : 9)),"restart roster")
  restores++
}
/^state / {
  check(/ 7=parts( |$)/ && / 9=fold( |$)/,"original exposure")
  check((/ 19=/)==a && (/ 5=/)==b,"occurrence roster")
  if (a) check(index($0," 19=" (stage=="group-19" ? "fold" : "parts")),"19 exposure")
  if (b) check(index($0," 5=" (open5 ? "parts" : "fold")),"5 exposure")
  paths=source=""
}
/^pose 5( |\/)/ { paths=paths (paths ? " " : "") $2 }
/^pose 19( |\/)/ { source=source (source ? " " : "") $2 }
/^pose 5 / && (stage=="group-5" || stage=="select-5") { check($3=="5,1,0","5 root seed") }
/^audit 5( |\/)/ {
  check(val($3)==(start ? ($2=="5" ? 5 : 6) : 1),"5 claim")
}
/^work / {
  check(source==(a ? (stage=="group-19" ? "19" : "19 19/0 19/0/1") : ""),"19 active paths")
  check(paths==(open5 ? "5 " children : (b ? "5" : "")),"5 active paths")
  check($6=="saved=0","unexpected dormant state")
}
/^entries / {
  entries++
  check(val($2)==4+a+b+late && val($3)==14+6*(a+b)+late,"live declarations")
  if (b) check(index($0,start ? " 5=5/1/5" : " 5=0/1/1"),"5 ownership or reordered lane")
}
/^walks / {
  walks++
  check(val($2)==(2+a+b) ",1,1" (start ? "," late : ""),"walk users")
  if (stage=="tick") check(val($3)==(start ? "1,1,1,0" : "1,1,1"),"walk dispatch")
}
/^roster / {
  frames++
  check(val($4)==11+5*(a+b)+256*late && val($5)==5+2*(a+b),"membership mass")
  check(val($6)==3+start && (late || $14=="q4=-"),"cached definition")
  if (!a) for (j=7;j<=NF;j++) check($j !~ /[=,]19([,/]|$)/,"stale work for 19")
  if (stage=="group-5") check($8=="evaluated=-" && $7~/^notices=5,/,"fresh notice")
}
/^surface / { check($2~/^minimum=[0-9]/ && val($2)+0>=0,"overlap"); fits++ }
/^visited / { visits++ }
/^negative retired offset rejected 19\/0$/ { negative++ }
/^assembly / {
  check($2=="reused=0" && val($3)==5+a && $4=="roots=3" && val($6)==20+6*a,"publication")
  assemblies++
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { done++ }
/^phase / {
  p=$2
  check(val($4)==(p=="common" ? 7 : (p=="initial" ? 3+start : 0)),"compilation")
  if (p=="initial") p=start ? "initial" : (drop ? "initial-both" : "initial-survivors")
  if (p=="edit") p=stage
  if (p=="tick") {
    check($6=="launch=6" && $7=="sync=6" && $8=="up=0","tick events")
    p=start ? "first" : (drop ? (a ? "resumed" : "after-drop") : "survivors")
  }
  k=spec OFS exposure OFS p
  i=++count[k]
  elapsed[k][i]=val($3)+0
  compile[k][i]=val($5)/1000
}
ENDFILE {
  check(steps==commands && done==1 && visits==1+drop,"incomplete sequence")
  check(frames==(start ? 7 : (drop ? 4 : 2)) && frames==fits,"missing frame")
  check(entries+visits==frames && walks==frames && restores==1,"missing walk or restart evidence")
  check(negative==drop && saves==start+drop && assemblies==saves,"release or checkpoint")
}
END {
  if (failed) exit 1
  print "backend","exposure","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in count)
    printf "%s,%d,%.6f,%.6f\n",k,count[k],median(elapsed[k]),median(compile[k])
}
