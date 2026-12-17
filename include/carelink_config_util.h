#pragma once
//
// CareLink - validation helpers for configuration records loaded from NVS.
// A record read from flash is untrusted until every field passes these checks.
//
#include <Arduino.h>
#include <ctype.h>
#include <string.h>

namespace carelink {

// True if `s` is NUL-terminated inside its `cap`-byte field and contains only
// printable ASCII. Empty strings are accepted only if allowEmpty.
inline bool cfgStringOk(const char *s, size_t cap, bool allowEmpty) {
    const void *nul = memchr(s, '\0', cap);
    if (nul == nullptr) return false;
    size_t len = (const char *)nul - s;
    if (len == 0) return allowEmpty;
    for (size_t i = 0; i < len; i++) {
        if (!isprint((unsigned char)s[i])) return false;
    }
    return true;
}

// True if `s` is "" (only when allowEmpty) or exactly "XX:XX:XX:XX:XX:XX"
// with hex digits, and not the all-zero or broadcast address.
inline bool cfgMacOk(const char *s, size_t cap, bool allowEmpty) {
    if (!cfgStringOk(s, cap, allowEmpty)) return false;
    size_t len = strlen(s);
    if (len == 0) return allowEmpty;
    if (len != 17) return false;
    for (size_t i = 0; i < 17; i++) {
        if (i % 3 == 2) {
            if (s[i] != ':') return false;
        } else if (!isxdigit((unsigned char)s[i])) {
            return false;
        }
    }
    if (strcasecmp(s, "00:00:00:00:00:00") == 0) return false;
    if (strcasecmp(s, "FF:FF:FF:FF:FF:FF") == 0) return false;
    return true;
}

}  // namespace carelink
