#include "ga2gen.h"
#include "test_support.h"
#include "ga2/abi.h"
#include "ga2/data_addr_wave_t3.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kBase = 0x00900000u, kAux = 0x00910000u, kDst = 0x00920000u;
        constexpr uint32_t kSp = 0x001fc000u, kRa = 0x001fffc0u;
        uint64_t reg(const R5900Context &c, unsigned n) { return uint64_t(_mm_cvtsi128_si64(c.r[n])); }
        void set(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
        uint32_t read32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void write32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        R5900Context &enter(uint32_t pc)
        {
            auto &c = installContext(); c = R5900Context{}; c.pc = pc; c.branch_pc = 0x12345678u;
            set(c, 29, kSp); set(c, 31, kRa); set(c, 16, 0x8877665544332211ull);
            return c;
        }

        void testC02835()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installArena();
            for (uint32_t state : {2u, 0u})
            {
                auto &c = enter(kAddr_Game_ClearSlotNonTwoState_C02835);
                set(c, 4, kBase); write32(kBase, kAux); write32(kAux + 0xcu, state);
                Game_ClearSlotNonTwoState_C02835();
                GA2T_CHECK(read32(kAux + 0xcu) == (state == 2u ? 2u : 0u));
                GA2T_CHECK(reg(c, 2) == state && reg(c, 3) == 2u && uint32_t(reg(c, 4)) == kAux);
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && uint32_t(reg(c, 31)) == kRa);
                GA2T_CHECK(c.branch_pc == kAddr_Game_ClearSlotNonTwoState_C02835 + 0x14u);
            }
#endif
        }

        void testC02937()
        {
#if GA2_DISC_IS(EIGOU_1)
            installArena();
            auto &c = enter(kAddr_Game_StoreIndexedByteAtGameA40_C02937);
            set(c, 4, kBase); write32(kBase, kAux); write32(kAux + 8u, kDst + 0x100u);
            write32(kDst + 0x100u, 0xfff90000u);
            write32(kData_GamePtr_2cca6c, kDst + 0x500u); write32(kDst + 0x500u + 0xa40u, 0x12345678u);
            GA2T_CHECK(Game_StoreIndexedByteAtGameA40_C02937(gptr<void>(kBase)) == 0u);
            GA2T_CHECK(read32(kDst + 0x500u + 0xa40u) == 0xfffffff9u);
            GA2T_CHECK(reg(c, 2) == 0u && uint32_t(reg(c, 3)) == 0x002f0000u);
            GA2T_CHECK(uint32_t(reg(c, 4)) == kDst + 0x500u && uint32_t(reg(c, 29)) == kSp);
            GA2T_CHECK(c.branch_pc == kAddr_Game_StoreIndexedByteAtGameA40_C02937 + 0x24u);
#endif
        }

        void testC02928()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t stateOff = 0x4f0u;
#else
            constexpr uint32_t stateOff = 0x450u;
#endif
            write32(kData_GamePtr_2cca6c, kDst + 0x500u);
            for (uint32_t state : {4u, 5u})
            {
                auto &c = enter(kAddr_Game_ClearStreamWord10AtStateFive_C02928);
                set(c, 4, kBase); write32(kBase, kAux); write32(kAux + 0x10u, 0xdeadbeefu);
                write32(kDst + 0x500u + stateOff, state);
                GA2T_CHECK(Game_ClearStreamWord10AtStateFive_C02928(gptr<uint32_t>(kBase)) == (state == 5u ? 1u : 0u));
                GA2T_CHECK(read32(kAux + 0x10u) == (state == 5u ? 0u : 0xdeadbeefu));
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && uint32_t(reg(c, 31)) == kRa);
                GA2T_CHECK(c.branch_pc == kAddr_Game_ClearStreamWord10AtStateFive_C02928 + 0x30u);
            }
