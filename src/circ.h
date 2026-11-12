#ifndef _CHUTIL_CIRC_H
#define _CHUTIL_CIRC_H

/**
 * @file circ.h
 * @author Nicholas T.
 * @brief Circular buffer implementation
 * @version 0.1
 * @date 2026-11-07
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdint.h>
#include <stdbool.h>

typedef struct chutil_circ_buf {
    uint8_t* data;  // The actual data stored
    uint8_t size;   // Size of data buffer
    uint8_t a;      // Start of circular buffer (inclusive)
    uint8_t b;      // End of circular buffer (exclusive)
                    // Set to 255 iff buffer is full
} chutil_circ_buf;

/**
 * @brief Initialize some circular buffer
 * 
 * @param buf   The buffer to initialize
 * @param data  The raw data buffer used to store data
 * @param size  The size of the raw data buffer
 */
void chutil_circ_init(chutil_circ_buf* buf, uint8_t* data, uint8_t size);

/**
 * @brief Push some data to the end of the circular buffer
 * 
 * @param buf   The buffer to push into
 * @param dat   The data to push into the buffer
 * @return true     Indicates success
 * @return false    Buffer full, couldn't push data
 */
bool chutil_circ_push(chutil_circ_buf* buf, uint8_t dat);

/**
 * @brief Unshift some data from the start of the circular buffer
 * 
 * @param buf   The buffer to unshift from
 * @param dat   The address of the variable to store unshifted data into
 * @return true     Indicates success
 * @return false    Buffer empty, couldn't unshift data
 */
bool chutil_circ_unshift(chutil_circ_buf* buf, uint8_t* dat);

/**
 * @brief View the value at the start of the circular buffer
 * without modifying the buffer
 * Returned result is equivalent to running `unshift`
 * 
 * @param buf   The buffer to peek from
 * @param dat   The address of the variable to store the peeked data into
 * @return true     Indicates success
 * @return false    Buffer empty, couldn't peek
 */
bool chutil_circ_peek(chutil_circ_buf* buf, uint8_t* dat);

/**
 * @brief Consume `n` bytes from the start of the buffer
 * Doesn't read consumed bytes, simply removes them from the buffer
 * Useful if some other user (HW or SW) pulls from buffer
 * 
 * @param buf   The buffer to consume from
 * @param n     The number of bytes to consume
 * @return true     All bytes successfully consumed
 * @return false    Some bytes unable to be consumed
 */
bool chutil_circ_consume_n(chutil_circ_buf* buf, uint8_t n);

/**
 * @brief Check if buffer is full
 * 
 * @param buf   The buffer to read the fullness of
 * @return true     Buffer is full (no more elements can be added)
 * @return false    Buffer is not full
 */
bool chutil_circ_full(chutil_circ_buf* buf);

/**
 * @brief Check if buffer is empty
 * 
 * @param buf   The buffer to read the emptiness of
 * @return true     Buffer is empty (no more elements can be added)
 * @return false    Buffer is not empty
 */
bool chutil_circ_empty(chutil_circ_buf* buf);

/**
 * @brief Get next contiguous block of memory in the circular buffer
 * 
 * @param buf       The buffer to read
 * @param start     The container to store the pointer to the next contiguous block of memory
 * @param length    The length of the next contiguous block of memory
 * 
 * @return true     On success
 * @return false    Iff buffer empty: start, length unaffected
 */
bool chutil_circ_contiguous(chutil_circ_buf* buf, uint8_t** start, uint8_t* length);

#endif
