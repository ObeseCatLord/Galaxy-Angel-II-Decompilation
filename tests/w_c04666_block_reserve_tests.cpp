#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::at;
        constexpr uint32_t kTable = kData_BlockTable_7f96e8;
        constexpr uint32_t kObject = 0x10000u;
        constexpr uint32_t kStack = 0x1f000u;
        constexpr uint32_t kReturn = 0x100200u;
        constexpr uint64_t kSavedRa = 0x7654321000100200ull;
        constexpr std::array<uint64_t, 3> kSaved{0xabcdef0123456789ull, 0x1111222233334444ull,
                                                  0x9999aaaabbbbccccull};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        struct CallSample
        {
            uint32_t pc;
            uint32_t branch;
            int16_t cursor;
            uint64_t start;
            uint64_t argument;
        };

        std::vector<CallSample> calls;

        bool observeCall(PS2Runtime &, R5900Context *ctx)
        {
            if (ctx->pc == kAddr_Axl_ReleaseBlockRange || ctx->pc == kAddr_Axl_SetBlockRangeFields)
                calls.push_back({ctx->pc, ctx->branch_pc, at<int16_t>(kTable + 0x200cu), low(*ctx, 4), low(*ctx, 5)});
            return true;
        }
    }

    int runC04666BlockReserve()
    {
        using namespace ::ga2test;
        struct Case
        {
            int16_t lower;
            int16_t upper;
            int16_t current;
            uint16_t length;
            int16_t expectedStart;
            int16_t expectedNext;
        };
        constexpr std::array cases{
            Case{2, 8, 5, 3, 5, 2},       // equality fits and advances to the lower bound
            Case{2, 12, 10, 3, 2, 5},     // wrap to the lower bound
            Case{-2, 12, 10, 3, -2, 1},   // signed alternate and zero-extended length
            Case{8, 12, 10, 5, -1, 10},   // exhaustion
            Case{2, 12, 10, 65520, -1, 10}, // unsigned length cannot fit either range
        };
        const int before = counters().failures;
        for (const auto &test : cases)
        {
            installArena();
            at<int16_t>(kTable + 0x2008u) = test.lower;
            at<int16_t>(kTable + 0x200au) = test.upper;
            at<int16_t>(kTable + 0x200cu) = test.current;
            at<uint32_t>(kObject) = 0x80001000u;
            at<uint16_t>(kObject + 0x10u) = 0xace1u;
            at<uint16_t>(kObject + 0x12u) = test.length;
            auto &ctx = installContext();
            ctx.pc = kAddr_Axl_ReserveBlockTableRange;
            ::ga2::abi::setScalarReg(ctx.r[4], kObject);
            for (unsigned i = 0; i < kSaved.size(); ++i)
                ctx.r[16 + i] = _mm_set_epi64x(0x123456789abcdef0ll, static_cast<int64_t>(kSaved[i]));
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kSavedRa);
            PS2Runtime runtime;
            runtime.eeScheduler().requestStop();
            calls.clear();
            const auto previous = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &observeCall;
            ::ga2::abi::callin<&Axl_ReserveBlockTableRange, 0u>(::ga2::g_arena, &ctx, &runtime);
            ::ga2::abi::g_checkpointService = previous;

            GA2T_CHECK(low(ctx, 2) == static_cast<uint64_t>(static_cast<int64_t>(test.expectedStart)));
            GA2T_CHECK(at<int16_t>(kTable + 0x200cu) == test.expectedNext);
            GA2T_CHECK(at<uint16_t>(kObject + 0x12u) == test.length);
            GA2T_CHECK(low(ctx, 29) == kStack && low(ctx, 31) == kSavedRa);
            for (unsigned i = 0; i < kSaved.size(); ++i)
            {
                GA2T_CHECK(at<uint64_t>(kStack - 0x20u + i * 8u) == kSaved[i]);
                GA2T_CHECK(low(ctx, 16 + i) == kSaved[i]);
                GA2T_CHECK(static_cast<uint64_t>(_mm_extract_epi64(ctx.r[16 + i], 1)) == 0x123456789abcdef0ull);
            }
            GA2T_CHECK(at<uint64_t>(kStack - 0x08u) == kSavedRa);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Axl_ReserveBlockTableRange + 0xc8u);
            GA2T_CHECK(!ctx.in_delay_slot);
            if (test.expectedStart == -1)
            {
                GA2T_CHECK(calls.empty());
                GA2T_CHECK(at<uint32_t>(kObject) == 0x80001000u);
                GA2T_CHECK(at<uint16_t>(kObject + 0x10u) == 0xace1u);
                continue;
            }
            GA2T_CHECK(at<uint32_t>(kObject) == 0x80001004u);
            GA2T_CHECK(at<uint16_t>(kObject + 0x10u) == static_cast<uint16_t>(test.expectedStart * 32));
            GA2T_CHECK(at<uint32_t>(kTable + static_cast<uint32_t>(test.expectedStart * 16) + 4u) == 3u);
            GA2T_CHECK(calls.size() == 2u);
            if (calls.size() == 2u)
            {
                const uint64_t start = static_cast<uint64_t>(static_cast<int64_t>(test.expectedStart));
                const uint32_t releaseBranch = test.current == test.expectedStart ? 0x44u : 0x74u;
                GA2T_CHECK(calls[0].pc == kAddr_Axl_ReleaseBlockRange);
                GA2T_CHECK(calls[0].branch == kAddr_Axl_ReserveBlockTableRange + releaseBranch);
                GA2T_CHECK(calls[0].cursor == test.expectedStart && calls[0].start == start);
                GA2T_CHECK(calls[0].argument == test.length);
                GA2T_CHECK(calls[1].pc == kAddr_Axl_SetBlockRangeFields);
                GA2T_CHECK(calls[1].branch == kAddr_Axl_ReserveBlockTableRange + 0x94u);
                GA2T_CHECK(calls[1].start == start && calls[1].argument == kObject);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runC04666BlockReserve);
}
GA2_END_DISC_NS
