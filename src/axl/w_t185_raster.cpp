// AxlClutMgrSetRasterUsed (t185). Name and file from the assert strings (axl_clutmgr.c).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    void message185(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // Unlinks a node (+0 next, +4 previous) and links it in at the tail of the list whose head is given.
    void moveToTail185(uint32_t node, uint32_t head)
    {
        const uint32_t next = at<uint32_t>(node);
        const uint32_t previous = at<uint32_t>(node + 4u);
        at<uint32_t>(previous) = next;
        const uint32_t nextAgain = at<uint32_t>(node);
        const uint32_t previousAgain = at<uint32_t>(node + 4u);
        at<uint32_t>(nextAgain + 4u) = previousAgain;
        const uint32_t tail = at<uint32_t>(head + 4u);
        at<uint32_t>(node + 4u) = tail;
        at<uint32_t>(node) = head;
        const uint32_t last = at<uint32_t>(head + 4u);
        at<uint32_t>(last) = node;
        at<uint32_t>(head + 4u) = node;
    }

    // Reserves video memory for the raster and queues its upload.
    bool upload185(uint32_t raster)
    {
        if (Axl_ReserveBlockTableRange(gptr<void>(raster)) < 0)
            return false;
        Axl_AddImageUploadPacket(gptr<void>(raster));
        return true;
    }
}

