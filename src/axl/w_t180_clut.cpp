// t180: C04669, which makes a pair of textures usable: registers their rasters and CLUTs, loads them and places each
// managed CLUT in a slot of the CLUT manager (the inlined AxlClutMgrSetRasterUsed, named by its assert string).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    struct Lists180
    {
        uint32_t rasters; // sp+0: the rasters and unmanaged CLUTs to load
        uint32_t cluts;   // sp+0x40: the managed CLUTs
        int32_t rasterCount = 0;
        int32_t clutCount = 0;
    };

    // A texture with flags +0x5a bits 1..3 clear gives its raster (+0x24) and its CLUT (+0x28): a CLUT with bit 5 of
    // word +0 is managed, else it is loaded like a raster. A texture with any of those bits and bit 4 takes its block
    // number from C04654 (bit 2) or C04655 (bit 3) into bits 0..13 of the first doubleword.
    void blockNumber180(uint32_t texture, uint32_t flags)
    {
        if ((flags & 0x10u) == 0u)
            return;
        uint32_t number;
        if ((flags & 4u) != 0u)
            number = Unknown_C04654();
        else if ((flags & 8u) != 0u)
            number = Unknown_C04655();
        else
            return;
        const uint64_t old = at<uint64_t>(texture);
        at<uint64_t>(texture) = (old & ~uint64_t{0x3fffu}) | static_cast<uint64_t>(number << 5);
    }

    void collectFirst180(uint32_t texture, Lists180 &lists)
    {
        const uint32_t flags = at<uint8_t>(texture + 0x5au);
        if ((flags & 0xeu) != 0u)
        {
            blockNumber180(texture, flags);
            return;
        }
        const uint32_t raster = at<uint32_t>(texture + 0x24u);
        lists.rasterCount = 1;
        const uint32_t clut = at<uint32_t>(texture + 0x28u);
        at<uint32_t>(lists.rasters) = raster;
        if (clut == 0u)
            return;
        if (((at<int32_t>(clut) >> 5) & 1) != 0)
        {
            at<uint32_t>(lists.cluts) = clut;
            lists.clutCount = 1;
        }
        else
        {
            at<uint32_t>(lists.rasters + 4u) = clut;
            lists.rasterCount = 2;
        }
    }

    void collectSecond180(uint32_t texture, Lists180 &lists)
    {
        const uint32_t flags = at<uint8_t>(texture + 0x5au);
        if ((flags & 0xeu) != 0u)
        {
            blockNumber180(texture, flags);
            return;
        }
        const uint32_t slot = static_cast<uint32_t>(lists.rasterCount) << 2;
        ++lists.rasterCount;
        const uint32_t raster = at<uint32_t>(texture + 0x24u);
        const uint32_t clut = at<uint32_t>(texture + 0x28u);
        at<uint32_t>(lists.rasters + slot) = raster;
        if (clut == 0u)
            return;
        if (((at<int32_t>(clut) >> 5) & 1) != 0)
        {
            at<uint32_t>(lists.cluts + (static_cast<uint32_t>(lists.clutCount) << 2)) = clut;
            ++lists.clutCount;
        }
        else
        {
            const uint32_t next = static_cast<uint32_t>(lists.rasterCount) << 2;
            ++lists.rasterCount;
            at<uint32_t>(lists.rasters + next) = clut;
        }
    }

    // The frames of an animated texture (count +0x5b, array +0x30), when bits 6..8 of the doubleword +8 are above 1:
    // at most bits 2..4 of it. Each plain frame's raster joins the load list, a numbered one gets its block number.
    void collectFrames180(uint32_t texture, Lists180 &lists)
    {
        if (at<uint8_t>(texture + 0x5bu) == 0u)
            return;
        const uint64_t mode = at<uint64_t>(texture + 8u);
        const uint32_t depth = static_cast<uint32_t>((mode & 0x1c0u) >> 6);
        int32_t limit = static_cast<int32_t>((mode & 0x1cu) >> 2);
        if (depth < 2u || limit <= 0)
            return;
        const int32_t frames = at<uint8_t>(texture + 0x5bu);
        if (limit >= frames)
            limit = frames;
        if (limit == 0)
            return;
        uint32_t out = lists.rasters + (static_cast<uint32_t>(lists.rasterCount) << 2);
        int32_t index = 0;
        do
        {
            const uint32_t array = at<uint32_t>(texture + 0x30u);
            const uint32_t frame = at<uint32_t>(array + (static_cast<uint32_t>(index) << 2));
            ++index;
            const uint32_t flags = at<uint8_t>(frame + 0x5au);
            if ((flags & 0xeu) == 0u)
            {
                const uint32_t raster = at<uint32_t>(frame + 0x24u);
                ++lists.rasterCount;
                at<uint32_t>(out) = raster;
                out += 4u;
            }
            else
            {
                blockNumber180(frame, flags);
            }
        } while (index < limit);
    }

    // unlinks a node of the slot list and appends it before the head
    void moveToTail180(uint32_t node, uint32_t head)
    {
        {
            const uint32_t next = at<uint32_t>(node);
            const uint32_t previous = at<uint32_t>(node + 4u);
            at<uint32_t>(previous) = next;
        }
        {
            const uint32_t next = at<uint32_t>(node);
            const uint32_t previous = at<uint32_t>(node + 4u);
            at<uint32_t>(next + 4u) = previous;
        }
        at<uint32_t>(node + 4u) = at<uint32_t>(head + 4u);
        at<uint32_t>(node) = head;
        at<uint32_t>(at<uint32_t>(head + 4u)) = node;
        at<uint32_t>(head + 4u) = node;
    }

    // Stores the texture's block numbers for the draw: with a CLUT (+0x28), bits 0..13 take raster block + x offset and
    // bits 37..50 the CLUT block + y offset; without one only bits 0..13 take raster block + x offset.
    void storeBlocks180(uint32_t texture)
    {
        const uint32_t clut = at<uint32_t>(texture + 0x28u);
        const uint32_t raster = at<uint32_t>(texture + 0x24u);
        if (clut != 0u)
        {
            const uint32_t clutBlock = at<uint16_t>(clut + 0x10u);
            const uint32_t rasterBlock = at<uint16_t>(raster + 0x10u);
            const uint64_t old = at<uint64_t>(texture);
            const int32_t x = at<int16_t>(texture + 0x2cu);
            const int32_t y = at<int16_t>(texture + 0x2eu);
            const int32_t low = static_cast<int32_t>(rasterBlock + static_cast<uint32_t>(x));
            const int32_t high = static_cast<int32_t>(clutBlock + static_cast<uint32_t>(y));
            at<uint64_t>(texture) = (old & 0xfff8001fffffc000ull) | static_cast<uint64_t>(static_cast<int64_t>(low)) |
                                    (static_cast<uint64_t>(static_cast<int64_t>(high)) << 37);
        }
        else
        {
            const uint64_t old = at<uint64_t>(texture);
            const uint32_t rasterBlock = at<uint16_t>(raster + 0x10u);
            const int32_t x = at<int16_t>(texture + 0x2cu);
            const int32_t low = static_cast<int32_t>(rasterBlock + static_cast<uint32_t>(x));
            at<uint64_t>(texture) = (old & ~uint64_t{0x3fffu}) | static_cast<uint64_t>(static_cast<int64_t>(low));
        }
    }
}

