/// @file
/// @brief Implements a byte ring buffer for one producer and one consumer. It can be shared between an interrupt
/// and a task without locks, as long as both run on the same CPU core

#ifndef UTIL_RING_BUFFER_H_
#define UTIL_RING_BUFFER_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Holds the state of a ring buffer. The storage belongs to the caller
typedef struct Util_RingBuffer
{
    uint8_t *data;
    uint32_t mask;          ///< The buffer size minus one
    volatile uint32_t head; ///< This index runs freely and is masked on use. Only the producer writes it
    volatile uint32_t tail; ///< This index runs freely and is masked on use. Only the consumer writes it
} Util_RingBuffer_t;

/// @brief Attaches storage to a ring buffer and empties it
/// @param[in] size The storage size in bytes, which must be a power of two
/// @return false if size is not a power of two
bool Util_RingBuffer_Init(Util_RingBuffer_t *ring, uint8_t *storage, uint32_t size);

/// @brief Adds one byte
/// @return false if the buffer is full
/// @warning Only the producer may call this function
bool Util_RingBuffer_Push(Util_RingBuffer_t *ring, uint8_t value);

/// @brief Removes the oldest byte
/// @param[out] value Receives the byte. It is only written when the function returns true
/// @return false if the buffer is empty
/// @warning Only the consumer may call this function
bool Util_RingBuffer_Pop(Util_RingBuffer_t *ring, uint8_t *value);

/// @brief Returns the number of bytes that are waiting to be popped
uint32_t Util_RingBuffer_Count(const Util_RingBuffer_t *ring);

#endif // UTIL_RING_BUFFER_H_
