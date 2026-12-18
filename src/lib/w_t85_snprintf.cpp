#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"

#include <cstdint>
#include <optional>

GA2_BEGIN_DISC_NS

// orig zettai 0x272118, mugen-1 0x28dd18, mugen-2 0x273bd8, eigou-1 0x29aa98, eigou-2 0x28ed98; cluster C05846
// sceSnprintf(buffer, limit, format, a3..t3) (SDK symbol database match): a 0x90 byte frame holds the buffer pointer (low word)
// at sp + 0, ra at sp + 0x10 and the five register arguments a3, t0, t1, t2, t3 at sp + 0x68 .. 0x88 (the variadic area that runs on
// into the caller's own stack arguments). The diagnostic formatter C05841 then runs with a0 = its in-memory emitter (the
// formatter + 0xd18 entry on every disc), a1 = the frame (the emitter's cursor word is the buffer pointer), a2 = limit,
// a3 = format (both whole registers moved up from a1 and a2) and t0 = sp + 0x68 (the argument list). The result is whatever the
// formatter left in v0.
//
// A guest entry (ctx->pc == the entry) lowers sp by hand and leaves the continuation state of the original in the context
// (sp restored, ra reloaded, pc = ra, branch_pc = the jr); a C++ call uses a GuestFrame and gives pc, branch_pc and in_delay_slot
// back as it found them. The formatter takes its inputs from the guest registers and the pc, so it is entered through the
// guest-frame call-out (the original's jal at entry + 0x34).
int64_t sceSnprintf(::ga2::gptr<char> buffer, uint64_t limit, uint64_t format, uint64_t arg3, uint64_t arg4, uint64_t arg5,
                    uint64_t arg6, uint64_t arg7)
{
    constexpr unsigned v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, sp = 29u, ra = 31u;
    constexpr uint32_t entry = kAddr_sceSnprintf;
    constexpr uint32_t formatter = kAddr_Libc_DiagnosticFormatter_C05841;
    constexpr uint32_t memoryEmitter = formatter + 0xd18u;
    auto &env = ::ga2::g_env;
    if (!env.ctx || !env.runtime)
        ::ga2::fatal("sceSnprintf outside a native call");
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
        frame = static_cast<uint32_t>(reg(sp)) - 0x90u; // addiu sp, sp, -0x90
        setWord(sp, frame);
    }
    else
        frame = temporary.emplace(0x90u).addr();

    ::ga2::store<uint64_t>(frame + 0x68u, arg3);
    ::ga2::store<uint32_t>(frame, buffer.addr);
    ::ga2::store<uint64_t>(frame + 0x70u, arg4);
    ::ga2::store<uint64_t>(frame + 0x10u, reg(ra));
    ::ga2::store<uint64_t>(frame + 0x78u, arg5);
    ::ga2::store<uint64_t>(frame + 0x80u, arg6);
    ::ga2::store<uint64_t>(frame + 0x88u, arg7);
    set(a3, format);
    set(a2, limit);
    setWord(a0, memoryEmitter);
    setWord(a1, frame);
    setWord(t0, frame + 0x68u);
    env.ctx->branch_pc = entry + 0x34u;
    env.ctx->in_delay_slot = false;
    ::ga2::abi::calloutGuestFrame(formatter, entry + 0x34u);

    set(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    if (guest)
    {
        setWord(sp, frame + 0x90u);
        env.ctx->pc = static_cast<uint32_t>(reg(ra));
        env.ctx->branch_pc = entry + 0x40u;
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
