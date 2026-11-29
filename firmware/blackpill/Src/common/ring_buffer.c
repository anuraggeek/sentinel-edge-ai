/* src/common/ring_buffer.c */
#include "ring_buffer.h"
#include <string.h>

void ring_buffer_put(struct ring_buffer *rb, const void *data)
{
    memcpy(&rb->buffer[rb->head * rb->elem_size], data, rb->elem_size);
    rb->head = (rb->head + 1U) % rb->size;
    if (rb->full) {
        rb->tail = (rb->tail + 1U) % rb->size;
    } else if (rb->head == rb->tail) {
        rb->full = true;
    }
}

void ring_buffer_get(struct ring_buffer *rb, void *data)
{
    if (ring_buffer_empty(rb)) {
        return;
    }
    memcpy(data, &rb->buffer[rb->tail * rb->elem_size], rb->elem_size);
    rb->tail = (rb->tail + 1U) % rb->size;
    rb->full = false;
}

void ring_buffer_peek_head(const struct ring_buffer *rb, void *data, uint8_t offset)
{
    uint8_t idx = (rb->head + rb->size - 1U - offset) % rb->size;
    memcpy(data, &rb->buffer[idx * rb->elem_size], rb->elem_size);
}

uint8_t ring_buffer_count(const struct ring_buffer *rb)
{
    if (rb->full) {
        return rb->size;
    }
    if (rb->head >= rb->tail) {
        return rb->head - rb->tail;
    }
    return (rb->size + rb->head) - rb->tail;
}

bool ring_buffer_empty(const struct ring_buffer *rb)
{
    return (!rb->full && (rb->head == rb->tail));
}

bool ring_buffer_full(const struct ring_buffer *rb)
{
    return rb->full;
}
