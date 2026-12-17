#pragma once
//
// CareLink - platform helpers for the ESP32-S3 nodes (Patient, Nurse).
//
// Reference board: Heltec WiFi Kit 32 V3 (ESP32-S3, on-board SSD1306 OLED).
// Pin numbers come from build flags in platformio.ini, never from this file:
//   OLED:    OLED_SDA_PIN=17  OLED_SCL_PIN=18  OLED_RST_PIN=21  VEXT_PIN=36 (active low)
//   Sensors: SENSOR_SDA_PIN=4 SENSOR_SCL_PIN=5 (second I2C bus, Wire1)
//
// Not used by the Gateway (M5Stack), which keeps its own code.
//
#include <Arduino.h>
#include <Wire.h>
#include <esp_system.h>
#include <esp_mac.h>

#if !defined(OLED_SDA_PIN) || !defined(OLED_SCL_PIN) || !defined(OLED_RST_PIN) || !defined(VEXT_PIN)
#error "OLED/Vext pins must be defined by the PlatformIO environment"
#endif

namespace carelink {

// Human-readable esp_reset_reason().
inline const char *resetReasonStr(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_POWERON:   return "power-on";
        case ESP_RST_EXT:       return "external pin";
        case ESP_RST_SW:        return "software (esp_restart)";
        case ESP_RST_PANIC:     return "PANIC (exception)";
        case ESP_RST_INT_WDT:   return "interrupt watchdog";
        case ESP_RST_TASK_WDT:  return "task watchdog";
        case ESP_RST_WDT:       return "other watchdog";
        case ESP_RST_DEEPSLEEP: return "deep-sleep wake";
        case ESP_RST_BROWNOUT:  return "BROWNOUT";
        case ESP_RST_SDIO:      return "SDIO";
        default:                return "unknown";
    }
}

// Factory station MAC (eFuse), the address ESP-NOW peers must use.
inline void staMac(uint8_t out[6]) {
    esp_read_mac(out, ESP_MAC_WIFI_STA);
}

inline void formatMac(const uint8_t mac[6], char out[18]) {
    snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

// Heltec V3 OLED power-up. The panel is powered through the Vext switch
// (GPIO36, active LOW): without Vext LOW the OLED stays off. Then a reset
// pulse on GPIO21, then the I2C bus on GPIO17/18 (Wire, bus 0).
// Not modelled in Wokwi: there the SSD1306 is wired straight to 3V3.
inline void oledPowerOnAndBeginBus() {
    pinMode(VEXT_PIN, OUTPUT);
    digitalWrite(VEXT_PIN, LOW);      // Vext ON
    delay(50);                        // let the rail settle

    pinMode(OLED_RST_PIN, OUTPUT);
    digitalWrite(OLED_RST_PIN, HIGH);
    delay(1);
    digitalWrite(OLED_RST_PIN, LOW);  // reset pulse
    delay(20);
    digitalWrite(OLED_RST_PIN, HIGH);
    delay(20);

    Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
}

inline bool i2cProbe(TwoWire &bus, uint8_t addr) {
    bus.beginTransmission(addr);
    return bus.endTransmission() == 0;
}

inline const char *okFail(bool ok) { return ok ? "OK" : "FAIL"; }

}  // namespace carelink
