// Wave t139, lib: fseek (C05629, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t139.h"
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

// orig zettai 0x00265e50, mugen-1 0x00281a58, mugen-2 0x00267900, eigou-1 0x0028e7d8, eigou-2 0x00282ac8; cluster C05629
// fseek(fp, offset, whence) (SDK symbol database match; the C library's stream seek; the program's longs are 64 bit). Stream fields as
// in C05651 plus +0x28 the seek function, +0x4c the block size, +0x50 the file offset, +0x30 / +0x3c / +0x38 the ungetc buffer. The
// reent word (+0x54) defaults to the impure pointer and Libc___sinit_C05624 runs while the reent's word +0x38 is zero; a stream with
// both bits 3 and 8 of the flags is flushed first; no seek function (+0x28): the reent's errno word +0 = 0x1d, result -1. Whence 1
// flushes and takes the file position (the seek function with (cookie, 0, 1) unless flag bit 12, then the offset +0x50) minus the read
// count / ungetc count (bit 2) or plus the unwritten bytes (bit 3), added to the offset; whence 0 and 2 take it as it is; any other
// whence: errno 0x16, -1. A stream without a buffer gets one (Libc_SetupStreamBuffer_C05634); flag bits 1, 3, 4 and 11 go to the
// flush-and-seek path at the end; a stream that is not marked as a file (bit 10) gets bit 11 (no seeking in the buffer) unless the
// seek function is the program's read function (kReadFn) of a regular file (fstat through Sce_StoreWord4_ConditionalClear_C05630 with
// the 0x48 byte record at the frame's base: st_mode at +4 masked with 0xf000 == 0x8000 gives bit 10 and the block size 0x400), and
// whence 2 adds the file size (the doubleword at frame + 0x10, which the record fill does not write). A target inside the buffer moves
// the cursor and count (the ungetc buffer is released and the flag bit 5 is cleared); otherwise the seek function is called with the
// target rounded down to the block size, the count is cleared, and the buffer is refilled (Libc___srefill_C05651) up to the target.
// The flush-and-seek path flushes, calls the seek function with (cookie, offset, whence), releases the ungetc buffer, resets the
// cursor to the buffer base. Result 0 or -1. Libc_FreeChunk and Libc_SetupStreamBuffer_C05634 read a0 / a1 from the guest registers
// (set before the calls). Frame 0xc0: the fstat record at +0, s0 .. s7 at +0x70 .. +0xa8, ra +0xb0.
// UNVERIFIED: the fstat result is always 0 with st_mode 0x2000 (Sce_StoreWord4_2000_Clear48), so the regular-file branch and the fstat
// failure branches cannot be reached by a test.
int32_t Libc_fseek_C05629(uint64_t fp, int64_t offset, int64_t whence)
{
    using ::ga2::field;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kReadFn = 0x270000u - 0x76B0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kReadFn = 0x280000u + 0x4558u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kReadFn = 0x270000u - 0x5C00u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kReadFn = 0x290000u + 0x12D8u;
#else
    constexpr uint32_t kReadFn = 0x280000u + 0x55C8u;
#endif
    using Seek = uint64_t(uint64_t, uint64_t, uint64_t);
    ::ga2::GuestFrame frame(0xC0u);
    ::ga2::store<uint64_t>(frame.addr() + 0x70u, gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x78u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x80u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x88u, gpr(19u));
    ::ga2::store<uint64_t>(frame.addr() + 0x90u, gpr(20u));
    ::ga2::store<uint64_t>(frame.addr() + 0x98u, gpr(21u));
    ::ga2::store<uint64_t>(frame.addr() + 0xA0u, gpr(22u));
    ::ga2::store<uint64_t>(frame.addr() + 0xA8u, gpr(23u));
    ::ga2::store<uint64_t>(frame.addr() + 0xB0u, gpr(31u));
    const gptr<void> stream(static_cast<uint32_t>(fp));
    const gptr<void> record(frame.addr());
    int64_t s4 = whence;
    int64_t s6 = offset;

    uint32_t reent = field<uint32_t>(stream, 0x54u);
    if (reent == 0u)
    {
        reent = ::ga2::at<uint32_t>(kData_Ptr_C05629_Impure_t139);
        field<uint32_t>(stream, 0x54u) = reent;
    }
    if (field<uint32_t>(gptr<void>(reent), 0x38u) == 0u)
    {
        Libc___sinit_C05624(gptr<void>(reent));
        reent = field<uint32_t>(stream, 0x54u);
    }
    if ((field<uint32_t>(stream, 0xCu) & 0x108u) == 0x108u)
        (void)Libc_fflush(fp);
    const uint32_t seekFn = field<uint32_t>(stream, 0x28u);
    if (seekFn == 0u)
    {
        field<uint32_t>(gptr<void>(reent), 0u) = 0x1Du;
        return -1;
    }

    // the flush-and-seek path (listing 266260)
    const auto slow = [&]() -> int32_t {
        if (Libc_fflush(fp) != 0u)
            return -1;
        const uint32_t cookie = field<uint32_t>(stream, 0x1Cu);
        const uint64_t result = ::ga2::call<Seek>(seekFn, widen(cookie), static_cast<uint64_t>(s6), static_cast<uint64_t>(s4));
        if (result == 0xFFFFFFFFFFFFFFFFull)
            return -1;
        const uint32_t ungetc = field<uint32_t>(stream, 0x30u);
        if (ungetc != 0u)
        {
            if (ungetc != stream.addr + 0x40u)
                freeChunk(field<uint32_t>(stream, 0x54u), ungetc);
            field<uint32_t>(stream, 0x30u) = 0u;
        }
        const uint32_t flags = field<uint16_t>(stream, 0xCu);
        const uint32_t base = field<uint32_t>(stream, 0x10u);
        field<uint32_t>(stream, 4u) = 0u;
        field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags & 0xFFDFu);
        field<uint32_t>(stream, 0u) = base;
        return 0;
    };

    bool fromCurrent; // s7
    int64_t s2 = 0;
    if (s4 == 1)
    {
        (void)Libc_fflush(fp);
        uint32_t flags = field<uint16_t>(stream, 0xCu);
        if ((flags & 0x1000u) == 0u)
        {
            const uint32_t cookie = field<uint32_t>(stream, 0x1Cu);
            s2 = static_cast<int64_t>(::ga2::call<Seek>(seekFn, widen(cookie), 0u, 1u));
            if (s2 == -1)
                return -1;
            flags = field<uint16_t>(stream, 0xCu);
        }
        else
            s2 = static_cast<int64_t>(widen(field<uint32_t>(stream, 0x50u)));
        if ((flags & 4u) != 0u)
        {
            const uint32_t count = field<uint32_t>(stream, 4u);
            const uint32_t ungetc = field<uint32_t>(stream, 0x30u);
            s2 -= static_cast<int64_t>(widen(count));
            if (ungetc != 0u)
                s2 -= static_cast<int64_t>(widen(field<uint32_t>(stream, 0x3Cu)));
        }
        else if ((flags & 8u) != 0u)
        {
            const uint32_t cursor = field<uint32_t>(stream, 0u);
            if (cursor != 0u)
                s2 += static_cast<int64_t>(widen(cursor - field<uint32_t>(stream, 0x10u)));
        }
        s6 += s2;
        s4 = 0;
        fromCurrent = true;
    }
    else if (s4 == 0 || s4 == 2)
        fromCurrent = false;
    else
    {
        field<uint32_t>(gptr<void>(reent), 0u) = 0x16u;
        return -1;
    }

    if (field<uint32_t>(stream, 0x10u) == 0u)
        setupBuffer(fp);
    uint32_t flags = field<uint16_t>(stream, 0xCu);
    if ((flags & 0x81Au) != 0u)
        return slow();
    if ((flags & 0x400u) == 0u)
    {
        if (seekFn != kReadFn)
        {
            field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags | 0x800u);
            return slow();
        }
        const int32_t fd = static_cast<int16_t>(field<uint16_t>(stream, 0xEu));
        if (fd < 0)
        {
            field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags | 0x800u);
            return slow();
        }
        // UNVERIFIED: the fstat record is filled by Sce_StoreWord4_2000_Clear48 (result 0, st_mode 0x2000) only
        if (Sce_StoreWord4_ConditionalClear_C05630(gptr<void>(reent), gptr<void>(static_cast<uint32_t>(fd)), record) != 0)
        {
            flags = field<uint16_t>(stream, 0xCu);
            field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags | 0x800u);
            return slow();
        }
        if ((field<uint32_t>(record, 4u) & 0xF000u) != 0x8000u)
        {
            flags = field<uint16_t>(stream, 0xCu);
            field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags | 0x800u);
            return slow();
        }
        flags = field<uint16_t>(stream, 0xCu);
        field<uint32_t>(stream, 0x4Cu) = 0x400u;
        field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags | 0x400u);
    }
    int64_t s3 = s6;
    if (s4 != 0)
    {
        const int32_t fd = static_cast<int16_t>(field<uint16_t>(stream, 0xEu));
        if (Sce_StoreWord4_ConditionalClear_C05630(gptr<void>(reent), gptr<void>(static_cast<uint32_t>(fd)), record) != 0)
            return slow();
        s3 = static_cast<int64_t>(::ga2::at<uint64_t>(frame.addr() + 0x10u)) + s6;
    }
    flags = field<uint16_t>(stream, 0xCu); // a2
    uint32_t ungetc; // a1
    if (!fromCurrent)
    {
        if ((flags & 0x1000u) == 0u)
        {
            const uint32_t cookie = field<uint32_t>(stream, 0x1Cu);
            s2 = static_cast<int64_t>(::ga2::call<Seek>(seekFn, widen(cookie), 0u, 1u));
            if (s2 == -1)
                return slow();
            flags = field<uint16_t>(stream, 0xCu);
        }
        else
            s2 = static_cast<int64_t>(widen(field<uint32_t>(stream, 0x50u)));
        const uint32_t count = field<uint32_t>(stream, 4u);
        ungetc = field<uint32_t>(stream, 0x30u);
        s2 -= static_cast<int64_t>(widen(count));
        if (ungetc != 0u)
            s2 -= static_cast<int64_t>(widen(field<uint32_t>(stream, 0x3Cu)));
    }
    else
        ungetc = field<uint32_t>(stream, 0x30u);
    int32_t s1; // the buffer's count
    uint32_t base; // a3
    if (ungetc != 0u)
    {
        const uint32_t end = field<uint32_t>(stream, 0x38u);
        base = field<uint32_t>(stream, 0x10u);
        const uint32_t count = field<uint32_t>(stream, 4u);
        s1 = static_cast<int32_t>(end - base);
        const uint32_t extra = field<uint32_t>(stream, 0x3Cu);
        const uint64_t low = static_cast<uint32_t>(s1);
        s2 += static_cast<int64_t>(widen(count));
        s1 = static_cast<int32_t>(static_cast<uint32_t>(s1) + extra);
        s2 -= static_cast<int64_t>(low);
    }
    else
    {
        const uint32_t cursor = field<uint32_t>(stream, 0u);
        base = field<uint32_t>(stream, 0x10u);
        const uint32_t count = field<uint32_t>(stream, 4u);
        s1 = static_cast<int32_t>(cursor - base);
        const uint64_t low = static_cast<uint32_t>(s1);
        s1 = static_cast<int32_t>(static_cast<uint32_t>(s1) + count);
        s2 -= static_cast<int64_t>(low);
    }
    const uint32_t blockSize = field<uint32_t>(stream, 0x4Cu); // v0 of the delay slot loads before the branches
    if ((flags & 0x2000u) == 0u && !(s3 < s2) && s3 < s2 + static_cast<int64_t>(static_cast<uint32_t>(s1)))
    {
        // the target is inside the buffer
        const int32_t delta = static_cast<int32_t>(static_cast<uint64_t>(s3 - s2));
        const uint32_t remaining = static_cast<uint32_t>(s1) - static_cast<uint32_t>(delta);
        field<uint32_t>(stream, 0u) = base + static_cast<uint32_t>(delta);
        field<uint32_t>(stream, 4u) = remaining;
        if (ungetc != 0u)
        {
            if (ungetc != stream.addr + 0x40u)
            {
                freeChunk(field<uint32_t>(stream, 0x54u), ungetc);
                flags = field<uint16_t>(stream, 0xCu);
            }
            field<uint32_t>(stream, 0x30u) = 0u;
        }
        field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags & 0xFFDFu);
        return 0;
    }
    // the target is outside: the seek function takes it rounded down to the block size
    s2 = static_cast<int64_t>(widen(0u - blockSize)) & s3;
    {
        const uint32_t cookie = field<uint32_t>(stream, 0x1Cu);
        const uint64_t result = ::ga2::call<Seek>(seekFn, widen(cookie), static_cast<uint64_t>(s2), 0u);
        if (result == 0xFFFFFFFFFFFFFFFFull)
            return slow();
    }
    ungetc = field<uint32_t>(stream, 0x30u);
    field<uint32_t>(stream, 4u) = 0u;
    if (ungetc != 0u)
    {
        if (ungetc != stream.addr + 0x40u)
            freeChunk(field<uint32_t>(stream, 0x54u), ungetc);
        field<uint32_t>(stream, 0x30u) = 0u;
    }
    flags = field<uint16_t>(stream, 0xCu);
    s1 = static_cast<int32_t>(static_cast<uint64_t>(s3 - s2));
    field<uint16_t>(stream, 0xCu) = static_cast<uint16_t>(flags & 0xFFDFu);
    if (s1 == 0)
        return 0;
    if (Libc___srefill_C05651(fp) != 0)
        return slow();
    const uint32_t have = field<uint32_t>(stream, 4u);
    if (static_cast<uint64_t>(widen(have)) < static_cast<uint64_t>(static_cast<int64_t>(s1)))
        return slow();
    field<uint32_t>(stream, 4u) = have - static_cast<uint32_t>(s1);
    field<uint32_t>(stream, 0u) = field<uint32_t>(stream, 0u) + static_cast<uint32_t>(s1);
    return 0;
}
GA2_END_DISC_NS
