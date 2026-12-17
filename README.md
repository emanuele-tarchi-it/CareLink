<div align="center">

<pre>

   ██████╗  █████╗ ██████╗ ███████╗██╗     ██╗███╗   ██╗██╗  ██╗
  ██╔════╝ ██╔══██╗██╔══██╗██╔════╝██║     ██║████╗  ██║██║ ██╔╝
  ██║      ███████║██████╔╝█████╗  ██║     ██║██╔██╗ ██║█████╔╝ 
  ██║      ██╔══██║██╔══██╗██╔══╝  ██║     ██║██║╚██╗██║██╔═██╗ 
  ╚██████╗ ██║  ██║██║  ██║███████╗███████╗██║██║ ╚████║██║  ██╗
   ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝╚══════╝╚══════╝╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝

</pre>

</div>

---

# 🏥 **CareLink**  
### *Born in the ward. Built for the ward.*

![Status](https://img.shields.io/badge/Status-prototype%20%E2%80%94%20M1a%20in%20review-lightgrey)
![Platform](https://img.shields.io/badge/Platform-ESP32--S3%20%2B%20ESP32-orange)
![Framework](https://img.shields.io/badge/Framework-Arduino/PlatformIO-blue)
![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)

CareLink was not imagined in a lab.  
It was born in real hospital wards — during long shifts, beside patients who needed constant attention, and among professionals who carry the weight of care every single day.

This project does **not** aim to replace anyone.  
It exists to **support everyone**.

CareLink is a tribute to the entire healthcare team:

- nurses  
- healthcare assistants and support staff  
- physicians and residents  
- physiotherapists  
- respiratory and rehabilitation therapists  
- medical technicians  
- all professionals who make patient care possible  

Every one of them faces pressure, fatigue, responsibility, and moments where time is never enough.  
CareLink wants to give back a little of that time.

It aims to reduce stress, prevent oversights, and anticipate problems before they grow.  
It is designed to be a **silent ally**, a background presence that helps clinical work remain human, focused, and safe.

This project is also part of my own journey — a bridge between the world where I worked for years and the world I am building toward.  
A way to honor what I learned in healthcare, and to grow through engineering.

---

# 🚧 **Project Status — Prototype Under Reconstruction**

> **CareLink is an experimental prototype. It is not a medical device, it is not
> certified, and it must not be used to monitor real patients.** No real patient
> data is used anywhere in this project. Nothing in this repository is a clinical
> claim: thresholds and indices in the firmware are experimental and unvalidated.

An internal review of v0.4 ([`docs/review-v0.4.md`](./docs/review-v0.4.md)) found
that the documentation was ahead of the code. CareLink is now being rebuilt from
the foundations, one milestone at a time (see [`docs/roadmap.md`](./docs/roadmap.md)).

**Current milestone: M1a — platform migration (in review).**
M0 (the ESP8266 baseline that builds in CI) was merged on 2026-12-17.

Development is **virtual-first**: there is no hardware at the moment. The
Patient and Nurse nodes are checked by builds and by a Wokwi simulation.

What is true on this branch:

- Patient and Nurse nodes run on an **ESP32-S3** (Heltec WiFi Kit 32 V3). The
  Gateway is unchanged (M5Stack Core, ESP32). All three use the same pinned
  platform, espressif32 6.9.0.
- Five PlatformIO environments build, locally and in CI: `patient_node`,
  `nurse_node`, `gateway_m5stack`, and the simulation builds `patient_sim`,
  `nurse_sim`.
- Each node prints a boot log on Serial (node name, firmware version, reset
  reason, MAC, result of each init step).
- `patient_node` uses real drivers for MAX30102 and MAX30205.
  `patient_sim` replaces them with **synthetic values**, labelled
  `SIMULATED` in the boot log, on every data line and on the display.
- Node configuration lives in NVS with a magic number and a version. When it is
  missing or invalid, the node uses declared defaults: no Nurse/Gateway
  address configured, so it transmits nothing.
- `diagram.json` and `wokwi.toml` simulate Patient + Nurse in Wokwi for VS Code
  5.0.0 or newer ([`docs/simulation.md`](./docs/simulation.md)). CI checks the
  diagram with `wokwi-cli lint`.

What is **not** true yet:

- **Nothing has run on hardware**, in M0 or M1a. The two-board simulation is
  checked only by hand, in VS Code. It was not run as part of this work.
- The Patient → Nurse → Gateway chain is **not implemented**. The Nurse Node
  does not relay Patient telemetry, nodes are not paired, and there is no way
  yet to configure peer addresses (M1b, M7).
- The ESP-NOW packet is still the v0.4 format, with its known defects (M1b).
- ESP-NOW traffic is **not encrypted or authenticated** (M3).
- Clinical logic is not reviewed: the "shock index" (HR/SpO₂) and its
  `SHOCK` alert are known to be wrong and are scheduled for rework in M2.

### Hardware

| Node | Board | Notes |
| ---- | ----- | ----- |
| Patient | Heltec WiFi Kit 32 V3 (ESP32-S3, 8 MB flash, SSD1306 0.96" OLED) | OLED on GPIO17/18 (RST 21, Vext 36); MAX30102 0x57 and MAX30205 0x48 on the second I2C bus, SDA=GPIO4, SCL=GPIO5, powered from 3V3 |
| Nurse | Heltec WiFi Kit 32 V3 | External SOS button on GPIO2 to GND (not the PRG button) |
| Gateway | M5Stack Core (ESP32) | LCD, SD card, 3 buttons. Unchanged |

The previous HW-364A (ESP8266) boards are no longer supported. Their code is in
the git history (`main` at `1a617d3`). Hardware checklist for the new kit:
[`docs/hardware-test-m1a.md`](./docs/hardware-test-m1a.md).

### Build

```bash
pip install platformio==6.2.0
pio run                      # all five environments
pio run -e patient_node      # or a single one
pio run -e patient_node -t upload && pio device monitor
```

### Simulate (Wokwi for VS Code ≥ 5.0.0)

```bash
pio run -e patient_sim -e nurse_sim
# then in VS Code: F1 → "Wokwi: Start Simulator"
```

---

# 📚 **Technical Documentation**

All technical documentation — architecture, protocol, flows, roadmap — is available in:

👉 **[`/docs/`](./docs/)**

This README is the story.  
The docs are the engineering.

---

# ❤️ **A Project With a Soul**

CareLink was born from real clinical experience, but it grows through engineering.  
It stands at the intersection of two worlds:  
the world of care, and the world of technology.

Every line of code is a step in a personal journey —  
a way to honor the people I worked with,  
and a way to build the future I’m moving toward.

CareLink is my way of saying thank you.  
And my way of becoming better.

---

# 🔚 **Closing Note**

CareLink will continue to evolve — with the same determination, the same curiosity, the same care.  
A technical project, yes.  
But above all, a human one.