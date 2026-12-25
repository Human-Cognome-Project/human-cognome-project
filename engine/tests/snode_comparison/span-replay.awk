# One process per position, entry order and rule. The trace follows
# identity even when 7 and 7/0 move from slots 0 and 1 to 8 and 9.
function check(ok) {
  if (!ok) {
    print FILENAME ":" FNR ": unexpected " $0 > "/dev/stderr"
    failed=1
    exit 1
  }
}
BEGIN {
  low=(test=="changed")
  direct=(first==9 && !low)
  attempt=(rule=="replace" && !direct)
  refuse=(low || (!direct && !attempt))
  changed=(low && attempt)
  passes=direct ? 2 : attempt ? 3 : 48
  parent=first==7 ? 0 : 8
  fit=low ? "0.25" : "0.250000119"
  request=low ? "0.125" : "0.125000119"
  trial=low ? "0.75" : "0.750000119"
  replayCount=attempt ? (first==11 ? 2 : 1) : 0
  initial[7]=0; initial["7/0"]="0.875"; initial["7/0/1"]="-23.375"
  initial[9]="7.5"; initial[11]="-30.125"; initial[13]=low ? "0.5" : "0.500000119"
}
/^claim / && !step {
  check(($2 in initial) && $6=="accepted=" initial[$2] ",0,0")
  delete initial[$2]
}
/^state tick=0 / {
  order=first==7 ? "7=parts 9=fold 11=fold" : first==11 ? "11=fold 7=parts 9=fold" : "9=fold 7=parts 11=fold"
  check($0=="state tick=0 generation=1 " order " 13=fold")
  frames++
}
/^request tick$/ {step++; n=checks=0; fresh=(step==2 && !refuse)}
/^fit / && step {
  check($3=="passes=" (fresh ? 1 : passes) && $4=="claims=6" && $5=="self_hits=0")
  fits++
}
/^return / && step {
  searches=fresh ? 0 : direct ? 1 : attempt ? 2 : 24
  check($2=="searches=" searches && $3=="matches=0")
  returns++
}
/^cycle / && step {
  check($2=="attempts=" (attempt && !fresh ? 1 : 0) && $3=="rechecks=" (fresh ? 0 : replayCount))
  cycles++
}
/^watch / {
  check($2=="parent=7" && $3=="slot=" parent && $4=="child=7/0" && $5=="slot=" (parent+1))
  watches++
}
/^pass / {
  check($2==++n)
  if (fresh) next
  check($3=="parent_request=1" && $7=="delta=-1" && $6=="child_held=" (n%2))
  if (n%2 || direct) {
    check($4=="parent_fit=" fit && $5=="blocker=13" && $8=="child_request=" request && $9=="next_hold=0")
    if (n%2 && rule!="default") check($10=="trial=" trial && $11=="trial_blocker=13" && $12=="hits=2")
    else check(NF==9)
  } else check($4=="parent_fit=1" && $5=="blocker=none" && $8=="child_request=0.875" && $9=="next_hold=1" && NF==9)
}
/^recheck / {
  check(attempt && !fresh && $2==++checks && checks<=replayCount)
  body=checks==1 ? first : 7
  original=body==11 ? "-3.25" : body==9 ? "1.125" : fit
  blocker=body==11 ? "none" : body==9 ? "7/0" : "13"
  different=(changed && body!=11)
  check($3=="body=" body && $4=="slot=" (body==7 ? parent : 0))
  check($5=="original=" original ",0,0" && $6=="blocker=" blocker)
  check($7=="replay=" (different ? "1" : original) ",0,0" && $9=="changed=" (different ? 1 : 0))
  check($8=="blocker=" (different && body==7 ? "none" : blocker))
}
/^first changed=/ {check(changed && $2=="changed=" (first==9 ? 9 : 7)); changes++}
/^replacement changed earlier fit$/ {check(changed); rejected++}
/^unresolved stationary set$/ {check(refuse && !changed); exhausted++}
/^preserved tick=0 generation=1 bodies=6 fields=9 queued=4 / {preserved++}
/^refused tick=0$/ {check(refuse && n==passes && checks==replayCount); refusals++}
/^work tick=0 evaluated=0 pending=6 / {untouched++}
/^replacement committed / {check(!refuse && attempt && step==1 && $3=="tick=1" && $4=="slot=" (parent+1)); accepted++}
/^phase tick / {check(!refuse && n==(fresh ? 1 : passes) && checks==(fresh ? 0 : replayCount)); commits++}
/^(claim |carry |wake |surface )/ && step {check(!refuse)}
/^surface minimum=0$/ && step {gaps++}
/^claim 7 / && step==1 {check($6=="accepted=" fit ",0,0" && $7=="blocker=13"); parents++}
/^claim 7\/0 / && fresh {check($4=="stationary=0" && substr($5,9)==substr($6,10) && NF==6); free++}
/^claim 7\/0 / && step==1 {
  check($5=="request=" request ",0,0" && $6=="accepted=" (direct ? "1.00000024" : trial) ",0,0")
  check($7=="blocker=" (direct ? 9 : 13)); children++
}
/^claim 9 / && step==1 {
  check($6=="accepted=" (direct ? trial : "1.00000024") ",0,0" && $7=="blocker=" (direct ? "13" : "7/0"))
  peers++
}
/^carry 7\/0 / && step==1 {check($3==fit ",0,0"); incoming++}
/^carry 7\/0\/1 / && step==1 {check($3==(direct ? "0.125000238" : "-0.124999881") ",0,0"); outgoing++}
/^audit 7\/0 claim=1 evaluated=1 pending=1 .*self:2\/2@17.4874992 / && step==1 {history++}
/^wake attempts=31 queued=3 history=2$/ {wakes++}
/^preserved tick=1 / {observed++}
/^completed / {check($2=="tick=" (refuse ? 0 : 2)); done++}
END {
  if (failed) exit 1
  check(!length(initial) && frames && step==2 && fits==2 && watches==2 && done==1)
  check(returns+0==(rule=="default" ? 0 : 2) && cycles+0==(rule=="replace" ? 2 : 0))
  if (refuse) {
    check(refusals==2 && preserved==3 && untouched>=4 && !accepted && !commits)
    if (changed) check(rejected==2 && changes==2)
    else check(exhausted==2)
  } else {
    check(commits==2 && accepted+0==attempt && observed==1 && gaps==2 && wakes==2)
    check(parents==1 && children==1 && free==1 && peers==1 && incoming==1 && outgoing==1 && history)
  }
}
