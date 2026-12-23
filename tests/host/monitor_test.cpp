// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// Host test of RedNavi/rn_monitor.h and RedNavi/rn_ddc.h: the container ID in the EDID, the scale of the slider, DDC/CI messages.
#include <cstdio>
#include "../../RedNavi/rn_ddc.h"
#include "../../RedNavi/rn_monitor.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static uint8_t sum(const uint8_t *p, unsigned n) { uint8_t s = 0; while (n--) s = static_cast<uint8_t>(s + *p++); return s; }

int main() {
    uint8_t e[640] = {0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0x26, 0xcd, 0x4d, 0x76}, id[16], keep[640];
    for (unsigned ext = 0; ext < 4; ext++) {
        memset(e + 12, 0, sizeof(e) - 12);
        e[126] = static_cast<uint8_t>(ext);
        e[127] = rn_monitor::checksum(e, 127);
        for (unsigned i = 1; i <= ext; i++) { e[i * 128] = i == 1 ? 0x02 : 0x70; e[i * 128 + 1] = 0x12; e[i * 128 + 2] = 121; e[i * 128 + 5] = 3; e[i * 128 + 7] = 100; }
        memcpy(keep, e, sizeof(e));
        rn_monitor::containerId(e, id);
        const unsigned len = 128 * (ext + 1);
        CHECK(!rn_monitor::hasContainer(e, len));
        CHECK(rn_monitor::addContainer(e, len, len + 127, id) == 0);
        CHECK(rn_monitor::addContainer(e, len - 1, sizeof(e), id) == 0);
        CHECK(!memcmp(e, keep, sizeof(e)));
        CHECK(rn_monitor::addContainer(e, len, sizeof(e), id) == len + 128);
        CHECK(e[126] == ext + 1 && !sum(e, 128) && !sum(e + len, 128) && !sum(e + len + 1, 126));
        CHECK(!memcmp(e, keep, 126) && !memcmp(e + 128, keep + 128, len - 128));
        CHECK(e[len] == 0x70 && e[len + 5] == 0x29 && !e[len + 6] && e[len + 7] == 16 && !memcmp(e + len + 8, id, 16));
        CHECK(rn_monitor::hasContainer(e, len + 128));
        if (len + 256 <= sizeof(e)) CHECK(rn_monitor::addContainer(e, len + 128, sizeof(e), id) == 0);     // only once
    }
    memcpy(e, keep, sizeof(e));
    e[127]++;
    CHECK(rn_monitor::addContainer(e, 512, sizeof(e), id) == 0);                                            // a wrong checksum
    char t[37];
    rn_monitor::uuidText(id, t);
    CHECK(!strcmp(t, "524E4156-4900-4000-8000-000026CD764D"));
    for (unsigned max = 1; max <= 300; max += 7) for (unsigned v = 0; v <= 100; v++) {
        const uint16_t d = rn_monitor::toVcp(v, static_cast<uint16_t>(max));
        CHECK(d <= max);
        if (max >= 100) CHECK(rn_monitor::toLevel(d, static_cast<uint16_t>(max)) == v);
    }
    CHECK(rn_monitor::toVcp(1000, 100) == 100 && rn_monitor::toLevel(1000, 100) == 100 && rn_monitor::toLevel(5, 0) == 0);

    uint8_t m[7];
    CHECK(rn_ddc::set(m, 0x10, 50) == 7);
    const uint8_t want[] = {0x51, 0x84, 0x03, 0x10, 0x00, 0x32, 0x9a};         // ddcutil's setvcp 10 50
    CHECK(!memcmp(m, want, 7));
    uint8_t g[5];
    CHECK(rn_ddc::get(g, 0x10) == 5);
    const uint8_t ask[] = {0x51, 0x82, 0x01, 0x10, 0xac};
    CHECK(!memcmp(g, ask, 5));
    uint8_t r[11] = {0x6e, 0x88, 0x02, 0x00, 0x10, 0x00, 0x00, 0x64, 0x00, 0x32, 0xf2};
    uint16_t now = 0, max = 0;
    CHECK(rn_ddc::reply(r, 0x10, &now, &max) && now == 50 && max == 100);
    CHECK(!rn_ddc::reply(r, 0x62, &now, &max));
    r[9] = 0x33;
    CHECK(!rn_ddc::reply(r, 0x10, &now, &max));
    r[9] = 0x32; r[3] = 1;                                                     // the monitor does not know the code
    CHECK(!rn_ddc::reply(r, 0x10, &now, &max));
    printf("monitor_test: %s\n", failed ? "failed" : "ok");
    return failed != 0;
}
