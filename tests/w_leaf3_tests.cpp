// Independent synthetic-memory coverage for the milestone leaf slice.
#include "ga2gen.h"

#include "test_support.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::ga2test;
        using ::ga2::gptr;
        constexpr uint32_t selfAddr = 0xc10000u;
        constexpr uint32_t otherAddr = 0xc12000u;

        uint32_t readWord(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint32_t globalAddress()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002e8fbcu;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x002ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002f7070u;
#else
            return 0x002ea06cu;
#endif
        }

        void checkSimpleLeaves()
        {
            const gptr<void> self(selfAddr);
            std::memset(mem(selfAddr), 0xa5, 0x400);
            Game_StoreFiveFields_C02944(self, 0x89abcdefu, std::bit_cast<float>(0x7fc12345u),
                                         std::bit_cast<float>(0x80000000u), std::bit_cast<float>(0x3f812345u));
            GA2T_CHECK(readWord(selfAddr + 0x160) == 0x89abcdefu);
            GA2T_CHECK(readWord(selfAddr + 0x170) == 0x7fc12345u);
            GA2T_CHECK(readWord(selfAddr + 0x174) == 0x80000000u);
            GA2T_CHECK(readWord(selfAddr + 0x178) == 0x3f812345u);

            writeWord(selfAddr + 0x1c, otherAddr);
            for (uint32_t bits : {0u, 1u, 2u, 3u, 4u, 0xffffffffu})
            {
                writeWord(otherAddr, bits);
                GA2T_CHECK(AdvMode_CMatEffect_vfn_5(self) == ((bits & 3u) != 0u ? 1u : 0u));
            }

            for (int32_t index : {0, 1, -1, 0x12345678})
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t tail = 0x500u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t tail = 0x4d8u;
#else
                constexpr uint32_t tail = 0x4d4u;
#endif
                const uint32_t expected = selfAddr + (static_cast<uint32_t>(index) << 6) + static_cast<uint32_t>(index) + tail;
                GA2T_CHECK(Game_Addr65Stride_C03625(self, index).addr == expected);
            }

            Game_InitFourWordFloatRecord_C04182(self, 0x12345678u, std::bit_cast<float>(0x7fc0ab12u));
            GA2T_CHECK(readWord(selfAddr) == 0 && readWord(selfAddr + 4) == 0x12345678u);
            GA2T_CHECK(readWord(selfAddr + 8) == 0 && readWord(selfAddr + 0xc) == 0x7fc0ab12u);

            writeWord(selfAddr + 8, 0x100u);
            writeWord(selfAddr + 12, 0x10cu);
            GA2T_CHECK(Game_CountWordsBetweenOffsets_C02351(self) == 3);
            writeWord(selfAddr + 8, 0xffffffffu);
            writeWord(selfAddr + 12, 0u);
            GA2T_CHECK(Game_CountWordsBetweenOffsets_C02351(self) == 0);
            writeWord(selfAddr + 8, 0x10cu);
            writeWord(selfAddr + 12, 0x100u);
            GA2T_CHECK(Game_CountWordsBetweenOffsets_C02351(self) == -3);

            for (uint32_t condition : {0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu})
            {
                writeWord(selfAddr, 0xdeadbeefu);
                writeWord(selfAddr + 4, condition);
                GA2T_CHECK(Game_GetFlagBit0UnlessWordNegative_C04184(self) == 1u);
                writeWord(selfAddr, 0xdeadbeeeu);
                if (static_cast<int32_t>(condition) >= 0)
                    GA2T_CHECK(Game_GetFlagBit0UnlessWordNegative_C04184(self) == 0u);
            }

            writeWord(selfAddr + 0x160, 0x7f812345u);
            writeWord(selfAddr + 0x164, 0x80000000u);
            writeWord(selfAddr + 0x170, 0xffc54321u);
            Game_CopyFloatWords_C02716(self);
            GA2T_CHECK(readWord(selfAddr + 0x178) == 0x7f812345u);
            GA2T_CHECK(readWord(selfAddr + 0x17c) == 0x80000000u);
            GA2T_CHECK(readWord(selfAddr + 0x180) == 0xffc54321u);
        }

        void checkConditionalLeaves()
        {
            const gptr<void> self(selfAddr);
            writeWord(selfAddr + 0x1c, 7u);
            writeWord(selfAddr + 0x14, 0xfeedfaceu);
            CConfigWin1_vfn_3(self, 7);
            GA2T_CHECK(readWord(selfAddr + 0x1c) == 7u && readWord(selfAddr + 0x14) == 0xfeedfaceu);
            CConfigWin1_vfn_3(self, -1);
            GA2T_CHECK(readWord(selfAddr + 0x1c) == 0xffffffffu && readWord(selfAddr + 0x14) == 0u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t off = 0x6258u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off = 0x5144u;
#else
            constexpr uint32_t off = 0x6254u;
#endif
            const uint32_t address = 0x10000u + selfAddr - off;
            writeWord(address, 0u);
            GA2T_CHECK(Game_GetWordAtOffsetOrMinusOne_C01547(self) == -1);
            writeWord(address, 0x80000000u);
            GA2T_CHECK(Game_GetWordAtOffsetOrMinusOne_C01547(self) == INT32_MIN);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            writeWord(selfAddr + 8, otherAddr);
            writeWord(otherAddr + 4, otherAddr + 0x100u);
            writeWord(otherAddr + 0x100u + 0xa8u, 0x87654321u);
            GA2T_CHECK(static_cast<uint32_t>(Game_GetIndexedWordA8_C02354(self, 1)) == 0x87654321u);
#endif

#if GA2_DISC_IS(EIGOU_1)
            writeWord(0x002f7070u, otherAddr);
            writeWord(otherAddr + 0xd84u, 0xabcdef01u);
            GA2T_CHECK(Game_SetGlobalWordD84_C02892() == 0u);
            GA2T_CHECK(readWord(otherAddr + 0xd84u) == 1u);
#endif

#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t modeOff = 0x160u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t modeOff = 0x160u;
#else
            constexpr uint32_t modeOff = 0x164u;
#endif
            writeWord(globalAddress(), otherAddr);
            writeWord(otherAddr + modeOff, 0xabcdef01u);
            GA2T_CHECK(Game_SetGlobalModeWord_C02904() == 0u);
            GA2T_CHECK(readWord(otherAddr + modeOff) == 2u);

            writeWord(selfAddr + 0x94, 0u);
            GA2T_CHECK(Game_SetWord94IfZero_C02324(self, 0x1234u) == 1u);
            GA2T_CHECK(readWord(selfAddr + 0x94) == 0x1234u);
            GA2T_CHECK(Game_SetWord94IfZero_C02324(self, 0x5678u) == 0u);
            GA2T_CHECK(readWord(selfAddr + 0x94) == 0x1234u);

            writeWord(selfAddr + 0xf4, 0xfeedc0deu);
            writeWord(otherAddr, 0xaaaaaaaa);
            GA2T_CHECK(Game_CopyWordIfFlagClear_C03836(self, 0, 0, 1, 0, gptr<void>(otherAddr)) == 4u);
            GA2T_CHECK(readWord(otherAddr) == 0xaaaaaaaau);
#if GA2_DISC_IS(EIGOU_1)
            writeWord(selfAddr + 0x118, 0x12344321u);
#else
            writeWord(selfAddr + 0xf4, 0x12344321u);
#endif
            GA2T_CHECK(Game_CopyWordIfFlagClear_C03836(self, 0, 0, 0, 0, gptr<void>(otherAddr)) == 0u);
            GA2T_CHECK(readWord(otherAddr) == 0x12344321u);

            writeWord(selfAddr, 0xdeadbeefu);
            writeWord(selfAddr + 4, 0x80000000u);
            GA2T_CHECK(Game_GetFlagBit0UnlessWordNegative_C04184(self) == 1u);
            writeWord(selfAddr + 4, 0u);
            GA2T_CHECK(Game_GetFlagBit0UnlessWordNegative_C04184(self) == 1u);
            writeWord(selfAddr, 0x12345678u);
            GA2T_CHECK(Game_GetFlagBit0UnlessWordNegative_C04184(self) == 0u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x002e8fbcu;
#else
            constexpr uint32_t global = 0x002ea06cu;
#endif
            writeWord(global, otherAddr);
            writeWord(otherAddr + 0xa8cu, 0xfaceb00cu);
            GA2T_CHECK(Game_SetGlobalWordA8C_C07312() == 0u);
            GA2T_CHECK(readWord(otherAddr + 0xa8cu) == 1u);
#endif
        }

        void checkGuestState()
        {
            auto &ctx = installContext();
            constexpr uint32_t ra = 0x12345678u;
            constexpr uint32_t initialBranch = 0x1fffc0u;
            const gptr<void> self(selfAddr);
            ctx.r[31] = _mm_set_epi64x(0, ra);

            auto enter = [&](uint32_t entry)
            {
                ctx.pc = entry;
                ctx.branch_pc = initialBranch;
                ctx.in_delay_slot = false;
            };
            auto returned = [&](uint32_t branchPc)
            {
                GA2T_CHECK(ctx.pc == ra);
                GA2T_CHECK(ctx.branch_pc == branchPc);
                GA2T_CHECK(!ctx.in_delay_slot);
            };

            enter(kAddr_Game_StoreFiveFields_C02944);
            Game_StoreFiveFields_C02944(self, 7u, 1.0f, 2.0f, 3.0f);
            returned(kAddr_Game_StoreFiveFields_C02944 + 0x0cu);

            writeWord(selfAddr + 0x1c, otherAddr);
            writeWord(otherAddr, 3u);
            enter(kAddr_AdvMode_CMatEffect_vfn_5);
            GA2T_CHECK(AdvMode_CMatEffect_vfn_5(self) == 1u);
            returned(kAddr_AdvMode_CMatEffect_vfn_5 + 0x0cu);

            enter(kAddr_Game_Addr65Stride_C03625);
            (void)Game_Addr65Stride_C03625(self, 2);
            returned(kAddr_Game_Addr65Stride_C03625 + 0x0cu);

            enter(kAddr_Game_InitFourWordFloatRecord_C04182);
            Game_InitFourWordFloatRecord_C04182(self, 4u, 5.0f);
            returned(kAddr_Game_InitFourWordFloatRecord_C04182 + 0x0cu);

            // The stock BEQ is no-delay: preserve branch_pc. Compare the full
            // live a1 lane, but the store consumes only its low word.
            writeWord(selfAddr + 0x1c, 3u);
            writeWord(selfAddr + 0x14, 9u);
            ::ga2::abi::setScalarReg(ctx.r[5], 3u);
            enter(kAddr_CConfigWin1_vfn_3);
            CConfigWin1_vfn_3(self, 3);
            returned(initialBranch);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[2])) == 3u);
            GA2T_CHECK(readWord(selfAddr + 0x14) == 9u);

            writeWord(selfAddr + 0x1c, 1u);
            writeWord(selfAddr + 0x14, 9u);
            ::ga2::abi::setScalarReg(ctx.r[5], 0x100000001ull);
            enter(kAddr_CConfigWin1_vfn_3);
            CConfigWin1_vfn_3(self, 1);
            returned(initialBranch);
            GA2T_CHECK(readWord(selfAddr + 0x1c) == 1u);
            GA2T_CHECK(readWord(selfAddr + 0x14) == 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t selectedOffset = 0x6258u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t selectedOffset = 0x5144u;
#else
            constexpr uint32_t selectedOffset = 0x6254u;
#endif
            writeWord(0x10000u + selfAddr - selectedOffset, 5u);
            enter(kAddr_Game_GetWordAtOffsetOrMinusOne_C01547);
            (void)Game_GetWordAtOffsetOrMinusOne_C01547(self);
            returned(kAddr_Game_GetWordAtOffsetOrMinusOne_C01547 + 0x10u);
#endif

            writeWord(selfAddr + 8, 0x100u);
            writeWord(selfAddr + 12, 0x10cu);
            enter(kAddr_Game_CountWordsBetweenOffsets_C02351);
            (void)Game_CountWordsBetweenOffsets_C02351(self);
            returned(kAddr_Game_CountWordsBetweenOffsets_C02351 + 0x10u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            writeWord(selfAddr + 8, otherAddr);
            writeWord(otherAddr + 4, otherAddr + 0x100u);
            writeWord(otherAddr + 0x100u + 0xa8u, 0x76543210u);
            enter(kAddr_Game_GetIndexedWordA8_C02354);
            (void)Game_GetIndexedWordA8_C02354(self, 1);
            returned(kAddr_Game_GetIndexedWordA8_C02354 + 0x10u);
#endif

#if GA2_DISC_IS(EIGOU_1)
            writeWord(0x002f7070u, otherAddr);
            enter(kAddr_Game_SetGlobalWordD84_C02892);
            (void)Game_SetGlobalWordD84_C02892();
            returned(kAddr_Game_SetGlobalWordD84_C02892 + 0x10u);
#endif

            writeWord(globalAddress(), otherAddr);
            enter(kAddr_Game_SetGlobalModeWord_C02904);
            (void)Game_SetGlobalModeWord_C02904();
            returned(kAddr_Game_SetGlobalModeWord_C02904 + 0x10u);

            writeWord(selfAddr + 0xf4, 0xfeedc0deu);
            enter(kAddr_Game_CopyWordIfFlagClear_C03836);
            GA2T_CHECK(Game_CopyWordIfFlagClear_C03836(self, 0, 0, 1, 0, gptr<void>(otherAddr)) == 4u);
            returned(kAddr_Game_CopyWordIfFlagClear_C03836);
#if GA2_DISC_IS(EIGOU_1)
            writeWord(selfAddr + 0x118, 0x12344321u);
#else
            writeWord(selfAddr + 0xf4, 0x12344321u);
#endif
            enter(kAddr_Game_CopyWordIfFlagClear_C03836);
            GA2T_CHECK(Game_CopyWordIfFlagClear_C03836(self, 0, 0, 0, 0, gptr<void>(otherAddr)) == 0u);
            returned(kAddr_Game_CopyWordIfFlagClear_C03836);

            writeWord(selfAddr, 1u);
            writeWord(selfAddr + 4, 0xffffffffu);
            enter(kAddr_Game_GetFlagBit0UnlessWordNegative_C04184);
            (void)Game_GetFlagBit0UnlessWordNegative_C04184(self);
            returned(kAddr_Game_GetFlagBit0UnlessWordNegative_C04184 + 4u);
            writeWord(selfAddr + 4, 0u);
            enter(kAddr_Game_GetFlagBit0UnlessWordNegative_C04184);
            (void)Game_GetFlagBit0UnlessWordNegative_C04184(self);
            returned(kAddr_Game_GetFlagBit0UnlessWordNegative_C04184 + 4u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t flagGlobal = 0x002e8fbcu;
#else
            constexpr uint32_t flagGlobal = 0x002ea06cu;
#endif
            writeWord(flagGlobal, otherAddr);
            enter(kAddr_Game_SetGlobalWordA8C_C07312);
            (void)Game_SetGlobalWordA8C_C07312();
            returned(kAddr_Game_SetGlobalWordA8C_C07312 + 0x10u);
#endif

            writeWord(selfAddr + 0x94, 0u);
            enter(kAddr_Game_SetWord94IfZero_C02324);
            (void)Game_SetWord94IfZero_C02324(self, 5u);
            returned(kAddr_Game_SetWord94IfZero_C02324 + 8u);
            writeWord(selfAddr + 0x94, 7u);
            enter(kAddr_Game_SetWord94IfZero_C02324);
            (void)Game_SetWord94IfZero_C02324(self, 5u);
            returned(kAddr_Game_SetWord94IfZero_C02324 + 8u);

            enter(kAddr_Game_CopyFloatWords_C02716);
            Game_CopyFloatWords_C02716(self);
            returned(kAddr_Game_CopyFloatWords_C02716 + 0x14u);
        }
    }

    int runWLeaf3Tests()
    {
        installArena();
        auto *saved = ::ga2::g_env.ctx;
        ::ga2::g_env.ctx = nullptr;
        checkSimpleLeaves();
        checkConditionalLeaves();
        ::ga2::g_env.ctx = saved;
        checkGuestState();
        ::ga2::g_env.ctx = saved;
        return 0;
    }
    GA2T_REGISTER(runWLeaf3Tests);
}
GA2_END_DISC_NS
