#include "uart.h"

// Don't even bother attmepting to compile if UART unused
#if _CHUTIL_UART0_CT + _CHUTIL_UARTn_CT > 0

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

/**
 * @brief Initialize all hardware-specific USART TX/RX features
 * 
 * @param brr   The BRR divisor
 * @param remap The remap index for output pins, in the range [0, 3]
 */
void _chutil_uart0_init(uint32_t brr, uint8_t remap) {

    // +------------------+
    // | PERIPHERAL SETUP |
    // +------------------+

    RCC->APB2PCENR |= RCC_APB2Periph_USART1; // Enable USART module
    RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;      // Enable DMA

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
    USART1->BRR = brr;

    // Setup USART module control registers
    // Using 8N1 method (8 bits, no parity, 1 stop bit)
    USART1->CTLR1 |= USART_CTLR1_UE |   // Enable USART module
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

// Compile iff UARTn (SW) enabled
// This is currently any non-zero hardware device index
#if _CHUTIL_UARTn_CT

chutil_uartn_data _chutil_uartn_data[_CHUTIL_UARTn_CT]; // Store current state machine state

/**
 * @brief Get the number of bits to the next bit change,
 * starting from the least-significant-bit.
 * For the sake of UART compatibility, this function considers the infra. padding bits
 * around the given data bit:
 * - Bit -1 (start bit) is assumed to be 0x00
 * - Bit 8 (stop bit) is assumed to be !<bit 7> (ensures clean separation between data and infra. for FSM)
 * 
 * @param dat   The byte to read through
 * @param idx   The bit index in the `dat` bit to use as reference
 * If set to `-1`, assumes the initial bit value is 0x00 (start-bit)
 * Will output the value given by min(ticks_to_bit_change, 0xFFFF) to avoid 32-bit overflows
 * @return The number of bits from the `idx` bit to the first bit that doesn't match the `idx` bit value
 */
uint8_t _chutil_uartn_bit_skip(uint8_t dat, int8_t idx) {

    uint8_t ref = (idx == -1)
        ? 0                    // Start bit
        : (dat >> idx) & 0x01; // Data bit

    // Quickly compute
    dat >>= idx + 1;
    
    if (ref) dat = ~dat; // Invert data based on reference
                         // Prepares data for next step
                         
    // Data is only 0s. Return all remaining bits
    if (dat == 0x00) return 8 - idx;

    // Divide-and-conquer approach to finding number of trailing zeroes
    uint8_t bits = 1;
    if ((dat & 0x0F) == 0x00) { bits += 4; dat >>= 4; }
    if ((dat & 0x03) == 0x00) { bits += 2; dat >>= 2; }
    if ((dat & 0x01) == 0x00) { bits += 1; }

    return bits;
}

/**
 * @brief   Schedule an interrupt on some channel within TIM2 based on the given
 * device, waiting `bits` bit times, as specified by the given BRR divisor
 * This will wait `bits*brr` ticks. Note that the result `bits*brr` **MUST** be under 65535, to
 * avoid timer overflows
 * => Min baud rate of 48,000,000 / 65535 * 9 = 6600 b/s
 * 
 * @param channel   The channel to schedule the interrupt on
 * @param bits      The number of bit times to wait for
 * @param brr       The BRR divisor, for UART transmission speed
 * @param reset     Set CVR value to `CNT` + <offset>, rather than simply adding <offset> to `CVR`
 * This is useful for initially setting the timer, but could lead to clock drift if overused
 */
void _chutil_uartn_tim2_schedule(uint8_t channel, uint8_t bits, uint16_t brr, bool reset) {

    // Optimized multiply; Assume bits <= 15
    uint16_t ticks = 0;
    if (bits & 0x01) ticks += brr;
    if (bits & 0x02) ticks += brr << 1;
    if (bits & 0x04) ticks += brr << 2;
    if (bits & 0x08) ticks += brr << 3;

    volatile uint32_t* TIM2_CHnCVR = (&(TIM2->CH1CVR) + (channel - 1)); // Get comparison register from channel
    
    if (reset) *TIM2_CHnCVR = TIM2->CNT + ticks; // Reset timer, then advance by specified period
    else *TIM2_CHnCVR += ticks;                  // Advance timer by specified period

    // Enable channel interrupt
    TIM2->INTFR = ~(TIM_CC1IF << (channel - 1)); // Clear previously set flag
    TIM2->DMAINTENR |= (0x01 << channel);        // Enable channel interrupt
}

/**
 * @brief Disable timer interrupt on specific channel dictated by the given device
 * 
 * @param channel   The channel to stop the interrupt on
 */
void _chutil_uartn_tim2_unschedule(uint8_t channel) {
    TIM2->DMAINTENR &= ~(0x01 << channel);
}

/**
 * @brief Run TX state machine
 * 
 * @param device    The device to run the state machine on
 */
void _chutil_uartn_tx_runner(chutil_uart_device device) {

    // Get and extract data from available software data
    chutil_uartn_data* data = &(_chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(device)]);
    chutil_uartn_tx_state state = data->tx_state;

    // State indicates the next index to send from the TX buffer
    // This is a "DATA" tick
    if (state.fsm < CHUTIL_UART_S_TX_IDLE) {

        // Update output state
        bool output = (state.dat >> state.fsm) & 0x01; // Compute output state based on current bit
        funDigitalWrite(data->tx_pin, output ? FUN_HIGH : FUN_LOW);

        // Handle minimum-CPU-intensive bit timing
        uint8_t delta = _chutil_uartn_bit_skip(state.dat, state.fsm); // Get number of bits to skip

        _chutil_uartn_tim2_schedule(_CHUTIL_UARTn_TIM2CH_TX(device), delta, data->brr, false); // Schedule us to run later

        // Advance state
        // Note that advancing to bit 8 cleanly moves us into the STOP bit state
        data->tx_state.fsm += delta;
    }

    // Run infra tick
    switch (state.fsm) {

        // Currently doing nothing
        // Check if new data ready to be sent
        case CHUTIL_UART_S_TX_CONTINUE:
        case CHUTIL_UART_S_TX_IDLE: {
            
            // Get output buffer
            chutil_circ_buf* buf = &(_chutil_uart_buf[device].tx);
            
            bool success = chutil_circ_unshift(buf, &(data->tx_state.dat));
            
            // No more data in buffer; Resume true idle state (doing nothing...)
            if (!success) {
                data->tx_state.fsm = CHUTIL_UART_S_TX_IDLE;
                _chutil_uartn_tim2_unschedule(_CHUTIL_UARTn_TIM2CH_TX(device));
                break; 
            }

            state.dat = data->tx_state.dat; // Update state copy
            
            // Data found, continue to `start` state
            // nobreak;
        }

        // Send start bit, then queue data tick
        case CHUTIL_UART_S_TX_START: {
            uint8_t delta = _chutil_uartn_bit_skip(state.dat, -1);       // Get number of bits to skip from start bit
            _chutil_uartn_tim2_schedule(_CHUTIL_UARTn_TIM2CH_TX(device), delta, data->brr, true); // Schedule us to run when required
            data->tx_state.fsm = delta - 1;                                 // Update state to next data bit to process

            funDigitalWrite(data->tx_pin, FUN_LOW); // Send start bit
            break;
        }

        // Send stop bit, then queue idle
        case CHUTIL_UART_S_TX_STOP:
            funDigitalWrite(data->tx_pin, FUN_HIGH); // Send stop bit

            _chutil_uartn_tim2_schedule(_CHUTIL_UARTn_TIM2CH_TX(device), 1, data->brr, false); // Schedule to run after stop bit finishes
            data->tx_state.fsm = CHUTIL_UART_S_TX_CONTINUE;
            break;
    }
}

