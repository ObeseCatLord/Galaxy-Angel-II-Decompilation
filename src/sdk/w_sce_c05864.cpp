#include "ga2gen.h"

#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace { using ::ga2::gptr; }

// orig zettai 0x00272d18, mugen-1 0x0028e918, mugen-2 0x002747d8, eigou-1 0x0029b698, eigou-2 0x0028f998; cluster C05864
// Clears the word at +0x18 and bit 0 of the word at +0x10, in listing order.
void Sce_ClearWord18AndBit0At10(gptr<void> self)
{
    const uint32_t object = self.addr;
    const uint32_t loaded = ::ga2::load<uint32_t>(object + 0x10u);
    constexpr uint32_t mask = 0xfffffffeu;

    ::ga2::store<uint32_t>(object + 0x18u, 0u);
    const uint32_t result = loaded & mask;
    ::ga2::store<uint32_t>(object + 0x10u, result);

    R5900Context *const ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Sce_ClearWord18AndBit0At10)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], 0xfffffffffffffffeull); // lui v0,0xffff; ori v0,v0,0xfffe
        const int32_t signedResult = static_cast<int32_t>(result); // lw; and v1,v1,v0
        ::ga2::abi::setScalarReg(ctx->r[3], static_cast<uint64_t>(static_cast<int64_t>(signedResult)));
        ctx->branch_pc = kAddr_Sce_ClearWord18AndBit0At10 + 0x14u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    }
}

GA2_END_DISC_NS
