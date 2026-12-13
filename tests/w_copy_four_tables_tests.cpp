// Art-free checks for C04259's scalar fields, four table order, stack frame and taken-edge scheduler state.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_copy-four-tables.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kOut = 0x00a00000u;
        constexpr uint32_t kStack = 0x00980000u;
        constexpr uint32_t kEntry = kAddr_Game_CopyFourTables_C04259;
        constexpr uint32_t kRa = 0x00123450u;
        constexpr uint64_t kSavedS0 = 0x1122334455667788ull;
        constexpr uint64_t kSavedS1 = 0x8877665544332211ull;
        constexpr uint64_t kSavedS2 = 0xabcdef0187654321ull;
        constexpr uint32_t kCheckpointCycles = 32u;
        constexpr uint32_t kExpectedCycles = 8u * kCheckpointCycles;
        constexpr std::array<uint32_t, 4> kSources{{kData_Table_C04259_0, kData_Table_C04259_1,
                                                     kData_Table_C04259_2, kData_Table_C04259_3}};
        constexpr std::array<uint32_t, 4> kOutputs{{kOut + 0x18u, kOut + 0x3cu, kOut + 0x60u, kOut + 0x84u}};
        constexpr std::array<uint32_t, 4> kMutated{{0xa1100008u, 0xa2200008u, 0xa3300008u, 0xa4400008u}};
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Word_C04259_Header == 0x2ce080u && kData_Byte_C04259_Header == 0x2ce0f0u);
        static_assert(kData_Word_C04259_Field8 == 0x7ed948u && kData_Word_C04259_FieldC == 0x7edabcu);
        static_assert(kData_Byte_C04259_Field10 == 0x7edab4u && kData_Byte_C04259_Field11 == 0x7edab0u);
        static_assert(kData_Word_C04259_Field14 == 0x7edab8u && kData_Table_C04259_0 == 0x7ed9c8u);
        static_assert(kData_Table_C04259_1 == 0x7ed9a0u && kData_Table_C04259_2 == 0x7ed978u && kData_Table_C04259_3 == 0x7ed950u);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Word_C04259_Header == 0x2ea680u && kData_Byte_C04259_Header == 0x2ea6f0u);
        static_assert(kData_Word_C04259_Field8 == 0x50b488u && kData_Word_C04259_FieldC == 0x50b5fcu);
        static_assert(kData_Byte_C04259_Field10 == 0x50b5f4u && kData_Byte_C04259_Field11 == 0x50b5f0u);
        static_assert(kData_Word_C04259_Field14 == 0x50b5f8u && kData_Table_C04259_0 == 0x50b508u);
        static_assert(kData_Table_C04259_1 == 0x50b4e0u && kData_Table_C04259_2 == 0x50b4b8u && kData_Table_C04259_3 == 0x50b490u);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Word_C04259_Header == 0x2cfb80u && kData_Byte_C04259_Header == 0x2cfbf0u);
        static_assert(kData_Word_C04259_Field8 == 0x7ef5c8u && kData_Word_C04259_FieldC == 0x7ef73cu);
        static_assert(kData_Byte_C04259_Field10 == 0x7ef734u && kData_Byte_C04259_Field11 == 0x7ef730u);
        static_assert(kData_Word_C04259_Field14 == 0x7ef738u && kData_Table_C04259_0 == 0x7ef648u);
        static_assert(kData_Table_C04259_1 == 0x7ef620u && kData_Table_C04259_2 == 0x7ef5f8u && kData_Table_C04259_3 == 0x7ef5d0u);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Word_C04259_Header == 0x2f8780u && kData_Byte_C04259_Header == 0x2f87f0u);
        static_assert(kData_Word_C04259_Field8 == 0x519d08u && kData_Word_C04259_FieldC == 0x519e7cu);
        static_assert(kData_Byte_C04259_Field10 == 0x519e74u && kData_Byte_C04259_Field11 == 0x519e70u);
        static_assert(kData_Word_C04259_Field14 == 0x519e78u && kData_Table_C04259_0 == 0x519d88u);
        static_assert(kData_Table_C04259_1 == 0x519d60u && kData_Table_C04259_2 == 0x519d38u && kData_Table_C04259_3 == 0x519d10u);
