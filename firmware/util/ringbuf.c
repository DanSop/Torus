// Own header
#include "ringbuf.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool ringbuf_init(ringbuf_t *ring, uint8_t *storage, uint32_t size)
{
    // The indexes wrap with a mask, which only works for a power of two
    if ((size == 0U) || ((size & (size - 1U)) != 0U)) return false;

    ring->data = storage;
    ring->mask = size - 1U;
    ring->head = 0U;
    ring->tail = 0U;

    return true;
}

bool ringbuf_push(ringbuf_t *ring, uint8_t value)
{
    uint32_t head = ring->head;

    if ((head - ring->tail) > ring->mask) return false;

    ring->data[head & ring->mask] = value;
    ring->head                    = head + 1U;

    return true;
}

bool ringbuf_pop(ringbuf_t *ring, uint8_t *value)
{
    uint32_t tail = ring->tail;

    if (ring->head == tail) return false;

    *value     = ring->data[tail & ring->mask];
    ring->tail = tail + 1U;

    return true;
}

uint32_t ringbuf_count(const ringbuf_t *ring)
{
    // NOTE: unsigned subtraction stays correct when the free-running indexes wrap around
    return ring->head - ring->tail;
}
