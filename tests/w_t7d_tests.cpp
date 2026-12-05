// Art-free tests of Game_UpdateCgListByHolderKind (wave t7, compiled once per disc) against a model written from the instruction
// listings (the kind switch, the helper object calls, the colour alpha arithmetic), with the finished callee natives and one Cg
// object in the widget's list. Per-disc offsets are read from each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t7.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;     // the widget
        constexpr uint32_t kHolder = 0x00840000u;
        constexpr uint32_t kKindObj = 0x00850000u;
        constexpr uint32_t kTarget1 = 0x00860000u;
        constexpr uint32_t kTarget2 = 0x00861000u;
        constexpr uint32_t kHelper = kObj + 0x400;
        constexpr uint32_t kArr = kObj + 0x800;
        constexpr uint32_t kCg = kObj + 0x900;
        constexpr uint32_t kStack = 0x00f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHidden = 0x448, kKindOff = 0x514, kX = 0x1A0, kY = 0x1A4, kIdxOff = 0x2F4;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kHidden = 0x4F0, kKindOff = 0x5C4, kX = 0x1B0, kY = 0x1B4, kIdxOff = 0x354;
#else
        constexpr uint32_t kHidden = 0x450, kKindOff = 0x524, kX = 0x1B0, kY = 0x1B4, kIdxOff = 0x334;
