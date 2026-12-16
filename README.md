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
