# gawk -f quiet-edits.awk */{reuse,reused,blocked,fitted}
# Check the two independent branches from the second save. Pin numbers
# below refer to this restored fixture. The order within a queue may vary.
function check(ok,why) {
  if (!ok) {
    print FILENAME, FNR, why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function value(word) { return substr(word,index(word,"=")+1) }
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
BEGIN {
  OFS=","
  ticks["reuse"]=2
  ticks["reused"]=ticks["fitted"]=1
  ticks["blocked"]=0
}
BEGINFILE {
  role=FILENAME
  sub(/^.*\//,"",role)
  check(role in ticks,"unknown branch")
  writer=(role=="reuse" || role=="blocked")
  stage="initial"
  edits=steps=frames=surfaces=saves=done=negative=0
  retired=admissions=walks=restores=published=seeds=0
  entry=writer ? 17 : (role=="reused" ? 23 : 16)
  accepted=""
}
/^exchange / { spec=$2 value($3) }
/^V5 / {
  restores++
  check($3=="local_tick=0" && value($2)==(writer ? 1 : (role=="reused" ? 2 : 0)),"saved tick")
}
/^request (drop|add) / {
  check(writer && steps==edits,"edit timing")
  entry=($2=="drop" ? 0 : $3+0)
  check(entry==(role=="blocked" ? 16 : (edits ? 23 : 0)),"unexpected edit")
  stage=entry ? "add-" entry : "drop-17"
  edits++
}
/^request tick$/ { steps++; stage=role "-tick" steps }
/^retired 17 owner=1$/ { retired++ }
/^admitted / {
  check($2==entry && $4=="pin=4" && value($5)==(entry==23 ? 3 : 2) &&
        value($6)==(entry==16),"fresh admission")
  admissions++
}
/^surface / {
  check($2 ~ /^minimum=[0-9]/ && value($2)+0>=0,"overlap")
  surfaces++
}
/^claim 16 / && stage=="add-16" {
  check($5=="request=16,1,0" && $7=="blocker=17" && $6!="accepted=16,1,0","blocked seed")
  seeds++
  accepted=value($6)
}
/^pose 16 / && stage=="add-16" {
  published++
  check(accepted==$3,"incorrect fitted publication")
}
/^claim 23 / && stage=="add-23" {
  seeds++
  check($5=="request=23,1,0" && $6=="accepted=23,1,0" && NF==6,"free seed")
}
/^(state|pose|claim|point|audit) / && (entry==0 || entry==23) {
  check($0 !~ / 17([=: ]|$)/,"stale occurrence")
}
/^walks / {
  walks++
  check(value($2)=="2,1,1," (entry==16 ? 2 : (entry==0 ? 0 : 1)),"cached counts")
  if (stage~/tick/) check(value($3)=="1,1,1," (entry!=0),"dispatch")
}
/^roster / {
  frames++
  check(value($4)==(entry==16 ? 523 : (entry ? 267 : 11)) && $5=="mV=5" && $6=="pins=4","mass or cache")
  if (!entry) check($14=="q4=-","idle walk queued")
  if (stage=="add-23") check($14=="q4=23","reused walk queue")
  if (stage=="add-16") check($14=="q4=16,17" || $14=="q4=17,16","shared walk queue")
}
/^negative stale dispatch rejected pin=4$/ && stage=="reuse-tick1" { negative++ }
/^negative unfitted publication rejected entry=16$/ && stage=="add-16" { negative++ }
/^phase / {
  p=$2
  if (p=="edit" || p=="tick") p=stage
  check(value($4)==($2=="common" ? 7 : ($2=="initial" ? 4 : 0)),"unexpected compilation")
  if ($2=="tick") check(value($6)==(entry ? 7 : 6) && $8=="up=0","tick dispatch or upload")
  k=spec OFS p
  i=++count[k]
  elapsed[k][i]=value($3)+0
  compile[k][i]=value($5)/1000
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { done++ }
ENDFILE {
  check(done==1 && steps==ticks[role] && saves==writer && negative==writer,"incomplete branch")
  check(edits==(role=="reuse" ? 2 : writer) && frames==1+steps+edits && surfaces==frames,"missing fit")
  check(restores==1 && walks==frames,"missing restore or dispatch")
  check(retired==(role=="reuse") && admissions==writer,"missing ownership change")
  check(seeds==writer && (role!="blocked" || published),"missing fit witness")
}
END {
  if (failed) exit 1
  print "backend","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in count)
    printf "%s,%d,%.6f,%.6f\n",k,count[k],median(elapsed[k]),median(compile[k])
}
