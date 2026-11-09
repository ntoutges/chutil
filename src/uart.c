#include "uart.h"

#include <stdio.h>

// Circular data buffers
chutil_uart_buf _chutil_uart_buf[_CHUTIL_UART_BUF_CT]; // Define circular buffer data structures
chutil_uart_data _chutil_uart_data[_CHUTIL_UART_BUF_CT]; // Define raw data buffers

// Compile iff uart0 (HW) enabled
#if CHUTIL_UART0_EN

bool _chutil_uart0_tx_dma(); // Update TX DMA register with next chunk of data to send
                             // Returns `true` iff chunk is non-empty

// Convenience definitions
#define _chutil_uart0_buf (_chutil_uart_buf[_CHUTIL_UART0_IDX])
#define _chutil_uart0_data (_chutil_uart_data[_CHUTIL_UART0_IDX])

uint8_t _chutil_uart0_tx_dma_len;   // Data currently being transferred to TX buffer via DMA

void _chutil_uart0_init(uint32_t baud, uint8_t remap) {

    // +--------------+
    // | BUFFER SETUP |
    // +--------------+

    chutil_circ_init(&(_chutil_uart0_buf.tx), _chutil_uart0_data.tx, CHUTIL_UART_BUF);
    chutil_circ_init(&(_chutil_uart0_buf.rx), _chutil_uart0_data.rx, CHUTIL_UART_BUF);

    // +------------------+
    // | PERIPHERAL SETUP |
    // +------------------+

    RCC->APB2PCENR |= RCC_APB2Periph_USART1; // Enable USART module
    RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;      // Enable DMA

    // +-----------+
    // | MUX SETUP |
    // +-----------+
    
    uint32_t gpio_group;
    GPIO_TypeDef* gpio;
    uint8_t tx_rank, rx_rank;
    
    // Convet `remap` to actual hardware pins
    switch (remap) {
        case 0:
            gpio_group = RCC_APB2Periph_GPIOD;
            gpio = GPIOD;
            rx_rank = CHUTIL_UART0_RX0 & 0x0F;
            tx_rank = CHUTIL_UART0_TX0 & 0x0F;
            break;

        case 1:
            gpio_group = RCC_APB2Periph_GPIOD;
            gpio = GPIOD;
            rx_rank = CHUTIL_UART0_RX1 & 0x0F;
            tx_rank = CHUTIL_UART0_TX1 & 0x0F;
            break;

        case 2:
            gpio_group = RCC_APB2Periph_GPIOD;
            gpio = GPIOD;
            rx_rank = CHUTIL_UART0_RX2 & 0x0F;
            tx_rank = CHUTIL_UART0_TX2 & 0x0F;
            break;

        case 3:
            gpio_group = RCC_APB2Periph_GPIOC;
            gpio = GPIOC;
            rx_rank = CHUTIL_UART0_RX3 & 0x0F;
            tx_rank = CHUTIL_UART0_TX3 & 0x0F;
            break;
    }

    RCC->APB2PCENR |= gpio_group; // Enable required GPIO port

    // Setup TX pin to push to
    gpio->CFGLR &= ~(0x0F << (4*tx_rank));                                      // Clear register
    gpio->CFGLR |= ((GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF) << (4*tx_rank));    // Configure for TX (OUTPUT, alternate function)

    // Setup RX pin to source from
    gpio->CFGLR &= ~(0x0F << (4*rx_rank));              // Clear register
    gpio->CFGLR |= ((GPIO_CNF_IN_PUPD) << (4*rx_rank)); // Configure for RX (INPUT, pullup/down)
    gpio->OUTDR |= 0x01 << rx_rank;                     // Specifically: Pullup for RX

    // Setup alternate function for selected pin
    AFIO->PCFR1 &= ~(AFIO_PCFR1_USART1_REMAP_1 | AFIO_PCFR1_USART1_REMAP);  // Clear register
    AFIO->PCFR1 |= (                                                        // Configure for the proper output pins
        ((remap & 0b10) ? AFIO_PCFR1_USART1_REMAP_1 : 0x00) | // Bit 1
        ((remap & 0b01) ? AFIO_PCFR1_USART1_REMAP : 0x00)     // Bit 0
    );

    // +--------------------+
    // | USART CONFIG SETUP |
    // +--------------------+

    // Set BRR
    USART1->BRR = (FUNCONF_SYSTEM_CORE_CLOCK + (baud / 2)) / baud;

    // Setup USART module control registers
    USART1->CTLR1 |= USART_CTLR1_UE |   // Enable USART module
                     USART_CTLR1_PCE |  // Using even parity bit
                     USART_CTLR1_M |    // Account for added parity bit
                     USART_CTLR1_TE |   // Enable TX
                     USART_CTLR1_RE;    // Enable RX
    USART1->CTLR3 |= USART_CTLR3_DMAT | // Use DMA to feed TX
                     USART_CTLR3_DMAR;  // Use DMA to service RX

    // Setup DMA to talk to USART module
    DMA1_Channel4->CFGR &= ~(0xFFFF);                    // Clear register
    DMA1_Channel4->CFGR |= DMA_M2M_Disable |             // Memory <-> Peripheral
                           DMA_DIR_PeripheralDST |       // Peripheral is destination
                           DMA_Priority_Medium |         // Medium priority
                           DMA_MemoryDataSize_Byte |     // Software reads bytes
                           DMA_PeripheralDataSize_Byte | // Hardware reads bytes
                           DMA_MemoryInc_Enable |        // Autoadvance memory buffer index after byte read
                           DMA_PeripheralInc_Disable |   // No need to advance TX hardware buffer index (no meaning)
                           DMA_Mode_Normal |             // Run to completion, then stop
                           DMA_CFGR1_TCIE;               // Enable interrupts on tranfer complete
    DMA1_Channel4->PADDR = (uint32_t) &(USART1->DATAR);  // Point at hardware TX buffer
    DMA1_Channel4->MADDR = (uint32_t) _chutil_uart0_buf.tx.data; // Point at software TX buffer

    DMA1_Channel5->CFGR &= ~(0xFFFF);                    // Clear register
    DMA1_Channel5->CFGR |= DMA_M2M_Disable |             // Memory <-> Peripheral
                           DMA_DIR_PeripheralSRC |       // Peripheral is source
                           DMA_Priority_High |           // HIGH priority
                           DMA_MemoryDataSize_Byte |     // Software reads bytes
                           DMA_PeripheralDataSize_Byte | // Hardware reads bytes
                           DMA_MemoryInc_Enable |        // Autoadvance memory buffer index after byte read
                           DMA_PeripheralInc_Disable |   // No need to advance RX hardware buffer index (no meaning)
                           DMA_Mode_Circular;            // Push byte to memory from peripheral, whenever available, forever
    DMA1_Channel5->CNTR = (CHUTIL_UART_BUF & 0xFFFF);    // Set buffer length to full available buffer
    DMA1_Channel5->PADDR = (uint32_t) &(USART1->DATAR);  // Point at hardware RX buffer
    DMA1_Channel5->MADDR = (uint32_t) _chutil_uart0_buf.rx.data; // Point at software RX buffer

    DMA1_Channel5->CFGR |= DMA_CFGR1_EN;                 // Enable RX DMA transfers

    // Enable required DMA interrupt
    NVIC_EnableIRQ(DMA1_Channel4_IRQn);
}

