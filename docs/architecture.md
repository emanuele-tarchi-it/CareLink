# 🏥 CareLink — Architecture v0.4

> ⚠️ **Design document, not current behaviour.** This describes the v0.4 target
> design. Much of it is not implemented (see [`review-v0.4.md`](./review-v0.4.md)
> and [`roadmap.md`](./roadmap.md)). CareLink is an experimental prototype, not a
> medical device.

**Resilient Multi-layer IoT Network for Hospital Ward Monitoring**

CareLink is a resilient, multi-layer IoT network designed for hospital ward monitoring, integrating real-time clinical analytics with fault-tolerant communication and local autonomy at every level.

---

## 🏗️ 1. System Overview

The CareLink ecosystem operates through three coordinated functional nodes:

| Node Type | Hardware Platform | Primary Function |
| --------- | ----------------- | ---------------- |
| **Patient Nodes** | ESP32-S3 (Heltec WiFi Kit 32 V3) | Continuous vitals acquisition and edge alerting |
| **Nurse Nodes** | ESP32-S3 (Heltec WiFi Kit 32 V3) | Real-time triage, alert validation and relay |
| **Gateway M5Stack** | ESP32 (M5Stack Core Basic) | Historical analytics, SD logging, cloud sync |

High-level data flow:
```
Patient Node → Nurse Node → Gateway M5Stack → Cloud (v0.5)
```

Each layer adds redundancy, context, and clinical intelligence.

---

## 🔌 2. Hardware Specification (Patient Node)

> Updated for M1a (platform). Until M0 the Patient Node was an ESP8266 HW-364A
> with the OLED and the sensors on one I2C bus (SDA=GPIO14, SCL=GPIO12).

The Patient Node is built on the Heltec WiFi Kit 32 V3 (ESP32-S3), which includes an integrated SSD1306 OLED. The OLED and the sensors are on two separate I2C buses.

### 2.1 I2C Bus Mapping

- **OLED (bus `Wire`, on-board):** SDA → GPIO 17, SCL → GPIO 18, reset → GPIO 21, powered by Vext (GPIO 36, active low)
- **Sensors (bus `Wire1`, external):** SDA → GPIO 4, SCL → GPIO 5, powered from 3V3

### 2.2 Shared Sensor Matrix

Three I2C devices with unique hexadecimal addresses (OLED on its own bus, the two sensors on the second bus):

| Device | I2C Address | Function |
| ------ | ----------- | -------- |
| **SSD1306 OLED** | 0x3C | Local visual feedback and status |
| **MAX30102** | 0x57 | Pulse oximetry and heart rate |
| **MAX30205** | 0x48 | Body temperature |

This configuration enables compact, low-power bedside monitoring.

---

## 🧠 3. Clinical Intelligence Layer

CareLink performs edge analytics directly on the Patient Node to reduce latency and avoid cloud dependency.

### Simplified Shock Index (sSI)

- **Formula:** sSI = HeartRate / SpO2  
- **Threshold:** Values > 1.0 may indicate hemodynamic instability

### Infection Alert

Triggered when:

- **Body Temp > 38.0°C**, and  
- Tachycardia (**HR > 100**) or desaturation

These rules provide immediate, local clinical insight even without network connectivity.

---

## 📡 4. Communication Strategy

CareLink uses a tiered, fault-tolerant communication model:

1. **ESP-NOW (Primary, Local Mesh)**  
   - Patient → Nurse  
   - Nurse → Gateway  
   - Ultra-low latency  
   - Works without Wi-Fi infrastructure  

2. **Wi-Fi (Gateway Only)**  
   - Cloud synchronization (v0.5)  
   - Remote dashboards  

3. **SD Logging (Gateway Fallback)**  
   - Local CSV log on SD card  
   - CSV format for interoperability  

4. **LoRa Mesh (Future Layer)**  
   - Hospital-wide emergency coverage  
   - Long-range, low-power  

This architecture ensures continuity even during partial network failures.

---

## 🧩 5. Clinical Escalation Model (Nurse-First)

CareLink follows a human-centered escalation model aligned with real hospital workflows.

### Key Principles

- **The nurse is always the first clinical decision-maker**  
- Patient Nodes never escalate directly to physicians  
- Trend deviations and anomalies are validated by the Nurse Node  
- Only nurse-approved events may be escalated to supervisory roles (v0.5+)  

A detailed description of the clinical flow is available in:

`docs/clinical-flow.md`

This separation keeps the architecture focused on the technical layers while documenting clinical logic in a dedicated file.

---

## 🖥️ 6. Gateway M5Stack — Edge Analytics Hub (v0.4)

The Gateway introduces a full clinical dashboard:

- Real-time dashboard with last alerting bed  
- Bed selection menu  
- HR/SpO2 trend graph (300-sample circular buffer)  
- SD logging (`pending.csv`)  
- Cloud sync stub (MQTT in v0.5)  
- ESP-NOW receiver for multi-bed aggregation  

This transforms CareLink from a simple mesh into a clinical edge analytics platform.

---

## 🛡️ 7. Resilience & Safety Features

- **Visual urgency** on Patient and Nurse nodes via OLED inversion  
- **Local autonomy**: alerts remain active even without network  
- **SD fallback**: local CSV log while the network is down  
- **Modular firmware**: each node operates independently  
- **Power resilience**: designed for mains with optional battery  

---

## ⚠️ Disclaimer

CareLink is a technical and educational prototype inspired by clinical workflows.  
It is **not** a certified medical device.