/**
 * @brief Run RX state machine
 * Ticked whenever input RX pin changes
 * 
 * @param device    The device to run the state machine on
 * @param fin       Set to true if running from watchdog
 */
void _chutil_uartn_rx_runner(chutil_uart_device device, bool fin) {
    uint16_t end = TIM2->CNT; // Get current timer value

    // Get and extract data from available software data
    chutil_uartn_data* data = &(_chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(device)]);
    chutil_uartn_rx_state state = data->rx_state;

    // Read current RX pin state
    bool rx_state = funDigitalRead(data->rx_pin);

    // New transmission just started; Decide what to do...
    if (state.fsm == CHUTIL_UART_S_RX_IDLE) {
        if (rx_state) return; // No transmission, not start bit; Ignore!

        // Start bit detected!
        data->rx_state.start = end - data->brr / 2;     // Record start time
                                                        // Subtract half a bit time to account for
                                                        // potential clock jitter
        data->rx_state.fsm = CHUTIL_UART_S_RX_ACTIVE;   // Indicate we are running
        data->rx_state.dat = 0x00;                      // Initialize data to all 0s

        // Schedule watchdog interrupt
        // Runs when stop bit is expected to **ENSURE** FSM ends on-time
        _chutil_uartn_tim2_schedule(_CHUTIL_UARTn_TIM2CH_RX(device), 9, data->brr, true);
        return;
    }

    // FSM state **guaranteed** to be CHUTIL_UART_S_RX_ACTIVE after this point

    // Use fast division to figure out # of bit periods since FSM started
    uint16_t delta = end - state.start; // Number of ticks since FSM started
    uint8_t periods = 0;          // Store result of quick division
    uint16_t brr = data->brr; // Cache baud rate divisor
    if (delta >= brr << 3) { periods += 8; delta -= brr << 3; }
    if (delta >= brr << 2) { periods += 4; delta -= brr << 2; }
    if (delta >= brr << 1) { periods += 2; delta -= brr << 1; }
    if (delta >= brr << 0) { periods += 1; delta -= brr << 0; }

    // Data gathering complete; At (or after) stop bit!
    // Store received data
    if (fin || periods >= 9) {
        data->rx_state.fsm = CHUTIL_UART_S_RX_IDLE; // Mark as finished

        // Push data to rx buffer
        chutil_circ_buf* buf = &(_chutil_uart_buf[device].rx);  // Get buffer
        
        chutil_circ_push(buf, state.dat);                       // Push to buffer
        CHUTIL_COMPILER_BARRIER();                              // Flush buffer to real memory

        // Stop watchdog interrupt from firing
        _chutil_uartn_tim2_unschedule(_CHUTIL_UARTn_TIM2CH_RX(device));
        return;
    }

    // Shift mask to act on remaining bits
    uint8_t rx_mask = 0xFF << (periods - 1); // Subtract 1 to exclude stop bit from computation

    // Apply change to current dat based on `shift`
    if (rx_state) data->rx_state.dat |= rx_mask; // Or in ones
    else data->rx_state.dat &= ~rx_mask;        // And out zeroes
}

