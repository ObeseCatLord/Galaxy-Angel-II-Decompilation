#include "ga2gen.h"

#include "ga2/abi.h"
#include "test_support.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kObject = 0x00100000u;

        void write32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        uint32_t read32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        uint64_t reg64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }
        void checkReturnBranch(uint32_t entry, uint32_t jrOffset = 0u)
        {
            auto *ctx = ::ga2::g_env.ctx;
            GA2T_CHECK(ctx->branch_pc == entry + jrOffset);
            GA2T_CHECK(!ctx->in_delay_slot);
        }

        void testArithmeticAndPredicates()
        {
            auto &ctx = installContext();
            ctx.pc = kAddr_Unknown_NonzeroXor_C04474;
            GA2T_CHECK(Unknown_NonzeroXor_C04474(0x100000000ull, 0x100000000ull) == 0u);
            checkReturnBranch(kAddr_Unknown_NonzeroXor_C04474, 0x4u);
            ctx.pc = kAddr_Unknown_NonzeroXor_C04474;
            GA2T_CHECK(Unknown_NonzeroXor_C04474(0x100000000ull, 0u) == 1u);
            checkReturnBranch(kAddr_Unknown_NonzeroXor_C04474, 0x4u);

            ctx.pc = kAddr_Unknown_EqualXor_C04476;
            GA2T_CHECK(Unknown_EqualXor_C04476(0, 0x200000000ull, 0x200000000ull) == 2u);
            GA2T_CHECK(reg64(ctx, 5) == 0u);
            checkReturnBranch(kAddr_Unknown_EqualXor_C04476, 0x8u);
            ctx.pc = kAddr_Unknown_EqualXor_C04476;
            GA2T_CHECK(Unknown_EqualXor_C04476(0, 0x100000000ull, 0u) == 0u);
            GA2T_CHECK(reg64(ctx, 5) == 0x100000000ull);
            checkReturnBranch(kAddr_Unknown_EqualXor_C04476, 0x8u);

            write32(kObject + 4u, 0x30u);
            ctx.pc = kAddr_Unknown_XorWordOffset_C04534;
            GA2T_CHECK(Unknown_XorWordOffset_C04534(0x20, gptr<void>(kObject)) == 0);
            GA2T_CHECK(static_cast<int32_t>(reg64(ctx, 4)) == 0);
            checkReturnBranch(kAddr_Unknown_XorWordOffset_C04534, 0xcu);
            write32(kObject + 4u, 0x41u);
            ctx.pc = kAddr_Unknown_XorWordOffset_C04534;
            GA2T_CHECK(Unknown_XorWordOffset_C04534(0x20, gptr<void>(kObject)) == 0x41);
            GA2T_CHECK(static_cast<int32_t>(reg64(ctx, 4)) == 0x71);
            checkReturnBranch(kAddr_Unknown_XorWordOffset_C04534, 0xcu);
        }

        void testGlobalAndMemoryLeaves()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t copySource = 0x207edd40u, copyTarget = 0x002cdc0cu;
            constexpr uint32_t positiveBase = 0x007f8d20u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t copySource = 0x2050b880u, copyTarget = 0x002ea20cu;
            constexpr uint32_t positiveBase = 0x00516860u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t copySource = 0x207ef9c0u, copyTarget = 0x002cf70cu;
            constexpr uint32_t positiveBase = 0x007fa9a0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t copySource = 0x2051a100u, copyTarget = 0x002f830cu;
            constexpr uint32_t positiveBase = 0x005250e0u;
#else
            constexpr uint32_t copySource = 0x2050cd00u, copyTarget = 0x002eb2ccu;
            constexpr uint32_t positiveBase = 0x00517ce0u;
