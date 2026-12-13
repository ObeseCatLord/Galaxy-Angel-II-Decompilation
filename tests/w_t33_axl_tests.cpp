// Synthetic tests for the three t33 Axl block-table functions. Expected effects are derived from the instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::at;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kTable = kData_BlockTable_7f96e8;
        constexpr uint32_t kStateBase = kTable - 0xa8u;
        constexpr uint32_t kObj = 0x010000u;
        constexpr uint32_t kStateWord40 = 0x7f123456u;
        constexpr uint64_t kStartArg = 0x1122334455667788ull;
        constexpr uint64_t kObjectArg = 0x8877665500010000ull;
        static_assert(static_cast<uint32_t>(kObjectArg) == kObj);
        constexpr uint32_t kReplacementObj = 0x010400u;
        constexpr uint64_t kReplacementArg = 0x3344556600010400ull;
        constexpr uint64_t kReplacementWord = 0x55aa77cc12345678ull;
        static_assert(static_cast<uint32_t>(kReplacementArg) == kReplacementObj);
        constexpr uint64_t kSavedS0 = 0x0123456789abcdefull;
        constexpr uint64_t kSavedS1 = 0xfedcba9876543210ull;
        constexpr uint32_t kEntrySp = 0x0001f000u;
        constexpr uint32_t kReturnPc = 0x00100200u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBlockTableLui = 0x800000u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBlockTableLui = 0x510000u;
#else
        constexpr uint32_t kBlockTableLui = 0x520000u;
