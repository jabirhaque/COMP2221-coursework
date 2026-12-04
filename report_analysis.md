Benchmarking on a 4 MB heap (`n=500`, sizes `16-1039 B`) shows that integrity checking dominates runtime cost. `mm_malloc` averages `7.127 ms` (`p99=7.992 ms`) because splitting free regions computes CRC32 checksums over remaining free spans and traverses block lists, while earlier runs from `128 KB` to `64 MB` confirm latency scales with heap size. `mm_free` averages `0.634 ms` (`p99=1.167 ms`) with a `18.678 ms` peak when coalescing adjacent blocks triggers pattern scrubbing and CRC32 recalculation.

`mm_write` (`2.294 μs` avg) costs roughly twice `mm_read` (`1.046 μs` avg) due to header and payload CRC32 updates on writes. Memory utilisation and fragmentation face overhead from `BlockHeader` metadata, `40`-byte payload alignment padding, and non-split small remainders, though ~264 KB of requested payloads fits easily inside 4 MB without failure.

Fault resilience is strong: 5-byte heap patterns, header/payload CRCs, alignment/bounds checks, and test-suite validation catch corruption and invalid accesses, trading raw speed and extra metadata bytes for tamper detection[^wilson1995].

| Test / workload | Measurement | Observation |
| --- | --- | --- |
| `mm_malloc` avg (4 MB, n=500) | 7.127 ms | Scales with heap size due to split CRC32 hashing |
| `mm_free` max (4 MB, n=500) | 18.678 ms | Spike caused by coalescing, scrubbing, and CRC32 |
| `mm_write` avg (4 MB, n=500) | 2.294 μs | ~2.2x `mm_read` (`1.046 μs`) due to CRC recomputation |
| Peak requested payload (n=500) | ~264.0 KB | ~6.3% of 4 MB heap before header/alignment overhead |
| {@tbl:allocator-results | Measured latency and payload footprint on a 4 MB heap} |  |

The results in [@tbl:allocator-results] highlight the trade-off between integrity verification and allocation latency.