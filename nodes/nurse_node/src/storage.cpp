#include <Arduino.h>
#include <Preferences.h>
#include "storage.h"
#include "carelink_config_util.h"

// NVS record: magic + layout version + payload size + payload.
// Bump CONFIG_VERSION whenever CareLinkConfig changes layout: an old record
// is then rejected and the declared defaults are used instead.
static const char *NVS_NAMESPACE = "carelink";
static const char *NVS_KEY = "cfg";
static const uint32_t CONFIG_MAGIC = 0x434C4E43;   // "CLNC": CareLink Nurse Config
static const uint16_t CONFIG_VERSION = 1;

struct __attribute__((packed)) ConfigRecord {
    uint32_t magic;
    uint16_t version;
    uint16_t size;
    CareLinkConfig cfg;
};

CareLinkConfig config;

static void setDefaults(CareLinkConfig &c) {
    memset(&c, 0, sizeof(c));
    c.gateway_mac[0] = '\0';
    c.use_serial_gateway = false;
    strncpy(c.nurse_id, CARELINK_DEFAULT_NURSE_ID, sizeof(c.nurse_id) - 1);
}

static bool payloadValid(const CareLinkConfig &c) {
    return carelink::cfgMacOk(c.gateway_mac, sizeof(c.gateway_mac), /*allowEmpty=*/true)
        && carelink::cfgStringOk(c.nurse_id, sizeof(c.nurse_id), /*allowEmpty=*/false)
        && strlen(c.nurse_id) < 4;   // sent in the 4-byte bed_id packet field
}

const char *loadConfig(CareLinkConfig &cfg) {
    setDefaults(cfg);

    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, /*readOnly=*/true)) {
        return "defaults (no NVS namespace: never configured)";
    }
    ConfigRecord rec;
    size_t stored = prefs.getBytesLength(NVS_KEY);
    size_t got = (stored == sizeof(rec)) ? prefs.getBytes(NVS_KEY, &rec, sizeof(rec)) : 0;
    prefs.end();

    if (stored == 0)                    return "defaults (no config record)";
    if (got != sizeof(rec))             return "defaults (record size mismatch)";
    if (rec.magic != CONFIG_MAGIC)      return "defaults (bad magic)";
    if (rec.version != CONFIG_VERSION)  return "defaults (unsupported version)";
    if (rec.size != sizeof(CareLinkConfig)) return "defaults (payload size mismatch)";
    if (!payloadValid(rec.cfg))         return "defaults (invalid fields)";

    cfg = rec.cfg;
    return "NVS v1";
}

bool saveConfig(const CareLinkConfig &cfg) {
    if (!payloadValid(cfg)) return false;   // never persist garbage
    ConfigRecord rec;
    rec.magic = CONFIG_MAGIC;
    rec.version = CONFIG_VERSION;
    rec.size = sizeof(CareLinkConfig);
    rec.cfg = cfg;

    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = prefs.putBytes(NVS_KEY, &rec, sizeof(rec)) == sizeof(rec);
    prefs.end();
    return ok;
}

bool resetConfig() {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = prefs.remove(NVS_KEY) || !prefs.isKey(NVS_KEY);
    prefs.end();
    setDefaults(config);
    return ok;
}