/**
 * @brief Initialize "software" device
 * Note that, in reality, "software" devices still rely on hardware interrupts + timers
 * They are "software" in that they make no use of any proper USART hardware
 * 
 * @param device    The software device number to initialize
 * @param baud      The baud rate to run this software device at
 * @param rx        The pin to use for RX (P<port><number> macro)
 * @param tx        The pin to use for TX (P<port><number> macro)
 * 
 * @return true     Indicates the device was properly initialized
 * @return false    Indicates the device could not be initialized
 */
bool _chutil_uartn_init(chutil_uart_device device, uint32_t brr, uint8_t rx, uint8_t tx) {

    // Configure device data
    chutil_uartn_data* data = &(_chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(device)]);
    data->rx_pin = rx;
    data->tx_pin = tx;
    data->brr = brr;
    data->tx_state = (chutil_uartn_tx_state) {
        .fsm = CHUTIL_UART_S_TX_IDLE, // Idle
                                   // `dat` left uninitialized, as its value doesn't currently matter
    };

    // Setup pin change interrupts
    uint8_t channel = (rx & 0x0F);                      // Channel used by EXTI module
    AFIO->EXTICR |= (rx & 0x30 >> 4) << (2*channel);    // Pass desired RX pin to EXTI channel
    EXTI->INTENR |= 0x01 << channel;                    // Enable desired EXTI channel
    EXTI->RTENR |= 0x01 << channel;                     // Channel triggers on rising edge
    EXTI->FTENR |= 0x01 << channel;                     // ... and falling edge

    // Enable EXTI interrupts
    NVIC_EnableIRQ(EXTI7_0_IRQn);

    // Setup TIM2
    RCC->APB1PCENR |= RCC_APB1Periph_TIM2; // Enable TIM2
    TIM2->PSC = 0;              // Disable prescalar
    TIM2->ATRLR = 0xFFFF;       // Disable auto-reload
    TIM2->CTLR1 |= TIM_CEN;     // Start timer

    // Enable TIM2 interrupts
    NVIC_EnableIRQ(TIM2_IRQn);

    // Initialize bus in idle state
    funDigitalWrite(tx, FUN_HIGH);
    return false;
}

/**
 * @brief Interrupt vector, run when any EXTI channel interrupt is triggered
 * Runs channel RX state machine
 * 
 * @todo Find some way to share timer interrupt vector with other processes
 */
