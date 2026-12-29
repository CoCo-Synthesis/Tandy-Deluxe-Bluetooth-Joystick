# Firmware handoff - 2026-12-29

Active branch `firmware/firebeetle-c6-v2` in CoCo-Synthesis/Tandy-Deluxe-Bluetooth-Joystick. The root sketch is the legacy build. Start in [v2](v2/README.md) for wiring, commands, build settings and the acceptance checklist.

## Completed in source

- Ported the earlier alpha to this repository and preserved the original sketch.
- Added first-use detection, retry, persistent calibration, manual override and a re-detect command in the Wi-Fi portal. The reset command clears the calibration with confirmation.
- Added the one-edge SDA return, both-button wake support, storage lock, idle polling and five-minute deep sleep. One hold duration with direction replaces the 3/6/10 second scheme. The gesture choices are provisional pending physical testing.
- Local Wi-Fi setup supports OTA to the inactive slot. Images are unsigned. Do not distribute until update authentication and recovery have been tested.

## Windows bench, alpha.3

- The restricted process reproduced the GCC DLL relocation and COM access errors. A normal Windows host process ran Espressif GCC 14.2.0 and esptool 5.3.1. No driver change was needed.
- Windows reported an Espressif USB Serial/JTAG interface. The ROM identified ESP32-C6FH4 revision 0.1, 4 MB embedded flash. The full original 4 MB backup verified against flash. It is private and ignored in the local .recovery directory. Preserve it. The prior partition table used smaller slots with the same NVS offset and length.
- Arduino-ESP32 3.3.11 with NimBLE-Arduino 2.3.4 failed at link with unresolved r_os_memblock_* and r_os_mempool_init. Use NimBLE-Arduino 2.5.1 with ESP32-BLE-Gamepad 0.7.3. The build script uses explicit library paths to avoid the older C:\Arduino copy and cloud-only duplicates.
- Added USB probe, live diagnostics, temporary PCjr bias, timed sleep, radio identity matching and a Python bench check. See v2/README.md. The C++17 tests, Node portal checks and independent Zig C6 object compile passed.
- The full Arduino link succeeded. Global data 51,216 bytes. The 1,427,872-byte application fits both 1,966,080-byte slots with 538,208 bytes spare per slot. Checked the app against the 4 MB merged image. Reverified the USB board against the original backup immediately before flashing. esptool verified the four separate writes, preserving NVS. Booted alpha.3 from app0.
- Owner confirmed a bare board. Example off/up/off triples were X 244/3297/1376 and Y 173/3296/1002. No profile saved. Forced pull-ups measured about 3296 to 3297, with initial peak-to-peak excursions of 12 and 16 codes. Added measured triples to the regression tests.
- Matched the BLE address from the USB board, paired Windows, saw authenticated status over serial and read 93% via GATT. On USB the divider reported about 4.14 to 4.15 V. Battery presence, state of charge and actual current remain unverified. The timed sleep test removed USB in 0.2 s and returned it after 10.5 s. Wake cause 4 (timer), authenticated BLE again by the first poll at 2.94 s uptime.
- Windows exposed two controllers with the same VID/PID. Matched the USB board radio to its HID path before opening it. Five identical 23-byte reports, report ID 3, X=Y=16384, both buttons released. The nearby joystick was not used. Repeat with the new bench.py --hid command during actual travel.
- Verified the setup AP against its USB-reported BSSID. A fresh Windows scan was sometimes needed. Read live values over HTTP. Rejected a short invalid image, a truncated application and an application with a corrupted validation hash (all HTTP 400). OTA accepted the same alpha.3 application in both directions. Saw trial=1 then 0, key retained, BLE reconnected. A simple RTS toggle did not reset this unit. A read-only esptool ROM connection during the next app1 trial forced reset and verified automatic rollback to app0. Original laptop Wi-Fi restored. All tests used the same version. No physical loss of power was simulated.
- Normal inactivity test on the bare board, without the diagnostic timer. Pending, BLE connected and buttons released at 297.55 s. USB disappeared at approximately 300 s as expected. Left asleep on confirmed app0. esptool image-info verified the C6 header, checksum and validation hash. The repeat Arduino build produced the same application SHA-256, AC2B53345E8D4C61B6FA7A4E376814479BB53F00AA4484986DF02E35AE270C5B.

## Resume here

1. If the bare board has gone to sleep, press RST or reconnect power. Re-enumerate and verify chip identity before using the port. No fire switch is installed yet. Expect a short LED pulse every two seconds while the harness is pending.
2. With power disconnected, meter the original PCjr harness, keeping the factory jumper and spare lugs unchanged. Follow the exact header order in v2/README.md. Center the stick and power on. Capture d at center and at each limit. If pending, use j to test bias without saving. Check both buttons singly and together. Repeat on a known Tandy after clearing the profile.
3. Test calibration retention, repeatability, diagonals, cross-axis coupling, jitter at rest, real Windows resolution with --hid and CoCo-BTC mapping. Neither physical harness nor the receiver was tested in this session.
4. With actual switches fitted, check each wake input, five-second gestures, storage lock across reset, single-button rejection and unlock. The lock has only host logic coverage. Measure battery accuracy against a meter and measure active, idle, sleep and locked current on battery. A USB-powered percentage alone is not a charge measurement.
5. Test an upgrade to a different version with saved calibration and controlled power interruption on a service unit. OTA remains unsigned. Keep main unchanged until reviewed and approved.
