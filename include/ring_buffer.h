#ifndef TEKNOTEL_RING_BUFFER_H
#define TEKNOTEL_RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Fixed-size byte ring buffer using caller-owned storage.
 * Usable capacity is (capacity - 1) bytes to distinguish full vs. empty
 * without a shared count variable (SPSC ISR-friendly layout). */
typedef struct {
    uint8_t *buf;
    size_t capacity;
    volatile size_t head;
    volatile size_t tail;
} ring_buffer_t;

void   rb_init(ring_buffer_t *rb, uint8_t *storage, size_t capacity);
bool   rb_push(ring_buffer_t *rb, uint8_t byte);
bool   rb_pop(ring_buffer_t *rb, uint8_t *out_byte);
bool   rb_is_empty(const ring_buffer_t *rb);
size_t rb_count(const ring_buffer_t *rb);

#endif /* TEKNOTEL_RING_BUFFER_H */
