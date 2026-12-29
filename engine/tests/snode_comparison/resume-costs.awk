# gawk -f resume-costs.awk {bulk1,bulk2,direct1,direct2,cuda2}/{local,stable}-{v5,offsets,history,both}.{writer,middle,final}
BEGIN {
  OFS=","
  print "backend,layout,variant,process,acquire_ms,reconstruct_ms,restore_ms,rebuild_ms,compile_ms,walks,owner_restore_ms,owner_compile_ms,owner_up_B,late_ms,add1_ms,add1_compile_ms,add2_ms,exposure_median_ms,drop_ms,sources_ms,assemble_ms,prepare_ms,intent_ms,publish_ms,verify_ms,register_ms,resolve_ms,save_ms,owner_save_ms,ticks,first_ms,later_median_ms,observe_median_ms,audit_median_ms"
}
function val(s) {return substr(s,index(s,"=")+1)+0}
function median(a, n) {
  n=asort(a)
  if (n) return (a[int((n+1)/2)]+a[int(n/2)+1])/2
  return ""
}
BEGINFILE {
  delete time; delete compilation; delete later; delete expose; delete observe; delete audit
  ticks=adds=0
  owner_up=""
  split(FILENAME,part,/[/.-]/)
}
/^request / {op=$2}
/^phase |^manager / {
  key=$2
  ms=val($3)
  if (key=="tick") {
    if (++ticks==1) first=ms
    else later[ticks]=ms
  } else if (key=="edit") {
    if (op=="select") expose[FNR]=ms
    else if (op=="add") key=op (++adds)
    else key=op
  } else if (key=="observe") observe[FNR]=ms
  else if (key=="audit") audit[FNR]=ms
  else if (key=="initial") walks=val($4)
  else if (key=="owner_restore") owner_up=val($8)
  time[key]+=ms
  if ($1=="phase") compilation[key]+=val($5)/1000
}
ENDFILE {
  if (ticks!=38 && ticks!=32 && ticks!=16) exit 1
  print part[1],part[2],part[3],part[4],time["acquire"],time["reconstruct"],time["restore"],
        time["runtime"]+time["tree"]+time["common"]+time["initial"],
        compilation["initial"]+compilation["common"],walks,time["owner_restore"],
        compilation["owner_restore"],owner_up,time["late"],time["add1"],compilation["add1"],
        time["add2"],median(expose),time["drop"],time["source"],time["assemble"],time["prepare"],
        time["intent"],time["publish"],time["verify"],time["register"],time["resolve"],time["save"],
        time["owner_save"],ticks,first,median(later),median(observe),median(audit)
}
