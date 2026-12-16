#ifndef TEKNOTEL_HAL_PWM_H
#define TEKNOTEL_HAL_PWM_H

#include <stdint.h>

typedef struct {
    void *ctx;
    /* Sets fan PWM duty cycle (0..100%). */
    void (*set_duty_pct)(void *ctx, uint8_t duty_pct);
} hal_pwm_port_t;

#endif /* TEKNOTEL_HAL_PWM_H */
