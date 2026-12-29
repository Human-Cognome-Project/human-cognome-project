# gawk -f quiet-branch.awk */{siblings,nested}{,-reuse,-drop,-survivors}
# Native checks derive membership, carry and queue membership from the
# declarations. Check that the requested sequences exercised those cases.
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
function sample(p,ms,c, k,i) {
  k=spec OFS exposure OFS p
  i=++count[k]
  elapsed[k][i]=ms+0
  compile[k][i]=c/1000
}
BEGIN { OFS="," }
BEGINFILE {
  file=FILENAME
  sub(/^.*\//,"",file)
  split(file,r,"-")
  exposure=r[1]
  check(exposure=="siblings" || exposure=="nested","unknown exposure")
  first=(r[2]=="")
  reuse=(r[2]=="reuse")
  drop=(r[2]=="drop")
  last=(r[2]=="survivors")
  check(first || reuse || drop || last,"unknown process")
  order=first ? "branch 21;select 21 . 0 1;tick;checkpoint" :
        reuse ? "tick;drop 5;group 21 23;select 23 . 1;tick;checkpoint" :
        drop ? "tick;drop 21;tick;checkpoint" : "tick"
  commands=split(order,command,";")
  five=first || reuse
  a=!first && !last
  b=drop || last
  stage="initial"
  pairs=initial_pairs=edit_pairs=tick_pairs=0
  steps=visits=frames=fits=walks=entries=restores=saves=assemblies=done=0
  retired=refusals=preserved=catalogues=installs=edits=ticks=requests=0
}
/^exchange / { spec=$2 val($3) }
/^V5 / {
  check(val($2)==(reuse ? 1 : 2) && $3=="local_tick=0","restart clock")
  check(val($4)==(first ? 9 : reuse ? 12 : drop ? 11 : 8),"restart population")
  restores++
}
/^request / {
  check(substr($0,9)==command[++steps],"command order")
  stage=$2
  if ($2=="branch" || $2=="select" || $2=="drop") stage=stage "-" $3
  if ($2=="group") stage="group-23"
  if (stage=="branch-21") a=1
  if (stage=="drop-5") five=0
  if (stage=="group-23") b=1
  if (stage=="drop-21") a=0
}
/^negative select / {
  check(stage=="branch-21" && $0=="negative select 21 . " (refusals ? "0 0/1" : "2") " rejected","invalid path")
  refusals++
}
/^preserved / && stage=="branch-21" {
  check($2=="tick=0" && $3=="generation=2" && $4=="bodies=10" && $6=="queued=6","refusal changed frame")
  preserved++
}
/^state / {
  check(/ 7=parts( |$)/ && / 9=fold( |$)/ && (/ 5=parts/)==five,"base exposure")
  check((/ 21=/)==a && (/ 23=/)==b,"branch roster")
  if (a) check(index($0," 21=" (stage=="branch-21" ? "fold" : "parts")),"21 exposure")
  if (b) check(index($0," 23=" (stage=="group-23" ? "fold" : "parts")),"23 exposure")
  paths=claims=""
  u=v=0
}
/^pose / { paths=paths " " $2 }
/^audit / {
  claims=claims " " $2
  owner=1
  if (first && $2~/^21(\/|$)/) owner=($2=="21" ? 2 : 3)
  if (reuse && $2~/^23(\/|$)/) owner=($2=="23" ? 3 : 4)
  check(val($3)==owner,"claim owner")
}
/^point membership.*\.mU / {
  u++
  if (b) check($0~/ 23:0x1( |$)/,"23 root contribution")
}
/^point membership.*\.mV / {
  v++
  if (b && stage!="group-23") check($0~/ 23:0x1 23\/1:0x1( |$)/,"23 split contribution")
}
/^work / {
  expected=five ? (exposure=="siblings" ? " 5 5/1 5/2" : " 5 5/0 5/0/1") : ""
  expected=expected " 7 7/0 7/0/1 9 11 13"
  if (a) expected=expected (stage=="branch-21" ? " 21" : " 21 21/0 21/1")
  if (b) expected=expected (stage=="group-23" ? " 23" : " 23 23/1")
  check(paths==expected && claims==expected && u==1 && v==1 && $6=="saved=0","active paths or offsets")
}
/^entries / {
  entries++
  check(val($2)==4+five+a+b && val($3)==14+6*five+3*(a+b),"live declarations")
  if (five) check($0~/ 5=0\/1\/1 /,"old lane")
  if (a) check(index($0," 21=" (drop ? 4 : 5) "/4/" (first ? 2 : 1)),"first root lane")
  if (b) check(index($0," 23=" (reuse ? "0/4/3" : drop ? "5/4/1" : "4/4/1")),"replacement lane")
}
/^walks / {
  walks++
  check(val($2)==(2+five) ",1,1" (a+b ? "," (a+b) : ""),"walk users")
  if (stage=="tick") check($3=="launches=1,1,1,1","walk dispatch")
}
/^roster / {
  frames++
  check(val($4)==11+5*five+a+b && val($5)==5+2*(five+a+b),"mass")
  check(val($6)==(a+b ? 4 : 3),"walk count")
  n=split(val($11),pending,",")
  asort(pending)
  check(five ? n==3 && pending[1]==5 && pending[2]==7 && pending[3]==9 :
               n==2 && pending[1]==7 && pending[2]==9,"original queue")
  q=val($14)
  check(a && b ? q=="21,23" || q=="23,21" : q==(a ? "21" : b ? "23" : "-"),"branch queue")
  if (!five) for (j=7;j<=NF;j++) check($j !~ /[=,]5([,/]|$)/,"retired work")
}
/^surface / { check($2~/^minimum=[0-9]/ && val($2)+0>=0,"overlap"); fits++ }
/^visited / { visits++ }
/^negative retired offset rejected / { retired++ }
/^assembly / {
  check($2=="reused=0" && val($3)==(drop ? 5 : 6) && $4=="roots=4" && $5=="tools=9" &&
        val($6)==(first ? 23 : reuse ? 20 : 17),"publication")
  assemblies++
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { done++ }
/^request_ms=/ { check($2=="refused=0","edit refusal"); sample("request-" stage,val($1),edit_compile); requests++ }
# A restart can follow a tick in a different file. Attribute each fit
# to the phase that completed it, never to the last command seen.
/^fit / {
  check(!pairs && $4~/^claims=[0-9]+$/,"fit claims")
  bodies=val($4)
  pairs=bodies*(bodies-1)/2
}
/^phase / {
  p=$2
  if (p=="initial" || p=="edit" || p=="tick") {
    check(pairs>0,"missing fit claims")
    if (p=="initial") initial_pairs+=pairs
    if (p=="edit") edit_pairs+=pairs
    if (p=="tick") tick_pairs+=pairs
    pairs=0
  }
  n=p=="common" ? 7 : p=="initial" ? 4-first : (p=="edit" && stage=="branch-21")
  check(val($4)==n,"compilation")
  if (p=="catalogue") catalogues++
  if (p=="initial") installs++
  if (p=="edit") { edits++; edit_compile=val($5) }
  if (p=="initial" || p=="edit") {
    check($6=="launch=4" && $7=="sync=4","install or edit events")
    p=(p=="initial" ? "initial-" (first ? "base" : r[2]) : stage)
  }
  if (p=="tick") {
    ticks++
    check($6=="launch=7" && $7=="sync=7" && $8=="up=0","tick events")
    p=first ? "first" : reuse ? (five ? "resumed" : "after-reuse") :
      drop ? (a ? "both" : "after-drop") : "survivors"
  }
  sample(p,val($3),val($5))
}
ENDFILE {
  check(!pairs && initial_pairs==(first ? 36 : reuse ? 66 : drop ? 55 : 28),"installation pairs")
  check(edit_pairs==(first ? 111 : reuse ? 136 : drop ? 28 : 0),"edit pairs")
  check(tick_pairs==(first ? 66 : reuse ? 121 : drop ? 83 : 28),"tick pairs")
  check(steps==commands && done==1 && visits==1+reuse+drop,"incomplete sequence")
  check(frames==1+visits+(first ? 2 : reuse ? 3 : drop) && frames==fits,"missing frame")
  check(installs==1 && entries==installs+edits && edits==requests && ticks==visits,"missing phase")
  check(entries+visits==frames && walks==frames && restores==1,"missing walk or restart evidence")
  check(catalogues==first && refusals==2*first && preserved==refusals,"missing admission or refusal")
  check(retired==reuse+drop && saves==1-last && assemblies==saves,"release or checkpoint")
}
END {
  if (failed) exit 1
  print "backend","exposure","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in count)
    printf "%s,%d,%.6f,%.6f\n",k,count[k],median(elapsed[k]),median(compile[k])
}
