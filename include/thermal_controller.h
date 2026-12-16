#ifndef TEKNOTEL_THERMAL_CONTROLLER_H
#define TEKNOTEL_THERMAL_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

#include "ports/hal_adc.h"
#include "ports/hal_clock.h"
#include "ports/hal_comm.h"
#include "ports/hal_pwm.h"
#include "protocol.h"

#define THERMAL_DEFAULT_SETPOINT_DECI_C 400   /* 40.0 C */
#define THERMAL_MIN_SETPOINT_DECI_C     100   /* 10.0 C */
#define THERMAL_MAX_SETPOINT_DECI_C     800   /* 80.0 C */
#define THERMAL_HYSTERESIS_DECI_C       20    /*  2.0 C */
#define THERMAL_WARNING_OFFSET_DECI_C   100   /* 10.0 C above setpoint */

#define THERMAL_SAMPLE_PERIOD_MS        100U
#define THERMAL_ADC_FAULT_LOW           10U
#define THERMAL_ADC_FAULT_HIGH          4085U

#define THERMAL_FAN_DUTY_OFF            0U
#define THERMAL_FAN_DUTY_NORMAL         75U
#define THERMAL_FAN_DUTY_MAX            100U

#define THERMAL_FAULT_NONE              0x0000U
#define THERMAL_FAULT_ADC_READ          0x0001U
#define THERMAL_FAULT_SENSOR_RAIL       0x0002U

typedef enum {
    THERMAL_STATE_OK = 0,
    THERMAL_STATE_WARNING = 1,
    THERMAL_STATE_FAULT = 2
} thermal_state_t;

typedef struct {
    hal_clock_port_t clock;
    hal_adc_port_t   adc;
    hal_pwm_port_t   pwm;
    hal_comm_port_t  comm;
} thermal_ports_t;

typedef struct {
    thermal_ports_t ports;
    proto_parser_t  parser;

    int16_t         setpoint_deci_c;
    int16_t         last_temp_deci_c;
    uint8_t         fan_duty_pct;
    bool            fan_active;
    thermal_state_t state;
    uint16_t        fault_flags;

    uint32_t        last_sample_ms;
    bool            has_sampled;
} thermal_controller_t;

void thermal_controller_init(thermal_controller_t *ctrl, const thermal_ports_t *ports);
void thermal_controller_step(thermal_controller_t *ctrl);

#endif /* TEKNOTEL_THERMAL_CONTROLLER_H */
