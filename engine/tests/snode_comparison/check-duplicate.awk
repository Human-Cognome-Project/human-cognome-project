# Both trees expanded. Compare matching paths, including the private
# revision pins, without printing any publication or revision IDs.
function check(ok) {
  if (!ok) {
    print FILENAME,FNR,"independent occurrence check failed",$1 > "/dev/stderr"
    failed=1
    exit 1
  }
}
function entry(path) {sub(/\/.*/,"",path); return path}
function selected(path) {return entry(path)==original || entry(path)==hot}
ARGIND==1 && FNR>1 && selected($1) {
  claim[$1]=$2
  next
}
ARGIND==2 && $1=="A" {
  check(!used[$3]++)
  slot[$2]=$3
  radius[$2]=$4
  next
}
ARGIND==3 && $1=="F" {
  active=$2
  sub(/\/00000000-0000-0000-0000-000000000000\//,"/",active)
  next
}
ARGIND==3 && $1=="S" && active==field && selected($2) {
  print "source row",++i,$2,"ordinal=" $3,"weight=" $4
  shares[entry($2)]+=$4
  next
}
ARGIND==3 && $1=="B" && selected($2) {
  path=$2
  sub(/^B [^ ]+ /,"")
  binding[path]=$0
  next
}
END {
  if (failed) exit 1
  check(shares[original]>0 && shares[original]==shares[hot])
  for (id in claim) {
    peer=(entry(id)==hot ? original : hot) substr(id,length(entry(id))+1)
    check((peer in claim) && (id in binding) && binding[id]==binding[peer])
    check(slot[id]!=slot[peer] && radius[id]>0 && radius[id]==radius[peer])
    check(claim[id]!=claim[peer])
    # The fixture uses positive normal FP32 radii.
    r=(1+radius[id]%8388608/8388608)*2^(int(radius[id]/8388608)-127)
    print id,"slot=" slot[id],"first_claim=" claim[id],"radius=" r
  }
  check(length(claim)==length(binding) && length(claim)>2)
}