#endif
            write32(copySource, 0x89abcdefu);
            write32(copyTarget, 0xdeadbeefu);
            ctx.pc = kAddr_Unknown_CopyGlobalWord_C04360;
            Unknown_CopyGlobalWord_C04360();
            GA2T_CHECK(read32(copyTarget) == 0x89abcdefu);
            GA2T_CHECK(reg64(ctx, 2) == copySource && reg64(ctx, 3) == 0xffffffff89abcdefull && reg64(ctx, 4) == 0x20000000ull);
            checkReturnBranch(kAddr_Unknown_CopyGlobalWord_C04360, 0x18u);

            write32(positiveBase + 0x3cu, 1u);
            ctx.pc = kAddr_Unknown_GlobalWordPositive_C04590;
            GA2T_CHECK(Unknown_GlobalWordPositive_C04590() == 1u);
            GA2T_CHECK(reg64(ctx, 3) == positiveBase);
            checkReturnBranch(kAddr_Unknown_GlobalWordPositive_C04590, 0xcu);
            write32(positiveBase + 0x3cu, 0xffffffffu);
            ctx.pc = kAddr_Unknown_GlobalWordPositive_C04590;
            GA2T_CHECK(Unknown_GlobalWordPositive_C04590() == 0u);
            checkReturnBranch(kAddr_Unknown_GlobalWordPositive_C04590, 0xcu);

            write32(kObject, 0x87654321u);
            ctx.pc = kAddr_Unknown_LoadWord_C06093;
            GA2T_CHECK(Unknown_LoadWord_C06093(gptr<const int32_t>(kObject)) == static_cast<int32_t>(0x87654321u));
            checkReturnBranch(kAddr_Unknown_LoadWord_C06093);
            ctx.pc = kAddr_Unknown_ClearWord_C06126;
            Unknown_ClearWord_C06126(gptr<void>(kObject));
            GA2T_CHECK(read32(kObject) == 0u);
            checkReturnBranch(kAddr_Unknown_ClearWord_C06126);
        }

#if GA2_DISC_IS(EIGOU_1)
        void testEigou1Leaves()
        {
            auto &ctx = installContext();
            write32(0x002fa17cu, 0x11111111u);
            ctx.pc = kAddr_Unknown_StoreGlobalWord_C05046;
            Unknown_StoreGlobalWord_C05046(0xabcdef01u);
            GA2T_CHECK(read32(0x002fa17cu) == 0xabcdef01u && reg64(ctx, 2) == 0x00300000u);
            checkReturnBranch(kAddr_Unknown_StoreGlobalWord_C05046, 0x4u);

            write32(kObject + 0x268u, 0);
            ctx.pc = kAddr_Unknown_StoreWord268_C06312;
            Unknown_StoreWord268_C06312(gptr<void>(kObject), 0x12345678u);
            GA2T_CHECK(read32(kObject + 0x268u) == 0x12345678u);
            checkReturnBranch(kAddr_Unknown_StoreWord268_C06312);

            write32(kObject + 0x270u, 0);
            ctx.pc = kAddr_Unknown_StoreWord270_C06313;
            Unknown_StoreWord270_C06313(gptr<void>(kObject), 0xfedcba98u);
            GA2T_CHECK(read32(kObject + 0x270u) == 0xfedcba98u);
            checkReturnBranch(kAddr_Unknown_StoreWord270_C06313);

            write32(kObject + 0xba0u, 0x80000001u);
            ctx.pc = kAddr_Unknown_LoadWordBA0_C06456;
            GA2T_CHECK(Unknown_LoadWordBA0_C06456(gptr<const void>(kObject)) == static_cast<int32_t>(0x80000001u));
            checkReturnBranch(kAddr_Unknown_LoadWordBA0_C06456);
        }
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC06518()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t address = 0x002e9f84u;
            constexpr uint64_t lui = 0x002f0000u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t address = 0x002f8074u;
            constexpr uint64_t lui = 0x00300000u;
#else
            constexpr uint32_t address = 0x002eb034u;
            constexpr uint64_t lui = 0x002f0000u;
#endif
            write32(address, 0x11111111u);
            ctx.pc = kAddr_Unknown_StoreGlobalWord_C06518;
            Unknown_StoreGlobalWord_C06518(0xcafef00du);
            GA2T_CHECK(read32(address) == 0xcafef00du && reg64(ctx, 2) == lui);
            checkReturnBranch(kAddr_Unknown_StoreGlobalWord_C06518, 0x4u);
        }
