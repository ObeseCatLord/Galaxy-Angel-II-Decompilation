// AXO frame and material counts (names from axl_axo.c assertion strings).
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t245.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x23cbc0, mugen-1 0x256640, mugen-2 0x23e670, eigou-1 0x263340, eigou-2 0x2576b0; cluster C04911
// AxlAxoGetFrameNum: count of the MARF chunk, or zero without the chunk.
uint32_t AxlAxoGetFrameNum(uint64_t axo)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if (axo == 0u)
        trap::assertionFailed({kData_Str_AxoAssertFormat_fp, kData_Str_AxoAssertFile_fp, 0x5eu,
                               kData_Str_AxoGetFrameNum_t245, kData_Str_AxoModelExpression_fp},
                              kAddr_AxlAxoGetFrameNum + 0x3cu);
    const gptr<void> chunk = Axl_FindChunk(gptr<void>(static_cast<uint32_t>(axo)), 0x4d415246u);
    return chunk.addr != 0u ? field<uint32_t>(chunk, 8) : 0u;
}

// orig zettai 0x23cdf0, mugen-1 0x256870, mugen-2 0x23e8a0, eigou-1 0x263570, eigou-2 0x2578e0; cluster C04913
// AxlAxoGetMaterialNum: count of the MTRL chunk, or zero without the chunk.
uint32_t AxlAxoGetMaterialNum(uint64_t axo)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if (axo == 0u)
        trap::assertionFailed({kData_Str_AxoAssertFormat_fp, kData_Str_AxoAssertFile_fp, 0xd4u,
                               kData_Str_AxoGetMaterialNum_t245, kData_Str_AxoModelExpression_fp},
                              kAddr_AxlAxoGetMaterialNum + 0x3cu);
    const gptr<void> chunk = Axl_FindChunk(gptr<void>(static_cast<uint32_t>(axo)), 0x4c52544du);
    return chunk.addr != 0u ? field<uint32_t>(chunk, 8) : 0u;
}
GA2_END_DISC_NS
