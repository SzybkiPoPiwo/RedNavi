// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec (@SzybkiPoPiwo)

// Host tests for RedNavi/rn_scanout_layout.h. Run with `make test`.
#include <cstdio>
#include "rn_scanout_layout.h"

static int failures;
static void check(const char *what, bool ok) { if (!ok) { printf("FAIL %s\n", what); failures++; } }

struct Range { uint64_t from, to; };
static bool apart(Range a, Range b) { return a.to <= b.from || b.to <= a.from; }

// The layout as it was before rn_scanout_layout.h existed.
static uint64_t oldStride(uint32_t pitch, uint32_t height) { return ((static_cast<uint64_t>(pitch) * 4 * height) + 0xFFFFFull) & ~0xFFFFFull; }
static uint32_t oldSurfaces(uint64_t stride) { const uint64_t n = 0x02200000ull / stride; return n > 3 ? 3 : static_cast<uint32_t>(n); }

int main() {
    static const struct { uint32_t pitch, height, packed, high; } modes[] = {
        {1280, 720, 3, 3}, {1920, 1080, 3, 3}, {2560, 1080, 3, 3}, {1920, 1200, 3, 3}, {2560, 1440, 2, 3}, {3456, 1440, 1, 3}, {3840, 2160, 1, 1}, {5120, 1440, 1, 1}, {5120, 2880, 0, 0},
    };
    for (const auto &m : modes) {
        const uint64_t bytes = static_cast<uint64_t>(m.pitch) * 4 * m.height, stride = rn_scanout_stride(m.pitch, m.height);
        check("the stride holds the surface on a 1 MB boundary", stride >= bytes && stride - bytes < 0x100000 && !(stride & 0xFFFFF) && stride == oldStride(m.pitch, m.height));
        check("without the option the count is the old one", rn_scanout_surfaces(stride, false) == m.packed && oldSurfaces(stride) == m.packed);
        check("with the option", rn_scanout_surfaces(stride, true) == m.high);
        for (uint32_t i = 0; i < 3; i++) check("without the option the offsets are the old ones", rn_scanout_offset(i, stride, false) == 0x08000000ull + i * oldStride(m.pitch, m.height));
        if (m.packed == m.high)
            for (uint32_t i = 0; i < m.high; i++) check("the option changes nothing where it is not needed", rn_scanout_offset(i, stride, true) == rn_scanout_offset(i, stride, false));
        for (int h = 0; h < 2; h++) {
            const bool high = h != 0;
            const Range taken[] = {
                {kRNCursorVramOff, kRNCursorVramOff + kRNCursorVramSize},
                {kRNCursorVramOff + kRNCursorVramSize, kRNKernelVramOff},                 // CPU-visible pool, lower range
                {kRNKernelVramOff, kRNHighVramOff},                                       // rings, page table, SMU tables, MES
                {rn_vis_pool_high_start(high), kRNApertureEnd},                           // CPU-visible pool, upper range
            };
            check("surface 0 never moves", rn_scanout_offset(0, stride, high) == kRNScanoutVramOff);
            for (uint32_t i = 0; i < rn_scanout_surfaces(stride, high); i++) {
                const uint64_t off = rn_scanout_offset(i, stride, high);
                const Range me = {off, off + stride};
                check("inside the aperture", me.from >= kRNScanoutVramOff && me.to <= kRNApertureEnd);
                for (const Range &t : taken) check("clear of the cursor, the pool and the kernel tables", apart(me, t));
                for (uint32_t k = 0; k < i; k++) { const uint64_t o = rn_scanout_offset(k, stride, high); check("clear of the other surfaces", apart(me, {o, o + stride})); }
            }
        }
    }
    check("3440x1440 is 19 MB a surface", rn_scanout_stride(3456, 1440) == 0x01300000ull);
    check("3440x1440 surface 1", rn_scanout_offset(1, 0x01300000ull, true) == 0x0D000000ull);
    check("3440x1440 surface 2", rn_scanout_offset(2, 0x01300000ull, true) == 0x0E300000ull);
    check("the pool starts where surface 2 ends", rn_vis_pool_high_start(true) == 0x0F600000ull && rn_vis_pool_high_start(false) == 0x0D000000ull);
    check("no mode, no surfaces", rn_scanout_surfaces(0, false) == 0 && rn_scanout_surfaces(0, true) == 0);
    printf(failures ? "scanout_layout_test: %d failure(s)\n" : "scanout_layout_test: ok\n", failures);
    return failures != 0;
}
