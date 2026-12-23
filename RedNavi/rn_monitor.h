// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// The brightness slider of macOS. WindowServer (DSExternalDisplay) and corebrightnessd set the brightness of an external display through a HID device of the
// USB monitor class (usage page 80h) with the VESA brightness control (page 82h, usage 10h). They find it by a container ID: the display has it in a DisplayID
// data block of its EDID, the HID device in the property kUSBContainerID. kern_monitor.cpp is such a device; what it is told goes to the monitor over DDC/CI.
// The parts without the kernel are here, for tests/host/monitor_test.cpp.
#ifndef RN_MONITOR_H
#define RN_MONITOR_H

#include <stdint.h>
#include <string.h>

namespace rn_monitor {

// Monitor control collection; feature and input report without a report ID: brightness, 0 to 100 in 16 bits.
static const uint8_t kReportDescriptor[] = {
    0x05, 0x80, 0x09, 0x01, 0xa1, 0x01,                     // usage page USB monitor, monitor control, collection (application)
    0x05, 0x82, 0x09, 0x10,                                 // VESA virtual controls, brightness
    0x15, 0x00, 0x25, 0x64, 0x75, 0x10, 0x95, 0x01,         // 0 to 100, 16 bits, one
    0xb1, 0x02,                                             // feature
    0x09, 0x10, 0x81, 0x02,                                 // the same as an input
    0xc0};
enum { kFull = 100 };

// "RNAVI", version 4 and variant bits, then the manufacturer and product ID of the monitor.
inline void containerId(const uint8_t *edid, uint8_t id[16]) {
    const uint8_t base[16] = {'R', 'N', 'A', 'V', 'I', 0, 0x40, 0, 0x80, 0, 0, 0, edid[8], edid[9], edid[11], edid[10]};
    memcpy(id, base, 16);
}

// As CFUUIDCreateString writes it.
inline void uuidText(const uint8_t id[16], char out[37]) {
    static const char hex[] = "0123456789ABCDEF";
    uint32_t n = 0;
    for (uint32_t i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10) out[n++] = '-';
        out[n++] = hex[id[i] >> 4];
        out[n++] = hex[id[i] & 15u];
    }
    out[n] = 0;
}

inline uint8_t checksum(const uint8_t *p, uint32_t n) {     // the byte that makes the sum of n bytes and itself 0
    uint8_t sum = 0;
    for (uint32_t i = 0; i < n; i++) sum = static_cast<uint8_t>(sum + p[i]);
    return static_cast<uint8_t>(0x100 - sum);
}

// Does a DisplayID extension carry a container ID (data block 29h) already?
inline bool hasContainer(const uint8_t *e, uint32_t len) {
    for (uint32_t at = 128; at + 128 <= len; at += 128) {
        const uint8_t *b = e + at;
        if (b[0] != 0x70) continue;
        const uint32_t end = 5u + b[2] < 126u ? 5u + b[2] : 126u;
        for (uint32_t p = 5; p + 3 <= end && (b[p] || b[p + 2]); p += 3u + b[p + 2]) if (b[p] == 0x29) return true;
    }
    return false;
}

// Appends a DisplayID extension with the container ID to the EDID in e (room for max bytes). The new length; 0, with e untouched, when that cannot be done.
inline uint32_t addContainer(uint8_t *e, uint32_t len, uint32_t max, const uint8_t id[16]) {
    if (len < 128 || len % 128 || len + 128 > max || e[126] + 1u != len / 128 || e[126] >= 254 || hasContainer(e, len)) return 0;
    if (checksum(e, 127) != e[127]) return 0;
    uint8_t *const b = e + len;
    memset(b, 0, 128);
    b[0] = 0x70;                                            // DisplayID 1.2, 121 bytes, an extension section
    b[1] = 0x12;
    b[2] = 121;
    b[5] = 0x29;
    b[7] = 16;
    memcpy(b + 8, id, 16);
    b[126] = checksum(b + 1, 125);
    b[127] = checksum(b, 127);
    e[126]++;
    e[127] = checksum(e, 127);
    return len + 128;
}

inline uint16_t toVcp(uint32_t level, uint16_t max) { return static_cast<uint16_t>(((level > kFull ? kFull : level) * max + kFull / 2) / kFull); }
inline uint16_t toLevel(uint32_t vcp, uint16_t max) { return static_cast<uint16_t>(!max ? 0 : ((vcp > max ? max : vcp) * kFull + max / 2u) / max); }

}

#ifdef KERNEL
class IOService;
// kern_monitor.cpp. The HID device under `provider`, with the brightness the monitor has now (DDC/CI value and maximum).
bool rn_monitor_start(IOService *provider, const char *container, const char *name, uint16_t vendor, uint16_t product, uint16_t value, uint16_t max);
void rn_monitor_changed(uint16_t value);                    // set by somebody else
// kern_probe.cpp
bool rn_display_brightness(uint16_t value);                 // waits for the monitor
#endif

#endif
