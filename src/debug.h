#ifndef _CHUTIL_DEBUG_H
#define _CHUITL_DEBUG_H

#include <ch32fun.h>
#include <stdint.h>
#include <stdbool.h>

#include "circ.h"

/**
 * @author Nicholas T.
 * @brief Provide poll-based abstraction atop raw ch32fun polled debug inputs
 * Places received data into software-controlled buffer
 * 
 * Note that this relies on the user periodically calling ch32fun `poll_input` fn
 */

#define CHUTIL_DEBUG_BUF_SIZE 16 // Size of rx buffer
                                 // Holds data between subsequent `chutil_debug_read` calls

/**
 * @brief Initialize all required `debug` utilities
 */
void chutil_debug_init();

/**
 * @brief Get the next character from the receive buffer
 * 
 * @return The next character in the receive buffer
 * Returns '\0' if receive buffer is empty
 */
char chutil_debug_read();

/**
 * @brief Check whether receive buffer has any bytes
 * 
 * @param poll  Run `input_poll` iff true
 * 
 * @return true     Buffer is non-empty
 * @return false    Buffer is empty
 */
bool chutil_debug_available(bool poll);

#endif
