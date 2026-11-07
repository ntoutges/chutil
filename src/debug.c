#include "debug.h"

void _chutil_debug_buf_push(char c); // Push `c` to end of buffer; Does nothing on full buffer
char _chutil_debug_buf_unshift();    // Remove returned char from start of buffer; Returns 0x00 on empty buffer

// Define circular buffer
// Buffer is valid in region [start, end)
// Buffer full <=> _chutil_debug_end = 0xFF
char _chutil_debug_buf[CHUTIL_DEBUG_BUF_SIZE];
uint8_t _chutil_debug_start, _chutil_debug_end;

void chutil_debug_init() {

    // Initialize empty circular buffer
    _chutil_debug_start = 0;
    _chutil_debug_end = 0;
}

char chutil_debug_read() {
    return _chutil_debug_buf_unshift();
}

bool chutil_debug_available(bool poll) {
    if (poll) poll_input();

    return _chutil_debug_start != _chutil_debug_end;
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
        _chutil_debug_buf_push(data[i]);
    }
}

void _chutil_debug_buf_push(char c) {
    if (_chutil_debug_end == 0xFF) return; // Receive buffer full!
    
    // Push
    _chutil_debug_buf[_chutil_debug_end++] = c;
    
    // Wraparound iff required
    if (_chutil_debug_end >= sizeof(_chutil_debug_buf))
        _chutil_debug_end = 0;

    // Trigger full condition if out of space
    if (_chutil_debug_start == _chutil_debug_end)
        _chutil_debug_end = 0xFF;
}

char _chutil_debug_buf_unshift() {
    if (_chutil_debug_start == _chutil_debug_end) return 0x00; // Receive buffer empty!

    // Clear full condition if set
    // Guaranteed to have free byte once unshift finished
    if (_chutil_debug_end == 0xFF)
        _chutil_debug_end = _chutil_debug_start;

    // Unshift
    char ch = _chutil_debug_buf[_chutil_debug_start++];

    // Wraparound iff required
    if (_chutil_debug_start >= sizeof(_chutil_debug_buf))
        _chutil_debug_start = 0;

    // Return unshifted value
    return ch;
}
