#ifndef H_HEAP
#define H_HEAP

#include <stdint.h>

typedef struct heap_block {
    uint32_t size;
    uint8_t is_free;
    struct heap_block *next;
} __attribute__((aligned(32))) heap_block_t;

typedef enum {
    OS_HEAP_FIRST_FIT,
    OS_HEAP_TLSF
} os_heap_allocator_t;

void os_heap_init(os_heap_allocator_t allocator);
void *os_malloc(uint32_t size);
void os_mfree(void *mem);

#endif
