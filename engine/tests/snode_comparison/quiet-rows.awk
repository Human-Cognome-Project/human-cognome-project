# gawk on quiet-rows.sh logs. Derive live relationships from commands
# independently of both packed allocators. Add -v independent=1 for
# quiet-fields.sh. See QUIET-ROWS.md and QUIET-FIELDS.md.
function check(ok,why) {
  if (!ok) {
    print FILENAME,FNR,why > "/dev/stderr"
    failed=1
    exit 1
  }
}
function val(s) { return substr(s,index(s,"=")+1) }
function sample(label,ms,n,c,l,s,u,d,us, k,i) {
  k=backend OFS label
  i=++samples[k]
  elapsed[k][i]=ms+0
  cpu[k][i]=us/1000
  pairs[k]+=n*(n-1)/2
  compilations[k]+=c
  launches[k]+=l
  syncs[k]+=s
  uploads[k]+=u
  downloads[k]+=d
}
function median(a,n) {
  n=asort(a)
  return (a[int((n+1)/2)]+a[int((n+2)/2)])/2
}
function bodies() {return 9+copies+2*opened}
function sources() {return 39+7*copies+9*opened}
function responses() {return 42+7*copies+11*opened}
function rows() {return 2*sources()+responses()}
function fields() {return 12+2*opened}
function declarations() {return 18+6*copies}
function command(s) {order[++commands]=s}
function schedule( id) {
  if (shortStart) return
  if (batch) {
    for (id=25;id<=(recover ? 39 : 35);id+=2) {
      command("group 7 " id)
      if (role!="folded" && !(role=="selection" && id==39))
        command("select " id " . 0 0/1")
    }
    if (recover) {
      command("checkpoint")
      command(role=="selection" ? "select 39 . 0 0/1" : "group 7 41")
      command("drop 25")
      if (role=="group") command("group 7 41")
      command("select " (role=="selection" ? 39 : 41) " . 0 0/1")
    }
  }
  command("tick")
  if (batch) command("checkpoint")
}
# Independent row capacities, including the unchanged 36-lane
# formula. A -check log begins with the surviving copies.
function independent_series( last,folded,reader,id,final,over) {
  check(role~/^(six|short|exact|r(519|520|540|541|569|570|670|672)(-check)?)$/,"unknown series")
  capacity=role=="six" ? 432 : shortStart ? 519 : role=="exact" ? 520 : substr(role,2,3)+0
  slots=capacity==432 ? 6 : capacity==672 ? 36 : capacity<=520 ? 16 : 17
  last=capacity<=520 ? 39 : capacity<670 ? 41 : 45
  folded=capacity==540 || capacity==541
  reader=role~/-check$/
  batch=role~/^r/ && !reader
  over=capacity==519 || capacity==540 || capacity==569 || last==45
  recover=batch && over
  if (reader || shortStart || role=="exact") {
    first=reader && over ? 27 : 25
    for (id=first;id<=last;id+=2) {
      copies++
      owner[id]=1
      if (!folded || id!=last) { opened++; parts[id]=1 }
    }
  }
  if (shortStart) return
  if (batch) {
    for (id=25;id<last;id+=2) {
      command("group 7 " id)
      command("select " id " . 0 0/1")
    }
    if (!folded) command("group 7 " last)
    final=folded ? "group 7 " last : "select " last " . 0 0/1"
    if (recover) {
      command("checkpoint")
      command(final)
      command("drop 25")
    }
    command(final)
  }
  command("tick")
  if (batch) command("checkpoint")
}
BEGIN {OFS=","}
BEGINFILE {
  role=FILENAME
  sub(/^.*\//,"",role)
  shortStart=role=="short"
  commands=steps=saves=published=refused=checked=guard=limit=kept=0
  configs=plans=restarts=starts=installs=edits=ticks=visits=frames=walks=0
  fits=claims=surfaces=done=accepted=admissions=added=0
  copies=opened=0
  generation=1
  rejecting=0
  action=""
  claimRows=common=entries=runtime=tree=states=observed=0
  delete owner
  delete parts
  directions=capacities=verified=0
  if (independent) independent_series()
  else {
    check(role~/^(six|short|exact|(folded|opened|selection|group)(-check)?)$/,"unknown process")
    slots=role=="six" ? 6 : role~/^(folded|opened)/ ? 12 : shortStart || role~/^selection/ ? 16 : 17
    capacity=384+8*slots
    batch=role~/^(folded|opened|selection|group)$/
    recover=role=="selection" || role=="group"
    if (role~/-check$/ || shortStart || role=="exact") {
      copies=slots==12 ? 6 : role=="selection-check" ? 7 : 8
      opened=role=="folded-check" ? 0 : copies
      first=role~/^(group|selection)-check$/ ? 27 : 25
      for (j=0;j<copies;j++) {
        owner[first+2*j]=1
        if (opened) parts[first+2*j]=1
      }
    }
    schedule()
  }
}
/^exchange / {backend=$2 val($3); direct=$2=="direct"}
/^frontier=/ {check($1=="frontier=1" && val($2)==slots,"effective slots"); configs++}
/^V5 / {
  check(val($2)==(shortStart || role=="exact" ? 0 : 1) && $3=="local_tick=0" && val($4)==bodies(),"V5")
  restarts++
}
/^catalogues=/ {
  check($1=="catalogues=3" && $2=="authorized=5" && $3=="starting=5" &&
        val($4)==declarations(),"authorized roots")
  plans++
}
/^walk_slots=/ {
  check($1=="walk_slots=5" && val($2)==4+20*(slots+1) && val($3)==20*(slots+1),"queue size")
  starts++
}
/^capacity rows=/ {
  check(val($2)==capacity && val($3)==8*capacity && $4=="fields=32","configured capacity")
  capacities++
}
/^request / {
  check(substr($0,9)==order[++steps],"command order")
  action=$2
  rejecting=recover && saves==1 && !refused
  if (action=="tick" || action=="checkpoint" || rejecting) next
  generation++
  if (action=="group") {owner[$4]=generation; copies++; added++}
  if (action=="select") {parts[$3]=generation; opened++}
  if (action=="drop") {delete owner[25]; delete parts[25]; copies--; opened--}
}
/^fit / {
  check(!claims && val($4)==bodies() && $5=="self_hits=0","fit")
  claims=val($4)
  claimRows=0
  delete seen
  fits++
}
/^claim / {
  check(claims && !seen[$2]++,"duplicate first claim")
  claimRows++
  if (action=="group" || action=="select" || action=="drop") {
    split($2,path,"/")
    entry=path[1]
    fresh=entry+0>=25 && ($2==entry ? owner[entry] : parts[entry])==generation
    check(val($4)==!fresh,"first claim order")
    if (!fresh) check(val($5)==val($6),"displaced prior claim")
  }
}
/^surface / {check($2~/^minimum=[0-9]/ && val($2)+0>=0,"clearance"); surfaces++}
/^phase / {
  p=label=$2
  move=p=="initial" || p=="edit" || p=="tick"
  check(val($4)==(p=="common" ? 7 : p=="initial" ? 5 : 0),"compilation")
  if (p=="common") common++
  if (p=="runtime") runtime++
  if (p=="tree") tree++
  if (direct) check($8=="up=0" && $9=="down=0","direct transfers")
  if (move) {
    check(!rejecting && claimRows==claims && claims==bodies() && val($6)==(p=="tick" ? 8 : 4) && val($7)==val($6),"native work")
    check(direct || val($9)==8+288*slots,"fit readback")
    if (p=="initial") {installs++; label=role "-initial"}
    if (p=="tick") {
      check(action=="tick" && $8=="up=0","tick")
      ticks++
      label=role "-tick"
    }
    if (p=="edit") {
      check(action~/^(group|drop|select)$/,"edit")
      edits++
      label=role "-" (refused ? "retry-" : independent && rows()==capacity ? "exact-" : "") action
    }
  }
  if (independent && rejecting) {
    check(guard==1 && verified<2 && p==(verified ? "audit" : "observe") &&
          $6=="launch=1" && $7=="sync=1" && $8=="up=0","separate verifying read")
    verified++
    label=role "-verify-" p
  }
  sample(label,val($3),move ? claims : 0,val($4),val($6),val($7),val($8),val($9),val($5))
  if (move) claims=0
}
/^request_ms=/ {check($2=="refused=0","accepted edit"); accepted++}
/^admitted / {
  check($4=="pin=1" && val($5)==owner[$2] && val($3)==(refused ? 6 : copies+5),"root owner")
  admissions++
}
/^bank / {
  check(val($2)==rows() && val($3)==capacity && val($4)==sources() && val($5)==sources() &&
        $6=="contexts=0" && val($7)==responses() && val($8)==bodies() && val($9)==fields(),"row counts")
  frames++
}
/^entries / {
  entries++
  check(val($2)==6+copies && val($3)==declarations(),"live declarations")
  for (j in owner) check($0~(" " j "=[0-9]+/1/" owner[j] "( |$)"),"copy ticket")
}
/^walks / {
  check(val($2)==(2+copies) ",1,1,1,1","users")
  if (ticks) check($3=="launches=1,1,1,1,1","walk launches")
  walks++
}
/^roster / {
  check(val($2)==ticks && val($3)==generation && val($4)==268+5*copies &&
        val($5)==7+2*copies && $6=="pins=5","clock or mass")
}
/^state / {audited=0; states++}
/^audit / {
  split($2,path,"/")
  id=path[1]
  if (id+0<25) next
  check(id in owner,"retired copy")
  child=$2!=id
  check(val($3)==(child ? parts[id] : owner[id]),"claim generation")
  # Per-body response shares to the two independent memberships.
  u=v="-"
  for (j=6;j<=NF;j++) {
    split($j,reading,"@")
    split(reading[1],credit,":")
    if (credit[1]~/^membership\/.*\.mU$/) u=credit[3]
    if (credit[1]~/^membership\/.*\.mV$/) v=credit[3]
  }
  if (!(id in parts)) check(!child && u=="5/6" && v=="2/6","folded shares")
  else if (!child) check(u=="4/6" && v=="-","root shares")
  else if ($2==id "/0") check(u=="1/2" && v=="1/2","child shares")
  else check($2==id "/0/1" && u=="-" && v=="1/1","descendant shares")
  audited++
}
/^work / {observed++; check(audited==copies+2*opened && $6=="saved=0","copy inventory")}
/^visited / {
  check(val($2)==copies+6 && val($3)==declarations() && val($4)==responses() &&
        val($5)==sources(),"tick work")
  visits++
}
/^placement direction unchanged$/ {check(rejecting,"direction check"); directions++}
/^budget / {
  users=copies+2
  check(rejecting && $2=="cached=5" && $3=="live/proposed=" users "/" users ",1/1,1/1,1/1,1/1" &&
        $4=="saves=1" && $5=="compile=0" && $6=="launch=0" && $7=="sync=0" &&
        $8=="up=0" && $9=="down=0","refusal dispatch")
  sample(role "-refusal",val($10))
  guard++
}
/^preserved / && rejecting {
  check($2=="tick=0" && val($3)==generation && val($4)==bodies() &&
        val($5)==fields() && val($6)==6+copies,"refusal state")
  kept++
}
/^refused / {
  if (role=="six" && !independent) check($0=="refused command or capacity, state unchanged","six-lane control")
  else {
    needed=rows()+(action=="group" ? 21 : 29)
    if (fields()==32) {
      check(action=="select" && needed<=capacity,"field-only limit")
      reason="field budget required=34 available=32"
    } else {
      check(needed>capacity && (!independent || needed==capacity+1),"row-only limit")
      reason="row budget required=" needed " available=" capacity
    }
    check(rejecting && kept==1 && guard==1 && $0=="refused " reason,"budget refusal")
  }
  refused++
  rejecting=0
}
/^checkpoint bytes unchanged$/ {checked++}
/^assembly / {
  check($2=="reused=0" && val($3)==copies+6 && $4=="roots=5" && $5=="tools=10" &&
        val($6)==declarations(),"publication")
  published++
}
/^checkpoint saves=/ {saves++; check(val($2)==saves && $3=="refused=0","save")}
/^completed / {check($2=="tick=1" && $3=="pins=5","completion"); done++}
/^centre flag/ {check(0,"centre flag")}
/^snode comparison:/ {
  check(shortStart && $0=="snode comparison: row budget required=520 available=" capacity,"startup diagnostic")
  limit++
}
/^exit=1 checkpoint bytes unchanged leases=0$/ {checked++}
ENDFILE {
  check(common==1 && runtime==1 && tree==1 && states==observed && entries==installs+edits,"trace completeness")
  check(configs==1 && restarts==1 && plans==1 && starts==1 && steps==commands,"startup or commands")
  check(done==!shortStart && installs==done && visits==done && ticks==done && limit==shortStart,"lifecycle")
  check(!claims && fits==installs+ticks+edits && fits==surfaces && fits==frames && fits==walks,"fits")
  check(accepted==edits && admissions==added && saves==batch+recover && saves==published,"edits or saves")
  if (independent) check(capacities==1 && directions==recover && verified==2*recover,"capacity or direction check")
  check(refused==((!independent && role=="six") || recover) && guard==recover && kept==recover &&
        checked==shortStart+recover,"refusal checks")
}
END {
  if (failed) exit 1
  print "backend","phase","samples","median_ms","median_compile_ms","pairs","compiles","launches","syncs","up_bytes","down_bytes"
  PROCINFO["sorted_in"]="@ind_str_asc"
  for (k in samples)
    printf "%s,%d,%.6f,%.6f,%d,%d,%d,%d,%d,%d\n",k,samples[k],median(elapsed[k]),median(cpu[k]),
           pairs[k],compilations[k],launches[k],syncs[k],uploads[k],downloads[k]
}
