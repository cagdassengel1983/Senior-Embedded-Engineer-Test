#include "mocks/mock_hal.h"
#include "protocol.h"
#include "ring_buffer.h"
#include "test_framework.h"
#include "thermal_controller.h"

static void test_controller_hysteresis(void);
static uint16_t temp_to_adc_raw(int16_t temp_deci_c);

/* --- Ring Buffer Tests (Passing Baseline) --- */

static void test_ring_buffer_basic(void) {
    uint8_t storage[4];
    ring_buffer_t rb;
    rb_init(&rb, storage, sizeof(storage));

    ASSERT_TRUE(rb_is_empty(&rb));
    ASSERT_TRUE(rb_push(&rb, 0x11));
    ASSERT_TRUE(rb_push(&rb, 0x22));
    ASSERT_TRUE(rb_push(&rb, 0x33));
    ASSERT_TRUE(!rb_push(&rb, 0x44)); /* Usable capacity is 3 */
    ASSERT_EQ(3, rb_count(&rb));

    uint8_t val = 0;
    ASSERT_TRUE(rb_pop(&rb, &val));
    ASSERT_EQ(0x11, val);
    ASSERT_TRUE(rb_push(&rb, 0x44)); /* Wrap around */
    ASSERT_TRUE(rb_pop(&rb, &val));
    ASSERT_EQ(0x22, val);
}

/* --- Protocol Tests (Task 2: Diagnose & Fix Bugs) --- */

static void test_protocol_crc8_vectors(void) {
    const uint8_t get_status_body[] = { 0x01, 0x00 };
    ASSERT_EQ(0x15, proto_crc8(get_status_body, sizeof(get_status_body)));

    const uint8_t set_sp_body[] = { 0x02, 0x02, 0x01, 0x90 };
    ASSERT_EQ(0x16, proto_crc8(set_sp_body, sizeof(set_sp_body)));
}

static void test_protocol_resync_double_sof(void) {
    /* Field capture: stray 0xAA noise byte immediately preceding valid SOF (0xAA 0x55) */
    const uint8_t stream[] = { 0xAA, 0xAA, 0x55, 0x01, 0x00, 0x15 };
    proto_parser_t parser;
    proto_frame_t frame;
    proto_parser_init(&parser);

    bool got_frame = false;
    for (size_t i = 0; i < sizeof(stream); i++) {
        if (proto_parser_feed(&parser, stream[i], &frame)) {
            got_frame = true;
        }
    }

    ASSERT_TRUE(got_frame);
    ASSERT_EQ(CMD_GET_STATUS, frame.cmd);
    ASSERT_EQ(0, frame.len);
}

static void test_protocol_oversized_length_recovery(void) {
    /* Corrupted header claims LEN=0x20 (> PROTO_MAX_PAYLOAD), followed immediately
     * by a valid CMD_GET_STATUS frame. Parser must reject the bad LEN immediately
     * and synchronize onto the subsequent valid frame. */
    const uint8_t stream[] = {
        0xAA, 0x55, 0x02, 0x20,
        0xAA, 0x55, 0x01, 0x00, 0x15
    };
    proto_parser_t parser;
    proto_frame_t frame;
    proto_parser_init(&parser);

    bool got_frame = false;
    for (size_t i = 0; i < sizeof(stream); i++) {
        if (proto_parser_feed(&parser, stream[i], &frame)) {
            got_frame = true;
        }
    }

    ASSERT_TRUE(got_frame);
    ASSERT_EQ(CMD_GET_STATUS, frame.cmd);
}

static void test_protocol_i16_big_endian(void) {
    const uint8_t pos_400[2] = { 0x01, 0x90 }; /* +40.0 C */
    const uint8_t neg_100[2] = { 0xFF, 0x9C }; /* -10.0 C */

    ASSERT_EQ(400, proto_decode_i16_be(pos_400));
    ASSERT_EQ(-100, proto_decode_i16_be(neg_100));
}

/* --- Thermal Controller Tests (Task 1 & Task 3) --- */

static void test_controller_turns_fan_on_at_setpoint(void) {
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    /* Sample at t=0 with raw=2048 (~40.0 C, equal to default setpoint 40.0 C) */
    hal.now_ms = 0U;
    hal.adc_raw = 2048U;
    thermal_controller_step(&ctrl);

    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, hal.last_pwm_duty);
}

