// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// When to hold the graphics clock down (rednavi_gfx_idle=<MHz>). The SMU reads an idle desktop as 100 % busy and keeps the top clock (docs/COMPAT.md), so the driver looks at
// its own figures instead: the GPU time of the finished jobs, and whether a job has been running since the last look. The decision is here, without the kernel, for
// tests/host/gfx_idle_test.cpp; RedNaviProbe::idleStep sends it to the SMU.
#ifndef RN_GFX_IDLE_H
#define RN_GFX_IDLE_H

#include <stdint.h>

namespace rn_idle {

enum action { kKeep, kLower, kRaise };
enum : uint32_t { kMinMhz = 500, kMaxMhz = 2000, kTickLowMs = 50, kTickFullMs = 100 };
static const uint64_t kMs = 1000000ull;
static const uint64_t kWindowNs = 500 * kMs;       // the load that lets the clock go down is taken over windows this long
static const uint64_t kHoldNs = 2000 * kMs;        // how long it has to stay light for that
static const uint64_t kHoldMaxNs = 8000 * kMs;
static const uint64_t kShortNs = 3000 * kMs;       // raised again sooner than this: lowering was a mistake, wait twice as long the next time
static const uint64_t kLongNs = 10000 * kMs;       // low for this long: it was right, back to the first waiting time
// Loads in percent of the time at the low clock. A steady 60 % is where frames start to come late; a load that would be under 45 % there does not need the full clock.
enum : uint32_t { kLightPct = 45, kRisePct = 60, kFullPct = 90, kLooks = 5, kFullLooks = 2 };

struct governor {
    uint32_t lightPct;                             // kLightPct as seen at the full clock
    bool low;                                      // what the SMU was told last
    uint64_t holdNs, quietNs, windowNs, windowBusyNs, lowNs;
    uint32_t look[kLooks], looks;                  // the last looks at the low clock, percent
};

// The same work takes topMhz / idleMhz times as long at the low clock.
inline void init(governor &g, uint32_t idleMhz, uint32_t topMhz) {
    g = governor();
    g.holdNs = kHoldNs;
    g.lightPct = topMhz > idleMhz ? kLightPct * idleMhz / topMhz : kLightPct;
}

// One look: busyNs of GPU time finished in the last ns nanoseconds; `stuck` when one job ran through all of it (its time is not known before it ends).
// Up: the last kLooks looks were busy for kRisePct on average, or the last kFullLooks for kFullPct each. One short burst is over before the clock has risen, so it does not count.
// Down: light for holdNs. A window that is not light takes twice its length off, so that a burst now and then does not start the wait from the beginning.
inline action step(governor &g, uint64_t busyNs, uint64_t ns, bool stuck) {
    if (!ns) return kKeep;
    if (g.low) {
        g.lowNs += ns;
        const uint64_t pct = stuck || busyNs >= ns ? 100 : busyNs * 100 / ns;
        g.look[g.looks++ % kLooks] = static_cast<uint32_t>(pct);
        uint32_t sum = 0, full = 0;
        for (uint32_t i = 0; i < kLooks; i++) sum += g.look[i];
        while (full < kFullLooks && full < g.looks && g.look[(g.looks - 1 - full) % kLooks] >= kFullPct) full++;
        return full == kFullLooks || sum >= kRisePct * kLooks ? kRaise : kKeep;
    }
    if (stuck) { g.quietNs = g.windowNs = g.windowBusyNs = 0; return kKeep; }
    g.windowNs += ns;
    g.windowBusyNs += busyNs;
    if (g.windowNs >= kWindowNs) {
        if (g.windowBusyNs * 100 < g.windowNs * g.lightPct) g.quietNs += g.windowNs;
        else g.quietNs = g.quietNs > 2 * g.windowNs ? g.quietNs - 2 * g.windowNs : 0;
        g.windowNs = g.windowBusyNs = 0;
    }
    return g.quietNs >= g.holdNs ? kLower : kKeep;
}

// The SMU took the change. Not called when it did not: step() then asks for the same again.
inline void done(governor &g, action a) {
    if (a == kKeep) return;
    if (a == kRaise) {
        if (g.lowNs < kShortNs) g.holdNs = g.holdNs * 2 > kHoldMaxNs ? kHoldMaxNs : g.holdNs * 2;
        else if (g.lowNs >= kLongNs) g.holdNs = kHoldNs;
    }
    g.low = a == kLower;
    g.quietNs = g.windowNs = g.windowBusyNs = g.lowNs = 0;
    for (uint32_t i = 0; i < kLooks; i++) g.look[i] = 0;
    g.looks = 0;
}

}

#endif
