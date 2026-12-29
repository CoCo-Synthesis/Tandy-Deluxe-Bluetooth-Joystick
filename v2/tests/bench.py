"""USB bench check. Optional BLE test only connects to the radio identified over USB."""
import argparse
import asyncio
import re
import struct
import time

import serial
from serial.tools import list_ports


def open_port(name):
    if not any(p.device == name and (p.vid, p.pid) == (0x303A, 0x1001)
               for p in list_ports.comports()):
        raise RuntimeError("Expected an Espressif USB Serial/JTAG port")
    port = serial.Serial(baudrate=115200, timeout=0.15, write_timeout=2)
    port.port = name
    port.dtr = port.rts = False
    port.open()
    port.dtr = True
    time.sleep(.3)
    return port


def receive(port, seconds):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        line = port.readline().decode(errors="replace").strip()
        if line:
            yield line


def status(port):
    port.reset_input_buffer()
    port.write(b"i")
    for line in receive(port, 2):
        if line.startswith("TDJ 2.") and "slot=" in line:
            print(line)
            return line
    raise RuntimeError("No v2 diagnostics response on this port")


def diagnostic(port, seconds, preview):
    port.write(b"j" if preview else b"d")
    probes = samples = 0
    floating = [0, 0]
    warned = set()
    pcjr = False
    try:
        for line in receive(port, seconds):
            if line.startswith(("off/up/off ", "probe=", "ms=")):
                print(line, flush=True)
                probes += line.startswith("off/up/off ")
                samples += line.startswith("ms=")
            if line.startswith("off/up/off "):
                for axis, off, up, again in re.findall(r"([XY])=(\d+)/(\d+)/(\d+)", line):
                    # A disconnected input on our DFR1075 charged to ~3297 and
                    # stayed high after removing the pull. A PCjr pot drains it.
                    if int(up) >= 3250 and int(again) > 80:
                        floating["XY".index(axis)] += 1
            if line.startswith("probe="):
                pcjr = "pull=up" in line and ("PCjr" in line or preview)
            if pcjr:
                peak = re.search(r"range=\d+\.\.(\d+),\d+\.\.(\d+)", line)
                for i, label in enumerate(("X (black, GPIO2)", "Y (white, GPIO3)")):
                    if i in warned:
                        continue
                    if floating[i] >= 2:
                        issue = "possible open circuit during probe"
                    elif peak and int(peak[i + 1]) >= 3250:
                        issue = "near the open-input reading during travel"
                    else:
                        continue
                    print(f"Check {label}: {issue}. Verify wiring before calibration.", flush=True)
                    warned.add(i)
    finally:
        port.write(b"q")
    if probes != 3 or not samples:
        raise RuntimeError("Incomplete diagnostic session")


def radio_address(port):
    port.write(b"a")
    addr = next((s[4:] for s in receive(port, 2)
                 if re.fullmatch(r"BLE=(?:[0-9A-F]{2}:){5}[0-9A-F]{2}", s)), None)
    if not addr:
        raise RuntimeError("No USB radio identity. Skipping Bluetooth")
    return addr


async def bluetooth(port):
    from bleak import BleakClient, BleakScanner
    addr = radio_address(port)
    if "BLE=1" in status(port):
        print("Already authenticated. Check Windows game controller input.")
        return
    unit = await BleakScanner.find_device_by_address(addr, timeout=12)
    if not unit:
        raise RuntimeError("USB board did not advertise")
    print("Matched USB board advertisement")
    # The gamepad library reports connected only after authentication. Windows
    # can retain the HID connection after this GATT client closes.
    async with BleakClient(unit, pair=True, timeout=30) as client:
        for _ in range(8):
            if "BLE=1" in status(port):
                break
            await asyncio.sleep(.5)
        else:
            raise RuntimeError("USB board did not confirm authentication")
        battery = client.services.get_characteristic("2a19")
        if battery:
            value = await client.read_gatt_char(battery)
            if len(value) != 1 or value[0] > 100:
                raise RuntimeError("Invalid BLE battery value")
            print("BLE battery", value[0], "%")


def matches_radio(path, address):
    """Walk the Windows device tree. Two nearby units can share a VID/PID."""
    import ctypes as c
    cm = c.WinDLL("cfgmgr32")
    instance = path.decode()[4:].rsplit("#{", 1)[0].replace("#", "\\")
    dev = c.c_ulong()
    if cm.CM_Locate_DevNodeW(c.byref(dev), instance, 0):
        return False
    name = c.create_unicode_buffer(1024)
    for _ in range(10):
        if cm.CM_Get_Device_IDW(dev, name, len(name), 0):
            break
        if address.replace(":", "").upper() in name.value.upper():
            return True
        if cm.CM_Get_Parent(c.byref(dev), dev, 0):
            break
    return False


def decode_report(packet):
    # Default ESP32-BLE-Gamepad 0.7.3 descriptor, report 3, buttons then X/Y.
    if len(packet) != 23 or packet[0] != 3:
        raise RuntimeError("Unexpected HID descriptor")
    buttons, x, y = struct.unpack_from("<HHH", bytes(packet), 1)
    if x > 32767 or y > 32767:
        raise RuntimeError("Axis outside the expected HID range")
    return x, y, buttons & 3


def windows_hid(port, seconds):
    import hid
    address = radio_address(port)
    paths = [d["path"] for d in hid.enumerate(0xe502, 0xabcd)
             if d["usage_page"] == 1 and d["usage"] == 5 and matches_radio(d["path"], address)]
    if len(paths) != 1:
        raise RuntimeError("Expected one Windows gamepad matching the USB radio")
    reader = hid.device()
    reader.open_path(paths[0])
    xs, ys, keys = set(), set(), set()
    try:
        start = last = time.monotonic()
        while time.monotonic() - start < seconds:
            packet = reader.read(80, 500)
            if not packet:
                continue
            x, y, buttons = decode_report(packet)
            xs.add(x)
            ys.add(y)
            keys.add(buttons)
            if time.monotonic() - last >= .2:
                print(f"HID X={x} Y={y} keys={buttons}")
                last = time.monotonic()
    finally:
        reader.close()
    if not xs:
        raise RuntimeError("No HID input reports")
    for name, values in (("X", xs), ("Y", ys)):
        print(f"{name} range={min(values)}..{max(values)} distinct={len(values)}")
    print("Button masks observed", sorted(keys))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="Previously verified USB port")
    parser.add_argument("--seconds", type=int, default=3, choices=range(1, 296), metavar="1..295")
    parser.add_argument("--pcjr", action="store_true", help="Temporary pull-up preview")
    parser.add_argument("--ble", action="store_true", help="Pair the USB-identified board with this host")
    parser.add_argument("--hid", action="store_true", help="Capture normal Windows HID reports")
    args = parser.parse_args()
    if args.hid and (args.pcjr or args.ble):
        parser.error("Run --hid separately in normal play mode")
    with open_port(args.port) as port:
        if "trial=1" in status(port):
            time.sleep(9)
            if "trial=1" in status(port):
                raise RuntimeError("OTA trial still pending")
        if args.hid:
            windows_hid(port, args.seconds)
            return
        diagnostic(port, args.seconds, args.pcjr)
        if args.ble:
            asyncio.run(bluetooth(port))


if __name__ == "__main__":
    main()
