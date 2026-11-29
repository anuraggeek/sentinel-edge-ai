/* src/common/ring_buffer.h */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stdint.h>

struct ring_buffer
{
    uint8_t *buffer;
    uint8_t elem_size;
    uint8_t size;
    uint8_t head;
    uint8_t tail;
    bool full;
};

void ring_buffer_put(struct ring_buffer *rb, const void *data);
void ring_buffer_get(struct ring_buffer *rb, void *data);
void ring_buffer_peek_tail(const struct ring_buffer *rb, void *data);
void ring_buffer_peek_head(const struct ring_buffer *rb, void *data, uint8_t offset);
uint8_t ring_buffer_count(const struct ring_buffer *rb);
bool ring_buffer_empty(const struct ring_buffer *rb);
bool ring_buffer_full(const struct ring_buffer *rb);

#endif
