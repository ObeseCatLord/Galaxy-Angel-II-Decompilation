// Wave t116, lib: fflush (C05619, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00265528, mugen-1 0x00281130, mugen-2 0x00266fd8, eigou-1 0x0028deb0, eigou-2 0x002821a0; cluster C05619
// fflush(fp). A zero `fp` (whole register) tail-calls Libc_fwalk(the default reent pointer *kData_Ptr_C05619, the address of this
// function itself) after the frame is popped. Otherwise: an unset reent word (+0x54) is set to the default reent pointer; when the
// reent's word +0x38 is zero Libc___sinit_C05624(reent) runs; then, when bit 3 of the halfword flags (+0xc, signed) is set and the
// buffer base (+0x10) is nonzero: the pending bytes (write cursor +0 minus base, 32 bits) are written through the stream's write
// function (+0x24, called with the cookie at +0x1c, the cursor, the count; ga2::call, the whole v0 is tested) after the cursor is
// reset to the base and the word +8 is set to the buffer size (+0x14) when (flags & 3) == 0, else 0; a write result <= 0 sets bit
// 6 (0x40) of the flags and returns -1, a short write advances and repeats. Returns 0, or 8 when the flags have bit 3 but the
// buffer base is zero (v0 still holds the masked flags). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t Libc_fflush(uint64_t fp)
{
    using ::ga2::field;
    using ::ga2::gptr;
    uint32_t reent;
    {
        ::ga2::GuestFrame frame(0x20u);
        ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(16))));
        ::ga2::store<uint64_t>(frame.addr() + 8u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(17))));
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(18))));
        ::ga2::store<uint64_t>(frame.addr() + 0x18u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(31))));
        if (fp == 0u)
            reent = field<uint32_t>(gptr<void>(kData_Ptr_C05619), 0);
        else
        {
            const gptr<void> stream(static_cast<uint32_t>(fp));
            reent = field<uint32_t>(stream, 0x54u);
            if (reent == 0u)
            {
                reent = field<uint32_t>(gptr<void>(kData_Ptr_C05619), 0);
                field<uint32_t>(stream, 0x54u) = reent;
            }
            if (field<uint32_t>(gptr<void>(reent), 0x38u) == 0u)
                Libc___sinit_C05624(gptr<void>(reent));
            const int32_t flags = field<int16_t>(stream, 0xcu);
            if ((flags & 8) == 0)
                return 0u;
            const uint32_t base = field<uint32_t>(stream, 0x10u); // s2
            if (base == 0u)
                return 8u; // v0 = flags & 8
            const uint32_t cursor = field<uint32_t>(stream, 0);
            field<uint32_t>(stream, 0) = base;
            int32_t pending = static_cast<int32_t>(cursor - base); // s0
            const uint32_t size = (flags & 3) == 0 ? field<uint32_t>(stream, 0x14u) : 0u;
            field<uint32_t>(stream, 8u) = size;
            if (pending <= 0)
                return 0u;
            uint32_t at = base;
            for (;;)
            {
                const uint32_t function = field<uint32_t>(stream, 0x24u);
                const int64_t written = ::ga2::call<int64_t(gptr<void>, uint32_t, int32_t)>(
                    function, gptr<void>(field<uint32_t>(stream, 0x1cu)), at, pending);
                pending = static_cast<int32_t>(static_cast<uint32_t>(pending) - static_cast<uint32_t>(written));
                if (written <= 0)
                {
                    field<uint16_t>(stream, 0xcu) = static_cast<uint16_t>(field<uint16_t>(stream, 0xcu) | 0x40u);
                    return ~uint64_t{0};
                }
                at += static_cast<uint32_t>(written);
                if (pending <= 0)
                    return 0u;
            }
        }
    }
    return Libc_fwalk(gptr<void>(reent), kAddr_Libc_fflush);
}

GA2_END_DISC_NS
