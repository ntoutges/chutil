#ifndef _PINCONFIG_H
#define _PINCONFIG_H

#include <ch32fun.h>

// Define pin pullup/down mode
#define FUN_PULLUP 1
#define FUN_PULLDOWN 0
#define funPinDR( pin, dir ) { GpioOf(pin)->OUTDR = ( GpioOf(pin)->OUTDR & (~(0x01 << ((pin) & 0x0F))) ) | ( (dir) << ( (pin) & 0x0F) ); }

// Enable pin (and its respective group)
#define funPinEn(pin) { RCC->APB2PCENR |= ((RCC_IOPAEN << (pin >> 4))); }

#endif