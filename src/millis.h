#ifndef _CHUTIL_MILLIS_H
#define _CHUTIL_MILLIS_H

#include <ch32fun.h>
#include <stdint.h>
#include "hpre.h"

// Apply HPRE prescalar
#ifdef CHUTIL_HPRE
#define CHUTIL_DELAY_MS_TIME (DELAY_MS_TIME / CHUTIL_HPRE)
#else
#define CHUTIL_DELAY_MS_TIME DELAY_MS_TIME
#endif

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

/**
 * @brief Increment millis by some number of milliseconds
 * Used to account for lost time due to standby mode
 */
void millis_advance(uint32_t advance);

#endif
