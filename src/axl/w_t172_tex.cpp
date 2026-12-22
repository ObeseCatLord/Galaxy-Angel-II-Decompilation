// t172: texture entry allocation of the Axl texture manager.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t172.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print(uint32_t format, uint64_t a1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x0022ea40, mugen-1 0x00248498, mugen-2 0x002304f0, eigou-1 0x00255198, eigou-2 0x00249508; cluster C04708
// Creates a texture entry named `name` of GS pixel format `kind` and size width x height: reserves the blocks its pixels
// need (page sizes by format; other formats need none; the table has 0x3b entries, `kind` compared as a whole register),
// creates the entry with the block range and marks it (byte +0x5a bit 5). Returns 0 with a report when no range is free or
// the entry cannot be made (the range is then released).
gptr<void> Axl_AllocTexture_C04708(gptr<const char> name, uint64_t kind, uint64_t width, uint64_t height)
{
    const uint32_t w = static_cast<uint32_t>(width), h = static_cast<uint32_t>(height);
    uint32_t blocks = 0u;
    if (kind < 0x3bu)
    {
        switch (static_cast<uint32_t>(kind))
        {
        case 0x00:
        case 0x01:
        case 0x1b:
        case 0x24:
        case 0x2c:
        case 0x30:
        case 0x31:
            blocks = ((w + 0x3fu) >> 6) * ((h + 0x1fu) >> 5);
            break;
        case 0x02:
        case 0x0a:
        case 0x32:
        case 0x3a:
            blocks = ((w + 0x3fu) >> 6) * ((h + 0x3fu) >> 6);
            break;
        case 0x13:
            blocks = ((w + 0x7fu) >> 7) * ((h + 0x3fu) >> 6);
            break;
        case 0x14:
            blocks = ((w + 0x7fu) >> 7) * ((h + 0x7fu) >> 7);
            break;
        default:
            break;
        }
    }
    const int32_t first = Axl_ReserveBlockRange(static_cast<int64_t>(static_cast<int32_t>(blocks)));
    if (first < 0)
    {
        print(kData_Str_TexErrorFormat_t172, sext(kData_Str_TexAllocName_t172));
        print(kData_Str_TexNoBlockMessage_t172, sext(blocks));
        return gptr<void>(0u);
    }
    const gptr<void> entry = Axl_CreateTextureEntry(name, static_cast<uint32_t>(kind), width, height, static_cast<uint32_t>(first),
                                                    (w + 0x3fu) >> 6, 0u);
    if (entry.addr == 0u)
    {
        print(kData_Str_TexErrorFormat_t172, sext(kData_Str_TexAllocName_t172));
        print(kData_Str_TexNoEntryMessage_t172);
        Axl_ReleaseBlockEntries(first);
        return gptr<void>(0u);
    }
    field<uint8_t>(entry, 0x5a) = static_cast<uint8_t>(field<uint8_t>(entry, 0x5a) | 0x20u);
    return entry;
}
GA2_END_DISC_NS
