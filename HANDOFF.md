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

## First wired IBM PCjr, alpha.3

- The board reported a PCjr profile on USB and was connected to Windows. With good contact all three probes agreed. Examples X 1/2274/1 and Y 1/2041/1 with bias off/up/off. No factory wiring changes or extra resistors were requested.
- X intermittently switched between about 2275 and 3297. While high, X gave 397/3297/1261, similar to the bare board, while Y still gave 1/2049/1. This suggests an intermittent connection on the X path. It can produce full-scale HID X with the stick centered. The exact cause is unconfirmed. Check black to GPIO2 and the X wiper with power disconnected if this recurs. The bench script now flags this symptom. Added mixed and valid probes to the C++ tests. Host checks and the linked image checks passed with the same alpha.3 application hash.
- The first 100 s capture showed normal X travel about 0–2745 excluding dropouts, Y 0–2721, and each button individually. At the requested upper left the good readings were close to X 18 and Y 0. After X recovered, the six-second stability check gave center medians 2273 and 2049. Five more portal samples checked the center before saving. Saved X 20/2278/2730, Y 2/2052/2700 and 3% dead zone through the USB-matched AP. Save returned HTTP 200, original Wi-Fi restored, key retained and PCjr plus BLE active after restart.

- The calibrated alpha.3 Windows sweep showed left/right/up/down in order, other axis centered, with X and Y reporting 1–32765 and returning to 16384. Integer smoothing could settle one count short and the dead-zone rescale compounded this. Reproduced with a failing test and corrected the filter in alpha.4.

## Alpha.4

- C++ and portal tests passed. Linked 1,427,904 bytes, 538,176 free per slot. Verified C6 header, checksum, validation hash and merged image. App SHA-256 05FF47290B5D3B407A2D97BABC2A505D3C996B0DE797BC999C5B17EB75D98339.
- Upgraded the calibrated PCjr over Wi-Fi from alpha.3 app0 to alpha.4 app1. Observed pending trial then confirmed, PCjr center mapping and setup key retained, BLE authenticated, original laptop Wi-Fi restored.
- A 140 s Windows HID capture on alpha.4 recorded 5,815 reports, 5,813 at exactly (16384,16384). Two single-report excursions were X 16362 and Y 16366. No full-scale X jump. No sweep or button presses occurred in this capture. The endpoint correction passed the full host regression but still needs physical confirmation.

## Resume here

1. Re-enumerate the USB device and verify alpha.4 status. Run bench.py PORT --hid --seconds 120 during a slow left/right/up/down sweep. Confirm 0 and 32767 on both axes and button masks 0, 1, 2 and 3 with the stick centered. Check the X signal with the case in its final position before relying on calibration. Leave the PCjr jumper and spare lugs intact.
2. Verify calibration retention after a cold power cycle, repeatability, diagonals, cross-axis coupling, jitter at rest and repeatable Windows levels. Retest the same firmware on a known Tandy after clearing the profile for a harness swap.
3. Check CoCo-BTC mapping separately. The receiver has not been tested with this harness.
4. Check each wake input, five-second gestures, storage lock across reset, single-button rejection and unlock. The lock has only host logic coverage. Measure battery accuracy against a meter and measure active, idle, sleep and locked current on battery. A USB-powered percentage alone is not a charge measurement.
5. Test controlled power interruption during an update on a service unit. OTA remains unsigned. Keep main unchanged until reviewed and approved.
