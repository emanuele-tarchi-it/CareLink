# M0 hardware test checklist (ESP8266 HW-364A, historical)

> **Historical.** This checklist is for the M0 baseline on ESP8266 (HW-364A)
> boards, merged to `main` on 2026-12-17 (merge commit `1a617d3`) without a
> hardware test. Since M1a the Patient and Nurse nodes run on an ESP32-S3
> (Heltec WiFi Kit 32 V3) and the HW-364A environments are gone: use
> [`hardware-test-m1a.md`](./hardware-test-m1a.md). Only section 3 (Gateway)
> still applies, with firmware version `0.6.0-m1a`.

Goal of M0 on hardware: each board **flashes, boots once, prints its boot log,
lights its display, and does not reset in a loop**. Nothing else is tested in M0:
there is no working Patient → Nurse → Gateway link yet.

Prototype only: do not attach sensors to a patient. Testing on yourself for
"does the sensor answer" is fine; the numbers mean nothing clinically.

## 0. Prerequisites

```bash
pip install platformio==6.2.0
git checkout claude/dreamy-ritchie-jk1w3r
pio run            # must end with 3 x SUCCESS
```

- HW-364A boards use a CH340 USB-serial chip: install its driver if no serial
  port appears.
- One board at a time on USB is simplest. Otherwise add `--upload-port` /
  `--port` with the right device (`pio device list`).
- After a reset the ESP8266 ROM prints a few lines of garbage at 74880 baud before
  the firmware starts at 115200: that is normal.

## 1. Patient Node (HW-364A #1)

Wiring (optional for M0): MAX30102 and MAX30205 on the same I2C bus as the
on-board OLED: **SDA = GPIO14 (D5), SCL = GPIO12 (D6)**, 3.3 V, GND.
The test is also valid with no sensors attached.

```bash
pio run -e patient_node -t upload
pio device monitor -b 115200
```

Press the board's RST button with the monitor open. Expected log
(MAC and dates will differ):

```
==== CareLink Patient Node ====
[boot] fw 0.5.0-m0 (built <date> <time>)
[boot] reset reason: External System          (or Power On)
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] I2C SDA=GPIO14 SCL=GPIO12
[init] OLED SSD1306 @0x3C: OK
[init] config: bed_id=UNSET nurse_mac=00:00:00:00:00:00 paired=0
[init] ESP-NOW: OK
[init] MAX30205 @0x48: OK                     (NOT FOUND if not wired)
[init] MAX30102 @0x57: OK                     (NOT FOUND if not wired)
[boot] setup complete, entering loop
```

Then, every ~1 s without sensors (≈5 s with the MAX30102, which collects 4 s of
samples per cycle):

```
No ACK, retrying...
No ACK, retrying...
No ACK, retrying...
Telemetry failed after retries
```

This is **expected** in M0: there is no paired Nurse.

Display: first "CareLink Patient / 0.5.0-m0 / booting...", then `Bed UNS`,
`HR`, `SpO2`, `Temp`, `sSI` lines (zeros without sensors).

- [ ] flash OK
- [ ] boot log as above, printed **once** (no repeated `==== CareLink` banner)
- [ ] OLED on
- [ ] sensors: OK / NOT FOUND as expected for your wiring
- [ ] still running after 2 minutes, no new banner

## 2. Nurse Node (HW-364A #2)

```bash
pio run -e nurse_node -t upload
pio device monitor -b 115200
```

Expected log:

```
==== CareLink Nurse Node ====
[boot] fw 0.5.0-m0 (built <date> <time>)
[boot] reset reason: External System
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] I2C SDA=GPIO14 SCL=GPIO12
[init] OLED SSD1306 @0x3C: OK
[init] config: nurse_id=N01 gateway_mac=AA:BB:CC:DD:EE:FF use_serial_gateway=0
[init] gateway MAC parse: OK
[init] ESP-NOW: OK
[boot] setup complete, entering loop
[oled] Ready
```

Display: "CareLink Nurse / 0.5.0-m0 / booting...", then `Ready` in large text.

Press the **FLASH** button (GPIO0) once the node is running (not while pressing
RST: holding FLASH at reset enters the bootloader). Expected:

```
[oled] SOS SENT
[oled] Ready
```

The SOS is **not** received by the Gateway in M0 (placeholder gateway MAC, no peer).

- [ ] flash OK
- [ ] boot log as above, printed once
- [ ] OLED shows `Ready`
- [ ] FLASH button → `SOS SENT` then `Ready`
- [ ] still running after 2 minutes

## 3. Gateway (M5Stack Core)

Insert a FAT32 micro-SD card (optional: the test is also valid without one).

```bash
pio run -e gateway_m5stack -t upload
pio device monitor -b 115200
```

Expected log:

```
==== CareLink Gateway (M5Stack) ====
[boot] fw 0.5.0-m0 (built <date> <time>)
[boot] reset reason: 1                        (1 = power on, 3 = software, 4 = panic,
                                                5/6/7 = watchdog, 9 = brownout)
[init] LCD: started
[init] SD card + /pending.csv: OK             (FAIL without a card)
[init] ESP-NOW: OK
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] telemetry buffers: OK
[boot] setup complete, entering loop
```

LCD: "CareLink Gateway / 0.5.0-m0" plus SD/ESP-NOW status for ~1.5 s, then
`No Alerts`. The `No Alerts` screen flickers: known, the dashboard redraws the
whole screen every loop (M4).

- [ ] flash OK
- [ ] boot log as above, printed once
- [ ] LCD on, `No Alerts` shown
- [ ] still running after 2 minutes

## 4. If something does not work, send me

1. The **full** serial output from power-on/RST, pasted as text (not a
   screenshot), including any `Exception`, `rst cause`, `Guru Meditation` or
   stack dump lines.
2. A photo of the board and its display, with the wiring visible.
3. The output of `pio run -e <env> -t upload` if flashing fails.
4. Which board (HW-364A #1/#2, M5Stack), which USB cable/port, and whether the
   sensors were attached.
5. `pio device list` output if no port is found.