#else
        static_assert(kData_Word_C04259_Header == 0x2eb740u && kData_Byte_C04259_Header == 0x2eb7b0u);
        static_assert(kData_Word_C04259_Field8 == 0x50c908u && kData_Word_C04259_FieldC == 0x50ca7cu);
        static_assert(kData_Byte_C04259_Field10 == 0x50ca74u && kData_Byte_C04259_Field11 == 0x50ca70u);
        static_assert(kData_Word_C04259_Field14 == 0x50ca78u && kData_Table_C04259_0 == 0x50c988u);
        static_assert(kData_Table_C04259_1 == 0x50c960u && kData_Table_C04259_2 == 0x50c938u && kData_Table_C04259_3 == 0x50c910u);
#endif

        struct Checkpoint
        {
            std::array<uint64_t, 32> r{};
            uint32_t pc = 0;
            uint32_t branchPc = 0;
            uint32_t frameSp = 0;
            uint64_t savedS0 = 0;
            uint64_t savedS1 = 0;
            uint64_t savedS2 = 0;
            uint64_t cycles = 0;
            bool inDelaySlot = false;
        };
        std::array<Checkpoint, 8> g_checkpoints{};
        uint32_t g_checkpointCount = 0;

        uint64_t reg64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }
        uint64_t regHigh64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[reg], ctx.r[reg])));
        }
        void W8(uint32_t address, uint8_t value) { *mem(address) = value; }
        uint8_t R8(uint32_t address) { return *mem(address); }
        void W32(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, sizeof(value)); }
        uint32_t R32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        bool captureC04259Checkpoint(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_checkpointCount < g_checkpoints.size())
            {
                Checkpoint &snap = g_checkpoints[g_checkpointCount];
                for (unsigned reg = 0; reg < snap.r.size(); ++reg)
                    snap.r[reg] = reg64(*ctx, reg);
                snap.pc = ctx->pc;
                snap.branchPc = ctx->branch_pc;
                snap.inDelaySlot = ctx->in_delay_slot;
                snap.frameSp = static_cast<uint32_t>(reg64(*ctx, 29));
                snap.savedS0 = ::ga2::load<uint64_t>(snap.frameSp + 0x00u);
                snap.savedS1 = ::ga2::load<uint64_t>(snap.frameSp + 0x08u);
                snap.savedS2 = ::ga2::load<uint64_t>(snap.frameSp + 0x10u);
                snap.cycles = runtime.eeScheduler().eeCycleCount();

                // Change only the next row while the guest is parked. Resumption must read the updated source table.
                const uint32_t next = g_checkpointCount + 1u;
                for (unsigned table = 0; table < kSources.size(); ++table)
                    W32(kSources[table] + next * 4u, kMutated[table]);
            }
            ++g_checkpointCount;
            return true;
        }

        uint32_t initialTableWord(unsigned table, uint32_t row)
        {
            return 0xc0000000u | (table << 16u) | row;
        }
        uint64_t signWord(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }
    } // namespace

    int runWCopyFourTablesC04259()
    {
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
        const auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &captureC04259Checkpoint;
        const int before = counters().failures;

        ctx.pc = kEntry;
        ctx.r[4] = _mm_cvtsi64_si128(kOut);
        ctx.r[29] = _mm_set_epi64x(0x1234000000000000ll, kStack);
        ctx.r[31] = _mm_set_epi64x(0x9876000000000000ll, kRa);
        ctx.r[16] = _mm_set_epi64x(0x1111000000000000ll, static_cast<int64_t>(kSavedS0));
        ctx.r[17] = _mm_set_epi64x(0x2222000000000000ll, static_cast<int64_t>(kSavedS1));
        ctx.r[18] = _mm_set_epi64x(0x3333000000000000ll, static_cast<int64_t>(kSavedS2));

        W32(kData_Word_C04259_Header, 0xfedcba98u);
        W8(kData_Byte_C04259_Header, 0xd7u);
        W32(kData_Word_C04259_Field8, 0x87654321u);
        W32(kData_Word_C04259_FieldC, 0x80000002u);
        W8(kData_Byte_C04259_Field10, 0xe5u);
        W8(kData_Byte_C04259_Field11, 0x7bu);
        W32(kData_Word_C04259_Field14, 0xdeadbeefu);
        for (unsigned table = 0; table < kSources.size(); ++table)
            for (uint32_t row = 0; row < 9u; ++row)
                W32(kSources[table] + row * 4u, initialTableWord(table, row));

        g_checkpointCount = 0;
        const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
        const uint32_t returned = Game_CopyFourTables_C04259(gptr<void>(kOut));

        GA2T_CHECK(returned == kMutated[3]);
        GA2T_CHECK(R32(kOut + 0x00u) == 0xfedcba98u && R8(kOut + 0x04u) == 0xd7u);
        GA2T_CHECK(R32(kOut + 0x08u) == 0x87654321u && R32(kOut + 0x0cu) == 0x80000002u);
        GA2T_CHECK(R8(kOut + 0x10u) == 0xe5u && R8(kOut + 0x11u) == 0x7bu && R32(kOut + 0x14u) == 0xdeadbeefu);
        for (unsigned table = 0; table < kOutputs.size(); ++table)
            for (uint32_t row = 0; row < 9u; ++row)
                GA2T_CHECK(R32(kOutputs[table] + row * 4u) ==
                           (row == 0u ? initialTableWord(table, row) : kMutated[table]));

        GA2T_CHECK(g_checkpointCount == 8u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cyclesBefore == kExpectedCycles);
        const uint32_t frameSp = kStack - 0x20u;
        for (uint32_t i = 0; i < 8u && i < g_checkpointCount; ++i)
        {
            const Checkpoint &snap = g_checkpoints[i];
            GA2T_CHECK(snap.pc == kEntry + 0x98u && snap.branchPc == kEntry + 0xe0u && !snap.inDelaySlot);
            GA2T_CHECK(snap.frameSp == frameSp && snap.r[29] == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(frameSp))));
            GA2T_CHECK(snap.r[15] == i + 1u && snap.r[18] == kData_Table_C04259_0);
            GA2T_CHECK(snap.r[17] == kData_Table_C04259_1 && snap.r[16] == kData_Table_C04259_2);
            GA2T_CHECK(snap.r[25] == kData_Table_C04259_3 && snap.r[24] == kOutputs[0] + (i + 1u) * 4u);
            GA2T_CHECK(snap.r[8] == kOutputs[1] + (i + 1u) * 4u && snap.r[13] == kOutputs[2] + (i + 1u) * 4u);
            GA2T_CHECK(snap.r[14] == kOutputs[3] + (i + 1u) * 4u && snap.r[7] == 1u);
            GA2T_CHECK(snap.r[2] == signWord(i == 0u ? initialTableWord(3u, i) : kMutated[3]));
            GA2T_CHECK(snap.r[3] == kSources[3] + i * 4u &&
                       snap.r[4] == signWord(i == 0u ? initialTableWord(0u, i) : kMutated[0]));
            GA2T_CHECK(snap.r[5] == kSources[1] + i * 4u && snap.r[6] == kSources[2] + i * 4u);
            const uint64_t tableLui = (kData_Table_C04259_0 + 0x8000u) & 0xffff0000u;
            GA2T_CHECK(snap.r[9] == tableLui && snap.r[10] == tableLui && snap.r[11] == tableLui && snap.r[12] == tableLui);
            GA2T_CHECK(snap.savedS0 == kSavedS0 && snap.savedS1 == kSavedS1 && snap.savedS2 == kSavedS2);
            GA2T_CHECK(snap.cycles == cyclesBefore + (i + 1u) * kCheckpointCycles);
        }

        GA2T_CHECK(ctx.pc == kRa && ctx.branch_pc == kEntry + 0xf4u && !ctx.in_delay_slot);
        GA2T_CHECK(reg64(ctx, 29) == kStack);
        GA2T_CHECK(reg64(ctx, 2) == signWord(kMutated[3]));
        GA2T_CHECK(reg64(ctx, 16) == kSavedS0 && reg64(ctx, 17) == kSavedS1 && reg64(ctx, 18) == kSavedS2);
        GA2T_CHECK(regHigh64(ctx, 29) == 0x1234000000000000ull);
        GA2T_CHECK(regHigh64(ctx, 16) == 0x1111000000000000ull && regHigh64(ctx, 17) == 0x2222000000000000ull);
        GA2T_CHECK(regHigh64(ctx, 18) == 0x3333000000000000ull);

        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.runtime = oldRuntime;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCopyFourTablesC04259);
} // namespace tests
GA2_END_DISC_NS