/**
 * @brief Interrupt vector, run when DMA TX has transfer complete (TC)
 * Refills DMA with the next chunk of data from the circular buffer
 */
void DMA1_Channel4_IRQHandler() __attribute__((interrupt));
void DMA1_Channel4_IRQHandler() {
    DMA1->INTFCR |= DMA_CTCIF4;           // Clear TC flag

    chutil_circ_consume_n(&(_chutil_uart0_buf.tx), _chutil_uart0_tx_dma_len); // Consume all transfered bytes, from software perspective

    // Attempt to send next chunk
    _chutil_uart0_tx_dma();
}

bool _chutil_uart0_tx_dma() {
    DMA1_Channel4->CFGR &= ~DMA_CFGR1_EN; // Unlock DMA configuration registers
    
    // Get next contiguous block 
    uint8_t* start;
    uint8_t length;
    bool nonempty = chutil_circ_contiguous(&(_chutil_uart0_buf.tx), &start, &length);

    // No more data left to transfer
    if (!nonempty) {
        _chutil_uart0_tx_dma_len = 0;
        return false;
    }

    // Track number of bytes
    _chutil_uart0_tx_dma_len = length;

    // Configure DMA
    DMA1_Channel4->MADDR = (uint32_t) start; // Set source addr
    DMA1_Channel4->CNTR = length; // Set number of bytes to transfer

    // Start DMA
    DMA1_Channel4->CFGR |= DMA_CFGR1_EN;

    return true;
}

