#ifndef TEKNOTEL_MOCK_HAL_H
#define TEKNOTEL_MOCK_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ring_buffer.h"
#include "thermal_controller.h"

typedef struct {
    uint32_t now_ms;

    uint16_t adc_raw;
    bool     adc_ok;
    int      adc_read_calls;

    uint8_t  last_pwm_duty;
    int      pwm_set_calls;

    ring_buffer_t rx_rb;
    uint8_t       rx_storage[128];

    uint8_t  tx_buf[128];
    size_t   tx_len;
} mock_hal_t;

static uint32_t mock_clock_now(void *ctx) {
    return ((mock_hal_t *)ctx)->now_ms;
}

static bool mock_adc_read(void *ctx, uint16_t *out_raw) {
    mock_hal_t *m = (mock_hal_t *)ctx;
    m->adc_read_calls++;
    if (!m->adc_ok) {
        return false;
    }
    *out_raw = m->adc_raw;
    return true;
}

static void mock_pwm_set(void *ctx, uint8_t duty_pct) {
    mock_hal_t *m = (mock_hal_t *)ctx;
    m->last_pwm_duty = duty_pct;
    m->pwm_set_calls++;
}

static size_t mock_comm_read(void *ctx, uint8_t *buf, size_t max_len) {
    mock_hal_t *m = (mock_hal_t *)ctx;
    size_t n = 0U;
    while (n < max_len && rb_pop(&m->rx_rb, &buf[n])) {
        n++;
    }
    return n;
}

static size_t mock_comm_write(void *ctx, const uint8_t *buf, size_t len) {
    mock_hal_t *m = (mock_hal_t *)ctx;
    size_t avail = sizeof(m->tx_buf) - m->tx_len;
    size_t to_copy = (len < avail) ? len : avail;
    memcpy(&m->tx_buf[m->tx_len], buf, to_copy);
    m->tx_len += to_copy;
    return to_copy;
}

static inline void mock_hal_init(mock_hal_t *m, thermal_ports_t *ports) {
    memset(m, 0, sizeof(*m));
    m->adc_ok = true;
    m->adc_raw = 1900U; /* ~35.6 C */
    rb_init(&m->rx_rb, m->rx_storage, sizeof(m->rx_storage));

    ports->clock.ctx = m;
    ports->clock.now_ms = mock_clock_now;
    ports->adc.ctx = m;
    ports->adc.read_raw = mock_adc_read;
    ports->pwm.ctx = m;
    ports->pwm.set_duty_pct = mock_pwm_set;
    ports->comm.ctx = m;
    ports->comm.read = mock_comm_read;
    ports->comm.write = mock_comm_write;
}

static inline void mock_hal_feed_rx(mock_hal_t *m, const uint8_t *bytes, size_t len) {
    for (size_t i = 0; i < len; i++) {
        rb_push(&m->rx_rb, bytes[i]);
    }
}

#endif /* TEKNOTEL_MOCK_HAL_H */
