// t133: art-free tests of C06074 (CSceneControl::vfn_2), C01446, C02902, C04994 and C00563 (src/game/w_t133_small.cpp). Each case runs
// as a guest entry (call-in thunk, registers set) and as a C++ call; indirect callees are stubs in the test function table. Expected
// values are written from the listings. g_env.ctx is restored on every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t133.h"
#include "w_t127_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        uint64_t g_t0 = 0;
        void captureT0(unsigned, R5900Context *ctx) { g_t0 = get(*ctx, 8u); }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        constexpr uint64_t kResult = 0x8877665544332211ull;
    }

    // ------------------------------------------------------------------------------------------------ C06074
    int runW133SceneControlVfn2()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        struct Case
        {
            uint64_t self;
            int16_t adjust;
        };
        const Case cases[] = {{0x00900400u, 0x40}, {0x00900400u, -0x20}, {0x4b5a690000900400ull, -0x7fff}, {0x00900400u, 0}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                const uint32_t self = static_cast<uint32_t>(c.self), sub = 0x00902000u, table = sub + 0x18u;
                put32(self + 0x34u, sub);
                put16(table, static_cast<uint16_t>(c.adjust));
                put32(table + 4u, stubAddress(0));
                stubs().results[0] = {kResult};
                stubs().effect = &captureT0;
                g_t0 = 0;
                const uint64_t got = invoke<&CSceneControl_vfn_2>(env, guest, kAddr_CSceneControl_vfn_2, c.self, pattern(5), pattern(6));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(self + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                    GA2T_CHECK(seen[0].a1 == pattern(5) && seen[0].a2 == pattern(6) && seen[0].a3 == 1u);
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                }
                GA2T_CHECK(g_t0 == c.self);
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133SceneControlVfn2);

#if !GA2_DISC_IS(ZETTAI)
    // ------------------------------------------------------------------------------------------------ C01446
    int runW133ReorderApplySceneWord()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kOther = 0x00910000u, kSelf = 0x00920000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWordOffset = 0x258u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kWordOffset = 0x1f4u;
#else
        constexpr uint32_t kWordOffset = 0x1f8u;
#endif
        for (bool guest : {true, false})
            for (int64_t mode : {int64_t(0), int64_t(1), int64_t(2), int64_t(-1), int64_t(0x100000000ll), int64_t(0x100000001ll)})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kSelf + 0x1cu, 0x1c1c1c1cu);
                put32(kSelf + 0x24u, 0xa5a55a5au);
                put32(kOther + kWordOffset, 0x0f0f0f0fu);
                put32(kOther + 0x24u, 0xdeadbeefu);
                put32(kOther + 0x1cu, 0xfeedfaceu);
                invoke<&Game_ReorderApplySceneWord_C01446>(env, guest, kAddr_Game_ReorderApplySceneWord_C01446, gptr<void>(kOther), mode,
                                                           gptr<void>(kSelf));
                // callee Game_ApplySceneWord_C01447(self = a2, other = a0, mode = a1): whole-register mode 0 or 1 only
                uint32_t expect = 0xa5a55a5au;
                if (mode == 1)
                    expect = 0x1c1c1c1cu;
                else if (mode == 0)
                    expect = 0x0f0f0f0fu;
                GA2T_CHECK(get32(kSelf + 0x24u) == expect);
                GA2T_CHECK(get32(kOther + 0x24u) == 0xdeadbeefu && get32(kOther + 0x1cu) == 0xfeedfaceu);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133ReorderApplySceneWord);
#endif

    // ------------------------------------------------------------------------------------------------ C02902
    int runW133ReleaseTable()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Ptr_C02902_Table_t133 == 0x2d0000u - 0x3590u && kData_Word_C04994_Offset_t133 == 0x2d0000u - 0x6f4u &&
                   kData_Str_C04994_t133 == 0x2f0000u - 0x2648u && kData_Str_C00563_t133 == 0x2e0000u - 0x5e28u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Ptr_C02902_Table_t133 == 0x2f0000u - 0x7040u && kData_Word_C04994_Offset_t133 == 0x2f0000u - 0x40f4u &&
                   kData_Str_C04994_t133 == 0x310000u - 0x4ea8u && kData_Str_C00563_t133 == 0x2f0000u + 0x69e8u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Ptr_C02902_Table_t133 == 0x2d0000u - 0x1a70u && kData_Word_C04994_Offset_t133 == 0x2d0000u + 0x140cu &&
                   kData_Str_C04994_t133 == 0x2f0000u - 0x9a8u && kData_Str_C00563_t133 == 0x2e0000u - 0x42a8u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Ptr_C02902_Table_t133 == 0x2f0000u + 0x7074u && kData_Word_C04994_Offset_t133 == 0x300000u - 0x5ff4u &&
                   kData_Str_C04994_t133 == 0x320000u - 0x6638u && kData_Str_C00563_t133 == 0x300000u + 0x4c68u);
