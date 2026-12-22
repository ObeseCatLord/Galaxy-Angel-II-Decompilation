// t172: two packet routines of the Axl library (the packet state block is described in n6p_packet.cpp).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
}

// orig zettai 0x00224e88, mugen-1 0x0023e8e0, mugen-2 0x00226938, eigou-1 0x0024b5e0, eigou-2 0x0023f950; cluster C04605
// Ends a recorded packet (state bit 1 set, else 0 and nothing done): flips the buffer; when `writeTag` is nonzero and
// `mode` (both compared as whole registers) is 0x70000000 or 0x60000000, writes a quadword holding the DMA tag word `mode`
// at the buffer's start and puts the buffer base behind it (asserting that there was one). Then copies the saved packet
// block (+0x70) back over the live one (+0x60) and clears state bits 0 and 1. Result: the buffer word read before the copy.
gptr<void> Axl_EndPacketRecord_C04605(uint64_t writeTag, uint64_t mode)
{
    if ((at<uint32_t>(kBlk20) & 2u) == 0u)
        return gptr<void>(0u);
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    if (writeTag != 0u && (mode == 0x70000000u || mode == 0x60000000u))
    {
        ::ga2::store128(buffer, _mm_set_epi64x(0, static_cast<int64_t>(mode & 0xffffffffu)));
        if (at<uint32_t>(kBlk20 + 0x64u) == 0u)
            trap::assertionFailed({kData_Str_PacketAssertFormat_fp, kData_Str_PacketAssertFile_fp, 0x470u,
                                   kData_Str_PacketAssertFunction_fp, kData_Str_PacketAssertExpression_fp},
                                  kAddr_Axl_EndPacketRecord_C04605 + 0xa8u);
        at<uint32_t>(kBlk20 + 0x64u) = buffer + 0x10u;
    }
    const uint32_t state = at<uint32_t>(kBlk20);
    const uint32_t current = at<uint32_t>(kBlk20 + 0x64u);
    uint64_t saved[2];
    std::memcpy(saved, gptr<void>(kBlk20 + 0x70u).get(), 16u);
    std::memcpy(gptr<void>(kBlk20 + 0x60u).get(), saved, 16u);
    at<uint32_t>(kBlk20) = state & ~3u;
    return gptr<void>(current);
}

// orig zettai 0x00241a50, mugen-1 0x0025b650, mugen-2 0x00243500, eigou-1 0x00268350, eigou-2 0x0025c6c0; cluster C04976
// AxlPlgSkinBoneMatrixBegin (assert string of the program, plg_skin.c line 0x31a): `count` (a whole register) must be at
// most 0x40 (asserts and goes on otherwise). Flips the buffer, sets the skin cursor to it, writes one quadword there (DMA
// cnt tag of count * 4 quadwords and the VIF UNPACK code for them) and advances the cursor. Result: the cursor.
uint32_t AxlPlgSkinBoneMatrixBegin(uint64_t count)
{
    if (!(count < 0x41u))
        trap::assertionFailed({kData_Str_SkinAssertFormat_t172, kData_Str_SkinAssertFile_t172, 0x31au,
                               kData_Str_SkinAssertFunction_t172, kData_Str_SkinAssertExpression_t172},
                              kAddr_AxlPlgSkinBoneMatrixBegin + 0x44u);
    const uint32_t n = static_cast<uint32_t>(count);
    const uint32_t quad[4] = {(n << 2) | 0x10000000u, 0u, 0x10000000u, (n << 18) | 0x6c000020u};
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    at<uint32_t>(kData_Word_2cf93c_t172) = buffer;
    std::memcpy(gptr<void>(buffer).get(), quad, 16u);
    const uint32_t next = at<uint32_t>(kData_Word_2cf93c_t172) + 0x10u;
    at<uint32_t>(kData_Word_2cf93c_t172) = next;
    return next;
}
GA2_END_DISC_NS
