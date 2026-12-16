// Wave t35, game: thumbnail image block builder (cluster C04164, source file game/adv/thumbnail.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // the guest stack pointer of the call being served
    uint32_t entrySp()
    {
        return ::ga2::g_env.ctx ? static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) : 0u;
    }
}

// orig zettai 0x002039b0, mugen-1 0x0021d0e0, mugen-2 0x00205458, eigou-1 0x00229d98, eigou-2 0x0021e150; cluster C04164
// names: the allocation call passes the strings "MakeAgi" and "game/adv/thumbnail.cpp" (line 0x78); descriptive name.
// Builds an image block: a 0x20 (0x30 with a second image) byte header followed by the first image (Axl_ImageBytes of the
// format, width and height bytes) and, when src2 is not 0, the second image behind it (0x400 bytes for the formats 0x13 and 0x1b,
// 0x40 for 0x14, 0x2c and 0x24, else 0). The block is dest (allocated with C00022 on the heap object kData_HeapObj_2b6420 when
// dest is 0). Header words: +0 0x20, +4 halfword 1, +6 halfword (src2 != 0), +8 header size, +0xe format byte, +0x10 width >> 6,
// +0x12 and +0x1a height halfwords, +0x18 width halfword, and with a second image +0x1c its offset, +0x24 byte 1, +0x2c and
// +0x2e the halfwords 0x10 / 2 or 8 by format. The bytes at +0xf and +0x11 (and +0x25 .. +0x27 with a second image) are the stale
// bytes of the recompiled function's own stack frame at sp - 0xb0 + 0x17, +0x19, +0x39 .. +0x3b; they are read from the guest
// stack at entry as the original copies them. Returns the block.
uint64_t Game_BuildThumbnailBlock_C04164(uint64_t dest, gptr<const void> src1, uint64_t src2, int64_t format, int32_t width,
                                         int32_t height)
{
    // the frame the original has below the entry sp: its unwritten local bytes are copied into the header
    const uint32_t frame = entrySp() - 0xb0u;
    const uint8_t stale17 = at<uint8_t>(frame + 0x17u);
    const uint8_t stale19 = at<uint8_t>(frame + 0x19u);
    const uint8_t stale39 = at<uint8_t>(frame + 0x39u);
    const uint8_t stale3a = at<uint8_t>(frame + 0x3au);
    const uint8_t stale3b = at<uint8_t>(frame + 0x3bu);

    uint32_t headerRaw = (src2 != 0u) ? 0x30u : 0x1cu;
    const int32_t imageBytes = Axl_ImageBytes(static_cast<uint32_t>(format), width, height);
    uint32_t secondBytes = 0u;
    uint32_t half7 = 0u, half42 = 0u;
    if (src2 != 0u)
    {
        if (format == 0x13 || format == 0x1b)
        {
            secondBytes = 0x400u;
            half42 = 0x10u;
            half7 = 0x10u;
        }
        else if (format == 0x14 || format == 0x2c || format == 0x24)
        {
            half7 = 8u;
            secondBytes = 0x40u;
            half42 = 2u;
        }
    }
    const uint32_t headerSize = (headerRaw + 0xfu) & 0x70u;
    const uint32_t secondOffset = headerSize + static_cast<uint32_t>(imageBytes);
    const uint32_t total = secondOffset + secondBytes;
    uint64_t block = dest;
    if (dest == 0u)
    {
        block = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(
            C00022(gptr<void>(kData_HeapObj_2b6420), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(total))), 0x10u,
                   gptr<const char>(kData_Str_2e64e8), gptr<const char>(kData_Str_2e64f0), 0x78u)
                .addr)));
    }
    const uint32_t out = static_cast<uint32_t>(block);
    // the 0x30 byte local the original assembles (unwritten bytes are the stale ones named above)
    uint8_t local[0x44] = {};
    auto put32 = [&](uint32_t o, uint32_t v) { std::memcpy(local + o, &v, 4); };
    auto put16 = [&](uint32_t o, uint32_t v) { const uint16_t h = static_cast<uint16_t>(v); std::memcpy(local + o, &h, 2); };
    put32(0x00, 0x20u);
    put16(0x06, src2 != 0u ? 1u : 0u);
    put32(0x10, headerSize);
    local[0x16] = static_cast<uint8_t>(format);
    local[0x18] = static_cast<uint8_t>(static_cast<uint32_t>(width) >> 6);
    put16(0x20, static_cast<uint32_t>(width));
    put16(0x22, static_cast<uint32_t>(height));
    put32(0x30, secondOffset);
    local[0x38] = 1u;
    put16(0x40, half7);
    put16(0x42, half42);
    put16(0x04, 1u);
    put16(0x14, 0u);
    put16(0x1a, static_cast<uint32_t>(height));
    put16(0x1c, 0u);
    put16(0x1e, 0u);
    put16(0x34, 0u);
    local[0x36] = 0u;
    local[0x37] = 0u;
    put16(0x3c, 0u);
    put16(0x3e, 0u);
    local[0x17] = stale17;
    local[0x19] = stale19;
    local[0x39] = stale39;
    local[0x3a] = stale3a;
    local[0x3b] = stale3b;
    // the copies to the block: 8 + 8 + 8 + 4 bytes of the header
    std::memcpy(&at<uint8_t>(out + 0x00), local + 0x00, 8);
    std::memcpy(&at<uint8_t>(out + 0x08), local + 0x10, 8);
    std::memcpy(&at<uint8_t>(out + 0x10), local + 0x18, 8);
    std::memcpy(&at<uint8_t>(out + 0x18), local + 0x20, 4);
    if (src2 != 0u)
    {
        std::memcpy(&at<uint8_t>(out + 0x1c), local + 0x30, 8);
        std::memcpy(&at<uint8_t>(out + 0x24), local + 0x38, 8);
        std::memcpy(&at<uint8_t>(out + 0x2c), local + 0x40, 4);
    }
    Libc_memcpy(gptr<void>(out + headerSize), src1, static_cast<uint32_t>(imageBytes));
    if (src2 != 0u)
        Libc_memcpy(gptr<void>(out + secondOffset), gptr<const void>(static_cast<uint32_t>(src2)), secondBytes);
    return block;
}
GA2_END_DISC_NS
