/// @file
/// @brief Lock-free SPSC byte ring buffer implementation

// Own header
#include "Util_RingBuffer.h"

// Standard library
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ---- Public functions ----

bool Util_RingBuffer_Init(Util_RingBuffer_t *ring, uint8_t *storage, uint32_t size)
{
    // Power-of-two required for bitmask index wrapping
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

    // Order payload store before publishing head (single-core task/ISR)
    atomic_signal_fence(memory_order_release);
    ring->head = head + 1U;

    return true;
}

bool Util_RingBuffer_Pop(Util_RingBuffer_t *ring, uint8_t *value)
{
    uint32_t tail = ring->tail;

    if (ring->head == tail) return false;

    // Order payload load after head check and before advancing tail
    atomic_signal_fence(memory_order_acquire);
    *value = ring->data[tail & ring->mask];
    atomic_signal_fence(memory_order_release);
    ring->tail = tail + 1U;

    return true;
}

uint32_t Util_RingBuffer_Count(const Util_RingBuffer_t *ring)
{
    // Unsigned wrap-safe difference
    uint32_t count = ring->head - ring->tail;

    return count;
}
