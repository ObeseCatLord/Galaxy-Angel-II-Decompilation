#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

#include <cstdint>
#include <optional>

GA2_BEGIN_DISC_NS

// orig zettai 0x2720e0, mugen-1 0x28dce0, mugen-2 0x273ba0, eigou-1 0x29aa60, eigou-2 0x28ed60; cluster C05845
// sceVsnprintf(buffer, limit, format, arguments) (SDK symbol database match): a 0x20 byte frame holds the buffer pointer (low word)
// at sp + 0 and ra at sp + 0x10. The diagnostic formatter C05841 then runs with a0 = its in-memory emitter (the formatter + 0xd18
// entry on every disc, the lui / addiu pair of the listing), a1 = the frame (the emitter's cursor word is the buffer pointer),
// a2 = limit, a3 = format and t0 = arguments (the argument list pointer), all moved up from a1, a2, a3 as whole registers. The result
// is whatever the formatter left in v0.
//
// A guest entry (ctx->pc == the entry) lowers sp by hand and leaves the continuation state of the original in the context (sp
// restored, ra reloaded, pc = ra, branch_pc = the jr); a C++ call uses a GuestFrame and gives pc, branch_pc and in_delay_slot
// back as it found them. The formatter takes its inputs from the guest registers and the pc, so it is entered through the
// guest-frame call-out (the original's jal at entry + 0x24).
int64_t sceVsnprintf(::ga2::gptr<char> buffer, uint64_t limit, uint64_t format, uint64_t arguments)
{
    constexpr unsigned v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, sp = 29u, ra = 31u;
    constexpr uint32_t entry = kAddr_sceVsnprintf;
    constexpr uint32_t formatter = kAddr_Libc_DiagnosticFormatter_C05841;
    constexpr uint32_t memoryEmitter = formatter + 0xd18u;
    auto &env = ::ga2::g_env;
    if (!env.ctx || !env.runtime)
        ::ga2::fatal("sceVsnprintf outside a native call");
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
        frame = static_cast<uint32_t>(reg(sp)) - 0x20u; // addiu sp, sp, -0x20
        setWord(sp, frame);
    }
    else
        frame = temporary.emplace(0x20u).addr();

    ::ga2::store<uint32_t>(frame, buffer.addr);
    ::ga2::store<uint64_t>(frame + 0x10u, reg(ra));
    set(t0, arguments);
    set(a3, format);
    set(a2, limit);
    setWord(a0, memoryEmitter);
    setWord(a1, frame);
    env.ctx->branch_pc = entry + 0x24u;
    env.ctx->in_delay_slot = false;
    ::ga2::abi::calloutGuestFrame(formatter, entry + 0x24u);

    set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    if (guest)
    {
        setWord(sp, frame + 0x20u);
        env.ctx->pc = static_cast<uint32_t>(reg(ra));
        env.ctx->branch_pc = entry + 0x30u;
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
