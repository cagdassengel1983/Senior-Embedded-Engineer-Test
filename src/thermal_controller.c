#include "thermal_controller.h"

#include <string.h>

static void thermal_process_comm(thermal_controller_t *ctrl);
static void thermal_sample_and_control(thermal_controller_t *ctrl);
static void thermal_send_status(thermal_controller_t *ctrl);
static void thermal_handle_setpoint(thermal_controller_t *ctrl, const proto_frame_t *frame);
static void thermal_send_frame(thermal_controller_t *ctrl, const proto_frame_t *frame);

void thermal_controller_init(thermal_controller_t *ctrl, const thermal_ports_t *ports) {
    memset(ctrl, 0, sizeof(*ctrl));
    ctrl->ports = *ports;
    ctrl->setpoint_deci_c = THERMAL_DEFAULT_SETPOINT_DECI_C;
    ctrl->state = THERMAL_STATE_OK;
    proto_parser_init(&ctrl->parser);
}

void thermal_controller_step(thermal_controller_t *ctrl) {
    uint32_t now = ctrl->ports.clock.now_ms(ctrl->ports.clock.ctx);

    if (!ctrl->has_sampled ||
        (uint32_t)(now - ctrl->last_sample_ms) >= THERMAL_SAMPLE_PERIOD_MS)
    {
        ctrl->has_sampled = true;
        ctrl->last_sample_ms = now;
        thermal_sample_and_control(ctrl);
    }
    thermal_process_comm(ctrl);
}

static void thermal_sample_and_control(thermal_controller_t *ctrl) {
    uint16_t raw;
    bool adc_ok;

    adc_ok = ctrl->ports.adc.read_raw(ctrl->ports.adc.ctx, &raw);

    if (!adc_ok) {
        ctrl->fault_flags = THERMAL_FAULT_ADC_READ;
    } else if (raw <= THERMAL_ADC_FAULT_LOW || raw >= THERMAL_ADC_FAULT_HIGH) {
        ctrl->fault_flags = THERMAL_FAULT_SENSOR_RAIL;
    } else {
        ctrl->fault_flags = THERMAL_FAULT_NONE;
    }

    if (ctrl->fault_flags != THERMAL_FAULT_NONE) {
        // Fail-safe operation
        ctrl->state = THERMAL_STATE_FAULT;
        ctrl->fan_duty_pct = THERMAL_FAN_DUTY_MAX;
        ctrl->fan_active = true;
    } else {
        // Normal thermal control
        ctrl->last_temp_deci_c =-200 + (int16_t)(((int32_t)raw * 1200) / 4095);

        if (ctrl->last_temp_deci_c >= ctrl->setpoint_deci_c) {
            ctrl->fan_active = true;
        } else if (ctrl->last_temp_deci_c <= ctrl->setpoint_deci_c - THERMAL_HYSTERESIS_DECI_C) {
            ctrl->fan_active = false;
        }

        if (ctrl->last_temp_deci_c >= ctrl->setpoint_deci_c + THERMAL_WARNING_OFFSET_DECI_C) {
            ctrl->fan_duty_pct = THERMAL_FAN_DUTY_MAX;
            ctrl->state = THERMAL_STATE_WARNING;
        } else {
            if (ctrl->fan_active) {
                ctrl->fan_duty_pct = THERMAL_FAN_DUTY_NORMAL;
            } else {
                ctrl->fan_duty_pct = THERMAL_FAN_DUTY_OFF;
            }
            ctrl->state = THERMAL_STATE_OK;
        }
    }
    ctrl->ports.pwm.set_duty_pct(ctrl->ports.pwm.ctx, ctrl->fan_duty_pct);
}

static void thermal_process_comm(thermal_controller_t *ctrl)
{
    uint8_t byte;
    proto_frame_t frame;

    while (ctrl->ports.comm.read(ctrl->ports.comm.ctx, &byte, 1U) > 0U)
    {
        // Feed protocol parser
        if (proto_parser_feed(&ctrl->parser, byte, &frame)) {
            switch (frame.cmd) {
                case CMD_GET_STATUS:
                    // GET_STATUS
                    thermal_send_status(ctrl);
                    break;

                case CMD_SET_SETPOINT:
                    // SET_SETPOINT
                    thermal_handle_setpoint(ctrl, &frame);
                    break;

                default:
                    // Ignore unsupported commands
                    break;
            }
        }
    }
}

static void thermal_send_status(thermal_controller_t *ctrl)
{
    uint8_t payload[6];
    proto_encode_i16_be(ctrl->last_temp_deci_c, payload);
    payload[2] = ctrl->fan_duty_pct;
    payload[3] = (uint8_t)ctrl->state;
    payload[4] = (ctrl->fault_flags >> 8U);
    payload[5] = (ctrl->fault_flags) & 0XFFU;

    proto_frame_t response;

    response.cmd = CMD_STATUS_RESP;
    response.len = (uint8_t)sizeof(payload);

    memcpy(response.payload, payload, sizeof(payload));

    thermal_send_frame(ctrl, &response);
}

static void thermal_handle_setpoint(thermal_controller_t *ctrl, const proto_frame_t *frame)
{
    uint8_t ack = 0x01;
    // Validate payload length
    if(frame->len == 2) {
        int16_t new_setpoint;
        // Decode setpoint
        new_setpoint = proto_decode_i16_be(frame->payload);

        // Validate setpoint range
        if(new_setpoint >= THERMAL_MIN_SETPOINT_DECI_C && new_setpoint <= THERMAL_MAX_SETPOINT_DECI_C) {
            ctrl->setpoint_deci_c = new_setpoint;
            ack = 0;
        }
    }
    // Send ACK
    proto_frame_t response;

    response.cmd = CMD_ACK;
    response.len = 1U;
    response.payload[0] = ack;

    thermal_send_frame(ctrl, &response);
}

static void thermal_send_frame(thermal_controller_t *ctrl, const proto_frame_t *frame) {

    uint8_t tx_buf[PROTO_MAX_FRAME_SIZE];

    size_t tx_len = proto_encode(frame, tx_buf, sizeof(tx_buf));

    if (tx_len > 0U) {
        // Send frame
        ctrl->ports.comm.write(ctrl->ports.comm.ctx, tx_buf, tx_len);
    }
}