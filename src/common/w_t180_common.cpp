// t180: small common-library routines: a font texture tail call, the release of the unflagged Cg nodes, the teardown of the
// scream pool and the GS store image packet.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t180.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The tag word C00943 passes to the packet: the code address of cluster C00938 on each disc.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kStoreImageCode180 = 0x00133fd8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStoreImageCode180 = 0x00134698u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStoreImageCode180 = 0x00134b90u;
#else
    constexpr uint32_t kStoreImageCode180 = 0x00134a30u;
#endif
}

// orig zettai 0x00112270, mugen-1 0x001122d8, mugen-2 0x001122f0, eigou-1 0x001122d8, eigou-2 0x001122d8; cluster C00285
// Tail call of Common_RefFontTexture_C00275 (its result is the result).
int32_t Common_RefFontTextureTail_C00285()
{
    return Common_RefFontTexture_C00275();
}

// orig zettai 0x0011fc38, mugen-1 0x0011fe50, mugen-2 0x0011fcb8, eigou-1 0x0011fe50, eigou-2 0x0011fe50; cluster C00550
// Releases (C00549) every node of the ring headed by `list` whose word +0x10 lacks bit 28, restarting from the head after
// each release; nodes with the bit are stepped over. Frame 0x30.
void Common_ReleaseUnflaggedCgNodes_C00550(gptr<void> list)
{
    ::ga2::GuestFrame frame(0x30u);
    uint32_t next = field<uint32_t>(list, 0x0);
    for (;;)
    {
        uint32_t node = next != list.addr ? next : 0u;
        if (node == 0u)
            return;
        while ((field<uint32_t>(gptr<void>(node), 0x10) & 0x10000000u) != 0u)
        {
            if (next != list.addr)
                next = at<uint32_t>(next);
            node = next != list.addr ? next : 0u;
            if (node == 0u)
                return;
        }
        Common_ReleaseCgNode_C00549(list, gptr<void>(node));
        next = field<uint32_t>(list, 0x0);
    }
}

// orig zettai 0x001328e8, mugen-1 0x00133280, mugen-2 0x00132fa8, eigou-1 0x001333e0, eigou-2 0x00133280; cluster C00918
// Tears down the fixed memory pool of the scream bank: reads two of its words (the results are unused), destroys it,
// releases the heap block it was given (when set) and clears the pointer. Frame 0x10.
void Common_DestroyScreamPool_C00918()
{
    ::ga2::GuestFrame frame(0x10u);
    const gptr<void> pool(kData_Pool_Scream_t180);
    (void)Axl_GetWord_0C(pool);
    (void)Axl_GetWord_08(pool);
    Axl_FixedMemPoolDestroy(pool);
    const uint32_t block = at<uint32_t>(kData_Word_ScreamPoolBlock_t180);
    if (block != 0u)
        (void)C00062(gptr<void>(block));
    at<uint32_t>(kData_Word_ScreamPoolBlock_t180) = 0u;
}

// orig zettai 0x001341d8, mugen-1 0x00134c30, mugen-2 0x00134898, eigou-1 0x00134d90, eigou-2 0x00134c30; cluster C00943
// Builds a GS store image packet (sceGsSetDefStoreImage, the seven halfwords) in its frame, writes the three words
// `first`, `second`, `third` behind it (+0x70, +0x74, +0x78; the last two come from the caller's stack) and appends the
// 0x80 bytes to the Axl packet with the code address of C00938 as the tag word. Frame 0xa0.
void Common_AddStoreImage_C00943(int16_t sbp, int16_t sbw, int16_t spsm, int16_t x, int16_t y, int16_t w, int16_t h,
                                 uint32_t first, uint32_t second, uint32_t third)
{
    ::ga2::GuestFrame frame(0xa0u);
    const gptr<void> packet(frame.addr());
    (void)sceGsSetDefStoreImage(packet, sbp, sbw, spsm, x, y, w, h);
    at<uint32_t>(frame.addr() + 0x70u) = first;
    at<uint32_t>(frame.addr() + 0x74u) = second;
    at<uint32_t>(frame.addr() + 0x78u) = third;
    Axl_AddDataPacket_C04599(kStoreImageCode180, gptr<const void>(frame.addr()), 0x80u, 0u);
}
GA2_END_DISC_NS
