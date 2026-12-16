#include <stdint.h>

/* Simulated memory-mapped hardware registers */
volatile uint16_t HW_REG_ADC_RAW = 2048U;
volatile uint8_t  HW_REG_PWM_DUTY = 0U;
volatile uint32_t HW_REG_SYSTICK_MS = 0U;

static int16_t  g_setpoint_deci_c = 400;
static uint8_t  g_fan_active = 0U;
static uint32_t g_last_sample_ms = 0U;

/* Legacy monolithic polling loop */
void legacy_controller_poll(void) {
    if (HW_REG_SYSTICK_MS < g_last_sample_ms + 100U) {
        return;
    }
    g_last_sample_ms = HW_REG_SYSTICK_MS;

    uint16_t raw = HW_REG_ADC_RAW;
    int16_t temp_deci_c = (int16_t)(-200 + (((int32_t)raw * 1200) / 4095));

    if (!g_fan_active && temp_deci_c >= g_setpoint_deci_c) {
        g_fan_active = 1U;
    } else if (g_fan_active && temp_deci_c <= (g_setpoint_deci_c - 20)) {
        g_fan_active = 0U;
    }

    if (temp_deci_c >= (g_setpoint_deci_c + 100)) {
        HW_REG_PWM_DUTY = 100U;
    } else if (g_fan_active) {
        HW_REG_PWM_DUTY = 75U;
    } else {
        HW_REG_PWM_DUTY = 0U;
    }
}
