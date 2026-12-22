// t164, axl: the frame-local accessor with its assertion (C00782), the hierarchy-flag setter and getter (C04899, C04900) and
// the stream information report (C04444). Every report goes through printf (C05648).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t164.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    int32_t print164(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        return Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // An assertion's `break` at `breakPc`: raised with pc there, then the code goes on.
    void assertionBreak164(uint32_t breakPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        if (ctx == nullptr || ::ga2::g_env.runtime == nullptr)
            return;
        const uint32_t pc = ctx->pc;
        ctx->pc = breakPc;
        ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
        ctx->pc = pc;
    }

    // lw a1, offset(a0) as printf receives it (sign-extended).
    uint64_t word164(uint32_t address)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(address)));
    }
}

// orig zettai 0x0012ce50, mugen-1 0x0012d6c8, mugen-2 0x0012d510, eigou-1 0x0012d828, eigou-2 0x0012d6c8; cluster C00782
// name from the assertion's function string (axl_clump.h line 0x216): frame + 0x30; a null frame (whole register) is reported
// and breaks, then the sum is returned all the same. Frame 0x10: s0 +0, ra +8.
uint32_t AxlFrameGetLocal(uint64_t pFrame)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    if (pFrame == 0u)
    {
        print164(kData_Str_AssertFmt_t164, kData_Str_AssertFile_t164, 0x216u, kData_Str_AssertFunc_t164, kData_Str_AssertExpr_t164);
        assertionBreak164(kAddr_AxlFrameGetLocal + 0x3cu);
    }
    return static_cast<uint32_t>(pFrame) + 0x30u;
}

// orig zettai 0x0023c820, mugen-1 0x002562a0, mugen-2 0x0023e2d0, eigou-1 0x00262fa0, eigou-2 0x00257310; cluster C04899
// name from the warning string: word 0 of the 0x50 byte record `index` (table +0x14, halfword count +8) gets `flag`; an index
// (whole register, unsigned) not below the count is reported. Frame 0x10: s0 +0, ra +8.
void AxlAnimSetHierarchyFlag(gptr<void> anim, uint64_t index, uint32_t flag)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    if (index < static_cast<uint64_t>(field<uint16_t>(anim, 0x8u)))
    {
        at<uint32_t>(field<uint32_t>(anim, 0x14u) + static_cast<uint32_t>(index) * 0x50u) = flag;
        return;
    }
    print164(kData_Str_WarnFmt_t164, kData_Str_SetHierName_t164);
    print164(kData_Str_RangeFmt_t164, index);
}

// orig zettai 0x0023c898, mugen-1 0x00256318, mugen-2 0x0023e348, eigou-1 0x00263018, eigou-2 0x00257388; cluster C04900
// name from the warning string: the word the setter C04899 writes; 0 after the report for an index out of range.
uint32_t AxlAnimGetHierarchyFlag(gptr<void> anim, uint64_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    if (index < static_cast<uint64_t>(field<uint16_t>(anim, 0x8u)))
        return at<uint32_t>(field<uint32_t>(anim, 0x14u) + static_cast<uint32_t>(index) * 0x50u);
    print164(kData_Str_WarnFmt_t164, kData_Str_GetHierName_t164);
    print164(kData_Str_RangeFmt_t164, index);
    return 0u;
}

// orig zettai 0x0021a6e0, mugen-1 0x00233f10, mugen-2 0x0021c190, eigou-1 0x00240c10, eigou-2 0x00234f80; cluster C04444
// descriptive name (multistream/axl_ms.c): prints the five words +0..+0x10 of a stream record (stream number, buffer size, SPU
// channel, SPU address, SPU buffer size), each read just before its line. Frame 0x10: s0 +0, ra +8.
void Axl_PrintStreamInfo_C04444(gptr<void> info)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    print164(kData_Str_StreamFmt_t164, word164(info.addr + 0x0u));
    print164(kData_Str_BufSizeFmt_t164, word164(info.addr + 0x4u));
    print164(kData_Str_SpuChFmt_t164, word164(info.addr + 0x8u));
    print164(kData_Str_SpuAddrFmt_t164, word164(info.addr + 0xcu));
    print164(kData_Str_SpuSizeFmt_t164, word164(info.addr + 0x10u));
}
GA2_END_DISC_NS
