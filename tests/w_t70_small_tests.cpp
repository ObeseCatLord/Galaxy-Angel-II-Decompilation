// Art-free tests of the wave t70 small natives (compiled once per disc): the effect record fill C03082 (mugen-1 / eigou-1 /
// eigou-2), the fade line points C03301, the AdvMode::CTvEffect constructor C03533 and the timed blend C03607
// (src/game/w_t70_small.cpp). Expected values are worked out from the instruction listings (dossiers); the per-disc numbers below
// are the listings' offsets and lui / addiu pairs. Callees run for real (Game_C03502 stores the effect base words, Common_AllocSortedNode
// takes the block of the fixed pool, Cg_SampleCurve reads the curve table).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t70.h"
#include "ga2/fpu.h"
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
        struct CtxGuard70s
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard70s()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t r32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void w32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        constexpr uint32_t pair70(uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); }
        void beginCtx70()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
    }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C03082
    int runW70FillEffectRecord()
    {
        CtxGuard70s guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOwnerWord = 0x21C, kOwnerScale = 0x2E0;
#else
        constexpr uint32_t kOwnerWord = 0x210, kOwnerScale = 0x2CC;
#endif
        constexpr uint32_t dst = 0x00800000u, src = 0x00810000u, inner = 0x00820000u, vec = 0x00830000u, owner = 0x00840000u;
        struct Case
        {
            int64_t flag;
            int32_t w2c, wbc;
            float scale;
            uint32_t ownerWord;
            uint32_t innerOff; // the inner object address (the quad load ignores the low four bits of inner + 0x30)
            uint32_t vecOff;
        };
        const Case cases[] = {{0, 7, 9, 1.5f, 1000u, 0u, 0u},
                              {1, 7, 9, 1.5f, 1000u, 0u, 0u},
                              {-1, 7, 9, 1.5f, 1000u, 0u, 0u},
                              {0x100000000ll, 7, 9, 1.5f, 1000u, 0u, 0u}, // non-zero in the upper word only: still not zero
                              {0x80000000ll, -3, -4, 1.0f, 5u, 4u, 8u},
                              {0, -7, 9, 1.5f, 1000u, 8u, 4u},       // -10.5 truncates to -10
                              {0, 0x7FFFFFFF, 9, 1.0e9f, 1000u, 0u, 0u}, // saturates to the largest value
                              {0, 3, 9, -2.5f, 0x80000000u, 0u, 0u}, // -7.5 -> -7: 0x80000000 + 7
                              {0, 1000000, 9, 0.0f, 77u, 0u, 0u}};
        for (const Case &c : cases)
        {
            installArena();
            beginCtx70();
            std::memset(mem(dst), 0xCC, 0x80);
            const uint32_t innerAddr = inner + c.innerOff;
            const uint32_t vecAddr = vec + c.vecOff;
            w32(src + 8, innerAddr);
            w32(src + 0x24, 0x11110024u);
            w32(src + 0xB8, 0x222200B8u);
            w32(src + 0x2C, static_cast<uint32_t>(c.w2c));
            w32(src + 0xBC, static_cast<uint32_t>(c.wbc));
            const uint32_t q[4] = {0xA0A1A2A3u, 0xB0B1B2B3u, 0xC0C1C2C3u, 0xD0D1D2D3u};
            const uint32_t t[4] = {0x01020304u, 0x05060708u, 0x090A0B0Cu, 0x0D0E0F10u};
            const uint32_t qBase = (innerAddr + 0x30u) & ~15u;
            for (int i = 0; i < 4; ++i)
            {
                w32(qBase + 4u * i, q[i]);
                w32((vecAddr & ~15u) + 4u * i, t[i]);
            }
            w32(owner + kOwnerWord, c.ownerWord);
            w32(owner + kOwnerScale, fb(c.scale));
            Game_FillEffectRecord_C03082(gptr<void>(dst), gptr<void>(owner), 0x2C2C2C2Cu, gptr<void>(src), gptr<void>(vecAddr), 0x3434343u, c.flag);
            for (int i = 0; i < 4; ++i)
            {
                GA2T_CHECK(r32(dst + 4u * i) == q[i]);
                GA2T_CHECK(r32(dst + 0x10 + 4u * i) == q[i]);
                GA2T_CHECK(r32(dst + 0x40 + 4u * i) == t[i]);
            }
            const bool zero = c.flag == 0;
            GA2T_CHECK(r32(dst + 0x20) == (zero ? 0x11110024u : 0x222200B8u));
            GA2T_CHECK(r32(dst + 0x24) == 0u && r32(dst + 0x28) == owner && r32(dst + 0x2C) == 0x2C2C2C2Cu);
            GA2T_CHECK(r32(dst + 0x30) == src && r32(dst + 0x34) == 0x3434343u);
            GA2T_CHECK(r32(dst + 0x50) == 0u && r32(dst + 0x54) == 0u && r32(dst + 0x58) == static_cast<uint32_t>(c.flag));
            GA2T_CHECK(r32(dst + 0x38) == 0xCCCCCCCCu && r32(dst + 0x3C) == 0xCCCCCCCCu && r32(dst + 0x5C) == 0xCCCCCCCCu);
            // the owner word: before minus the truncated amount
            int32_t amount;
            if (zero)
            {
                const float p = static_cast<float>(c.w2c) * c.scale;
                amount = p >= 2147483648.0f ? INT32_MAX : static_cast<int32_t>(p);
            }
            else
            {
                amount = c.wbc;
            }
            GA2T_CHECK(r32(owner + kOwnerWord) == c.ownerWord - static_cast<uint32_t>(amount));
            GA2T_CHECK(r32(owner + kOwnerScale) == fb(c.scale));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70FillEffectRecord);
#endif

    // ------------------------------------------------------------------------------------------------ C03301
    int runW70FadeLinePoints()
    {
        CtxGuard70s guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kS = 0x18; // every offset of the other discs plus 0x18
#else
        constexpr uint32_t kS = 0;
#endif
        constexpr uint32_t self = 0x00800000u, o0 = 0x00810000u, o1 = 0x00810010u, o2 = 0x00810020u, o3 = 0x00810030u, o4 = 0x00810040u;
        struct Case
        {
            uint32_t w;
            float x0, y0, x1, y1, e0, e1, s;
        };
        const Case cases[] = {{0x80000000u, 10.0f, 20.0f, 30.0f, 50.0f, 4.0f, 8.0f, 0.5f},
                              {0xFFFFFFFFu, 0.1f, -0.2f, 3.3f, 5.5f, 0.7f, 0.9f, 0.3f},
                              {0xFFFFFFF0u, -100.0f, 200.0f, -50.0f, 123.456f, 1000.0f, -1000.0f, 1.0f},
                              {0x80000001u, 1.0e10f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 0.1f}};
        for (const Case &c : cases)
        {
            installArena();
            beginCtx70();
            w32(self + 0xE0 + kS, c.w);
            w32(self + 0xF4 + kS, fb(c.x0));
            w32(self + 0xF8 + kS, fb(c.y0));
            w32(self + 0xE4 + kS, fb(c.x1));
            w32(self + 0xE8 + kS, fb(c.y1));
            w32(self + 0xEC + kS, fb(c.e0));
            w32(self + 0xF0 + kS, fb(c.e1));
            w32(self + 0xFC + kS, fb(c.s));
            w32(self + 0x100 + kS, 0x13572468u);
            for (uint32_t a : {o0, o1, o2, o3, o4})
                w32(a, 0xEEEEEEEEu);
            const uint32_t ret = Game_GetFadeLinePoints_C03301(gptr<void>(self), gptr<void>(o0), gptr<void>(o1), gptr<void>(o2), gptr<void>(o3), gptr<void>(o4));
            GA2T_CHECK(ret == 1u);
            // the listing's single precision steps: base + delta * scale, then the extents and the constants
            const float dx = (c.x1 - c.x0) * c.s;
            const float dy = (c.y1 - c.y0) * c.s;
            const float px = c.x0 + dx;
            const float py = c.y0 + dy;
            GA2T_CHECK(r32(o0) == fb(px + bf(0x41200000u)));         // + 10.0
            GA2T_CHECK(r32(o1) == fb((px + c.e0 * c.s) - bf(0x41900000u))); // - 18.0
            GA2T_CHECK(r32(o2) == fb(py + bf(0x40C00000u)));         // + 6.0
            GA2T_CHECK(r32(o3) == fb((py + c.e1 * c.s) - bf(0x41400000u))); // - 12.0
            GA2T_CHECK(r32(o4) == 0x13572468u);
        }
        // a non-negative word: 0 and nothing written
        for (uint32_t w : {0u, 1u, 0x7FFFFFFFu})
        {
            installArena();
            beginCtx70();
            w32(self + 0xE0 + kS, w);
            w32(self + 0xFC + kS, fb(1.0f));
            for (uint32_t a : {o0, o1, o2, o3, o4})
                w32(a, 0xEEEEEEEEu);
            GA2T_CHECK(Game_GetFadeLinePoints_C03301(gptr<void>(self), gptr<void>(o0), gptr<void>(o1), gptr<void>(o2), gptr<void>(o3), gptr<void>(o4)) == 0u);
            for (uint32_t a : {o0, o1, o2, o3, o4})
                GA2T_CHECK(r32(a) == 0xEEEEEEEEu);
        }
        // the same offsets only: the words one before or after the record fields are not read as the fields
        installArena();
        beginCtx70();
        w32(self + 0xE0 + kS, 0x80000000u);
        w32(self + 0xDC + kS, 0u);
        GA2T_CHECK(Game_GetFadeLinePoints_C03301(gptr<void>(self), gptr<void>(o0), gptr<void>(o1), gptr<void>(o2), gptr<void>(o3), gptr<void>(o4)) == 1u);
        GA2T_CHECK(r32(o0) == fb(bf(0x41200000u)) && r32(o2) == fb(bf(0x40C00000u)) && r32(o1) == fb(0.0f - bf(0x41900000u)) && r32(o3) == fb(0.0f - bf(0x41400000u)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70FadeLinePoints);

    // ------------------------------------------------------------------------------------------------ C03533
    int runW70InitTvEffect()
    {
        CtxGuard70s guard;
        const int before = counters().failures;
        // the vtable and tag numbers of each disc's listing (lui / addiu pairs)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVtbl = pair70(0x2D, 0x5EB0), kTag = pair70(0x29, 0x4340);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVtbl = pair70(0x2F, 0x26C8), kTag = pair70(0x2B, 0x7F0);
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVtbl = pair70(0x2D, 0x79F8), kTag = pair70(0x29, 0x5E50);
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVtbl = pair70(0x30, 0x908), kTag = pair70(0x2C, -0x17C8);
#else
        constexpr uint32_t kVtbl = pair70(0x2F, 0x3788), kTag = pair70(0x2B, 0x1870);
#endif
        GA2T_CHECK(kData_Vtbl_C03533 == kVtbl);
        constexpr uint32_t self = 0x00800000u, parent = 0x00810000u, head = 0x00812000u, block = 0x00C00000u;
        for (uint32_t key : {0u, 9u, 0xFFFFFFF0u, 0x12345678u})
        {
            installArena();
            beginCtx70();
            std::memset(mem(self), 0x5A, 0x100);
            std::memset(mem(parent), 0, 0x100);
            std::memset(mem(head), 0, 0x40);
            w32(parent + 0x48, head);
            w32(head, head);
            w32(head + 4, head);
            // the fixed pool of Common_AllocSortedNode: one free block
            const uint32_t pool = kData_FixedPool_2b6690;
            w32(pool + 0xC, 1u);
            w32(pool + 0x10, block);
            w32(block, 0u);
            for (uint32_t o = 4; o < 0x80; o += 4)
                w32(block + o, 0xCCCCCCCCu);
            Game_InitTvEffect_C03533(gptr<void>(self), gptr<void>(parent), key);
            // Game_C03502(self, parent, key, -1, 0.0, 0.0): +0 parent, +0x14 key, +8 -1, +0xc / +0x10 0.0, +4 0
            GA2T_CHECK(r32(self + 0) == parent && r32(self + 0x14) == key && r32(self + 8) == 0xFFFFFFFFu);
            GA2T_CHECK(r32(self + 0xC) == 0u && r32(self + 0x10) == 0u && r32(self + 4) == 0u);
            GA2T_CHECK(r32(self + 0x18) == kVtbl);
            GA2T_CHECK(r32(self + 0x1C) == block);
            GA2T_CHECK(r32(head) == block && r32(head + 4) == block);
            GA2T_CHECK(r32(block + 0x78) == kTag && r32(block + 0x7C) == self && r32(block + 0xC) == key && r32(block + 0x10) == 0x60000000u);
            GA2T_CHECK(r32(self + 0x20) == 0u && r32(self + 0x24) == 0x42000000u && r32(self + 0x28) == 0x42C00000u);
            GA2T_CHECK(r32(self + 0x2C) == 0x5A5A5A5Au && r32(self + 0x30) == 0x5A5A5A5Au);
            GA2T_CHECK(r32(parent + 0x48) == head);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70InitTvEffect);

    // ------------------------------------------------------------------------------------------------ C03607
    int runW70BlendEffectTimer()
    {
        CtxGuard70s guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTimer = 0x674, kA = 0x66C, kB = 0x670, kOut = 0x668;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTimer = 0x6A0, kA = 0x698, kB = 0x69C, kOut = 0x694;
#else
        constexpr uint32_t kTimer = 0x678, kA = 0x670, kB = 0x674, kOut = 0x66C;
#endif
        constexpr uint32_t self = 0x00800000u;
        constexpr uint32_t kEnd = 0x3E2AAAAAu; // 1/6
        struct Case
        {
            uint32_t flags;
            float timer, t, a, b;
        };
        const Case cases[] = {{8u, 0.0f, 0.05f, 10.0f, 2.0f},       {0xFFFFFFFFu, 0.05f, 0.05f, -3.5f, 7.25f}, {8u, 0.1f, 0.2f, 1.0f, 2.0f},
                              {8u, 0.16f, 0.0001f, 5.0f, 9.0f},     {0x108u, 0.0f, 0.0f, 4.0f, 6.0f},         {8u, 0.0f, 0.5f, 4.0f, 6.0f},
                              {8u, 0.01f, 0.0833333f, 100.0f, -50.0f}, {8u, -0.5f, 0.1f, 3.0f, 4.0f}};
        for (const Case &c : cases)
        {
            installArena();
            beginCtx70();
            // curve 6 of the table: a ramp of 100 samples scaled so that the blend factor is not trivial
            for (uint32_t i = 0; i < 100; ++i)
                ::ga2::store<int16_t>(kData_CurveTable + (600 + i) * 2, static_cast<int16_t>(i * 41));
            w32(self + 0x48, c.flags);
            w32(self + kTimer, fb(c.timer));
            w32(self + kA, fb(c.a));
            w32(self + kB, fb(c.b));
            w32(self + kOut, 0x5A5A5A5Au);
            Game_BlendEffectTimer_C03607(gptr<void>(self), c.t);
            const float end = bf(kEnd);
            float timer = c.timer;
            uint32_t out = 0x5A5A5A5Au;
            if ((c.flags & 8u) != 0u && !(timer == end))
            {
                timer = timer + c.t;
                if (end <= timer)
                    timer = end;
                const float k = Cg_SampleCurve(timer / end, 6);
                out = fb(c.a * k + c.b * (1.0f - k));
            }
            GA2T_CHECK(r32(self + kTimer) == fb(timer));
            GA2T_CHECK(r32(self + kOut) == out);
            GA2T_CHECK(r32(self + kA) == fb(c.a) && r32(self + kB) == fb(c.b) && r32(self + 0x48) == c.flags);
        }
        // the timer at exactly 1/6: nothing happens at all
        installArena();
        beginCtx70();
        w32(self + 0x48, 8u);
        w32(self + kTimer, kEnd);
        w32(self + kOut, 0x5A5A5A5Au);
        Game_BlendEffectTimer_C03607(gptr<void>(self), 1.0f);
        GA2T_CHECK(r32(self + kTimer) == kEnd && r32(self + kOut) == 0x5A5A5A5Au);
        // a timer past the end is capped to 1/6 (stored) and blended with the factor of position 1.0
        installArena();
        beginCtx70();
        for (uint32_t i = 0; i < 100; ++i)
            ::ga2::store<int16_t>(kData_CurveTable + (600 + i) * 2, static_cast<int16_t>(i * 41));
        w32(self + 0x48, 8u);
        w32(self + kTimer, fb(0.1f));
        w32(self + kA, fb(2.0f));
        w32(self + kB, fb(3.0f));
        Game_BlendEffectTimer_C03607(gptr<void>(self), 1.0f);
        GA2T_CHECK(r32(self + kTimer) == kEnd);
        const float k1 = Cg_SampleCurve(1.0f, 6);
        GA2T_CHECK(r32(self + kOut) == fb(2.0f * k1 + 3.0f * (1.0f - k1)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70BlendEffectTimer);
}
GA2_END_DISC_NS
