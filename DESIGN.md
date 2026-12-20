# Design & Troubleshooting Notes

Please keep answers concise (bullet points preferred). We will discuss these in depth during Interview 2.

## 1. Companion Application Architecture (OO & SOLID)
Suppose we need a desktop or web companion tool (e.g., C#, C++, or TypeScript) for technicians to configure setpoints, view live telemetry plots, and replay captured logs using the binary protocol in `protocol.h`.
- How would you structure the application layers and interfaces using OO/SOLID principles so it can talk to either a real RS-485/UART device or the `firmware_sim` process?

  Separate the application into Presentation, Application, Protocol, and Transport layers, each with a distinct responsibility.

  Define a common transport interface for real hardware and the firmware simulator. Select and inject the appropriate implementation at startup.

  Keep frame encoding, parsing, CRC validation, and endianness handling independent of the transport layer.

  Use a common telemetry source interface for live data and recorded log replay, allowing the same visualization components to be reused.

  Keep interfaces small and focused on their responsibilities.

  Use mock transports to test application and protocol logic without physical hardware.

## 2. Vertical Troubleshooting Scenario
A field unit exhibits two symptoms: the fan never spins up during thermal stress, and the companion app logs intermittent CRC errors.
- Walk through how you would isolate the root cause across all three layers:
  1. **Hardware / Electronics** (multimeter / oscilloscope)

      Check the fan supply voltage, power connections, and driver circuit using a multimeter.

      Use an oscilloscope to verify PWM duty cycle, frequency, and voltage levels at the MCU output and fan driver.

      Measure the ADC input voltage, calculate the expected raw ADC value using the reference voltage, and compare it with the value observed in the debugger.

  2. **Communications** (logic analyzer / Wireshark / serial capture)

      Verify RS-485 termination, biasing, grounding, and cable connections.

      Use an oscilloscope to inspect differential signal quality, reflections, and electrical noise.

      Verify UART baud rate, parity, stop bits, and RS-485 driver enable timing.

      Capture transmitted and received frames using a logic analyzer and serial logging.

      Compare raw bytes and independently calculate the CRC to isolate firmware, communication, or application-side errors.

  3. **Firmware / Application** (IDE debugger / logging)

      Use the debugger to monitor raw ADC values, calculated temperature, setpoint, fault flags, controller state, and fan duty cycle.

      Verify that periodic sampling, hysteresis, and warning thresholds behave as expected.

      Check whether the PWM port receives the correct duty cycle and whether the hardware driver applies it correctly.

      Inspect protocol parsing, frame lengths, CRC calculation, and byte order on both firmware and application sides.

      Correlate timestamped firmware and application logs to identify intermittent failures.

      Reproduce the issue using the firmware simulator and mock HAL, where possible, and add regression tests once the root cause is identified.

## 3. Trade-Offs & Next Steps
- What compromises did you make for the 2-hour scope, and what would you harden before shipping this to production (e.g., ISR concurrency, DMA, RTOS tasking, MISRA/static analysis)?

  **Trade-Offs**

  Used a simple cooperative execution model instead of introducing RTOS tasks and synchronization complexity.

  Used fixed-size buffers and integer arithmetic to keep memory usage predictable and avoid dynamic allocation.

  Prioritized core functionality, fail-safe behavior, protocol correctness, and unit testing.

  Applied setpoint changes during the next scheduled control cycle.

  Kept communication handling simple, without implementing TX buffering or partial-write recovery.

  **Production Improvements**

  Ensure ISR-safe ring buffer access and proper synchronization between interrupt and application contexts.

  Consider DMA-based UART and ADC handling to reduce CPU load.

  Limit communication processing per cycle to maintain predictable thermal control timing under heavy traffic.

  Implement TX buffering, partial-write handling, communication timeouts, and error counters.

  Add watchdog supervision and verify fail-safe behavior during hardware and software failures.

  Apply MISRA C guidelines, static analysis, and stricter compiler warnings.

  Extend testing with malformed frames, stress tests, hardware-in-the-loop tests, and long-duration reliability tests.