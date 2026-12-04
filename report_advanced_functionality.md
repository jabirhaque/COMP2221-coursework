## Advanced Functionality: Dynamic Resizing with `mm_realloc`

To support dynamic resizing of existing allocations without manual allocate-copy-free sequences, I implemented the optional `mm_realloc` function in `allocator.c`. Because the core allocator does not expose a public reallocation routine, `mm_realloc` provides a single entry point that validates inputs, preserves existing payload data up to the smaller of the old and new sizes, and releases the prior allocation cleanly.

### Design and Safety Guarantees

`mm_realloc` reuses the existing allocator interface so all integrity and alignment rules remain consistent:

* **Null and zero-size handling:** A `NULL` pointer delegates directly to `mm_malloc(size)`, while a non-null pointer with `size == 0` is rejected (`NULL`) rather than silently freeing or returning an invalid block.
* **Integrity and no-op fast path:** `validate_pointer(ptr)` checks bounds, 40-byte alignment relative to `heap_a`, and header/payload CRC-32 checksums before reading `header.size`. If `header.size == size`, `ptr` is returned immediately without unnecessary reallocation or copying.
* **Safe migration:** A new payload is allocated via `mm_malloc(size)` before `mm_free(ptr)` is called. If allocation fails, the original pointer remains valid and untouched; otherwise, `copy_len = min(size, header.size)` bytes are transferred with `mm_write` (updating the new block's payload and header CRCs) and the old block is freed and scrubbed with the 5-byte heap pattern.

### Trade-Offs and Limitations

Allocating a separate block and copying `copy_len` bytes is straightforward and preserves integrity checks, but incurs $O(n)$ copy overhead on growth/shrinkage and temporary peak heap usage during migration rather than attempting in-place expansion or shrinking.