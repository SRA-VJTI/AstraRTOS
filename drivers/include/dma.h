#ifndef DMA_H
#define DMA_H

#include "rcc.h"
#include "gpio.h"

#define DMA_LISR(base) (*(volatile uint32_t *)((base) + 0x00))
#define DMA_HISR(base) (*(volatile uint32_t *)((base) + 0x04))
#define DMA_LIFCR(base) (*(volatile uint32_t *)((base) + 0x08))
#define DMA_HIFCR(base) (*(volatile uint32_t *)((base) + 0x0C))

#define DMA_SxCR(base, s) (*(volatile uint32_t *)((base) + 0x10U + (0x18U * (s))))
#define DMA_SxNDTR(base, s) (*(volatile uint32_t *)((base) + 0x14U + (0x18U * (s))))
#define DMA_SxPAR(base, s) (*(volatile uint32_t *)((base) + 0x18U + (0x18U * (s))))
#define DMA_SxM0AR(base, s) (*(volatile uint32_t *)((base) + 0x1CU + (0x18U * (s))))
#define DMA_SxM1AR(base, s) (*(volatile uint32_t *)((base) + 0x20U + (0x18U * (s))))
#define DMA_SxFCR(base, s) (*(volatile uint32_t *)((base) + 0x24U + (0x18U * (s))))

typedef enum {
    DMA_PERI_TO_MEM,
    DMA_MEM_TO_PERI,
    DMA_MEM_TO_MEM
} dma_dir_t;

typedef enum {
    DMA_WIDTH_8B,
    DMA_WIDTH_16B,
    DMA_WIDTH_32B
} dma_width_t;

typedef enum {
    DMA_LOW,
    DMA_MED,
    DMA_HIGH,
    DMA_VERY_HIGH
} dma_priority_t;

typedef struct {
    uint32_t dma_base;
    uint8_t stream;
    uint8_t channel;
    uint32_t peri_addr;
    uint32_t mem_addr;
    uint16_t count;
    dma_dir_t dir;
    dma_width_t peri_width;
    dma_width_t mem_width;
    uint8_t peri_inc;
    uint8_t mem_inc;
    uint8_t circular;
    dma_priority_t priority;
    uint8_t complete_transfer_interrupt;
    void (*dma_callback)(uint32_t base, uint8_t stream);
} dma_config_t;

void dma_init(uint32_t base);
void dma_config_stream(const dma_config_t *conf);
void dma_start_stream(const dma_config_t *conf);
void dma_stop_stream(const dma_config_t *conf);
int8_t dma_transfer_complete(const dma_config_t *conf);

#endif
