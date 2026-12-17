#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>

#include <Protocentral_MAX30205.h> // MAX30205 temperature driver (lib_deps)
#include <MAX30105.h>               // MAX30102 driver (SparkFun MAX3010x, lib_deps)
#include <spo2_algorithm.h>         // Maxim HR/SpO2 algorithm (SparkFun MAX3010x)
#include "carelink_protocol.h"      // Protocollo v0.4 (unchanged in M1a)
#include "carelink_platform.h"      // Heltec V3 OLED power-up, reset reason, MAC

#include "config.h"
#include "storage.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================
//  OLED
// ============================================================
// On-board panel on Wire (bus 0, GPIO17/18). Reset is driven by hand in
// carelink::oledPowerOnAndBeginBus(), so the library gets no reset pin.
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ============================================================
//  Sensori
// ============================================================
// Both sensors sit on the second I2C bus (Wire1, SDA=GPIO4, SCL=GPIO5).
// The ProtoCentral driver defaults to 0x49: the MAX30205 breakout used here
// answers at 0x48, so the address is passed explicitly (M0 used the default).
MAX30205 tempSensor(0x48, Wire1);
MAX30105 particleSensor;  // MAX30102, I2C 0x57, bus chosen in begin()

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

uint8_t nurseMac[6];
bool nurse_peer_ok = false;  // ESP-NOW peer registered for the configured Nurse

// ============================================================
//  CALLBACK ESP-NOW (ACK)
// ============================================================
// Arduino-ESP32 2.0.17 (ESP-IDF 4.4) esp_now_recv_cb_t signature.
// Runs in the Wi-Fi task: only set a flag here.
void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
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
// an endless loop here would trip the task watchdog and reset-loop).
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
//  Simulated sensors (build flag CARELINK_SIM_SENSORS)
// ============================================================
// Synthetic, deterministic values for simulation (Wokwi) and bench tests
// without sensors. They are NOT measurements: they follow a fixed sequence
// that repeats every 84 cycles and depends on nothing but the cycle count.
// The boot log, every data line and the display say "SIMULATED".
//
// OPEN (M1b): the v0.4 packet has no field to mark simulated data, so a
// receiver cannot tell these packets from real ones. In M1a no peer is
// configured by default, so nothing is transmitted.
#ifdef CARELINK_SIM_SENSORS
static const bool SIMULATED = true;
static uint32_t sim_cycle = 0;

static void readSimulatedSensors() {
    uint32_t n = sim_cycle++;
    current_hr    = 72 + (n % 7);              // 72..78
    current_spo2  = 97 + (n % 3);              // 97..99
    current_temp  = 36.6f + 0.1f * (n % 4);    // 36.6..36.9
}
#else
static const bool SIMULATED = false;
#endif

