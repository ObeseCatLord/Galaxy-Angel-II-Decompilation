#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;

    int runWCallI2()
    {
        const int before = counters().failures;
        uint8_t *oldRam = ::ga2::g_env.rdram;
        R5900Context *oldCtx = ::ga2::g_env.ctx;
        uint8_t *oldArena = ::ga2::g_arena;
        PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        if (runtime.memory().getRDRAM())
        {
            auto *ram = runtime.memory().getRDRAM();
            R5900Context initial{};
            runtime.eeScheduler().reset(ram, initial);
            runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
            R5900Context *ctx = runtime.eeScheduler().currentContext();
            GA2T_CHECK(ctx != nullptr);
            if (ctx)
            {
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_arena = ram;
                constexpr uint32_t self = 0x900000u, child = 0x900100u, stack = 0x910000u;
                for (unsigned r = 1; r < 32; ++r)
                    ::ga2::abi::setScalarReg(ctx->r[r], 0x12340000u + r);
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 0u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123400u);
                ctx->pc = kAddr_Game_C03364;
                ctx->branch_pc = 0x112233u;
                ctx->in_delay_slot = true;
                const uint64_t beforeRa = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
                Game_C03364(gptr<void>(self), 0u);
                GA2T_CHECK(ctx->pc == beforeRa);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03364 + 0x24u);
                GA2T_CHECK(!ctx->in_delay_slot);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29])) == stack);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5])) == 0u);

                // Set-bit tail path: null release avoids touching allocator objects while exercising C00060's guest frame.
                ::ga2::abi::setScalarReg(ctx->r[4], 0u);
                ::ga2::abi::setScalarReg(ctx->r[5], 1u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123480u);
                ctx->pc = kAddr_Game_C03364;
                Game_C03364(gptr<void>(0u), 1u);
                GA2T_CHECK(ctx->pc == 0x00123480u);
                GA2T_CHECK(ctx->branch_pc == kAddr_C00060 + 0x28u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29])) == stack);
                GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == 0x00123480u);

                // C00024's null-payload path still returns through the wrapper's saved frame.
                ::ga2::abi::setScalarReg(ctx->r[4], 0u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x001234c0u);
                ctx->pc = kAddr_Game_C03528;
                Game_C03528(gptr<void>(0u));
                GA2T_CHECK(ctx->pc == 0x001234c0u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03528 + 0x28u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29])) == stack);

                ::ga2::store<uint32_t>(self + 8u, child);
                ::ga2::store<uint32_t>(child + 0x30u, 0x80000000u);
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123500u);
                ctx->pc = kAddr_Game_C03720;
                GA2T_CHECK(Game_C03720(gptr<void>(self)) == 1u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == 1u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03720 + 0x18u);
                GA2T_CHECK(ctx->pc == 0x00123500u);

                ::ga2::store<uint32_t>(child + 0x30u, 0u);
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123580u);
                ctx->pc = kAddr_Game_C03720;
                GA2T_CHECK(Game_C03720(gptr<void>(self)) == 0u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == 0u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03720 + 0x18u);
                GA2T_CHECK(ctx->pc == 0x00123580u);

                // C04024 forward list walk, including two C04532 taken-backedge checkpoints.
                constexpr uint32_t list = 0x900400u, sentinel = list + 0x10u, first = list + 0x100u;
                constexpr uint32_t step = 0x20u;
                field<uint32_t>(gptr<void>(self), 4u) = list;
                field<uint32_t>(gptr<void>(list), 0x18u) = 5u;
                field<uint32_t>(gptr<void>(sentinel), 0u) = first;
                field<uint32_t>(gptr<void>(sentinel), 4u) = first + 4u * step;
                for (uint32_t j = 0; j < 5u; ++j)
                {
                    const uint32_t node = first + j * step;
                    field<uint32_t>(gptr<void>(node), 0u) = j == 4u ? sentinel : node + step;
                    field<uint32_t>(gptr<void>(node), 4u) = j == 0u ? sentinel : node - step;
                }
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 2u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123600u);
                ctx->pc = kAddr_Game_C04024;
                GA2T_CHECK(Game_C04024(gptr<void>(self), 2).addr == first + 2u * step);
                GA2T_CHECK(ctx->pc == 0x00123600u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Common_ListNodeAt + 0x30u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])) == first + 2u * step);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5])) == 2u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[6])) == sentinel);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[3])) == 2u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == first + 2u * step);

                // Reverse walk starts at the tail; index four needs no backedge.
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 4u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123640u);
                ctx->pc = kAddr_Game_C04024;
                GA2T_CHECK(Game_C04024(gptr<void>(self), 4).addr == first + 4u * step);
                GA2T_CHECK(ctx->pc == 0x00123640u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Common_ListNodeAt + 0x78u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])) == first + 4u * step);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5])) == 0u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[3])) == 0u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == first + 4u * step);

                // Positive out-of-range indices return zero at the initial unsigned bound branch.
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 5u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123660u);
                ctx->pc = kAddr_Game_C04024;
                GA2T_CHECK(Game_C04024(gptr<void>(self), 5).addr == 0u);
                GA2T_CHECK(ctx->pc == 0x00123660u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Common_ListNodeAt + 8u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == 0u);

                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], ~uint64_t(0));
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123680u);
                ctx->pc = kAddr_Game_C04024;
                GA2T_CHECK(Game_C04024(gptr<void>(self), -1).addr == 0u);
                GA2T_CHECK(ctx->pc == 0x00123680u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C04024 + 0x24u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29])) == stack);

                // C03563 positive child update and nonpositive clear, with caller/callee return checkpoints.
                constexpr uint32_t childRate = 0x901000u;
                field<uint32_t>(gptr<void>(self), 0xa0u + 0x50u) = childRate;
                ctx->f[12] = 1.5f;
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 1u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123700u);
                ctx->pc = kAddr_Game_C03563;
                Game_C03563(gptr<void>(self), 1u);
                GA2T_CHECK(ctx->pc == 0x00123700u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03563 + 0x2cu);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2])) == 2u);
                GA2T_CHECK(::ga2::load<uint32_t>(childRate + 0x1c04u) == 2u);
                GA2T_CHECK(::ga2::load<uint32_t>(childRate + 0x1c1cu) == 0x3fc00000u);
                GA2T_CHECK(::ga2::load<uint32_t>(childRate + 0x1c20u) == 0x3fc00000u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])) == childRate);

                field<uint32_t>(gptr<void>(self), 0x50u) = childRate;
                ctx->f[12] = -0.5f;
                ::ga2::store<uint32_t>(childRate + 0x1c08u, 0xabcdef01u);
                ::ga2::store<uint32_t>(childRate + 0x1c0cu, 0xabcdef02u);
                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 0u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123780u);
                ctx->pc = kAddr_Game_C03563;
                Game_C03563(gptr<void>(self), 0u);
                GA2T_CHECK(ctx->pc == 0x00123780u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03563 + 0x2cu);
                GA2T_CHECK(::ga2::load<uint32_t>(childRate + 0x1c08u) == 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(childRate + 0x1c0cu) == 0u);

                ::ga2::abi::setScalarReg(ctx->r[4], self);
                ::ga2::abi::setScalarReg(ctx->r[5], 4u);
                ::ga2::abi::setScalarReg(ctx->r[29], stack);
                ::ga2::abi::setScalarReg(ctx->r[31], 0x00123800u);
                ctx->pc = kAddr_Game_C03563;
                Game_C03563(gptr<void>(self), 4u);
                GA2T_CHECK(ctx->pc == 0x00123800u);
                GA2T_CHECK(ctx->branch_pc == kAddr_Game_C03563 + 0x2cu);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2])) == 20u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[3])) == 0u);
            }
        }
        ::ga2::g_env.rdram = oldRam;
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.runtime = oldRuntime;
        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallI2);
}
GA2_END_DISC_NS
