# Tandy Deluxe Wireless Joystick Mod

Read HANDOFF.md and v2/README.md when resuming work. This is the CoCo-Synthesis Bluetooth joystick transmitter. The CoCo-BTC receiver is a separate project.

- Develop the common FireBeetle 2 ESP32-C6 firmware under v2/Deluxe. Preserve the original root sketch and photos for older builds.
- Keep both harnesses on one image. Keep the PCjr pot jumper, unused lugs, existing case and charging-only port. GPIO19 is reserved for the PCjr pot return. Both switches return to actual GND.
- Keep full-range Bluetooth reporting for Windows. The CoCo-BTC receiver handles the 64-position CoCo conversion.
- Run the C++ tests and Node portal checks under v2/tests, then v2/build.ps1. Distinguish an object compile from a linked Arduino binary. Never assume an ESP board identity from a COM number.
- Record bench results, unresolved issues and the next test in HANDOFF.md. Keep setup keys, serial identifiers and local build outputs out of Git.
