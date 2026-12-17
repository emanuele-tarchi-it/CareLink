#include <Arduino.h>
#include <EEPROM.h>
#include "storage.h"

CareLinkConfig config;

void loadConfig() {
    EEPROM.begin(512);
    EEPROM.get(0, config);

    // Empty (0xFF after flash erase) or corrupted EEPROM: strings must be
    // NUL-terminated inside their fields before any str* function touches them.
    bool bed_ok = memchr(config.bed_id, '\0', sizeof(config.bed_id)) != nullptr
                  && config.bed_id[0] != '\0';
    bool mac_ok = memchr(config.nurse_mac, '\0', sizeof(config.nurse_mac)) != nullptr;
    if (!bed_ok || !mac_ok) {
        strcpy(config.bed_id, "UNSET");
        strcpy(config.nurse_mac, "00:00:00:00:00:00");
        config.paired = false;
    }
}



void saveConfig() {
    EEPROM.put(0, config);
    EEPROM.commit();
}

void resetConfig() {
    memset(&config, 0, sizeof(config));
    saveConfig();
}
