#ifndef _CHUTIL_UART_H
#define _CHUTIL_UART_H

#include <ch32fun.h>
#include <stdint.h>
#include <stdbool.h>

#include "circ.h"

// Size of send/receive buffers (bytes)
#define CHUTIL_UART_BUF 16

// Configure which devices are enabled
#define CHUTIL_UART0_EN 1
#define CHUTIL_UART1_EN 0
#define CHUTIL_UART2_EN 0

// Define indices of tx/rx buffers of each device
#define _CHUTIL_UART0_IDX (0)
#define _CHUTIL_UART1_IDX (_CHUTIL_UART0_IDX + CHUTIL_UART0_EN)
#define _CHUTIL_UART2_IDX (_CHUTIL_UART1_IDX + CHUTIL_UART1_EN)

// Number of tx/rx buffers required
#define _CHUTIL_UART_BUF_CT (_CHUTIL_UART2_IDX + CHUTIL_UART2_EN)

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
typedef enum chutil_uart_txrx {
    CHUTIL_UART_D5D6 = 0b00,
    CHUTIL_UART_D0D1 = 0b01,
    CHUTIL_UART_D6D5 = 0b10,
    CHUTIL_UART_C0C1 = 0b11,
} chutil_uart_txrx;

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

/**
 * @brief Initialize hardware USART module for UART transmission
 * 
 * @param baud  Baud rate to transmit/receive at
 * @param pin_fn 
 */
void chutil_uart0_init(uint32_t baud, chutil_uart_txrx txrx);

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
 * @brief Block until some UART device's output buffer is empty
 * 
 * @param device The device to wait to flush
 */
void chutil_uart_flush(chutil_uart_device device);

// void chutil_uartn_init(uint32_t baud, uint8_t tx_pin, uint8_t rx_pin);

#endif