// orig zettai 0x22a438, mugen-1 0x243e90, mugen-2 0x22bee8, eigou-1 0x250b90, eigou-2 0x244f00; cluster C04670
// Makes the texture's rasters current and writes their base pointers into its TEX0 word (+0): texture +0x5a flags (0x10 a
// render target, 4 / 8 which buffer; 0xe fixed), +0x5b set means a pair handled by C04669, +0x24 the image raster, +0x28
// the CLUT raster, +0x2c / +0x2e offsets, +0x34 name. Returns 0 (with a warning) when a raster cannot be uploaded.
int32_t AxlClutMgrSetRasterUsed(gptr<void> self)
{
    const uint32_t texture = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        if (at<uint8_t>(texture + 0x5bu) == 0u)
        {
            const uint32_t flags = at<uint8_t>(texture + 0x5au);
            if ((flags & 0x10u) != 0u)
            {
                uint32_t base;
                if ((flags & 4u) != 0u)
                    base = Unknown_C04654();
                else if ((flags & 8u) != 0u)
                    base = Unknown_C04655();
                else
                    return 1;
                const uint64_t bits = static_cast<uint32_t>(base << 5u);
                const uint64_t old = at<uint64_t>(texture);
                at<uint64_t>(texture) = (old & 0xffffffffffffc000ull) | bits;
                return 1;
            }
            if ((flags & 0xeu) != 0u)
                return 1;

            const uint32_t image = at<uint32_t>(texture + 0x24u);
            if ((at<uint32_t>(image) & 0x1cu) == 0u && !upload185(image))
            {
                message185(kData_Str_LoadFail1_t180);
                const uint32_t failed = at<uint32_t>(texture + 0x24u);
                const uint64_t pages = at<uint16_t>(failed + 0x12u);
                message185(kData_Str_ClutUploadImage_t185, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture + 0x34u))), pages);
                return 0;
            }
            const uint32_t clut = at<uint32_t>(texture + 0x28u);
            const uint64_t name = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture + 0x34u)));
            if (clut != 0u)
            {
                const uint32_t manager = kData_Obj_ClutMgr_t180;
                if (((at<uint32_t>(clut) >> 4u) & 1u) != 0u)
                {
                    // already in a slot: touch the block
                    int32_t slot = static_cast<int32_t>(at<uint16_t>(clut + 0x10u));
                    const uint32_t basePage = at<uint32_t>(manager + 0xcu);
                    const uint32_t blocks = at<uint32_t>(manager + 8u);
                    slot -= static_cast<int32_t>(basePage << 5u);
                    if (slot < 0)
                        slot += 3;
                    const uint32_t block = blocks + (static_cast<uint32_t>(slot >> 2) << 4u);
                    if (at<uint32_t>(block + 0xcu) == clut)
                        moveToTail185(block, manager);
                    else
                        trap::assertionFailed({kData_Str_AssertFormat_t180, kData_Str_ClutFile_t180, 0xc0u,
                                               kData_Str_ClutFunc_t180, kData_Str_ClutExpr_t180},
                                              kAddr_AxlClutMgrSetRasterUsed + 0x180u);
                }
                else
                {
                    const uint32_t clutFlags = at<uint32_t>(clut);
                    if ((clutFlags & 0x1cu) == 0u)
                    {
                        if (((clutFlags >> 5u) & 1u) != 0u)
                        {
                            // a managed CLUT takes the oldest block: its address is the block's, so only the upload
                            const uint32_t block = at<uint32_t>(manager);
                            moveToTail185(block, manager);
                            const uint32_t evicted = at<uint32_t>(block + 0xcu);
                            if (evicted != 0u)
                                at<uint32_t>(evicted) = at<uint32_t>(evicted) & ~0x10u;
                            const uint32_t blockFlags = at<uint32_t>(block + 8u);
                            const uint32_t blocks = at<uint32_t>(manager + 8u);
                            at<uint32_t>(block + 0xcu) = clut;
                            at<uint32_t>(block + 8u) = blockFlags | 1u;
                            const int32_t offset = static_cast<int32_t>(block - blocks) >> 2;
                            const uint32_t raster = at<uint32_t>(clut);
                            at<uint32_t>(clut) = raster | 0x10u;
                            const uint32_t basePage = at<uint32_t>(manager + 0xcu);
                            at<uint16_t>(clut + 0x10u) = static_cast<uint16_t>((basePage << 5u) + static_cast<uint32_t>(offset));
                            Axl_AddImageUploadPacket(gptr<void>(clut));
                        }
                        else if (!upload185(clut))
                        {
                            message185(kData_Str_LoadFail1_t180);
                            const uint32_t failed = at<uint32_t>(texture + 0x28u);
                            message185(kData_Str_ClutUploadClut_t185, name, at<uint16_t>(failed + 0x12u));
                            return 0;
                        }
                    }
                }
                const uint32_t current = at<uint32_t>(texture + 0x24u);
                if ((at<uint32_t>(current) & 0x1cu) == 0u)
                {
                    message185(kData_Str_LoadFail1_t180);
                    const uint32_t first = at<uint32_t>(texture + 0x24u);
                    const uint32_t second = at<uint32_t>(texture + 0x28u);
                    const uint32_t firstPages = at<uint16_t>(first + 0x12u);
                    const uint32_t secondPages = at<uint16_t>(second + 0x12u);
                    message185(kData_Str_ClutUploadBug_t185, name, firstPages + secondPages);
                    return 0;
                }
                const uint32_t palette = at<uint32_t>(texture + 0x28u);
                const uint32_t imageBase = at<uint16_t>(current + 0x10u);
                const uint64_t old = at<uint64_t>(texture);
                const uint32_t clutBase = at<uint16_t>(palette + 0x10u);
                const int32_t clutOffset = at<int16_t>(texture + 0x2eu);
                const int32_t imageOffset = at<int16_t>(texture + 0x2cu);
                const int64_t tbp = static_cast<int32_t>(imageBase + static_cast<uint32_t>(imageOffset));
                const uint64_t cbp = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clutBase + static_cast<uint32_t>(clutOffset))));
                at<uint64_t>(texture) = (old & 0xfff8001fffffc000ull) | static_cast<uint64_t>(tbp) | (cbp << 37u);
                return 1;
            }
            const uint32_t current = at<uint32_t>(texture + 0x24u);
            const uint64_t old = at<uint64_t>(texture);
            const uint32_t imageBase = at<uint16_t>(current + 0x10u);
            const int32_t imageOffset = at<int16_t>(texture + 0x2cu);
            const int64_t tbp = static_cast<int32_t>(imageBase + static_cast<uint32_t>(imageOffset));
            at<uint64_t>(texture) = (old & 0xffffffffffffc000ull) | static_cast<uint64_t>(tbp);
            return 1;
        }
    }
    return Axl_UseTexturePair_C04669(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0u);
}
GA2_END_DISC_NS
