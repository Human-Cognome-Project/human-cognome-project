# Phase 4 · Retirement validation

[Request](https://github.com/Human-Cognome-Project/human-cognome-project/issues/476#issuecomment-7992879662) ·
[Parent measurements](MOTION.md#one-native-release-for-9799-slots) ·
[Commands and companion study](RELATIONS.md#evidence-and-reproduction)

**The capacity bitmap is unnecessary for correctness.** My recommendation
for an owned, mutable batch is to check occupations, sort the supplied
tickets by address and reject adjacent duplicates. That keeps work tied
to the request and requires no new persistent state, clearing pass or
separate duplicate table. The [comparison](release_validation.inc)
keeps the bitmap available. This is an experimental recommendation.

## What the host actually touches

The [standalone Linux study](release_host.cpp) keeps 10,240 live claims
and changes the reservation used by the duplicate check. Addresses
`(17 + 7919 × j) mod 10240` scatter the same tickets over those claims.
Only the bitmap scales to a billion addresses. No billion-slot device
arena or billion-entry host directory was allocated.

The storage probe gives libstdc++'s bit vector a fresh anonymous mapping
and records allocator-requested bytes. It queries page residency with
`mincore` immediately after initialization, before checking any ticket
or reading the bits back. It then verifies all bits are clear. Every
backing page was resident, including all 30,518 pages for 125,000,000
bytes. This is page-level evidence on this build. It does not measure
allocator metadata, individual cache lines or a process RSS peak.

[Host results](release-host.csv) give medians of nine runs in
microseconds using ordinary allocations and GCC 13.3. Each timed
validation starts with a prepared request. The separate initialization
timer includes construction and destruction of the zeroed bitmap.
The bitmap validation timer includes those costs. Small samples
approach clock overhead. No other comparison was running.

| Reserved | Bytes | Resident 4 KiB pages | Bitmap, one ticket | Sort, one ticket | Bitmap, 9,799 | Sort, 9,799 |
|---:|---:|---:|---:|---:|---:|---:|
| 10,240 | 1,280 | 1 | 0.038 | 0.029 | 14.753 | 333.568 |
| 65,536 | 8,192 | 2 | 0.082 | 0.026 | 12.625 | 334.777 |
| 1,048,576 | 131,072 | 32 | 1.769 | 0.019 | 15.992 | 327.148 |
| 16,777,216 | 2,097,152 | 512 | 42.364 | 0.020 | 57.162 | 343.285 |
| 1,000,000,000 | 125,000,000 | 30,518 | 36,092.8 | 0.018 | 36,351.6 | 317.832 |

At one billion the median initialization alone took 36.24 ms in
the single-ticket series. The request itself takes 16 bytes per ticket,
up to 156,784 bytes here. Sorting trades O(k log k) comparisons and
the library's logarithmic sorting stack for the bitmap's linear
ticket scan plus a capacity-wide initialization. It can reorder a
refused request too. If caller order must survive, a detached copy
costs another 16k bytes for k tickets on this host. The small dense
case favors the bitmap for shuffled releases. The measurements do
not justify a general crossover rule.

From the comparison source directory, run the host diagnostic alone.

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic release_host.cpp -o "$out/release_host"
"$out/release_host" > "$out/host.csv"
```

## Native release and reconstruction

[The native sweep](release_study.inc) reserves 10,240 or 65,536
occurrence slots at fixed body capacity 65,536, with 10,240 live
mass-five leaves. It retires 1, 31 or 9,799 scattered tickets, restoring
the full population between batches. A separate mixed test uses
#612's original descending request. [Measured phases](release-native.csv)
cover one and two CPU workers and actual CUDA. `correct` runs #612's
bitmap. `ordered` sorts tickets in place. Host validation occurs on
both backends. Timings are single observations with concurrent studies
across settings. They include scheduler noise.

Each accepted batch stages five u64 words per release. One upload,
launch and synchronization suffice. The host then commits debits,
membership and free extents. Staging data remains in its standard
format. Mass and compaction have separate timers, followed by roster
initialization, reconstruction, finish and wake. The two snapshots
are diagnostic only. The CSV separates release bytes from mass and
directory transfers. No timer includes the fresh host reference.

[Refusal tests](motion_study.inc) start with work pending. They
cover a final duplicate, stale ID, mismatched pin, shuffled mixed
definitions, retry, D's last exit, repeated release and a delayed
old ticket after address reuse. Rejection caused no transfer, launch
or synchronization. The observed frame, IDs, pending work, counts,
free extents and mass ledger stayed unchanged. These checks assume
the single owner. Crash recovery after dispatch is outside the test.

At 65,536 reserved slots on CPU 1, one-ticket validation took 3.905 µs
with the bitmap and 0.072 µs with sorting. For 31 scattered tickets
these times were 1.900 and 0.832 µs. For 9,799 they were 18.525 and
445.335 µs. End-to-end removal at the last size took 1.574 and
1.677 ms. Sorting changes host commit order, which can change the
cost of coalescing free extents.

### Original mixed release

The ordered path removed slots 14 through 9,812 after `after_timing`
and preserved the first mixed parent. The 391,960-byte upload and
zero-byte download correspond to one release dispatch and sync on
all three settings. The subsequent single compaction and reconstruction
left 441 live entries, 682 bodies, 440 participants, 11 of 13 fields
rebuilt, 1,710 source reads, 937 vectors and 681 pending bodies.
The untouched high and low words stayed bitwise unchanged and the
reusable range and all survivor identities matched the expected roster.
The largest absolute moment discrepancy was 5.24 × 10⁻⁵.

| Setting | Validate | Stage | Dispatch with transfer and sync | Commit | Removal total | #612 total |
|---|---:|---:|---:|---:|---:|---:|
| CPU 1 | 0.061 | 0.080 | 0.321 | 1.698 | 2.160 | 2.002 |
| CPU 2 | 0.055 | 0.062 | 0.293 | 1.951 | 2.361 | 2.148 |
| RTX 3060 | 0.064 | 0.073 | 0.292 | 1.647 | 2.076 | 2.455 |

All times here are milliseconds. The parent totals come from the
[previous run](motion-trim.csv). The differences in overall cost
are too small and variable to infer a speedup. Capacity-independent
scratch is the reason to consider changing the validator.
