#ifndef TEKNOTEL_HAL_COMM_H
#define TEKNOTEL_HAL_COMM_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    void *ctx;
    /* Non-blocking read of up to max_len bytes. Returns bytes read. */
    size_t (*read)(void *ctx, uint8_t *buf, size_t max_len);
    /* Non-blocking write of len bytes. Returns bytes written. */
    size_t (*write)(void *ctx, const uint8_t *buf, size_t len);
} hal_comm_port_t;

#endif /* TEKNOTEL_HAL_COMM_H */
