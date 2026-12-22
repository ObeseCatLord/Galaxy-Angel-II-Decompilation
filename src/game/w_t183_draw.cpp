// Wave t183, game: two "make a texture and draw into it" routines and the animated frame of three quads.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // copies the 0xc0 bytes of register setup to the frame, four doublewords loaded before they are stored
    void copyRegisterBlock(uint32_t to, uint32_t from)
    {
        for (uint32_t offset = 0; offset < 0xc0u; offset += 0x20u)
        {
            const uint64_t a = ::ga2::load<uint64_t>(from + offset), b = ::ga2::load<uint64_t>(from + offset + 8u);
            const uint64_t c = ::ga2::load<uint64_t>(from + offset + 0x10u), d = ::ga2::load<uint64_t>(from + offset + 0x18u);
            ::ga2::store<uint64_t>(to + offset, a);
            ::ga2::store<uint64_t>(to + offset + 8u, b);
            ::ga2::store<uint64_t>(to + offset + 0x10u, c);
            ::ga2::store<uint64_t>(to + offset + 0x18u, d);
        }
    }

    // half of a size register as a float: bltz on the whole register, then cvt.s.w of the low word (halved and doubled when
    // the register is negative)
    float halfSize(uint64_t value)
    {
        const uint32_t low = static_cast<uint32_t>(value);
        float f;
        if (static_cast<int64_t>(value) < 0)
        {
            f = static_cast<float>(static_cast<int32_t>((low & 1u) | (low >> 1)));
            f = f + f;
        }
        else
            f = static_cast<float>(static_cast<int32_t>(low));
        return f * 0.5f;
    }
}

// orig zettai 0x00149c78, mugen-1 0x0014cfa0, mugen-2 0x0014a4e0, eigou-1 0x0014e440, eigou-2 0x0014dbb8; cluster C01272
// Descriptive name: allocates a width x height texture, points the GS context at it (keeping the depth buffer of the
// state) and clears it with a black rectangle. Returns the texture.
gptr<void> Game_CreateClearedTarget_C01272(uint64_t width, uint64_t height)
{
    ::ga2::GuestFrame frame(0x110u);
    for (unsigned r = 16u; r <= 20u; ++r)
        t115::spill(frame, 0xe0u + 8u * (r - 16u), r);
    t115::spill(frame, 0x108u, 31);
    const uint32_t table = frame.addr() + 0x20u;
    const gptr<void> texture = Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, width, height);
    const uint32_t base = Axl_GetLow14(gptr<uint64_t>(texture.addr));
    const uint32_t zbp = at<uint32_t>(Axl_GetStateMember().addr + 0x28u);
    copyRegisterBlock(table, Axl_AddrOf_7f8e10().addr);
    const float xOffset = halfSize(width);
    const float yOffset = halfSize(height);
    const uint32_t w = static_cast<uint32_t>(width), h = static_cast<uint32_t>(height);
    Axl_SetupGsContextRegisters(gptr<void>(table), 0u, base >> 5, w, h, 0u, zbp, 0x31u, xOffset, yOffset);
    Gs_LoadRegisterBlock(gptr<void>(table));
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, 1u);
    ::ga2::store<uint32_t>(frame.addr() + 8u, 1u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(w), static_cast<int32_t>(h), 0u, 0u, 0u, 0u, 0u, 1u, 1u);
    return texture;
}

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x001e9b88, eigou-1 0x001f3b40, eigou-2 0x001ea768; cluster C03309
// Descriptive name: C01272 for the second buffer: the texture entry is placed at the state's depth buffer block and both
// the frame and the depth buffer point there; only the colour is drawn. a0 is not read.
gptr<void> Game_CreateClearedDepthTarget_C03309(uint64_t unused, uint64_t width, uint64_t height)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x110u);
    for (unsigned r = 16u; r <= 19u; ++r)
        t115::spill(frame, 0xe0u + 8u * (r - 16u), r);
    t115::spill(frame, 0x100u, 31);
    const uint32_t table = frame.addr() + 0x20u;
    const uint32_t block = at<uint32_t>(Axl_GetStateMember().addr + 0x28u);
    const uint32_t w = static_cast<uint32_t>(width), h = static_cast<uint32_t>(height);
    const gptr<void> texture =
        Axl_CreateTextureEntry(gptr<const char>(0u), 0u, width, height, block << 5, (w + 0x3fu) >> 6, 0u);
    copyRegisterBlock(table, Axl_AddrOf_7f8e10().addr);
    const float xOffset = halfSize(width);
    const float yOffset = halfSize(height);
    Axl_SetupGsContextRegisters(gptr<void>(table), 0u, block, w, h, 0u, block, 0x31u, xOffset, yOffset);
    Gs_LoadRegisterBlock(gptr<void>(table));
    ::ga2::store<uint32_t>(frame.addr() + 8u, 1u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, 0u);
    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(w), static_cast<int32_t>(h), 0u, 0u, 0u, 0u, 0u, 1u, 0u);
    return texture;
}
#endif

