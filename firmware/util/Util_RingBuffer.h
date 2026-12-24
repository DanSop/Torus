/// @file
/// @brief Lock-free single-producer, single-consumer (SPSC) byte ring buffer (single-core task/ISR safe)

#ifndef UTIL_RING_BUFFER_H_
#define UTIL_RING_BUFFER_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Ring buffer control state (backing storage is caller-owned)
typedef struct Util_RingBuffer
{
    uint8_t *data;
    uint32_t mask;          ///< size - 1 (power-of-two wrap mask)
    volatile uint32_t head; ///< Free-running write index (producer-owned)
    volatile uint32_t tail; ///< Free-running read index (consumer-owned)
} Util_RingBuffer_t;

/// @brief Attach backing storage and reset the ring
/// @param[in] size Storage size in bytes (must be a power of two)
/// @return false if size is not a power of two
bool Util_RingBuffer_Init(Util_RingBuffer_t *ring, uint8_t *storage, uint32_t size);

/// @brief Push one byte
/// @return false if full
/// @warning Single producer only
bool Util_RingBuffer_Push(Util_RingBuffer_t *ring, uint8_t value);

/// @brief Pop the oldest byte
/// @param[out] value Written only on true return
/// @return false if empty
/// @warning Single consumer only
bool Util_RingBuffer_Pop(Util_RingBuffer_t *ring, uint8_t *value);

/// @brief Number of bytes currently queued
uint32_t Util_RingBuffer_Count(const Util_RingBuffer_t *ring);

#endif // UTIL_RING_BUFFER_H_
