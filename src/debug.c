#include "debug.h"

// Store all data in circular buffer
chutil_circ_buf _chutil_debug_buf;
uint8_t _chutil_debug_data[CHUTIL_DEBUG_BUF_SIZE];

void chutil_debug_init() {

    // Initialize empty circular buffer
    chutil_circ_init(
        &_chutil_debug_buf,
        _chutil_debug_data,
        sizeof(_chutil_debug_data) / sizeof(*_chutil_debug_data)
    );
}

char chutil_debug_read() {
    uint8_t dat;
    chutil_circ_unshift(&_chutil_debug_buf, &dat);

    return (char) dat;
}

bool chutil_debug_available(bool poll) {
    if (poll) poll_input();

    return !chutil_circ_empty(&_chutil_debug_buf);
}

/**
 * @brief Handle ch32fun library detecting available data
 * 
 * @param len   Number of bytes received from DMA
 * @param data  Raw data from DMA
 */
void handle_debug_input(int len, uint8_t* data) {
    
    // Push received data into rx buffer
    for (int i = 0; i < len; i++) {
        chutil_circ_push(&_chutil_debug_buf, (uint8_t) data[i]);
    }
}
