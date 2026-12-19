// t117: art-free test of C04060 (Game_SetBit0AndNotifyMgr_C04060, src/game/w_t117_misc.cpp). The singleton path runs the allocator on a
// freshly seeded heap and is compared byte for byte with the listing's calls in the listing's order (C00059 of the disc's size,
// Game_InitObject2D6308, the pointer word, Game_SetFlag8AndRefresh_C03964); the decisions (bit 0 against the whole register,
// set or clear, create or reuse) are written out here. The per-disc numbers are the listings' lui / addiu constants.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t117.h"
#include "w_t104_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    namespace
    {
        constexpr uint32_t L117(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_RmbInfoWinMgr_C04060 == L117(0x2D, 0x4810));
        constexpr uint64_t kMgrSize = 0x84u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_RmbInfoWinMgr_C04060 == L117(0x2F, 0xE64));
        constexpr uint64_t kMgrSize = 0x88u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_RmbInfoWinMgr_C04060 == L117(0x2D, 0x6310));
        constexpr uint64_t kMgrSize = 0x84u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_RmbInfoWinMgr_C04060 == L117(0x30, -0x100C));
        constexpr uint64_t kMgrSize = 0x88u;
#else
        static_assert(kData_Ptr_RmbInfoWinMgr_C04060 == L117(0x2F, 0x1F24));
        constexpr uint64_t kMgrSize = 0x88u;
#endif
        std::vector<uint8_t> imageWithPointer()
        {
            std::vector<uint8_t> out = image();
            out.insert(out.end(), mem(kData_Ptr_RmbInfoWinMgr_C04060), mem(kData_Ptr_RmbInfoWinMgr_C04060) + 4u);
            return out;
        }
        void restoreWithPointer(const std::vector<uint8_t> &saved)
        {
            restore(saved);
            std::memcpy(mem(kData_Ptr_RmbInfoWinMgr_C04060), saved.data() + saved.size() - 4u, 4u);
        }
        inline uint64_t get64(uint32_t a)
        {
            uint64_t v;
            std::memcpy(&v, mem(a), 8);
            return v;
        }
        constexpr uint32_t kObject = kOwner; // the object whose word +0x48 is changed; kSelf is the pre-existing singleton
    }

    int runW117SetBit0AndNotify()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        Env104 e;
        const uint64_t ons[] = {0u, 1u, 2u, 0x100000000ull, 0x100000001ull, 0xffffffffffffffffull, 0x80000000ull, 0x8000000000000000ull};
        const uint32_t words[] = {0u, 1u, 0xfffffffeu, 0xffffffffu, 0x80000000u, 0x80000001u, 0x12345678u};
        for (const bool existing : {false, true})
        {
            for (const uint32_t word : words)
            {
                for (const uint64_t on : ons)
                {
                    e.reset();
                    buildTable();
                    presetHandleTable();
                    presetInterfaceMgr();
                    w32(kSelf + 4u, 0x5a5a5a5au);
                    w32(kSelf + 0x24u, handleOf(3));
                    w32(kMgr + 0x1Cu, handleOf(7));
                    std::memset(mem(node(3)), 0x2E, 0x200);
                    std::memset(mem(node(7)), 0x6D, 0x200);
                    w32(kObject + 0x48u, word);
                    w32(kObject + 0x4Cu, 0xc0ffee00u);
                    put32(kData_Ptr_RmbInfoWinMgr_C04060, existing ? kSelf : 0u);
                    const auto start = imageWithPointer();
                    // the listing: nothing when bit 0 of the word equals the whole register `on`; else ori 1 / and ~1, then the
                    // singleton (created first when the variable is 0) gets C03964(singleton, on)
                    const uint64_t bit0 = word & 1u;
                    if (bit0 != on)
                    {
                        w32(kObject + 0x48u, on != 0u ? (word | 1u) : (word & 0xfffffffeu));
                        uint32_t object = existing ? kSelf : 0u;
                        if (!existing)
                        {
                            const gptr<void> block = C00059(kMgrSize);
                            Game_InitObject2D6308(block);
                            put32(kData_Ptr_RmbInfoWinMgr_C04060, block.addr);
                            object = block.addr;
                        }
                        Game_SetFlag8AndRefresh_C03964(gptr<void>(object), on);
                    }
                    const auto expected = imageWithPointer();
                    for (const bool guest : {false, true})
                    {
                        restoreWithPointer(start);
                        constexpr uint64_t kMark = 0x4b5a690000000000ull;
                        constexpr uint32_t kRa = 0x12345678u;
                        R5900Context &ctx = e.env.ctx;
                        for (unsigned r = 16u; r <= 18u; ++r)
                            set(ctx, r, kMark + r);
                        set(ctx, 4u, kObject);
                        set(ctx, 5u, on);
                        set(ctx, 29u, t57env::kStack57);
                        set(ctx, 31u, kRa);
                        if (guest)
                        {
                            ctx.pc = kAddr_Game_SetBit0AndNotifyMgr_C04060;
                            ::ga2::abi::callin<&Game_SetBit0AndNotifyMgr_C04060, 0u>(::ga2::g_arena, &ctx, &e.env.scope.runtime);
                            GA2T_CHECK(ctx.pc == kRa);
                        }
                        else
                        {
                            Game_SetBit0AndNotifyMgr_C04060(gptr<void>(kObject), on);
                        }
                        GA2T_CHECK(imageWithPointer() == expected);
                        // the 0x20 byte frame: s0, s1, s2, ra at +0, +8, +0x10, +0x18 (the caller's values)
                        const uint32_t sp = t57env::kStack57 - 0x20u;
                        GA2T_CHECK(get64(sp) == kMark + 16u && get64(sp + 8u) == kMark + 17u && get64(sp + 0x10u) == kMark + 18u);
                        GA2T_CHECK(get64(sp + 0x18u) == kRa);
                        GA2T_CHECK(get(ctx, 29u) == t57env::kStack57 && get(ctx, 16u) == kMark + 16u && get(ctx, 17u) == kMark + 17u &&
                                   get(ctx, 18u) == kMark + 18u);
                    }
                    if (bit0 == on)
                        GA2T_CHECK(expected == start);
                    else
                        GA2T_CHECK(get32(kObject + 0x48u) == (on != 0u ? (word | 1u) : (word & 0xfffffffeu)));
                    GA2T_CHECK(get32(kObject + 0x4Cu) == 0xc0ffee00u);
                    if (bit0 != on && !existing)
                        GA2T_CHECK(get32(kData_Ptr_RmbInfoWinMgr_C04060) != 0u);
                }
            }
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117SetBit0AndNotify);
}
GA2_END_DISC_NS
