// C05121 is matched to the SDK symbol sceGsResetPath in the SDK symbol database.
#include "ga2gen.h"

#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    inline void setSigned32(unsigned reg, uint32_t value)
    {
        auto &ctx = *::ga2::g_env.ctx;
        const __m128i lo = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(value)));
        const __m128i hi = _mm_srli_si128(ctx.r[reg], 8);
        ctx.r[reg] = _mm_unpacklo_epi64(lo, hi);
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTransferData = 0x002cfc50u;
    constexpr uint32_t kEntry = 0x00247e00u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTransferData = 0x002ec250u;
    constexpr uint32_t kEntry = 0x00261a00u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTransferData = 0x002d1750u;
    constexpr uint32_t kEntry = 0x002498b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTransferData = 0x002fa350u;
    constexpr uint32_t kEntry = 0x0026e778u;
#else
    constexpr uint32_t kTransferData = 0x002ed310u;
    constexpr uint32_t kEntry = 0x00262a70u;
#endif
} // namespace

// orig zettai 0x00247e00, mugen-1 0x00261a00, mugen-2 0x002498b0, eigou-1 0x0026e778, eigou-2 0x00262a70; cluster C05121
// sceGsResetPath (SDK symbol match): reset VIF1, set VIF1_ERR, update FBRST through the translated VI28 mask,
// submit the two data quadwords to VIF1_FIFO, then write GIF_CTRL. The original CTC2 mask (0x00000C0C) drops
// the ORed 0x200 bit and clears unsupported incoming FBRST bits.
void C05121_sceGsResetPath()
{
    using ::ga2::load128;
    using ::ga2::store;
    using ::ga2::store128;
    auto &ctx = *::ga2::g_env.ctx;

    setSigned32(7, 1u); // addiu a3,zero,1
    setSigned32(2, 0x10003c10u);
    setSigned32(3, 0x10000000u); // lui v1,0x1000
    ctx.pc = kEntry + 0x10u;
    store<uint32_t>(0x10003c10u, 1u);

    setSigned32(3, 0x10003c20u);
    setSigned32(2, 2u);
    setSigned32(4, 0u); // daddu a0,zero,zero at entry+0x1c
    ctx.pc = kEntry + 0x20u;
    store<uint32_t>(0x10003c20u, 2u);

    // CFC2 a0,VI28; ORI a0,a0,0x200; CTC2 a0,VI28.
    // VuTranslator maps VI28 to vu0_fbrst, and CTC2 applies this exact mask.
    ::ga2::g_env.ctx->vu0_fbrst = (::ga2::g_env.ctx->vu0_fbrst | 0x200u) & 0x00000c0cu;

    setSigned32(5, kTransferData);
    setSigned32(6, 0x10005000u);
    const __m128i first = load128(kTransferData);
    ::ga2::setGpr128(4, first);
    setSigned32(3, 0x10003000u);
    ctx.pc = kEntry + 0x54u;
    store128(0x10005000u, first);

    const __m128i second = load128(kTransferData + 0x10u);
    ::ga2::setGpr128(2, second);
    ctx.pc = kEntry + 0x5cu;
    store128(0x10005000u, second);

    // The original jr ra delay slot writes a3 to GIF_CTRL.
    ctx.branch_pc = kEntry + 0x60u;
    ctx.pc = kEntry + 0x64u;
    ctx.in_delay_slot = true;
    store<uint32_t>(0x10003000u, 1u);
    ctx.in_delay_slot = false;
    ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
}
GA2_END_DISC_NS
