#include "heap.h"
#include "mpu.h"
#include "stack_pool.h"
#include "tlsf.h"
#include "os_config.h"

#define ALIGN(x, a) (((x) + ((a) - 1)) & ~((uint32_t)(a) - 1))

extern uint8_t _sheap;
extern uint8_t _eheap;
static heap_block_t *heap_head = 0;
#if defined(OS_HEAP_TLSF)
static tlsf_t tlsf_heap;
#endif

void first_fit_init(void) {
    heap_head = (heap_block_t *)&_sheap;
    heap_head->is_free = 1;
    heap_head->size = (uint8_t *)&_eheap - (uint8_t *)&_sheap - sizeof(heap_block_t);
    heap_head->next = 0;
}

void os_heap_init(void) {
#if defined(OS_HEAP_FIRST_FIT)
    first_fit_init();
#elif defined(OS_HEAP_TLSF)
    tlsf_init(&tlsf_heap);
#else
#error "Select heap allocator"
#endif

    os_stack_pool_init();
}

void *first_fit_malloc(uint32_t size) {
    heap_block_t *current = heap_head;
    uint32_t aligned_size;
    if(mpu_status == 0) {
        aligned_size = ALIGN(size, 8);
    }
    else {
        aligned_size = ALIGN(size, 32);
    }
    while(current != 0) {
        if(current->is_free == 1 && current->size >= aligned_size) {
            if(current->size > aligned_size + sizeof(heap_block_t)) {
                heap_block_t *new = current;
                new = (heap_block_t *)((uint8_t *)current + sizeof(heap_block_t) + aligned_size);
                new->is_free = 1;
                new->size = current->size - aligned_size - sizeof(heap_block_t);
                new->next = current->next;
                current->is_free = 0;
                current->size = aligned_size;
                current->next = new;
            }
            else {
                current->is_free = 0;
            }
            return (void *)((uint8_t *)current + sizeof(heap_block_t));
        }
        current = current->next;
    }
    return 0;
}

void *os_malloc(uint32_t size) {
#if defined(OS_HEAP_TLSF)
    return tlsf_malloc(&tlsf_heap, size);
#elif defined(OS_HEAP_FIRST_FIT)
    return first_fit_malloc(size);
#else
#error "Select heap allocator"
#endif
}

void first_fit_free(void *mem) {
    if(mem == 0) {
        return;
    }
    heap_block_t *block = (heap_block_t *)((uint8_t *)mem - sizeof(heap_block_t));
    block->is_free = 1;
    heap_block_t *current = heap_head;
    while(current->next != 0) {
        if(current->is_free == 1 && current->next->is_free == 1) {
            current->size = current->size + sizeof(heap_block_t) + current->next->size;
            current->next = current->next->next;
        }
        else {
            current = current->next;
        }
    }
}

void os_mfree(void *mem) {
#if defined(OS_HEAP_TLSF)
    tlsf_free(&tlsf_heap, mem);
#elif defined(OS_HEAP_FIRST_FIT)
    first_fit_free(mem);
#else
#error "Select heap allocator"
#endif
}
