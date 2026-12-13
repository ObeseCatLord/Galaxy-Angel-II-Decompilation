#include "ga2gen.h"

#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObject = 0x00024000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr uint32_t kSentinelA2 = 0x55556666u;
        constexpr uint32_t kSentinelV1 = 0x77778888u;

        uint64_t reg(unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
        }

        void setReg(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(::ga2test::mem(address), &value, sizeof(value));
        }

        void put16(uint32_t address, uint16_t value)
        {
            std::memcpy(::ga2test::mem(address), &value, sizeof(value));
        }

        void beginCall(R5900Context &ctx, uint32_t entry, uint32_t self, uint64_t index)
        {
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.in_delay_slot = false;
            setReg(ctx, 2u, 0x1111222233334444ull);
            setReg(ctx, 3u, kSentinelV1);
            setReg(ctx, 4u, self);
            setReg(ctx, 5u, index);
            setReg(ctx, 6u, kSentinelA2);
            setReg(ctx, 31u, kReturnPc);
        }
    }

    int runRayCallerLeafTests()
    {
        installArena();
        const int before = counters().failures;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        {
            constexpr uint32_t kOther =
#if GA2_DISC_IS(EIGOU_1)
                0x3du;
#else
                0x33u;
#endif
            constexpr uint32_t entry = kAddr_Game_IsWord16COneOrConst;
            R5900Context &ctx = installContext();
            struct Case { uint32_t value; uint32_t expected; uint32_t branchOffset; };
            const Case cases[] = {{1u, 1u, 0x08u}, {kOther, 1u, 0x10u}, {7u, 0u, 0x10u},
                                  {0x80000001u, 0u, 0x10u}};
            for (const Case &item : cases)
            {
                put32(kObject + 0x16cu, item.value);
                beginCall(ctx, entry, kObject, 0u);
                GA2T_CHECK(Game_IsWord16COneOrConst(::ga2::gptr<void>(kObject)) == item.expected);
                const uint64_t loaded = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(item.value)));
                GA2T_CHECK(reg(4u) == loaded);
                GA2T_CHECK(reg(3u) == kOther);
                GA2T_CHECK(reg(2u) == item.expected);
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == entry + item.branchOffset && !ctx.in_delay_slot);
                GA2T_CHECK(reg(31u) == kReturnPc);
            }
        }
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        {
            constexpr uint32_t entry = kAddr_Common_GetRangeEntryWord16;
            constexpr uint32_t range = kObject + 0x90u;
            constexpr uint32_t table = 0x00028000u;
            constexpr uint32_t count = 5u;
            put32(range + 4u, table);
            put32(range + 8u, table + count * 8u);
            for (uint32_t i = 0; i < count; ++i)
                put16(table + i * 8u, static_cast<uint16_t>(0x8000u + i * 0x111u));

            R5900Context &ctx = installContext();
            const struct { int64_t index; uint32_t expected; uint32_t branchOffset; } valid[] = {
                {0, 0x8000u, 0x34u}, {4, 0x8444u, 0x34u}};
            for (const auto &item : valid)
            {
                beginCall(ctx, entry, kObject, static_cast<uint64_t>(item.index));
                GA2T_CHECK(Common_GetRangeEntryWord16(::ga2::gptr<void>(kObject), item.index) == item.expected);
                GA2T_CHECK(reg(4u) == range && reg(6u) == table);
                GA2T_CHECK(reg(3u) == table + static_cast<uint32_t>(item.index) * 8u);
                GA2T_CHECK(reg(2u) == item.expected);
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == entry + item.branchOffset && !ctx.in_delay_slot);
            }

            beginCall(ctx, entry, kObject, 5u);
            GA2T_CHECK(Common_GetRangeEntryWord16(::ga2::gptr<void>(kObject), 5) == 0u);
            GA2T_CHECK(reg(4u) == range && reg(6u) == table && reg(3u) == 5u * 8u);
            GA2T_CHECK(reg(2u) == 0u && ctx.branch_pc == entry + 0x24u && ctx.pc == kReturnPc);

            beginCall(ctx, entry, kObject, static_cast<int64_t>((uint64_t{1} << 32u) | 2u));
            GA2T_CHECK(Common_GetRangeEntryWord16(::ga2::gptr<void>(kObject), static_cast<int64_t>((uint64_t{1} << 32u) | 2u)) == 0u);
            GA2T_CHECK(reg(3u) == 16u && reg(6u) == table && ctx.branch_pc == entry + 0x24u);

            beginCall(ctx, entry, kObject, static_cast<uint64_t>(-1));
            GA2T_CHECK(Common_GetRangeEntryWord16(::ga2::gptr<void>(kObject), -1) == 0u);
            GA2T_CHECK(reg(4u) == range && reg(6u) == kSentinelA2 && reg(3u) == kSentinelV1);
            GA2T_CHECK(reg(2u) == 0u && ctx.pc == kReturnPc && ctx.branch_pc == entry + 0x24u && !ctx.in_delay_slot);

            // A sign-bit-set full-width value takes bltz before touching the range words.
            beginCall(ctx, entry, kObject, 0xffffffff00000002ull);
            GA2T_CHECK(Common_GetRangeEntryWord16(::ga2::gptr<void>(kObject), static_cast<int64_t>(0xffffffff00000002ull)) == 0u);
            GA2T_CHECK(reg(6u) == kSentinelA2 && reg(3u) == kSentinelV1 && ctx.branch_pc == entry + 0x24u);
        }
#endif
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runRayCallerLeafTests);
} // namespace tests
GA2_END_DISC_NS
