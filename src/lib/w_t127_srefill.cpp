// Wave t127, lib: __srefill (C05651, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t127.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    // Libc_FreeChunk (C05627) and Libc_SetupStreamBuffer_C05634 are older natives that read their arguments from the guest registers
    // a0 / a1 (their C++ parameters are unnamed or ignored): they are set the way the listing sets them before the call.
    void freeChunk(uint32_t reent, uint32_t payload)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[4], widen(reent));
        ::ga2::abi::setScalarReg(ctx->r[5], widen(payload));
        Libc_FreeChunk(::ga2::gptr<void>(reent), ::ga2::gptr<void>(payload));
    }
    void setupBuffer(uint64_t stream)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[4], stream);
        Libc_SetupStreamBuffer_C05634(::ga2::gptr<void>(static_cast<uint32_t>(stream)));
    }
}

// orig zettai 0x002680e0, mugen-1 0x00283ce8, mugen-2 0x00269b90, eigou-1 0x00290a68, eigou-2 0x00284d58; cluster C05651
// __srefill(fp) (SDK symbol database match; the C library's stream refill). The reent word (+0x54) is set to the default reent
// pointer (kData_Ptr_C05651_Impure_t127) when it is zero and Libc___sinit_C05624(reent) runs while the reent's word +0x38 is zero. The
// word +4 (count) is cleared; flag bit 5 (0x20, halfword +0xc) returns -1. Without bit 2: no bit 4 returns -1; bit 3 first flushes
// (Libc_fflush, a nonzero result returns -1; then +8 and +0x18 are cleared and bit 3 cleared in the re-read flags); the flags get
// bit 2. With bit 2 (an ungetc buffer): a nonzero word +0x30 is freed with Libc_FreeChunk(reent, it) unless it is the embedded
// buffer at +0x40, then cleared; the count (+4) becomes the word +0x3c and when that is nonzero the cursor (+0) becomes the word
// +0x38 and the result is 0. Then, without a buffer (+0x10 zero), Libc_SetupStreamBuffer_C05634(fp) runs; when flag bits 0..1 are
// set Libc_fwalk(reent, the callback C05650 of the program) runs; the cursor becomes the buffer; the stream's read function (+0x20;
// ga2::call with the cookie +0x1c, the buffer, the size +0x14, all sign-extended) gives the count (whole v0, stored as a word at +4):
// the flags lose bit 13; a positive count returns 0; a negative one sets bit 6 and clears the count; zero sets bit 5; both return -1.
// Libc_FreeChunk and Libc_SetupStreamBuffer_C05634 read a0 / a1 from the guest registers (set before the calls). Frame 0x10: s0 +0, ra +8.
int32_t Libc___srefill_C05651(uint64_t fp)
{
    using ::ga2::field;
    using ::ga2::gptr;
    // the callback fwalk visits (C05650, the lui / addiu pair of the listing)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallback = 0x270000u - 0x7f58u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCallback = 0x280000u + 0x3cb0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallback = 0x270000u - 0x64a8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x290000u + 0xa30u;
#else
    constexpr uint32_t kCallback = 0x280000u + 0x4d20u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
    const gptr<void> stream(static_cast<uint32_t>(fp));
    uint32_t reent = field<uint32_t>(stream, 0x54u);
    if (reent == 0u)
    {
        reent = ::ga2::at<uint32_t>(kData_Ptr_C05651_Impure_t127);
        field<uint32_t>(stream, 0x54u) = reent;
    }
    if (field<uint32_t>(gptr<void>(reent), 0x38u) == 0u)
        Libc___sinit_C05624(gptr<void>(reent));
    uint32_t flags = field<uint16_t>(stream, 0xcu);
    field<uint32_t>(stream, 4u) = 0u;
    if ((flags & 0x20u) != 0u)
        return -1;
    if ((flags & 4u) == 0u)
    {
        if ((flags & 0x10u) == 0u)
            return -1;
        if ((flags & 8u) != 0u)
        {
            if (Libc_fflush(fp) != 0u)
                return -1;
            flags = field<uint16_t>(stream, 0xcu) & 0xfff7u;
            field<uint32_t>(stream, 8u) = 0u;
            field<uint32_t>(stream, 0x18u) = 0u;
            field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(flags);
        }
        field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(flags | 4u);
    }
    else
    {
        const uint32_t extra = field<uint32_t>(stream, 0x30u);
        if (extra != 0u)
        {
            if (extra != stream.addr + 0x40u)
                freeChunk(field<uint32_t>(stream, 0x54u), extra);
            const uint32_t pending = field<uint32_t>(stream, 0x3cu);
            field<uint32_t>(stream, 0x30u) = 0u;
            field<uint32_t>(stream, 4u) = pending;
            if (pending != 0u)
            {
                field<uint32_t>(stream, 0u) = field<uint32_t>(stream, 0x38u);
                return 0;
            }
        }
    }
    if (field<uint32_t>(stream, 0x10u) == 0u)
        setupBuffer(fp);
    if ((field<uint16_t>(stream, 0xcu) & 3u) != 0u)
        (void)Libc_fwalk(gptr<void>(field<uint32_t>(stream, 0x54u)), kCallback);
    const uint32_t buffer = field<uint32_t>(stream, 0x10u);
    const uint32_t cookie = field<uint32_t>(stream, 0x1cu);
    const uint32_t reader = field<uint32_t>(stream, 0x20u);
    field<uint32_t>(stream, 0u) = buffer;
    const uint32_t size = field<uint32_t>(stream, 0x14u);
    const uint64_t count = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(reader, widen(cookie), widen(buffer), widen(size));
    flags = field<uint16_t>(stream, 0xcu) & 0xdfffu;
    field<uint32_t>(stream, 4u) = static_cast<uint32_t>(count);
    field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(flags);
    if (static_cast<int64_t>(count) > 0)
        return 0;
    if (count != 0u)
    {
        field<uint32_t>(stream, 4u) = 0u;
        field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(flags | 0x40u);
        return -1;
    }
    field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(flags | 0x20u);
    return -1;
}
GA2_END_DISC_NS
