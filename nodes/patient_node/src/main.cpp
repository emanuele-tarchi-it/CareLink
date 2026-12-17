#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Wire.h>

#include <Protocentral_MAX30205.h> // MAX30205 temperature driver (lib_deps)
#include <MAX30105.h>               // MAX30102 driver (SparkFun MAX3010x, lib_deps)
#include <spo2_algorithm.h>         // Maxim HR/SpO2 algorithm (SparkFun MAX3010x)
#include "carelink_protocol.h"      // Protocollo v0.4

#include "config.h"
#include "storage.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================
//  OLED
// ============================================================
Adafruit_SSD1306 display(128, 64, &Wire);

// ============================================================
//  Sensori
// ============================================================
MAX30205 tempSensor;      // I2C 0x48
MAX30105 particleSensor;  // MAX30102, I2C 0x57

bool temp_ok = false;     // set in setup() only if the device answers
bool ppg_ok = false;
bool oled_ok = false;     // display buffer is allocated only if begin() ran

// BUFFER_SIZE (100 samples, 4 s at 25 Hz) comes from spo2_algorithm.h
uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

// ============================================================
//  Variabili cliniche v0.4
// ============================================================
uint16_t current_hr = 0;
uint8_t current_spo2 = 0;
float current_temp = 0.0;
float current_shock = 0.0;

uint8_t current_alert = ALERT_NORM;

// ACK
volatile bool ack_received = false;

// Config: `config` is defined in storage.cpp

// ============================================================
//  CALLBACK ESP-NOW (ACK)
// ============================================================
// ESP8266 espnow.h callback signature: (uint8_t *mac, uint8_t *data, uint8_t len)
void onDataRecv(uint8_t *mac, uint8_t *incomingData, uint8_t len) {
    if (len == sizeof(carelink_ack_t)) {
        carelink_ack_t ack;
        memcpy(&ack, incomingData, sizeof(ack));
        if (ack.ok == 1) {
            ack_received = true;
        }
    }
}

// ============================================================
//  Lettura PPG
// ============================================================
// Returns false if the sensor stops delivering samples (no busy-wait forever:
// an endless loop here would trip the ESP8266 watchdog and reset-loop).
bool readPPG() {
    for (int i = 0; i < BUFFER_SIZE; i++) {
        unsigned long start = millis();
        while (particleSensor.available() == 0) {
            particleSensor.check();
            if (millis() - start > 500) {
                return false;
            }
            yield();
        }
        redBuffer[i] = particleSensor.getRed();
        irBuffer[i] = particleSensor.getIR();
        particleSensor.nextSample();
    }
    return true;
}

void processPPG() {
    maxim_heart_rate_and_oxygen_saturation(
        irBuffer, BUFFER_SIZE,
        redBuffer,
        &spo2, &validSPO2,
        &heartRate, &validHeartRate
    );

    if (validHeartRate && validSPO2) {
        current_hr = (uint16_t)heartRate;
        current_spo2 = (uint8_t)spo2;
    } else {
        current_hr = 0;
        current_spo2 = 0;
    }
}

// ============================================================
//  Lettura sensori (v0.4)
// ============================================================
void readSensors() {
    // Temperatura
    float t = temp_ok ? tempSensor.getTemperature() : 0.0;
    if (t > 30.0 && t < 45.0) {
        current_temp = t;
    } else {
        current_temp = 0.0;
    }

    // PPG
    if (ppg_ok && readPPG()) {
        processPPG();
    } else {
        current_hr = 0;
        current_spo2 = 0;
    }

    // Shock index
    if (current_hr > 0 && current_spo2 > 0) {
        current_shock = (float)current_hr / (float)current_spo2;
    } else {
        current_shock = 0.0;
    }
}

// ============================================================
//  Alert clinici v0.4
// ============================================================
void computeAlerts() {
    current_alert = ALERT_NORM;

    // Shock
    if (current_shock > 1.0) {
        current_alert = ALERT_SHOCK;
        return;
    }

    // Infezione
    if (current_temp > 37.8 && current_hr > 100) {
        current_alert = ALERT_INFECTION;
        return;
    }
}

