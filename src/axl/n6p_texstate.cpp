// The GS texture state packets of the Axl library's texture manager (N6 group P; complete since 2026-12-21, no fast path): a
// GIF A+D packet of TEXFLUSH, TEX1_n, TEX0_n and CLAMP_n (5 quadwords), or, for a mipmapped texture, TEXFLUSH, TEX1_n,
// TEX0_n, MIPTBP1_n, MIPTBP2_n and CLAMP_n (7 quadwords). The original's asserts on the packet size ("uiQwc == pPkt -
// pPktBase", C05648 + break) compare the 5 (7) quadwords it has just allocated and written with the size it asked for: they
// cannot fail. The mipmap packet builds its MIPTBP words from two six element halfword arrays in its stack frame, and more
// than 8 textures overrun them (into the other array, the saved registers and the caller's frame), so the arrays are in
// guest memory here too. Names: from the strings AxlTexSetTextureStateRaw and AxlTexSetMipmapTextureStateRaw (axl_tex.c)
// where a function has one.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // addiu: the 32-bit sum, sign-extended to the 64-bit register
    uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The packet of the plain texture state; `p` is the allocation of 5 quadwords.
    void emitTextureState(uint32_t p, uint32_t ctx, uint64_t tex0, uint64_t tex1, uint64_t clamp)
    {
        ::ga2::store128(p, _mm_set_epi64x(0xe, 0x1000000000008004ll));
        ::ga2::store128(p + 0x10u, _mm_set_epi64x(0x3f, 0)); // TEXFLUSH
        ::ga2::store128(p + 0x20u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 0x14u)), static_cast<int64_t>(tex1)));
        ::ga2::store128(p + 0x30u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 6u)), static_cast<int64_t>(tex0)));
        ::ga2::store128(p + 0x40u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 8u)), static_cast<int64_t>(clamp)));
    }

    // The texture is mipmapped (more than one level in use) when MMIN (TEX1 bits 6-8) >= 2 and MXL (bits 2-4) > 0.
    bool mipmapped(uint64_t tex1)
    {
        return ((tex1 & 0x1c0u) >> 6) >= 2u && ((tex1 & 0x1cu) >> 2) > 0u;
    }
} // namespace


// orig zettai 0x0022ac20, mugen-1 0x00244678, mugen-2 0x0022c6d0, eigou-1 0x00251378, eigou-2 0x002456e8; cluster 4673
// The texture state packet of a mipmapped texture: TEXFLUSH, TEX1_n = tex1, TEX0_n = tex0, MIPTBP1_n and MIPTBP2_n built from
// the level descriptors of the textures of the array (page base = halfword +0x10 of the descriptor at +0x24 plus the halfword
// +0x2c, buffer width = byte +0x15; entries from `count` up to 6 are 0), CLAMP_n = clamp (ctx + 0x14, 6, 0x34, 0x36, 8 are
// the register numbers). Result 7. Frame 0x60: page bases at +0, widths at +0x10 (six halfwords each, not bounded by the
// loop), s0..s5 at +0x20..+0x48, ra at +0x50; the registers are reloaded from the frame, so an overrun shows in them.
// (A reloaded ra does not redirect the return.) Name from the string AxlTexSetMipmapTextureStateRaw.
int32_t AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>> textures, int32_t count, int32_t ctx, uint64_t tex0, uint64_t tex1, uint64_t clamp)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t p = Axl_AllocPacketQwords(7).addr;
    int32_t i = 0;
    if (count > 0)
    {
        uint32_t entry = textures.addr;
        do
        {
            const uint32_t texture = ::ga2::load<uint32_t>(entry);
            entry += 4u;
            const uint32_t offset = static_cast<uint32_t>(i) << 1;
            ++i;
            const uint32_t level = ::ga2::load<uint32_t>(texture + 0x24u);
            const uint32_t extra = ::ga2::load<uint16_t>(texture + 0x2cu);
            const uint32_t base = ::ga2::load<uint16_t>(level + 0x10u);
            ::ga2::store<uint16_t>(sp + offset, static_cast<uint16_t>(base + extra));
            ::ga2::store<uint16_t>(sp + 0x10u + offset, ::ga2::load<uint8_t>(level + 0x15u));
        } while (i < count);
    }
    for (; i < 6; ++i)
    {
        const uint32_t offset = static_cast<uint32_t>(i) << 1;
        ::ga2::store<uint16_t>(sp + offset, 0u);
        ::ga2::store<uint16_t>(sp + 0x10u + offset, 0u);
    }
    const auto half = [sp](uint32_t offset) { return static_cast<uint64_t>(::ga2::load<uint16_t>(sp + offset)); };
    // the original's order of the frame reads around its first two packet stores
    const uint64_t width2 = half(0x14u), width1 = half(0x12u), base1 = half(0x2u), base0 = half(0x0u), width0 = half(0x10u),
                   base2 = half(0x4u), width5 = half(0x1au), width4 = half(0x18u), base4 = half(0x8u);
    ::ga2::store128(p, _mm_set_epi64x(0xe, 0x1000000000008006ll));
    const uint64_t base5 = half(0xau), base3 = half(0x6u), width3 = half(0x16u);
    const uint64_t miptbp1 = base0 | (width0 << 14) | (base1 << 20) | (width1 << 34) | (base2 << 40) | (width2 << 54);
    const uint64_t miptbp2 = base3 | (width3 << 14) | (base4 << 20) | (width4 << 34) | (base5 << 40) | (width5 << 54);
    const uint32_t c = static_cast<uint32_t>(ctx);
    ::ga2::store128(p + 0x10u, _mm_set_epi64x(0x3f, 0));
    ::ga2::store128(p + 0x20u, _mm_set_epi64x(static_cast<int64_t>(sx(c + 0x14u)), static_cast<int64_t>(tex1)));
    ::ga2::store128(p + 0x30u, _mm_set_epi64x(static_cast<int64_t>(sx(c + 6u)), static_cast<int64_t>(tex0)));
    ::ga2::store128(p + 0x40u, _mm_set_epi64x(static_cast<int64_t>(sx(c + 0x34u)), static_cast<int64_t>(miptbp1)));
    ::ga2::store128(p + 0x50u, _mm_set_epi64x(static_cast<int64_t>(sx(c + 0x36u)), static_cast<int64_t>(miptbp2)));
    ::ga2::store128(p + 0x60u, _mm_set_epi64x(static_cast<int64_t>(sx(c + 8u)), static_cast<int64_t>(clamp)));
    R5900Context *const registers = ::ga2::g_env.ctx;
    const unsigned numbers[] = {w114::kS0, w114::kS1, w114::kS2, w114::kS3, w114::kS4, w114::kS5, w114::kRa};
    const uint32_t offsets[] = {0x20u, 0x28u, 0x30u, 0x38u, 0x40u, 0x48u, 0x50u};
    for (unsigned r = 0; r < 7u; ++r)
        ::ga2::abi::setScalarReg(registers->r[numbers[r]], ::ga2::load<uint64_t>(sp + offsets[r]));
    return 7;
}