#else
        GA2T_CHECK(kData_Ptr_C02902_Table_t133 == 0x2f0000u - 0x5f90u && kData_Word_C04994_Offset_t133 == 0x2f0000u - 0x3034u &&
                   kData_Str_C04994_t133 == 0x310000u - 0x3a18u && kData_Str_C00563_t133 == 0x2f0000u + 0x7ae8u);
#endif
        constexpr uint32_t kSelf = 0x00900000u, kRecord = 0x00940000u;
        for (bool guest : {true, false})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return report(__func__, before, checks0);
            env.prepare();
            put32(kData_Ptr_C02902_Table_t133, kSelf);
            put32(kSelf + 0x144u, stubAddress(0));
            put32(kSelf + 0x148u, 0xcafe0148u);
            // four entries (0..3), all with a record and a nonzero first word, no slot id: only 0..2 are released
            for (uint32_t n = 0; n < 4u; ++n)
            {
                const uint32_t e = kSelf + 0x38u * n;
                put32(e + 0x10u, kRecord + 0x40u * n);
                put32(e + 0x14u, 1u);
                put32(e + 0x18u, 0x18181818u);
                put32(e + 0x1cu, 0x00000a00u + n);
                put32(e + 0x2cu, 0u);
                put32(e + 0x20u, 0x80000030u + n);
            }
            stubs().results[0] = {1u, 2u, 3u};
            const uint64_t got = invoke<&Game_ReleaseFirstThreeEntriesOfTable_C02902>(env, guest, kAddr_Game_ReleaseFirstThreeEntriesOfTable_C02902);
            const auto &seen = stubs().seen;
            GA2T_CHECK(got == 0u && seen.size() == 3u);
            for (uint32_t n = 0; n < 3u && n < seen.size(); ++n)
            {
                GA2T_CHECK(seen[n].a1 == 3u && seen[n].a2 == sx(0x00000a00u + n) && seen[n].a3 == sx(0x80000030u + n));
                const uint32_t e = kSelf + 0x38u * n;
                GA2T_CHECK(get32(e + 0x10u) == 0u && get32(e + 0x14u) == 0u && get32(e + 0x18u) == 0u);
                GA2T_CHECK(get32(e + 0x1cu) == 0x00000b00u + n);
            }
            GA2T_CHECK(get32(kSelf + 0x38u * 3u + 0x10u) == kRecord + 0xc0u && get32(kSelf + 0x38u * 3u + 0x14u) == 1u);
            // C02902's frame: ra at +0; C01823's frame (0x20) below it: s0, s1, ra
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133ReleaseTable);

    // ------------------------------------------------------------------------------------------------ C04994
    int runW133ReleaseClumpWord()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kRecord = 0x00900200u;
        struct Case
        {
            uint32_t base, offset, word, heap;
        };
        // the word at base + offset is the pointer; the global offset word may be negative (addu wraps at 32 bits)
        const Case cases[] = {{0x00901000u, 0x100u, 0x90000000u, 0x80000011u},
                              {0x00901000u, 0xffffff00u, 0x00123456u, 0x00000007u},
                              {0x00901000u, 0x100u, 0u, 0x80000011u},
                              {0x00901000u, 0x0u, 0xffffffffu, 0u}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kData_Word_C04994_Offset_t133, c.offset);
                put32(c.base + c.offset, c.word);
                put32(kRecord, c.heap);
                put32(kRecord + 8u, stubAddress(0));
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&Axl_ReleaseClumpWord_C04994>(env, guest, kAddr_Axl_ReleaseClumpWord_C04994, c.base, gptr<void>(kRecord));
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == 1u);
                if (c.word == 0u)
                    GA2T_CHECK(seen.empty());
                else
                {
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(c.heap) && seen[0].a1 == sx(c.word));
                        GA2T_CHECK(seen[0].a2 == kData_Str_C04994_t133 && seen[0].a3 == 0xfcu);
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                    }
                }
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133ReleaseClumpWord);

    // ------------------------------------------------------------------------------------------------ C00563
    int runW133FreeViaRecord()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kRecord = 0x00900200u;
        for (bool guest : {true, false})
            for (uint64_t a0 : {uint64_t(0x00912345u), uint64_t(0x8badf00d00912345ull), uint64_t(0xffffffff80000000ull)})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kRecord, 0x80001234u);
                put32(kRecord + 8u, stubAddress(0));
                stubs().results[0] = {kResult};
                (void)invoke<&Common_FreeViaRecord_C00563>(env, guest, kAddr_Common_FreeViaRecord_C00563, a0, gptr<void>(kRecord));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(0x80001234u) && seen[0].a1 == a0);
                    GA2T_CHECK(seen[0].a2 == kData_Str_C00563_t133 && seen[0].a3 == 0xb9u);
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                }
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133FreeViaRecord);
}
GA2_END_DISC_NS