// ============================================================
//  Telemetria + ACK (v0.4)
// ============================================================
void sendTelemetry() {
    carelink_msg_t msg;

    // bed_id in the packet is 4 bytes: copy bounded and always terminate.
    strncpy(msg.bed_id, config.bed_id, sizeof(msg.bed_id) - 1);
    msg.bed_id[sizeof(msg.bed_id) - 1] = '\0';
    msg.timestamp = millis();
    msg.bpm = current_hr;
    msg.spo2 = current_spo2;
    msg.temperature = current_temp;
    msg.shock_index = current_shock;
    msg.alert_type = current_alert;

    uint8_t nurseMac[6];
    sscanf(config.nurse_mac, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
           &nurseMac[0], &nurseMac[1], &nurseMac[2],
           &nurseMac[3], &nurseMac[4], &nurseMac[5]);

    const int MAX_RETRIES = 3;
    ack_received = false;

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {

        esp_now_send(nurseMac, (uint8_t*)&msg, sizeof(msg));

        unsigned long start = millis();
        while (millis() - start < 150) {
            if (ack_received) {
                Serial.println("ACK received");
                return;
            }
            yield();
        }

        Serial.println("No ACK, retrying...");
    }

    Serial.println("Telemetry failed after retries");
}

// ============================================================
//  OLED
// ============================================================
void updateOLED() {
    if (!oled_ok) return;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.printf("Bed %s", config.bed_id);

    display.setCursor(0, 12);
    display.printf("HR: %d", current_hr);

    display.setCursor(0, 24);
    display.printf("SpO2: %d", current_spo2);

    display.setCursor(0, 36);
    display.printf("Temp: %.1f", current_temp);

    display.setCursor(0, 48);
    display.printf("sSI: %.2f", current_shock);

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
    Serial.println("==== CareLink Patient Node ====");
    Serial.printf("[boot] fw %s (built %s %s)\n", CARELINK_FW_VERSION, __DATE__, __TIME__);
    Serial.printf("[boot] reset reason: %s\n", ESP.getResetReason().c_str());
    Serial.printf("[boot] STA MAC: %s\n", WiFi.macAddress().c_str());

    // HW-364A on-board OLED bus: SDA=GPIO14, SCL=GPIO12 (shared with sensors)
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
        display.println("CareLink Patient");
        display.println(CARELINK_FW_VERSION);
        display.println("booting...");
        display.display();
    }

    loadConfig();
    Serial.printf("[init] config: bed_id=%s nurse_mac=%s paired=%d\n",
                  config.bed_id, config.nurse_mac, config.paired);

    WiFi.mode(WIFI_STA);
    bool espnow_ok = (esp_now_init() == 0);
    Serial.printf("[init] ESP-NOW: %s\n", okFail(espnow_ok));
    if (espnow_ok) {
        esp_now_register_recv_cb(onDataRecv);
    }

    temp_ok = tempSensor.begin();
    Serial.printf("[init] MAX30205 @0x48: %s\n", temp_ok ? "OK" : "NOT FOUND");

    ppg_ok = particleSensor.begin(Wire, I2C_SPEED_FAST);
    if (ppg_ok) {
        // SparkFun example settings: 100 Hz / average 4 = 25 Hz, matching
        // the 25 Hz the Maxim algorithm expects.
        particleSensor.setup(60, 4, 2, 100, 411, 4096);
    }
    Serial.printf("[init] MAX30102 @0x57: %s\n", ppg_ok ? "OK" : "NOT FOUND");

    Serial.println("[boot] setup complete, entering loop");
}
// ============================================================
//  LOOP
// ============================================================
void loop() {
    readSensors();
    computeAlerts();
    sendTelemetry();
    updateOLED();
    delay(1000);
}