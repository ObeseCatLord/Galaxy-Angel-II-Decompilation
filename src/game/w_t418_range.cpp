#include "ga2gen.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x1ffe10, mugen-1 0x2194b0, mugen-2 0x2018b8, eigou-1 0x2260b0, eigou-2 0x21a520; cluster C04090
// Range update entry from C04089. Its taken branch has already loaded the cursor into v0.
int32_t C04090(::ga2::gptr<void> self, int64_t delta, ::ga2::gptr<void> current, ::ga2::gptr<void> rows)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t cursor = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]));
    ::ga2::store<uint32_t>(current.addr + 0x10, cursor + static_cast<uint32_t>(delta));
    // The first store may have changed the selector. Reload it before finding the limits.
    const uint32_t row = rows.addr + (::ga2::load<uint32_t>(self.addr + 0x50) << 5);
    const int32_t value = ::ga2::load<int32_t>(row + 0x10);
    const int32_t lower = ::ga2::load<int32_t>(row + 0x14);
    const int32_t upper = ::ga2::load<int32_t>(row + 0x18);
    if (ctx->pc == kAddr_C04090)
    {
        ::ga2::abi::setScalarReg(ctx->r[3], value);
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<int32_t>(row));
        ::ga2::abi::setScalarReg(ctx->r[5], lower);
        // In range, both remaining delay slots are empty. The last populated one belongs to the lower check.
        ctx->branch_pc = kAddr_C04090 + (value < lower ? 0x28 : value > upper ? 0x3c : 0x20);
        ctx->in_delay_slot = false;
    }
    if (value < lower)
    {
        ::ga2::store<int32_t>(row + 0x10, upper);
        return upper;
    }
    if (value > upper)
    {
        ::ga2::store<int32_t>(row + 0x10, lower);
        return 1;
    }
    return 0;
}
GA2_END_DISC_NS
