#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;

    int runC03385TwoCandidates()
    {
        const int beforeFailures = counters().failures;
        auto *oldArena = ::ga2::g_arena;
        auto *oldRdram = ::ga2::g_env.rdram;
        auto *oldCtx = ::ga2::g_env.ctx;
        auto *oldRuntime = ::ga2::g_env.runtime;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - beforeFailures;

        uint8_t *ram = runtime.memory().getRDRAM();
        ::ga2::g_arena = ram;
        ::ga2::g_env.rdram = ram;
        ::ga2::g_env.runtime = &runtime;
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kFirst = 0x00b00000u;
        constexpr uint32_t kSecond = 0x00c00000u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint64_t kSavedS0 = 0x7123456789abcdefull;
        constexpr uint64_t kSavedS1 = 0x8123456789abcdefull;
        constexpr uint64_t kSavedRa = 0x00101200ull;
        constexpr uint64_t kT0 = 0xaabbccdd11223344ull;
        constexpr std::array<std::array<uint32_t, 2>, 8> candidates{{
            {{0u, 0u}}, {{kFirst, 0u}}, {{0u, kSecond}}, {{kFirst, kSecond}},
            {{kSecond, kFirst}}, {{0u, kFirst}}, {{kSecond, 0u}}, {{0u, 0u}},
        }};

        for (const auto &input : candidates)
        {
            R5900Context seed{};
            runtime.eeScheduler().reset(ram, seed);
            runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
            auto *ctx = runtime.eeScheduler().currentContext();
            GA2T_CHECK(ctx != nullptr);
            if (!ctx)
                break;
            ::ga2::g_env.ctx = ctx;
            *ctx = R5900Context{};
            for (unsigned r = 1u; r < 32u; ++r)
                ::ga2::abi::setScalarReg(ctx->r[r], 0x1100000000000000ull + r);
            ::ga2::abi::setScalarReg(ctx->r[4], kSelf);
            ::ga2::abi::setScalarReg(ctx->r[16], kSavedS0);
            ::ga2::abi::setScalarReg(ctx->r[17], kSavedS1);
            ::ga2::abi::setScalarReg(ctx->r[29], kStack);
            ::ga2::abi::setScalarReg(ctx->r[31], kSavedRa);
            ::ga2::abi::setScalarReg(ctx->r[8], kT0);
            ctx->pc = kAddr_Game_TestFirstTwoCandidates_C03385;
            ctx->branch_pc = 0x00101000u;
            ctx->in_delay_slot = true;
            field<uint32_t>(gptr<void>(kSelf), 0x94u) = input[0];
            field<uint32_t>(gptr<void>(kSelf), 0x98u) = input[1];

            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            const uint32_t result = Game_TestFirstTwoCandidates_C03385(gptr<void>(kSelf));
            const uint32_t expected = (input[0] != 0u || input[1] != 0u) ? 1u : 0u;
            const uint64_t expectedCycles = input[0] != 0u ? 8u : (input[1] != 0u ? 40u : 32u);
            const uint64_t expectedA0 = input[0] != 0u ? input[0] : input[1];

            GA2T_CHECK(result == expected);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == expected);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4])) == expectedA0);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[16])) == kSavedS0);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[17])) == kSavedS1);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29])) == kStack);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])) == kSavedRa);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[8])) == kT0);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == kSavedS0);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == kSavedS1);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kSavedRa);
            GA2T_CHECK(ctx->branch_pc == kAddr_Game_TestFirstTwoCandidates_C03385 + 0x68u);
            GA2T_CHECK(ctx->pc == kSavedRa && !ctx->in_delay_slot);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycleStart == expectedCycles);
        }

        // A typed call does not execute guest prologue/loop charges or alter the saved context.
        R5900Context seed{};
        runtime.eeScheduler().reset(ram, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
        auto *ctx = runtime.eeScheduler().currentContext();
        GA2T_CHECK(ctx != nullptr);
        if (ctx)
        {
            ::ga2::g_env.ctx = ctx;
            *ctx = R5900Context{};
            ctx->pc = kAddr_Game_TestFirstTwoCandidates_C03385 + 0x100u;
            ctx->branch_pc = 0x00101020u;
            ctx->in_delay_slot = true;
            field<uint32_t>(gptr<void>(kSelf), 0x94u) = 0u;
            field<uint32_t>(gptr<void>(kSelf), 0x98u) = kSecond;
            const R5900Context snapshot = *ctx;
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_TestFirstTwoCandidates_C03385(gptr<void>(kSelf)) == 1u);
            GA2T_CHECK(std::memcmp(ctx, &snapshot, sizeof(*ctx)) == 0);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycleStart);
        }

        ::ga2::g_arena = oldArena;
        ::ga2::g_env.rdram = oldRdram;
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.runtime = oldRuntime;
        return counters().failures - beforeFailures;
    }
    GA2T_REGISTER(runC03385TwoCandidates);
}
GA2_END_DISC_NS
