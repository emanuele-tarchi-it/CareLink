#pragma once
#include "config.h"

// Persistent configuration (NVS / Preferences) for the Nurse Node.

// Loads the config into `cfg`. On a missing or invalid record, `cfg` gets the
// declared defaults (config.h) and NVS is not written.
// Returns a short human-readable source/reason for the boot log.
const char *loadConfig(CareLinkConfig &cfg);
bool saveConfig(const CareLinkConfig &cfg);
bool resetConfig();
