#pragma once
#include <Arduino.h>

// ============================================================
//  CareLink Nurse Node - persistent configuration
// ============================================================
//
// Ogni Nurse Node ha:
// - MAC del Gateway (per inoltro ESP-NOW)
// - Flag per inoltro via Serial (USB) invece che ESP-NOW (not implemented)
// - ID dell'infermiere
//
// Stored in NVS (Preferences, namespace "carelink", key "cfg") as one blob
// with a magic number and a layout version, see storage.cpp.
//
// Declared defaults, used when NVS holds no valid config:
//   gateway_mac        = ""     (no Gateway configured: SOS is not sent)
//   use_serial_gateway = false
//   nurse_id           = "N01"
// There is no MAC placeholder: an empty gateway_mac means "not configured".

#define CARELINK_DEFAULT_NURSE_ID "N01"

typedef struct {
    char gateway_mac[18];        // "AA:BB:CC:DD:EE:FF", or "" if not configured
    bool use_serial_gateway;     // true = Serial, false = ESP-NOW
    char nurse_id[8];            // es: "N01" (3 chars fit the packet bed_id field)
} CareLinkConfig;

// Defined once in storage.cpp. Load/save API is declared in storage.h.
extern CareLinkConfig config;
