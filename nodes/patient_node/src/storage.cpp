#include <Arduino.h>
#include <Preferences.h>
#include "storage.h"
#include "carelink_config_util.h"

// NVS record: magic + layout version + payload size + payload.
// Bump CONFIG_VERSION whenever CareLinkConfig changes layout: an old record
// is then rejected and the declared defaults are used instead.
static const char *NVS_NAMESPACE = "carelink";
static const char *NVS_KEY = "cfg";
static const uint32_t CONFIG_MAGIC = 0x434C5043;   // "CLPC": CareLink Patient Config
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
    strncpy(c.bed_id, CARELINK_DEFAULT_BED_ID, sizeof(c.bed_id) - 1);
    c.nurse_mac[0] = '\0';
    c.paired = false;
}

static bool payloadValid(const CareLinkConfig &c) {
    return carelink::cfgStringOk(c.bed_id, sizeof(c.bed_id), /*allowEmpty=*/false)
        && strlen(c.bed_id) < 4   // must fit the 4-byte bed_id packet field
        && carelink::cfgMacOk(c.nurse_mac, sizeof(c.nurse_mac), /*allowEmpty=*/true);
}

const char *loadConfig() {
    setDefaults(config);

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

    config = rec.cfg;
    return "NVS v1";
}

bool saveConfig() {
    if (!payloadValid(config)) return false;   // never persist garbage
    ConfigRecord rec;
    rec.magic = CONFIG_MAGIC;
    rec.version = CONFIG_VERSION;
    rec.size = sizeof(CareLinkConfig);
    rec.cfg = config;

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
