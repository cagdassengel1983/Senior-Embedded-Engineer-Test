#ifndef TEKNOTEL_HAL_ADC_H
#define TEKNOTEL_HAL_ADC_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    void *ctx;
    /* Reads 12-bit raw ADC sample (0..4095). Returns false on hardware/bus error. */
    bool (*read_raw)(void *ctx, uint16_t *out_raw);
} hal_adc_port_t;

#endif /* TEKNOTEL_HAL_ADC_H */
