## Allocator Architecture and Integrity Design

The allocator uses a doubly linked list of blocks positioned relative to `heap_a` to manage the caller supplied heap in `allocator.c`. As shown in the image below, `mm_init` detects the 5-byte recurring pattern, stores it in `AllocatorState` at offset 0, and aligns the first payload to a 40-byte boundary (`PAYLOAD_ALIGNMENT`).


![Allocator layout showing AllocatorState, aligned BlockHeader, and payload regions](design.jpeg)
Allocator layout showing AllocatorState, aligned BlockHeader, and payload regions

### Allocation Strategy and Metadata

`mm_malloc` scans blocks from `state.head` using first fit search and splits oversized free blocks while preserving 40-byte payload alignment relative to `heap_a`. Each `BlockHeader` tracks `size`, `prev`, `next`, `free`, `crc32`, and `payload_crc32`. `mm_free` coalesces adjacent free blocks and restores freed payload bytes to the 5-byte pattern using `(baseOffset + i) % 5`.

### Integrity Mechanisms

Integrity relies on IEEE 802.3 CRC-32 checksums (`calc_crc32`) over `AllocatorState`, each `BlockHeader`, and each payload.[^ieee8023] `validate_pointer` checks bounds, 40-byte alignment, and header/payload CRCs before `mm_read`, `mm_write`, `mm_free`, or `mm_realloc` proceed. `mm_read` and `mm_write` also verify non-free status and range bounds (`offset + len <= header.size`) without integer overflow, rejecting invalid requests safely without mutating neighbouring memory.