#include "circ.h"

void chutil_circ_init(chutil_circ_buf* buf, uint8_t* data, uint8_t size) {

    // Fill required fields
    buf->data = data;
    buf->size = size;
    
    // Empty buffer
    buf->a = 0;
    buf->b = 0;
}

bool chutil_circ_push(chutil_circ_buf* buf, uint8_t dat) {
    if (buf->b == 0xFF) return false; // Buffer full

    buf->data[buf->b++] = dat; // Push

    // Wraparound iff required
    if (buf->b >= buf->size)
        buf->b = 0;

    // Trigger full condition if out of space
    if (buf->a == buf->b)
        buf->b = 0xFF;

    // Success!
    return true;
}

bool chutil_circ_unshift(chutil_circ_buf* buf, uint8_t* dat) {
    if (buf->a == buf->b) return false; // Buffer empty

    // Clear full condition if set
    // Guaranteed to have free byte once unshift finished
    if (buf->b == 0xFF)
        buf->b = buf->a;

    // Unshift
    *dat = buf->data[buf->a++];

    // Wraparound iff required
    if (buf->a >= buf->size)
        buf->a = 0;

    // Success!
    return true;
}

bool chutil_circ_full(chutil_circ_buf* buf) {
    return buf->b == 0xFF; // b == 0xFF => Full
}

/**
 * @brief Check if buffer is empty
 * 
 * @param buf   The buffer to read the emptiness of
 * @return true     Buffer is empty (no more elements can be added)
 * @return false    Buffer is not empty
 */
bool chutil_circ_empty(chutil_circ_buf* buf) {
    return buf->a == buf->b; // a == b => Empty
}