// orig zettai 0x00229d30, mugen-1 0x00243788, mugen-2 0x0022b7e0, eigou-1 0x00250488, eigou-2 0x002447f8; cluster C04669
// Takes two textures (either may be 0; the whole registers are tested). Collects what each needs (rasters and CLUTs, then
// their animation frames), loads the list (C04668); a short load prints two messages, dumps the texture pages (C04697) and
// gives 0 (else 1). Every managed CLUT is placed: a resident one (bit 4 of its flags) moves its slot to the tail of the
// manager's list (asserting that the slot holds it), else the least recently used slot (the head) is taken, its former
// owner loses bit 4, the CLUT gets block number base*32 + 4*slot index and is uploaded (C04664). Finally both textures get
// their block numbers. Frame 0xb0: the load list at +0, the CLUT list at +0x40, the result at +0x50.
int32_t Axl_UseTexturePair_C04669(uint64_t first, uint64_t second)
{
    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t a = static_cast<uint32_t>(first), b = static_cast<uint32_t>(second);
    Lists180 lists{frame.addr(), frame.addr() + 0x40u};
    const uint32_t result = frame.addr() + 0x50u;
    at<int32_t>(result) = 1;
    if (first != 0u)
        collectFirst180(a, lists);
    if (second != 0u)
        collectSecond180(b, lists);
    if (first != 0u)
        collectFrames180(a, lists);
    if (second != 0u)
        collectFrames180(b, lists);
    if (lists.rasterCount > 0 &&
        Axl_LoadRasters_C04668(gptr<uint32_t>(lists.rasters), static_cast<int64_t>(lists.rasterCount)) != lists.rasterCount)
    {
        const auto print = [](uint32_t format) {
            (void)Libc_printf(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f);
        };
        print(kData_Str_LoadFail1_t180);
        print(kData_Str_LoadFail2_t180);
        // the original counts the textures' frame counts down here; the loops have no effect
        (void)Axl_DumpTexPageInfo_C04697();
        at<int32_t>(result) = 0;
    }
    const uint32_t head = kData_Obj_ClutMgr_t180;
    for (int32_t i = 0; i < lists.clutCount; ++i)
    {
        const uint32_t entry = lists.cluts + 4u * static_cast<uint32_t>(i);
        const uint32_t clut = at<uint32_t>(entry);
        if (((at<int32_t>(clut) >> 4) & 1) != 0)
        {
            const int32_t block = static_cast<int32_t>(static_cast<uint32_t>(at<uint16_t>(clut + 0x10u)) -
                                                       (at<uint32_t>(head + 0xcu) << 5));
            const uint32_t slots = at<uint32_t>(head + 8u);
            const int32_t index = block / 4;
            const uint32_t node = slots + (static_cast<uint32_t>(index) << 4);
            if (at<uint32_t>(node + 0xcu) != clut)
            {
                trap::assertionFailed({kData_Str_AssertFormat_t180, kData_Str_ClutFile_t180, 0xc0u, kData_Str_ClutFunc_t180,
                                       kData_Str_ClutExpr_t180}, kAddr_Axl_UseTexturePair_C04669 + 0x4d8u);
                continue;
            }
            moveToTail180(node, head);
        }
        else
        {
            const uint32_t owner = at<uint32_t>(entry);
            const uint32_t node = at<uint32_t>(head);
            moveToTail180(node, head);
            const uint32_t former = at<uint32_t>(node + 0xcu);
            if (former != 0u)
                at<uint32_t>(former) = at<uint32_t>(former) & ~0x10u;
            const uint32_t used = at<uint32_t>(node + 8u);
            const uint32_t slots = at<uint32_t>(head + 8u);
            at<uint32_t>(node + 0xcu) = owner;
            at<uint32_t>(node + 8u) = used | 1u;
            const int32_t offset = static_cast<int32_t>(node - slots) >> 2;
            const uint32_t image = at<uint32_t>(entry);
            at<uint32_t>(owner) = at<uint32_t>(owner) | 0x10u;
            const uint32_t number = (at<uint32_t>(head + 0xcu) << 5) + static_cast<uint32_t>(offset);
            at<uint16_t>(owner + 0x10u) = static_cast<uint16_t>(number);
            Axl_AddImageUploadPacket(gptr<void>(image));
        }
    }
    if (first != 0u && (at<uint8_t>(a + 0x5au) & 0xeu) == 0u)
        storeBlocks180(a);
    if (second != 0u && (at<uint8_t>(b + 0x5au) & 0xeu) == 0u)
        storeBlocks180(b);
    return at<int32_t>(result);
}
GA2_END_DISC_NS
