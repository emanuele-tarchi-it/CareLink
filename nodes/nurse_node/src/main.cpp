#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>

#include "carelink_protocol.h"   // Protocollo v0.4 (unchanged in M1a)
#include "carelink_platform.h"   // Heltec V3 OLED power-up, reset reason, MAC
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

// Config: `config` is defined in storage.cpp

// MAC del Gateway
uint8_t gatewayMac[6];

bool oled_ok = false;     // display buffer is allocated only if begin() ran
bool espnow_ok = false;
bool gateway_peer_ok = false;

using carelink::okFail;

// CARELINK_SIM_SENSORS marks the simulation build (nurse_sim, Wokwi).
// The Nurse Node has no sensors: the flag changes no behaviour here, it only
// labels the build in the boot log and on the display.
#ifdef CARELINK_SIM_SENSORS
static const bool SIMULATED = true;
#else
static const bool SIMULATED = false;
#endif

// ============================================================
//  SOS button: external push button on GPIO2, active LOW,
//  internal pull-up, software debounce.
//  NOT the PRG button on GPIO0: GPIO0 is the boot strapping pin, and
//  holding it at reset puts the ESP32-S3 in download mode.
// ============================================================
static const uint32_t SOS_DEBOUNCE_MS = 30;

static bool sos_stable_pressed = false;   // debounced state
static bool sos_last_raw = false;         // last raw reading
static uint32_t sos_last_change_ms = 0;

// Returns true once per press (debounced falling edge).
static bool sosPressedEdge() {
    bool raw = (digitalRead(SOS_BUTTON_PIN) == LOW);
    uint32_t now = millis();
    if (raw != sos_last_raw) {
        sos_last_raw = raw;
        sos_last_change_ms = now;
    }
    if ((now - sos_last_change_ms) >= SOS_DEBOUNCE_MS && raw != sos_stable_pressed) {
        sos_stable_pressed = raw;
        return sos_stable_pressed;   // edge to "pressed"
    }
    return false;
}

// ============================================================
//  OLED
// ============================================================
void showMessage(const char *text) {
    Serial.printf("[oled] %s\n", text);
    if (!oled_ok) return;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    if (SIMULATED) {
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.print("SIMULATION BUILD");
    }
    display.setTextSize(2);
    display.setCursor(0, 20);
    display.print(text);
    display.display();
}

// ============================================================
//  Invia SOS al Gateway
// ============================================================
// Returns a short status for the display. "QUEUED" only means that ESP-NOW
// accepted the frame: there is no delivery confirmation from the Gateway.
const char *sendSOS() {
    if (!espnow_ok) {
        Serial.println("[sos] ESP-NOW not initialised, SOS not sent");
        return "SOS: NO RF";
    }
    if (!gateway_peer_ok) {
        Serial.println("[sos] gateway not configured, SOS not sent");
        return "SOS: NO GW";
    }

    carelink_msg_t msg;

    // OPEN (M1b): the Nurse config has no bed identity and the packet has no
    // sender/role field. The Nurse puts its own nurse_id in the bed_id field,
    // as in M0. The real identity model is an M1b decision.
    strncpy(msg.bed_id, config.nurse_id, sizeof(msg.bed_id) - 1);
    msg.bed_id[sizeof(msg.bed_id) - 1] = '\0';
    msg.timestamp = millis();
    msg.bpm = 0;
    msg.spo2 = 0;
    msg.temperature = 0;
    msg.shock_index = 0;
    msg.alert_type = ALERT_SOS;

    esp_err_t err = esp_now_send(gatewayMac, (uint8_t*)&msg, sizeof(msg));
    Serial.printf("[sos] esp_now_send: %s (%d)\n", err == ESP_OK ? "queued" : "error", (int)err);
    return err == ESP_OK ? "SOS QUEUED" : "SOS: TX ERR";
}

// Parse the configured Gateway MAC and register it as an ESP-NOW peer.
// The MAC string was already validated by loadConfig().
static bool setupGatewayPeer() {
    if (config.gateway_mac[0] == '\0') {
        Serial.println("[init] gateway peer: NOT CONFIGURED, SOS will not be sent");
        return false;
    }
    int n = sscanf(config.gateway_mac, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                   &gatewayMac[0], &gatewayMac[1], &gatewayMac[2],
                   &gatewayMac[3], &gatewayMac[4], &gatewayMac[5]);
    static const uint8_t zero[6] = {0};
    if (n != 6 || memcmp(gatewayMac, zero, 6) == 0) {
        Serial.println("[init] gateway peer: NOT CONFIGURED, SOS will not be sent");
        return false;
    }
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, gatewayMac, 6);
    peer.channel = 0;          // current channel
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;      // OPEN (M3): ESP-NOW traffic is not encrypted
    esp_err_t err = esp_now_add_peer(&peer);
    Serial.printf("[init] gateway peer %s: %s\n", config.gateway_mac, okFail(err == ESP_OK));
    return err == ESP_OK;
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.println("==== CareLink Nurse Node ====");
    Serial.printf("[boot] fw %s (built %s %s)\n", CARELINK_FW_VERSION, __DATE__, __TIME__);
    if (SIMULATED) {
        Serial.println("[boot] SIMULATION BUILD (CARELINK_SIM_SENSORS): this node has no sensors, behaviour unchanged");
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

    // SOS button: external, GPIO2 to GND, active low, internal pull-up
    pinMode(SOS_BUTTON_PIN, INPUT_PULLUP);
    Serial.printf("[init] SOS button: GPIO%d, active LOW, pull-up, debounce %u ms\n",
                  SOS_BUTTON_PIN, (unsigned)SOS_DEBOUNCE_MS);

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
        display.println("CareLink Nurse");
        display.println(CARELINK_FW_VERSION);
        display.println("booting...");
        display.display();
    }

    // Config
    const char *cfgSource = loadConfig(config);
    Serial.printf("[init] config (%s): nurse_id=%s gateway_mac=%s use_serial_gateway=%d\n",
                  cfgSource, config.nurse_id,
                  config.gateway_mac[0] ? config.gateway_mac : "(not configured)",
                  config.use_serial_gateway);

    // WiFi + ESP-NOW
    WiFi.mode(WIFI_STA);
    espnow_ok = (esp_now_init() == ESP_OK);
    Serial.printf("[init] ESP-NOW: %s\n", okFail(espnow_ok));
    if (!espnow_ok) {
        showMessage("ESP-NOW ERR");
        return;
    }
    gateway_peer_ok = setupGatewayPeer();

    Serial.println("[boot] setup complete, entering loop");
    showMessage("Ready");
}

// ============================================================
//  LOOP
// ============================================================
static uint32_t message_until_ms = 0;

void loop() {
    if (sosPressedEdge()) {
        Serial.printf("[sos] button GPIO%d pressed\n", SOS_BUTTON_PIN);
        showMessage(sendSOS());
        message_until_ms = millis() + 1000;
    }
    if (message_until_ms != 0 && (int32_t)(millis() - message_until_ms) >= 0) {
        message_until_ms = 0;
        showMessage(espnow_ok ? "Ready" : "ESP-NOW ERR");
    }
    delay(5);
}
