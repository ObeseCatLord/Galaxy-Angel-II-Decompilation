// The GS texture state packets of the Axl library's texture manager (N6 group P, fast-path natives): a GIF A+D packet of
// TEXFLUSH, TEX1_n, TEX0_n and CLAMP_n (5 quadwords), or, for a mipmapped texture, TEXFLUSH, TEX1_n, TEX0_n, MIPTBP1_n,
// MIPTBP2_n and CLAMP_n (7 quadwords). They decline when the packet allocation does (ga2/axl_packet.h); the original's asserts
// on the packet size ("uiQwc == pPkt - pPktBase", C05648 + break) compare the 5 (7) quadwords it has just allocated and
// written with the size it asked for: they cannot fail. The mipmap packet builds its MIPTBP words from two six element
// arrays on the stack (the original overruns its frame for more than 8 textures: declined). Names: from the strings
// AxlTexSetTextureStateRaw and AxlTexSetMipmapTextureStateRaw (axl_tex.c) where a function has one.
#include "ga2gen.h"

#include "ga2/axl_packet.h"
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

    const char *mipStateDeclines(int32_t count)
    {
        if (count > 8)
            return "texture count above 8: the original overruns the two stack arrays"; // UNVERIFIED
        return axlpacket::allocDeclines(7);
    }

    // The mipmap packet of AxlTexSetMipmapTextureStateRaw: the miptbp words from the first six textures' level descriptors.
    void mipStateBody(uint32_t textures, int32_t count, uint32_t ctx, uint64_t tex0, uint64_t tex1, uint64_t clamp)
    {
        // the allocation comes first as in the original: its close and flip stores come before the reads of the textures
        const uint32_t p = axlpacket::allocBody(7);
        uint16_t pointer[6] = {0, 0, 0, 0, 0, 0}, width[6] = {0, 0, 0, 0, 0, 0};
        for (int32_t i = 0; i < count && i < 6; ++i)
        {
            const uint32_t texture = at<uint32_t>(textures + 4u * static_cast<uint32_t>(i));
            const uint32_t level = at<uint32_t>(texture + 0x24u);
            pointer[i] = static_cast<uint16_t>(at<uint16_t>(level + 0x10u) + at<uint16_t>(texture + 0x2cu));
            width[i] = at<uint8_t>(level + 0x15u);
        }
        const uint64_t miptbp1 = static_cast<uint64_t>(pointer[0]) | (static_cast<uint64_t>(width[0]) << 14) | (static_cast<uint64_t>(pointer[1]) << 20) |
                                 (static_cast<uint64_t>(width[1]) << 34) | (static_cast<uint64_t>(pointer[2]) << 40) | (static_cast<uint64_t>(width[2]) << 54);
        const uint64_t miptbp2 = static_cast<uint64_t>(pointer[3]) | (static_cast<uint64_t>(width[3]) << 14) | (static_cast<uint64_t>(pointer[4]) << 20) |
                                 (static_cast<uint64_t>(width[4]) << 34) | (static_cast<uint64_t>(pointer[5]) << 40) | (static_cast<uint64_t>(width[5]) << 54);
        ::ga2::store128(p, _mm_set_epi64x(0xe, 0x1000000000008006ll));
        ::ga2::store128(p + 0x10u, _mm_set_epi64x(0x3f, 0));
        ::ga2::store128(p + 0x20u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 0x14u)), static_cast<int64_t>(tex1)));
        ::ga2::store128(p + 0x30u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 6u)), static_cast<int64_t>(tex0)));
        ::ga2::store128(p + 0x40u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 0x34u)), static_cast<int64_t>(miptbp1)));
        ::ga2::store128(p + 0x50u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 0x36u)), static_cast<int64_t>(miptbp2)));
        ::ga2::store128(p + 0x60u, _mm_set_epi64x(static_cast<int64_t>(sx(ctx + 8u)), static_cast<int64_t>(clamp)));
    }

    // The texture is mipmapped (more than one level in use) when MMIN (TEX1 bits 6-8) >= 2 and MXL (bits 2-4) > 0.
    bool mipmapped(uint64_t tex1)
    {
        return ((tex1 & 0x1c0u) >> 6) >= 2u && ((tex1 & 0x1cu) >> 2) > 0u;
    }
} // namespace


// orig zettai 0x0022ac20, mugen-1 0x00244678, mugen-2 0x0022c6d0, eigou-1 0x00251378, eigou-2 0x002456e8; cluster 4673
// The texture state packet of a mipmapped texture: TEXFLUSH, TEX1_n = tex1, TEX0_n = tex0, MIPTBP1_n and MIPTBP2_n built from
// the level descriptors of the first six textures of the array (page base = halfword +0x10 of the descriptor at +0x24 plus the
// halfword +0x2c, buffer width = byte +0x15; textures from `count` on are 0), CLAMP_n = clamp (ctx + 0x14, 6, 0x34, 0x36, 8 are
// the register numbers). Result 7. Name from the string AxlTexSetMipmapTextureStateRaw.
int32_t AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>> textures, int32_t count, int32_t ctx, uint64_t tex0, uint64_t tex1, uint64_t clamp)
{
    if (const char *why = mipStateDeclines(count))
        ::ga2::decline(why);
    mipStateBody(textures.addr, count, static_cast<uint32_t>(ctx), tex0, tex1, clamp);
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
        if (const char *why = mipStateDeclines(count))
            ::ga2::decline(why);
        mipStateBody(at<uint32_t>(o + 0x30u), count, static_cast<uint32_t>(ctx), tex0, tex1, clamp);
        return 7;
    }
    if (const char *why = axlpacket::allocDeclines(5))
        ::ga2::decline(why);
    emitTextureState(axlpacket::allocBody(5), static_cast<uint32_t>(ctx), tex0, tex1, clamp);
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
        if (const char *why = mipStateDeclines(count))
            ::ga2::decline(why);
        mipStateBody(at<uint32_t>(o + 0x30u), count, static_cast<uint32_t>(ctx), tex0, tex1, clamp);
        return 7;
    }
    if (const char *why = axlpacket::allocDeclines(5))
        ::ga2::decline(why);
    emitTextureState(axlpacket::allocBody(5), static_cast<uint32_t>(ctx), tex0, tex1, clamp);
    return 5;
}

GA2_END_DISC_NS
