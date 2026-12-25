# gawk -f quiet-groups.awk */{19,5}{,-direct,-fold,-direct-survivors,-fold-survivors}
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function val(word) {return substr(word,index(word,"=")+1)}
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
BEGIN { OFS="," }
BEGINFILE {
  file=FILENAME
  sub(/^.*\//,"",file)
  parts=split(file,run,"-")
  id=run[1]
  branch=(parts==2)
  survivors=(parts==3)
  check((id==5 || id==19) && (parts==1 || run[2]~/^(direct|fold)$/) &&
        (parts<3 || (survivors && run[3]=="survivors")),"unknown study")
  fold=branch && run[2]=="fold"
  group=branch ? id : 0
  exposed=branch
  stage="initial"
  ticks=edits=saves=frames=fits=done=negative=offsets=disclosures=0
  retired=owners=assemblies=0
  slot=-1
}
/^exchange / { spec=$2 val($3) }
/^request group / {
  check(!group && !survivors && (branch ? retired && ticks==2 && $3==9 && $4==23 :
                                         !ticks && $3==7 && $4==id),"group order")
  group=$4
  exposed=0
  stage=branch ? "reuse" : "admit"
}
/^request select / {
  check(group && $3==group,"select occurrence")
  exposed=NF>3
  if (exposed) check($4=="." && $5=="0" && $6=="0/1","disclosure paths")
  else check(fold && ticks==1,"unexpected fold")
  stage=exposed ? (branch ? "redisclose" : "disclose") : "fold"
}
/^request drop / {
  check(branch && $3==id && ticks==1 && exposed!=fold && offsets==2*fold,"removal order")
  retired=1
  group=exposed=0
  stage=fold ? "drop-folded" : "drop-exposed"
}
/^request tick$/ {
  ticks++
  if (branch) stage=(ticks==1 ? "resumed" : (ticks==2 ? "after-drop" : "replacement"))
  else stage=survivors ? "survivors" : "exposed"
}
/^claim / && (stage=="disclose" || stage=="redisclose") {
  if ($2==group || $2==group "/0" || $2==group "/0/1") {
    check(val($5)==group ",1,0","disclosure inherited pose or offset")
    if ($2==group) check($4=="stationary=1" && val($6)==val($5),"root moved")
    else disclosures++
  }
}
/^surface / { check($2~/^minimum=[0-9]/ && val($2)+0>=0,"overlap"); fits++ }
/^state / {
  check(/ 7=parts( |$)/ && / 9=fold( |$)/,"original exposure changed")
  if (group) check(index(" " $0 " "," " group (exposed ? "=parts " : "=fold ")),"group exposure")
}
/^entries / {
  check(val($2)==(group ? 6 : 5) && val($3)==(group ? 21 : 15),"roster size")
  for (j=4;j<=NF;j++) {
    split($j,h,/[=\/]/)
    if (h[1]==7 || h[1]==9) check(h[3]==1 && h[4]==1,"original ownership")
    if (h[1]==group) {
      owners++
      if (slot<0) slot=h[2]
      check(h[2]==slot && h[3]==1 && h[4]==(branch ? (retired ? 3+fold : 1) : 2),"lane reuse")
    }
  }
}
/^walks / {
  check(val($2)==(group ? "3,1,1,1" : "2,1,1,1"),"shared traversal")
  if (NF>2) check(val($3)=="1,1,1,1","walk launches")
}
/^roster / {
  frames++
  check(val($4)==(group ? 272 : 267) && val($5)==(group ? 7 : 5) && $6=="pins=4","membership")
  if (group && ($8=="evaluated=-" || stage=="disclose" || stage=="redisclose"))
    check(("," val($11) ",") ~ ("," group ","),"missing group lane")
  if (retired || survivors) for (j=7;j<=NF;j++)
    check($j !~ ("[=,]" id "([,/]|$)"),"stale work")
}
/^saved [0-9]/ {
  check(fold && stage=="fold" && ($2==id "/0" || $2==id "/0/1"),"stale offset")
  offsets++
}
/^negative retired offset rejected / { negative++ }
/^assembly / { assemblies++; check(val($3)==(branch ? 5 : 6) && $4=="roots=4" && val($6)==(branch ? 15 : 21),"assembly") }
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { done++ }
/^phase / {
  p=$2
  if (p=="edit") edits++
  check(val($4)==(p=="common" ? 7 : (p=="initial" ? 4 : 0)),"unexpected compilation")
  if (p=="tick") check($6=="launch=7" && $8=="up=0","tick events")
  if (p=="tick" || p=="edit") p=stage
  k=spec OFS p
  n=++count[k]
  elapsed[k][n]=val($3)+0
  compile[k][n]=val($5)/1000
}
ENDFILE {
  check(done==1 && saves==!survivors && ticks==(branch ? 3 : 1),"incomplete study")
  check(edits==(branch ? 3+fold : (survivors ? 0 : 2)) && frames==1+edits+ticks && fits==frames,"frames")
  check(assemblies==saves && owners==(branch ? 3+fold : (survivors ? 0 : 2)),"ownership evidence")
  check(negative==branch && retired==branch && disclosures==(survivors ? 0 : 2),"ownership controls")
}
END {
  if (failed) exit 1
  print "backend","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in count)
    printf "%s,%d,%.6f,%.6f\n",k,count[k],median(elapsed[k]),median(compile[k])
}
