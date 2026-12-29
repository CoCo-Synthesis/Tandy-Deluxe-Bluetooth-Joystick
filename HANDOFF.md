# Firmware handoff - 2026-12-29

Active branch `firmware/firebeetle-c6-v2` in CoCo-Synthesis/Tandy-Deluxe-Bluetooth-Joystick. The root sketch is the legacy build. Start in [v2](v2/README.md) for wiring, commands, build settings and the acceptance checklist.

## Completed in source

- Ported the earlier alpha to this repository and preserved the original sketch.
- Added first-use detection, retry, persistent calibration, manual override and a re-detect command in the Wi-Fi portal. The reset command clears the calibration with confirmation.
- Added the one-edge SDA return, both-button wake support, storage lock, idle polling and five-minute deep sleep. One hold duration with direction replaces the 3/6/10 second scheme. The gesture choices are provisional pending physical testing.
- Local Wi-Fi setup supports OTA to the inactive slot. Images are unsigned. Do not distribute until update authentication and recovery have been tested.

## Resume here

1. Build v2/Deluxe/Deluxe.ino with Arduino-ESP32 3.3.11, the board and libraries in v2/README.md. Windows reported Illegal System DLL Relocation on launching the Espressif GCC driver. Clang generated an ESP32-C6 RISC-V object against the installed SDK. The C++ logic tests and mocked portal tests passed. A linked image and slot size remain unverified.
2. Re-enumerate USB devices and positively identify the ESP32-C6. The Windows session could see an Espressif USB serial device but opening the port returned access denied. Nothing was flashed. Preserve any existing device firmware and settings before a first USB install.
3. Test a known PCjr with the original jumper and all six wires. Record off/up/off ADC triples at center and travel extremes and compare with a three-terminal Tandy. Check for high-impedance noise, saturation and false detection with a bare board. Reset detection between harnesses. Confirm correct directions after calibration.
4. Verify each wake button, storage lock, BLE pairing and reconnection, sleep current, real Windows resolution, CoCo-BTC mapping and OTA failure recovery. The full bench plan is in v2/README.md.

Suggested next chat prompt: Continue the FireBeetle v2 firmware from HANDOFF.md. Check the compiler and USB device first, then verify the linked image before hardware testing.
