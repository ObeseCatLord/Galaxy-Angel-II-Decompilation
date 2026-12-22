// Wave t162, axl: the texture manager's reset and list dump (axl_tex.c by link order).
#include "ga2gen.h"

#include "axl/w_t162_assert.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x22b630, mugen-1 0x245088, mugen-2 0x22d0e0, eigou-1 0x251d88, eigou-2 0x2460f8; cluster C04678
// descriptive name (the message names AxlTexMgrReset): when the shorts +0x2008 and +0x2004 of the block table differ, two
// messages and 0. Otherwise releases every block (C04686 with 0, -1), detaches every node of the ring at +0x2030 (bit 4 of the
// word its +0xc points to is cleared, +8 and +0xc become 0), restarts the table shorts from first and limit and returns 1.
int32_t Axl_TexMgrReset_C04678(int32_t first, int32_t limit)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t table = kData_BlockTable_t162;
    const int16_t current = at<int16_t>(table + 0x2008u);
    const int16_t start = at<int16_t>(table + 0x2004u);
    if (current != start)
    {
        w162::print(kData_Str_ErrFmtTex_t162, w162::sx(kData_Str_TexReset_t162));
        w162::print(kData_Str_WorkVram_t162);
        return 0;
    }
    // C04686 reads its two arguments from the registers.
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t pc = ctx->pc;
    ::ga2::abi::setScalarReg(ctx->r[4], 0u);
    ::ga2::abi::setScalarReg(ctx->r[5], ~uint64_t{0});
    ctx->pc = kAddr_Axl_ReleaseBlockRange;
    Axl_ReleaseBlockRange(0, -1);
    ctx->pc = pc;

    const uint32_t head = table + 0x2030u;
    for (uint32_t node = at<uint32_t>(head); node != head; node = at<uint32_t>(node))
    {
        const uint32_t target = at<uint32_t>(node + 0xcu);
        if (target != 0u)
            at<uint32_t>(target) = at<uint32_t>(target) & ~0x10u;
        at<uint32_t>(node + 8u) = 0u;
        at<uint32_t>(node + 0xcu) = 0u;
    }
    const uint16_t base = at<uint16_t>(table + 0x2010u);
    const uint32_t bottom = at<uint32_t>(head + 0xcu);
    const uint32_t room = static_cast<uint32_t>(limit) - base;
    const uint32_t top = at<uint32_t>(head + 0x10u);
    const int32_t roomShort = static_cast<int16_t>(room);
    const int32_t baseShort = static_cast<int16_t>(base);
    const uint32_t span = top - bottom;
    const uint32_t end = static_cast<uint32_t>(roomShort) + static_cast<uint32_t>(baseShort);
    at<uint16_t>(table + 0x200cu) = static_cast<uint16_t>(first);
    at<uint16_t>(table + 0x2004u) = static_cast<uint16_t>(first);
    at<uint16_t>(table + 0x2006u) = static_cast<uint16_t>(limit);
    at<uint16_t>(table + 0x2008u) = static_cast<uint16_t>(first);
    at<uint16_t>(table + 0x200au) = static_cast<uint16_t>(room);
    at<uint16_t>(table + 0x200eu) = static_cast<uint16_t>(room);
    if (span == static_cast<uint32_t>(baseShort))
    {
        at<uint32_t>(head + 0x10u) = end;
        at<uint32_t>(head + 0xcu) = static_cast<uint32_t>(roomShort);
    }
    return 1;
}

// orig zettai 0x22b8b8, mugen-1 0x245310, mugen-2 0x22d368, eigou-1 0x252010, eigou-2 0x246380; cluster C04680
// descriptive name (the formats): prints a line for every texture of the ring (name, width, height, pixel format, reference
// word +0x18, image and CLUT words of the rasters +0x24 / +0x28) and the use of the texture and raster pools.
void Axl_TexMgrDump_C04680()
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t head = kData_TexList_t162;
    for (uint32_t node = at<uint32_t>(head); node != head; node = at<uint32_t>(node))
    {
        const uint32_t texture = node - 0x1cu;
        const gptr<void> self(texture);
        const uint32_t name = Axl_AddrOf_34(self).addr;
        const uint32_t width = Axl_GetU16_54(self);
        const uint32_t height = Axl_GetU16_56(self);
        const uint32_t format = Axl_GetByte_58(self);
        const uint32_t image = at<uint32_t>(texture + 0x24u);
        uint32_t imageWord = 0u;
        uint32_t clutWord = 0u;
        const uint32_t references = at<uint32_t>(texture + 0x18u);
        if (image != 0u)
            imageWord = at<uint32_t>(image + 0x18u);
        const uint32_t clut = at<uint32_t>(texture + 0x28u);
        if (clut != 0u)
            clutWord = at<uint32_t>(clut + 0x18u);
        w162::print(kData_Str_TexLine_t162, w162::sx(name), w162::sx(width), w162::sx(height), w162::sx(format),
                    w162::sx(references), w162::sx(imageWord), w162::sx(clutWord));
    }
    const gptr<void> textures(kData_TexPool_t162);
    const uint32_t textureUsed = Axl_GetWord_0C(textures);
    const uint32_t textureSize = Axl_GetWord_08(textures);
    w162::print(kData_Str_TexPool_t162, w162::sx(textureUsed), w162::sx(textureSize));
    const gptr<void> rasters(kData_RasterPool_t162);
    const uint32_t rasterUsed = Axl_GetWord_0C(rasters);
    const uint32_t rasterSize = Axl_GetWord_08(rasters);
    w162::print(kData_Str_RasterPool_t162, w162::sx(rasterUsed), w162::sx(rasterSize));
}
GA2_END_DISC_NS