/* TODO (Task 3): Add tests for:
 * - Hysteresis band (fan stays ON at 38.6 C, turns OFF at <= 38.0 C)
 * - Over-temp warning (>= setpoint + 10.0 C -> 100% PWM, THERMAL_STATE_WARNING)
 * - Sensor short/open rail faults (<= 10 or >= 4085) & automatic recovery
 * - uint32_t tick wrap-around across UINT32_MAX
 * - CMD_SET_SETPOINT (valid & out-of-range) and CMD_GET_STATUS over mock comm
 */

static void test_controller_hysteresis(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    hal.adc_raw = temp_to_adc_raw(390);
    hal.now_ms = 0U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);

    hal.adc_raw = temp_to_adc_raw(400);
    hal.now_ms = 100U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, hal.last_pwm_duty);

    hal.adc_raw = temp_to_adc_raw(390);
    hal.now_ms = 200U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, hal.last_pwm_duty);

    hal.adc_raw = temp_to_adc_raw(380);
    hal.now_ms = 300U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);

    hal.adc_raw = temp_to_adc_raw(390);
    hal.now_ms = 400U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
}

static uint16_t temp_to_adc_raw(int16_t temp_deci_c)
{
    // Convert temperature to ADC raw value;
    return (uint16_t)((((int32_t)temp_deci_c + 200) * 4095 + 1199) / 1200);
}

static void test_controller_warning_boost(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    hal.adc_raw = temp_to_adc_raw(499);
    hal.now_ms = 0U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);

    hal.adc_raw = temp_to_adc_raw(500);
    hal.now_ms = 100U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_MAX, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_WARNING, ctrl.state);

    hal.adc_raw = temp_to_adc_raw(501);
    hal.now_ms = 200U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_MAX, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_WARNING, ctrl.state);

    hal.adc_raw = temp_to_adc_raw(499);
    hal.now_ms = 300U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
}

static void test_controller_sensor_fault_recovery(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    hal.adc_raw = temp_to_adc_raw(300);
    hal.now_ms = 0U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_NONE, ctrl.fault_flags);

    hal.adc_raw = THERMAL_ADC_FAULT_LOW;
    hal.now_ms = 100U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_MAX, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_FAULT, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_SENSOR_RAIL, ctrl.fault_flags);

    hal.adc_raw = temp_to_adc_raw(300);
    hal.now_ms = 200U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_NONE, ctrl.fault_flags);

    hal.adc_raw = THERMAL_ADC_FAULT_HIGH;
    hal.now_ms = 300U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_MAX, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_FAULT, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_SENSOR_RAIL, ctrl.fault_flags);

    hal.adc_raw = temp_to_adc_raw(300);
    hal.now_ms = 400U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_NONE, ctrl.fault_flags);
}

static void test_controller_adc_read_failure(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    hal.adc_raw = temp_to_adc_raw(300);
    hal.adc_ok = true;
    hal.now_ms = 0U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_NONE, ctrl.fault_flags);

    hal.adc_ok = false;
    hal.now_ms = 100U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_MAX, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_FAULT, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_ADC_READ, ctrl.fault_flags);

    hal.adc_ok = true;
    hal.now_ms = 200U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(THERMAL_FAN_DUTY_OFF, hal.last_pwm_duty);
    ASSERT_EQ(THERMAL_STATE_OK, ctrl.state);
    ASSERT_EQ(THERMAL_FAULT_NONE, ctrl.fault_flags);
}

static void test_controller_tick_wraparound(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    hal.adc_raw = temp_to_adc_raw(300);

    hal.now_ms = UINT32_MAX - 49U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(1, hal.adc_read_calls);

    hal.now_ms = UINT32_MAX;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(1, hal.adc_read_calls);

    hal.now_ms = 0U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(1, hal.adc_read_calls);

    hal.now_ms = 49U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(1, hal.adc_read_calls);

    hal.now_ms = 50U;
    thermal_controller_step(&ctrl);
    ASSERT_EQ(2, hal.adc_read_calls);
}

