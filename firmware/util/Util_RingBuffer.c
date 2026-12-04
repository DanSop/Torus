/// @file
/// @brief Implements the byte ring buffer for one producer and one consumer

// Own header
#include "Util_RingBuffer.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ---- Public functions ----

bool Util_RingBuffer_Init(Util_RingBuffer_t *ring, uint8_t *storage, uint32_t size)
{
    // The indexes are wrapped with a mask, which only works when the size is a power of two
    if ((size == 0U) || ((size & (size - 1U)) != 0U)) return false;

    ring->data = storage;
    ring->mask = size - 1U;
    ring->head = 0U;
    ring->tail = 0U;

    return true;
}

bool Util_RingBuffer_Push(Util_RingBuffer_t *ring, uint8_t value)
{
    uint32_t head = ring->head;

    if ((head - ring->tail) > ring->mask) return false;

    ring->data[head & ring->mask] = value;
    ring->head                    = head + 1U;

    return true;
}

bool Util_RingBuffer_Pop(Util_RingBuffer_t *ring, uint8_t *value)
{
    uint32_t tail = ring->tail;

    if (ring->head == tail) return false;

    *value     = ring->data[tail & ring->mask];
    ring->tail = tail + 1U;

    return true;
}

uint32_t Util_RingBuffer_Count(const Util_RingBuffer_t *ring)
{
    // NOTE: The unsigned subtraction stays correct when the free-running indexes wrap around
    uint32_t count = ring->head - ring->tail;

    return count;
}
