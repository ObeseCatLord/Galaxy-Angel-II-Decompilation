// t130: art-free test of AdvMode::CAdvEffectMgr::vfn_2 (C03486, src/game/w_t130_effectmgr.cpp). The update / destroy slots of the
// effects and the child slot of Common_EndChildren_C00462 are stubs in the test function table (tests/w_t115_support.h). Expected
// values are built from the listing: the update slot (vtable word +0x18 of the effect, entry +0x20) gets dt in f12, a zero whole v0
// calls the destroy slot (entry +0x8, a1 = 3) with the re-read pointer word and clears the word, then the end-children call runs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t130.h"
#include "w_t115_support.h"

#include <algorithm>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t L130e(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2b6640_t130 == L130e(0x2B, 0x6640));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2b6640_t130 == L130e(0x2D, 0x2B40));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2b6640_t130 == L130e(0x2C, -0x7EC0));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2b6640_t130 == L130e(0x2E, 0xBC0));
#else
        static_assert(kData_Ptr_2b6640_t130 == L130e(0x2D, 0x3BC0));
#endif
        constexpr uint32_t kSelf = 0x00900000u, kEffects = 0x00910000u, kVt = 0x00920000u, kMgr = 0x00950000u,
                           kOwner = 0x00951000u, kChild = 0x00952000u, kChildVt = 0x00953000u;
        constexpr uint32_t kDtBits = 0x3fc00000u; // 1.5f
        constexpr int16_t kUpdateAdjust = -0x10, kDestroyAdjust = 0x24, kChildAdjust = 8;
        uint32_t effectAt(unsigned i) { return kEffects + 0x100u * i; }
        unsigned g_hookCalls = 0;

        // runs inside the update stub: on its third call it clears the effect's own pointer word (slot 2)
        void clearSlot2(unsigned stub, R5900Context *)
        {
            if (stub != 0u)
                return;
            if (++g_hookCalls == 3u)
                put32(kSelf + 0x4cu + 2u * 4u, 0u);
        }

        void layout(Env &, const std::vector<unsigned> &live)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kSelf + 0x4cu + 4u * i, 0u);
            for (unsigned slot : live)
            {
                put32(kSelf + 0x4cu + 4u * slot, effectAt(slot));
                put32(effectAt(slot) + 0x18u, kVt);
            }
            put16(kVt + 0x20u, static_cast<uint16_t>(kUpdateAdjust));
            put32(kVt + 0x24u, stubAddress(0u));
            put16(kVt + 0x8u, static_cast<uint16_t>(kDestroyAdjust));
            put32(kVt + 0xcu, stubAddress(1u));
            // Common_EndChildren_C00462(owner, 1, dt): child word +4 of the owner, current-child word +0x18 equal to 1
            put32(kData_Ptr_2b6640_t130, kMgr);
            put32(kMgr + 0xcu, kOwner);
            for (uint32_t o = 0; o < 0x20u; o += 4u)
                put32(kOwner + o, 0u);
            put32(kOwner + 4u, kChild);
            put32(kOwner + 0x18u, 1u);
            put32(kChild + 0xc8u, kChildVt);
            put16(kChildVt + 0x10u, static_cast<uint16_t>(kChildAdjust));
            put32(kChildVt + 0x14u, stubAddress(3u));
        }

        void once(bool guest, const std::vector<unsigned> &live, const std::vector<uint64_t> &updateResults, bool hook)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            layout(env, live);
            stubs().results[0] = updateResults;
            if (hook)
            {
                g_hookCalls = 0;
                stubs().effect = &clearSlot2;
            }
            invoke<&AdvMode_CAdvEffectMgr_vfn_2>(env, guest, kAddr_AdvMode_CAdvEffectMgr_vfn_2, gptr<void>(kSelf), floatOf(kDtBits));
            const auto &seen = stubs().seen;
            // expected sequence of stub calls
            struct Want
            {
                unsigned stub;
                uint64_t a0;
                uint64_t a1;
                bool dt;
            };
            std::vector<Want> want;
            unsigned call = 0;
            std::vector<uint32_t> after(16u, 0u);
            std::vector<unsigned> sorted(live);
            std::sort(sorted.begin(), sorted.end());
            for (unsigned slot : sorted)
            {
                after[slot] = effectAt(slot);
                want.push_back({0u, sx(effectAt(slot) + static_cast<uint32_t>(static_cast<int32_t>(kUpdateAdjust))), 0u, true});
                const uint64_t result = call < updateResults.size() ? updateResults[call] : 0u;
                ++call;
                const bool cleared = hook && call == 3u;
                if (result == 0u)
                {
                    if (!cleared)
                        want.push_back({1u, sx(effectAt(slot) + kDestroyAdjust), 3u, false});
                    after[slot] = 0u;
                }
            }
            want.push_back({3u, sx(kChild + kChildAdjust), 0u, true});
            GA2T_CHECK(seen.size() == want.size());
            for (size_t i = 0; i < seen.size() && i < want.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == want[i].stub);
                GA2T_CHECK(seen[i].a0 == want[i].a0);
                if (want[i].stub == 1u)
                    GA2T_CHECK(seen[i].a1 == 3u);
                if (want[i].dt)
                    GA2T_CHECK(seen[i].f12 == kDtBits);
                // the callee runs below the native's 0x20 byte frame: s0, s1, ra and the caller's f20 saved in it, f20 = dt
                GA2T_CHECK(seen[i].sp == kStack - 0x20u - (want[i].stub == 3u ? 0x30u : 0u) - kCalloutGap);
                if (want[i].stub != 3u)
                {
                    GA2T_CHECK(seen[i].frame[0] == pattern(16u) && seen[i].frame[1] == pattern(17u) && seen[i].frame[2] == kReturn);
                    GA2T_CHECK(static_cast<uint32_t>(seen[i].frame[3]) == floatBitsOf(floatOf(0x3f000000u + 20u)));
                }
                GA2T_CHECK(seen[i].f20 == kDtBits);
            }
            for (unsigned slot = 0; slot < 16u; ++slot)
                GA2T_CHECK(get32(kSelf + 0x4cu + 4u * slot) == after[slot]);
            GA2T_CHECK(get32(kOwner + 0x18u) == 0xffffffffu);
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
            stubs().effect = nullptr;
        }
    }

    int runW130EffectMgr()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            once(guest, {}, {}, false);
            once(guest, {0u}, {0x100000000ull}, false);                   // nonzero v0 (upper word only): kept
            once(guest, {0u, 1u, 2u, 5u}, {0x100000000ull, 0u, 0u, 0xffffffffull}, true);
            once(guest, {15u, 3u}, {0u, 0u}, false);                       // the last slot and a lower one: both destroyed
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130EffectMgr);
}
GA2_END_DISC_NS
