#ifndef _CHUTIL_HPRE_H
#define _CHUTIL_HPRE_H

#include <ch32fun.h>
#include <stdint.h>
#include "funconfig.h"

/**
 * @author Nicholas T.
 * @brief Provide standardized method to slow AHB clock
 * 
 * User expected to define CHUTIL_HPRE as the prescalar (compile-time assert if invalid value)
 * Sets CHUTIL_SYSTEM_AHB_CLOCK using prescalar
 */

#ifdef CHUTIL_HPRE

// Use prescalar
#define CHUTIL_SYSTEM_AHB_CLOCK (FUNCONF_SYSTEM_CORE_CLOCK / (CHUTIL_HPRE))

/**
 * @brief Initialize prescalar value
 */
void chutil_hpre_init();

#else

// No prescalar
#define CHUTIL_SYSTEM_AHB_CLOCK FUNCONF_SYSTEM_CORE_CLOCK

#endif

#endif