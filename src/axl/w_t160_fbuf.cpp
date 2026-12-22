// Wave t160, axl: AxlFBufCreateCopyFlipPacket (C04646, axl_fbuf.c). Name: the assertion's function string.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t160_assert.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00227a68, mugen-1 0x002414c0, mugen-2 0x00229518, eigou-1 0x0024e1c0, eigou-2 0x00242530; cluster C04646
// Patches the flip packet (the pointer at block +0x98) from the display description at block +0x50 (+4 mode, +8 width,
// +0xc height, +0x14 format, +0x18 / +0x1c buffer size, +0x20 base, +0x24 texture base): GIF tag, frame / scissor / alpha
// registers, the texture environment at +0x90, the sprite's registers, and the quad at +0xf0 (strips from C04645 when the
// buffer is as wide as the display, else one sprite). Stores the qword count + 1 at block +0x9c, asserts it below 0x60 and
// tail-calls FlushCache(0). Frame 0x40: stack arguments +0..+0x18, s0 +0x20, s1 +0x28, s2 +0x30, ra +0x38.
int32_t AxlFBufCreateCopyFlipPacket()
{
    using ::ga2::load;
    using ::ga2::store;
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x28u, w114::kS1);
        w114::save(frame, 0x30u, w114::kS2);
        w114::save(frame, 0x20u, w114::kS0);
        w114::save(frame, 0x38u, w114::kRa);
        const uint32_t sp = frame.addr();
        const uint32_t block = kData_FBufBlock_t160;
        const uint32_t desc = block + 0x50u;
        const uint32_t p = load<uint32_t>(block + 0x98u);

        const uint32_t bufferWidth = load<uint32_t>(desc + 0x18u);
        const uint64_t tag = load<uint64_t>(p);
        const uint64_t frameWord = load<uint64_t>(p + 0x10u);
        const uint64_t scissor = load<uint64_t>(p + 0x40u);
        const uint64_t base = load<uint32_t>(desc + 0x20u);
        const uint32_t bufferHeight = load<uint32_t>(desc + 0x1Cu);
        const uint64_t test = load<uint64_t>(p + 0x20u);
        const uint64_t tagHigh = load<uint64_t>(p + 8u);
        const uint64_t alpha = load<uint64_t>(p + 0x50u);
        const uint64_t dimx = load<uint64_t>(p + 0x60u);
        const uint32_t format = load<uint32_t>(desc + 0x14u);

        const uint64_t units = (bufferWidth + 0x3Fu) >> 6;
        const uint64_t newTag = (tag & 0x3FFFFFFF8000ull) | 0x8000u | 0x1000000000000000ull;
        const uint64_t newFrame = (frameWord & 0xFFFFFFFFC0C0FE00ull) | (base & 0x1FFu) | ((units & 0x3Fu) << 16) |
                                  (static_cast<uint64_t>(format & 0x3Fu) << 24);
        const uint64_t newScissor = (scissor & 0xF800F800F800F800ull) |
                                    (static_cast<uint64_t>((bufferWidth - 1u) & 0x7FFu) << 16) |
                                    (static_cast<uint64_t>((bufferHeight - 1u) & 0x7FFu) << 48);
        store<uint64_t>(p + 0x10u, newFrame);
        store<uint64_t>(p, newTag);
        store<uint64_t>(p + 8u, (tagHigh & 0xFFFFFFFFFFFFFFF0ull) | 0xEu);
        store<uint64_t>(p + 0x18u, 0x4Cu);
        store<uint64_t>(p + 0x20u, (test & 0xFFFFFFFFF0FFFE00ull) | 0x01000000u | 0x100000000ull);
        store<uint64_t>(p + 0x28u, 0x4Eu);
        store<uint64_t>(p + 0x38u, 0x18u);
        store<uint64_t>(p + 0x40u, newScissor);
        store<uint64_t>(p + 0x48u, 0x40u);
        store<uint64_t>(p + 0x50u, alpha | 1u);
        store<uint64_t>(p + 0x58u, 0x1Au);
        store<uint64_t>(p + 0x60u, dimx | 1u);
        store<uint64_t>(p + 0x68u, 0x46u);
        store<uint32_t>(p + 0x14u, 0u);
        store<uint16_t>(p + 0x30u, 0u);
        store<uint16_t>(p + 0x34u, 0u);

        const bool deep = (format == 2u || format == 0xAu) && load<uint32_t>(desc + 4u) < 2u;
        const uint64_t dither = load<uint64_t>(p + 0x70u);
        store<uint64_t>(p + 0x70u, deep ? dither | 1u : dither & ~1ull);
        const uint64_t texTest = load<uint64_t>(p + 0x80u);
        const uint32_t textureBase = load<uint32_t>(desc + 0x24u);
        const uint32_t width = load<uint32_t>(desc + 8u);
        const int16_t mode = load<int16_t>(desc + 4u);
        store<uint64_t>(p + 0x78u, 0x45u);
        store<uint64_t>(p + 0x80u, (texTest & 0xFFFFFFFFFFF90000ull) | 0x30000u);
        store<uint64_t>(p + 0x88u, 0x47u);
        store<uint32_t>(sp + 0x18u, 1u);
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, 0u);
        store<uint32_t>(sp + 0x10u, 0u);
        sceGsSetDefTexEnv(::ga2::gptr<void>(p + 0x90u), 1,
                          static_cast<int16_t>(static_cast<int32_t>(textureBase << 21) >> 16),
                          static_cast<int16_t>(static_cast<int32_t>((width + 0x3Fu) << 10) >> 16), mode, 0xA, 0xA, 0, 0, 0,
                          0, 1);

        const uint64_t tex = load<uint64_t>(p + 0xC0u);
        const uint64_t sampling = load<uint64_t>(p + 0xD0u);
        const uint32_t textureWidth = load<uint32_t>(desc + 8u);
        const uint32_t textureHeight = load<uint32_t>(desc + 0xCu);
        // the listing clears bits 0..3, 5..7, 9 and 10 one by one (bits 4 and 8 are set, 11 and above are kept)
        const uint64_t newSampling = (sampling & 0xFFFFFFFFFFFFF800ull) | 0x116u;
        const uint64_t newTex = (tex & 0xFFFFF00000000000ull) | 0xAu |
                                (static_cast<uint64_t>((textureWidth - 1u) & 0x3FFu) << 14) |
                                (static_cast<uint64_t>((textureHeight - 1u) & 0x3FFu) << 34);
        store<uint8_t>(p + 0xE3u, 0x80u);
        store<uint8_t>(p + 0xE0u, 0x80u);
        store<uint8_t>(p + 0xE1u, 0x80u);
        store<uint8_t>(p + 0xE2u, 0x80u);
        const uint32_t drawn = load<uint32_t>(desc + 0x18u);
        const uint32_t shown = load<uint32_t>(desc + 8u);
        store<uint64_t>(p + 0xC0u, newTex);
        store<uint64_t>(p + 0xD0u, newSampling);
        store<float>(p + 0xE4u, 1.0f);
        store<uint64_t>(p + 0xE8u, 1u);
        store<uint64_t>(p + 0xD8u, 0u);

        const uint32_t quad = p + 0xF0u;
        uint32_t count = 0x12u;
        if (drawn == shown)
            count = static_cast<uint32_t>(
                        Axl_FillStripRecords(::ga2::gptr<void>(quad), ::ga2::gptr<void>(desc))) +
                    0xEu;
        else
        {
            const uint32_t down = load<uint32_t>(desc + 0xCu);
            const uint64_t first = load<uint64_t>(quad);
            const uint64_t second = load<uint64_t>(quad + 0x20u);
            const uint32_t u = ((shown << 4) + 8u) & 0x3FF8u;
            const uint32_t v = ((down << 4) + 8u) & 0x3FF8u;
            const uint32_t right = static_cast<uint32_t>(load<uint16_t>(desc + 0x18u)) << 4;
            const uint32_t bottom = static_cast<uint32_t>(load<uint16_t>(desc + 0x1Cu)) << 4;
            const uint64_t corner = (((first & 0xFFFFFFFFFFFFC000ull) | 8u) & 0xFFFFFFFFC000FFFFull) | 0x80000u;
            const uint64_t opposite = (((second & 0xFFFFFFFFFFFFC000ull) | u) & 0xFFFFFFFFC000FFFFull) |
                                      (static_cast<uint64_t>(v) << 16);
            store<uint64_t>(quad + 0x38u, 5u);
            store<uint64_t>(quad, corner);
            store<uint64_t>(quad + 0x20u, opposite);
            store<uint64_t>(quad + 0x28u, 3u);
            store<uint16_t>(quad + 0x30u, static_cast<uint16_t>(right));
            store<uint16_t>(quad + 0x32u, static_cast<uint16_t>(bottom));
            store<uint64_t>(quad + 8u, 3u);
            store<uint16_t>(quad + 0x10u, 0u);
            store<uint16_t>(quad + 0x12u, 0u);
            store<uint32_t>(quad + 0x14u, 0u);
            store<uint64_t>(quad + 0x18u, 5u);
            store<uint32_t>(quad + 0x34u, 0u);
        }
        const uint64_t head = load<uint64_t>(p);
        const uint32_t total = count + 1u;
        store<uint32_t>(block + 0x9Cu, total);
        store<uint64_t>(p, (head & 0xFFFFFFFFFFFF8000ull) | (count & 0x7FFFu));
        if (total >= 0x60u)
            w160::assertFailed(kData_Str_AssertFormat_C04646_t160, kData_Str_AssertFile_C04646_t160, 0x311u,
                               kData_Str_AssertFunction_C04646_t160, kData_Str_AssertExpression_C04646_t160,
                               kAddr_AxlFBufCreateCopyFlipPacket + 0x568u);
    }
    return FlushCache(0u);
}

GA2_END_DISC_NS
