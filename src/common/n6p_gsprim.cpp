// Sprite and triangle packets of the common drawing helpers (N6 group P, fast-path natives): GIF A+D packets written through
// the Axl packet (C04620's register list for C00197, a packet of its own for C00192). They decline when the packet
// allocation does (ga2/axl_packet.h); the test is the first thing the functions do (they have no effects before the
// allocation). Floats: plain float operations in the original's order (compiled without contraction), cvt.w.s as ga2::cvtWS.
#include "ga2gen.h"

#include "ga2/axl_packet.h"
#include "ga2/axl_packet_p.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    float bitsToFloat(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }

    // mfc1: the 32-bit integer in the FPU register, sign-extended to 64 bits
    uint64_t sx(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
} // namespace

// orig zettai 0x0010b9e0, mugen-1 0x0010ba48, mugen-2 0x0010ba60, eigou-1 0x0010ba48, eigou-2 0x0010ba48; cluster 197
// Draws a screen sprite as a register list of six writes: PRIM (0x116: a textured sprite with UV coordinates; 0x156 when flag
// is not 0, with alpha blending), RGBAQ (grey 0x808080, Q 1.0, alpha = cvt(alpha * 128)), UV pairs and XYZ2 corners (x, y: cvt(v * 16);
// Z = 0xffffff). The eight float arguments are the two corners' coordinates (x0 y0 x1 y1 in f12..f15 and u0 v0 u1 v1 in
// f16..f19, all scaled by 16 and truncated) and the ninth (stack) the alpha. Declines when the register list does.
void Common_DrawSprite(int32_t flag, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, float alpha)
{
    if (const char *why = axlpacket_p::adListDeclines(6))
        ::ga2::decline(why);
    const float sixteen = 16.0f, scale128 = 128.0f;
    // the original multiplies f15, f13, f17, f19, f12, f14, f16, f18 by 16 and the stack float by 128 (no observable order)
    const float c13 = y0 * sixteen, c15 = y1 * sixteen, c17 = v0 * sixteen, c19 = v1 * sixteen;
    const float c12 = x0 * sixteen, c14 = x1 * sixteen, c16 = u0 * sixteen, c18 = u1 * sixteen;
    const float c2 = alpha * scale128;
    const uint64_t a2cvt = sx(::ga2::cvtWS(c13)), a3cvt = sx(::ga2::cvtWS(c15)), t0cvt = sx(::ga2::cvtWS(c2));
    const uint64_t v0cvt = sx(::ga2::cvtWS(c17)), v1cvt = sx(::ga2::cvtWS(c19));
    const uint64_t t2 = sx(::ga2::cvtWS(c12)), t1 = sx(::ga2::cvtWS(c14)), t4 = sx(::ga2::cvtWS(c16)), t3 = sx(::ga2::cvtWS(c18));
    const uint64_t t7 = 0x00ffffff00000000ull;
    const uint64_t rgbaq = (t0cvt << 24) | 0x3f80000000808080ull;
    const uint64_t uv0 = t4 | (v0cvt << 16);
    const uint64_t xyz0 = (t2 | (a2cvt << 16)) | t7;
    const uint64_t uv1 = t3 | (v1cvt << 16);
    const uint64_t xyz1 = (t1 | (a3cvt << 16)) | t7;
    const uint64_t pairs[6][2] = {{flag == 0 ? 0x116u : 0x156u, 0}, {rgbaq, 1}, {uv0, 3}, {xyz0, 5}, {uv1, 3}, {xyz1, 5}};
    axlpacket_p::adListBodyHost(pairs, 6);
}

// orig zettai 0x0010b380, mugen-1 0x0010b3e8, mugen-2 0x0010b400, eigou-1 0x0010b3e8, eigou-2 0x0010b3e8; cluster 192
// Writes a GIF A+D packet (NLOOP 3 * count, PRE, PRIM = prim) of count vertices read from `vertices` (0x18 bytes each: x, y, z,
// an RGBA word, s, t as floats): per vertex ST (s, t bits), RGBAQ (the color word, Q = 1.0) and XYZ2 = the 16 bit x and y of
// (x + xoff) * 16 and (y + yoff) * 16 (cvt.w.s) in the low word; the Z conversion of the original is dead (its result is cut
// off) and not computed. Declines when the packet allocation does.
void Common_DrawVertices(uint32_t prim, gptr<void> vertices, int32_t count, float xoff, float yoff)
{
    const int32_t qwords = static_cast<int32_t>(static_cast<uint32_t>(count) * 3u + 1u);
    if (const char *why = axlpacket::allocDeclines(qwords))
        ::ga2::decline(why);
    const uint32_t body = static_cast<uint32_t>(count) * 3u;
    const uint64_t tag = static_cast<uint32_t>(body | 0x8000u) | (static_cast<uint64_t>(prim) << 47) | (0x8002ull << 45);
    uint32_t p = axlpacket::allocBody(qwords);
    ::ga2::store128(p, _mm_set_epi64x(0xe, static_cast<int64_t>(tag)));
    p += 0x10u;
    uint32_t v = vertices.addr;
    for (int32_t i = 0; i < count; ++i)
    {
        const float fy = (yoff + bitsToFloat(::ga2::load<uint32_t>(v + 4u))) * 16.0f;
        const float fx = (xoff + bitsToFloat(::ga2::load<uint32_t>(v + 0u))) * 16.0f;
        const uint32_t s = ::ga2::load<uint32_t>(v + 0x10u), t = ::ga2::load<uint32_t>(v + 0x14u);
        const uint32_t color = ::ga2::load<uint32_t>(v + 0xcu);
        const int32_t y16 = ::ga2::cvtWS(fy), x16 = ::ga2::cvtWS(fx);
        ::ga2::store128(p, _mm_set_epi64x(2, static_cast<int64_t>(static_cast<uint64_t>(s) | (static_cast<uint64_t>(t) << 32))));
        ::ga2::store128(p + 0x10u, _mm_set_epi64x(1, static_cast<int64_t>(static_cast<uint64_t>(color) | 0x3f80000000000000ull)));
        const uint32_t xy = static_cast<uint32_t>(x16) | (static_cast<uint32_t>(y16) << 16);
        ::ga2::store128(p + 0x20u, _mm_set_epi64x(5, static_cast<int64_t>(xy)));
        p += 0x30u;
        v += 0x18u;
    }
}

GA2_END_DISC_NS
