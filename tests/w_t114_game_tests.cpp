// t114: art-free tests of the game native C01151 (vtable calls through ga2::call, stub handlers registered in the test
// function table) (src/game/w_t114_game.cpp). Expected values come from the
// instruction listings: the callee of a vtable entry sees a0 = object + the sign-extended i16 of the entry and runs below the
// original's frame (with the caller's s0.., ra stored in it); the memory effects are written out by hand. The per-disc data
// addresses are checked against the lui / addiu pairs of the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "w_t114_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t114;

    namespace
    {
        constexpr uint32_t L114(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2cca6c_t114 == L114(0x2D, -0x3594) && kData_Ptr_2b68f4_t114 == L114(0x2B, 0x68F4));
        constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x3Cu, kRow = 0x28u;
        
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2cca6c_t114 == L114(0x2F, -0x7044) && kData_Ptr_2b68f4_t114 == L114(0x2D, 0x2DF4));
        constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x3Cu, kRow = 0x28u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2cca6c_t114 == L114(0x2D, -0x1A74) && kData_Ptr_2b68f4_t114 == L114(0x2C, -0x7C0C));
        constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x3Cu, kRow = 0x28u;
        
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2cca6c_t114 == L114(0x2F, 0x7070) && kData_Ptr_2b68f4_t114 == L114(0x2E, 0xE74));
        constexpr uint32_t kIndexOffset = 0x14u, kSlotBase = 0x30u, kBlockOffset = 0x48u, kRow = 0x40u;
#else
        static_assert(kData_Ptr_2cca6c_t114 == L114(0x2F, -0x5F94) && kData_Ptr_2b68f4_t114 == L114(0x2D, 0x3E74));
        constexpr uint32_t kIndexOffset = 0x10u, kSlotBase = 0x2Cu, kBlockOffset = 0x38u, kRow = 0x28u;
