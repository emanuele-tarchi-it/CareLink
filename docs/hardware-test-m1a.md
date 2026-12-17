# M1a hardware test checklist (ESP32-S3, Heltec WiFi Kit 32 V3)

For when the kit is bought again. Until then M1a is verified **only** by builds
and by the Wokwi simulation ([`simulation.md`](./simulation.md)). Nothing in
M1a has run on real hardware.

Goal on hardware: each board **flashes, boots once, prints its boot log,
lights its display and does not reset in a loop**. The Patient Node also has
to read its sensors on the second I2C bus, and the Nurse SOS button has to
give one SOS per press. There is still no Patient → Nurse → Gateway link
(M1b).

Prototype only: do not attach sensors to a patient. Testing on yourself to see
whether the sensor answers is fine. The numbers mean nothing clinically.

The previous checklist for the ESP8266 (HW-364A) boards is kept in
[`hardware-test-m0.md`](./hardware-test-m0.md) for history only. Those boards
are no longer supported.

## 0. Shopping list and prerequisites

- 2 × Heltec WiFi Kit 32 **V3** (ESP32-S3, 8 MB flash, on-board 0.96" SSD1306).
  The V2 is an ESP32 board with different pins: it does **not** work with this
  firmware.
- 1 × MAX30102 breakout, 1 × MAX30205 breakout.
- 1 × momentary push button (normally open) for the Nurse SOS.
- Jumper wires; 2 × 4.7 kΩ resistors if the breakouts have no I2C pull-ups.
- The M5Stack Core Gateway as before (unchanged in M1a).

```bash
pip install platformio==6.2.0
git checkout <M1a branch>
pio run            # must end with 5 x SUCCESS
```

- The Heltec V3 has a CP2102 USB-UART bridge: install its driver if no serial
  port appears. `Serial` is UART0 (GPIO43/44) through that bridge.
- One board at a time on USB is simplest. Otherwise pass `--upload-port` /
  `--port` (`pio device list`).
- If upload fails: hold **PRG** (GPIO0), press and release **RST**, release
  **PRG**, then upload again. That is the only time PRG is used: it is never
  the SOS button.

## 1. Pins (fixed)

| Function | GPIO | Notes |
| -------- | ---- | ----- |
| OLED SDA / SCL | 17 / 18 | On-board, bus `Wire` (I2C0), address 0x3C |
| OLED reset | 21 | On-board, pulsed by the firmware at boot |
| Vext | 36 | Active LOW: switches the 3.3 V "Ve" rail that powers the OLED |
| Sensor SDA / SCL | 4 / 5 | External, bus `Wire1` (I2C1) |
| Nurse SOS | 2 | External button to GND, internal pull-up, active LOW |

Pins **not** to use for sensors or buttons: GPIO0/3/45/46 (strapping), 19/20
(USB), 39–42 (JTAG), 43/44 (UART0), 1/21/35/36/37 (on-board functions:
battery sense, OLED reset, LED, Vext, ...).

## 2. Sensor wiring and power (Patient Node)

| Breakout pin | Heltec V3 pin |
| ------------ | ------------- |
| VIN / VCC (both sensors) | **3V3** |
| GND (both sensors) | GND |
| SDA (both sensors) | GPIO4 |
| SCL (both sensors) | GPIO5 |

- **Power: 3V3, not Ve.** The firmware switches Vext ON at boot for the OLED,
  so Ve would work too. But then the sensors would depend on a rail that later
  code may switch off to save power. The 3V3 pin is always on while the board
  is powered. The current of the two sensors (a few mA, peaks of tens of mA for
  the MAX30102 LEDs) is well within the 3.3 V regulator.
- **Pull-ups.** I2C needs pull-ups on SDA and SCL to 3.3 V. Most MAX30102 and
  MAX30205 breakouts already have them (often 4.7 kΩ). Check yours:
  - if at least one breakout has pull-ups to 3.3 V, add nothing (two sets in
    parallel are still fine);
  - if none has them, add 4.7 kΩ from GPIO4 to 3V3 and from GPIO5 to 3V3;
  - if a breakout pulls up to **5 V** (some MAX30102 boards have an on-board
    regulator plus pull-ups to VIN), power it from 3V3 or remove those
    pull-ups: the ESP32-S3 pins are not 5 V tolerant.
  The ESP32 internal pull-ups (~45 kΩ) are too weak for 400 kHz: do not rely on
  them.
- **Addresses.** MAX30102 0x57. MAX30205 **0x48** (A0/A1/A2 to GND on most
  breakouts). The firmware asks for 0x48 explicitly. If yours is strapped
  differently, the log says `NOT FOUND`: report it, do not change the code.

## 3. Patient Node (Heltec #1)

```bash
pio run -e patient_node -t upload
pio device monitor -b 115200
```

Press **RST** with the monitor open. Expected log (MAC, date and revision will
differ):

```
==== CareLink Patient Node ====
[boot] fw 0.6.0-m1a (built <date> <time>)
[boot] board: Heltec WiFi Kit 32 V3 (ESP32-S3 rev <n>)
[boot] reset reason: external pin          (or power-on)
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] OLED bus: Vext=GPIO36 LOW, RST=GPIO21 pulsed, SDA=GPIO17 SCL=GPIO18
[init] OLED SSD1306 @0x3C: OK
[init] config (defaults (no NVS namespace: never configured)): bed_id=--- nurse_mac=(not configured) paired=0
[init] ESP-NOW: OK
[init] nurse peer: NOT CONFIGURED, telemetry will not be sent
[init] sensor bus Wire1: SDA=GPIO4 SCL=GPIO5
[init] MAX30205 @0x48: OK                  (NOT FOUND if not wired)
[init] MAX30102 @0x57: OK                  (NOT FOUND if not wired)
[boot] setup complete, entering loop
[data] hr=0 spo2=0 temp=0.0 sSI=0.00 alert=0
```

Then one `[data]` line per cycle: about 1 s without the MAX30102, about 5 s
with it (it collects 4 s of samples per cycle). `hr`/`spo2` stay 0 without a
finger on the sensor. There is no `[data SIMULATED]` tag and no
`SIMULATED` text: if you see one, you flashed `patient_sim` by mistake.

Display: `CareLink Patient / 0.6.0-m1a / booting...`, then `Bed ---`, `HR`,
`SpO2`, `Temp`, `sSI`.

- [ ] flash OK
- [ ] boot log as above, printed **once** (no repeated banner)
- [ ] OLED on (if it stays dark: Vext/reset problem, send the log)
- [ ] MAX30205 / MAX30102: OK when wired, NOT FOUND when not
- [ ] temperature: the firmware reports 0.0 outside 30–45 °C, so at room
      temperature `temp=0.0` is expected; holding the MAX30205 between two
      fingers for a minute should give a value above 30
- [ ] still running after 2 minutes, no new banner

## 4. Nurse Node (Heltec #2)

Wire a push button between **GPIO2** and **GND**. No resistor: the firmware
enables the internal pull-up.

```bash
pio run -e nurse_node -t upload
pio device monitor -b 115200
```

Expected log:

```
==== CareLink Nurse Node ====
[boot] fw 0.6.0-m1a (built <date> <time>)
[boot] board: Heltec WiFi Kit 32 V3 (ESP32-S3 rev <n>)
[boot] reset reason: external pin
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] SOS button: GPIO2, active LOW, pull-up, debounce 30 ms
[init] OLED bus: Vext=GPIO36 LOW, RST=GPIO21 pulsed, SDA=GPIO17 SCL=GPIO18
[init] OLED SSD1306 @0x3C: OK
[init] config (defaults (no NVS namespace: never configured)): nurse_id=N01 gateway_mac=(not configured) use_serial_gateway=0
[init] ESP-NOW: OK
[init] gateway peer: NOT CONFIGURED, SOS will not be sent
[boot] setup complete, entering loop
[oled] Ready
```

Press the SOS button once:

```
[sos] button GPIO2 pressed
[sos] gateway not configured, SOS not sent
[oled] SOS: NO GW
[oled] Ready
```

- [ ] flash OK
- [ ] boot log as above, printed once
- [ ] OLED shows `Ready`
- [ ] one press → exactly one `[sos] button GPIO2 pressed` (no bounce
      duplicates); holding the button does not repeat
- [ ] RST while holding the SOS button → normal boot (GPIO2 is not a
      strapping pin)
- [ ] the **PRG** button does nothing while running
- [ ] still running after 2 minutes

## 5. Gateway (M5Stack Core)

Unchanged in M1a. Follow section 3 of
[`hardware-test-m0.md`](./hardware-test-m0.md). The only difference is the
version string: `fw 0.6.0-m1a`.

## 6. If something does not work, send me

1. The **full** serial output from power-on/RST, pasted as text (not a
   screenshot), including any `Guru Meditation`, `Backtrace`, `rst:` or
   `Brownout` lines.
2. A photo of the board and its display, with the wiring visible.
3. The output of `pio run -e <env> -t upload` if flashing fails.
4. Which board (Heltec #1/#2, M5Stack), which USB cable/port, which sensor
   breakouts, and whether they have pull-ups.
5. `pio device list` output if no port is found.
