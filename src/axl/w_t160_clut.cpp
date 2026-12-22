// Wave t160, axl: resetting a raster's description (C04671). It inlines AxlClutMgrUnregisterRaster (the assertion's
// function string, axl_clutmgr.c); the release call passes "axl_tex.c". Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t160_assert.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0022a7c8, mugen-1 0x00244220, mugen-2 0x0022c278, eigou-1 0x00250f20, eigou-2 0x00245290; cluster C04671
// Releases what the raster holds (flag 0x10: its CLUT cache entry; else flags 0x0c: its block; flag 2: its memory through
// the owner object's release function), stores memory, and when format / width / height differ from the stored ones
// recomputes size and buffer width. With checkClut, a small format-0 raster of CLUT shape gets flag 0x20.
// Frame 0x40: s0..s5 +0..+0x28, ra +0x30. +0x14 is only ever cleared here.
void Axl_ResetRaster_C04671(uint64_t raster, uint64_t format, uint64_t width, uint64_t height, uint32_t memory,
                            uint64_t checkClut)
{
    using ::ga2::load;
    using ::ga2::store;
    const auto sx = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(raster);
    uint32_t flags = load<uint32_t>(self);
    if ((flags & 0x10u) != 0u)
    {
        const uint32_t cache = kData_ClutCache_t160;
        const uint32_t base = load<uint32_t>(cache + 0xCu);
        const uint32_t block = load<uint16_t>(self + 0x10u);
        const uint32_t entries = load<uint32_t>(cache + 8u);
        uint32_t offset = block - (base << 5);
        if (static_cast<int32_t>(offset) < 0)
            offset += 3u;
        const uint32_t entry = entries + (static_cast<uint32_t>(static_cast<int32_t>(offset) >> 2) << 4);
        const uint32_t cached = load<uint32_t>(entry + 0xCu);
        if (sx(cached) == raster)
        {
            const uint32_t word = load<uint32_t>(cached);
            store<uint32_t>(entry + 0xCu, 0u);
            store<uint32_t>(cached, word & 0xFFFFFFEFu);
            store<uint32_t>(entry + 8u, load<uint32_t>(entry + 8u) & 0xFFFFFFFEu);
        }
        else
            w160::assertFailed(kData_Str_AssertFormat_C04671_t160, kData_Str_AssertFile_C04671_t160, 0xFEu,
                               kData_Str_AssertFunction_C04671_t160, kData_Str_AssertExpression_C04671_t160,
                               kAddr_Axl_ResetRaster_C04671 + 0xC0u);
        flags = load<uint32_t>(self);
    }
    else if ((flags & 0x1Cu) != 0u)
    {
        // C04686 reads its arguments from the guest registers, so they are loaded as for the original's jal.
        const int32_t first = static_cast<int32_t>(load<uint16_t>(self + 0x10u) >> 5);
        if (R5900Context *ctx = ::ga2::g_env.ctx)
        {
            ::ga2::abi::setScalarReg(ctx->r[4], static_cast<uint64_t>(first));
            ::ga2::abi::setScalarReg(ctx->r[5], 1u);
        }
        Axl_ReleaseBlockRange(first, 1);
        flags = load<uint32_t>(self);
    }
    if ((flags & 2u) != 0u)
    {
        const uint32_t owner = load<uint32_t>(self + 0x1Cu);
        const uint32_t address = load<uint32_t>(self + 0x18u);
        if (owner == kData_ClutOwner_t160)
            store<uint32_t>(owner + 0xCu, load<uint32_t>(owner + 0xCu) - 1u);
        const uint32_t context = load<uint32_t>(owner);
        const uint32_t release = load<uint32_t>(owner + 8u);
        ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(release, sx(context), sx(address),
                                                                  sx(kData_Str_AxlTexFile_C04671_t160), 0x15Cu);
        flags = load<uint32_t>(self);
    }
    store<uint32_t>(self + 0x18u, memory);
    store<uint32_t>(self, flags & 0xFFFFFFDDu);
    const uint8_t stored = load<uint8_t>(self + 0x14u);
    store<uint32_t>(self + 0x1Cu, 0u);
    if (stored != format || load<uint16_t>(self + 0xCu) != width || load<uint16_t>(self + 0xEu) != height)
    {
        store<uint8_t>(self + 0x14u, 0u);
        store<uint16_t>(self + 0xCu, static_cast<uint16_t>(width));
        store<uint16_t>(self + 0xEu, static_cast<uint16_t>(height));
        const int32_t bytes = Axl_ImageBytes(static_cast<uint32_t>(format), static_cast<int32_t>(width),
                                             static_cast<int32_t>(height));
        store<int32_t>(self + 8u, bytes);
        const int32_t pages =
            Axl_PageCountForFormat_C04699(format, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
        store<uint16_t>(self + 0x12u, static_cast<uint16_t>(pages));
        const uint32_t wide = static_cast<uint32_t>(width);
        uint8_t units;
        if (static_cast<uint32_t>(format) - 0x13u < 2u)
        {
            int32_t value = static_cast<int32_t>(wide + 0x7Fu);
            if (value < 0)
                value = static_cast<int32_t>(wide + 0xFEu);
            units = static_cast<uint8_t>(static_cast<uint32_t>(value >> 7) << 1);
        }
        else
        {
            int32_t value = static_cast<int32_t>(wide + 0x3Fu);
            if (value < 0)
                value = static_cast<int32_t>(wide + 0x7Eu);
            units = static_cast<uint8_t>(value >> 6);
        }
        store<uint8_t>(self + 0x15u, units);
    }
    if (checkClut != 0u && load<uint8_t>(self + 0x14u) == 0u)
    {
        const uint16_t across = load<uint16_t>(self + 0xCu);
        if (across == 0x10u || across == 8u)
        {
            const uint16_t down = load<uint16_t>(self + 0xEu);
            if ((down & 1u) == 0u && down < 0x11u)
                store<uint32_t>(self, load<uint32_t>(self) | 0x20u);
        }
    }
}

GA2_END_DISC_NS
