// t182: AxlTexAttachClutImage (C04693).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    void print182(uint32_t format, uint32_t first)
    {
        (void)Libc_printf(gptr<const char>(format), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(first))),
                          0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x0022ded0, mugen-1 0x00247928, mugen-2 0x0022f980, eigou-1 0x00254628, eigou-2 0x00248998; cluster C04693
// AxlTexAttachClutImage (the name in its error message): for a texture with a clut raster (+0x28) and a 16 byte aligned
// image, the format byte (C04717, low 3 bits: 0x20, 0x18, 0x10, 8, 4, else 0 bits per pixel) gives a 16x16 (8 bit) or
// 8x2 (4 bit) clut. A shared raster (reference word +4 >= 2) is destroyed and replaced by a new pool block, flagged 0x20
// for even heights up to 16; result 0, or 1 (raster cleared, +0x2e = 0) when the pool is empty. An unshared raster is reset
// in place (C04671), +0x2e = 0, result 1. No raster, other formats or a misaligned image: result 0. Frame 0x30.
int32_t AxlTexAttachClutImage(gptr<void> texture, gptr<void> image)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);

    if (field<uint32_t>(texture, 0x28) == 0u)
        return 0;
    if ((image.addr & 0xfu) != 0u)
    {
        print182(kData_Str_ClutErrorFmt_t182, kData_Str_ClutFunction_t182);
        print182(kData_Str_ClutAlign_t182, 0u);
        return 0;
    }
    const uint32_t format = Axl_GetByte_58(texture) & 7u;
    uint32_t bits = 0u;
    switch (format)
    {
    case 0: bits = 0x20u; break;
    case 1: bits = 0x18u; break;
    case 2: bits = 0x10u; break;
    case 3: bits = 8u; break;
    case 4: bits = 4u; break;
    default: break;
    }
    uint32_t width, height;
    if (bits == 8u)
        width = 0x10u, height = 0x10u;
    else if (bits == 4u)
        width = 8u, height = 2u;
    else
        return 0;

    const uint32_t raster = field<uint32_t>(texture, 0x28);
    if (field<int32_t>(gptr<void>(raster), 0x4) < 2)
    {
        Axl_ResetRaster_C04671(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(raster))), 0u, width, height,
                               image.addr, 1u);
        field<uint16_t>(texture, 0x2e) = 0u;
        return 1;
    }
    (void)AxlRasterDestroy(gptr<void>(raster));
    const gptr<void> block = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_ClutRaster_t182));
    if (block.addr == 0u)
    {
        field<uint32_t>(texture, 0x28) = 0u;
        field<uint16_t>(texture, 0x2e) = 0u;
        return 1;
    }
    field<uint16_t>(block, 0x10) = 0u;
    field<uint32_t>(block, 0x4) = 1u;
    field<uint32_t>(block, 0x0) = 1u;
    field<uint8_t>(block, 0x14) = 0u;
    field<uint16_t>(block, 0xc) = static_cast<uint16_t>(width);
    field<uint16_t>(block, 0xe) = static_cast<uint16_t>(height);
    field<uint32_t>(block, 0x8) = static_cast<uint32_t>(Axl_ImageBytes(0u, static_cast<int32_t>(width),
                                                                         static_cast<int32_t>(height)));
    const int32_t pages = Axl_PageCountForFormat_C04699(0u, width, height);
    const uint8_t fixedFlag = field<uint8_t>(block, 0x14);
    field<uint16_t>(block, 0x12) = static_cast<uint16_t>(pages);
    field<uint8_t>(block, 0x15) = static_cast<uint8_t>(static_cast<int32_t>(width + 0x3fu) >> 6);
    field<uint32_t>(block, 0x18) = image.addr;
    field<uint32_t>(block, 0x1c) = 0u;
    bool flag = false;
    if (fixedFlag == 0u)
    {
        const uint16_t wide = field<uint16_t>(block, 0xc);
        if (wide == 0x10u || wide == 8u)
        {
            const uint16_t high = field<uint16_t>(block, 0xe);
            flag = (high & 1u) == 0u && high < 0x11u;
        }
    }
    if (flag)
        field<uint32_t>(block, 0x0) = field<uint32_t>(block, 0x0) | 0x20u;
    field<uint32_t>(texture, 0x28) = block.addr;
    return 0;
}
GA2_END_DISC_NS