// orig zettai 0x001d5348, mugen-1 0x001ed580, mugen-2 0x001d6df0, eigou-1 0x001f7630, eigou-2 0x001ee160; cluster C03379
// Descriptive name: draws the three quads of an animated bar: the ends run from +0xb4 to +0xb8 by the curve (+0xac) at
// time +0xc4 / +0xc0, half height +0xbc, turned by the angle at +0xb0 about (320, 240).
void Game_DrawAnimatedBar_C03379(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xc0u);
    const uint32_t sp = frame.addr();
    t115::spill(frame, 0x80u, 16);
    t115::spill(frame, 0x88u, 17);
    t115::spill(frame, 0x90u, 31);
    t115::spillFloat(frame, 0xb8u, 24);
    t115::spillFloat(frame, 0xb0u, 23);
    t115::spillFloat(frame, 0xa8u, 22);
    t115::spillFloat(frame, 0xa0u, 21);
    t115::spillFloat(frame, 0x98u, 20);

    const float time = ::ga2::fdivS(at<float>(self.addr + 0xc4u), at<float>(self.addr + 0xc0u));
    const float t = Cg_SampleCurve(time, static_cast<int32_t>(at<uint32_t>(self.addr + 0xacu)));
    const float from = at<float>(self.addr + 0xb4u);
    const float to = at<float>(self.addr + 0xb8u);
    const float span = to - from;
    const float travelled = span * t;
    const float lead = from + travelled;
    float tail = lead - 128.0f;
    if (!(from < tail))
        tail = from;
    const float half = at<float>(self.addr + 0xbcu);
    const float angle = at<float>(self.addr + 0xb0u);
    const float negative = -half;

    const float corners[16] = {from, negative, from, half, tail, negative, tail, half,
                               lead, negative, lead, half, to,   negative, to,   half};
    for (uint32_t i = 0; i < 16u; ++i)
        ::ga2::store<float>(sp + 0x40u + 4u * i, corners[i]);

    const float cosine = Axl_Cos(angle);
    const float sine = Axl_Sin(at<float>(self.addr + 0xb0u));
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t point = sp + 0x40u + 8u * i;
        const float x = ::ga2::load<float>(point), y = ::ga2::load<float>(point + 4u);
        const float xs = x * sine, yc = y * cosine, xc = x * cosine, ys = y * sine;
        const float turnedY = (xs + yc) + 240.0f;
        const float turnedX = (xc - ys) + 320.0f;
        ::ga2::store<float>(point + 4u, turnedY);
        ::ga2::store<float>(point, turnedX);
    }

    const auto corner = [&](uint32_t n) { return ::ga2::load<float>(sp + 0x40u + 4u * n); };
    constexpr uint32_t white = 0x00ffffffu;
    (void)Gs_SetFrameMask(0u, white);
    if (from < tail)
    {
        Axl_SetRecordBytes_2cf5f0(0u, 0u, 0u, 0u);
        Axl_SetRecordCorners8_2cf5f0(white, white, white, white, corner(0), corner(1), corner(2), corner(3), corner(4),
                                     corner(5), corner(6), corner(7));
        (void)Axl_CopyRecordToPacket_C04783();
    }
    if (tail < lead)
    {
        constexpr uint32_t bytes[8] = {0u, 0u, 0u, 0x80u, 0u, 0u, 0u, 0x80u};
        for (uint32_t i = 0; i < 8u; ++i)
            ::ga2::store<uint32_t>(sp + 8u * i, bytes[i]);
        Axl_SetByteTable(0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6],
                         bytes[7]);
        Axl_SetRecordCorners8_2cf630(white, white, white, white, corner(4), corner(5), corner(6), corner(7), corner(8),
                                     corner(9), corner(10), corner(11));
        (void)Axl_CopyRecordToPacket_C04786();
    }
    if (lead < to)
    {
        Axl_SetRecordBytes_2cf5f0(0u, 0u, 0u, 0x80u);
        Axl_SetRecordCorners8_2cf5f0(white, white, white, white, corner(8), corner(9), corner(10), corner(11), corner(12),
                                     corner(13), corner(14), corner(15));
        (void)Axl_CopyRecordToPacket_C04783();
    }
    (void)Gs_SetFrameMask(0u, 0u);
}
GA2_END_DISC_NS
