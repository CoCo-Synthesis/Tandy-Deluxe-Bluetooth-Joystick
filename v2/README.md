# Tandy Deluxe Wireless Joystick Mod v2.0.0-alpha.4

One FireBeetle 2 ESP32-C6 (DFR1075) firmware for the Tandy Deluxe three-terminal conversion and stock IBM PCjr two-terminal pots. This branch keeps the original sketch and its wiring photos in the parent directory. Use the v2 sketch for the PCjr harness below. The stock Tandy guide's rewiring steps do not apply to this harness.

**Experimental.** Both harnesses need physical testing before release. The charging port can stay two-wire. Configure the unit and record its key before sealing the case. The default PC Bluetooth identity, two buttons and X/Y axes are retained. The older alternate Android and PS1 modes are outside this build.

## Initial setup

1. Use Arduino-ESP32 3.3.11, ESP32-BLE-Gamepad 0.7.3 and [NimBLE-Arduino 2.5.1](https://github.com/h2zero/NimBLE-Arduino/releases/tag/2.5.1) for its C6 compatibility fix. Open Deluxe/Deluxe.ino. Select DFRobot FireBeetle 2 ESP32-C6, 4 MB, Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS), USB CDC On Boot enabled. Run build.ps1 from PowerShell for a compile-only build. It verifies both slot offsets and sizes, the C6 image headers, the family marker and the application inside the merged image. It prints the application SHA-256.
2. First installation requires the FireBeetle's own data USB port. Use Arduino Upload with the full partition layout before sealing the case. The old firmware cannot install this release wirelessly. Back up prior settings before repartitioning. Keep a service unit open during tests.
3. With the joystick awake, send a single question mark via the USB serial monitor at 115200. Record the randomly generated 24-character Wi-Fi password for this unit. Give it to the owner on a setup card. Get the key before assembly. Erasing flash loses the key, calibration and lock. Serial access is also available in setup mode.
4. Center the stick. With no saved configuration the board tests both axes with internal pulls off, up and off again. It requires both axes to agree for three consecutive probes before saving a profile. Readings near ground, clipped high, unstable or mixed can leave the profile pending. Move both axes toward center and hold still. Probing retries every half second while awake. Pending axes report neutral.
5. At 115200 baud send `i` for status or `s` for setup. Confirm the physical directions, capture calibration and test the saved settings after a power cycle. A stored profile, including an alpha.1 calibration, wins over detection. Use Detect again in setup to clear only the profile and calibration after a harness swap.

The script defaults to C:\Arduino\libraries. Use `-Libraries` for another parent folder and `-NimBLE` for the exact NimBLE library directory. If necessary the script can extract the matching cached Arduino library ZIP into the ignored build folder. No global library is replaced. Running on this Windows machine requires a normal host process with access to the Espressif toolchain and serial device.

## USB bench diagnostics

Use the board's data USB connection at 115200 baud. Wait until the eight-second OTA trial finishes. Single characters work without a newline.

| Key | Action |
|---|---|
| `i` | Show firmware, active profile, last filtered X/Y, instantaneous button mask, divider mV and estimated percentage, BLE connection, OTA slot, trial, wake cause and uptime in ms |
| `a` | Show Bluetooth and setup AP addresses for matching this USB unit. Keep them private |
| `d` | Start or reset a five-minute diagnostic session. Run three independent wiring probes and sample using the saved profile or the new result if pending |
| `j` | Repeat with temporary PCjr pull-ups, even if the probe is inconclusive |
| `q` | Leave diagnostics and resume normal operation |
| `t` | During diagnostics with buttons released, enter deep sleep with normal button wake and an extra ten-second timer for this sleep only |

1. Center the stick and send `d`. Compare both axis triples (pull off, up, off), individual classifications, three-probe result and active profile. A disagreement can indicate an old calibration or an ambiguous electrical reading. Diagnostics do not overwrite the stored profile. Automatic detection resumes after exit. During diagnostics BLE sends neutral controls, and power gestures and inactivity sleep are suspended.
2. Hold still for several seconds. Each 200 ms line shows the latest trimmed raw ADC pair and debounced fire buttons. Read `pp` just before each one-second window resets for stationary peak-to-peak jitter in ADC counts. Movement in a window counts toward its span.
3. Sweep each axis slowly across its full travel and back. Record the session minimum and maximum (`range`) and distinct 12-bit ADC values (`codes`). Noise can increase that count and a fast sweep can skip codes. This measures sampled coverage. Measure repeatable positions and Windows HID resolution separately. Repeat with the other axis held at each end. Send `d` at each test position for fresh triples.
4. Check buttons individually and together. Send `q` before testing normal gestures or Windows input. The `i` axis values remain at their last play readings during diagnostics. The [DFRobot divider conversion](https://wiki.dfrobot.com/dfr1075/docs/17359) uses twice the measured GPIO0 millivolts. USB power alone cannot establish cell charge.

Optional command-line capture with Python 3 and pyserial, from the repository root, after verifying the port with esptool:

```powershell
python v2/tests/bench.py PORT --seconds 30
python v2/tests/bench.py PORT --pcjr --seconds 10
python v2/tests/bench.py PORT --ble
python v2/tests/bench.py PORT --hid --seconds 30
```

Replace PORT with the verified USB port. Close other serial monitors first. The `--ble` option requires Bleak and pairs the board with the host. It targets only the address obtained from the USB board and checks authentication against serial status.

The PCjr bench check warns when an axis repeatedly stays above 80 counts after a high pull-up reading, or reaches 3250 during a sweep. This threshold is based on a bare DFR1075 reading near 3297 and is a diagnostic hint. It never changes the firmware's mapping. If one axis jumps from center to that value, check that lead and its pot wiper with power disconnected before saving calibration. If both axes fail, check the shared red return too.

After pairing, use `--hid` on Windows with the Python hidapi package. It matches the USB radio address in the Windows device tree, then reads normal gamepad reports during a sweep. It reports the X/Y range, distinct values and button masks (0 released, 1 main, 2 second, 3 both). Leave diagnostics first. Pending wiring produces neutral reports. Compare a slow sweep and a stationary capture separately.

## Seven-position harness

Start at the GND beside SCL and work toward GPIO2. Match functions with an unpowered meter before wiring. These wire colors reflect one PCjr example and the [original build diagram](../Supporting%20Images/Wiring%20Diagram%20sideways%20-%20with%20connections%20drawn.png). Different units may vary.

| Header | IBM PCjr | Tandy conversion |
|---|---|---|
| GND | Brown, both button returns | Black, common ground including pots |
| SCL | Leave empty | Leave empty |
| SDA / GPIO19 | Red, linked pot ends only | Leave empty |
| 5 | Green, second fire | Blue |
| 4 | Yellow, main fire | Gray |
| 3 | White, Y wiper | Green |
| 2 | Black, X wiper | Brown |
| 3V3 outside harness | No connection | Red, opposite pot ends |

GPIO19 drives LOW during operation and floats in sleep. Reserve it on both profiles. Never join it to a supply, battery, charger, powered PCjr, or I2C device. A PCjr with its potentiometer common already on true GND also works with this design. Button common must always use true GND for wake. Keep the original PCjr jumper, with the spare pot lugs and shield unconnected. Verify red-to-black and red-to-white resistances vary independently with travel. The two button leads should each show continuity to brown only when pressed.

GPIO0 uses the board battery divider. Battery level is approximate. No extra analog components are assumed. The two-terminal profile depends on working internal pull-ups during ADC sampling. Thresholds in Controls.h are provisional. Capture actual raw readings before relying on them.

## Controls

| Starting state | Gesture or elapsed time | Result |
|---|---|---|
| Playing | 60 seconds idle | Poll every 40 ms instead of 10 ms |
| Playing or idle | 5 minutes total inactivity | Deep sleep. Tap either fire button to wake |
| Awake | Hold both buttons and UP for 5 seconds | Setup and wireless update. Release both to start Wi-Fi |
| Awake | Hold both buttons and DOWN for 5 seconds | Storage lock. Release both to sleep |
| Locked | Hold both buttons together for 5 seconds | Unlock. Release to resume |
| Detection pending | Hold both buttons for 5 seconds | Recovery setup without requiring a working axis |

UP and DOWN refer to the calibrated Y reading. For reversed or inoperative axes, hold both buttons through a cold boot for five seconds or send s over USB. Stick direction must remain in the selected end zone. Changing direction restarts the timer. Holding longer cannot cycle through commands. Normal play still receives the two fire presses while the timer runs.

The board LED pulses while detection is pending, flashes during a command, blinks twice for setup or unlock, and three times for lock. Setup also advertises its network. The LED may be hidden in the case. The first eight seconds of an OTA trial suppress power gestures. Protect both buttons during shipping. A held button can keep the processor awake. Storage lock and automatic sleep leave the battery connected. The three-terminal Tandy dividers continue drawing current.

## Setup and updates

Join CoCo-Joystick-XXXXXX using the unit's password. Stay connected despite the no-internet warning. Browse to http://192.168.4.1/ and finish within ten minutes. Bluetooth is suspended. Setup exits on restart, save, successful upload or timeout.

Select wiring first. Hold upper left, center, then lower right while pressing the corresponding capture button in the browser. Center free axes by hand. Choose 0–10% center dead zone and save. Capture both extremes on both axes. If a diagonal cannot reach full travel, verify individual endpoint clipping on the bench. Exiting without saving restores prior calibration. Live mapped readings are before filtering and dead zone. Tandy defaults retain the legacy 0–3300 raw span with clamping until calibrated. PCjr uses three-point inverse divider mapping, including reversed axes. BLE reports 0–32767. Physical resolution must be measured.

For updates, download the trusted application file first and verify its published hash. Connect charging power. Choose build/Deluxe.ino.bin only, never a merged, bootloader or partition image. Keep power connected through reboot. Verify the new version by opening setup again. The updater writes the inactive slot, checks the family marker, IDF image validity and app description, then switches boot slots. Each slot is 1,966,080 bytes. A rollback-enabled bootloader is required for automatic fallback after a crash/reset before confirmation. The sketch confirms after 8 seconds of normal loop operation. That is a startup check, not proof that pairing works. Recovery from a hung app or a later fault can require internal USB access.

The password and random per-session URL limit access. Firmware is not cryptographically signed by the vendor. Only use known builds. Before distributing to customers, add signature verification and verify recovery behavior. Do not distribute the setup key in a public release.

## Bench acceptance

- Compile, link and verify the app size. Run tests/logic.cpp with a C++17 compiler and tests/portal.cjs with Node 20+. tests/check-target.ps1 is a supplementary Windows Zig Clang compile check for this machine's SDK layout.
- On a sacrificial PCjr, verify the internal bias survives ADC initialization. Check for pinned, noisy, or coupled readings with the other axis at each extreme. An invalid calibration must leave the previous settings intact. No PCjr accuracy claim until measured.
- Sweep both profiles slowly in Windows joy.cpl and a raw HID logger. Check center stability, full travel, diagonals, independent buttons and resolution. Verify the CoCo-BTC handles all 64 output levels. Measure current and reconnection time after idle and sleep. Verify BLE reconnect on both hosts.
- Check all timed gestures, single-button wake rejection in storage, locked reset, and charging while asleep. Verify the assembly cannot press the buttons in transit.
- Test wrong target, oversized file, aborted transfer and interrupted power on a bench device. Install a version-bumped build. Verify retained calibration and key. Check pending-image rollback by resetting during the trial. Confirm BLE and Wi-Fi startup on a second unit before closing the case.