void EXTI7_0_IRQHandler() __attribute__((interrupt));
void EXTI7_0_IRQHandler() {
    uint16_t intfr = EXTI->INTFR; // Make copy of INTFR

#if CHUTIL_UART1_EN

    // Check if interrupt triggered by UART1 RX
    uint8_t uart1_mask = 0x01 << (_chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(_CHUTIL_UART1_IDX)].rx_pin & 0x0F);
    if (intfr & uart1_mask) {
        _chutil_uartn_rx_runner(_CHUTIL_UART1_IDX, false);
        EXTI->INTFR |= uart1_mask; // Clear interrupt bit
    }

#endif

#if CHUTIL_UART2_EN

    // Check if interrupt triggered by UART1 RX
    uint8_t uart2_mask = 0x01 << (_chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(_CHUTIL_UART1_IDX)].rx_pin & 0x0F);
    if (intfr & uart2_mask) {
        _chutil_uartn_rx_runner(_CHUTIL_UART2_IDX, false);
        EXTI->INTFR |= uart2_mask; // Clear interrupt bit
    }

#endif
    
}

/**
 * @brief Interrupt vector, run when any TIM2 channel condition is met
 * Runs channel TX state machine
 * 
 * @todo Find some way to share timer interrupt vector with other processes
 */
void TIM2_IRQHandler() __attribute__((interrupt));
void TIM2_IRQHandler() {
    uint16_t intfr = TIM2->INTFR; // Make copy of INTFR
    uint16_t intenr = TIM2->DMAINTENR;

#if _CHUTIL_UARTn_CT >= 1

    // Check if channel 1 (First SW UART, TX) triggered interrupt
    if ((intenr & TIM_CC1IE) && (intfr & TIM_CC1IF)) {
        _chutil_uartn_tx_runner(_CHUTIL_UART0_CT); // Run first device TX
        TIM2->INTFR &= ~(TIM_CC1IF); // Clear interrupt bit
    }

    // Check if channel 2 (First SW UART, RX) triggered interrupt
    if ((intenr & TIM_CC2IE) && (intfr & TIM_CC2IF)) {
        _chutil_uartn_rx_runner(_CHUTIL_UART0_CT, true); // Run first device RX
        TIM2->INTFR &= ~(TIM_CC2IF); // Clear interrupt bit
    }

#endif

#if _CHUTIL_UARTn_CT >= 2

    // Check if channel 3 (Second SW UART, TX) triggered interrupt
    if ((intenr & TIM_CC3IE) && intfr & TIM_CC3IF) {
        _chutil_uartn_tx_runner(_CHUTIL_UART0_CT + 1); // Run second device TX
        TIM2->INTFR &= ~(TIM_CC3IF); // Clear interrupt bit
    }

    // Check if channel 4 (Second SW UART, RX) triggered interrupt
    if ((intenr & TIM_CC4IE) && intfr & TIM_CC4IF) {
        _chutil_uartn_rx_runner(_CHUTIL_UART0_CT + 1, true); // Run second device RX
        TIM2->INTFR &= ~(TIM_CC4IF); // Clear interrupt bit
    }

#endif

}

#endif

bool chutil_uart_init(chutil_uart_device device, uint32_t baud, uint8_t rx, uint8_t tx) {

    chutil_uart_buf* buf = &(_chutil_uart_buf[device]);
    chutil_uart_data* data = &(_chutil_uart_data[device]);

    // Initialize buffer
    chutil_circ_init(&(buf->rx), data->rx, CHUTIL_UART_BUF);
    chutil_circ_init(&(buf->tx), data->tx, CHUTIL_UART_BUF);

    // Compute BRR divisor
    uint32_t brr = (FUNCONF_SYSTEM_CORE_CLOCK + (baud / 2)) / baud;

    // Initialize IO ports
    funPinEn(rx); // Enable required GPIO port
                  // Both RX and TX use the same port

    // Setup RX pin to source from
    funPinMode(rx, GPIO_CNF_IN_PUPD); // Configure for RX (INPUT, pullup/down)
    funPinDR(rx, FUN_PULLUP);         // Specifically: Pullup for RX

    // Setup TX pin to push to
    uint8_t tx_config = (CHUTIL_UART0_EN && device == _CHUTIL_UART0_IDX)
        ?  GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF    // Hardware TX (OUTPUT, alternate function)
        : GPIO_Speed_10MHz | GPIO_CNF_OUT_PP;       // Software TX (OUTPUT)
    funPinMode(tx, tx_config);

    RCC->APB2PCENR |= RCC_AFIOEN; // Enable AFIO
    
#if CHUTIL_UART0_EN

    // HW-specific initialization
    if (device == _CHUTIL_UART0_IDX) { // Want to use HW device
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
        _chutil_uart0_init(brr, remap);
        return true;
    }

#endif

#if _CHUTIL_UARTn_CT

    // SW-specific initialization
    if (device >= _CHUTIL_UART0_CT) { // Want to use SW device
        return _chutil_uartn_init(device, brr, rx, tx);
    }

#endif

    // Invalid device referenced
    // Fail by default
    return false;
}