#endif

bool chutil_uart_init(chutil_uart_device device, uint32_t baud, uint8_t rx, uint8_t tx) {
    
#ifdef CHUTIL_UART0_EN

    if (
        CHUTIL_UART0_EN &&          // HW device is enabled
        device == _CHUTIL_UART0_IDX // Want to use HW device
    ) {
        uint8_t remap;

        switch (rx) {
            case CHUTIL_UART0_RX0:
                if (tx != CHUTIL_UART0_TX0) return false; // Invalid TX/RX pair
                remap = 0;
                break;

            case CHUTIL_UART0_RX1:
                if (tx != CHUTIL_UART0_TX1) return false; // Invalid TX/RX pair
                remap = 1;
                break;

            case CHUTIL_UART0_RX2:
                if (tx != CHUTIL_UART0_TX2) return false; // Invalid TX/RX pair
                remap = 2;
                break;

            case CHUTIL_UART0_RX3:
                if (tx != CHUTIL_UART0_TX3) return false; // Invalid TX/RX pair
                remap = 3;
                break;

            default:
                return false; // Invalid RX pin
        }

        // Initialize hardware, all other software initialization unnecessary (HW handles it!)
        _chutil_uart0_init(baud, remap);
        return true;
    }

#endif

    // @TODO: Handle SW UART
    return false;
}

uint8_t chutil_uart_write(chutil_uart_device device, uint8_t* bytes, uint8_t len) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].tx); // Get the required buffer to push to

    // Update hardware buffer with current DMA progress
    if (
        CHUTIL_UART0_EN &&          // HW device is enabled
        device == _CHUTIL_UART0_IDX // Want to use HW device
    ) {
        NVIC_DisableIRQ(DMA1_Channel4_IRQn); // CRITICAL SECTION

        uint8_t cntr = DMA1_Channel4->CNTR; // Make non-volatile copy of CNTR

        uint8_t size = _chutil_uart0_tx_dma_len - cntr; // Number of elements consumed since last check
        chutil_circ_consume_n(buf, size); // Consume elements from circular buffer
        _chutil_uart0_tx_dma_len = cntr; // Mark elements as consumed in current transfer

        NVIC_EnableIRQ(DMA1_Channel4_IRQn); // END CRITICAL SECTION
    }


    // Push bytes into tx buffer
    uint8_t sent;
    for (sent = 0; sent < len; sent++) {
        
        if (!chutil_circ_push(buf, bytes[sent])) {
            // Failed to push byte...
            break;
        }
    }

    if (
        CHUTIL_UART0_EN &&                      // HW device is enabled
        device == _CHUTIL_UART0_IDX &&          // Want to use HW device
        !(DMA1_Channel4->CFGR & DMA_CFGR1_EN)   // No DMA transfer in progress, yet
    ) {
        _chutil_uart0_tx_dma(); // Start DMA transfer
    }
    
    // @TODO: Handle software 

    return len - sent; // Return number of bytes left to send
}

bool chutil_uart_read(chutil_uart_device device, uint8_t* ch) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].rx); // Get the required buffer to read from

    // Update software buffer with current DMA progress
    if (
        CHUTIL_UART0_EN &&          // HW device is enabled
        device == _CHUTIL_UART0_IDX // Want to use HW device
    ) {
        // NVIC_DisableIRQ(DMA1_Channel5_IRQn); // CRITICAL SECTION

        uint8_t cntr = DMA1_Channel5->CNTR; // Create non-volative copy of counter
        uint8_t offset = buf->size - cntr;
        
        if (((buf->b == 0xFF) ? buf->a : buf->b) != offset) { // Some change occurred
            buf->b = offset;                        // Indicate that hardware was fed
            if (buf->b == buf->a) buf->b = 0xFF;    // Handle ending full
        }

        // NVIC_EnableIRQ(DMA1_Channel5_IRQn); // CRITICAL SECTION
    }

    // Attempt to pull byte from buffer
    // No special provisions required for software
    return chutil_circ_unshift(buf, ch);
}

bool chutil_uart_flushed(chutil_uart_device device) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].tx); // Get the required transmit buffer
    return chutil_circ_empty(buf);
}