#endif
        constexpr uint32_t kStack = 0x01fc0000u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kSaved[4] = {0x1111000000000010ull, 0x2222000000000020ull, 0x3333000000000030ull, 0x4444000000000040ull};

        void seedRegisters(R5900Context &ctx)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            for (unsigned i = 0; i < 4; ++i)
                set(ctx, 16u + i, kSaved[i]);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
        }

        // ------------------------------------------------------------------------------------------- C01151
        constexpr uint32_t kSelf = 0x00900000u, kBlend = 0x00901000u, kBlendTwin = 0x00902000u, kChildA = 0x00910000u,
                           kChildB = 0x00910400u, kVtA = 0x00920000u, kVtB = 0x00920400u, kBlock = 0x00930000u;

        struct RotateCase
        {
            uint32_t flags = 1;
            int32_t selector = 1;
            uint32_t aWord8 = 0, aWordC = 0;
            bool replaceAfterFirst = false; // the first handler puts child B in the slot
            uint32_t bWordC = 0;
        };

        void rotateOnce(const RotateCase &c, bool guestEntry)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            StubScope stubs(scope.runtime);
            const uint32_t adjA1 = 0xFFF0u, adjA2 = 0x0020u, adjB2 = 0xFFF8u; // -0x10, +0x20, -8
            w32(kData_Ptr_2b68f4_t114, kBlend);
            w32(kSelf, c.flags);
            w32(kSelf + kIndexOffset, 1u);
            w32(kSelf + 4u * 1u + 8u, static_cast<uint32_t>(c.selector));
            const uint32_t slot = kSelf + (static_cast<uint32_t>(c.selector) << 2) + kSlotBase;
            w32(slot, kChildA);
            w32(kSelf + kBlockOffset, kBlock);
            w32(kChildA + 8u, c.aWord8);
            w32(kChildA + 0xCu, c.aWordC);
            w32(kChildA + 0x10u, kVtA);
            w16(kVtA + 0x30u, static_cast<uint16_t>(adjA1));
            w32(kVtA + 0x34u, stubAddress(0));
            w16(kVtA + 0x38u, static_cast<uint16_t>(adjA2));
            w32(kVtA + 0x3Cu, stubAddress(1));
            w32(kChildB + 8u, 1u);
            w32(kChildB + 0xCu, c.bWordC);
            w32(kChildB + 0x10u, kVtB);
            w16(kVtB + 0x38u, static_cast<uint16_t>(adjB2));
            w32(kVtB + 0x3Cu, stubAddress(2));
            // the block row (+kRow .. +kRow + 0x14) and the entry pairs of the non-negative selectors
            const uint32_t r0 = 0x11111111u, r1 = 0x22222222u;
            w32(kBlock + kRow, r0);
            w32(kBlock + kRow + 4u, r1);
            w32(kBlock + kRow + 8u, 0xA0A0A0A0u);
            w32(kBlock + kRow + 0xCu, 0xB0B0B0B0u);
            w32(kBlock + kRow + 0x10u, 0xC0C0C0C0u);
            for (uint32_t s = 0; s < 3; ++s)
            {
                w32(kBlock + s * 8u + 0x10u, 0x70000000u + s);
                w32(kBlock + s * 8u + 0x14u, 0x80000000u + s);
            }
            // (the pair of selector 3 would overlap the row on the non-eigou-1 discs; selectors up to 2 are used)
            w32(kBlock + kRow, r0);
            w32(kBlock + kRow + 4u, r1);
            std::memset(mem(kBlend), 0, 0x200);
            std::memset(mem(kBlendTwin), 0, 0x200);
            log().frameBase = kStack - 0x30u;
            if (c.replaceAfterFirst)
                log().hook = [&](unsigned, unsigned index) {
                    if (index == 0)
                        w32(slot, kChildB);
                };
            seedRegisters(ctx);
            // what the blend callee does to the object behind the pointer variable (a native, tested elsewhere): the same call on a twin
            Common_SetBlendDefault(gptr<void>(kBlendTwin), 1, 1);
            if (guestEntry)
            {
                set(ctx, 4u, kSelf);
                ctx.pc = kAddr_Game_RotateSelectedChild_C01151;
                ::ga2::abi::callin<&Game_RotateSelectedChild_C01151, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                Game_RotateSelectedChild_C01151(gptr<void>(kSelf));
            }
            GA2T_CHECK(std::memcmp(mem(kBlend), mem(kBlendTwin), 0x200) == 0);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
            for (unsigned i = 0; i < 4; ++i)
                GA2T_CHECK(get(ctx, 16u + i) == kSaved[i]);

            const uint32_t flags8 = c.flags | 8u;
            if ((flags8 & 0x20u) != 0u)
            {
                GA2T_CHECK(r32(kSelf) == (flags8 & ~0x20u));
                GA2T_CHECK(log().calls.empty());
                GA2T_CHECK(r32(kChildA + 8u) == c.aWord8 && r32(kChildA + 0xCu) == c.aWordC);
                GA2T_CHECK(r32(kBlock + kRow) == r0 && r32(kBlock + kRow + 4u) == r1 && r32(kBlock + kRow + 0x10u) == 0xC0C0C0C0u);
                return;
            }
            GA2T_CHECK(r32(kSelf) == flags8);
            // the calls, in order, as the listing makes them
            struct Want { unsigned stub; uint32_t object; };
            std::vector<Want> want;
            if (c.aWord8 != 1u)
                want.push_back({0u, kChildA + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(adjA1)))});
            const bool second = c.aWord8 != 1u && c.replaceAfterFirst ? c.bWordC != 1u : c.aWordC != 1u;
            if (second)
            {
                if (c.aWord8 != 1u && c.replaceAfterFirst)
                    want.push_back({2u, kChildB + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(adjB2)))});
                else
                    want.push_back({1u, kChildA + adjA2});
            }
            const auto &seen = log().calls;
            GA2T_CHECK(seen.size() == want.size());
            for (size_t i = 0; i < seen.size() && i < want.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == want[i].stub);
                GA2T_CHECK(static_cast<uint32_t>(seen[i].a0) == want[i].object);
                GA2T_CHECK(static_cast<uint32_t>(seen[i].sp) == kStack - 0x40u);
                for (unsigned r = 0; r < 4; ++r)
                    GA2T_CHECK(seen[i].frame[r] == kSaved[r]);
                GA2T_CHECK(seen[i].frame[4] == kReturn);
            }
            // the child's words: 1 once handled (the flag is stored before its call)
            GA2T_CHECK(r32(kChildA + 8u) == 1u);
            if (c.replaceAfterFirst && c.aWord8 != 1u)
            {
                GA2T_CHECK(r32(kChildA + 0xCu) == c.aWordC); // the first child's second word stays: the slot holds child B by then
                GA2T_CHECK(r32(kChildB + 0xCu) == 1u);
            }
            else
                GA2T_CHECK(r32(kChildA + 0xCu) == 1u);
            // the block row
            const uint32_t s = static_cast<uint32_t>(c.selector);
            GA2T_CHECK(r32(kBlock + kRow + 0x10u) == 0u);
            GA2T_CHECK(r32(kBlock + kRow + 8u) == r0 && r32(kBlock + kRow + 0xCu) == r1);
            if (c.selector < 0)
                GA2T_CHECK(r32(kBlock + kRow) == 0xFFFFFFFFu && r32(kBlock + kRow + 4u) == 0u);
            else
                GA2T_CHECK(r32(kBlock + kRow) == 0x70000000u + s && r32(kBlock + kRow + 4u) == 0x80000000u + s);
        }

        void rotateBoth(const RotateCase &c)
        {
            rotateOnce(c, true);
            rotateOnce(c, false);
        }
    }

    int runW114RotateSelectedChild()
    {
        const int before = counters().failures;
        // bit 5 set: only the flags change (bit 3 set, bit 5 cleared)
        for (const uint32_t flags : {0x20u, 0x120u, 0xFFFFFFFFu})
        {
            RotateCase c;
            c.flags = flags;
            rotateBoth(c);
        }
        // both words 0: two calls (second after the first); any selector 0..2
        for (const int32_t selector : {0, 1, 2})
        {
            RotateCase c;
            c.selector = selector;
            rotateBoth(c);
        }
        // word +8 equal to 1 skips the first call, word +0xC equal to 1 the second; values that are not 1 call
        {
            RotateCase c; c.aWord8 = 1; c.aWordC = 0; rotateBoth(c);
            c = RotateCase{}; c.aWord8 = 0; c.aWordC = 1; rotateBoth(c);
            c = RotateCase{}; c.aWord8 = 1; c.aWordC = 1; rotateBoth(c);
            c = RotateCase{}; c.aWord8 = 2; c.aWordC = 0xFFFFFFFFu; c.selector = 2; rotateBoth(c);
            c = RotateCase{}; c.aWord8 = 0x80000001u; c.aWordC = 0x100u; c.selector = 0; rotateBoth(c);
        }
        // negative selectors: the row becomes (-1, 0) for the first pair
        for (const int32_t selector : {-1, -2})
        {
            RotateCase c;
            c.selector = selector;
            rotateBoth(c);
            c.aWord8 = 1; c.aWordC = 1;
            rotateBoth(c);
        }
        // the first handler replaces the slot: the second call goes to the new object, whose word +0xC decides
        {
            RotateCase c; c.replaceAfterFirst = true; c.bWordC = 0; rotateBoth(c);
            c.bWordC = 1; rotateBoth(c);
            c.selector = -1; c.bWordC = 5; rotateBoth(c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114RotateSelectedChild);
}
GA2_END_DISC_NS
