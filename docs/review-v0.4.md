# Review of CareLink v0.4 (Phase 1)

> **Note:** this file is a **reconstruction**. The full original text of the
> Phase 1 review was not available when it was added to the repository. It was
> rebuilt from the summary of the review's conclusions given by the maintainer,
> plus the build failures observed directly on commit `35684cd` (v0.4) while
> working on M0. If the original text turns up, it should replace or be appended
> to this file.

## Overall finding

The documentation is ahead of the code. README, architecture and roadmap
describe v0.4 as a complete, stable clinical telemetry pipeline; the firmware
does not build, and several of the documented features have no code at all.

## Findings

### 1. The firmware does not build

Observed on `35684cd` with PlatformIO Core 6.2.0:

- `pio run -e patient_node` → `UnknownPackageError: Could not find the package
  with 'sparkfun/SparkFun MAX30205 Human Body Temperature Sensor Library @ ^1.1.0'`
- `pio run -e nurse_node` → `Error: Nothing to build. Please put your source code
  files to the '/…/CareLink/src' folder`
- `pio run -e gateway_m5stack` → same `Nothing to build` error

`build_src_filter` pointed at folders under a non-existent `src/` directory.
Once the layout was fixed, the code itself had further blockers:

- Patient and Nurse include a `storage.h` that does not exist.
- `config` is defined twice (in `main.cpp` and `storage.cpp`) on both ESP8266 nodes.
- Patient calls `loadConfig(config)` but declares `loadConfig()`.
- Nurse `main.cpp` uses `config.bed_id` and `config.nurse_mac`, which do not
  exist in the Nurse config struct (it has `gateway_mac`, `nurse_id`).
- Patient calls `maxim_max30102_init()` / `maxim_max30102_read_fifo()`, which
  are declared and defined nowhere: there was no MAX30102 driver.
- ESP8266 ESP-NOW receive callback has the wrong signature.
- Gateway uses `getHistoryForBed()` / `getLastMessageForBed()` without
  declarations, and uses `M5.Lcd` in modules that do not include `M5Stack.h`.
- Gateway `drawBitmap` call does not match any visible overload.
- `platformio.ini` uses `d1_mini` for the HW-364A boards and unpinned (`^`)
  versions; the default I2C pins do not match the HW-364A OLED (SDA=14, SCL=12).

### 2. The Patient → Nurse → Gateway chain is missing

The documented data flow is Patient → Nurse → Gateway. In code:

- the Patient sends telemetry to a `nurse_mac` that is never paired (default
  `00:00:00:00:00:00`) and never registered as an ESP-NOW peer;
- the Nurse Node only sends its own SOS; it does not receive, ACK or relay
  Patient telemetry (docs say "relay removed", yet the flow still requires it);
- the Gateway receives `carelink_msg_t` from anyone.

### 3. No encryption or authentication on ESP-NOW

No peer keys, no encryption, no message authentication. Any device in radio
range can inject telemetry or SOS packets. The "secure pairing handshake"
listed as complete in v0.3 has no implementation.

### 4. Clinical logic is not sound

- `sSI = HR / SpO2` with an alarm `SHOCK` when `sSI > 1.0`: with a normal
  SpO₂ of ~99 %, the alarm fires at HR ≈ 99–100 bpm. It is not a shock index
  (the clinical shock index is HR / systolic BP) and it generates false alarms.
  Decision: no `SHOCK` alarm; at most an experimental, informational index (M2).
- Infection rule in code uses 37.8 °C, docs say 38.0 °C. Decision: 38.0 °C with
  HR > 100 for now; desaturation becomes a separate alarm; persistence and
  hysteresis in M2.

### 5. Robustness issues

- Endless busy-wait on the PPG FIFO: with no sensor the ESP8266 watchdog
  resets the board in a loop.
- `strcpy` of an up-to-7-character `bed_id` into a 4-byte packet field (overflow).
- EEPROM validation reads possibly non-terminated strings after a flash erase.
- A runtime log (`pending.csv`) tracked in git.

### 6. Documentation claims

README and roadmap described v0.4 as "a fully functional clinical system",
"stable", with "no data loss" and "clinical-grade" components. None of this is
supported by the code or by any test.

## Decisions taken after the review

Foundations first, in milestones: M0 builds and boots, M1 reliable link,
M2 sensors and clinical logic, M3 security, M4 Gateway, M5 MQTT (local
Mosquitto), M6 escalation, M7 captive portal. See [`roadmap.md`](./roadmap.md).