#endif

        struct CheckpointSnapshot
        {
            uint32_t pc = 0;
            uint32_t branchPc = 0;
            bool inDelaySlot = false;
            std::array<uint64_t, 32> r{};
        };

        std::vector<CheckpointSnapshot> g_checkpoints;
        bool g_changeLiveLoop = false;

        uint64_t reg64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        void setReg(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ctx.r[index] = _mm_cvtsi64_si128(static_cast<int64_t>(value));
        }

        bool captureCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            CheckpointSnapshot snapshot;
            snapshot.pc = ctx->pc;
            snapshot.branchPc = ctx->branch_pc;
            snapshot.inDelaySlot = ctx->in_delay_slot;
            for (unsigned i = 0; i < snapshot.r.size(); ++i)
                snapshot.r[i] = reg64(*ctx, i);
            g_checkpoints.push_back(snapshot);
            if (g_changeLiveLoop && g_checkpoints.size() == 2u &&
                ctx->pc == kAddr_Axl_SetBlockRangeFields + 0x60u)
            {
                ::ga2::abi::setScalarReg(ctx->r[16], kReplacementArg);
                ::ga2::abi::setScalarReg(ctx->r[9], kReplacementWord);
            }
            return true;
        }

        uint32_t entry(uint32_t index) { return kTable + (index << 4); }

        void checkSlotWords(uint32_t value)
        {
            const uint32_t slots = kData_SlotWords_7f8df0;
            const uint64_t mask = ~0x1ffull;
            const uint64_t expectedLow = (0x1122334455667788ull & mask) | (value & 0x1ffu);
            const uint64_t expectedHigh = (0x8877665544332211ull & mask) | (value & 0x1ffu);
            GA2T_CHECK(at<uint64_t>(slots + 0x20u) == expectedLow);
            GA2T_CHECK(at<uint64_t>(slots + 0x70u) == expectedHigh);
        }
    }

    int runWt33BlockSlotState()
    {
        installArena();
        const uint32_t slots = kStateBase + 0x50u;
        const uint32_t slotWords = kData_SlotWords_7f8df0;
        at<uint64_t>(slotWords + 0x20u) = 0x1122334455667788ull;
        at<uint64_t>(slotWords + 0x70u) = 0x8877665544332211ull;
        at<uint32_t>(slots) = 0x10u;
        at<uint32_t>(slots + 0x24u) = 0x000001a6u;
        at<uint32_t>(kStateBase + 0x88u) = 0u;

        GA2T_CHECK(Axl_UpdateBlockSlotState() == 1u);
        GA2T_CHECK(at<uint32_t>(kStateBase + 0x88u) == 1u);
        GA2T_CHECK(at<uint32_t>(kData_Word_7f8d64) == 1u);
        checkSlotWords(0x1a6u);

        at<uint32_t>(slots) = 0u;
        at<uint32_t>(slots + 0x20u) = 0x000002e5u;
        at<uint32_t>(kStateBase + 0x88u) = 1u;
        at<uint64_t>(slotWords + 0x20u) = 0x1122334455667788ull;
        at<uint64_t>(slotWords + 0x70u) = 0x8877665544332211ull;

        GA2T_CHECK(Axl_UpdateBlockSlotState() == 0u);
        GA2T_CHECK(at<uint32_t>(kStateBase + 0x88u) == 0u);
        GA2T_CHECK(at<uint32_t>(kData_Word_7f8d64) == 0u);
        checkSlotWords(0x2e5u);
        return 0;
    }
    GA2T_REGISTER(runWt33BlockSlotState);

    int runWt33SetBlockRangeFields()
    {
        auto checkCase = [](int64_t start, uint16_t length, uint32_t expectedWrites, bool endMatchesUpper = false,
                            bool changeLiveLoop = false)
        {
            installArena();
            at<uint32_t>(kData_Word_7f8d60) = kStateWord40;
            at<uint16_t>(kObj + 0x12u) = length;
            at<uint16_t>(kReplacementObj + 0x12u) = 13u;
            at<int16_t>(kTable + 0x2008u) = -7;
            const uint32_t end = static_cast<uint32_t>(start) + length;
            at<int16_t>(kTable + 0x200au) = endMatchesUpper ? static_cast<int16_t>(end) : 99;
            at<uint32_t>(entry(2) + 4u) = 0x20u;
            at<uint32_t>(entry(3) + 4u) = 0x40u;
            at<uint32_t>(entry(4) + 4u) = 0x80u;

            R5900Context &cpu = installContext();
            cpu.pc = kAddr_Axl_SetBlockRangeFields;
            setReg(cpu, 4, static_cast<uint64_t>(start));
            setReg(cpu, 5, kObjectArg);
            setReg(cpu, 2, 0x12345678u);
            setReg(cpu, 3, 0xdeadbeefu);
            setReg(cpu, 6, 0xabcdef01u);
            setReg(cpu, 16, kSavedS0);
            setReg(cpu, 17, kSavedS1);
            setReg(cpu, 29, kEntrySp);
            setReg(cpu, 31, kReturnPc);

            PS2Runtime runtime;
            runtime.eeScheduler().requestStop();
            g_checkpoints.clear();
            g_changeLiveLoop = changeLiveLoop;
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            ::ga2::abi::callin<&Axl_SetBlockRangeFields, 0u>(::ga2::g_arena, &cpu, &runtime);
            ::ga2::abi::g_checkpointService = oldService;
            g_changeLiveLoop = false;

            const int64_t result = endMatchesUpper ? -7 : static_cast<int32_t>(end);
            GA2T_CHECK(reg64(cpu, 2) == static_cast<uint64_t>(result));
            const uint32_t expectedBackedges = expectedWrites == 0u ? 0u : expectedWrites - 1u;
            GA2T_CHECK(cpu.pc == kReturnPc);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_SetBlockRangeFields + 0xacu);
            GA2T_CHECK(reg64(cpu, 16) == kSavedS0);
            GA2T_CHECK(reg64(cpu, 17) == kSavedS1);
            GA2T_CHECK(reg64(cpu, 29) == kEntrySp);
            GA2T_CHECK(reg64(cpu, 31) == kReturnPc);
            GA2T_CHECK(g_checkpoints.size() == 1u + expectedBackedges);

            if (!g_checkpoints.empty())
            {
                const CheckpointSnapshot &jal = g_checkpoints[0];
                GA2T_CHECK(jal.pc == kAddr_Axl_GetStateWord40);
                GA2T_CHECK(jal.branchPc == kAddr_Axl_SetBlockRangeFields + 0x14u);
                GA2T_CHECK(!jal.inDelaySlot);
                GA2T_CHECK(jal.r[4] == static_cast<uint64_t>(start));
                GA2T_CHECK(jal.r[5] == kObjectArg);
                GA2T_CHECK(jal.r[16] == kObjectArg);
                GA2T_CHECK(jal.r[17] == static_cast<uint64_t>(start));
                GA2T_CHECK(jal.r[29] == 0x1efe0u);
                GA2T_CHECK(jal.r[31] == kAddr_Axl_SetBlockRangeFields + 0x1cu);
                GA2T_CHECK(jal.r[2] == 0x12345678u && jal.r[3] == 0xdeadbeefu);
            }

            for (uint32_t i = 0; i < expectedBackedges && i + 1u < g_checkpoints.size(); ++i)
            {
                const CheckpointSnapshot &loop = g_checkpoints[i + 1u];
                const uint32_t index = static_cast<uint32_t>(start) + i + 1u;
                GA2T_CHECK(loop.pc == kAddr_Axl_SetBlockRangeFields + 0x60u);
                GA2T_CHECK(loop.branchPc == kAddr_Axl_SetBlockRangeFields + 0x84u);
                GA2T_CHECK(!loop.inDelaySlot);
                GA2T_CHECK(loop.r[2] == (i == 0u ? 0x23u : 0x41u));
                const bool mutated = changeLiveLoop && i > 0u;
                GA2T_CHECK(loop.r[3] == (mutated ? 13u : length));
                GA2T_CHECK(loop.r[4] == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kTable + (index << 4)))));
                GA2T_CHECK(loop.r[5] == length - i - 1u);
                GA2T_CHECK(loop.r[6] == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(end))));
                GA2T_CHECK(loop.r[7] == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(start) << 4))));
                GA2T_CHECK(loop.r[8] == kTable);
                GA2T_CHECK(loop.r[9] == (mutated ? kReplacementWord : kStateWord40));
                GA2T_CHECK(loop.r[10] == kBlockTableLui);
                GA2T_CHECK(loop.r[16] == (mutated ? kReplacementArg : kObjectArg) &&
                           loop.r[17] == static_cast<uint64_t>(start));
                GA2T_CHECK(loop.r[29] == 0x1efe0u && loop.r[31] == kAddr_Axl_SetBlockRangeFields + 0x1cu);
            }

            const uint32_t lowStart = static_cast<uint32_t>(start);
            if (expectedWrites == 0u)
            {
                GA2T_CHECK(at<uint32_t>(entry(lowStart) + 4u) == 0x22u);
                GA2T_CHECK(at<uint32_t>(entry(lowStart) + 0xcu) == 0u);
                GA2T_CHECK(reg64(cpu, 5) == static_cast<uint64_t>(start));
            }
            for (uint32_t i = 0; i < expectedWrites; ++i)
            {
                const uint32_t e = entry(lowStart + i);
                const uint32_t expectedFlags = i == 0u ? 0x23u : (i == 1u ? 0x41u : 0x81u);
                GA2T_CHECK(at<uint32_t>(e + 4u) == expectedFlags);
                GA2T_CHECK(at<int16_t>(e + 8u) == static_cast<int16_t>(start));
                const bool mutated = changeLiveLoop && i > 0u;
                GA2T_CHECK(at<uint16_t>(e + 0xau) == (mutated ? 13u : length));
                GA2T_CHECK(at<uint32_t>(e + 0xcu) == (mutated ? kReplacementObj : kObj));
                GA2T_CHECK(at<uint32_t>(e + 0x10u) == (mutated ? static_cast<uint32_t>(kReplacementWord) : kStateWord40));
            }
            GA2T_CHECK(at<uint64_t>(0x1efe0u) == kSavedS0);
            GA2T_CHECK(at<uint64_t>(0x1efe8u) == kSavedS1);
            GA2T_CHECK(at<uint64_t>(0x1eff0u) == kReturnPc);
        };

        checkCase(2, 0, 0);
        checkCase(2, 1, 1);
        checkCase(2, 3, 3);
        checkCase(2, 3, 3, false, true);
        checkCase(2, 1, 1, true);

        // High bits stay live in the signed slt even though add/index operations use low 32 bits.
        checkCase(0x100000002ll, 3, 0);
        return 0;
    }
    GA2T_REGISTER(runWt33SetBlockRangeFields);

    int runWt33ReserveBlockRange()
    {
        auto checkCase = [](int64_t count, int16_t current, int16_t upper, int16_t highWater,
                            uint32_t expectedResult, uint32_t expectedCheckpoints)
        {
            installArena();
            at<uint32_t>(kData_Word_7f8d60) = kStateWord40;
            at<int16_t>(kTable + 0x2008u) = current;
            at<int16_t>(kTable + 0x200au) = upper;
            at<int16_t>(kTable + 0x200cu) = highWater;
            for (uint32_t i = 2; i != 9; ++i)
                at<uint32_t>(entry(i) + 4u) = i == 2 ? 0x10u : 0x20u;

            R5900Context &cpu = installContext();
            cpu.pc = kAddr_Axl_ReserveBlockRange;
            setReg(cpu, 4, static_cast<uint64_t>(count));
            setReg(cpu, 2, 0x12345678u);
            setReg(cpu, 3, 0xdeadbeefu);
            setReg(cpu, 16, kSavedS0);
            setReg(cpu, 17, kSavedS1);
            setReg(cpu, 18, 0x1111222233334444ull);
            setReg(cpu, 19, 0x5555666677778888ull);
            setReg(cpu, 29, kEntrySp);
            setReg(cpu, 31, kReturnPc);

            PS2Runtime runtime;
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
            g_checkpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            ::ga2::abi::callin<&Axl_ReserveBlockRange, 0u>(::ga2::g_arena, &cpu, &runtime);
            ::ga2::abi::g_checkpointService = oldService;

            GA2T_CHECK(reg64(cpu, 2) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expectedResult))));
            GA2T_CHECK(cpu.pc == kReturnPc);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_ReserveBlockRange + 0xf0u);
            GA2T_CHECK(reg64(cpu, 16) == kSavedS0);
            GA2T_CHECK(reg64(cpu, 17) == kSavedS1);
            GA2T_CHECK(reg64(cpu, 18) == 0x1111222233334444ull);
            GA2T_CHECK(reg64(cpu, 19) == 0x5555666677778888ull);
            GA2T_CHECK(reg64(cpu, 29) == kEntrySp);
            GA2T_CHECK(reg64(cpu, 31) == kReturnPc);
            GA2T_CHECK(g_checkpoints.size() == expectedCheckpoints);
            GA2T_CHECK(at<uint64_t>(kEntrySp - 0x30u) == kSavedS0);
            GA2T_CHECK(at<uint64_t>(kEntrySp - 0x28u) == kSavedS1);
            GA2T_CHECK(at<uint64_t>(kEntrySp - 0x20u) == 0x1111222233334444ull);
            GA2T_CHECK(at<uint64_t>(kEntrySp - 0x18u) == 0x5555666677778888ull);
            GA2T_CHECK(at<uint64_t>(kEntrySp - 0x10u) == kReturnPc);
            if (expectedCheckpoints != 0u)
            {
                const uint32_t next = static_cast<uint32_t>(current) + static_cast<uint32_t>(count);
                const int16_t nextShort = static_cast<int16_t>(next);
                GA2T_CHECK(reg64(cpu, 3) == (highWater < nextShort ? 1u : 0u));
                GA2T_CHECK(reg64(cpu, 4) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(next))));
                GA2T_CHECK(reg64(cpu, 5) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kTable))));
                GA2T_CHECK(reg64(cpu, 6) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(current) << 4))));
                GA2T_CHECK(reg64(cpu, 7) == kStateWord40);
            }
        };

        // The three-entry case captures both call dispatches, both release backedges,
        // and both taken reserve-fill backedges.
        checkCase(3, 2, 8, 9, 64, 6);
        if (g_checkpoints.size() == 6u)
        {
            const CheckpointSnapshot &releaseCall = g_checkpoints[0];
            GA2T_CHECK(releaseCall.pc == kAddr_Axl_ReleaseBlockRange);
            GA2T_CHECK(releaseCall.branchPc == kAddr_Axl_ReserveBlockRange + 0x44u);
            GA2T_CHECK(releaseCall.r[4] == 2u && releaseCall.r[5] == 3u);
            GA2T_CHECK(releaseCall.r[17] == 3u && releaseCall.r[29] == kEntrySp - 0x30u);
            GA2T_CHECK(releaseCall.r[31] == kAddr_Axl_ReserveBlockRange + 0x4cu);

            const CheckpointSnapshot &getterCall = g_checkpoints[3];
            GA2T_CHECK(getterCall.pc == kAddr_Axl_GetStateWord40);
            GA2T_CHECK(getterCall.branchPc == kAddr_Axl_ReserveBlockRange + 0x4cu);
            GA2T_CHECK(getterCall.r[16] == 2u);
            GA2T_CHECK(getterCall.r[31] == kAddr_Axl_ReserveBlockRange + 0x54u);

            for (uint32_t i = 0; i != 2; ++i)
            {
                const CheckpointSnapshot &fill = g_checkpoints[4u + i];
                GA2T_CHECK(fill.pc == kAddr_Axl_ReserveBlockRange + 0x88u);
                GA2T_CHECK(fill.branchPc == kAddr_Axl_ReserveBlockRange + 0xa8u);
                GA2T_CHECK(!fill.inDelaySlot);
                GA2T_CHECK(fill.r[2] == (i == 0u ? 0x17u : 0x25u));
                GA2T_CHECK(fill.r[3] == kTable + ((3u + i) << 4));
                GA2T_CHECK(fill.r[4] == 2u - i);
                GA2T_CHECK(fill.r[5] == 5u);
                GA2T_CHECK(fill.r[6] == 32u);
                GA2T_CHECK(fill.r[7] == kStateWord40);
                GA2T_CHECK(fill.r[16] == 2u && fill.r[17] == 3u);
                GA2T_CHECK(fill.r[18] == kTable && fill.r[29] == kEntrySp - 0x30u);
                GA2T_CHECK(fill.r[31] == kAddr_Axl_ReserveBlockRange + 0x54u);
            }
        }

        // One slot still pays both JAL dispatches, but neither loop takes its backedge.
        checkCase(1, 2, 8, 9, 64, 2);
        // Nonpositive and over-capacity counts return before either call.
        checkCase(0, 2, 8, 9, 0xffffffffu, 0);
        checkCase(-1, 2, 8, 9, 0xffffffffu, 0);
        checkCase(3, 6, 8, 9, 0xffffffffu, 0);

        checkCase(2, 4, 10, 5, 128, 4);
        GA2T_CHECK(at<uint16_t>(kTable + 0x2008u) == 6u);
        GA2T_CHECK(at<int16_t>(kTable + 0x200cu) == 6);
        return 0;
    }
    GA2T_REGISTER(runWt33ReserveBlockRange);
}
GA2_END_DISC_NS