static void test_controller_setpoint_command(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    proto_frame_t request;
    uint8_t tx_buf[PROTO_MAX_FRAME_SIZE];
    size_t tx_len;

    // Valid setpoint: update and acknowledge success.
    request.cmd = CMD_SET_SETPOINT;
    request.len = 2U;
    proto_encode_i16_be(500, request.payload);

    tx_len = proto_encode(&request, tx_buf, sizeof(tx_buf));
    ASSERT_EQ(7U, tx_len);

    mock_hal_feed_rx(&hal, tx_buf, tx_len);
    thermal_controller_step(&ctrl);
    ASSERT_EQ(500, ctrl.setpoint_deci_c);

    proto_parser_t response_parser;
    proto_frame_t response;
    bool response_received = false;

    proto_parser_init(&response_parser);

    for(size_t i = 0; i < hal.tx_len; i++) {
        if(proto_parser_feed(&response_parser, hal.tx_buf[i], &response)) {
            response_received = true;
            break;
        }
    }

    ASSERT_TRUE(response_received);

    ASSERT_EQ(CMD_ACK, response.cmd);
    ASSERT_EQ(1U, response.len);
    ASSERT_EQ(0U, response.payload[0]);

    hal.tx_len = 0U;
    response_received = false;
    proto_parser_init(&response_parser);

    // Invalid setpoint: preserve previous value and reject.
    request.cmd = CMD_SET_SETPOINT;
    request.len = 2U;
    proto_encode_i16_be(900, request.payload);

    tx_len = proto_encode(&request, tx_buf, sizeof(tx_buf));
    ASSERT_EQ(7U, tx_len);

    mock_hal_feed_rx(&hal, tx_buf, tx_len);
    thermal_controller_step(&ctrl);
    ASSERT_EQ(500, ctrl.setpoint_deci_c);

    for(size_t i = 0; i < hal.tx_len; i++) {
        if(proto_parser_feed(&response_parser, hal.tx_buf[i], &response)) {
            response_received = true;
            break;
        }
    }

    ASSERT_TRUE(response_received);

    ASSERT_EQ(CMD_ACK, response.cmd);
    ASSERT_EQ(1U, response.len);
    ASSERT_EQ(1U, response.payload[0]);
}

static void test_controller_get_status(void)
{
    mock_hal_t hal;
    thermal_ports_t ports;
    mock_hal_init(&hal, &ports);

    thermal_controller_t ctrl;
    thermal_controller_init(&ctrl, &ports);

    proto_frame_t request;
    uint8_t tx_buf[PROTO_MAX_FRAME_SIZE];
    size_t tx_len;

    hal.adc_raw = temp_to_adc_raw(450);
    hal.now_ms = 0U;
    request.cmd = CMD_GET_STATUS;
    request.len = 0U;

    tx_len = proto_encode(&request, tx_buf, sizeof(tx_buf));
    ASSERT_EQ(5U, tx_len);

    mock_hal_feed_rx(&hal, tx_buf, tx_len);
    thermal_controller_step(&ctrl);

    proto_parser_t response_parser;
    proto_frame_t response;
    bool response_received = false;

    proto_parser_init(&response_parser);

    for(size_t i = 0; i < hal.tx_len; i++) {
        if(proto_parser_feed(&response_parser, hal.tx_buf[i], &response)) {
            response_received = true;
            break;
        }
    }

    ASSERT_TRUE(response_received);

    ASSERT_EQ(CMD_STATUS_RESP, response.cmd);
    ASSERT_EQ(6U, response.len);
    ASSERT_EQ(450, proto_decode_i16_be(response.payload));
    ASSERT_EQ(THERMAL_FAN_DUTY_NORMAL, response.payload[2]);
    ASSERT_EQ(THERMAL_STATE_OK, response.payload[3]);

    uint16_t fault_flags = ((uint16_t)response.payload[4] << 8U) | (uint16_t)response.payload[5];
    ASSERT_EQ(THERMAL_FAULT_NONE, fault_flags);
}

int main(void) {
    RUN_TEST(test_ring_buffer_basic);
    RUN_TEST(test_protocol_crc8_vectors);
    RUN_TEST(test_protocol_resync_double_sof);
    RUN_TEST(test_protocol_oversized_length_recovery);
    RUN_TEST(test_protocol_i16_big_endian);
    RUN_TEST(test_controller_turns_fan_on_at_setpoint);
    RUN_TEST(test_controller_hysteresis);
    RUN_TEST(test_controller_warning_boost);
    RUN_TEST(test_controller_sensor_fault_recovery);
    RUN_TEST(test_controller_adc_read_failure);
    RUN_TEST(test_controller_tick_wraparound);
    RUN_TEST(test_controller_setpoint_command);
    RUN_TEST(test_controller_get_status);

    printf("\nSummary: %d/%d tests passed.\n", g_tests_run - g_tests_failed, g_tests_run);
    return (g_tests_failed == 0) ? 0 : 1;
}
