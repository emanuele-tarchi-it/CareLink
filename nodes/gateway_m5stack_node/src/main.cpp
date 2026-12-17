#include <M5Stack.h>
#include "carelink_protocol.h"
#include "telemetry_buffer.h"
#include "ui_dashboard.h"
#include "ui_menu.h"
#include "ui_graph.h"
#include "storage_sd.h"
#include "net_sync.h"
#include "espnow_gateway.h"
#include <WiFi.h>
#include <esp_system.h>

enum GatewayMode { MODE_DASHBOARD, MODE_MENU, MODE_GRAPH };
GatewayMode mode = MODE_DASHBOARD;

String selectedBed = "";

static const char *okFail(bool ok) { return ok ? "OK" : "FAIL"; }

void setup() {
    // M5.begin() starts Serial at 115200, the LCD and the SD card slot.
    M5.begin();
    delay(50);
    Serial.println();
    Serial.println("==== CareLink Gateway (M5Stack) ====");
    Serial.printf("[boot] fw %s (built %s %s)\n", CARELINK_FW_VERSION, __DATE__, __TIME__);
    Serial.printf("[boot] reset reason: %d\n", (int)esp_reset_reason());

    M5.Lcd.setTextSize(2);
    M5.Lcd.println("CareLink Gateway");
    M5.Lcd.println(CARELINK_FW_VERSION);
    Serial.println("[init] LCD: started");

    bool sd_ok = initSD();
    Serial.printf("[init] SD card + /pending.csv: %s\n", okFail(sd_ok));

    bool espnow_ok = initESPNow();
    Serial.printf("[init] ESP-NOW: %s\n", okFail(espnow_ok));
    Serial.printf("[boot] STA MAC: %s\n", WiFi.macAddress().c_str());

    initBuffers();
    Serial.println("[init] telemetry buffers: OK");

    delay(1500);         // leave the boot screen readable before the dashboard
    uiDashboardInit();

    Serial.println("[boot] setup complete, entering loop");
}

void loop() {
    M5.update();

    // Cambio modalità
    if (mode == MODE_DASHBOARD && M5.BtnB.wasPressed()) {
        mode = MODE_MENU;
    }

    if (mode == MODE_MENU) {
        String bed = uiMenuLoop();
        if (bed != "") {
            selectedBed = bed;
            mode = MODE_GRAPH;
        }
    }

    if (mode == MODE_GRAPH) {
        uiGraphLoop(selectedBed);
        if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnC.wasPressed()) {
            mode = MODE_DASHBOARD;
        }
    }

    if (mode == MODE_DASHBOARD) {
        uiDashboardLoop();
    }

    syncIfNetworkAvailable();
}
