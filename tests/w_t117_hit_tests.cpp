// t117: art-free test of C03885 (Game_PointInShapes_C03885, src/game/w_t117_hit.cpp). Hand-picked cases hit every branch of the listing
// (each rectangle comparison failing at its turn, the radius test, the heading below the lower angle with one or several turns, within,
// above the upper angle with one or several turns, the counts of 0 and negative); a seeded random sweep compares with a model written
// from the listing's single-precision steps. The atan2 comes from the wrapper native (own test). Each case runs as a guest entry
// (f12 = x, f13 = y, through the real call-in thunk) and as a C++ call.
#include "ga2gen.h"

#include <cstdio>

#include "w_t112_support.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900400u;
        struct Rect { float x, y, w, h; };
        struct Sector { float cx, cy, r, lo, hi; };
        uint32_t bitsOf(float v) { return std::bit_cast<uint32_t>(v); }
        float floatOf(uint32_t b) { return std::bit_cast<float>(b); }

        bool model(const std::vector<Rect> &rects, const std::vector<Sector> &sectors, float x, float y)
        {
            for (const Rect &r : rects)
                if (r.x <= x && x < r.x + r.w && r.y <= y && y < r.y + r.h)
                    return true;
            const float twoPi = floatOf(0x40C90FDAu);
            for (const Sector &s : sectors)
            {
                const float dx = x - s.cx, dy = y - s.cy;
                if (!(dx * dx + dy * dy < s.r * s.r))
                    continue;
                float a = Libc_Atan2fWrapper_C05484(dy, dx);
                if (a < s.lo)
                {
                    do
                        a = a + twoPi;
                    while (a < s.lo);
                    if (a <= s.hi)
                        return true;
                }
                else if (!(s.hi < a))
                {
                    return true;
                }
                else
                {
                    do
                        a = a - twoPi;
                    while (s.hi < a);
                    if (s.lo <= a)
                        return true;
                }
            }
            return false;
        }

        void runCase(bool guest, const std::vector<Rect> &rects, const std::vector<Sector> &sectors, float x, float y, int32_t countRect,
                     int32_t countSector)
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            for (uint32_t offset = 0; offset < 0x400u; offset += 4u)
                put32(kObj + offset, 0x99990000u + offset);
            put32(kObj + 0x18u, static_cast<uint32_t>(countRect));
            put32(kObj + 0x3Cu, static_cast<uint32_t>(countSector));
            for (size_t i = 0; i < rects.size(); ++i)
            {
                const uint32_t at = kObj + 0x1Cu + 0x10u * static_cast<uint32_t>(i);
                put32(at, bitsOf(rects[i].x));
                put32(at + 4u, bitsOf(rects[i].y));
                put32(at + 8u, bitsOf(rects[i].w));
                put32(at + 0xCu, bitsOf(rects[i].h));
            }
            for (size_t i = 0; i < sectors.size(); ++i)
            {
                const uint32_t at = kObj + 0x40u + 0x14u * static_cast<uint32_t>(i);
                put32(at, bitsOf(sectors[i].cx));
                put32(at + 4u, bitsOf(sectors[i].cy));
                put32(at + 8u, bitsOf(sectors[i].r));
                put32(at + 0xCu, bitsOf(sectors[i].lo));
                put32(at + 0x10u, bitsOf(sectors[i].hi));
            }
            std::vector<uint8_t> before(mem(kObj), mem(kObj) + 0x400u);
            // the counts: a count above the shapes written would read the filler; the model only walks the shapes given
            const std::vector<Rect> usedRects(rects.begin(), rects.begin() + std::max<int32_t>(0, std::min<int32_t>(countRect, static_cast<int32_t>(rects.size()))));
            const std::vector<Sector> usedSectors(sectors.begin(), sectors.begin() + std::max<int32_t>(0, std::min<int32_t>(countSector, static_cast<int32_t>(sectors.size()))));
            const bool expected = model(usedRects, usedSectors, x, y);
            const uint32_t f20 = 0x41234567u, f21 = 0x42345678u;
            f.ctx.f[20] = floatOf(f20);
            f.ctx.f[21] = floatOf(f21);
            set(f.ctx, 4u, kObj);
            uint64_t result;
            if (guest)
            {
                f.ctx.f[12] = x;
                f.ctx.f[13] = y;
                f.ctx.pc = kAddr_Game_PointInShapes_C03885;
                ::ga2::abi::callin<&Game_PointInShapes_C03885, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                result = get(f.ctx, 2u);
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                result = Game_PointInShapes_C03885(gptr<void>(kObj), x, y);
            }
            GA2T_CHECK(result == (expected ? 1u : 0u));
            GA2T_CHECK(std::vector<uint8_t>(mem(kObj), mem(kObj) + 0x400u) == before);
            // the frame: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20, f21 +0x28
            GA2T_CHECK(ld64(kStack - 0x30u) == kJunk + 16u && ld64(kStack - 0x30u + 8u) == kJunk + 17u && ld64(kStack - 0x30u + 0x10u) == kJunk + 18u);
            GA2T_CHECK(ld64(kStack - 0x30u + 0x18u) == kReturn);
            GA2T_CHECK(get32(kStack - 0x30u + 0x20u) == f20 && get32(kStack - 0x30u + 0x28u) == f21);
            GA2T_CHECK(bitsOf(f.ctx.f[20]) == f20 && bitsOf(f.ctx.f[21]) == f21);
            GA2T_CHECK(get(f.ctx, 29u) == kStack && get(f.ctx, 31u) == kReturn);
        }
    }

    int runW117PointInShapes()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        // the rectangle array has room for two (+0x1c .. +0x3b): the sector count sits at +0x3c
        const std::vector<Rect> rects = {{10, 20, 5, 6}, {-3, -4, 2, 2}};
        const std::vector<Rect> rects2 = {{100, 100, 0, 5}, {0.5f, 0.25f, 1.0f, 1.0f}};
        for (const bool guest : {true, false})
        {
            // rectangle edges: left/right/top/bottom inclusive and exclusive
            for (const float x : {9.99f, 10.0f, 12.0f, 14.999f, 15.0f, -3.0f, -1.0f, -0.999f, 100.0f, 0.5f, 1.5f})
                for (const float y : {19.999f, 20.0f, 25.99f, 26.0f, -4.0f, -2.0f, -1.9f, 102.0f, 0.25f, 1.25f})
                {
                    runCase(guest, rects, {}, x, y, 2, 0);
                    runCase(guest, rects2, {}, x, y, 2, 0);
                }
            // counts: 0, negative, fewer than present
            runCase(guest, rects, {}, 12.0f, 22.0f, 0, 0);
            runCase(guest, rects, {}, 12.0f, 22.0f, -1, 0);
            runCase(guest, rects, {}, 12.0f, 22.0f, static_cast<int32_t>(0x80000000u), 0);
            runCase(guest, rects, {}, 12.0f, 22.0f, 1, 0);
            runCase(guest, rects, {}, -2.0f, -3.0f, 1, 0);
            runCase(guest, rects, {}, -2.0f, -3.0f, 2, 0);
            // sectors: the radius, then the angle windows
            const std::vector<Sector> sectors = {
                {0, 0, 10, -1.0f, 1.0f},                  // around the +x axis
                {50, 50, 5, 3.0f, 4.0f},                  // around the -x axis (3 .. 4 rad: wraps above pi)
                {-50, 50, 8, -3.5f, -2.5f},               // below -pi
                {20, -20, 4, 7.0f, 8.0f},                 // above one turn: needs 2pi subtracted from the heading
                {30, 30, 6, -20.0f, -18.0f},              // far below: several turns added
                {-30, -30, 6, 15.0f, 16.0f},              // far above: several turns
                {70, 0, 3, 1.0f, -1.0f},                  // lower above upper: nothing fits
                {0, 70, 0, -4.0f, 4.0f},                  // radius 0: nothing
            };
            for (int px = -90; px <= 90; px += 7)
                for (int py = -90; py <= 90; py += 9)
                    runCase(guest, {}, sectors, static_cast<float>(px) + 0.25f, static_cast<float>(py) - 0.5f, 0, static_cast<int32_t>(sectors.size()));
            for (size_t k = 0; k < sectors.size(); ++k)
                for (const float angle : {-3.0f, -2.0f, -1.0f, 0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 3.14f, -3.14f})
                {
                    const float dx = std::cos(angle) * sectors[k].r * 0.5f, dy = std::sin(angle) * sectors[k].r * 0.5f;
                    runCase(guest, {}, sectors, sectors[k].cx + dx, sectors[k].cy + dy, 0, static_cast<int32_t>(sectors.size()));
                    runCase(guest, rects, sectors, sectors[k].cx + dx, sectors[k].cy + dy, 2, static_cast<int32_t>(k + 1u));
                }
            // both shape kinds, counts partly used
            runCase(guest, rects, sectors, 12.0f, 22.0f, 2, 8);
            runCase(guest, rects, sectors, 0.0f, 0.0f, 0, 1);
            runCase(guest, rects, sectors, 0.0f, 0.0f, 0, 0);
            runCase(guest, rects, sectors, 0.0f, 0.0f, 0, -5);
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117PointInShapes);
}
GA2_END_DISC_NS
