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
    *dat = buf->data[buf->a];
    buf->a++;

    // Wraparound iff required
    if (buf->a >= buf->size)
        buf->a = 0;

    // Success!
    return true;
}

bool chutil_circ_peek(chutil_circ_buf* buf, uint8_t* dat) {
    if (buf->a == buf->b) return false; // Buffer empty

    // Peek
    *dat = buf->data[buf->a];

    // Success!
    return true;
}

bool chutil_circ_consume_n(chutil_circ_buf* buf, uint8_t n) {
    if (n == 0) return true; // Vacuously true
    if (n >= buf->size) { // At or past limit of buffer size

        // Empty buffer
        buf->a = 0;
        buf->b = 0;
        return n == buf->size; // Either `n` clears everything, or too large
    }
    
    // Handle case where buffer wraps around
    if (
        buf->b == 0xFF || // Buffer full
        buf->b < buf->a   // End before start => Contiguous region ends at end of buffer
    ) {
        uint8_t end_len = buf->size - buf->a; // Length of range [a, end)

        // Update `b` actual end of buffer
        // Buffer guaranteed no longer full (n > 0)
        if (buf->b == 0xFF) buf->b = buf->a;

        // Attempt to pull `n` from range [a, end)
        if (n <= end_len) { // Enough bytes in [a, end) for `n`
            buf->a += n; // Consume bytes
            if (buf->a == buf->size) buf->a = 0; // Wrap around if required
            return true;
        }

        // Not enough bytes in just [a, end)
        // Consume, then pull from [0, b) portion
        buf->a = 0;
        n -= end_len;
    }

    // Circular buffer contents = contiguous buffer contents (a <= b)

    // Attempt to pull `n` from rante [a, b)
    if (n <= buf->b - buf->a) { 
        buf->a += n; // No wrap around required
        return true;
    }

    // Not enough bytes in [a, b)
    // Empty buffer
    buf->a = 0;
    buf->b = 0;
    return false;
    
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

bool chutil_circ_contiguous(chutil_circ_buf* buf, uint8_t** start, uint8_t* length) {
    if (buf->a == buf->b) return false; // Buffer empty
        
    // All contiguous start @ buf->a
    *start = buf->data + buf->a;

    // Handle case where buffer wraps around
    if (
        buf->b == 0xFF || // Buffer full
        buf->b < buf->a   // End before start => Contiguous region ends at end of buffer
    ) {
        *length = buf->size - buf->a; // Return range [a, end)
        return true;
    }

    // Handle case where buffer contents = contiguous buffer contents
    *length = buf->b - buf->a;
    return true;
}