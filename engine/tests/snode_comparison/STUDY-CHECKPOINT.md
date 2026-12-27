# Versioned Hot membership in the retained CPU study

[Phase 4 request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-8125668502)
from [#642 at 6d8f91d3](https://github.com/Human-Cognome-Project/human-cognome-project/commit/6d8f91d3f56ef355db173016aa370bf049968a28)
· [Test driver](check-study.sh) · [First observations and comparisons](study-checkpoint-trace.txt)

**A removed entry stayed absent through normal startup.** Both reduced
files were 61,088 bytes. Each reopened with 2,132 entries and 2,135
bodies, yet the first lacked 1 and the second lacked 2. The receiver
identified the survivor and restored its folded shares in each case.
Entry 465 kept its root, 0, 0/0 and 0/1. The receiver took no commands
before the first observation.

## Reproduce

Use the [full catalogue and comparison build](LIVE-CATALOGUE.md#reproduce).
Set `CPU` to the absolute comparison build path. Export the trusted
`HCP_RETAINED_WARM_CONTEXT` and `HCP_WARM_TEST_CONNINFO` for the
dedicated idle Warm fixture with PostgreSQL 16 statistics enabled.
From this checkout with a fresh output directory run

```bash
cmake --build "$CPU" -j2 --target snode_cost
engine/tests/snode_comparison/check-study.sh "$CPU" "$private/study"
```

For the same first removal interactively, use a fresh private directory
and the same settings. The sample IDs are specific to this publication.

```bash
umask 077
source "$CPU/engine-env.sh"
unset HCP_CORE_TEST_CONNINFO HCP_LING_TEST_CONNINFO
run=("$CPU/snode_cost" 1 exchange retained)
printf '%s\n' 'select 465 . 0 0/0 0/1' tick 'drop 1' 'checkpoint a.study' quit | "${run[@]}"
mkdir receiver
cp a.study hcp-template-*.json receiver/
cd receiver
printf '%s\n' tick 'add 1' 'checkpoint b.study' quit | "${run[@]}" a.study
"${run[@]}" b.study </dev/null
```

The complete driver selects the two folded neighbours from the actual
post-startup observation. It saves a complete study and a legacy V5
control, drops 1, saves, re-admits 1, drops 2 and saves again. Each
startup audit checks all native rows before `ready`. It also checks
the first removal in a fresh directory containing just the study and
the standard manifest. The clock starts locally at zero. After one tick
and re-admission, every surviving pose remained unchanged by the edit.
The resulting study reopened in a new process.

## First observations

| Startup | Entries | Bodies | Shared | Local | Sources | Reads |
|---|---:|---:|---:|---:|---:|---:|
| Initial folded | 2,133 | 2,133 | 2,176 | 0 | 6,656 | 6,656 |
| Full expanded study and legacy V5 | 2,133 | 2,136 | 2,183 | 2 | 13,363 | 13,369 |
| 1 absent, 2 folded | 2,132 | 2,135 | 2,182 | 2 | 13,356 | 13,362 |
| 2 absent, 1 folded | 2,132 | 2,135 | 2,182 | 2 | 13,356 | 13,362 |
| Re-admitted after tick | 2,133 | 2,136 | 2,183 | 2 | 13,363 | 13,369 |

Each reduced study had zero overlaps across 2,278,045 pairs. The minimum
gap was 8.54089421e−9. The complete studies had 2,280,180 clear pairs
each. All reopened poses matched the saved words. Native ordered sources,
ordinals, recipient roles, exact weights, units, pins and field identities
matched the writer. The audit also rewalked the declarations independently.
Centres passed the FP32 bound using each candidate's positions. The reduced
tick checked all 2,135 raw targets.

The first bitmap bytes were `ff`, `fe` and `fd` in the full, first
and second saves. All other bytes agreed. The bitmap consumed 267 bytes
of the 534 bytes added to the full 60,582-byte legacy control.
The driver checked refusal of missing poses, physical and disclosure
rows for absent entries, omitted and short bitmaps, a wrong length,
nonzero padding, a mismatched reference and a bitmap swap with a stale
digest. The semantic cases had valid outer checksums. All refused before
input. An attempted overwrite preserved the earlier checkpoint, active
poses, claims and ordered relationships.

[Database checks](roster-check.sh) compared row digests, counts and
write counters for all 26 reference tables on the isolated Warm fixture.
No reference content changed and no publication occurred. The 15
temporary lease inserts had 15 matching releases with none left open.
The [trace](study-checkpoint-trace.txt) contains sanitized observations
and local comparison hashes. Keep raw private data outside Git.

## Checkpoint boundary

[The experimental codec](study_checkpoint.inc) writes one Linux
comparison file. Its first four newline-terminated lines contain
`HCP-SNODE-STUDY-1`, the exact owner and selection/revision IDs,
the standard template digest and the reference entry and bitmap byte
counts. The bitmap follows in binary. Bit `i % 8` of byte `i / 8`
records the presence of the entry at index `i` of the pinned selection.
The bitmap derives from committed Hot entry IDs. Neither slots nor
definition IDs determine addresses. Unused high bits must be zero.

The ordinary packed writer supplies the remaining position and disclosure
payload. An outer SHA-256 digest covers the framing, binding, bitmap and
entire payload. The existing manifest also binds the reference selection
order, structure and tool revisions. The reader first acquires the
configured ticket. No checkpoint supplies authority. File checksums
detect corruption. They do not authenticate untrusted studies.

The packed codec requires a complete projection. It receives aggregate
placeholders for absent entries solely to encode disclosures and check
coverage. They emit no disclosures or positions. On restore the owner
filters the reference selection by membership before applying disclosures.
It rejects any active or disclosed row for an absent entry, validates
coverage and requires exactly the active poses of each present entry.
Only the reduced selection enters native field resolution or placement.

The path-based packed codec uses temporary private storage. Saving
stages files beside the destination, publishes the unchanged manifest
and links a sealed checkpoint without overwriting any existing path.
Reading stages the inner bytes and a copy of the named manifest in a
private temporary directory. Neither the recovery file nor the separate
[#642 Hot witness](HOT-ROSTER.md) is needed. Temporary files are cleaned
on normal return or exception. The experiment assumes Linux hard links,
a writable temporary directory and enough memory for the packed bytes.

`checkpoint` selects this experimental format for both complete and
reduced studies. `checkpoint-v5` retains the original save control.
Legacy V5 startup passes the ordinary composed submission check and
still requires all entries. The [earlier failure case](HOT-ROSTER.md)
remains a negative control. The comparison rebuilds first claims and
resolved relationships. It does not persist prior motion, generator
state, hidden offsets or claim ages. Later motion can differ.
Production format and shared API decisions remain open.

<details>
<summary>Additional host check of bit order</summary>

This isolated codec check exercised all 511 nonempty subsets of nine
unsorted IDs, including a byte boundary. Each synthetic declaration
used the same placeholder object key. Only the entry sequence reaches
the bitmap functions. This check uses no database or solver.

```bash
set -e
scratch=$(mktemp -d)
{
  printf '%s\n' '#include "comparison.h"' '#include <set>' '#include <iostream>' 'using namespace comparison;'
  sed -n '/^std::string encode(/,/^\/\/ The existing packed/{ /^\/\//d;p; }' engine/tests/snode_comparison/study_checkpoint.inc
  cat <<'CPP'
int main() {
  warm::Bundle pin;
  for (Count id:{31,7,5,33,15,9,11,18,19}) {
    pin.selections.push_back({id,warm::Exposure::Aggregate,{}});
    pin.structural_occurrences.push_back({{id,{}},{},0});
  }
  for (unsigned code=1;code<512;code++) {
    std::set<Count> present;
    for (int j=8;j>=0;j--) if (code&(1<<j)) present.insert(pin.selections[j].entry);
    auto mask=encode(pin,present);
    require(mask.size()==2 && (unsigned char)mask[0]==(code&255) &&
            (unsigned char)mask[1]==code/256 && decode(pin,mask)==present,"codec order");
  }
  std::cout<<"511 nonempty memberships in unsorted reference order passed"<<std::endl;
}
CPP
} > "$scratch/order.cpp"
clang++-15 -std=c++17 -O2 -Wall -Wextra -Werror -Iengine/tests/snode_comparison -Ikernels/database "$scratch/order.cpp" "$CPU/libwarm_values.a" -o "$scratch/order"
"$scratch/order"
```

</details>
