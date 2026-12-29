# Run with gawk from the matrix directory on backend/layout-policy.part.
BEGIN {
  OFS=","
  print "backend,layout,policy,process,ticks,claims,retreats,max_blocker_hits,min_gap,evaluated,pending,wake_attempts,queued,history,initial_walks,common_compile_ms,walk_compile_ms,first_tick_ms,later_min_ms,later_median_ms,later_max_ms,solve_min_ms,solve_median_ms,solve_max_ms,tick_launches,tick_syncs,tick_up_B,tick_down_B,save_ms,restore_ms,cell_B,peak_KiB"
}
function v(word) {return substr(word,index(word,"=")+1)+0}
function stats(a, n) {
  n=asort(a)
  if (!n) return ",,"
  return a[1] OFS (a[int((n+1)/2)]+a[int(n/2)+1])/2 OFS a[n]
}
BEGINFILE {
  split(FILENAME,id,/[/.-]/)
  delete later; delete solve
  n=step=ticks=claims=blocked=hits=total=pending=attempts=queued=history=0
  launch=sync=up=down=compile=0
  gap=1e20
  save=restore=""
}
/^fit / {ms=v($2); n=v($4); count=peak=0}
/^claim .* blocker=/ {count++; if (v($8)>peak) peak=v($8)}
/^surface / {minimum=v($2)}
/^phase common / {common=v($5)/1000}
/^phase initial / {walks=v($4); compile=v($5)/1000}
/^phase edit / {compile+=v($5)/1000}
/^phase save / {save=v($3)}
/^phase restore / {restore=v($3)}
/^phase tick / {
  if (v($4) || v($8)) exit 1
  step=1
  if (++ticks==1) first=v($3)
  else later[ticks]=v($3)
  if (n) {
    solve[ticks]=ms
    claims+=n
    blocked+=count
    if (peak>hits) hits=peak
    if (minimum<gap) gap=minimum
  }
  launch+=v($6); sync+=v($7); up+=v($8); down+=v($9)
}
/^wake / {attempts+=v($2); queued+=v($3); history+=v($4)}
/^work / && step {total+=v($3); pending+=v($4); step=0}
/^completed / {cell=v($4)}
/^sample end / {rss=v($3)}
ENDFILE {
  if (!ticks || step) exit 1
  print id[1],id[2],id[3],id[4],ticks,claims,blocked,hits,(claims ? gap : ""),
        total,pending,attempts,queued,history,walks,common,compile,first,stats(later),
        stats(solve),launch,sync,up,down,save,restore,cell,rss
}
