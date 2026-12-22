// t171: AxlTexCreateFromAGI (axl_tex.c): a texture entry and its raster(s) from an AGI image in memory.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The frame's locals.
    constexpr uint32_t kColorNames = 0x0u, kClutNames = 0xa0u, kColorTag = 0x140u, kClutTag = 0x160u, kCopyFlag = 0x180u;

    void agiPrint(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    void agiErrorPrefix() { agiPrint(kData_Str_AgiError_t171, kData_Str_AgiName_t171); }

    // The width must be a multiple of 2 (pixel format 0), 4 (format 2) or 8 (the others).
    uint32_t agiWidthAligned(uint32_t format, uint32_t width)
    {
        const uint32_t kind = format & 7u;
        const uint32_t mask = kind == 0u ? 1u : (kind == 2u ? 3u : 7u);
        return (width & mask) == 0u ? 1u : 0u;
    }

    // Image bytes by the low three format bits (32, 24, 16, 8, 4 bits per pixel).
    uint32_t agiImageBytes(uint32_t kind, uint32_t width, uint32_t height)
    {
        switch (kind)
        {
        case 0:
            return (width * height) << 2;
        case 1:
            return width * height * 3u;
        case 2:
            return (width * height) << 1;
        case 3:
            return width * height;
        case 4:
            return ((((width + 1u) >> 1) * height) << 1) >> 1;
        default:
            return 0u;
        }
    }

    // Pages of the image by the GS pixel storage mode (the whole format byte).
    uint32_t agiPages(uint32_t psm, uint32_t width, uint32_t height)
    {
        switch (psm)
        {
        case 0:
        case 1:
        case 27:
        case 36:
        case 44:
        case 48:
        case 49:
            return ((width + 63u) >> 6) * ((height + 31u) >> 5);
        case 2:
        case 10:
        case 50:
        case 58:
            return ((width + 63u) >> 6) * ((height + 63u) >> 6);
        case 19:
            return ((width + 127u) >> 7) * ((height + 63u) >> 6);
        case 20:
            return ((width + 127u) >> 7) * ((height + 127u) >> 7);
        default:
            return 0u;
        }
    }

    // TEX0 buffer width.
    uint32_t agiBufferWidth(uint32_t psm, uint32_t width)
    {
        if (psm - 0x13u < 2u)
            return ((width + 127u) >> 7) << 1;
        return (width + 63u) >> 6;
    }

    // TEX0 size exponent: 1 up to 2, then the next power of two, 0 above 1024.
    uint32_t agiLog2(uint32_t size)
    {
        for (uint32_t bits = 1u; bits <= 10u; ++bits)
            if (size < (1u << bits) + 1u)
                return bits;
        return 0u;
    }

    // The name of the format from the frame's copy of the 5 x 8 table.
    uint32_t agiFormatName(uint32_t table, uint32_t format)
    {
        if ((format & 0xc0u) != 0u || !((format & 7u) < 5u))
            return 0u;
        return ::ga2::load<uint32_t>(table + (((format & 7u) * 8u + ((format >> 3) & 7u)) << 2));
    }

    // Copies the 40 name pointers to the frame, four doublewords at a time.
    void agiCopyNames(uint32_t to)
    {
        for (uint32_t block = 0; block < 0xa0u; block += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = at<uint64_t>(kData_Tbl_PsmNames_t171 + block + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store<uint64_t>(to + block + 8u * i, words[i]);
        }
    }

    // A raster entry from the image header: flags and count 1, format, size, bytes, pages and buffer width.
    void agiFillRaster(uint32_t raster, uint32_t header)
    {
        at<uint16_t>(raster + 0x10u) = 0u;
        at<uint32_t>(raster + 4u) = 1u;
        at<uint32_t>(raster) = 1u;
        const uint32_t format = at<uint8_t>(header + 6u);
        at<uint8_t>(raster + 0x14u) = static_cast<uint8_t>(format);
        at<uint16_t>(raster + 0xcu) = at<uint16_t>(header + 0x10u);
        const uint32_t height = at<uint16_t>(header + 0x12u);
        const uint32_t width = at<uint16_t>(raster + 0xcu);
        at<uint16_t>(raster + 0xeu) = static_cast<uint16_t>(height);
        at<uint32_t>(raster + 8u) = agiImageBytes(format & 7u, width, height);
        at<uint16_t>(raster + 0x12u) = static_cast<uint16_t>(agiPages(format, width, height));
        const uint32_t bufferWidth =
            format - 0x13u < 2u ? static_cast<uint32_t>(static_cast<int32_t>(width + 127u) >> 7) << 1
                                : static_cast<uint32_t>(static_cast<int32_t>(width + 63u) >> 6);
        at<uint8_t>(raster + 0x15u) = static_cast<uint8_t>(bufferWidth);
    }

    // The raster's data: a copy in memory of the allocator (named `prefix` + the texture name, up to 31 characters, built
    // at `tag`), or a pointer into the image.
    void agiRasterData(uint32_t raster, uint32_t header, uint32_t image, uint32_t tag, uint32_t prefix, uint32_t name,
                       uint64_t allocator, uint32_t copyFlag)
    {
        if (copyFlag == 0u)
        {
            const uint32_t offset = at<uint32_t>(header);
            at<uint32_t>(raster + 0x1cu) = 0u;
            at<uint32_t>(raster + 0x18u) = image + offset;
            return;
        }
        const uint8_t first = at<uint8_t>(prefix);
        const uint8_t second = at<uint8_t>(prefix + 1u);
        ::ga2::store<uint8_t>(tag, first);
        ::ga2::store<uint8_t>(tag + 1u, second);
        uint32_t length = 2u;
        uint32_t source = name;
        uint8_t c = at<uint8_t>(source);
        if (c != 0u)
        {
            do
            {
                ::ga2::store<uint8_t>(tag + length, c);
                ++length;
                ++source;
                if (!(length < 31u))
                    break;
                c = at<uint8_t>(source);
            } while (c != 0u);
        }
        ::ga2::store<uint8_t>(tag + length, 0u);
        const uint32_t record = static_cast<uint32_t>(allocator);
        at<uint32_t>(raster + 0x1cu) = record;
        const uint32_t flags = at<uint32_t>(raster);
        const uint32_t bytes = at<uint32_t>(raster + 8u);
        at<uint32_t>(raster) = flags | 2u;
        if (allocator == kData_RasterOwner_t171)
            at<uint32_t>(record + 0xcu) = at<uint32_t>(record + 0xcu) + 1u; // +0x202c of the slot state before it
        const uint32_t context = at<uint32_t>(record);
        const uint32_t function = at<uint32_t>(record + 4u);
        const uint32_t memory = ::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
            function, context, bytes, 0x10u, tag, kData_Str_TexFile_t171, 0x14bu);
        const uint32_t offset = at<uint32_t>(header);
        at<uint32_t>(raster + 0x18u) = memory;
        Libc_memcpy(gptr<void>(memory), gptr<const void>(image + offset), at<uint32_t>(raster + 8u));
    }
} // namespace

