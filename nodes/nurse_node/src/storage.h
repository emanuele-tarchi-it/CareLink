#pragma once
#include "config.h"

// Persistent configuration (EEPROM) for the Nurse Node.
void loadConfig(CareLinkConfig &cfg);
void saveConfig(const CareLinkConfig &cfg);
void resetConfig();
