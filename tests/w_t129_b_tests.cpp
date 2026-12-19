// t129: art-free tests of C06758 (thunk of the selected entry), C07366 (fade state, eigou-2 only), C02206 (list positions from
// integers; not on zettai and mugen-2) and C01821 (release when the id matches). Guest entry and C++ call; indirect calls go to
// stubs; the callees that are native run for real (their effects are written out from their own listings).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t129.h"
#include "w_t129_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    namespace t = ::t129test;
    using namespace ::t115test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        [[maybe_unused]] uint32_t bitsOf(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
    }

    // ------------------------------------------------------------------------------------------------ C06758
#if !GA2_DISC_IS(EIGOU_1)
    int runW129SelectedEntryThunk()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kEntry = 0x00920000u, kVt = 0x00930000u;
        constexpr uint64_t kResult = 0x8877665544332211ull;
        struct Case
        {
            int32_t index;
            uint32_t slot;
            int16_t adjust;
        };
        const Case cases[] = {{-1, 0u, 0}, {static_cast<int32_t>(0x80000000u), 0u, 0}, {0, 5u, -0x20}, {1, 9u, 0x30}, {3, 0u, 0x7ff0}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0x10u, static_cast<uint32_t>(c.index));
                if (c.index >= 0)
                {
                    put32(kSelf + 8u + 4u * static_cast<uint32_t>(c.index), c.slot);
                    put32(kSelf + 0x2cu + 4u * c.slot, kEntry);
                    put32(kEntry + 0x10u, kVt);
                    put16(kVt + 0x18u, static_cast<uint16_t>(c.adjust));
                    put32(kVt + 0x1cu, stubAddress(0));
                }
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&Game_CallSelectedEntryThunk_C06758>(env, guest, kAddr_Game_CallSelectedEntryThunk_C06758,
                                                                                  gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                if (c.index < 0)
                    GA2T_CHECK(seen.empty() && got == 0u);
                else
                {
                    GA2T_CHECK(seen.size() == 1u && got == kResult);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(kEntry + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                    }
                }
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129SelectedEntryThunk);
#endif

#if GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07366
    int runW129FadeState8()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kFade = 0x00940000u, kHolder = 0x00950000u, kTarget = 0x00960000u, kVt = 0x00970000u;
        constexpr uint64_t kResult = 0x0badf00d12345678ull;
        GA2T_CHECK(kData_Ptr_FadeA_2d3e74_t129 == 0x2d0000u + 0x3e74u && kData_Ptr_ObjectB_2d3bc0_t129 == 0x2d0000u + 0x3bc0u);
        for (bool guest : {true, false})
            for (const int16_t adjust : {static_cast<int16_t>(0), static_cast<int16_t>(-0x40), static_cast<int16_t>(0x1230)})
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0xa0u, 0x11111111u);
                put32(kSelf + 8u, 0xffffffffu);
                put32(kData_Ptr_FadeA_2d3e74_t129, kFade);
                for (uint32_t off : {0u, 4u, 8u, 0xcu, 0x10u})
                    put32(kFade + off, 0x77777777u);
                put32(kData_Ptr_ObjectB_2d3bc0_t129, kHolder);
                put32(kHolder, kTarget);
                put32(kTarget + 0x34u, kVt);
                put16(kVt + 0x20u, static_cast<uint16_t>(adjust));
                put32(kVt + 0x24u, stubAddress(1));
                stubs().results[1] = {kResult};
                const uint64_t got = invoke<&Game_StartFadeState8_C07366>(env, guest, kAddr_Game_StartFadeState8_C07366, gptr<void>(kSelf));
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(get32(kSelf + 0xa0u) == 8u && get32(kSelf + 8u) == 0u);
                // Common_InitFade (C00716): +0x10 = 0, +8 = 0x80000000, +0xc = 0.5f, +0 = +4 = 0
                GA2T_CHECK(get32(kFade + 0x10u) == 0u && get32(kFade + 8u) == 0x80000000u && get32(kFade + 0xcu) == 0x3f000000u);
                GA2T_CHECK(get32(kFade) == 0u && get32(kFade + 4u) == 0u);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u && seen[0].stub == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kTarget + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                    GA2T_CHECK(seen[0].a1 == 9u && seen[0].a2 == 3u && seen[0].sp == kStack - 0x10u - kCalloutGap);
                }
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129FadeState8);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02206
    int runW129CgListPositionsFromInts()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kLists = 0x00910000u, kObjs = 0x00920000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSubs[3] = {0x998u, 0x9bcu, 0x9e0u};
#else
        constexpr uint32_t kSubs[3] = {0x890u, 0x8b4u, 0x8d8u};
