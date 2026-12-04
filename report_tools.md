## Tools, References, and External Resources

I used *Operating Systems: Three Easy Pieces* (OSTEP) as a conceptual reference for organising heap memory via a doubly linked list of blocks, adapting the free-list structure to track block ordering, coalescing, and alignment offsets in `allocator.c`.[^ostep]

For fault detection, I adapted the IEEE 802.3 CRC-32 checksum algorithm (`calc_crc32`) from online reference material to verify `AllocatorState`, each `BlockHeader`, and block payloads prior to reads, writes, frees, and reallocations.[^ieee8023]

I used Gemini exclusively for design planning and trade-off analysis rather than writing implementation code. During planning, I discussed layout and integrity trade-offs and pushed back against an overly heavy integrity design in favour of a simpler, sufficient approach that Gemini agreed to, as shown below in the screenshot.


![Gemini chat screenshot](gemini.png)