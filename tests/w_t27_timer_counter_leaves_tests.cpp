#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kState = kData_Data_D01288_t27;
        constexpr uint32_t kObject = 0x00a00000u;
        constexpr uint32_t kUsedOut = 0x00b00000u;
        constexpr uint32_t kUnusedOut = 0x00b00004u;
        constexpr uint64_t kReturnPc = 0x0000000000101200ull;
        constexpr uint64_t kUpperBase = 0xfeed000000000000ull;

        uint64_t low64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t high64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        }

        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint32_t readWord(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        void setLow(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }

        void seedContext()
        {
            R5900Context &ctx = installContext();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpperBase + reg),
                                            static_cast<int64_t>(0xabcd000000000000ull + reg));
            setLow(ctx, 31u, kReturnPc);
            ctx.pc = 0x001011f8u;
            ctx.branch_pc = 0x001011f0u;
            ctx.in_delay_slot = true;
        }

        void checkUpperLanes(const R5900Context &ctx)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                GA2T_CHECK(high64(ctx, reg) == kUpperBase + reg);
        }
    }

    int runWT27TimerCounterLeaves()
    {
        installArena();
        const int before = counters().failures;

        // Empty free list takes the signed error return in the JR delay slot and writes nothing.
        seedContext();
        writeWord(kState + 0x14u, 0u);
        writeWord(kState + 0x10u, 0x12345678u);
        const int32_t allocError = iAllocTimerCounter();
        R5900Context &allocErrorCtx = *::ga2::g_env.ctx;
        GA2T_CHECK(allocError == static_cast<int32_t>(0x80008005u));
        GA2T_CHECK(low64(allocErrorCtx, 2u) == 0xffffffff80008005ull);
        GA2T_CHECK(low64(allocErrorCtx, 6u) == 0u);
        GA2T_CHECK(low64(allocErrorCtx, 7u) == kState);
        GA2T_CHECK(readWord(kState + 0x10u) == 0x12345678u);
        GA2T_CHECK(allocErrorCtx.branch_pc == kAddr_iAllocTimerCounter + 0x18u);
        GA2T_CHECK(allocErrorCtx.pc == kReturnPc && !allocErrorCtx.in_delay_slot);
        checkUpperLanes(allocErrorCtx);

        // Successful pop verifies ordered slot/global writes and the generated handle result.
        seedContext();
        constexpr uint32_t kNext = 0x00a00100u;
        constexpr uint32_t kCount = 0x7fffffffu;
        constexpr uint32_t kSerial = 0x000001feu;
        writeWord(kState + 0x14u, kObject);
        writeWord(kState + 0x10u, kCount);
        writeWord(kState + 0x0cu, kSerial);
        writeWord(kObject, kNext);
        writeWord(kObject + 8u, 0xeeeeeeeeu);
        writeWord(kObject + 0x0cu, 0xeeeeeeeeu);
        writeWord(kObject + 0x18u, 0xeeeeeeeeu);
        writeWord(kObject + 0x1cu, 0xeeeeeeeeu);
        writeWord(kObject + 0x28u, 0xeeeeeeeeu);
        const int32_t alloc = iAllocTimerCounter();
        R5900Context &allocCtx = *::ga2::g_env.ctx;
        const uint32_t nextSerial = kSerial + 1u;
        const uint32_t generation = ((nextSerial << 1u) & 0x3feu) | 1u;
        const uint32_t expectedHandle = (kObject << 4u) | generation;
        GA2T_CHECK(static_cast<uint32_t>(alloc) == expectedHandle);
        GA2T_CHECK(readWord(kObject + 0x28u) == 0u);
        GA2T_CHECK(readWord(kState + 0x10u) == kCount + 1u);
        GA2T_CHECK(readWord(kObject + 0x0cu) == 0u);
        GA2T_CHECK(readWord(kState + 0x14u) == kNext);
        GA2T_CHECK(readWord(kObject + 0x18u) == 0u && readWord(kObject + 0x1cu) == 0u);
        GA2T_CHECK(readWord(kState + 0x0cu) == nextSerial);
        GA2T_CHECK(readWord(kObject + 8u) == generation);
        GA2T_CHECK(low64(allocCtx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expectedHandle))));
        GA2T_CHECK(low64(allocCtx, 3u) == nextSerial);
        GA2T_CHECK(low64(allocCtx, 4u) == kNext);
        GA2T_CHECK(low64(allocCtx, 5u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kObject << 4u))));
        GA2T_CHECK(low64(allocCtx, 6u) == kObject);
        GA2T_CHECK(low64(allocCtx, 7u) == kState);
        GA2T_CHECK(allocCtx.branch_pc == kAddr_iAllocTimerCounter + 0x68u);
        GA2T_CHECK(allocCtx.pc == kReturnPc && !allocCtx.in_delay_slot);
        checkUpperLanes(allocCtx);

        // First output aliases the state word: the second output must use the reloaded count.
        seedContext();
        constexpr uint32_t kUsed = 0x25u;
        constexpr uint32_t kAlias = kState + 0x10u;
        writeWord(kState + 8u, 1u);
        writeWord(kState + 0x10u, kUsed);
        setLow(*::ga2::g_env.ctx, 4u, kAlias);
        setLow(*::ga2::g_env.ctx, 5u, kAlias);
        const int32_t countersResult = iGetTimerUsedUnusedCounters(kAlias, kAlias);
        R5900Context &counterCtx = *::ga2::g_env.ctx;
        GA2T_CHECK(countersResult == 0);
        GA2T_CHECK(readWord(kAlias) == 0x80u - kUsed);
        GA2T_CHECK(low64(counterCtx, 2u) == 0u);
        GA2T_CHECK(low64(counterCtx, 3u) == kUsed);
        GA2T_CHECK(low64(counterCtx, 4u) == kAlias && low64(counterCtx, 5u) == kAlias);
        GA2T_CHECK(counterCtx.branch_pc == kAddr_iGetTimerUsedUnusedCounters + 0x48u);
        GA2T_CHECK(counterCtx.pc == kReturnPc && !counterCtx.in_delay_slot);
        checkUpperLanes(counterCtx);

        // Full-width zero checks differ from the low-word store address: a high-only pointer is non-null.
        seedContext();
        writeWord(kState + 8u, 0u);
        writeWord(kState + 0x10u, 0x90u);
        writeWord(0u, 0xabcdef01u);
        setLow(*::ga2::g_env.ctx, 4u, 0x0000000100000000ull);
        setLow(*::ga2::g_env.ctx, 5u, 0u);
        const int32_t highPointerResult = iGetTimerUsedUnusedCounters(0x0000000100000000ll, 0);
        R5900Context &highPointerCtx = *::ga2::g_env.ctx;
        GA2T_CHECK(highPointerResult == 0);
        GA2T_CHECK(readWord(0u) == 0x90u);
        GA2T_CHECK(low64(highPointerCtx, 2u) == 0u);
        GA2T_CHECK(low64(highPointerCtx, 3u) == kState);
        GA2T_CHECK(high64(highPointerCtx, 4u) == kUpperBase + 4u);
        GA2T_CHECK(highPointerCtx.branch_pc == kAddr_iGetTimerUsedUnusedCounters + 0x48u);

        // The unused output is independently optional; its 32-bit subtraction wraps before the store.
        seedContext();
        writeWord(kState + 8u, 0u);
        writeWord(kState + 0x10u, 0x90u);
        setLow(*::ga2::g_env.ctx, 4u, 0u);
        setLow(*::ga2::g_env.ctx, 5u, 0x0000000100000000ull);
        const int32_t unusedOnlyResult = iGetTimerUsedUnusedCounters(0, 0x0000000100000000ll);
        R5900Context &unusedOnlyCtx = *::ga2::g_env.ctx;
        GA2T_CHECK(unusedOnlyResult == 0);
        GA2T_CHECK(readWord(0u) == 0xfffffff0u);
        GA2T_CHECK(low64(unusedOnlyCtx, 2u) == 0u);
        GA2T_CHECK(low64(unusedOnlyCtx, 3u) == 0x90u);
        GA2T_CHECK(unusedOnlyCtx.branch_pc == kAddr_iGetTimerUsedUnusedCounters + 0x48u);

        // Negative status returns the signed SDK error and leaves optional outputs untouched.
        seedContext();
        writeWord(kState + 8u, 0xffffffffu);
        writeWord(kUsedOut, 0x11223344u);
        writeWord(kUnusedOut, 0x55667788u);
        setLow(*::ga2::g_env.ctx, 4u, kUsedOut);
        setLow(*::ga2::g_env.ctx, 5u, kUnusedOut);
        const int32_t queryError = iGetTimerUsedUnusedCounters(kUsedOut, kUnusedOut);
        R5900Context &errorCtx = *::ga2::g_env.ctx;
        GA2T_CHECK(queryError == static_cast<int32_t>(0x80008001u));
        GA2T_CHECK(low64(errorCtx, 2u) == 0xffffffff80008001ull);
        GA2T_CHECK(readWord(kUsedOut) == 0x11223344u && readWord(kUnusedOut) == 0x55667788u);
        GA2T_CHECK(errorCtx.branch_pc == kAddr_iGetTimerUsedUnusedCounters + 0x18u);
        GA2T_CHECK(errorCtx.pc == kReturnPc && !errorCtx.in_delay_slot);
        checkUpperLanes(errorCtx);

        return counters().failures - before;
    }

    namespace
    {
        constexpr uint32_t kWrapStack = 0x01fe0000u;
        constexpr uint32_t kWrapObject = 0x00200000u;
        constexpr uint32_t kWrapUsedOut = 0x00100000u;
        constexpr uint32_t kWrapUnusedOut = 0x00100004u;
        constexpr uint64_t kReturn = 0x0000000000100500ull;
        constexpr uint64_t kHigh = 0xfe12000000000000ull;
        constexpr uint64_t kLow = 0x1234000000000000ull;
        constexpr uint32_t kEie = 0x00010000u;
        constexpr uint32_t kStatus = 0xa0000001u;

        struct CallCheckpoint
        {
            uint32_t pc, branchPc, status;
            uint64_t sp, ra, a0, a1, s0, s1, s2, v0, v1;
            bool inDelay;
        };
        CallCheckpoint g_timerWrapperCheckpoints[3]{};
        unsigned g_timerWrapperVisits{};

        bool observeTimerWrapperCall(PS2Runtime &, R5900Context *ctx)
        {
            if (g_timerWrapperVisits < 3u)
                g_timerWrapperCheckpoints[g_timerWrapperVisits] = {
                    ctx->pc, ctx->branch_pc, ctx->cop0_status, low64(*ctx, 29u), low64(*ctx, 31u), low64(*ctx, 4u),
                    low64(*ctx, 5u), low64(*ctx, 16u), low64(*ctx, 17u), low64(*ctx, 18u), low64(*ctx, 2u),
                    low64(*ctx, 3u), ctx->in_delay_slot};
            ++g_timerWrapperVisits;
            return true;
        }

        void seedWrapperContext(R5900Context &ctx, uint32_t entry, uint32_t status)
        {
            ctx = R5900Context{};
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kHigh + reg),
                                            static_cast<int64_t>(kLow + reg));
            ::ga2::abi::setScalarReg(ctx.r[4], 0x0000000100100000ull);
            ::ga2::abi::setScalarReg(ctx.r[5], 0x0000000200100004ull);
            ::ga2::abi::setScalarReg(ctx.r[16], 0x1111000000000010ull);
            ::ga2::abi::setScalarReg(ctx.r[17], 0x2222000000000011ull);
            ::ga2::abi::setScalarReg(ctx.r[18], 0x3333000000000012ull);
            ::ga2::abi::setScalarReg(ctx.r[29], kWrapStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = entry;
            ctx.cop0_status = status;
        }

        void checkWrapperSavedLanes(const R5900Context &ctx)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                GA2T_CHECK(high64(ctx, reg) == kHigh + reg);
        }
    }

    int runWT27TimerCounterWrappers()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        uint8_t *const oldArena = ::ga2::g_arena;
        const auto oldService = ::ga2::abi::g_checkpointService;
        ::ga2::g_arena = ram;

        for (const bool enabled : {false, true})
        {
            std::memset(ram + kWrapStack - 0x30u, 0xc7, 0x30u);
            R5900Context initial{};
            const uint32_t status = kStatus | (enabled ? kEie : 0u);
            seedWrapperContext(initial, kAddr_AllocTimerCounter, status);
            runtime.eeScheduler().reset(ram, initial);
            // A level 3 reset installs the runtime fiber service.
            ::ga2::abi::g_checkpointService = &observeTimerWrapperCall;
            runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (!active)
                break;

            ::ga2::store<uint32_t>(kData_Data_D01288_t27 + 0x14u, kWrapObject);
            ::ga2::store<uint32_t>(kData_Data_D01288_t27 + 0x10u, 5u);
            ::ga2::store<uint32_t>(kData_Data_D01288_t27 + 0x0cu, 7u);
            ::ga2::store<uint32_t>(kWrapObject, 0u);
            ::ga2::store<uint32_t>(kWrapObject + 8u, 0u);
            ::ga2::store<uint32_t>(kWrapObject + 0x0cu, 0u);
            ::ga2::store<uint64_t>(kWrapObject + 0x18u, 0u);
            ::ga2::store<uint32_t>(kWrapObject + 0x28u, 0u);

            g_timerWrapperVisits = 0u;
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            runtime.eeScheduler().requestStop();
            ::ga2::abi::callin<&AllocTimerCounter, 0u>(ram, active, &runtime);
            const int32_t result = static_cast<int32_t>(low64(*active, 2u));
            const uint32_t handle = (kWrapObject << 4u) | 17u;
            const unsigned expectedCalls = enabled ? 3u : 2u;
            GA2T_CHECK(result == static_cast<int32_t>(handle));
            GA2T_CHECK(g_timerWrapperVisits == expectedCalls);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycleStart == 8u * expectedCalls);
            const auto &di = g_timerWrapperCheckpoints[0];
            GA2T_CHECK(di.pc == kAddr_DIntr && di.branchPc == initial.branch_pc);
            GA2T_CHECK(di.ra == kAddr_AllocTimerCounter + 0x18u && di.sp == kWrapStack - 0x30u);
            GA2T_CHECK(di.status == status && !di.inDelay);
            const auto &alloc = g_timerWrapperCheckpoints[1];
            GA2T_CHECK(alloc.pc == kAddr_iAllocTimerCounter && alloc.branchPc == kAddr_AllocTimerCounter + 0x18u);
            GA2T_CHECK(alloc.ra == kAddr_AllocTimerCounter + 0x20u && alloc.sp == kWrapStack - 0x30u);
            GA2T_CHECK(alloc.status == (status & ~kEie) && alloc.s0 == (enabled ? 1u : 0u));
            GA2T_CHECK(alloc.v0 == (enabled ? 1u : 0u) && !alloc.inDelay);
            if (enabled)
            {
                const auto &ei = g_timerWrapperCheckpoints[2];
                GA2T_CHECK(ei.pc == kAddr_EIntr && ei.branchPc == kAddr_AllocTimerCounter + 0x20u);
                GA2T_CHECK(ei.ra == kAddr_AllocTimerCounter + 0x30u && ei.sp == kWrapStack - 0x30u);
                GA2T_CHECK(ei.status == (status & ~kEie) && ei.s0 == 1u && ei.s1 == handle && !ei.inDelay);
            }
            GA2T_CHECK(active->cop0_status == status && low64(*active, 2u) == handle);
            GA2T_CHECK(active->pc == kReturn && active->branch_pc == kAddr_AllocTimerCounter + 0x40u);
            GA2T_CHECK(low64(*active, 29u) == kWrapStack && low64(*active, 31u) == kReturn && !active->in_delay_slot);
            GA2T_CHECK(low64(*active, 16u) == 0x1111000000000010ull);
            GA2T_CHECK(low64(*active, 17u) == 0x2222000000000011ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x30u) == 0x1111000000000010ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x20u) == 0x2222000000000011ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x10u) == kReturn);
            checkWrapperSavedLanes(*active);
        }

        for (const bool enabled : {false, true})
        {
            std::memset(ram + kWrapStack - 0x40u, 0xc7, 0x40u);
            R5900Context initial{};
            const uint32_t status = kStatus | (enabled ? kEie : 0u);
            seedWrapperContext(initial, kAddr_GetTimerUsedUnusedCounters, status);
            runtime.eeScheduler().reset(ram, initial);
            // A level 3 reset installs the runtime fiber service.
            ::ga2::abi::g_checkpointService = &observeTimerWrapperCall;
            runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (!active)
                break;

            ::ga2::store<int32_t>(kData_Data_D01288_t27 + 8u, enabled ? 0 : -1);
            ::ga2::store<uint32_t>(kData_Data_D01288_t27 + 0x10u, 0x23u);
            ::ga2::store<uint32_t>(kWrapUsedOut, 0xfeedfaceu);
            ::ga2::store<uint32_t>(kWrapUnusedOut, 0xdeadbeefu);
            const int64_t usedPtr = enabled ? static_cast<int64_t>(0x0000000100100000ull)
                                            : static_cast<int64_t>(0x00000001a0000000ull);
            const int64_t unusedPtr = enabled ? static_cast<int64_t>(0x0000000200100004ull)
                                              : static_cast<int64_t>(0x0000000200000000ull);
            ::ga2::abi::setScalarReg(active->r[4], static_cast<uint64_t>(usedPtr));
            ::ga2::abi::setScalarReg(active->r[5], static_cast<uint64_t>(unusedPtr));

            g_timerWrapperVisits = 0u;
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            runtime.eeScheduler().requestStop();
            ::ga2::abi::callin<&GetTimerUsedUnusedCounters, 0u>(ram, active, &runtime);
            const int32_t result = static_cast<int32_t>(low64(*active, 2u));
            const unsigned expectedCalls = enabled ? 3u : 2u;
            const int32_t expectedResult = enabled ? 0 : static_cast<int32_t>(0x80008001u);
            GA2T_CHECK(result == expectedResult);
            GA2T_CHECK(g_timerWrapperVisits == expectedCalls);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycleStart == 8u * expectedCalls);
            const auto &di = g_timerWrapperCheckpoints[0];
            GA2T_CHECK(di.pc == kAddr_DIntr && di.branchPc == kAddr_GetTimerUsedUnusedCounters + 0x18u);
            GA2T_CHECK(di.ra == kAddr_GetTimerUsedUnusedCounters + 0x20u && di.sp == kWrapStack - 0x40u);
            GA2T_CHECK(di.status == status && di.a0 == static_cast<uint64_t>(usedPtr));
            GA2T_CHECK(di.s0 == static_cast<uint64_t>(usedPtr) && di.s1 == static_cast<uint64_t>(unusedPtr));
            const auto &query = g_timerWrapperCheckpoints[1];
            GA2T_CHECK(query.pc == kAddr_iGetTimerUsedUnusedCounters);
            GA2T_CHECK(query.branchPc == kAddr_GetTimerUsedUnusedCounters + 0x28u);
            GA2T_CHECK(query.ra == kAddr_GetTimerUsedUnusedCounters + 0x30u && query.sp == kWrapStack - 0x40u);
            GA2T_CHECK(query.status == (status & ~kEie));
            GA2T_CHECK(query.a0 == static_cast<uint64_t>(usedPtr) && query.a1 == static_cast<uint64_t>(unusedPtr));
            GA2T_CHECK(query.s0 == static_cast<uint64_t>(usedPtr) && query.s1 == static_cast<uint64_t>(unusedPtr));
            GA2T_CHECK(query.s2 == (enabled ? 1u : 0u));
            if (enabled)
            {
                const auto &ei = g_timerWrapperCheckpoints[2];
                GA2T_CHECK(ei.pc == kAddr_EIntr && ei.branchPc == kAddr_GetTimerUsedUnusedCounters + 0x30u);
                GA2T_CHECK(ei.ra == kAddr_GetTimerUsedUnusedCounters + 0x40u && ei.sp == kWrapStack - 0x40u);
                GA2T_CHECK(ei.status == (status & ~kEie) && ei.s0 == 0u && ei.s2 == 1u && !ei.inDelay);
                GA2T_CHECK(::ga2::load<uint32_t>(kWrapUsedOut) == 0x23u);
                GA2T_CHECK(::ga2::load<uint32_t>(kWrapUnusedOut) == 0x5du);
            }
            else
            {
                GA2T_CHECK(::ga2::load<uint32_t>(kWrapUsedOut) == 0xfeedfaceu);
                GA2T_CHECK(::ga2::load<uint32_t>(kWrapUnusedOut) == 0xdeadbeefu);
            }
            GA2T_CHECK(active->cop0_status == status && low64(*active, 2u) == static_cast<uint64_t>(expectedResult));
            GA2T_CHECK(low64(*active, 4u) == static_cast<uint64_t>(usedPtr));
            GA2T_CHECK(low64(*active, 5u) == static_cast<uint64_t>(unusedPtr));
            GA2T_CHECK(active->pc == kReturn && active->branch_pc == kAddr_GetTimerUsedUnusedCounters + 0x54u);
            GA2T_CHECK(low64(*active, 29u) == kWrapStack && low64(*active, 31u) == kReturn && !active->in_delay_slot);
            GA2T_CHECK(low64(*active, 16u) == 0x1111000000000010ull);
            GA2T_CHECK(low64(*active, 17u) == 0x2222000000000011ull);
            GA2T_CHECK(low64(*active, 18u) == 0x3333000000000012ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x40u) == 0x1111000000000010ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x30u) == 0x2222000000000011ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x20u) == 0x3333000000000012ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kWrapStack - 0x10u) == kReturn);
            checkWrapperSavedLanes(*active);
        }

        ::ga2::abi::g_checkpointService = oldService;
        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT27TimerCounterLeaves);
    GA2T_REGISTER(runWT27TimerCounterWrappers);
}
GA2_END_DISC_NS
