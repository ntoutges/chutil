#include "millis.h"

volatile uint32_t _millis;    // Stored millisecond count

void millis_init() {

    // Reset control register while initializing
    SysTick->CTLR = 0x0000;

    SysTick->CMP = CHUTIL_DELAY_MS_TIME - 1;    // Trigger with period of 1 ms
    SysTick->CNT = 0x00000000;          // Reset counter

    SysTick->CTLR = SYSTICK_CTLR_STE |  // Enable counter
                    SYSTICK_CTLR_STIE;  // Interrupt enable on CNT = CMP

    // Enable timer interrupt
    NVIC_EnableIRQ(SysTick_IRQn);
}

inline uint32_t millis() {
    return _millis;
}

void millis_advance(uint32_t advance) {
    _millis += advance;
}

/**
 * @brief SysTick ISR
 * Runs at a rate of 1 kHz, as configured by `millis_init`
 */
void SysTick_Handler() __attribute__((interrupt));
void SysTick_Handler() {
    SysTick->SR = 0x00000000;             // Reset status reg for next IRQ
    SysTick->CMP += CHUTIL_DELAY_MS_TIME; // Increment CMP value for next millisecond
    _millis++;                            // Track the millisecond that passed
}