#endif

        void build(uint32_t hidden, uint32_t kind, uint32_t color, uint32_t vis, int32_t step, uint32_t t1, uint32_t t2, uint32_t shown)
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            static bool first = true;
            if (first)
            {
                installArena();
                first = false;
            }
            std::memset(mem(kObj), 0, 0x1000);
            std::memset(mem(kHolder), 0, 0x1000);
            std::memset(mem(kKindObj), 0, 0x100);
            std::memset(mem(kTarget1), 0, 0x1000);
            std::memset(mem(kTarget2), 0, 0x1000);
            W32(kData_Word_2e8fbc, kHolder);
            W32(kHolder + kHidden, hidden);
            W32(kHolder + kKindOff, kKindObj);
            W32(kKindObj + 8, kind);
            W32(kKindObj + 0x28, t1);
            W32(kKindObj + 0x2C, t2);
            for (uint32_t t : {kTarget1, kTarget2})
            {
                WF(t + kX, t == kTarget1 ? 11.5f : 22.25f);
                WF(t + kY, t == kTarget1 ? -3.0f : 4.75f);
                W32(t + kIdxOff, t == kTarget1 ? 3u : 5u);
            }
            for (uint32_t i = 0; i < 8; ++i)
                W32(kData_Table_2e3198 + i * 4, 0x1000u + i);
            W32(kObj + 0x84, vis);
            W32(kObj + 0x90, kHelper);
            W32(kObj + 0x94, shown);
            W32(kObj + 0x98, 0xdeadu);
            W32(kObj + 0x9C, static_cast<uint32_t>(step));
            W32(kObj + 0xA0, 7u);
            W32(kHelper + 0x84, 0x5555u);
            W32(kHelper + 0x94, 0x6666u);
            // the list: one Cg object of kind 0 (begin +4, end +8, selected index +0x10)
            const uint32_t list = kObj + 0x60;
            W32(list + 4, kArr);
            W32(list + 8, kArr + 4);
            W32(kArr, kCg);
            W32(list + 0x10, 0);
            W32(list + 0x1C, 0);
            W32(kCg + 8, 0);
            W32(kCg + 0x10, 0);
            W32(kCg + 0x38, color);
        }

        void testFollow()
        {
            installArena();
            const uint32_t list = kObj + 0x60;
            // hidden: nothing but the list hidden
            for (uint32_t h : {1u, 0x80000000u, 0x1234u})
            {
                build(h, 0, 0x11223344u, 1, 5, kTarget1, kTarget2, 0);
                W32(list + 0x1C, 1);
                W32(kCg + 0x10, 0x20000000u);
                Game_UpdateCgListByHolderKind(gptr<void>(kObj));
                GA2T_CHECK((R32(list + 0x1C) & 1u) == 0u && (R32(kCg + 0x10) & 0x20000000u) == 0u);
                GA2T_CHECK(R32(kCg + 0x38) == 0x11223344u && R32(kObj + 0x94) == 0u && R32(kHelper + 0x84) == 0x5555u);
            }
            // case A kinds (0, 3 .. 10) and B kinds (1, 2) and the default (>= 11)
            for (uint32_t kind : {0u, 1u, 2u, 3u, 4u, 10u, 11u, 12u, 0x80000000u, 0xffffffffu})
            {
                for (uint32_t color : {0x11223344u, 0xff000000u, 0x00ffffffu, 0x80808080u})
                {
                    for (uint32_t vis : {0u, 1u, 0x80000000u})
                    {
                        for (uint32_t t1 : {0u, kTarget1})
                        {
                            for (uint32_t shown : {0u, kTarget2, kTarget1})
                            {
                                for (int32_t step : {0, 5, -5, 255, -300, 300, 1})
                                {
                                    const uint32_t t2 = (shown == kTarget2 || t1 == 0) ? kTarget2 : 0u; // varies the B-case target
                                    build(0, kind, color, vis, step, t1, t2, shown);
                                    Game_UpdateCgListByHolderKind(gptr<void>(kObj));
                                    uint32_t expColor = color;
                                    uint32_t helper84 = 0x5555u, helper94 = 0x6666u;
                                    uint32_t s94 = shown, s98 = 0xdeadu;
                                    int32_t s9c = step;
                                    bool helperPos = false;
                                    float hx = 0, hy = 0;
                                    if (kind < 11u && kind != 1u && kind != 2u)
                                    {
                                        s94 = t1;
                                        if (t1 != 0)
                                        {
                                            helper84 = 1u;
                                            helperPos = true;
                                            hx = 11.5f;
                                            hy = -3.0f;
                                            helper94 = 0x1000u + 3u;
                                        }
                                        else
                                            helper84 = 0u;
                                        expColor = (color & 0x00ffffffu) | 0x80000000u;
                                        s9c = -7;
                                    }
                                    else if (kind == 1u || kind == 2u)
                                    {
                                        s98 = t2;
                                        if (t2 == 0 || shown == t2)
                                            helper84 = 0u;
                                        else
                                        {
                                            helper84 = 1u;
                                            helperPos = true;
                                            hx = 22.25f;
                                            hy = 4.75f;
                                            helper94 = 0u;
                                        }
                                        int32_t alpha = static_cast<int32_t>(color >> 24) + step;
                                        if (alpha >= 255)
                                        {
                                            alpha = 255;
                                            s9c = -7;
                                        }
                                        uint32_t a8;
                                        if (alpha > 0)
                                            a8 = static_cast<uint32_t>(alpha);
                                        else
                                        {
                                            s9c = 7;
                                            a8 = 0;
                                        }
                                        expColor = (color & 0x00ffffffu) | (a8 << 24);
                                    }
                                    GA2T_CHECK(R32(kObj + 0x94) == s94 && R32(kObj + 0x98) == s98);
                                    GA2T_CHECK(static_cast<int32_t>(R32(kObj + 0x9C)) == s9c);
                                    GA2T_CHECK(R32(kHelper + 0x84) == helper84 && R32(kHelper + 0x94) == helper94);
                                    if (helperPos)
                                        GA2T_CHECK(RF(kHelper + 0x88) == hx && RF(kHelper + 0x8C) == hy);
                                    GA2T_CHECK(R32(kCg + 0x38) == expColor);
                                    GA2T_CHECK(((R32(list + 0x1C) & 1u) == (vis != 0 ? 1u : 0u)) && (((R32(kCg + 0x10) >> 29) & 1u) == (vis != 0 ? 1u : 0u)));
                                    GA2T_CHECK(R32(list + 0x10) == 0u);
                                }
                            }
                        }
                    }
                }
            }
        }
    } // namespace

    int runWt7Follow()
    {
        const int before = counters().failures;
        testFollow();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt7Follow);
} // namespace tests
GA2_END_DISC_NS