#endif
        }

        void testC02935()
        {
#if GA2_DISC_IS(EIGOU_1)
            installArena();
            auto &c = enter(kAddr_Game_OrTableWordAtE0_C02935);
            set(c, 4, kBase); set(c, 5, kDst + 0x800u);
            write32(kBase, kAux); write32(kAux + 8u, kDst + 0x300u);
            write32(kDst + 0x304u, 0x01020408u); write32(kDst + 0x8e0u, 0x80010010u);
            GA2T_CHECK(Game_OrTableWordAtE0_C02935(gptr<uint32_t>(kBase), gptr<void>(kDst + 0x800u)) == 0u);
            GA2T_CHECK(read32(kDst + 0x8e0u) == 0x81030418u);
            GA2T_CHECK(reg(c, 2) == 0u && reg(c, 3) == 0xffffffff81030418ull);
            GA2T_CHECK(reg(c, 16) == 0x8877665544332211ull && uint32_t(reg(c, 29)) == kSp);
            GA2T_CHECK(c.branch_pc == kAddr_Game_OrTableWordAtE0_C02935 + 0x34u);
#endif
        }

        void testIndexedSlots()
        {
            installArena();
            write32(kBase, kAux); write32(kAux + 8u, kDst + 0x100u);
            write32(kDst + 0x100u, 0x00fe0000u); // signed byte -2 at +2
            for (uint32_t j = 0; j < 16u; ++j) write32(kDst + 0x50u + j * 4u, 0xa5000000u + j);
            auto &clear = enter(kAddr_Game_ClearIndexedByteSlot_C02908);
            set(clear, 4, kBase); set(clear, 5, kDst);
            GA2T_CHECK(Game_ClearIndexedByteSlot_C02908(gptr<void>(kBase), gptr<void>(kDst)) == 0u);
            GA2T_CHECK(read32(kDst + 0x68u) == 0u && uint32_t(reg(clear, 3)) == kDst - 8u);
            GA2T_CHECK(reg(clear, 2) == 0u && reg(clear, 16) == 0x8877665544332211ull);
            GA2T_CHECK(clear.branch_pc == kAddr_Game_ClearIndexedByteSlot_C02908 + 0x30u);

            installArena();
            write32(kBase, kAux); write32(kAux + 8u, kDst + 0x100u); write32(kDst + 0x100u, 0x00fe0000u);
            for (uint32_t j = 0; j < 16u; ++j) write32(kDst + 0x50u + j * 4u, 0xa5000000u + j);
            auto &setSlot = enter(kAddr_Game_SetIndexedByteSlot_C02907);
            set(setSlot, 4, kBase); set(setSlot, 5, kDst);
            GA2T_CHECK(Game_SetIndexedByteSlot_C02907(gptr<void>(kBase), gptr<void>(kDst)) == 0u);
            GA2T_CHECK(read32(kDst + 0x68u) == 1u && uint32_t(reg(setSlot, 3)) == kDst - 8u);
            GA2T_CHECK(reg(setSlot, 2) == 0u && reg(setSlot, 4) == 1u);
            GA2T_CHECK(reg(setSlot, 16) == 0x8877665544332211ull);
            GA2T_CHECK(setSlot.branch_pc == kAddr_Game_SetIndexedByteSlot_C02907 + 0x34u);
        }

        void testC02862()
        {
            installArena();
            auto &c = enter(kAddr_Game_StoreIndexedBytePredicate_C02862);
            set(c, 4, kBase); write32(kBase, kAux); write32(kAux + 8u, kDst + 0x100u);
            write32(kDst + 0x100u, 0x00ff0000u);
            write32(kData_GamePtr_2cca6c, kDst + 0x500u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t out = 0x5f0u, expect = 1u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t out = 0x764u, expect = 0u;
#else
            constexpr uint32_t out = 0x6a0u, expect = 1u;
#endif
            GA2T_CHECK(Game_StoreIndexedBytePredicate_C02862(gptr<void>(kBase)) == 0u);
            GA2T_CHECK(read32(kDst + 0x500u + out) == expect);
            GA2T_CHECK(reg(c, 2) == 0u && uint32_t(reg(c, 3)) == expect);
            GA2T_CHECK(reg(c, 16) == 0x8877665544332211ull && uint32_t(reg(c, 29)) == kSp);
            GA2T_CHECK(c.branch_pc == kAddr_Game_StoreIndexedBytePredicate_C02862 + 0x34u);
        }
    }

    int runCallI5()
    {
        const int before = counters().failures;
        testC02835(); testC02937(); testC02928(); testC02935(); testIndexedSlots(); testC02862();
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallI5);
}
GA2_END_DISC_NS
