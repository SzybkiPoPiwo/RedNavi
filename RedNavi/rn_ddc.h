// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// Messages of DDC/CI, over which a monitor takes its brightness. The probe carries them as I2C over AUX (RedNaviProbe::ddcTransfer); the bytes are here, for
// tests/host/monitor_test.cpp.
#ifndef RN_DDC_H
#define RN_DDC_H

#include <stdint.h>

namespace rn_ddc {

// DDC/CI (VESA) messages for I2C address 37h, without the address byte. The checksum covers it.
inline uint32_t set(uint8_t out[7], uint8_t vcp, uint16_t value) {
    const uint8_t m[] = {0x51, 0x84, 0x03, vcp, static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
    uint8_t sum = 0x6e;
    for (uint32_t i = 0; i < 6; i++) { out[i] = m[i]; sum = static_cast<uint8_t>(sum ^ m[i]); }
    out[6] = sum;
    return 7;
}

inline uint32_t get(uint8_t out[5], uint8_t vcp) {
    const uint8_t m[] = {0x51, 0x82, 0x01, vcp};
    uint8_t sum = 0x6e;
    for (uint32_t i = 0; i < 4; i++) { out[i] = m[i]; sum = static_cast<uint8_t>(sum ^ m[i]); }
    out[4] = sum;
    return 5;
}

// The eleven bytes of the answer to get().
inline bool reply(const uint8_t r[11], uint8_t vcp, uint16_t *now, uint16_t *max) {
    uint8_t sum = 0x50;
    for (uint32_t i = 0; i < 10; i++) sum = static_cast<uint8_t>(sum ^ r[i]);
    if (r[0] != 0x6e || r[1] != 0x88 || r[2] != 0x02 || r[3] || r[4] != vcp || sum != r[10]) return false;
    *max = static_cast<uint16_t>((r[6] << 8) | r[7]);
    *now = static_cast<uint16_t>((r[8] << 8) | r[9]);
    return true;
}

}

#endif
