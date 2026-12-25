// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// Host test of RedNavi/rn_gfx_idle.h: a made-up card runs a load given in GPU time at the full clock, and the governor's answers set its clock.
#include <cstdio>
#include "rn_gfx_idle.h"

using namespace rn_idle;

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

struct card {
    governor g;
    uint32_t idle, top;
    uint64_t now = 0;
    unsigned lowered = 0, raised = 0;
    card(uint32_t i, uint32_t t) : idle(i), top(t) { init(g, i, t); }
    // `pct` of the time at the full clock, for ms; how long until the first raise, or -1
    long run(double pct, uint64_t ms, bool stuck = false, bool smuOk = true) {
        const uint64_t from = now;
        long first = -1;
        while (now - from < ms * kMs) {
            const uint64_t ns = (g.low ? kTickLowMs : kTickFullMs) * kMs;
            double p = g.low ? pct * top / idle : pct;
            if (p > 100) p = 100;
            now += ns;
            const action a = step(g, static_cast<uint64_t>(static_cast<double>(ns) * p / 100), ns, stuck);
            if (a == kKeep || !smuOk) continue;
            if (a == kRaise && first < 0) first = static_cast<long>((now - from) / kMs);
            (a == kLower ? lowered : raised)++;
            done(g, a);
        }
        return first;
    }
};

int main() {
    for (uint32_t idle = kMinMhz; idle <= kMaxMhz; idle += 100)
        for (uint32_t top = 2400; top <= 2900; top += 100) {
            for (double pct = 0; pct < 100; pct += 0.5) {            // no steady load makes the clock go up and down
                card c(idle, top);
                c.run(pct, 120000);
                CHECK(c.lowered <= 1);
                CHECK(c.raised == 0);
                CHECK(c.g.low == (pct < c.g.lightPct));
            }
            card c(idle, top);
            CHECK(c.g.lightPct > 0 && c.g.lightPct * top <= kLightPct * idle);
            c.run(0, 1900);
            CHECK(!c.g.low);                                         // not before two seconds
            c.run(0, 700);
            CHECK(c.g.low);
            const long up = c.run(60, 1000);                         // a game starts
            CHECK(up >= 0 && up <= static_cast<long>(kLooks * kTickLowMs));
            CHECK(!c.g.low);
        }

    card job(1000, 2766);                                            // one long job: nothing is finished, so only `stuck` tells
    job.run(0, 5000);
    CHECK(job.g.low);
    CHECK(job.run(0, 1000, true) == static_cast<long>(kFullLooks * kTickLowMs));
    job.run(0, 60000, true);
    CHECK(!job.g.low && job.lowered == 1);

    card flap(1000, 2766);                                           // half a second of work every three seconds: a try now and then, not every time
    for (unsigned i = 0; i < 100; i++) { flap.run(0, 2700); flap.run(80, 500); }
    CHECK(flap.lowered <= 20);
    CHECK(flap.g.holdNs <= kHoldMaxNs);
    flap.run(0, 60000);                                              // quiet at last: low, and after ten seconds of it the short wait is back
    CHECK(flap.g.low);
    flap.run(80, 500);
    CHECK(flap.g.holdNs == kHoldNs);

    card burst(1000, 2766);                                          // one full look a second, as when a window opens: stays low
    burst.run(0, 3000);
    CHECK(burst.g.low);
    for (unsigned i = 0; i < 60; i++) { burst.run(100, kTickLowMs); burst.run(3, 950); }
    CHECK(burst.g.low && burst.raised == 0);

    card desk(1000, 2766);                                           // at the full clock a short burst takes a second off the wait, it does not start it again
    desk.run(2, 1500);
    desk.run(20, 500);
    desk.run(2, 1400);
    CHECK(!desk.g.low);
    desk.run(2, 100);
    CHECK(desk.g.low);

    card again(1000, 2766);                                          // the looks from before a raise do not count after the next lowering
    again.run(0, 3000);
    again.run(27.2, 1000);                                           // 75 % at the low clock: up at the fourth look, with a zero as the oldest of the five
    CHECK(!again.g.low);
    again.run(0, 10000);
    CHECK(again.g.low && again.lowered == 2 && again.raised == 1);

    card fish(1000, 2766);                                           // WebGL Aquarium: 13 % at the full clock, 34 % at the low one, the same frame rate
    fish.run(13, 60000);
    CHECK(fish.g.low && fish.lowered == 1 && fish.raised == 0);

    card half(1000, 2766);                                           // 25 % at the full clock is 69 % at the low one: too much for it
    half.run(0, 5000);
    CHECK(half.run(25, 1000) >= 0);
    half.run(25, 60000);
    CHECK(!half.g.low && half.lowered == 1);

    card deaf(1000, 2766);                                           // the SMU does not take it: the state stays, the question comes again
    deaf.run(0, 10000, false, false);
    CHECK(!deaf.g.low);
    deaf.run(0, 200);
    CHECK(deaf.g.low);
    deaf.run(90, 1000, false, false);
    CHECK(deaf.g.low);
    deaf.run(90, 100);
    CHECK(!deaf.g.low);

    governor g;
    init(g, 1000, 2766);
    CHECK(step(g, 0, 0, true) == kKeep);                             // no time passed
    printf("gfx_idle_test: %d failure(s)\n", failed);
    return failed != 0;
}
