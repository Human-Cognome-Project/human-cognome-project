# gawk -f quiet-roster.awk */{related,add,both,survivor}
# One directory per configuration. Read the study logs, excluding strict.
function check(ok, why) {
  if (!ok) {
    print FILENAME, FNR, why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function value(word) { return substr(word,index(word,"=")+1) }
function median(a, n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
BEGIN {
  OFS=","
  active="7,7/0,7/0/1,9,11"
  direct["add"]="7,7/0,9,11,17"
  direct["related"]="5," active
  direct["combined"]="5," active ",17"
  direct["drop"]=active ",17"
}
BEGINFILE {
  role=FILENAME
  sub(/^.*\//,"",role)
  fresh=(role=="related" || role=="add")
  check(fresh || role=="both" || role=="survivor","unexpected study")
  stage=fresh ? "start" : role
  edits=idle=step=completed=surfaces=frames=saves=0
  spec=carry=""
}
/^exchange / { spec=$2 value($3); all=($4=="all") }
/^request (related|add|drop) / {
  stage=($2=="related" && role=="add") ? "combined" : $2
  check(stage==(edits ? "combined" : (fresh ? role : "drop")),"edit order")
  if (fresh) check(idle==1 && (!edits || step==2),"edit timing")
  edits++
  step=0
}
(stage=="drop" || stage=="survivor") && /^(state|pose|point|claim|audit) / {
  check($0 !~ / 5([=: ]|$)/,"retired occurrence")
}
/^surface / {
  check($2 ~ /^minimum=[0-9]/ && value($2)+0>=0,"overlap")
  surfaces++
}
/^phase / {
  label=$2
  if (label=="edit") {
    check(value($4)==(stage=="add"),"edit compilation")
    label=stage
  } else if (label=="tick") {
    check($4=="compile=0","tick compilation")
    step++
    label=stage (stage=="start" ? "-tick" : "-tick" step)
  } else if (label=="initial") {
    check(value($4)==(fresh ? 3 : 4),"initial walks")
    label=stage "-initial"
  }
  k=spec OFS label
  i=++count[k]
  elapsed[k][i]=value($3)+0
  compile[k][i]=value($5)/1000
}
/^carry 7\/0\/1 / { carry=$3 }
/^roster / {
  frames++
  big=(stage!="start" && stage!="related")
  five=(stage=="related" || stage=="combined" || stage=="both")
  check(value($4)==11+256*big+five && value($5)==5+five && value($6)==3+big,"mass or walk count")
  live=(five ? "5," : "") active
  loaded=live ",13" (big ? ",17" : "")
  if (!step) {
    edit=(stage in direct)
    check($8=="evaluated=-" && value($7)==(edit ? direct[stage] : "-"),"direct notices")
    check(value($9)==(fresh && edit ? direct[stage] : loaded),"initial or edited work")
  } else if (stage=="start") {
    if ($10=="idle=1") {
      idle++
      check($9=="pending=-" && value($8)==(all ? loaded : "-"),"idle work")
      for (j=11;j<=14;j++) check(value($j)=="-","idle queue")
    }
  } else if (step==1) {
    check(value($8)==(all || !fresh ? loaded : live (big ? ",17" : "")),"first evaluations")
    if (stage=="add" || stage=="related")
      check(carry!="" && (carry=="0,0,0")==(stage=="related"),"grandchild carry")
  }
  carry=""
}
/^checkpoint saves=1 refused=0$/ { saves++ }
/^completed / { completed++ }
ENDFILE {
  check(completed==1 && frames==surfaces && frames>1,"incomplete study")
  check(edits==(role=="add" ? 2 : role!="survivor") && step==(role=="related" ? 2 : 1),"missing command")
  check(saves==(role=="add" || role=="both"),"checkpoint count")
}
END {
  if (failed) exit 1
  print "backend","phase","samples","median_ms","median_compile_ms"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in count)
    printf "%s,%d,%.6f,%.6f\n",k,count[k],median(elapsed[k]),median(compile[k])
}