#endif

        void testFloatLeaves()
        {
            auto &ctx = installContext();
            constexpr uint32_t bitsA = 0x80000000u;
            write32(kObject + 0x70u, bitsA);
            ctx.pc = kAddr_Unknown_LoadFloat70_C06652;
            GA2T_CHECK(std::bit_cast<uint32_t>(Unknown_LoadFloat70_C06652(gptr<const void>(kObject))) == bitsA);
            checkReturnBranch(kAddr_Unknown_LoadFloat70_C06652);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t offset = 0xaacu;
#else
            constexpr uint32_t offset = 0x9bcu;
#endif
            write32(kObject + offset, 0x7fc12345u);
            ctx.pc = kAddr_Unknown_LoadFloat_C07282;
            GA2T_CHECK(std::bit_cast<uint32_t>(Unknown_LoadFloat_C07282(gptr<const void>(kObject))) == 0x7fc12345u);
            checkReturnBranch(kAddr_Unknown_LoadFloat_C07282);
#endif
        }

        void testDiscSpecificArithmetic()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            auto &ctx = installContext();
            ctx.pc = kAddr_Unknown_AddA90_C07280;
            GA2T_CHECK(Unknown_AddA90_C07280(0x7fffffff) == static_cast<int32_t>(0x80000a8fu));
            checkReturnBranch(kAddr_Unknown_AddA90_C07280);
#endif
#if GA2_DISC_IS(MUGEN_1)
            auto &ctx = installContext();
            ctx.pc = kAddr_Unknown_Add2C_C07337;
            GA2T_CHECK(Unknown_Add2C_C07337(0x7fffffff) == static_cast<int32_t>(0x8000002bu));
            checkReturnBranch(kAddr_Unknown_Add2C_C07337);
#endif
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC05579()
        {
            auto &ctx = installContext();
            ctx.pc = kAddr_UserTypeInfo_vfn_4_C05579;
            GA2T_CHECK(UserTypeInfo_vfn_4_C05579(0, 0, 0, 0x1234567800000001ull, 0x1234567800000001ull) == 6u);
            GA2T_CHECK(reg64(ctx, 7) == 0u && reg64(ctx, 3) == 1u);
            checkReturnBranch(kAddr_UserTypeInfo_vfn_4_C05579, 0xcu);
            ctx.pc = kAddr_UserTypeInfo_vfn_4_C05579;
            GA2T_CHECK(UserTypeInfo_vfn_4_C05579(0, 0, 0, 0x100000000ull, 0u) == 1u);
            GA2T_CHECK(reg64(ctx, 7) == 0x100000000ull);
            checkReturnBranch(kAddr_UserTypeInfo_vfn_4_C05579, 0xcu);
        }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC04474AndC04476()
        {
            auto &ctx = installContext();
            ctx.pc = kAddr_Unknown_NonzeroXor_C04474;
            GA2T_CHECK(Unknown_NonzeroXor_C04474(0, 0) == 0u);
            GA2T_CHECK(Unknown_NonzeroXor_C04474(0, 0x100000000ull) == 1u);
            checkReturnBranch(kAddr_Unknown_NonzeroXor_C04474, 0x4u);
            ctx.pc = kAddr_Unknown_EqualXor_C04476;
            GA2T_CHECK(Unknown_EqualXor_C04476(0, 4, 5) == 0u);
            checkReturnBranch(kAddr_Unknown_EqualXor_C04476, 0x8u);
        }
#endif
    }

    int runLeaf6()
    {
        installArena();
        int before = counters().failures;
        testArithmeticAndPredicates();
        testGlobalAndMemoryLeaves();
#if GA2_DISC_IS(EIGOU_1)
        testEigou1Leaves();
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testC06518();
#endif
        testFloatLeaves();
        testDiscSpecificArithmetic();
        testC05579();
        testC04474AndC04476();
        return counters().failures - before;
    }
    GA2T_REGISTER(runLeaf6);
} // namespace tests
GA2_END_DISC_NS
