#pragma once
#include "config.h"

// Persistent configuration (EEPROM) for the Patient Node.
// Operates on the global `config` defined in storage.cpp.
void loadConfig();
void saveConfig();
void resetConfig();
