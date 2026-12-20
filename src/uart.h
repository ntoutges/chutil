#ifndef _CHUTIL_UART_H
#define _CHUTIL_UART_H

#include <ch32fun.h>
#include <stdint.h>
#include <stdbool.h>

#include "circ.h"
#include "pinconfig.h"

// Size of send/receive buffers (bytes)
#ifndef CHUTIL_UART_BUF
#define CHUTIL_UART_BUF 16
#endif

// Configure which devices are enabled
#ifndef CHUTIL_UART0_EN // Default UART0 to enabled
#define CHUTIL_UART0_EN 1
#endif

#ifndef CHUTIL_UART1_EN // Default UART1 to disabled
#define CHUTIL_UART1_EN 0
#endif

#ifndef CHUTIL_UART2_EN // Default UART2 to disabled
#define CHUTIL_UART2_EN 0
#endif

// Count number of enabled hardware/software devices
#define _CHUTIL_UART0_CT (CHUTIL_UART0_EN)
#define _CHUTIL_UARTn_CT (CHUTIL_UART1_EN + CHUTIL_UART2_EN)

// Only attempt to compile iff required
#if (_CHUTIL_UART0_CT + _CHUTIL_UARTn_CT > 0)

// Define indices of tx/rx buffers of each device
#define _CHUTIL_UART0_IDX (0)
#define _CHUTIL_UART1_IDX (_CHUTIL_UART0_IDX + CHUTIL_UART0_EN)
#define _CHUTIL_UART2_IDX (_CHUTIL_UART1_IDX + CHUTIL_UART1_EN)

// Number of tx/rx buffers required
#define _CHUTIL_UART_BUF_CT (_CHUTIL_UART2_IDX + CHUTIL_UART2_EN)

// Convert device IDX to software data index
// Valid for all software device indices
// Software data index 0 follows order of traditional devices,
// with 0 set immediately after last HW device
#define _CHUTIL_UARTn_IDX2DAT(idx) (idx - _CHUTIL_UART0_CT)

// Channel getters for any given device
#define _CHUTIL_UARTn_TIM2CH_TX(idx) (2*(idx - _CHUTIL_UART0_CT) + 1)   // Get timer channel for TX
#define _CHUTIL_UARTn_TIM2CH_RX(idx) (_CHUTIL_UARTn_TIM2CH_TX(idx) + 1) // Get tiemr channel for RX

/**
 * @brief Provide common API for both HW **AND** SW UART
 */

// Define available UART devices
// Conditionally define available devices based on CHUTIL_UARTn_EN flags
typedef enum chutil_uart_device {

#if CHUTIL_UART0_EN
    CHUTIL_UART0 = _CHUTIL_UART0_IDX,
#endif

#if CHUTIL_UART1_EN
    CHUTIL_UART1 = _CHUTIL_UART1_IDX,
#endif

#if CHUTIL_UART2_EN
    CHUTIL_UART2 = _CHUTIL_UART2_IDX
#endif

} chutil_uart_device;

// Define pins that may be connected to hardware TX/RX peripheral
#define CHUTIL_UART0_RX0 PD6
#define CHUTIL_UART0_TX0 PD5
#define CHUTIL_UART0_RX1 PD1
#define CHUTIL_UART0_TX1 PD0
#define CHUTIL_UART0_RX2 PD5
#define CHUTIL_UART0_TX2 PD6
#define CHUTIL_UART0_RX3 PC1
#define CHUTIL_UART0_TX3 PC0

// COMPILER OPTIMIZATION BARRIER
// Avoids compiler optimizing away important values updated in interrupts
// `do/while` idiom employed to prevent trailing semicolons causing confusing errors/warnings
#define CHUTIL_COMPILER_BARRIER() asm volatile ("" ::: "memory")

// Define circular buffer data structure pair
typedef struct chutil_uart_buf {
    chutil_circ_buf tx; // Transmit circular buffer
    chutil_circ_buf rx; // Receive circular buffer
} chutil_uart_buf;

