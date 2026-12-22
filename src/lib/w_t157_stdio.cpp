// Wave t157, lib: the acosf wrapper and the two string-stream front ends of vfprintf (sprintf, vsnprintf). Both build a FILE
// in their frame: cursor +0, room +8, flags +0xc (0x208: string, write), buffer +0x10, size +0x14, reent +0x54.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t151.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x25d848, mugen-1 0x2776a8, mugen-2 0x25f2f8, eigou-1 0x284428, eigou-2 0x278718; cluster C05483
// descriptive name: tail jump to __ieee754_acosf.
float Libc_acosf_C05483(float x)
{
    return Libc_ieee754_acosf_C05488(x);
}

// orig zettai 0x2687d8, mugen-1 0x2843e0, mugen-2 0x26a288, eigou-1 0x291160, eigou-2 0x285450; cluster C05663
// descriptive name (newlib sprintf): a2..t3 and f12..f19 are spilled into the 0xc0 byte frame (va_list +0x90, floats +0x70),
// the output goes to buffer through vfprintf and the terminator is stored at the cursor.
int32_t Libc_sprintf_C05663(::ga2::gptr<char> buffer, ::ga2::gptr<const char> format, uint64_t a2, uint64_t a3, uint64_t a4,
                            uint64_t a5, uint64_t a6, uint64_t a7, float f12, float f13, float f14, float f15, float f16,
                            float f17, float f18, float f19)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0xc0u);
    const uint32_t sp = frame.addr();
    const uint32_t reent = ::ga2::load<uint32_t>(kData_Ptr_Reent_t151);
    w114::save(frame, 0x60, w114::kRa);
    const uint64_t words[]{a2, a3, a4, a5, a6, a7};
    for (uint32_t i = 0; i < 6u; ++i)
        ::ga2::store<uint64_t>(sp + 0x90u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x70u + 4u * i, floats[i]);
    ::ga2::store<uint32_t>(sp + 0x14u, 0x7fffffffu);
    ::ga2::store<uint32_t>(sp + 0x08u, 0x7fffffffu);
    ::ga2::store<uint16_t>(sp + 0x0cu, 0x208u);
    ::ga2::store<uint32_t>(sp + 0x10u, buffer.addr);
    ::ga2::store<uint32_t>(sp + 0x54u, reent);
    ::ga2::store<uint32_t>(sp, buffer.addr);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, gptr<void>(sp + 0x90u));
    ::ga2::store<uint8_t>(::ga2::load<uint32_t>(sp), 0u);
    return result;
}

// orig zettai 0x26c250, mugen-1 0x287e58, mugen-2 0x26dd00, eigou-1 0x294bd8, eigou-2 0x288ec8; cluster C05689
// SDK symbol database match: vsnprintf. size is tested as a whole register; a zero size gives no room and no terminator.
int32_t Libc_vsnprintf(::ga2::gptr<char> buffer, uint64_t size, ::ga2::gptr<const char> format, ::ga2::gptr<void> args)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x60, w114::kS0);
    const uint32_t reent = ::ga2::load<uint32_t>(kData_Ptr_Reent_t151);
    const uint32_t room = size == 0u ? 0u : static_cast<uint32_t>(size) - 1u;
    w114::save(frame, 0x68, w114::kRa);
    ::ga2::store<uint16_t>(sp + 0x0cu, 0x208u);
    ::ga2::store<uint32_t>(sp + 0x10u, buffer.addr);
    ::ga2::store<uint32_t>(sp + 0x14u, room);
    ::ga2::store<uint32_t>(sp + 0x54u, reent);
    ::ga2::store<uint32_t>(sp, buffer.addr);
    ::ga2::store<uint32_t>(sp + 0x08u, room);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, args);
    const uint32_t cursor = ::ga2::load<uint32_t>(sp);
    if (size != 0u)
        ::ga2::store<uint8_t>(cursor, 0u);
    return result;
}
GA2_END_DISC_NS
