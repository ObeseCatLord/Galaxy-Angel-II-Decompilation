// t225: the termination of the texture manager.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    bool poolFull225(uint32_t pool)
    {
        const uint32_t used = Axl_GetWord_0C(gptr<void>(pool));
        return used == Axl_GetWord_08(gptr<void>(pool));
    }
    void printTex225(uint32_t format, uint32_t a1)
    {
        (void)Libc_printf(gptr<const char>(format), static_cast<uint64_t>(a1), 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x0022b750, mugen-1 0x002451a8, mugen-2 0x0022d200, eigou-1 0x00251ea8, eigou-2 0x00246218; cluster C04679
// name: the string the assert print passes. When the three pools of the texture manager all have every block free:
// releases the whole block range, unlinks the textures of the list (clearing bit 4 of each one's object at +0xc),
// destroys the first two pools and, when bit 0 of the block's flags is set, frees its buffer through the heap function.
// Returns 1; with textures left it prints and returns 0. Frame 0x30.
int32_t AxlTexMgrTerm()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    if (!poolFull225(kData_Pool_TexA_t225) || !poolFull225(kData_Pool_TexB_t225) || !poolFull225(kData_Pool_TexC_t225))
    {
        printTex225(kData_Str_ErrorPrefix_t225, kData_Str_TexMgrTerm_t225);
        printTex225(kData_Str_TexLeft_t225, 0u);
        return 0;
    }
    // C04686 reads its two arguments from the registers.
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t pc = ctx->pc;
    ::ga2::abi::setScalarReg(ctx->r[4], 0u);
    ::ga2::abi::setScalarReg(ctx->r[5], ~uint64_t{0});
    ctx->pc = kAddr_Axl_ReleaseBlockRange;
    Axl_ReleaseBlockRange(0, -1);
    ctx->pc = pc;
    const uint32_t sentinel = kData_List_TexSentinel_t225;
    uint32_t node = at<uint32_t>(sentinel);
    while (node != sentinel)
    {
        const uint32_t object = at<uint32_t>(node + 0xcu);
        if (object != 0u)
            at<uint32_t>(object) &= 0xffffffefu;
        at<uint32_t>(node + 8u) = 0u;
        at<uint32_t>(node + 0xcu) = 0u;
        node = at<uint32_t>(node);
    }
    at<uint32_t>(sentinel + 8u) = 0u;
    Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_TexA_t225));
    Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_TexB_t225));
    const uint32_t block = kData_Obj_TexBlock_t225;
    if ((at<uint32_t>(block) & 1u) != 0u)
    {
        const uint32_t heap = block + 0x2020u;
        ::ga2::call<void(uint32_t, uint32_t, uint32_t, uint32_t)>(at<uint32_t>(heap + 8u), at<uint32_t>(heap),
                                                                  at<uint32_t>(block + 0x2014u), kData_Str_AxlTexFile_t225,
                                                                  0x84cu);
    }
    at<uint32_t>(block + 0x2028u) = 0u;
    at<uint32_t>(block + 0x2014u) = 0u;
    at<uint32_t>(block + 0x2020u) = 0u;
    at<uint32_t>(block + 0x2024u) = 0u;
    return 1;
}
GA2_END_DISC_NS
