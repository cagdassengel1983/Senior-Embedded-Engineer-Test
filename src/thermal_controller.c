#include "thermal_controller.h"

#include <string.h>

void thermal_controller_init(thermal_controller_t *ctrl, const thermal_ports_t *ports) {
    memset(ctrl, 0, sizeof(*ctrl));
    ctrl->ports = *ports;
    ctrl->setpoint_deci_c = THERMAL_DEFAULT_SETPOINT_DECI_C;
    ctrl->state = THERMAL_STATE_OK;
    proto_parser_init(&ctrl->parser);
}

void thermal_controller_step(thermal_controller_t *ctrl) {
    /* TODO (Task 1): Implement periodic ADC sampling, fault handling,
     * hysteresis control, and binary protocol command processing. */
    (void)ctrl;
}
