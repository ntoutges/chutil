#ifndef _CHUTIL_UART_H
#define _CHUTIL_UART_H

#include <ch32fun.h>
#include <stdint.h>
#include <stdbool.h>

#include "circ.h"
#include "pinconfig.h"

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
#define CHUTIL_UART0_RX0 PD6
#define CHUTIL_UART0_TX0 PD5
#define CHUTIL_UART0_RX1 PD1
#define CHUTIL_UART0_TX1 PD0
#define CHUTIL_UART0_RX2 PD5
#define CHUTIL_UART0_TX2 PD6
#define CHUTIL_UART0_RX3 PC1
#define CHUTIL_UART0_TX3 PC0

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