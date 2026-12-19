// t125, lib: fclose (C05618, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "../common/w_t115_vcall.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // Libc_FreeChunk (C05627) is an older native that reads its arguments from the guest registers a0 / a1 (its C++ parameters
    // are unnamed): they are set the way the listing sets them before the call.
    void freeChunk(uint32_t reent, uint32_t payload)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(reent))));
        ::ga2::abi::setScalarReg(ctx->r[5], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(payload))));
        Libc_FreeChunk(::ga2::gptr<void>(reent), ::ga2::gptr<void>(payload));
    }
}

// orig zettai 0x00265428, mugen-1 0x00281030, mugen-2 0x00266ed8, eigou-1 0x0028ddb0, eigou-2 0x002820a0; cluster C05618
// fclose(fp). fp == 0 (whole register) or a stream whose flag halfword (+0xc, signed) is zero returns 0. Otherwise: an unset
// reent word (+0x54) is set to the default reent pointer (kData_Ptr_Reent_2d20a0_t125); when the reent's word +0x38 is zero
// Libc___sinit_C05624(reent) runs; when flag bit 3 is set the result is Libc_fflush(fp), else 0; the stream's close function (+0x2c,
// when set; ga2::call with the cookie word +0x1c, the whole v0 tested as signed) makes the result -1 (whole register) when
// negative; with flag bit 7 the buffer (+0x10) is freed by Libc_FreeChunk(reent, buffer); the word +0x30 is freed when it is
// set and not the embedded buffer at +0x40, then cleared; the word +0x44 is freed and cleared when set; the flags are cleared.
// Returns the result. Frame 0x20: s0 at 0, s1 at 8, ra at 0x10.
uint64_t Libc_fclose(uint64_t fp)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
    if (fp == 0u)
        return 0u;
    const gptr<void> stream(static_cast<uint32_t>(fp));
    uint32_t reent = field<uint32_t>(stream, 0x54u);
    if (reent == 0u)
    {
        reent = ::ga2::at<uint32_t>(kData_Ptr_Reent_2d20a0_t125);
        field<uint32_t>(stream, 0x54u) = reent;
    }
    if (field<uint32_t>(gptr<void>(reent), 0x38u) == 0u)
        Libc___sinit_C05624(gptr<void>(reent));
    if (field<int16_t>(stream, 0xcu) == 0)
        return 0u;
    uint64_t result = 0u; // s1
    if ((field<uint16_t>(stream, 0xcu) & 8u) != 0u)
        result = Libc_fflush(fp);
    const uint32_t closeFunction = field<uint32_t>(stream, 0x2cu);
    if (closeFunction != 0u)
    {
        const int64_t closed = ::ga2::call<int64_t(int32_t)>(closeFunction, field<int32_t>(stream, 0x1cu));
        if (closed < 0)
            result = static_cast<uint64_t>(-1);
    }
    if ((field<uint16_t>(stream, 0xcu) & 0x80u) != 0u)
        freeChunk(field<uint32_t>(stream, 0x54u), field<uint32_t>(stream, 0x10u));
    const uint32_t extra = field<uint32_t>(stream, 0x30u);
    if (extra != 0u && extra != stream.addr + 0x40u)
        freeChunk(field<uint32_t>(stream, 0x54u), extra);
    field<uint32_t>(stream, 0x30u) = 0u;
    const uint32_t second = field<uint32_t>(stream, 0x44u);
    if (second != 0u)
    {
        freeChunk(field<uint32_t>(stream, 0x54u), second);
        field<uint32_t>(stream, 0x44u) = 0u;
    }
    field<uint16_t>(stream, 0xcu) = 0u;
    return result;
}
GA2_END_DISC_NS