uint8_t chutil_uart_write(chutil_uart_device device, uint8_t* bytes, uint8_t len) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].tx); // Get the required buffer to push to

#if CHUTIL_UART0_EN

    // Update hardware buffer with current DMA progress
    if (device == _CHUTIL_UART0_IDX) { // Want to use HW device
        NVIC_DisableIRQ(DMA1_Channel4_IRQn); // CRITICAL SECTION

        uint8_t cntr = DMA1_Channel4->CNTR; // Make non-volatile copy of CNTR

        uint8_t size = _chutil_uart0_tx_dma_len - cntr; // Number of elements consumed since last check
        chutil_circ_consume_n(buf, size); // Consume elements from circular buffer
        _chutil_uart0_tx_dma_len = cntr; // Mark elements as consumed in current transfer

        NVIC_EnableIRQ(DMA1_Channel4_IRQn); // END CRITICAL SECTION
    }

#endif

    // Push bytes into tx buffer
    uint8_t sent;
    for (sent = 0; sent < len; sent++) {
        
        if (!chutil_circ_push(buf, bytes[sent])) {
            break; // Failed to push byte...
        }
    }

#if CHUTIL_UART0_EN

    if (
        device == _CHUTIL_UART0_IDX &&          // Want to use HW device
        !(DMA1_Channel4->CFGR & DMA_CFGR1_EN)   // No DMA transfer in progress, yet
    ) {
        _chutil_uart0_tx_dma(); // Start DMA transfer
    }

#endif

#if _CHUTIL_UARTn_CT

    // Writing to SW device
    // Provide initial kick into action
    if (device >= _CHUTIL_UART0_CT) {
        NVIC_DisableIRQ(TIM2_IRQn); // CRITICAL SECTION

        // Get and extract FSM data to determine
        // if SW state machine needs a kick
        chutil_uartn_tx_fsm fsm = _chutil_uartn_data[_CHUTIL_UARTn_IDX2DAT(device)].tx_state.fsm;

        // Device currently idle (**NOT** in the middle of transmission)
        // Kick into gear
        if (fsm == CHUTIL_UART_S_TX_IDLE) {
            _chutil_uartn_tx_runner(device);
        }

        NVIC_EnableIRQ(TIM2_IRQn); // CRITICAL SECTION
    }

#endif

    return len - sent; // Return number of bytes left to send
}

bool chutil_uart_read(chutil_uart_device device, uint8_t* ch) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].rx); // Get the required buffer to read from

#if CHUTIL_UART0_EN

    // Update software buffer with current DMA progress
    if (device == _CHUTIL_UART0_IDX) { // Want to use HW device
        // NVIC_DisableIRQ(DMA1_Channel5_IRQn); // CRITICAL SECTION

        uint8_t cntr = DMA1_Channel5->CNTR; // Create non-volative copy of counter
        uint8_t offset = buf->size - cntr;
        
        if (((buf->b == 0xFF) ? buf->a : buf->b) != offset) { // Some change occurred
            buf->b = offset;                        // Indicate that hardware was fed
            if (buf->b == buf->a) buf->b = 0xFF;    // Handle ending full
        }

        // NVIC_EnableIRQ(DMA1_Channel5_IRQn); // CRITICAL SECTION
    }

#endif

#if _CHUTIL_UARTn_CT

    CHUTIL_COMPILER_BARRIER(); // Buffer potentially modified by interrupt. Must refresh

#endif

    // Attempt to pull byte from buffer
    // No special provisions required for software
    return chutil_circ_unshift(buf, ch);
}

bool chutil_uart_flushed(chutil_uart_device device) {
    chutil_circ_buf* buf = &(_chutil_uart_buf[device].tx); // Get the required transmit buffer
    return chutil_circ_empty(buf);
}

#endif