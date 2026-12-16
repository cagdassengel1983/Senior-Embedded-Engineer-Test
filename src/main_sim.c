#include <stdio.h>
#include <string.h>

#include "ring_buffer.h"
#include "thermal_controller.h"

typedef struct {
    uint32_t now_ms;
    int32_t  sim_temp_deci_c;
    uint8_t  fan_duty_pct;
    ring_buffer_t rx_rb;
    uint8_t rx_storage[64];
} sim_env_t;

static uint32_t sim_clock_now(void *ctx) {
    return ((sim_env_t *)ctx)->now_ms;
}

static bool sim_adc_read(void *ctx, uint16_t *out_raw) {
    sim_env_t *env = (sim_env_t *)ctx;
    int32_t clamped = env->sim_temp_deci_c;
    if (clamped < -200) clamped = -200;
    if (clamped > 1000) clamped = 1000;
    *out_raw = (uint16_t)(((clamped + 200) * 4095) / 1200);
    return true;
}

static void sim_pwm_set(void *ctx, uint8_t duty_pct) {
    ((sim_env_t *)ctx)->fan_duty_pct = duty_pct;
}

static size_t sim_comm_read(void *ctx, uint8_t *buf, size_t max_len) {
    sim_env_t *env = (sim_env_t *)ctx;
    size_t n = 0U;
    while (n < max_len && rb_pop(&env->rx_rb, &buf[n])) {
        n++;
    }
    return n;
}

static size_t sim_comm_write(void *ctx, const uint8_t *buf, size_t len) {
    (void)ctx;
    printf("  [TX Frame %zu bytes]:", len);
    for (size_t i = 0; i < len; i++) {
        printf(" %02X", buf[i]);
    }
    printf("\n");
    return len;
}

int main(void) {
    sim_env_t env;
    memset(&env, 0, sizeof(env));
    env.sim_temp_deci_c = 360; /* Start at 36.0 C */
    rb_init(&env.rx_rb, env.rx_storage, sizeof(env.rx_storage));

    thermal_ports_t ports = {
        .clock = { .ctx = &env, .now_ms = sim_clock_now },
        .adc   = { .ctx = &env, .read_raw = sim_adc_read },
        .pwm   = { .ctx = &env, .set_duty_pct = sim_pwm_set },
        .comm  = { .ctx = &env, .read = sim_comm_read, .write = sim_comm_write }
    };

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    printf("Teknotel Thermal Node Simulator (15 steps @ 100ms)\n");
    for (int step = 0; step < 15; step++) {
        env.now_ms = (uint32_t)(step * 100);

        /* Inject a CMD_GET_STATUS frame on step 5 */
        if (step == 5) {
            const uint8_t get_status[] = { 0xAA, 0x55, 0x01, 0x00, 0x15 };
            for (size_t i = 0; i < sizeof(get_status); i++) {
                rb_push(&env.rx_rb, get_status[i]);
            }
        }

        thermal_controller_step(&ctrl);

        printf("t=%4u ms | temp=%4.1f C | fan=%3u%% | state=%d\n",
               env.now_ms, env.sim_temp_deci_c / 10.0, env.fan_duty_pct, (int)ctrl.state);

        /* Simple thermal plant model: heater adds +1.5 C/tick, fan cools proportional to duty */
        env.sim_temp_deci_c += 15 - (int32_t)(env.fan_duty_pct / 4U);
    }

    return 0;
}
