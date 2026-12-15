#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void ReturnImmediately_C03682();
void Game_C02094(float value, ::ga2::gptr<void> self);
void Common_ClearNonTwoState_C00499(::ga2::gptr<void> slot);
int32_t Common_C00139(::ga2::gptr<void> self, int32_t index);

namespace
{
    uint64_t scalar(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void set64(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    void set32(unsigned index, uint32_t value)
    {
        set64(index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    uint32_t low32(uint64_t value) { return static_cast<uint32_t>(value); }

    void beginFrame(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = entry;
        const uint32_t sp = low32(scalar(29u));
        const uint32_t frameSp = sp - 0x10u;
        set32(29u, frameSp);
        ::ga2::at<uint64_t>(frameSp) = scalar(31u);
    }

    void finishFrame(uint32_t entry, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = low32(scalar(29u));
        set64(31u, ::ga2::at<uint64_t>(sp));
        const uint32_t returnPc = low32(scalar(31u));
        set32(29u, sp + 0x10u);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }

    void dispatchCall(uint32_t entry, uint32_t callOffset, uint32_t callee)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set32(31u, entry + callOffset + 8u);
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        ctx->pc = callee;
    }

    void finishDispatch(uint64_t epoch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
}

// orig zettai 0x001e5150, mugen-1 0x001fd830, mugen-2 0x001e6bf8, eigou-1 0x00208068, eigou-2 0x001fe410; cluster C03681
// Forwards t0 and a3 through the JAL delay slot, charges the dispatch edge, and returns through the saved frame.
void Game_CallReturnImmediately_C03681()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_CallReturnImmediately_C03681;
    ctx->pc = entry;

    const uint64_t entryRa = scalar(31u);
    const uint32_t frameSp = static_cast<uint32_t>(scalar(29u)) - 0x10u;
    set32(29u, frameSp);
    ::ga2::at<uint64_t>(frameSp) = entryRa;

    set64(4u, scalar(8u)); // daddu a0,t0,zero
    set32(31u, entry + 0x14u); // JAL link
    set64(5u, scalar(7u)); // delay slot: daddu a1,a3,zero
    ctx->branch_pc = entry + 0x0cu;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_ReturnImmediately_C03682;

    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);

    ctx = ::ga2::g_env.ctx;
    ReturnImmediately_C03682(); // C03682 is exactly JR ra with no delay instruction on every disc.
    ctx = ::ga2::g_env.ctx;
    ctx->pc = low32(scalar(31u)); // Its JR transfers to the JAL continuation without changing branch_pc.
    if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }

    // Parent continuation: ld ra,0(sp); jr ra; addiu sp,sp,0x10 in the delay slot.
    const uint32_t liveSp = static_cast<uint32_t>(scalar(29u));
    set64(31u, ::ga2::at<uint64_t>(liveSp));
    const uint32_t returnPc = static_cast<uint32_t>(scalar(31u));
    set32(29u, liveSp + 0x10u);
    ctx->branch_pc = entry + 0x18u;
    ctx->in_delay_slot = false;
    ctx->pc = returnPc;
}


// orig zettai 0x0017c290, mugen-1 0x00186fb0, mugen-2 0x0017dd30, eigou-1 0x0018aed8, eigou-2 0x00187ad0; cluster C02093
// Dispatches C02094 with the inherited a0 and f12, then restores the caller frame.
void Game_CallC02094_C02093()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x0017c2b0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callee = 0x00186fd0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x0017dd50u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callee = 0x0018aef8u;
#else
    constexpr uint32_t callee = 0x00187af0u;
#endif
    const uint32_t entry = kAddr_Game_CallC02094_C02093;
    beginFrame(entry);
    dispatchCall(entry, 0x08u, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    auto *ctx = ::ga2::g_env.ctx;
    Game_C02094(ctx->f[12], ::ga2::gptr<void>(low32(scalar(4u))));
    finishDispatch(epoch);
    finishFrame(entry, 0x14u);
}

// orig zettai 0x001bcd98, mugen-2 0x001be838; cluster C07151
// Dispatches the native clear-state leaf and returns through the saved frame.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_ClearNonTwoState_C07151()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x0011ac70u;
#else
    constexpr uint32_t callee = 0x0011acf0u;
#endif
    const uint32_t entry = kAddr_Game_ClearNonTwoState_C07151;
    beginFrame(entry);
    dispatchCall(entry, 0x08u, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    Common_ClearNonTwoState_C00499(::ga2::gptr<void>(low32(scalar(4u))));
    finishDispatch(epoch);
    finishFrame(entry, 0x14u);
}
#endif

// orig zettai 0x00106718, mugen-1 0x00106778, mugen-2 0x001067a0, eigou-1 0x00106778, eigou-2 0x00106778; cluster C00115
// Applies the stack-restoring J delay slot before transferring to the native common leaf.
void Common_TailCall_C00139_C00115()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x00107420u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x001074a8u;
#else
    constexpr uint32_t callee = 0x00107480u;
#endif
    const uint32_t entry = kAddr_Common_TailCall_C00139_C00115;
    beginFrame(entry);
    set32(4u, low32(scalar(4u)) + 0x143cu); // addiu a0,a0,0x143c
    set64(31u, ::ga2::at<uint64_t>(low32(scalar(29u)))); // ld ra,0(sp)
    const uint32_t sp = low32(scalar(29u));
    set32(29u, sp + 0x10u); // J delay slot
    auto *ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = entry + 0x10u;
    ctx->in_delay_slot = false;
    ctx->pc = callee;
    Common_C00139(::ga2::gptr<void>(low32(scalar(4u))), static_cast<int32_t>(low32(scalar(5u))));
}

GA2_END_DISC_NS
