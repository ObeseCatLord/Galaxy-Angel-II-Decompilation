// Wave t95, lib: sceVprintf (SDK symbol database match, C05847), the va_list form of the buffered diagnostic printer.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

#include <cstdint>
#include <optional>

GA2_BEGIN_DISC_NS

// orig zettai 0x00272160, mugen-1 0x0028dd60, mugen-2 0x00273c20, eigou-1 0x0029aae0, eigou-2 0x0028ede0; cluster C05847
// sceVprintf(format, va_list): masks interrupts with DIntr (its result stays in s0), runs the diagnostic formatter C05841 with the
// buffered output callback C05842 (a0), a1 = the new sp (the first word of the 0x50 byte frame, zeroed in DIntr's delay slot, is the
// context), limit a2 = -1 (the whole register), format a3 and the argument list t0 (both whole registers moved from a0 and a1), then
// EIntr when DIntr returned non-zero. The result is what the last callee left in v0 (EIntr's when it ran, else the formatter's).
// The frame holds s0 at +0x10, s1 (the format) at +0x20, s2 (the argument list) at +0x30 and ra at +0x40.
// The formatter takes its inputs from the guest registers and the pc, so it is entered through the guest-frame call-out (the
// original's jal at entry + 0x40); DIntr and EIntr are the jals at entry + 0x1c and + 0x50 with the 8 cycle dispatch charge. A guest
// entry (ctx->pc == the entry) lowers sp by hand and leaves the continuation state of the original in the context (sp restored, ra
// and s0..s2 reloaded, pc = ra, branch_pc = the jr); a C++ call uses a GuestFrame and gives pc, branch_pc and in_delay_slot back as
// it found them.
int64_t sceVprintf(uint64_t format, uint64_t arguments)
{
    constexpr unsigned v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, sp = 29u, ra = 31u;
    constexpr uint32_t entry = kAddr_sceVprintf;
    auto &env = ::ga2::g_env;
    if (!env.ctx || !env.runtime)
        ::ga2::fatal("sceVprintf outside a native call");
    auto &scheduler = env.runtime->eeScheduler();
    const auto reg = [&](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx->r[index])); };
    const auto set = [&](unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(env.ctx->r[index], value); };
    const auto setWord = [&](unsigned index, uint32_t value) { set(index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)))); };
    const auto interruptCall = [&](uint32_t callSite, uint32_t target, int32_t (*function)()) {
        const uint64_t epoch = scheduler.fiberEpoch();
        env.ctx->branch_pc = callSite;
        setWord(ra, callSite + 8u);
        env.ctx->pc = target;
        env.ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        function();
        if (scheduler.fiberBoundaries(env.ctx) && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(env.ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    };

    const bool guest = env.ctx->pc == entry;
    const uint32_t savedPc = env.ctx->pc, savedBranch = env.ctx->branch_pc;
    const bool savedDelay = env.ctx->in_delay_slot;
    std::optional<::ga2::GuestFrame> temporary;
    uint32_t frame;
    if (guest)
    {
        frame = static_cast<uint32_t>(reg(sp)) - 0x50u; // addiu sp, sp, -0x50
        setWord(sp, frame);
    }
    else
    {
        frame = temporary.emplace(0x50u).addr(); // sp lowered by the frame; a0 / a1 are the call's arguments
        set(a0, format);
        set(a1, arguments);
    }

    ::ga2::store<uint64_t>(frame + 0x30u, reg(s2));
    ::ga2::store<uint64_t>(frame + 0x20u, reg(s1));
    set(s2, reg(a1)); // daddu s2, a1, zero
    ::ga2::store<uint64_t>(frame + 0x10u, reg(s0));
    set(s1, reg(a0)); // daddu s1, a0, zero
    ::ga2::store<uint64_t>(frame + 0x40u, reg(ra));
    ::ga2::store<uint32_t>(frame, 0u); // delay slot of the jal to DIntr
    interruptCall(entry + 0x1cu, kAddr_DIntr, &DIntr);

    set(s0, reg(v0)); // daddu s0, v0, zero
    setWord(a0, kAddr_Libc_EmitBufferedDiagnosticChar_C05842);
    set(a2, ~0ull); // lui a2, 0xffff; ori a2, a2, 0xffff (delay slot): the whole register
    set(a3, reg(s1));
    set(t0, reg(s2));
    set(a1, reg(sp));
    env.ctx->branch_pc = entry + 0x40u;
    ::ga2::abi::calloutGuestFrame(kAddr_Libc_DiagnosticFormatter_C05841, entry + 0x40u);

    set(ra, ::ga2::load<uint64_t>(frame + 0x40u)); // delay slot of the beqz
    if (reg(s0) != 0u)
        interruptCall(entry + 0x50u, kAddr_EIntr, &EIntr);
    set(ra, ::ga2::load<uint64_t>(frame + 0x40u));
    set(s2, ::ga2::load<uint64_t>(frame + 0x30u));
    set(s1, ::ga2::load<uint64_t>(frame + 0x20u));
    set(s0, ::ga2::load<uint64_t>(frame + 0x10u));
    if (guest)
    {
        setWord(sp, frame + 0x50u);
        env.ctx->pc = static_cast<uint32_t>(reg(ra));
        env.ctx->branch_pc = entry + 0x68u;
        env.ctx->in_delay_slot = false;
    }
    else
    {
        env.ctx->pc = savedPc;
        env.ctx->branch_pc = savedBranch;
        env.ctx->in_delay_slot = savedDelay;
    }
    return static_cast<int64_t>(reg(v0));
}

GA2_END_DISC_NS
