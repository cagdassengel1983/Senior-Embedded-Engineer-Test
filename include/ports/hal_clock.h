#ifndef TEKNOTEL_HAL_CLOCK_H
#define TEKNOTEL_HAL_CLOCK_H

#include <stdint.h>

typedef struct {
    void *ctx;
    uint32_t (*now_ms)(void *ctx);
} hal_clock_port_t;

#endif /* TEKNOTEL_HAL_CLOCK_H */
