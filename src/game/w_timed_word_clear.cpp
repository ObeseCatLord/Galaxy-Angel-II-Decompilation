#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    void setWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }
}

// orig zettai 0x00190650, mugen-1 0x0019dd30, mugen-2 0x001920f0, eigou-1 0x001a31d0, eigou-2 0x0019e8b8; cluster C02355
// Clears consecutive words. The full-width count gates entry, then each decrement is an EE ADDIU.
void Game_ClearWordArray_C02355(uint64_t, ::ga2::gptr<void> output, int64_t count)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_ClearWordArray_C02355;
    if (count <= 0)
    {
        // Both the early branch and the JR have a NOP delay slot.
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        return;
    }

    uint32_t address = output.addr;
    uint32_t remaining = static_cast<uint32_t>(count);
    while (true)
    {
        remaining -= 1u;
        setWord(*ctx, 6, remaining);
        ctx->pc = entry + 0xcu;
        ::ga2::store<uint32_t>(address, 0u);
        address += 4u;
        setWord(*ctx, 5, address);
        ctx->branch_pc = entry + 0x1cu;
        ctx->in_delay_slot = false;
        if (remaining == 0u)
            break;
        ctx->pc = entry + 8u;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
        address = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5]));
        remaining = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[6]));
    }

    ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
}

GA2_END_DISC_NS
