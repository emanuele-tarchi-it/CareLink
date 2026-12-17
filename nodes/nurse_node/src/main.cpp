#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Wire.h>

#include "carelink_protocol.h"
#include "config.h"
#include "storage.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================
//  OLED
// ============================================================
Adafruit_SSD1306 display(128, 64, &Wire);

// Config: `config` is defined in storage.cpp

// MAC del Gateway
uint8_t gatewayMac[6];

bool oled_ok = false;     // display buffer is allocated only if begin() ran
bool espnow_ok = false;

// ============================================================
//  Invia SOS al Gateway
// ============================================================
void sendSOS() {
    if (!espnow_ok) {
        Serial.println("[sos] ESP-NOW not initialised, SOS not sent");
        return;
    }

    carelink_msg_t msg;

    // OPEN (M1): the Nurse config has no bed identity and the packet has no
    // sender/role field. M0 only makes this compile: the Nurse puts its own
    // nurse_id in the bed_id field. The real identity model is an M1 decision.
    strncpy(msg.bed_id, config.nurse_id, sizeof(msg.bed_id) - 1);
    msg.bed_id[sizeof(msg.bed_id) - 1] = '\0';
    msg.timestamp = millis();
    msg.bpm = 0;
    msg.spo2 = 0;
    msg.temperature = 0;
    msg.shock_index = 0;
    msg.alert_type = ALERT_SOS;

    esp_now_send(gatewayMac, (uint8_t*)&msg, sizeof(msg));
}

// ============================================================
//  OLED
// ============================================================
void showMessage(const char *text) {
    Serial.printf("[oled] %s\n", text);
    if (!oled_ok) return;
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.print(text);
    display.display();
}

// ============================================================
//  Boot helpers
// ============================================================
static bool i2cProbe(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

static const char *okFail(bool ok) { return ok ? "OK" : "FAIL"; }

// ============================================================
//  SETUP
// ============================================================
void setup() {
    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.println("==== CareLink Nurse Node ====");
    Serial.printf("[boot] fw %s (built %s %s)\n", CARELINK_FW_VERSION, __DATE__, __TIME__);
    Serial.printf("[boot] reset reason: %s\n", ESP.getResetReason().c_str());
    Serial.printf("[boot] STA MAC: %s\n", WiFi.macAddress().c_str());

    // SOS button: GPIO0 (FLASH button on the HW-364A), active low
    pinMode(0, INPUT_PULLUP);

    // HW-364A on-board OLED bus: SDA=GPIO14, SCL=GPIO12
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Serial.printf("[init] I2C SDA=GPIO%d SCL=GPIO%d\n", I2C_SDA_PIN, I2C_SCL_PIN);

    oled_ok = i2cProbe(OLED_I2C_ADDR) &&
              display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR);
    Serial.printf("[init] OLED SSD1306 @0x%02X: %s\n", OLED_I2C_ADDR, okFail(oled_ok));
    if (oled_ok) {
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("CareLink Nurse");
        display.println(CARELINK_FW_VERSION);
        display.println("booting...");
        display.display();
    }

    // Config
    loadConfig(config);
    Serial.printf("[init] config: nurse_id=%s gateway_mac=%s use_serial_gateway=%d\n",
                  config.nurse_id, config.gateway_mac, config.use_serial_gateway);

    // Parse Gateway MAC
    int parsed = sscanf(config.gateway_mac, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                        &gatewayMac[0], &gatewayMac[1], &gatewayMac[2],
                        &gatewayMac[3], &gatewayMac[4], &gatewayMac[5]);
    Serial.printf("[init] gateway MAC parse: %s\n", okFail(parsed == 6));

    // WiFi + ESP-NOW
    WiFi.mode(WIFI_STA);
    espnow_ok = (esp_now_init() == 0);
    Serial.printf("[init] ESP-NOW: %s\n", okFail(espnow_ok));
    if (!espnow_ok) {
        showMessage("ESP-NOW ERR");
        return;
    }

    Serial.println("[boot] setup complete, entering loop");
    showMessage("Ready");
}

// ============================================================
//  LOOP
// ============================================================
void loop() {
    // Premere il pulsante fisico (GPIO0)
    if (digitalRead(0) == LOW) {
        showMessage("SOS SENT");
        sendSOS();
        delay(1000);
        showMessage("Ready");
    }

    delay(50);
}