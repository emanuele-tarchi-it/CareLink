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

![Status](https://img.shields.io/badge/Status-prototype%20%E2%80%94%20M0%20in%20progress-lightgrey)
![Platform](https://img.shields.io/badge/Platform-ESP8266--ESP32-orange)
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

**Current milestone: M0 — "it builds and it boots".**

What is true today:

- The three PlatformIO environments (`patient_node`, `nurse_node`,
  `gateway_m5stack`) build, locally and in CI.
- Each node prints a boot log on Serial (node name, firmware version,
  result of each init step).
- The Patient Node uses real, maintained drivers for MAX30102 and MAX30205.
  There is no simulated sensor mode.

What is **not** true yet:

- The Patient → Nurse → Gateway chain is **not implemented**: the Nurse Node
  does not relay Patient telemetry, and nodes are not paired at runtime.
- ESP-NOW traffic is **not encrypted or authenticated**.
- Link reliability (ACK, retries, sequence numbers) is not designed yet.
- Clinical logic is not reviewed: the "shock index" (HR/SpO₂) and its
  `SHOCK` alert are known to be wrong and are scheduled for removal/rework in M2.
- Nothing has been tested on hardware as part of M0 yet.

### Hardware

| Node | Board | Notes |
| ---- | ----- | ----- |
| Patient | HW-364A (ESP8266 ESP-12F + SSD1306 0.96" OLED) | I2C SDA=GPIO14, SCL=GPIO12; OLED 0x3C, MAX30102 0x57, MAX30205 0x48 |
| Nurse | HW-364A (ESP8266 ESP-12F + SSD1306 0.96" OLED) | SOS button on GPIO0 (FLASH) |
| Gateway | M5Stack Core (ESP32) | LCD, SD card, 3 buttons |

### Build

```bash
pip install platformio==6.2.0
pio run                      # all three environments
pio run -e patient_node      # or a single one
pio run -e patient_node -t upload && pio device monitor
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