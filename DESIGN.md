# Design & Troubleshooting Notes

Please keep answers concise (bullet points preferred). We will discuss these in depth during Interview 2.

## 1. Companion Application Architecture (OO & SOLID)
Suppose we need a desktop or web companion tool (e.g., C#, C++, or TypeScript) for technicians to configure setpoints, view live telemetry plots, and replay captured logs using the binary protocol in `protocol.h`.
- How would you structure the application layers and interfaces using OO/SOLID principles so it can talk to either a real RS-485/UART device or the `firmware_sim` process?

## 2. Vertical Troubleshooting Scenario
A field unit exhibits two symptoms: the fan never spins up during thermal stress, and the companion app logs intermittent CRC errors.
- Walk through how you would isolate the root cause across all three layers:
  1. **Hardware / Electronics** (multimeter / oscilloscope)
  2. **Communications** (logic analyzer / Wireshark / serial capture)
  3. **Firmware / Application** (IDE debugger / logging)

## 3. Trade-Offs & Next Steps
- What compromises did you make for the 2-hour scope, and what would you harden before shipping this to production (e.g., ISR concurrency, DMA, RTOS tasking, MISRA/static analysis)?