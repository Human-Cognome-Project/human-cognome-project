#!/usr/bin/env bash
set -euo pipefail
snapshot=$1
expected=4408fd55e8884efa6a1b575b7e317aea17bdea922b09fab193cf9f7f65456dc8
read -r actual _ < <(sha256sum "$snapshot")
[[ $actual == "$expected" ]]
printf 'snapshot\t%s\n' "$actual"

gzip -dc "$snapshot" | awk -F '\t' '
BEGIN {
  OFS="\t"
  codes["{00,00,00,03,Zm}"]; codes["{00,00,00,03,X2}"]
  codes["{00,00,00,1G,Oo}"]; codes["{00,00,00,10,00}"]
  bytes["{00,00,00,00,34}"]; bytes["{00,00,00,00,36}"]
  bytes["{00,00,00,00,3K}"]; bytes["{00,00,00,00,3T}"]
  bytes["{00,00,00,00,3Z}"]; bytes["{00,00,00,00,3k}"]
  bytes["{00,00,00,00,4d}"]; bytes["{00,00,00,00,4s}"]
  widths["{00,00,01,00,04}"]; widths["{00,00,01,00,05}"]
}
function address(s) { gsub(/[{}]/,"",s); gsub(/,/,".",s); return s }
/^COPY public[.]/ {
  split($0,words," "); table=words[2]; next
}
/^\\[.]$/ { table=""; next }
table=="public.token" && ($1 in codes || $1 in bytes || $1 in widths ||
   ($2 ~ /^00[.]00[.]00[.]00[.]0[0-9A-F]$/ && $3 ~ /^[0-9A-F]$/)) {
  print "token", $2, $3, $4
}
table=="public.token_parent" && ($1 in codes || $1 in bytes) {
  print "parent", address($1), $2, address($3), $4
}
table=="public.member_of" && $1 in codes { print "member_of",address($1),address($2) }
table=="public.members" && $1 in widths && $2 in codes { print "members",address($1),address($2) }
'
