// Axl image upload kick (N6, group A): the packets of a blit-state image are built and the GIF DMA chain is started.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x002453b0, mugen-1 0x0025efb0, mugen-2 0x00246e60, eigou-1 0x0026bcc8, eigou-2 0x00260020; cluster 5059
// Starts the DMA channel 2 (GIF) chain at `tag` (masked to 28 bits): TADR (0x1000a030) = tag & 0x0fffffff, QWC (0x1000a020)
// = 0, CHCR (0x1000a000) = 0x105 (start, chain mode, tag transfer). The stores are in that order. v0 is left at 0x105.
// UNVERIFIED: hardware stores, no unit test (the unit tests have no runtime); the lockstep harness logs and compares them.
int32_t Gs_StartGifChain(uint32_t tag)
{
    ::ga2::store<uint32_t>(0x1000a030u, tag & 0x0fffffffu);
    ::ga2::store<uint32_t>(0x1000a020u, 0u);
    ::ga2::store<uint32_t>(0x1000a000u, 0x105u);
    return 0x105;
}

// orig zettai 0x00244160, mugen-1 0x0025dd60, mugen-2 0x00245c10, eigou-1 0x0026aa68, eigou-2 0x0025edd0; cluster 5027
// Builds the image upload packets for the blit state's image (source address at +0x5c of the state block, +0x60 on
// eigou-1; the 16x16 tile counts at +8 and +0xc; stride 0x400, origin 0,0) into kData_UploadBuffer_7febc0 for the
// destination base `dbp`, then starts the GIF chain on that buffer when the word at +0x1a8 is 1 (Gs_StartGifChain, a tail
// call). The result is the tail call's v0 (0x105) or 1 (incidental). The unit test covers the path without the kick;
// UNVERIFIED: the kick path (+0x1a8 == 1).
int32_t Gs_UploadBlitImage(uint32_t dbp)
{
    const uint32_t state = kData_BlitState_2cfa28;
    const uint32_t buffer = kData_UploadBuffer_7febc0;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t src = at<uint32_t>(state + 0x60u);
#else
    const uint32_t src = at<uint32_t>(state + 0x5cu);
#endif
    const int32_t rows16 = at<int32_t>(state + 0x8u);
    const int32_t cols16 = at<int32_t>(state + 0xcu);
    Gs_EmitImageUploadPackets(buffer, dbp, src, 0x400, 0, 0, rows16, cols16);
    if (at<int32_t>(state + 0x1a8u) == 1)
        return Gs_StartGifChain(buffer);
    return 1;
}
GA2_END_DISC_NS
