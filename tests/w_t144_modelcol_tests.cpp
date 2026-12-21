// t144: art-free tests of the model-collection natives C02987 (node list update), C02989 (timed fade node) and C06947 (LOD model holder
// destructor; zettai and mugen-2 only). Each case runs as a guest entry (call-in thunk) and as a C++ call; the stubs of
// tests/w_t115_support.h stand for the jalr targets, native callees run for real on synthetic guest memory. Expected values are
// written out from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t121.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t127_support.h"

#include <bit>
#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        uint32_t bitsf(float f) { return floatBitsOf(f); }
        constexpr uint32_t kMgr = 0x00900000u, kNode = 0x00910000u, kPrev = 0x00920000u, kNext = 0x00930000u, kVt = 0x00940000u,
                           kFree = 0x00970000u;

        // ------------------------------------------------------------------ C02987
        constexpr uint32_t kObj = 0x00950000u, kN0 = 0x00960000u, kN1 = 0x00961000u, kN2 = 0x00962000u;
        void unlinkNextOfA1(unsigned stub, R5900Context *ctx)
        {
            if (stub == 1u)
                put32(static_cast<uint32_t>(get(*ctx, 5u)) + 0x74u, 0u); // the callee drops the node's next link
        }

        struct ListCase
        {
            uint32_t state = 0;
            unsigned nodes = 0;
            float dt = 0.03125f;
            bool dropLinks = false;
        };

        void listCase(const ListCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            const uint32_t list = kMgr + 0x60u;
            const uint32_t nodes[3] = {kN0, kN1, kN2};
            put32(list + 4u, kObj);
            put32(kObj + 0u, stubAddress(0));
            put32(kObj + 4u, stubAddress(1));
            put32(list + 0xCu, c.nodes ? nodes[0] : 0u);
            for (unsigned i = 0; i < 3u; ++i)
                put32(nodes[i] + 0x74u, i + 1u < c.nodes ? nodes[i + 1u] : 0u);
            const float f10 = 10.5f, f14 = -0.1f;
            put32(list + 0x10u, bitsf(f10));
            put32(list + 0x14u, bitsf(f14));
            put32(list + 0x18u, c.state);
            put32(kMgr + 0x78u, c.state);
            if (c.dropLinks)
                stubs().effect = &unlinkNextOfA1;
            invoke<&Game_UpdateNodeList_C02987>(env, guest, kAddr_Game_UpdateNodeList_C02987, gptr<void>(kMgr), c.dt);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const bool walk = c.state != 2u;
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u + (walk ? c.nodes : 0u));
            for (size_t i = 0; i < seen.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == (i == 0 ? 0u : 1u));
                GA2T_CHECK(seen[i].a0 == sx(kMgr) && seen[i].f12 == bitsf(c.dt) && seen[i].f20 == bitsf(c.dt));
                if (i != 0)
                    GA2T_CHECK(seen[i].a1 == sx(nodes[i - 1]));
                GA2T_CHECK(seen[i].sp == kStack - 0x30u - kCalloutGap);
                // the original's frame: s0, s1, s2, ra, f20
                GA2T_CHECK(seen[i].frame[0] == pattern(16) && seen[i].frame[1] == pattern(17) && seen[i].frame[2] == pattern(18) &&
                           seen[i].frame[3] == kReturn && static_cast<uint32_t>(seen[i].frame[4]) == 0x3f000000u + 20u);
            }
            if (walk)
            {
                GA2T_CHECK(get32(list + 0x10u) == bitsf(f10 + c.dt) && get32(list + 0x14u) == bitsf(f14 + c.dt));
                GA2T_CHECK(get32(list + 0x18u) == 1u);
            }
            else
            {
                GA2T_CHECK(get32(list + 0x10u) == bitsf(f10) && get32(list + 0x14u) == bitsf(f14) && get32(list + 0x18u) == 2u);
            }
            GA2T_CHECK(env.preserved());
        }

        // ------------------------------------------------------------------ C02989
        // The chain of nodes (+0x70 previous, +0x74 next) of a manager: the list at manager + 0x60 has the free word +8 and the head +0xC.
        void chainSetup(uint32_t previous, uint32_t next)
        {
            put32(kNode + 0x70u, previous);
            put32(kNode + 0x74u, next);
            put32(kPrev + 0x70u, 0x11111111u);
            put32(kPrev + 0x74u, kNode);
            put32(kNext + 0x70u, kNode);
            put32(kNext + 0x74u, 0x22222222u);
            put32(kMgr + 0x68u, kFree);
            put32(kMgr + 0x6Cu, 0x33333333u);
        }
        void chainCheck(uint32_t previous, uint32_t next, bool unlinked)
        {
            if (!unlinked)
            {
                GA2T_CHECK(get32(kMgr + 0x68u) == kFree && get32(kMgr + 0x6Cu) == 0x33333333u);
                GA2T_CHECK(get32(kNode + 0x70u) == previous && get32(kNode + 0x74u) == next);
                GA2T_CHECK(get32(kPrev + 0x74u) == kNode && get32(kNext + 0x70u) == kNode);
                return;
            }
            if (next == 0u && previous == 0u)
                GA2T_CHECK(get32(kMgr + 0x6Cu) == 0u);
            else if (next == 0u)
                GA2T_CHECK(get32(previous + 0x74u) == 0u && get32(kMgr + 0x6Cu) == 0x33333333u);
            else if (previous == 0u)
                GA2T_CHECK(get32(kMgr + 0x6Cu) == next && get32(next + 0x70u) == 0u);
            else
                GA2T_CHECK(get32(next + 0x70u) == previous && get32(previous + 0x74u) == next && get32(kMgr + 0x6Cu) == 0x33333333u);
            GA2T_CHECK(get32(kNode + 0x74u) == kFree && get32(kMgr + 0x68u) == kNode);
        }

        struct FadeCase
        {
            float time = 0.0f;
            uint32_t previous = 0, next = 0;
            int16_t adjust = 0x40;
        };

        void fadeCase(const FadeCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            chainSetup(c.previous, c.next);
            put32(kNode + 0x78u, kVt);
            put16(kVt + 0x18u, static_cast<uint16_t>(c.adjust));
            put32(kVt + 0x1Cu, stubAddress(0));
            put32(kVt + 0x28u, 0xdeadbeefu); // decoy
            put32(kNode + 0x40u, bitsf(c.time));
            put32(kNode + 0x44u, 0xAAAAAAAAu);
            put32(kNode + 0x48u, 0xBBBBBBBBu);
            invoke<&Game_UpdateTimedFadeNode_C02989>(env, guest, kAddr_Game_UpdateTimedFadeNode_C02989, gptr<void>(kMgr), gptr<void>(kNode));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const float limit = std::bit_cast<float>(0x3E999999u); // lui 0x3E99 / ori 0x9999
            const float fade = 1.0f - c.time / limit;
            GA2T_CHECK(get32(kNode + 0x44u) == bitsf(fade) && get32(kNode + 0x48u) == bitsf(fade));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].a0 == sx(kNode + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == kReturn);
            }
            chainCheck(c.previous, c.next, limit <= c.time);
            GA2T_CHECK(env.preserved());
        }
    }

    int runW144ModelColNodeList()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
        {
            for (const uint32_t state : {0u, 1u, 2u, 3u, 0x80000002u})
                for (const unsigned nodes : {0u, 1u, 3u})
                {
                    ListCase c;
                    c.state = state;
                    c.nodes = nodes;
                    listCase(c, guest);
                }
            ListCase c;
            c.nodes = 3u;
            c.dt = -2.75f;
            c.dropLinks = true; // the next link is read before the callback
            listCase(c, guest);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144ModelColNodeList);

    int runW144ModelColFadeNode()
    {
        const int before = ::ga2test::counters().failures;
        const float limit = std::bit_cast<float>(0x3E999999u);
        const float below = std::bit_cast<float>(0x3E999998u);
        const float above = std::bit_cast<float>(0x3E99999Au);
        for (const bool guest : {true, false})
        {
            for (const float time : {0.0f, -0.0f, 0.1f, below, limit, above, 0.5f, 1.0f, 2.5f, -1.5f})
                for (const uint32_t previous : {0u, kPrev})
                    for (const uint32_t next : {0u, kNext})
                    {
                        FadeCase c;
                        c.time = time;
                        c.previous = previous;
                        c.next = next;
                        fadeCase(c, guest);
                    }
            FadeCase c;
            c.adjust = -0x18;
            c.time = 0.4f;
            fadeCase(c, guest);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144ModelColFadeNode);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // C06947: CLODModel::vfn_3(self + 4), C01795(self + 0xA4, 2), CLODModel::vfn_1(self + 4, 2), then C00060(self) as a tail call when
    // bit 0 of the flags is set. The expected image is made by the listing's calls on the same heap image.
    int runW144LodModelHolder()
    {
        const int before = ::ga2test::counters().failures;
        const int checks0 = ::ga2test::counters().checks;
        constexpr uint32_t kPool = 0x00b00000u;
        const std::vector<Range> ranges = {{0x00900000u, 0x2000u}, {kPool, 0x2000u}, {kData_Heap_Default - 0x100u, 0x300u}};
        for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu})
            for (const bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                seedHeap(kData_Heap_Default, kPool, 0x10000u);
                const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x100u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(self + o, 0x5a5a0000u + o);
                put32(self + 8u, 0u); // the model's word +4: CLODModel::vfn_3 has nothing to release
                put32(self + 0xA4u, 0u);
                const auto start = grab(ranges);
                // the listing's order on the same image
                const gptr<void> model(self + 4u);
                CLODModel_vfn_3(model);
                C01795(gptr<void>(self + 0xA4u), 2u);
                uint64_t expected = CLODModel_vfn_1(model, 2u);
                const bool release = (flags & 1u) != 0u;
                if (release)
                    expected = C00060(gptr<void>(self));
                const auto image = grab(ranges);
                restore(ranges, start);
                const uint64_t got = invoke<&Game_DestroyLodModelHolder_C06947>(env, guest, kAddr_Game_DestroyLodModelHolder_C06947, gptr<void>(self), flags);
                GA2T_CHECK(grab(ranges) == image);
                if (!release)
                    GA2T_CHECK(got == expected && got == sx(kData_Vtbl_ISLGModel_t121));
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW144LodModelHolder);
#endif
}
GA2_END_DISC_NS