// orig zettai 0x0022ae50, mugen-1 0x002448a8, mugen-2 0x0022c900, eigou-1 0x002515a8, eigou-2 0x00245918; cluster 4674
// The texture state of the texture object (+0 TEX0, +8 TEX1, +0x10 CLAMP, +0x30 the array of the level textures, +0x5b their
// count) for context ctx: the mipmap packet (AxlTexSetMipmapTextureStateRaw, result 7) when the object has levels and TEX1 asks
// for mipmaps, else the plain packet (result 5). Name from the string AxlTexSetTextureStateRaw.
int32_t AxlTexSetTextureStateRaw(gptr<void> texture, int32_t ctx)
{
    const uint32_t o = texture.addr;
    const uint64_t tex0 = at<uint64_t>(o), tex1 = at<uint64_t>(o + 8u), clamp = at<uint64_t>(o + 0x10u);
    const int32_t count = at<uint8_t>(o + 0x5bu);
    if (count != 0 && mipmapped(tex1))
    {
        return AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>>(at<uint32_t>(o + 0x30u)), count, ctx, tex0, tex1, clamp);
    }
    emitTextureState(Axl_AllocPacketQwords(5).addr, static_cast<uint32_t>(ctx), tex0, tex1, clamp);
    return 5;
}

// orig zettai 0x0022afb0, mugen-1 0x00244a08, mugen-2 0x0022ca60, eigou-1 0x00251708, eigou-2 0x00245a78; cluster 4675
// AxlTexSetTextureStateRaw of the texture object with some words replaced first (the object is not written): flags bit 0: TEX1
// MMAG (bit 5) = filter != 0 && filter not in {2, 3}, MMIN (bit 6..) = filter; bit 1: TEX0 TFX (bits 35-36) = function; bit 2:
// TEX0 TCC (bit 34) = (cc != 0); bit 3: CLAMP = clamp instead of the object's. The same packets and results (5 or 7).
int32_t Axl_TexSetTextureStateModified(gptr<void> texture, int32_t ctx, uint32_t flags, uint32_t filter, uint32_t function, uint32_t cc,
                                       uint64_t clamp)
{
    const uint32_t o = texture.addr;
    uint64_t tex1 = at<uint64_t>(o + 8u);
    if ((flags & 1u) != 0u)
    {
        const uint64_t mmag = (filter != 0u && (filter - 2u) >= 2u) ? 1u : 0u;
        tex1 = (tex1 & ~0x1e0ull) | (mmag << 5) | static_cast<uint32_t>(filter << 6);
    }
    uint64_t tex0 = at<uint64_t>(o);
    if ((flags & 2u) != 0u)
        tex0 = (tex0 & ~(0x18ull << 32)) | (static_cast<uint64_t>(function) << 35);
    if ((flags & 4u) != 0u)
        tex0 = cc != 0u ? (tex0 | (1ull << 34)) : (tex0 & ~(1ull << 34));
    if ((flags & 8u) == 0u)
        clamp = at<uint64_t>(o + 0x10u);
    const int32_t count = at<uint8_t>(o + 0x5bu);
    if (count != 0 && mipmapped(tex1))
    {
        return AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>>(at<uint32_t>(o + 0x30u)), count, ctx, tex0, tex1, clamp);
    }
    emitTextureState(Axl_AllocPacketQwords(5).addr, static_cast<uint32_t>(ctx), tex0, tex1, clamp);
    return 5;
}

GA2_END_DISC_NS
