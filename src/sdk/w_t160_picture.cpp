// Wave t160, sce: sizing the decoded picture's buffers and their image descriptors (C05318). Descriptive name, no symbol.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00257348, mugen-1 0x00270f48, mugen-2 0x00258df8, eigou-1 0x0027dcc8, eigou-2 0x00271fb8; cluster C05318
// picture {width, height, ..., +0x40 work}. A work block whose +0x858 is 0 gets its defaults first. Width and height are
// rounded to macroblocks (16; 32 for the height when +0x858 is set and +0x14c is 0). When they change: three buffers of
// width * (height/16 * 0x1800) >> 8 bytes are carved out of the area at +0x118 and the eight image descriptors (from +0x1f8,
// 0x68 apart: pointer +0, width +4, height +8, width/16 +0xc, height/16 +0x10; the last five have half the height) are
// filled. +0x87c picks how the descriptors' pointers are formed (0: uncached addresses, 1: as they are, else left).
// Frame 0x80: s0..s6 +0..+0x60 (16 apart), ra +0x70.
void Sce_SetPictureSize_C05318(::ga2::gptr<void> picture)
{
    using ::ga2::load;
    using ::ga2::store;
    const auto sx = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    const auto sar = [](uint32_t value, unsigned bits) {
        return static_cast<uint32_t>(static_cast<int32_t>(value) >> bits);
    };
    ::ga2::GuestFrame frame(0x80u);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x70u, w114::kRa);
    const uint32_t self = picture.addr;
    const uint32_t work = load<uint32_t>(self + 0x40u);
    const uint32_t interlace = load<uint32_t>(work + 0x858u);
    if (interlace == 0u)
    {
        store<uint32_t>(work + 0x184u, 3u);
        store<uint32_t>(work + 0x18Cu, 1u);
        store<uint32_t>(work + 0x154u, 5u);
        store<uint32_t>(work + 0x14Cu, 1u);
        store<uint32_t>(work + 0x150u, 1u);
        store<uint32_t>(work + 0x198u, 1u);
    }
    store<uint32_t>(work + 0x13Cu, sar(load<uint32_t>(work + 0x134u) + 0xFu, 4u));
    uint32_t rows;
    if (interlace != 0u && load<uint32_t>(work + 0x14Cu) == 0u)
        rows = sar(load<uint32_t>(work + 0x138u) + 0x1Fu, 5u) << 1;
    else
        rows = sar(load<uint32_t>(work + 0x138u) + 0xFu, 4u);
    store<uint32_t>(work + 0x140u, rows);
    const uint32_t height = rows << 4;
    const uint32_t width = load<uint32_t>(work + 0x13Cu) << 4;
    if (width == load<uint32_t>(self) && height == load<uint32_t>(self + 4u))
        return;
    const uint32_t area = work + 0x118u;
    uint32_t size = height * 0x180u;
    store<uint32_t>(self, width);
    store<uint32_t>(self + 4u, height);
    size = width * size;
    Sce_CopyWordCTo8(::ga2::gptr<void>(area));
    size >>= 8;
    const auto carve = [&]() {
        return static_cast<uint32_t>(
            Sce_CarveMpegWork_C05266(sx(work), ::ga2::gptr<uint32_t>(area), sx(size), 0x40u));
    };
    store<uint32_t>(work + 0x10Cu, carve());
    store<uint32_t>(work + 0x110u, carve());
    const uint32_t third = carve();
    const uint32_t kind = load<uint32_t>(work + 0x87Cu);
    store<uint32_t>(work + 0x114u, third);
    if (kind == 0u || kind == 1u)
    {
        const uint32_t down = load<uint32_t>(self + 4u);
        const uint32_t across = load<uint32_t>(self);
        uint32_t first = load<uint32_t>(work + 0x10Cu);
        const uint32_t pixels = across * down;
        uint32_t second = load<uint32_t>(work + 0x110u);
        uint32_t last = third;
        if (kind == 0u)
        {
            first = (first & 0x0FFFFFFFu) | 0x20000000u;
            second = (second & 0x0FFFFFFFu) | 0x20000000u;
            last = (last & 0x0FFFFFFFu) | 0x20000000u;
        }
        const uint32_t units = sar(static_cast<int32_t>(pixels) >= 0 ? pixels : pixels + 0x1FFu, 9u);
        const uint32_t half = units * 0x180u;
        store<uint32_t>(work + 0x1F8u, first);
        store<uint32_t>(work + 0x260u, second);
        store<uint32_t>(work + 0x330u, first);
        store<uint32_t>(work + 0x398u, second);
        store<uint32_t>(work + 0x2C8u, last);
        store<uint32_t>(work + 0x468u, first + half);
        store<uint32_t>(work + 0x4D0u, second + half);
        store<uint32_t>(work + 0x538u, last + half);
        store<uint32_t>(work + 0x400u, last);
    }
    const uint32_t across16 = sar(width, 4u);
    const uint32_t down16 = sar(height, 4u);
    const uint32_t biased = height + (height >> 31);
    const uint32_t halfDown16 = sar(biased, 5u);
    const uint32_t halfDown = sar(biased, 1u);
    for (const uint32_t at : {0x1F8u, 0x260u})
    {
        store<uint32_t>(work + at + 0x10u, down16);
        store<uint32_t>(work + at + 4u, width);
        store<uint32_t>(work + at + 8u, height);
        store<uint32_t>(work + at + 0xCu, across16);
    }
    store<uint32_t>(work + 0x2C8u + 0x10u, down16);
    store<uint32_t>(work + 0x2C8u + 4u, width);
    store<uint32_t>(work + 0x2C8u + 8u, height);
    store<uint32_t>(work + 0x2C8u + 0xCu, across16);
    for (const uint32_t at : {0x330u, 0x398u, 0x400u, 0x468u, 0x4D0u, 0x538u})
    {
        store<uint32_t>(work + at + 0x10u, halfDown16);
        store<uint32_t>(work + at + 4u, width);
        store<uint32_t>(work + at + 8u, halfDown);
        store<uint32_t>(work + at + 0xCu, across16);
    }
}

GA2_END_DISC_NS
