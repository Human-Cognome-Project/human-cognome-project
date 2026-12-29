# Independent prediction from rollers.json for the first advanced frame.
# The copy and root IDs are text, including the maximum unsigned ID.
function send(k,p,w,m,ordinal) {
  expected["S " k " " p " " (ordinal+0) " " w]++
  expected["R " k " " p " 0 0 " w " " m]++
  mass[k]+=w
  count[k]++
}
function context(k,p,w) {expected["R " k " " p " 0 1 " w " " w]++}
BEGIN {
  line="membership/00.00.00.00.Z6"
  test="membership/00.00.00.00.Z7"
  roller="ordinal/00.00.00.00.Z3"
  for (i=1;i<=3;i++) {
    key=(i==1 ? line : i==2 ? test : roller)
    expected["F " key]++
  }
  # A carriage has two separate uses of the same roller at 0 and 2.
  split("0 5002 " max,carriages," ")
  for (i in carriages) {
    id=carriages[i]
    send(roller,id,3,11,0)
    send(roller,id,3,11,2)
  }
  for (i=1;i<=2;i++) {
    k=(i==1 ? line : test)
    whole=(i==1 || variant=="whole")
    send(k,"0/0",3,3)
    send(k,"0/2",3,3)
    if (whole) {
      send(k,"0/1",5,5)
      context(k,"0",11)
    }
    send(k,"5002",whole ? 11 : 6,11)
    send(k,max,whole ? 11 : 6,11)
  }
  send(line,"99",7,7)
  send(line,"5001/0",2,2)
  send(line,"5001/1",5,5)
  context(line,"5001",7)
}
{
  sub(/\/00000000-0000-0000-0000-000000000000\//,"/")
  if ($2==line || $2==test || $2==roller) expected[$0]--
}
END {
  for (row in expected) if (expected[row]) {
    print "mismatch",expected[row],row > "/dev/stderr"
    failed=1
  }
  if (failed) exit 1
  print variant,"inspection",count[test],mass[test],"line",count[line],mass[line],"roller ordinals",count[roller],mass[roller]
}
