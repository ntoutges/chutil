#ifndef _CHUTIL_MILLIS_H
#define _CHUTIL_MILLIS_H

#include <ch32fun.h>
#include <stdint.h>

/**
 * @author Nicholas T.
 * @brief Provide Arduino-style `millis` function
 */

/**
 * @brief Initialize all required `millis` utilities
 */
void millis_init();

/**
 * @brief Function to get current milliseconds since chip startup
 */
uint32_t millis();

#endif