// orig zettai 0x0022c458, mugen-1 0x00245eb0, mugen-2 0x0022df08, eigou-1 0x00252bb0, eigou-2 0x00246f20; cluster C04687
// AxlTexCreateFromAGI (the name it reports): checks the image (header count at +4 of 20 byte records before the raster
// header at +8, a palette flag halfword at +6), takes a texture entry and one or two rasters from their pools, fills them,
// copies the pixels into the allocator's memory when `copy` is set, sets up the entry's TEX0/TEX1/CLAMP values and links
// it into the texture ring. Result: the entry, or 0 (with a message for a bad image or an empty pool).
gptr<void> AxlTexCreateFromAGI(gptr<void> image, uint64_t name, uint64_t copy, uint64_t allocator)
{
    ::ga2::GuestFrame frame(0x1e0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x1d0u, 30u);
    w114::save(frame, 0x198u, w114::kS1);
    w114::save(frame, 0x1a8u, w114::kS3);
    w114::save(frame, 0x1b0u, w114::kS4);
    w114::save(frame, 0x1c0u, 22u);
    w114::save(frame, 0x1c8u, 23u);
    w114::save(frame, 0x190u, w114::kS0);
    w114::save(frame, 0x1a0u, w114::kS2);
    w114::save(frame, 0x1b8u, w114::kS5);
    w114::save(frame, 0x1d8u, w114::kRa);
    const uint64_t text = name != 0u ? name : static_cast<uint64_t>(kData_Str_AgiNoName_t171);
    const uint32_t textAddress = static_cast<uint32_t>(text);
    const uint32_t base = image.addr;
    ::ga2::store<uint32_t>(sp + kCopyFlag, static_cast<uint32_t>(copy));
    uint32_t texture = 0u, raster = 0u, clut = 0u;

    const auto release = [&]() {
        if (texture != 0u)
            AxlFixedMemPool_Free(gptr<void>(kData_TexPool_t171), gptr<void>(texture));
        if (raster != 0u)
            AxlFixedMemPool_Free(gptr<void>(kData_RasterPool_t171), gptr<void>(raster));
        if (clut != 0u)
            AxlFixedMemPool_Free(gptr<void>(kData_RasterPool_t171), gptr<void>(clut));
        return gptr<void>(0u);
    };

    if (copy != 0u && allocator == 0u && at<uint32_t>(kData_RasterOwner_t171 + 4u) == 0u)
        return gptr<void>(0u);
    const uint32_t records = at<uint16_t>(base + 4u);
    const uint32_t header = base + 8u;
    const uint32_t format = at<uint8_t>(header + 6u);
    const uint32_t width = at<uint16_t>(header + 0x10u);
    const uint32_t clutHeader = header + records * 20u;

    if (agiWidthAligned(format, width) == 0u)
    {
        agiErrorPrefix();
        const uint32_t again = at<uint8_t>(header + 6u);
        agiCopyNames(sp + kColorNames);
        const uint32_t formatName = agiFormatName(sp + kColorNames, again);
        agiPrint(kData_Str_AgiWidth_t171, text, formatName, at<uint16_t>(header + 0x10u));
        return release();
    }
    const uint32_t bytes = agiImageBytes(format & 7u, width, at<uint16_t>(header + 0x12u));
    if ((bytes & 0xfu) != 0u)
    {
        agiErrorPrefix();
        agiPrint(kData_Str_AgiSize_t171, text, bytes);
        return release();
    }
    if (at<uint16_t>(base + 6u) != 0u)
    {
        const uint32_t clutFormat = at<uint8_t>(clutHeader + 6u);
        const uint32_t clutWidth = at<uint16_t>(clutHeader + 0x10u);
        if (agiWidthAligned(clutFormat, clutWidth) == 0u)
        {
            agiErrorPrefix();
            const uint32_t again = at<uint8_t>(clutHeader + 6u);
            agiCopyNames(sp + kClutNames);
            const uint32_t formatName = agiFormatName(sp + kClutNames, again);
            agiPrint(kData_Str_AgiClutWidth_t171, text, formatName, at<uint16_t>(clutHeader + 0x10u));
            return release();
        }
        const uint32_t clutBytes = agiImageBytes(clutFormat & 7u, clutWidth, at<uint16_t>(clutHeader + 0x12u));
        if ((clutBytes & 0xfu) != 0u)
        {
            agiErrorPrefix();
            agiPrint(kData_Str_AgiClutSize_t171, text, clutBytes);
            return release();
        }
    }

    texture = AxlFixedMemPool_Alloc(gptr<void>(kData_TexPool_t171)).addr;
    if (texture == 0u)
    {
        agiErrorPrefix();
        agiPrint(kData_Str_AgiNoTexture_t171);
        return release();
    }
    raster = AxlFixedMemPool_Alloc(gptr<void>(kData_RasterPool_t171)).addr;
    bool full = raster == 0u;
    if (!full && at<uint16_t>(base + 6u) != 0u)
    {
        clut = AxlFixedMemPool_Alloc(gptr<void>(kData_RasterPool_t171)).addr;
        full = clut == 0u;
    }
    if (full)
    {
        agiErrorPrefix();
        agiPrint(kData_Str_AgiNoRaster_t171);
        return release();
    }
    const uint64_t owner = allocator != 0u ? allocator : static_cast<uint64_t>(kData_RasterOwner_t171);

    agiFillRaster(raster, header);
    agiRasterData(raster, header, base, sp + kColorTag, kData_Str_ImagePrefix_t171, textAddress, owner,
                  ::ga2::load<uint32_t>(sp + kCopyFlag));
    uint32_t clutFormatByte = 0u;
    if (at<uint16_t>(base + 6u) != 0u)
    {
        agiFillRaster(clut, clutHeader);
        agiRasterData(clut, clutHeader, base, sp + kClutTag, kData_Str_ClutPrefix_t171, textAddress, owner,
                      ::ga2::load<uint32_t>(sp + kCopyFlag));
        const uint32_t kind = at<uint8_t>(clut + 0x14u);
        clutFormatByte = at<uint8_t>(clutHeader + 6u);
        if (kind == 0u)
        {
            const uint32_t clutWidth = at<uint16_t>(clut + 0xcu);
            if (clutWidth == 0x10u || clutWidth == 8u)
            {
                const uint32_t clutHeight = at<uint16_t>(clut + 0xeu);
                if ((clutHeight & 1u) == 0u && clutHeight < 0x11u)
                    at<uint32_t>(clut) = at<uint32_t>(clut) | 0x20u;
            }
        }
    }

    at<uint8_t>(texture + 0x5au) = 1u;
    Libc_strncpy(gptr<char>(texture + 0x34u), gptr<const char>(textAddress), 0x1fu);
    at<uint8_t>(texture + 0x53u) = 0u;
    at<uint16_t>(texture + 0x2cu) = 0u;
    at<uint16_t>(texture + 0x2eu) = 0u;
    at<uint8_t>(texture + 0x5bu) = 0u;
    at<uint32_t>(texture + 0x28u) = clut;
    const uint16_t entryWidth = at<uint16_t>(raster + 0xcu);
    at<uint32_t>(texture + 0x18u) = 1u;
    at<uint16_t>(texture + 0x54u) = entryWidth;
    at<uint32_t>(texture + 0x24u) = raster;
    const uint16_t entryHeight = at<uint16_t>(raster + 0xeu);
    at<uint32_t>(texture + 0x30u) = 0u;
    at<uint16_t>(texture + 0x56u) = entryHeight;
    const uint8_t entryFormat = at<uint8_t>(raster + 0x14u);
    at<uint8_t>(texture + 0x59u) = 1u;
    at<uint8_t>(texture + 0x58u) = entryFormat;

    const uint32_t psm = at<uint8_t>(raster + 0x14u);
    const uint32_t texHeight = at<uint16_t>(raster + 0xeu);
    const uint32_t texWidth = at<uint16_t>(raster + 0xcu);
    const uint64_t tex0 = (static_cast<uint64_t>(psm) << 20) | (static_cast<uint64_t>(agiBufferWidth(psm, texWidth)) << 14) |
                          (static_cast<uint64_t>(agiLog2(texHeight)) << 30) | (static_cast<uint64_t>(agiLog2(texWidth)) << 26) |
                          (1ull << 34) | (static_cast<uint64_t>(clutFormatByte) << 51) | (1ull << 61);
    const uint32_t mode = at<uint8_t>(texture + 0x59u);
    at<uint64_t>(texture) = tex0;
    uint64_t tex1;
    if (mode < 2u)
        tex1 = (static_cast<uint64_t>(mode) << 5) | (static_cast<uint64_t>(mode) << 6);
    else
        tex1 = (static_cast<uint64_t>(mode - 2u < 2u ? 0u : 1u) << 5) | (static_cast<uint64_t>(mode) << 6);
    const int32_t maxU = static_cast<int32_t>(at<uint16_t>(texture + 0x54u)) - 1;
    const int32_t maxV = static_cast<int32_t>(at<uint16_t>(texture + 0x56u)) - 1;
    at<uint64_t>(texture + 8u) = tex1;
    at<uint64_t>(texture + 0x10u) = (static_cast<uint64_t>(static_cast<int64_t>(maxU)) << 14) |
                                    (static_cast<uint64_t>(static_cast<int64_t>(maxV)) << 34) | 0xaull;

    const uint32_t ring = kData_TexList_t171;
    const uint32_t link = texture + 0x1cu;
    const uint32_t previous = at<uint32_t>(ring + 4u);
    at<uint32_t>(texture + 0x1cu) = ring;
    at<uint32_t>(texture + 0x20u) = previous;
    at<uint32_t>(at<uint32_t>(ring + 4u)) = link;
    at<uint32_t>(ring + 4u) = link;
    return gptr<void>(texture);
}

GA2_END_DISC_NS
