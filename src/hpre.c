#include "./hpre.h"
#include <assert.h>

#ifdef CHUTIL_HPRE

void chutil_hpre_init() {
    
    // Validate CHUTIL_HPRE statically
    static_assert(
        CHUTIL_HPRE == 1 // Prescalar off
        || CHUTIL_HPRE == 2
        || CHUTIL_HPRE == 3
        || CHUTIL_HPRE == 4
        || CHUTIL_HPRE == 5
        || CHUTIL_HPRE == 6
        || CHUTIL_HPRE == 7
        || CHUTIL_HPRE == 8
        || CHUTIL_HPRE == 16
        || CHUTIL_HPRE == 32
        || CHUTIL_HPRE == 64
        || CHUTIL_HPRE == 128
        || CHUTIL_HPRE == 256,
        "CHUTIL_HPRE must be one of [ 1, 2, 3, 4, 5, 6, 7, 8, 16, 32, 64, 128, 256 ]"
    );

    // Get hpre value from desired prescalar
    uint8_t hpre;
    switch (CHUTIL_HPRE) {
        case 1: return; // Prescalar disabled; Ignore!
        case 2: hpre = RCC_HPRE_DIV2; break;
        case 3: hpre = RCC_HPRE_DIV3; break;
        case 4: hpre = RCC_HPRE_DIV4; break;
        case 5: hpre = RCC_HPRE_DIV5; break;
        case 6: hpre = RCC_HPRE_DIV6; break;
        case 7: hpre = RCC_HPRE_DIV7; break;
        case 8: hpre = RCC_HPRE_DIV8; break;
        case 16: hpre = RCC_HPRE_DIV16; break;
        case 32: hpre = RCC_HPRE_DIV32; break;
        case 64: hpre = RCC_HPRE_DIV64; break;
        case 128: hpre = RCC_HPRE_DIV128; break;
        case 256: hpre = RCC_HPRE_DIV256; break;
    }

    // Set HPRE field
    RCC->CFGR0 = (RCC->CFGR0 & ~RCC_HPRE) | hpre;
}

#endif