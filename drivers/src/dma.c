#include "dma.h"

#define NVIC_ISER2 (*(volatile uint32_t *)0xE000E108U)
#define NVIC_ISER1 (*(volatile uint32_t *)0xE000E104U)
#define NVIC_ISER0 (*(volatile uint32_t *)0xE000E100U)

static void (*dma_callback)(uint32_t base, uint8_t stream);

static void dma_interrupt_config(uint32_t base, uint8_t stream) {
    DMA_SxCR(base, stream) |= (0b1 << 4);
    if(base == DMA2_BASE) {
        if(stream < 5) {
            // stream0 -> 56, nvic1 ranges 32-63
            NVIC_ISER1 |= (1 << (56 + stream - 32));
        }
        else if(stream < 8) {
            // stream5 -> 68, nvic2 ranges 64-95
            NVIC_ISER2 |= (1 << (68 + (stream - 5) - 64));
        }
    }
    if(base == DMA1_BASE) {
        if(stream < 7) {
            // stream0 -> 11, nvic0 range 0-31
            NVIC_ISER0 |= (1 << (11 + stream));
        }
        else if(stream < 8) {
            // stream7 -> 47, nvic1 range 32-63
            NVIC_ISER1 |= (1 << (47 + (stream - 7) - 32));
        }
    }
}

void dma_init(uint32_t base) {
    rcc_enable_dma(base);
}

void dma_config_stream(const dma_config_t *conf) {
    // resetting the enalbe bit of the stream
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b1 << 0);
    while((DMA_SxCR(conf->dma_base, conf->stream) & (0b1 << 0))) {
        // polling untill the bit is actually  0
    }
    // clearing the old stream flags
    if(conf->stream < 2) {
        DMA_LIFCR(conf->dma_base) = (0b111101 << ((conf->stream) * 6));
    }
    else if(conf->stream < 4) {
        DMA_LIFCR(conf->dma_base) = (0b111101 << (((conf->stream - 2) * 6) + 16));
    }
    else if(conf->stream < 6) {
        DMA_HIFCR(conf->dma_base) = (0b111101 << ((conf->stream - 4) * 6));
    }
    else if(conf->stream < 8) {
        DMA_HIFCR(conf->dma_base) = (0b111101 << (((conf->stream - 6) * 6) + 16));
    }
    // address
    DMA_SxPAR(conf->dma_base, conf->stream) = conf->peri_addr;
    DMA_SxM0AR(conf->dma_base, conf->stream) = conf->mem_addr;
    // count of data transfer
    DMA_SxNDTR(conf->dma_base, conf->stream) = (conf->count) & (0xFFFF);
    // channel select
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b111 << 25);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->channel << 25);
    // stream priority
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b11 << 16);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->priority << 16);
    // select direct mode in peripheral to memory, memory to peripheral types
    // select fifo mode in memory to memory type
    if(conf->dir == DMA_MEM_TO_MEM) {
        DMA_SxFCR(conf->dma_base, conf->stream) |= (0b1 << 2);
    }
    else {
        DMA_SxFCR(conf->dma_base, conf->stream) &= ~(0b1 << 2);
    }
    // set direction
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b11 << 6);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->dir << 6);
    // set circular
    if(conf->circular) {
        DMA_SxCR(conf->dma_base, conf->stream) |= (0b1 << 8);
    }
    else {
        DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b1 << 8);
    }
    // set increments
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b111111 << 9);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->peri_inc << 9);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->mem_inc << 10);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->peri_width << 11);
    DMA_SxCR(conf->dma_base, conf->stream) |= (conf->mem_width << 13);
    // disable double buffer
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b1 << 18);
    // check interrupt
    if(conf->complete_transfer_interrupt) {
        dma_interrupt_config(conf->dma_base, conf->stream);
        dma_callback = conf->dma_callback;
    }
}

void dma_start_stream(const dma_config_t *conf) {
    if(conf->stream < 2) {
        DMA_LIFCR(conf->dma_base) = (0b111101 << ((conf->stream) * 6));
    }
    else if(conf->stream < 4) {
        DMA_LIFCR(conf->dma_base) = (0b111101 << (((conf->stream - 2) * 6) + 16));
    }
    else if(conf->stream < 6) {
        DMA_HIFCR(conf->dma_base) = (0b111101 << ((conf->stream - 4) * 6));
    }
    else if(conf->stream < 8) {
        DMA_HIFCR(conf->dma_base) = (0b111101 << (((conf->stream - 6) * 6) + 16));
    }
    DMA_SxCR(conf->dma_base, conf->stream) |= (0b1 << 0);
}

void dma_stop_stream(const dma_config_t *conf) {
    DMA_SxCR(conf->dma_base, conf->stream) &= ~(0b1 << 0);
    while((DMA_SxCR(conf->dma_base, conf->stream) & (0b1 << 0))) {
        // polling untill the bit is actually  0
    }
}

int8_t dma_transfer_complete(const dma_config_t *conf) {
    if(conf->complete_transfer_interrupt) {
        return -2;
    }
    static const uint8_t tcif_bit[4] = {5, 11, 21, 27};
    if(conf->stream < 4) {
        if(DMA_LISR(conf->dma_base) & (0b1 << tcif_bit[conf->stream])) {
            return 1;
        }
        else {
            return 0;
        }
    }
    else if(conf->stream < 8) {
        if(DMA_HISR(conf->dma_base) & (0b1 << tcif_bit[conf->stream - 4])) {
            return 1;
        }
        else {
            return 0;
        }
    }
    else {
        return -1;
    }
}

void DMA2_Stream0_IRQHandler() {
    if(DMA_LISR(DMA2_BASE) & (0b1 << 5)) {
        DMA_LIFCR(DMA2_BASE) = (0b1 << 5);
        if(dma_callback != 0) {
            dma_callback(DMA2_BASE, 0);
        }
    }
}
