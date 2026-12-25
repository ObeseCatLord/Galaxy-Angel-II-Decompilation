#include "ga2gen.h"
#include "ga2/data_addr_wave_t6.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x22bac0, mugen-1 0x245518, mugen-2 0x22d570, eigou-1 0x252218, eigou-2 0x246588; cluster C04682
// Format 2 entry in the C04681 jump table. The dispatch has already checked for zero dimensions.
uint32_t C04682(uint64_t /*format*/, uint64_t width, uint64_t height)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t w = static_cast<uint32_t>(width), h = static_cast<uint32_t>(height);
    if (width < 0x41 && height < 0x41)
    {
        const uint32_t index = ((w - 1) >> 4) + (((h - 1) >> 3) << 2);
        if (ctx && ctx->pc == kAddr_C04682)
        {
            ::ga2::abi::setScalarReg(ctx->r[3], static_cast<int32_t>(index));
            ctx->branch_pc = kAddr_C04682 + 0x1dc;
            ctx->in_delay_slot = false;
        }
        return ::ga2::load<uint8_t>(kData_Table_2ea480 + 0x40 + index) + 1u;
    }
    const uint32_t columns = (w + 63u) >> 6, rows = (h + 63u) >> 6;
    const uint64_t count = static_cast<uint64_t>(columns) * rows;
    if (ctx && ctx->pc == kAddr_C04682)
    {
        ::ga2::abi::setScalarReg(ctx->r[3], columns);
        ctx->lo = static_cast<int32_t>(count);
        ctx->hi = static_cast<int32_t>(count >> 32);
        ctx->branch_pc = kAddr_C04682 + 0x194;
        ctx->in_delay_slot = false;
    }
    return static_cast<uint32_t>(count);
}
GA2_END_DISC_NS
