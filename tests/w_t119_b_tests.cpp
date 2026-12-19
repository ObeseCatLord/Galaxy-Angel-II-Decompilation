// t119: art-free tests of the game routines of src/game/w_t119_game.cpp: C03962 (flag bit 1 and two refreshes), C01470 (release of
// the word at +0x160 through the owner) and C02218 (the state-gated probe, absent on zettai and mugen-2). Indirect calls go to
// stubs (tests/w_t115_support.h); the effects of the native callees come from running them in the listing's order on the same
// memory (the decisions are written out here).
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t119.h"
#include "w_t104_env.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    inline void note119(const char *name, int checks0)
    {
        std::fprintf(stderr, "[t119] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checks0);
    }

    using ::ga2::gptr;
    namespace t115 = ::t115test;

    namespace
    {
        constexpr uint32_t L119b(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2b6640_t119 == L119b(0x2B, 0x6640));
        constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2b6640_t119 == L119b(0x2D, 0x2B40));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2b6640_t119 == L119b(0x2C, -0x7EC0));
        constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2b6640_t119 == L119b(0x2E, 0xBC0));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u;
#else
        static_assert(kData_Ptr_2b6640_t119 == L119b(0x2D, 0x3BC0));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u;
#endif
    }

    // ------------------------------------------------------------------------------------------------ C03962
    int runW119Flag2()
    {
        const int checks0 = ::ga2test::counters().checks;
        using namespace t104env;
        const int before = counters().failures;
        constexpr uint32_t kCgMgr = 0x00809000u;
        Env104 e;
        const uint32_t words[] = {0u, 2u, 0xfffffffdu, 0xffffffffu, 0xbau, 0x80u, 1u, 0x7eu, 0x80000002u, 0x10u};
        const uint64_t ons[] = {0u, 1u, 0x100000000ull, 0x8000000000000000ull, 0xffffffff00000000ull, 0xffffffffull};
        unsigned round = 0;
        for (const uint32_t word : words)
            for (const uint64_t on : ons)
            {
                ++round;
                e.reset();
                buildTable();
                presetHandleTable();
                presetInterfaceMgr();
                auto &ctx = e.env.ctx;
                ::t36test::set(ctx, 16u, 0x4b5a690000000010ull);
                ::t36test::set(ctx, 31u, 0x00401230ull);
                const uint32_t slotRa = 2, slot7 = 3, slot8 = 4, slot6 = 5;
                w32(kMgr + 0x1Cu, handleOf(slot6)); // CIntefaceMgr entry 6
                w32(kMgr + 0x20u, handleOf(slot7)); // entry 7
                w32(kMgr + 0x24u, handleOf(slot8)); // entry 8
                w32(kSelf + 4u, word);
                w32(kSelf + 0x74u, (round % 3u == 0u) ? 0x80000000u : 5u);
                w32(kSelf + 0x24u, handleOf(slotRa));
                const uint32_t ref = node(9);
                w32(kSelf + kRefOffset, ref);
                std::memset(mem(ref), 0x77, 0x100);
                w32(ref + kWordA, round % 2u);
                w32(ref + kWordB, 0u);
                const uint32_t cgs[4] = {node(20), node(21), node(22), node(23)};
                for (const uint32_t cg : cgs)
                {
                    std::memset(mem(cg), 0x31, 0x100);
                    w32(cg + 8u, 0u);
                    w32(cg + 0x10u, 0x00123456u);
                }
                for (const uint32_t slot : {slotRa, slot7, slot8, slot6})
                    std::memset(mem(node(slot)), 0x2A, 0x200);
                w32(node(slot7) + 0x48u, kCgMgr);
                w32(node(slot7) + 0x4Cu, cgs[0]);
                w32(node(slotRa) + 0x80u, kCgMgr);
                w32(node(slotRa) + 0x84u, cgs[1]);
                w32(node(slot8) + 0x48u, kCgMgr);
                w32(node(slot8) + 0x4Cu, cgs[2]);
                w32(node(slot8) + 0x50u, cgs[3]);
                w32(node(slot8) + 0xBCu, round % 2u);
                w32(node(slot8) + 0xC0u, 0u);
                w32(node(slot8) + 0xC8u, 0x3F000000u);
                const auto start = image();
                // the listing: ori 2 for a nonzero register, and with -3 for zero; then C03941 and C03936 with the object
                const uint32_t patched = on != 0u ? (word | 2u) : (word & 0xfffffffdu);
                w32(kSelf + 4u, patched);
                Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void>(kSelf));
                Game_UpdateCgDisplayFromFlags_C03936(gptr<void>(kSelf));
                const auto expected = image();
                restore(start);
                Game_SetFlag2AndRefresh_C03962(gptr<void>(kSelf), on);
                GA2T_CHECK(image() == expected);
                GA2T_CHECK(r32(kSelf + 4u) == patched);
                // C03941's first effect: the RA node's word +0x78 is the flag for the patched word
                GA2T_CHECK(r32(node(slotRa) + 0x78u) == (((patched & 0xBAu) != 0u) ? 0u : 1u));
                // the frame: s0 at 0 and ra at 8 of 0x10 bytes
                GA2T_CHECK(::t115test::get64(t57env::kStack57 - 0x10u) == 0x4b5a690000000010ull);
                GA2T_CHECK(::t115test::get64(t57env::kStack57 - 8u) == 0x00401230ull);
                GA2T_CHECK(::t36test::get(ctx, 29u) == t57env::kStack57);
            }
        note119("runW119Flag2", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119Flag2);

    // ------------------------------------------------------------------------------------------------ C01470
    int runW119Release160()
    {
        const int checks0 = ::ga2test::counters().checks;
        using namespace ::t115test;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00960000u, kHolder = 0x00961000u, kOwner = 0x00962000u, kObject = 0x00963000u, kVt = 0x00964000u;
        for (const bool guest : {true, false})
            for (const uint32_t word : {0u, kObject, 0x00965000u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_2b6640_t119, kHolder);
                put32(kHolder + 4u, kOwner);
                put32(kOwner + 0x28u + 4u, kOwner + 0x200u); // an empty circular list at owner + 0x28 (sentinel at +4)
                put32(kOwner + 0x200u, kOwner + 0x200u);
                put32(kOwner + 0x204u, kOwner + 0x200u);
                put32(kSelf + 0x160u, word);
                put32(kSelf + 0x15cu, 0x11111111u);
                put32(kSelf + 0x164u, 0x22222222u);
                for (const uint32_t object : {kObject, 0x00965000u})
                {
                    put32(object + 0x1cu, kVt);
                    put16(kVt + 8u, static_cast<uint16_t>(-0x18));
                    put32(kVt + 0xcu, stubAddress(2));
                }
                stubs().peekAddress = kSelf + 0x160u;
                (void)invoke<&Game_ReleaseWord160_C01470>(env, guest, kAddr_Game_ReleaseWord160_C01470, gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                if (word == 0u)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(kSelf + 0x160u) == 0u);
                }
                else
                {
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].stub == 2u);
                        GA2T_CHECK(seen[0].a0 == sx(word - 0x18u) && seen[0].a1 == 3u);
                        GA2T_CHECK(seen[0].sp == kStack - 0x10u - 0x20u - kCalloutGap);
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[0]) == word); // the key word of the list removal
                        GA2T_CHECK(seen[0].peek == word); // the word is cleared after the release
                    }
                    GA2T_CHECK(get32(kSelf + 0x160u) == 0u);
                }
                GA2T_CHECK(get32(kSelf + 0x15cu) == 0x11111111u && get32(kSelf + 0x164u) == 0x22222222u);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 8u) == kReturn);
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        note119("runW119Release160", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119Release160);

    // ------------------------------------------------------------------------------------------------ C02218
    int runW119ProbeIfState()
    {
        const int checks0 = ::ga2test::counters().checks;
        (void)checks0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0; // the function is not on these discs
#else
        using namespace ::t115test;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x14u, kOther = 0xAu, kSub = 0x790u;
#else
        constexpr uint32_t kState = 0xAu, kOther = 0x14u, kSub = 0x6B0u;
#endif
        constexpr uint32_t kSelf = 0x00980000u, kList = 0x00981000u, kObject = 0x00982000u, kVt = 0x00983000u, kProbe = 0x00984000u;
        constexpr uint32_t kCalleeFrame = kStack - 0x10u - 0xB0u; // Game_ProbeNearestHit_C02335 (0xB0 bytes on these discs)
        const float p0[3] = {1.0f, 2.0f, 3.0f}, p1[3] = {4.5f, 0.5f, -2.25f};
        for (const bool guest : {true, false})
            for (const uint32_t state : {kState, kState + 1u, kState - 1u, 0u, kOther, kState | 0x80000000u, 0xffffffffu, kState | 0x100u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0x16cu, state);
                // the object list at sub + 8 .. sub + 0xC (one object: count > 0, its vtable at +4 gives the record and matrix calls)
                put32(kSelf + kSub + 8u, kList);
                put32(kSelf + kSub + 0xCu, kList + 4u);
                put32(kList, kObject);
                put32(kObject + 0x8Cu, 1u);
                put32(kObject + 4u, kVt);
                put16(kVt + 0xA8u, static_cast<uint16_t>(0x10));
                put32(kVt + 0xACu, stubAddress(0));
                put16(kVt + 0x78u, static_cast<uint16_t>(-0x20));
                put32(kVt + 0x7Cu, stubAddress(1));
                for (unsigned i = 0; i < 3u; ++i)
                {
                    put32(kProbe + 4u * i, floatBitsOf(p0[i]));
                    put32(kProbe + 0x10u + 4u * i, floatBitsOf(p1[i]));
                }
                for (unsigned i = 0; i < 4u; ++i)
                    put32(kCalleeFrame + 0x20u + 4u * i, 0xDEADBEEFu);
                const uint64_t raw = invoke<&Game_ProbeIfState_C02218>(env, guest, kAddr_Game_ProbeIfState_C02218, uint64_t{kSelf},
                                                                        gptr<void>(kProbe));
                const auto &seen = stubs().seen;
                GA2T_CHECK(raw == 0u); // no object is hit: the callee answers 0 as well
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
                if (state != kState)
                {
                    GA2T_CHECK(seen.empty());
                    for (unsigned i = 0; i < 4u; ++i)
                        GA2T_CHECK(get32(kCalleeFrame + 0x20u + 4u * i) == 0xDEADBEEFu);
                    continue;
                }
                // the callee ran on the sub-object with the probe untouched: it stored the direction of the probe segment on its
                // frame and called the object's vtable slot +0xA8 with (object + 4) + adjustment
                GA2T_CHECK(!seen.empty());
                if (!seen.empty())
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kObject + 4u + 0x10u));
                    GA2T_CHECK(seen[0].sp == kStack - 0x10u - 0xB0u - kCalloutGap);
                }
                GA2T_CHECK(get32(kCalleeFrame + 0x20u) == floatBitsOf(p1[0] - p0[0]));
                GA2T_CHECK(get32(kCalleeFrame + 0x24u) == floatBitsOf(p1[1] - p0[1]));
                GA2T_CHECK(get32(kCalleeFrame + 0x28u) == floatBitsOf(p1[2] - p0[2]));
                GA2T_CHECK(get32(kCalleeFrame + 0x2Cu) == 0x3f800000u);
            }
        note119("runW119ProbeIfState", checks0);
        return counters().failures - before;
#endif
    }
    GA2T_REGISTER(runW119ProbeIfState);
}
GA2_END_DISC_NS
