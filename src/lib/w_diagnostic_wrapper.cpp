#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x272250, mugen-1 0x28de50, mugen-2 0x273d10, eigou-1 0x29abd0, eigou-2 0x28eed0; cluster C05849
// Save the diagnostic arguments in the guest variadic area and run the formatter with interrupts masked.
int64_t Libc_PrintDiagnostic_C05849(::ga2::gptr<const char>, uint64_t, uint64_t, uint64_t,
                                  uint64_t, uint64_t, uint64_t, uint64_t)
{
    constexpr uint32_t entry = kAddr_Libc_PrintDiagnostic_C05849;
    constexpr unsigned v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t3 = 11u;
    constexpr unsigned s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;
    auto &env = ::ga2::g_env;
    auto &scheduler = env.runtime->eeScheduler();
    const auto reg = [&](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx->r[index])); };
    const auto set = [&](unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(env.ctx->r[index], value); };
    const auto setWord = [&](unsigned index, uint32_t value) { set(index, static_cast<int32_t>(value)); };
    const auto interruptCall = [&](uint32_t site, uint32_t target, int32_t (*function)()) {
        const uint64_t epoch = scheduler.fiberEpoch();
        setWord(ra, site + 8u);
        env.ctx->pc = target;
        env.ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        function();
        if (scheduler.fiberBoundaries(env.ctx) && scheduler.fiberEpoch() != epoch &&
            !scheduler.fiberVirtualPass(env.ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    };

    const uint32_t frame = static_cast<uint32_t>(reg(sp)) - 0xc0u;
    setWord(sp, frame);
    ::ga2::store<uint64_t>(frame + 0x10u, reg(s0));
    ::ga2::store<uint64_t>(frame + 0x20u, reg(s1));
    set(s0, reg(a0));
    ::ga2::store<uint64_t>(frame + 0x30u, reg(ra));
    for (unsigned arg = a1; arg <= t3; ++arg)
        ::ga2::store<uint64_t>(frame + 0x88u + (arg - a1) * 8u, reg(arg));
    env.ctx->branch_pc = entry + 0x30u;
    ::ga2::store<uint32_t>(frame, 0u);
    interruptCall(entry + 0x30u, kAddr_DIntr, &DIntr);

    setWord(a0, kAddr_Libc_EmitDiagnosticChar_C05843);
    set(s1, reg(v0));
    set(a3, reg(s0));
    set(a1, reg(sp));
    setWord(a2, 0xffffffffu);
    setWord(t0, frame + 0x88u);
    env.ctx->branch_pc = entry + 0x54u;
    ::ga2::abi::calloutGuestFrame(kAddr_Libc_DiagnosticFormatter_C05841, entry + 0x54u);

    if (reg(s1) != 0u)
        interruptCall(entry + 0x64u, kAddr_EIntr, &EIntr);
    set(ra, ::ga2::load<uint64_t>(frame + 0x30u));
    set(s1, ::ga2::load<uint64_t>(frame + 0x20u));
    set(s0, ::ga2::load<uint64_t>(frame + 0x10u));
    setWord(sp, frame + 0xc0u);
    env.ctx->pc = static_cast<uint32_t>(reg(ra));
    env.ctx->branch_pc = entry + 0x78u;
    env.ctx->in_delay_slot = false;
    return static_cast<int64_t>(reg(v0));
}

GA2_END_DISC_NS
