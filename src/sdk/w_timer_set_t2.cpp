#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x00279598, mugen-1 0x00295198, mugen-2 0x0027b058, eigou-1 0x002a1f18, eigou-2 0x00296218; cluster C05989
// libkernel SetT2 restores the caller's EIE value, writes the timer register, and returns through ErrorEPC.
void SetT2(uint32_t address, uint32_t value)
{
    auto &env = ::ga2::g_env;
    R5900Context &ctx = *env.ctx;
    const uint32_t entry = kAddr_SetT2;
    const uint32_t savedEie = ::ga2::cop0::status() & ::ga2::cop0::kStatusEie;
    ::ga2::abi::setScalarReg(ctx.r[3], savedEie);
    ::ga2::abi::setScalarReg(ctx.r[6], ::ga2::cop0::kStatusEie);
    ctx.branch_pc = entry + 0x0cu;
    ctx.in_delay_slot = false;

    // DI clears EIE before the first poll, so the generated loop's backedge is untaken.
    if (savedEie != 0u)
        ::ga2::cop0::di();
    const uint32_t status = ((::ga2::cop0::status() | 6u) ^ 2u) | savedEie;
    ::ga2::abi::setScalarReg(ctx.r[2], signWord(status));
    ::ga2::cop0::setStatus(status);

    ctx.pc = entry + 0x58u;
    ::ga2::store<uint32_t>(address, value);
    ctx.cop0_errorepc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    // Status.ERL is set by the preceding MTC0. ERET clears ERL and the reservation.
    ctx.pc = ctx.cop0_errorepc;
    ctx.cop0_status &= ~4u;
    env.runtime->clearLLBit(&ctx);
}

namespace
{
    void setTimerRegister(uint32_t target, uint64_t value)
    {
        auto &ctx = *::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx.r[5], value);
        ::ga2::abi::setScalarReg(ctx.r[4], signWord(target));
        SetT2(target, static_cast<uint32_t>(value));
    }
}

// orig zettai 0x00279608, mugen-1 0x00295208, mugen-2 0x0027b0c8, eigou-1 0x002a1f88, eigou-2 0x00296288; cluster C05990
// The inline tail passes the Timer 2 COUNT alias to SetT2.
void Sce_SetTimer2Count_C05990(uint64_t value)
{
    setTimerRegister(0xb0001000u, value);
}

// orig zettai 0x00279618, mugen-1 0x00295218, mugen-2 0x0027b0d8, eigou-1 0x002a1f98, eigou-2 0x00296298; cluster C05991
// The inline tail passes the Timer 2 MODE alias to SetT2.
void Sce_SetTimer2Mode_C05991(uint64_t value)
{
    setTimerRegister(0xb0001010u, value);
}

// orig zettai 0x00279628, mugen-1 0x00295228, mugen-2 0x0027b0e8, eigou-1 0x002a1fa8, eigou-2 0x002962a8; cluster C05992
// The inline tail passes the Timer 2 COMPARE alias to SetT2.
void Sce_SetTimer2Compare_C05992(uint64_t value)
{
    setTimerRegister(0xb0001020u, value);
}

GA2_END_DISC_NS