// Define raw data buffer pair
typedef struct chutil_uart_data {
    uint8_t tx[CHUTIL_UART_BUF];
    uint8_t rx[CHUTIL_UART_BUF];
} chutil_uart_data;

// State of FSM used for software TX
typedef enum __attribute__((__packed__)) chutil_uart_tx_fsm {
    // Reserve states 0-7 for specifically sending bits   
    // These states run "DATA" ticks

    // Further states run infrastructure to support UART transmission
    CHUTIL_UART_S_TX_STOP = 8, // Send STOP bit on next FSM tick
    CHUTIL_UART_S_TX_START,    // Send START bit on next FSM tick
    CHUTIL_UART_S_TX_IDLE,     // FSM currently inactive
    CHUTIL_UART_S_TX_CONTINUE, // FSM currently inactive, waiting for STOP bit to complete
                            // Runs IDLE code on tick
} chutil_uartn_tx_fsm;

typedef struct chutil_uartn_tx_state {
    chutil_uartn_tx_fsm fsm;    // The FSM state
    uint8_t dat;                // The data to transmit
                                // Stored in state to avoid needing to
                                // run circ_peek lookup on each data tick
} chutil_uartn_tx_state;

// State of FSM used for software RX
typedef enum __attribute__((__packed__)) chutil_uart_rx_fsm {
    CHUTIL_UART_S_RX_IDLE,      // FSM currently inactive
    CHUTIL_UART_S_RX_ACTIVE     // FSM currently receiving data
} chutil_uartn_rx_fsm;

typedef struct chutil_uartn_rx_state {
    chutil_uartn_rx_fsm fsm;    // The FSM state
    uint8_t dat;                // The in-progress data being received
    uint16_t start;             // Value of channel timer when reception started
} chutil_uartn_rx_state;

// Data associated with each software device
typedef struct chutil_uartn_data {
    volatile uint8_t rx_pin;    // Configured RX pin
    uint8_t tx_pin;             // Configured TX pin
    volatile uint16_t brr;   // Configured baud rate divisor
                    // Wait this many ticks for 1 bit frame
    chutil_uartn_tx_state tx_state; // Current TX FSM state
    volatile chutil_uartn_rx_state rx_state; // Current RX FSM state
} chutil_uartn_data;

/**
 * @brief Initialize some UART module for UART rx/tx
 * Device 0 => Hardware UART (preferred)
 * Device 1+ => Software UART
 * 
 * @param device    The UART device to initialize
 * @param baud      The baud rate for this device to run at
 * @param rx        The pin to use for RX (P<port><number> macro)
 * @param tx        The pin to use for TX (P<port><number> macro)
 * 
 * @return true     Indicates the device was properly initialized
 * @return false    Indicates the device could not be initialized
 * If hardware device, this will also fail if the chosen TX/RX ports
 * don't match up with the available candidates
 */
bool chutil_uart_init(chutil_uart_device device, uint32_t baud, uint8_t rx, uint8_t tx);

/**
 * @brief Queue data to be sent via some UART device **asynchronously**
 * 
 * @param device    The UART device to send data out through
 * @param bytes     The raw bytes to transmit, to be saved to an internal TX buffer
 * @param len       The number of bytes to transmit
 * 
 * @return The number of bytes left unsent;
 * - 0 => All bytes sent
 * - 1 => Some bytes could not fit into send buffer
 */
uint8_t chutil_uart_write(chutil_uart_device device, uint8_t* bytes, uint8_t len);

/**
 * @brief Attempt to read a single byte from some UART device
 * 
 * @param device    The UART device to read data out from
 * @param ch        The container to store the received byte 
 * @return true     Indicates the buffer was non-empty
 * @return false    Indicates the receive buffer was empty, and that `*ch` is meaningless
 */
bool chutil_uart_read(chutil_uart_device device, uint8_t* ch);

/**
 * @brief Check if a device's output buffer is empty
 * This can be used to flush the TX buffer
 * 
 * @param device The device to check the flush status of
 * @return true     The device's output buffer is empty
 * @return false    The device still has data to transmit
 */
bool chutil_uart_flushed(chutil_uart_device device);

#endif

#endif