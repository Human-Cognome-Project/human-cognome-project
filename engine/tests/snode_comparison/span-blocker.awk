# Check both attempts on one fresh exposure. Refusals must preserve
# the entire frame through the intervening observation.
function check(ok) {
  if (!ok) {
    print FILENAME ":" FNR ": unexpected " $0 > "/dev/stderr"
    failed=1
    exit 1
  }
}
BEGIN {
  alternating=(test=="second" || test=="lower")
  refuse=(alternating && rule!="replace")
  keep=(test=="touch" && rule!="default")
  passes=refuse ? 48 : alternating ? 3 : keep ? 1 : 2
}
/^request tick$/ {step++; n=0}
/^preserved tick=1 / {check(step==1); observed++}
/^fit / {
  check($4=="claims=6" && $5=="self_hits=0")
  if (step) check($3=="passes=" (step==1 || refuse ? passes : 1))
}
/^return / && step {
  searches=(step==2 && !refuse) ? 0 : refuse ? 24 : alternating ? 2 : 1
  check($2=="searches=" searches && $3=="matches=" (keep && step==1 ? 1 : 0))
  returns++
}
/^cycle / && step {
  replaced=(alternating && step==1 ? 1 : 0)
  check($2=="replacements=" replaced && $3=="rechecks=" replaced)
  cycles++
}
/^pass / {
  check($2==++n)
  if (step==2 && !refuse) next
  check($3=="parent_request=1" && $7=="delta=-1")
  if (alternating && n%2==0) {
    check($4=="parent_fit=1" && $5=="blocker=none" && $6=="child_held=0")
    check($8=="child_request=1.125" && $9=="next_hold=1" && NF==9)
  } else {
    held=(n%2)
    check($4=="parent_fit=" parent && $5=="blocker=13" && $6=="child_held=" held)
    check($8=="child_request=" request && $9=="next_hold=" (keep ? 1 : 0))
    if (held && rule!="default")
      check($10=="trial=" trial && $11=="trial_blocker=13" && $12=="hits=" (test=="upper" ? 3 : 2))
    else check(NF==9)
  }
}
/^preserved tick=0 generation=1 bodies=6 fields=9 queued=4 / {preserved++}
/^refused tick=0$/ {check(refuse && n==48); refusals++}
/^phase tick / {check(!refuse && n==(step==1 ? passes : 1)); commits++}
/^work tick=0 evaluated=0 pending=6 / {initial++}
/^claim 7 / && step==1 {check($6=="accepted=" parent ",0,0"); parents++}
/^claim 7\/0 / && step==1 {
  check($4=="stationary=" (keep ? 1 : 0) && $5=="request=" request ",0,0" && $6=="accepted=" trial ",0,0")
  children++
}
/^claim 13 / && !step {centre=substr($6,10)}
/^claim 13 / && step {check($4=="stationary=1" && $5=="request=" centre && $6=="accepted=" centre); fixed++}
/^claim 9 / && step==1 && test=="second" {check($6=="accepted=1.25,0,0" && $7=="blocker=7/0"); later++}
/^carry 7\/0 0.5,0,0$/ && step==1 {incoming++}
/^carry 7\/0\/1 -0.125,0,0$/ && step==1 {outgoing++}
/^audit 7\/0 claim=1 evaluated=1 pending=1 .*self:2\/2@11.7124996 / && step==1 {history++}
/^claim 7\/0 / && test=="second" && step==2 {
  check($4=="stationary=0" && $5=="request=3.04409719,0,0" && $6=="accepted=3.04409695,0,0")
  moved++
}
/^work tick=1 evaluated=6 pending=5 / {first++}
/^work tick=2 .* pending=5 / {second++}
/^completed / {check($2=="tick=" (refuse ? 0 : 2)); done++}
END {
  if (failed) exit 1
  check(step==2 && done==1 && returns+0==(rule=="default" ? 0 : 2) && cycles+0==(rule=="replace" ? 2 : 0))
  if (refuse) check(refusals==2 && preserved==3 && initial>=4 && !commits)
  else {
    check(commits==2 && observed==1 && parents==1 && children==1 && fixed==2 && first && second)
    if (test=="second") check(incoming==1 && outgoing==1 && later==1 && history && moved==1)
  }
}
