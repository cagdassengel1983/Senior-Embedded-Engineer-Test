# Teknotel Senior Embedded Engineer — Take-Home Assessment

**Suggested Time:** ~2 hours (please do not over-invest; we value clean architecture and pragmatic trade-offs over perfection).

## Scenario
We are modernizing an industrial thermal control node running on a resource-constrained microcontroller.
The legacy implementation (`src/legacy_controller.c`) is tightly coupled to hardware registers and global state, making it untestable off-target. Meanwhile, our field team reported intermittent communication drops and incorrect setpoints from our desktop companion app.

## Getting Started
Requires `gcc` (or `clang`) and `make`:
```bash
make test    # Compiles and runs the unit test suite
make sim     # Compiles the host-side firmware simulator
```
Out of the box, the project compiles cleanly with several intentionally failing tests.

## Your Tasks

### Task 1: Refactor to Hexagonal Architecture (`src/thermal_controller.c`)
Implement `thermal_controller.h` using the dependency-injected port interfaces in `include/ports/` so the core domain logic has **no hardware register dependencies, no global mutable state, and no dynamic memory allocation (`malloc`/`free`)**.

Functional requirements:
1. **Sampling Period:** Sample the ADC every `THERMAL_SAMPLE_PERIOD_MS` (100 ms) using wrap-around-safe `uint32_t` tick arithmetic.
2. **Temperature Conversion:** Convert 12-bit raw ADC (`0..4095`) to tenths of a degree Celsius (`deci-C`):
   `temp_deci_c = -200 + (int16_t)(((int32_t)raw * 1200) / 4095)`
3. **Sensor Fault Detection (Fail-Safe):**
   - If `adc.read_raw()` returns `false`, set `THERMAL_FAULT_ADC_READ`.
   - If `raw <= THERMAL_ADC_FAULT_LOW` (short-to-GND) or `raw >= THERMAL_ADC_FAULT_HIGH` (open-circuit), set `THERMAL_FAULT_SENSOR_RAIL`.
   - On any fault: set state to `THERMAL_STATE_FAULT` and drive fan PWM to **100%**.
   - Recover automatically when a subsequent valid reading is received.
4. **Hysteresis Fan Control (Healthy State):**
   - Turn fan **ON (75%)** when `temp_deci_c >= setpoint_deci_c`.
   - Turn fan **OFF (0%)** when `temp_deci_c <= setpoint_deci_c - THERMAL_HYSTERESIS_DECI_C`.
   - If `temp_deci_c >= setpoint_deci_c + 100` (10.0 °C over setpoint): set fan to **100%** and state to `THERMAL_STATE_WARNING`; otherwise state is `THERMAL_STATE_OK`.
5. **Command Handling (Every `step()` call):**
   - Drain incoming bytes from `comm.read()` into `proto_parser_feed()`.
   - `CMD_GET_STATUS (0x01)`: reply with `CMD_STATUS_RESP (0x81)` containing 6-byte payload: `[temp_deci_c (i16 BE), fan_duty_pct (u8), state (u8), fault_flags (u16 BE)]`.
   - `CMD_SET_SETPOINT (0x02)`: expect 2-byte `int16_t` BE payload. If within `[100, 800]` (10.0–80.0 °C), update setpoint and reply `CMD_ACK (0x82)` with `[0x00]`; otherwise keep old setpoint and reply `CMD_ACK (0x82)` with `[0x01]`.

### Task 2: Diagnose & Fix Protocol Bugs (`src/protocol.c`)
Fix the communication protocol defects exposed by the failing protocol unit tests (stream resynchronization, malformed frame safety, and wire endianness).

### Task 3: Expand Unit Tests (`tests/test_main.c`)
Using `tests/mocks/mock_hal.h`, add unit tests covering:
- Hysteresis boundaries and over-temperature warning boost.
- Sensor rail fault (short/open) fail-safe behavior and recovery.
- `uint32_t` millisecond tick wrap-around near `UINT32_MAX`.
- End-to-end command/response handling (`CMD_SET_SETPOINT` valid/invalid & `CMD_GET_STATUS`) via the mock comm port.

### Task 4: Architecture & Debugging Notes (`DESIGN.md`)
Spend ~10–15 minutes writing concise bullet points in `DESIGN.md`. We will use this as the launchpad for our second technical interview.

## Submission
Please submit a link to your forked repository containing your code changes and completed `DESIGN.md`.
