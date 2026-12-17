#pragma once
#include <Arduino.h>

// ============================================================
//  CareLink Patient Node - persistent configuration
// ============================================================
// Stored in NVS (Preferences, namespace "carelink", key "cfg") as one blob
// with a magic number and a layout version, see storage.cpp.
//
// Declared defaults, used when NVS holds no valid config:
//   bed_id    = "---"   (no bed assigned; 3 chars fit the 4-byte packet field)
//   nurse_mac = ""      (no Nurse configured: telemetry is not sent)
//   paired    = false
// There is no MAC placeholder: an empty nurse_mac means "not configured".

#define CARELINK_DEFAULT_BED_ID "---"

struct CareLinkConfig {
    char bed_id[8];      // max 3 chars + '\0' fit the packet (extra space OK)
    char nurse_mac[18];  // "AA:BB:CC:DD:EE:FF", or "" if not configured
    bool paired;         // pairing status (pairing itself is not implemented)
};

// Defined once in storage.cpp.
extern CareLinkConfig config;
