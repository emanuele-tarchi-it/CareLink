# 🗺️ CareLink Roadmap

> CareLink is an experimental prototype, not a medical device. No real patient
> data, no clinical claims. See the disclaimer in the README.

## Where we are

The v0.2–v0.4 releases described features (secure pairing, Patient → Nurse →
Gateway telemetry, a stable system) that the code did not actually implement or
that did not build. The review in [`review-v0.4.md`](./review-v0.4.md) lists the
gaps. The project restarts from the foundations, one milestone at a time.

Rules for every milestone:

- one branch and one pull request per milestone;
- CI green on every PlatformIO environment;
- no merge without the maintainer's explicit approval;
- the README and this roadmap state what actually works, nothing more.

Development is **virtual-first**: the maintainer has no hardware at the moment.
Patient and Nurse are checked by builds and by the Wokwi simulation
([`simulation.md`](./simulation.md)) until the kit is bought again
([`hardware-test-m1a.md`](./hardware-test-m1a.md)).

## Milestones

| Milestone | Goal | Status |
| --------- | ---- | ------ |
| **M0** | It builds and it boots: all environments compile locally and in CI, clear boot logs, real sensor drivers, honest docs (ESP8266 baseline) | ✅ merged to `main` 2026-12-17 (PR #1). **Never tested on hardware** |
| **M1a** | Platform: Patient and Nurse move from ESP8266 (HW-364A) to ESP32-S3 (Heltec WiFi Kit 32 V3); simulated sensors; Wokwi simulation of Patient + Nurse | 🚧 in review (not tested on hardware, simulation not run automatically) |
| **M1b** | Reliable link: new (non backward-compatible) ESP-NOW protocol with node identity/roles, sequence numbers, ACK and retries; Patient → Nurse → Gateway chain | ⏳ planned |
| **M2** | Sensors and clinical logic: validated sensor readings; sSI kept only as an experimental informational index (no `SHOCK` alarm); infection rule 38.0 °C with HR > 100; desaturation as a separate alarm; persistence and hysteresis | ⏳ planned |
| **M3** | Security: authentication of ESP-NOW traffic, preferably at payload level | ⏳ planned |
| **M4** | Gateway: dashboard and SD logging reworked on top of M1–M3 | ⏳ planned |
| **M5** | MQTT to a local Mosquitto broker (cloud later) | ⏳ planned |
| **M6** | Escalation (nurse-first) | ⏳ planned |
| **M7** | Captive portal for setup | ⏳ planned |

## M0 checklist (closed)

- [x] `platformio.ini`: per-environment sources, HW-364A board definition, pinned platforms and libraries
- [x] Build blockers fixed (headers, duplicate config, signatures, Nurse identity placeholder, Gateway declarations/includes)
- [x] MAX30102 / MAX30205 through maintained libraries (no fake readings, no simulation mode)
- [x] GitHub Actions CI building `patient_node`, `nurse_node`, `gateway_m5stack`
- [x] Runtime CSV logs ignored by git
- [x] Boot logs on every node
- [ ] Hardware test on the maintainer's boards: **not done**, the HW-364A boards are no longer available ([`hardware-test-m0.md`](./hardware-test-m0.md), historical)
- [x] Review and approval (merged 2026-12-17)

## M1a checklist

- [x] `patient_node` / `nurse_node` on `heltec_wifi_kit_32_V3`, same pinned platform as the Gateway (espressif32 6.9.0, Arduino-ESP32 2.0.17); HW-364A environments removed
- [x] Fixed pins: OLED SDA=17, SCL=18, RST=21, Vext=36 (active low, power-up sequence in firmware); sensors on `Wire1` SDA=4, SCL=5; Nurse SOS on GPIO2 (external, pull-up, debounce)
- [x] ESP-NOW ported to Arduino-ESP32 (peer registration, callback signature), reset reason, MAC
- [x] Config in NVS (Preferences) with magic and version; declared defaults, no MAC placeholders
- [x] `CARELINK_SIM_SENSORS` and the `patient_sim` / `nurse_sim` environments
- [x] Wokwi `diagram.json` + `wokwi.toml` (two ESP32-S3, `[[mcu]]`)
- [x] CI: five environments + `wokwi-cli lint`
- [ ] Two-board simulation run in Wokwi for VS Code (manual, by the maintainer)
- [ ] Hardware test ([`hardware-test-m1a.md`](./hardware-test-m1a.md)), when the kit is bought again
- [ ] Review and approval

## Still open after M1a

- **Protocol (M1b).** The v0.4 packet is unchanged, with its known defects: no
  sender/role field (the Nurse puts its `nurse_id` in `bed_id`), no sequence
  number, no version field, no way to mark simulated data, a 1-byte ACK with no
  reference to the acknowledged packet.
- **Chain absent (M1b).** The Nurse does not receive or relay Patient
  telemetry, nodes are not paired, and by default no ESP-NOW peer is configured,
  so no node transmits. There is no way yet to write a config to NVS (no
  serial command, no captive portal: M7).
- **Security (M3).** ESP-NOW traffic is not encrypted or authenticated.
- **Clinical logic (M2).** The "shock index" (HR/SpO₂) and its `SHOCK` alert
  are known to be wrong; the infection threshold in the code is 37.8 °C.
- **Hardware.** Nothing in M0 or M1a has run on real boards.

## Later (unscheduled)

Ideas from earlier versions that are not planned yet: Doctor Node, LoRa mesh,
OTA updates, battery optimisation, enclosure, long-run reliability testing.
