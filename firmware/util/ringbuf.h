/// @file
/// @brief Byte ring buffer for one producer and one consumer, safe between an interrupt and a task without locks

#ifndef RINGBUF_H_
#define RINGBUF_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Ring buffer state. The storage belongs to the caller
typedef struct ringbuf
{
    uint8_t *data;
    uint32_t mask;          ///< Size minus one
    volatile uint32_t head; ///< Free-running and masked on use, written only by the producer
    volatile uint32_t tail; ///< Free-running and masked on use, written only by the consumer
} ringbuf_t;

/// @brief Attaches storage to a ring buffer and empties it
/// @param[in] size Storage size in bytes, a power of two
/// @return false when size is not a power of two
bool ringbuf_init(ringbuf_t *ring, uint8_t *storage, uint32_t size);

/// @brief Adds one byte
/// @return false when the buffer is full
/// @warning Producer side only
bool ringbuf_push(ringbuf_t *ring, uint8_t value);

/// @brief Removes the oldest byte
/// @param[out] value Written only when the function returns true
/// @return false when the buffer is empty
/// @warning Consumer side only
bool ringbuf_pop(ringbuf_t *ring, uint8_t *value);

/// @brief Number of bytes waiting to be popped
uint32_t ringbuf_count(const ringbuf_t *ring);

#endif // RINGBUF_H_
