#pragma once
#include "config.h"

// Persistent configuration (NVS / Preferences) for the Patient Node.
// Operates on the global `config` defined in storage.cpp.

// Loads the config. On a missing or invalid record, `config` gets the
// declared defaults (config.h) and the reason is returned; NVS is not written.
// Returns a short human-readable source/reason for the boot log.
const char *loadConfig();
bool saveConfig();
bool resetConfig();
