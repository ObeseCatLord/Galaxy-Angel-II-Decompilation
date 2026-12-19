// Wave t126, lib: newlib __sfvwrite, the scatter write of a stream (C05699).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

namespace
{
    uint64_t reg(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(n))); }
    // lw / addu / subu results as the registers hold them: the 32-bit value sign-extended
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t address) { return ::ga2::at<uint32_t>(address); }
    void put(uint32_t address, uint32_t value) { ::ga2::at<uint32_t>(address) = value; }
}

// orig zettai 0x26daf0, mugen-1 0x2896f8, mugen-2 0x26f5a0, eigou-1 0x296478, eigou-2 0x28a768; cluster C05699
// SDK symbol database match: __sfvwrite (newlib; the stream fields are the FILE of the program's C library: +0 write cursor, +8
// bytes left, +0xc flags, +0x10 / +0x14 buffer base / size, +0x1c cookie, +0x24 write function). `uio` holds the iovec array
// pointer (+0) and the byte count left (+8; 0 = nothing to do, result 0); the 8 byte iovecs are {base, length}. When the
// stream is not writable or has no buffer (flags & 8, base +0x10) Libc_SetupStreamWrite_C05694 prepares it (a nonzero result
// returns -1 at once; that native takes its argument from the register a0). Then three modes by the flags: unbuffered (bit 1:
// the write function gets at most 0x400 bytes at a time), line buffered (bit 0: the text up to and including the next '\n',
// found with Libc_memchr, is gathered; a full line is flushed with Libc_fflush) and buffered (bit 9, 0x200, string stream: copy
// as much as fits; otherwise copy into the buffer, flush a full buffer, or write the buffer size directly). A write result <= 0
// or a flush that fails sets bit 6 (0x40) of the flags and returns -1. The count left is kept in uio +8 after every step.
// Frame 0x50: s0 .. s7 at +0 .. +0x38, ra +0x40.
int32_t Libc___sfvwrite_C05699(uint64_t fp, ::ga2::gptr<void> uio)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, reg(31u));
    const uint32_t f = static_cast<uint32_t>(fp);   // s1
    const uint32_t u = uio.addr;                     // s6
    uint32_t s2 = word(u + 8u);                      // bytes left in the current iovec (starts as the total, then reset to 0 below)
    if (s2 == 0u)
        return 0;
    const auto flags = [&] { return static_cast<uint32_t>(::ga2::at<uint16_t>(f + 0xcu)); };
    uint32_t v1 = flags();
    if ((v1 & 8u) == 0u || word(f + 0x10u) == 0u)
    {
        // jal 0x...: Libc_SetupStreamWrite_C05694(fp), whose argument is the register a0 and whose return address is entry + 0x60
        auto *ctx = ::ga2::g_env.ctx;
        const __m128i savedRa = ctx->r[31];
        ::ga2::abi::setScalarReg(ctx->r[4], fp);
        ::ga2::abi::setScalarReg(ctx->r[31], static_cast<uint64_t>(kAddr_Libc___sfvwrite_C05699) + 0x60u);
        const int32_t setup = Libc_SetupStreamWrite_C05694(gptr<void>(f));
        ::ga2::g_env.ctx->r[31] = savedRa;
        if (setup != 0)
            return -1;
        v1 = flags();
    }
    uint32_t s4 = word(u);          // iovec cursor
    uint32_t s3 = 0u;               // data cursor of the current iovec
    uint32_t s5 = 0u, s7 = 0u;
    s2 = 0u;
    uint32_t s0 = 0u;
    const auto fetch = [&] {
        do
        {
            s2 = word(s4 + 4u);
            s3 = word(s4);
            s4 += 8u;
        } while (s2 == 0u);
    };
    const auto writeFn = [&](uint32_t length) {
        return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(word(f + 0x24u), widen(word(f + 0x1cu)), widen(s3), widen(length));
    };
    const auto fail = [&]() -> int32_t {
        // the branch delay slot reloaded the flags
        const uint32_t current = flags();
        ::ga2::at<uint16_t>(f + 0xcu) = static_cast<uint16_t>(current | 0x40u);
        return -1;
    };
    // the common step after s0 bytes were taken from the current iovec; false when the count left became 0
    const auto consume = [&]() {
        uint32_t left = word(u + 8u);
        s3 += s0;
        s2 -= s0;
        left -= s0;
        put(u + 8u, left);
        return left != 0u;
    };

    if ((v1 & 2u) != 0u)
    {
        // unbuffered
        for (;;)
        {
            if (s2 == 0u)
                fetch();
            const uint32_t length = s2 < 0x401u ? s2 : 0x400u;
            const uint64_t result = writeFn(length);
            s0 = static_cast<uint32_t>(result);
            if (static_cast<int64_t>(result) <= 0)
                return fail();
            if (!consume())
                return 0;
        }
    }
    if ((v1 & 1u) == 0u)
    {
        // buffered (and string streams)
        for (;;)
        {
            v1 = flags();
            if (s2 == 0u)
                fetch();
            s0 = word(f + 8u);
            if ((v1 & 0x200u) != 0u)
            {
                const uint32_t cursor = word(f);
                if (s2 < s0)
                    s0 = s2;
                (void)Libc_memmove(gptr<void>(cursor), gptr<const void>(s3), s0);
                const uint32_t left = word(f + 8u) - s0;
                const uint32_t advanced = word(f) + s0;
                s0 = s2;
                put(f + 8u, left);
                put(f, advanced);
            }
            else
            {
                const uint32_t cursor = word(f); // a0
                if (word(f + 0x10u) < cursor && s0 < s2)
                {
                    {
                        // fill the buffer and flush it
                        (void)Libc_memmove(gptr<void>(cursor), gptr<const void>(s3), s0);
                        const uint32_t advanced = word(f) + s0;
                        put(f, advanced);
                        if (Libc_fflush(fp) != 0u)
                            return fail();
                        if (!consume())
                            return 0;
                        continue;
                    }
                }
                s0 = word(f + 0x14u); // the buffer size (the delay slot of the two beql branches)
                if (s2 < s0)
                {
                    // fill and done
                    s0 = s2;
                    (void)Libc_memmove(gptr<void>(cursor), gptr<const void>(s3), s0);
                    const uint32_t left = word(f + 8u) - s0;
                    const uint32_t advanced = word(f) + s0;
                    put(f + 8u, left);
                    put(f, advanced);
                }
                else
                {
                    // write directly: the buffer size
                    const uint64_t result = writeFn(s0);
                    s0 = static_cast<uint32_t>(result);
                    if (!(static_cast<int64_t>(result) > 0))
                        return fail();
                }
            }
            if (!consume())
                return 0;
        }
    }
    // line buffered
    s7 = 0u;
    for (;;)
    {
        if (s2 == 0u)
        {
            s7 = 0u;
            fetch();
        }
        if (s7 == 0u)
        {
            const ::ga2::gptr<void> newline = Libc_memchr(gptr<const void>(s3), 0xa, s2);
            if (newline.addr == 0u)
                s5 = s2 + 1u;
            else
                s5 = (newline.addr - s3) + 1u;
            s7 = 1u;
        }
        const uint32_t t0 = word(f);
        const uint32_t a1 = s2 < s5 ? s2 : s5;
        const uint32_t w = word(f + 8u);
        const uint32_t size = word(f + 0x14u);
        const uint32_t base = word(f + 0x10u);
        s0 = w + size;
        bool afterCopy = false;
        if (base < t0)
        {
            if (static_cast<int32_t>(s0) < static_cast<int32_t>(a1))
            {
                // the buffer plus the room is too small for the piece: copy what fits the buffer, flush
                (void)Libc_memmove(gptr<void>(t0), gptr<const void>(s3), s0);
                put(f, word(f) + s0);
                const uint64_t flushed = Libc_fflush(fp);
                s5 -= s0;
                if (flushed != 0u)
                    return fail();
                afterCopy = true;
            }
        }
        if (!afterCopy)
        {
            s0 = size;
            if (static_cast<int32_t>(a1) < static_cast<int32_t>(s0))
            {
                s0 = a1;
                (void)Libc_memmove(gptr<void>(t0), gptr<const void>(s3), s0);
                const uint32_t left = word(f + 8u) - s0;
                const uint32_t advanced = word(f) + s0;
                put(f + 8u, left);
                put(f, advanced);
                s5 -= s0;
            }
            else
            {
                const uint64_t result = writeFn(s0);
                s0 = static_cast<uint32_t>(result);
                s5 -= s0;
                if (!(static_cast<int64_t>(result) > 0))
                    return fail();
            }
        }
        if (s5 == 0u)
        {
            if (Libc_fflush(fp) != 0u)
                return fail();
            s7 = 0u;
        }
        if (!consume())
            return 0;
    }
}

GA2_END_DISC_NS
