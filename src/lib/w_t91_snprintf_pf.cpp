#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

#include <cstdint>
#include <optional>

GA2_BEGIN_DISC_NS

// orig zettai 0x272090, mugen-1 0x28dc90, mugen-2 0x273b50, eigou-1 0x29aa10, eigou-2 0x28ed10; cluster C05844
// _sceSnprintf_pf (SDK symbol database match): runs the diagnostic formatter C05841 with the caller's emitter (a0), context (a1)
// and format (a3), the limit read from the word at *counter (a2) and the argument list t0..t3 spilled to a 0x80 byte frame
// (sp + 0x60 .. 0x78, the register part of the variadic area); afterwards the word at *counter is lowered by the number of
// characters the formatter reported (the word is read again, the emitter may have changed it). The frame also holds s0 at sp + 0
// (s0 is the counter pointer during the call) and ra at sp + 0x10. The result is what the formatter left in v0; v1 and a0 are
// the original's leftovers (the new count, the formatter's result).
//
// A guest entry (ctx->pc == the entry) lowers sp by hand and leaves the continuation state of the original in the context (sp
// restored, ra and s0 reloaded, pc = ra, branch_pc = the jr); a C++ call uses a GuestFrame and gives pc, branch_pc and
// in_delay_slot back as it found them. The formatter takes its inputs from the guest registers and the pc, so it is entered
// through the guest-frame call-out (the original's jal at entry + 0x24).
int64_t _sceSnprintf_pf(uint64_t emit, uint64_t context, uint64_t counter, uint64_t format, uint64_t arg4,
                        uint64_t arg5, uint64_t arg6, uint64_t arg7)
{
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, s0 = 16u, sp = 29u, ra = 31u;
    constexpr uint32_t entry = kAddr__sceSnprintf_pf;
    constexpr uint32_t formatter = kAddr_Libc_DiagnosticFormatter_C05841;
    auto &env = ::ga2::g_env;
    if (!env.ctx || !env.runtime)
        ::ga2::fatal("_sceSnprintf_pf outside a native call");
    const auto reg = [&](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx->r[index])); };
    const auto set = [&](unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(env.ctx->r[index], value); };
    const auto setWord = [&](unsigned index, uint32_t value) { set(index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)))); };

    const bool guest = env.ctx->pc == entry;
    const uint32_t savedPc = env.ctx->pc, savedBranch = env.ctx->branch_pc;
    const bool savedDelay = env.ctx->in_delay_slot;
    std::optional<::ga2::GuestFrame> temporary;
    uint32_t frame;
    if (guest)
    {
        frame = static_cast<uint32_t>(reg(sp)) - 0x80u; // addiu sp, sp, -0x80
        setWord(sp, frame);
    }
    else
        frame = temporary.emplace(0x80u).addr();

    ::ga2::store<uint64_t>(frame, reg(s0));
    ::ga2::store<uint64_t>(frame + 0x60u, arg4);
    set(s0, counter); // daddu s0, a2, zero: the whole register (a2 is the pointer to the count word; lw / sw use its low word)
    ::ga2::store<uint64_t>(frame + 0x10u, reg(ra));
    setWord(t0, frame + 0x60u);
    setWord(a2, ::ga2::load<uint32_t>(static_cast<uint32_t>(counter)));
    ::ga2::store<uint64_t>(frame + 0x68u, arg5);
    ::ga2::store<uint64_t>(frame + 0x70u, arg6);
    set(a0, emit);
    set(a1, context);
    set(a3, format);
    env.ctx->branch_pc = entry + 0x24u;
    ::ga2::store<uint64_t>(frame + 0x78u, arg7); // delay slot of the jal
    ::ga2::abi::calloutGuestFrame(formatter, entry + 0x24u);

    const uint32_t remaining = ::ga2::load<uint32_t>(static_cast<uint32_t>(reg(s0)));
    set(a0, reg(v0));
    set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    setWord(v1, remaining - static_cast<uint32_t>(reg(a0)));
    ::ga2::store<uint32_t>(static_cast<uint32_t>(reg(s0)), static_cast<uint32_t>(reg(v1)));
    set(s0, ::ga2::load<uint64_t>(frame));
    if (guest)
    {
        setWord(sp, frame + 0x80u);
        env.ctx->pc = static_cast<uint32_t>(reg(ra));
        env.ctx->branch_pc = entry + 0x44u;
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
