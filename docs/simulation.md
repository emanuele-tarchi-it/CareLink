# Simulation (Wokwi): Patient Node + Nurse Node

> CareLink is an experimental prototype, not a medical device. The simulation
> uses **synthetic** sensor values only. They are not measurements and mean
> nothing clinically.

Since M1a the Patient and Nurse nodes run on an ESP32-S3 (Heltec WiFi Kit 32
V3), so both can be simulated together in [Wokwi](https://wokwi.com).

## Requirements

- VS Code with **Wokwi for VS Code 5.0.0 or newer**. Older versions run only
  the first board of `diagram.json`. Two boards in one circuit is a VS Code
  extension feature: the Wokwi CLI does not run it (see "Verification status").
- A Wokwi licence or account, as the extension asks.
- PlatformIO Core 6.2.0 (`pip install platformio==6.2.0`).

## Files

| File | What it is |
| ---- | ---------- |
| `diagram.json` | Circuit: two `board-esp32-s3-devkitc-1` (`patient` first, `nurse`), one `board-ssd1306` per board, the Nurse SOS push button |
| `wokwi.toml` | One `[[mcu]]` section per board. `patient` comes first because it is the first board in `diagram.json` and owns the Serial Monitor |
| `tools/merge_firmware.py` | Post-build script of the `_sim` environments: writes `firmware.merged.bin` (bootloader + partition table + app) |

Wiring in `diagram.json`, matched to the firmware build flags:

| Board | Part | Board pin | Notes |
| ----- | ---- | --------- | ----- |
| patient, nurse | SSD1306 SDA | GPIO17 | OLED bus `Wire`, as on the Heltec V3 |
| patient, nurse | SSD1306 SCL | GPIO18 | |
| patient, nurse | SSD1306 VCC / GND | 3V3.1 / GND.1 | Straight to 3V3: Vext is not modelled |
| nurse | SOS button | GPIO2 to GND.2 | Firmware uses the internal pull-up, active LOW |
| patient | Serial Monitor | TX / RX | UART0 |

Both boards have `"flashSize": "8"`, the flash size of the Heltec V3.

### Why `firmware.merged.bin`

The Heltec V3 has 8 MB of flash and uses the `default_8MB.csv` partition table.
Given only an application image (`firmware.bin`), Wokwi adds its own
bootloader and a default partition table, and simulates 4 MB of flash: that
is not the layout of the real board. The `_sim` environments therefore also
write a full image with the same images, offsets and flash settings as
`pio run -t upload`:

```
0x0000 bootloader.bin, 0x8000 partitions.bin, 0xe000 boot_app0.bin, 0x10000 firmware.bin
```

The application inside is the same `patient_sim` / `nurse_sim` build.

## How to run

```bash
pio run -e patient_sim -e nurse_sim     # Wokwi does not compile
```

Then in VS Code: **F1 → "Wokwi: Start Simulator"**. Every rebuild of either
board restarts the whole simulation.

- The **Serial Monitor** (and the terminal "Wokwi Terminal: patient") shows the
  Patient log.
- The terminal "Wokwi Terminal: nurse" shows the Nurse log.
- Click the red **SOS (GPIO2)** button to trigger an SOS on the Nurse.

## Firmware: `CARELINK_SIM_SENSORS`

`patient_sim` and `nurse_sim` are `patient_node` and `nurse_node` plus the build
flag `CARELINK_SIM_SENSORS`. Nothing else differs.

- **Patient Node.** The MAX30102 and MAX30205 are not initialised. Each cycle
  produces synthetic, deterministic values from a fixed sequence of the cycle
  count: HR 72..78, SpO₂ 97..99, temperature 36.6..36.9 °C. The sequence
  repeats every 84 cycles. The simulated mode is labelled:
  - boot log: `!!! SIMULATED SENSORS (CARELINK_SIM_SENSORS) !!!` and
    `!!! HR/SpO2/temperature are SYNTHETIC values, NOT measurements !!!`;
  - every data line: `[data SIMULATED] hr=... spo2=... ...`;
  - display: an inverted `SIMULATED-NOT REAL` banner on the top line, and
    `SIMULATED SENSORS / NOT REAL DATA` on the boot screen.
- **Nurse Node.** It has no sensors. The flag only labels the build:
  `SIMULATION BUILD` in the boot log and on the top line of the display.
- Without the flag (`patient_node`) the real drivers run, as in M0.

Known limit: the v0.4 packet has no field that marks data as simulated, so a
receiver could not tell simulated packets from real ones. In M1a no peer is
configured by default, so nothing is transmitted. The packet format is
redesigned in M1b.

## Expected logs

Not observed: the simulation was not run in this session (see "Verification
status"). These lines are what the firmware prints, read from the source. MAC,
build date and chip revision will differ.

Patient (`patient_sim`):

```
==== CareLink Patient Node ====
[boot] fw 0.6.0-m1a (built <date> <time>)
[boot] !!! SIMULATED SENSORS (CARELINK_SIM_SENSORS) !!!
[boot] !!! HR/SpO2/temperature are SYNTHETIC values, NOT measurements !!!
[boot] board: Heltec WiFi Kit 32 V3 (ESP32-S3 rev <n>)
[boot] reset reason: power-on
[boot] STA MAC: XX:XX:XX:XX:XX:XX
[init] OLED bus: Vext=GPIO36 LOW, RST=GPIO21 pulsed, SDA=GPIO17 SCL=GPIO18
[init] OLED SSD1306 @0x3C: OK
[init] config (defaults (no NVS namespace: never configured)): bed_id=--- nurse_mac=(not configured) paired=0
[init] ESP-NOW: OK
[init] nurse peer: NOT CONFIGURED, telemetry will not be sent
[init] MAX30205: not initialised (SIMULATED build)
[init] MAX30102: not initialised (SIMULATED build)
[boot] setup complete, entering loop
[data SIMULATED] hr=72 spo2=97 temp=36.6 sSI=0.74 alert=0
[data SIMULATED] hr=73 spo2=98 temp=36.7 sSI=0.74 alert=0
...
```

Nurse (`nurse_sim`):

```
==== CareLink Nurse Node ====
[boot] fw 0.6.0-m1a (built <date> <time>)
[boot] SIMULATION BUILD (CARELINK_SIM_SENSORS): this node has no sensors, behaviour unchanged
[boot] board: Heltec WiFi Kit 32 V3 (ESP32-S3 rev <n>)
[boot] reset reason: power-on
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

After clicking SOS:

```
[sos] button GPIO2 pressed
[sos] gateway not configured, SOS not sent
[oled] SOS: NO GW
[oled] Ready
```

The board name in the log is the name compiled into the firmware: in Wokwi it
actually runs on an ESP32-S3-DevKitC-1 model.

## What the simulation proves

If it runs as expected, it shows that on an ESP32-S3:

- both firmwares boot once and do not reset in a loop;
- the boot sequence runs: reset reason, MAC, OLED init on GPIO17/18, NVS config
  load with fallback to the declared defaults, ESP-NOW init;
- each SSD1306 on GPIO17/18 lights up and shows the boot screen, then the
  Patient values with the `SIMULATED-NOT REAL` banner, or the Nurse `Ready`;
- the SOS button on GPIO2 (pull-up, active LOW, debounce) gives one SOS per
  press;
- with no configured peer, neither node transmits and both say so.

## What it does NOT prove

- **No real sensors.** There is no MAX30205 part in Wokwi. The MAX30102 is not
  in the diagram either: `patient_sim` uses synthetic values, so the real
  drivers and the second I2C bus (GPIO4/5) are not exercised at all.
- **No Patient → Nurse → Gateway chain.** Wokwi for VS Code runs at most two
  boards, so the Gateway is never in the simulation. The chain is not
  implemented anyway (M1b), and no ESP-NOW peers are configured by default, so
  **no ESP-NOW frame is exchanged** in M1a.
- **Heltec board details are not modelled.** Vext (GPIO36) and the OLED reset
  (GPIO21) do nothing in Wokwi: the OLED is powered from 3V3. A wrong power-up
  sequence would still work in Wokwi and fail on the real board.
- **Timing and radio are not real.** Wokwi does not model real RF, range,
  interference, channel behaviour, ESP-NOW latency or losses, nor real I2C
  timing or power.
- **Nothing clinical.** The values are synthetic. The clinical logic is known
  to be wrong and is reworked in M2.

## Verification status (M1a)

| Check | Result |
| ----- | ------ |
| `pio run -e patient_sim -e nurse_sim` (local and CI) | builds, `firmware.merged.bin` produced |
| `wokwi-cli lint --offline --warnings-as-errors` v0.29.1 (local and CI) | 0 errors, 0 warnings, 2 info: `board-esp32-s3-devkitc-1` is reported as "undocumented" by the registry bundled in the CLI |
| Running the two-board simulation | **not done.** It is only checked by hand, in Wokwi for VS Code |

Why the simulation is not run automatically: the Wokwi CLI needs a
`WOKWI_CLI_TOKEN` and access to wokwi.com, and the two-board `[[mcu]]`
configuration is documented as a Wokwi for VS Code 5.0.0 feature. The CLI
source we read (wokwi-cli, main branch) shows no support for `[[mcu]]`.
`wokwi-cli lint` checks only the diagram: part types and pin names.
