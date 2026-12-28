# TLSF on Astra

Before the implementation of TLSF, Astra ran on a basic first fit allocator, it starts at the beginning (start of the heap) and walks down each allocated block or free block that are too small until it finds the first(free) block that fits. The problem with this is that if a task has been allocating and freeing memory for a while the same request might have to go much further down the list, hence taking a lot more time

this is what made us try and implement TLSF, if we already know the size we need, why start at the beginning of the heap

TLSF stands for Two Level Segregated Fit, in which we group free blocks by size and keep a linked list for each group. The first level picks a size range, and the second level divides it into smaller ranges. In AstraRTOS there are 16 first level rows and eight second level columns per row

the basic idea is to give each free block a `(f, s)` coordinate based on its memory size in bytes. TLSF uses this formula:

```
f = floor(log2(size))
s = floor((size - 2^f) × 2^SLI / 2^f)
```

`f` chooses the power of two range and `s` picks a bucket within that range. Astra uses `SLI = 3`, so there are `2^3 = 8` buckets per row. Coordinates starts at `f = 4` so the actual indices are `(f - 4, s)` , for example a 160 byte free block gets `(f, s) = (7, 2)` and hence goes into `blocks[3][2]`

When a task asks for memory we convert that memoery into coordinates and map it to a starting bucket, if that bucket is empty we move to the next nonempty bucket in the increasing size order and if there are no more buckets then the allocation fails

Two free blocks can map to the same coordinates, each cell in `blocks` holds a pointer to the first free block in that bucket. The block headers contain `next_free` and `prev_free`, which link the rest of the list:

```
blocks[3][2] → block B ↔ block A
```

if B is freed while A is already in the bucket, B goes at the front, the fun thing about this is that they can be anywhere in RAM, when an allocation picks this bucket, it takes B and A becomes the new head

A TLSF block contains the following: 

```c
typedef struct tlsf_block {
    struct tlsf_block *prev_physical;
    uint32_t size_flag;
    struct tlsf_block *next_free;
    struct tlsf_block *prev_free;
} tlsf_block_t;
```

`prev_physical` points to the previous block in memory, `next_free` and `prev_free` link free blocks in the same size bucket. The payload size is `size_flag` with its lowest two bits used for flags, bit 0 says this block is free, and bit 1 says the previous block in memory is free

lets expain with an example

say we start with a 1024 byte heap the first block uses 32 bytes for its header, so it has 992 bytes free and goes into `blocks[5][7]`

1. **Task A calls `os_malloc(100)`** Astra rounds this up to **128 bytes** and starts looking at `blocks[3][0]`, the first free block it finds is the 992 byte block in `blocks[5][7]`, it splits that block and puts the **832-byte remainder** in `blocks[5][5]`
2. **Task B calls `os_malloc(60)`** the request rounds up to **64 bytes**, so the search starts at `blocks[2][0]`, it finds the 832 byte block in `blocks[5][5]` and puts the **736-byte remainder** in `blocks[5][3]`
3. **Task C calls `os_malloc(80)`** the request rounds up to **96 bytes**, so the search starts at `blocks[2][4]`, it finds the 736 byte block in `blocks[5][3]` and puts the **608-byte remainder** in `blocks[5][1]`

each split uses another 32 bytes for the new block's header

## Using TLSF on Astra

we have kept first fit as a build time option so to use tlsf, set `HEAP_ALLOCATOR=tlsf` in `astra.config`, after building implementation behind `os_heap_init()`, `os_malloc()`, and `os_mfree()` are changed to your specified config

The original implementation is in [TLSF: A New Dynamic Memory Allocator for Real-Time Systems](https://www.researchgate.net/publication/4080369_TLSF_A_new_dynamic_memory_allocator_for_real-time_systems)