#endif
        struct Case
        {
            int32_t x, y;
        };
        const Case cases[] = {{100, -7}, {0x40000000, -0x40000000}, {-1, 0}, {0x7fffffff, static_cast<int32_t>(0x80000000u)}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                // sub list 0: kind 0 and kind 2 objects (take the position); 1: a kind 1 object (refused); 2: a kind 0 object
                const unsigned counts[3] = {2u, 1u, 1u};
                const uint32_t kinds[4] = {0u, 2u, 1u, 0u};
                uint32_t objectIndex = 0u;
                for (unsigned s = 0; s < 3u; ++s)
                {
                    const uint32_t sub = kSelf + kSubs[s], list = kLists + 0x40u * s;
                    put32(sub + 4u, list);
                    put32(sub + 8u, list + 4u * counts[s]);
                    put32(sub + 0x14u, bitsOf(1.5f * static_cast<float>(s + 1u)));
                    put32(sub + 0x18u, bitsOf(0.25f * static_cast<float>(s + 1u)));
                    for (unsigned n = 0; n < counts[s]; ++n, ++objectIndex)
                    {
                        const uint32_t obj = kObjs + 0x100u * objectIndex;
                        put32(list + 4u * n, obj);
                        put32(obj + 8u, kinds[objectIndex]);
                        put32(obj + 0x3cu, 0x12121212u);
                        put32(obj + 0x40u, 0x34343434u);
                    }
                }
                invoke<&Game_SetCgListPositionsFromInts_C02206>(env, guest, kAddr_Game_SetCgListPositionsFromInts_C02206, gptr<void>(kSelf),
                                                                c.x, c.y);
                objectIndex = 0u;
                for (unsigned s = 0; s < 3u; ++s)
                    for (unsigned n = 0; n < counts[s]; ++n, ++objectIndex)
                    {
                        const uint32_t obj = kObjs + 0x100u * objectIndex;
                        if (kinds[objectIndex] == 1u)
                        {
                            GA2T_CHECK(get32(obj + 0x3cu) == 0x12121212u && get32(obj + 0x40u) == 0x34343434u);
                            continue;
                        }
                        // cvt.s.w of each argument, minus the float at +0x14 / +0x18 of the list object
                        const float x = static_cast<float>(c.x) - 1.5f * static_cast<float>(s + 1u);
                        const float y = static_cast<float>(c.y) - 0.25f * static_cast<float>(s + 1u);
                        GA2T_CHECK(get32(obj + 0x3cu) == bitsOf(x) && get32(obj + 0x40u) == bitsOf(y));
                    }
                // frame 0x20: f21 at 0x18, f20 at 0x10 (the caller's values), s0 at 0, ra at 8
                GA2T_CHECK(static_cast<uint32_t>(get64(kStack - 8u)) == 0x3f000000u + 21u && static_cast<uint32_t>(get64(kStack - 0x10u)) ==
                                                                                               0x3f000000u + 20u);
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129CgListPositionsFromInts);
#endif

    // ------------------------------------------------------------------------------------------------ C01821
    int runW129ReleaseEntryIfIdMatches()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u;
        struct Case
        {
            uint64_t id;
            uint64_t expect; // relative to kSelf where `relative` is set
            bool relative;
        };
        const Case cases[] = {
            {0x100u, 0u, false},                               // index 0, word matches; C01814 finds +0x14 empty: 0
            {0x201u, 0u, false},                               // index 1 likewise
            {0x300u, kSelf, true},                             // index 0, the word is 0x100 (mismatch): the entry address
            {0x80000002u, kSelf + 0x70u, true},                // index 2: the word 0x80000002 sign-extends, the register does not
            {0x100000000ull | 0x80000002u, kSelf + 0x70u, true},
            {0xffffffff80000002ull, kSelf + 0xcu, true},       // match: C01814 finds the record empty and returns self + 0xc
            {0x103u, 21u, false},                              // index 3: the listing's index * 7
            {0xffu, 255u * 7u, false},
            {0xabcd0000ffffff01ull, 0u, false},                // index 1, the word 0x201 differs from the sign-extended low word
        };
        for (bool guest : {true, false})
            for (const uint64_t base : std::initializer_list<uint64_t>{kSelf, 0x2222000000000000ull | kSelf})
                for (const Case &c : cases)
                {
                    t::CtxGuard guard;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    for (uint32_t off = 0; off < 0x100u; off += 4u)
                        put32(kSelf + off, 0u);
                    put32(kSelf + 0x1cu, 0x100u);
                    put32(kSelf + 0x38u + 0x1cu, 0x201u);
                    put32(kSelf + 0x70u + 0x1cu, 0x80000002u);
                    put32(kSelf + 0x70u + 0x14u, 1u); // entry 2: active, no record
                    uint64_t expect = c.expect;
                    if (c.relative)
                        expect = sx(static_cast<uint32_t>(base) + static_cast<uint32_t>(c.expect - kSelf));
                    if (c.id == 0xabcd0000ffffff01ull)
                        expect = sx(kSelf + 0x38u); // index 1 mismatches: its address
                    const uint64_t got = invoke<&Game_ReleaseEntryIfIdMatches_C01821>(env, guest, kAddr_Game_ReleaseEntryIfIdMatches_C01821,
                                                                                       base, c.id);
                    GA2T_CHECK(got == expect);
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129ReleaseEntryIfIdMatches);
}
GA2_END_DISC_NS