// ============================================================
//  Lettura sensori (v0.4)
// ============================================================
void readSensors() {
#ifdef CARELINK_SIM_SENSORS
    readSimulatedSensors();
#else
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
#endif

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

    if (!nurse_peer_ok) {
        // No Nurse configured/registered: nothing is sent (no fake target).
        return;
    }

    const int MAX_RETRIES = 3;
    ack_received = false;

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {

        esp_err_t err = esp_now_send(nurseMac, (uint8_t*)&msg, sizeof(msg));
        if (err != ESP_OK) {
            Serial.printf("[tx] esp_now_send error %d\n", (int)err);
        }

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

    if (SIMULATED) {
        // Inverted banner on the top line: impossible to miss.
        display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
        display.setCursor(4, 1);
        display.print("SIMULATED-NOT REAL");
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 12);
        display.printf("Bed %s  HR: %d", config.bed_id, current_hr);
    } else {
        display.setCursor(0, 0);
        display.printf("Bed %s", config.bed_id);

        display.setCursor(0, 12);
        display.printf("HR: %d", current_hr);
    }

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
using carelink::okFail;

// Parse the configured Nurse MAC and register it as an ESP-NOW peer.
// Returns false (and sends nothing later) if the MAC is missing or invalid.
// The MAC string was already validated by loadConfig().
static bool setupNursePeer() {
    if (config.nurse_mac[0] == '\0') {
        Serial.println("[init] nurse peer: NOT CONFIGURED, telemetry will not be sent");
        return false;
    }
    int n = sscanf(config.nurse_mac, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                   &nurseMac[0], &nurseMac[1], &nurseMac[2],
                   &nurseMac[3], &nurseMac[4], &nurseMac[5]);
    static const uint8_t zero[6] = {0};
    if (n != 6 || memcmp(nurseMac, zero, 6) == 0) {
        Serial.println("[init] nurse peer: NOT CONFIGURED, telemetry will not be sent");
        return false;
    }
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, nurseMac, 6);
    peer.channel = 0;          // current channel
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;      // OPEN (M3): ESP-NOW traffic is not encrypted
    esp_err_t err = esp_now_add_peer(&peer);
    Serial.printf("[init] nurse peer %s: %s\n", config.nurse_mac, okFail(err == ESP_OK));
    return err == ESP_OK;
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.println("==== CareLink Patient Node ====");
    Serial.printf("[boot] fw %s (built %s %s)\n", CARELINK_FW_VERSION, __DATE__, __TIME__);
    if (SIMULATED) {
        Serial.println("[boot] !!! SIMULATED SENSORS (CARELINK_SIM_SENSORS) !!!");
        Serial.println("[boot] !!! HR/SpO2/temperature are SYNTHETIC values, NOT measurements !!!");
    }
    Serial.printf("[boot] board: Heltec WiFi Kit 32 V3 (%s rev %d)\n",
                  ESP.getChipModel(), ESP.getChipRevision());
    Serial.printf("[boot] reset reason: %s\n",
                  carelink::resetReasonStr(esp_reset_reason()));
    uint8_t mac[6];
    char macStr[18];
    carelink::staMac(mac);
    carelink::formatMac(mac, macStr);
    Serial.printf("[boot] STA MAC: %s\n", macStr);

    // On-board OLED: Vext LOW, reset pulse, then Wire on GPIO17/18
    carelink::oledPowerOnAndBeginBus();
    Serial.printf("[init] OLED bus: Vext=GPIO%d LOW, RST=GPIO%d pulsed, SDA=GPIO%d SCL=GPIO%d\n",
                  VEXT_PIN, OLED_RST_PIN, OLED_SDA_PIN, OLED_SCL_PIN);

    oled_ok = carelink::i2cProbe(Wire, OLED_I2C_ADDR) &&
              display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR,
                            /*reset=*/false, /*periphBegin=*/false);
    Serial.printf("[init] OLED SSD1306 @0x%02X: %s\n", OLED_I2C_ADDR, okFail(oled_ok));
    if (oled_ok) {
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("CareLink Patient");
        display.println(CARELINK_FW_VERSION);
        display.println("booting...");
        if (SIMULATED) {
            display.println();
            display.println("SIMULATED SENSORS");
            display.println("NOT REAL DATA");
        }
        display.display();
    }

    const char *cfgSource = loadConfig();
    Serial.printf("[init] config (%s): bed_id=%s nurse_mac=%s paired=%d\n",
                  cfgSource, config.bed_id,
                  config.nurse_mac[0] ? config.nurse_mac : "(not configured)",
                  config.paired);

    WiFi.mode(WIFI_STA);
    bool espnow_ok = (esp_now_init() == ESP_OK);
    Serial.printf("[init] ESP-NOW: %s\n", okFail(espnow_ok));
    if (espnow_ok) {
        esp_now_register_recv_cb(onDataRecv);
        nurse_peer_ok = setupNursePeer();
    }

#ifdef CARELINK_SIM_SENSORS
    Serial.println("[init] MAX30205: not initialised (SIMULATED build)");
    Serial.println("[init] MAX30102: not initialised (SIMULATED build)");
#else
    // Sensors on the second I2C bus (Wire1): SDA=GPIO4, SCL=GPIO5
    Wire1.begin(SENSOR_SDA_PIN, SENSOR_SCL_PIN);
    Serial.printf("[init] sensor bus Wire1: SDA=GPIO%d SCL=GPIO%d\n",
                  SENSOR_SDA_PIN, SENSOR_SCL_PIN);

    temp_ok = tempSensor.begin();
    Serial.printf("[init] MAX30205 @0x48: %s\n", temp_ok ? "OK" : "NOT FOUND");

    ppg_ok = particleSensor.begin(Wire1, I2C_SPEED_FAST);
    if (ppg_ok) {
        // SparkFun example settings: 100 Hz / average 4 = 25 Hz, matching
        // the 25 Hz the Maxim algorithm expects.
        particleSensor.setup(60, 4, 2, 100, 411, 4096);
    }
    Serial.printf("[init] MAX30102 @0x57: %s\n", ppg_ok ? "OK" : "NOT FOUND");
#endif

    Serial.println("[boot] setup complete, entering loop");
}
// ============================================================
//  LOOP
// ============================================================
void loop() {
    readSensors();
    computeAlerts();
    Serial.printf("[data%s] hr=%u spo2=%u temp=%.1f sSI=%.2f alert=%u\n",
                  SIMULATED ? " SIMULATED" : "",
                  current_hr, current_spo2, current_temp, current_shock, current_alert);
    sendTelemetry();
    updateOLED();
    delay(1000);
}