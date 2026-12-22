// Wave t159, lib: snprintf (C05661) over vfprintf and a string stream built in the frame.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x2686b0, mugen-1 0x2842b8, mugen-2 0x26a160, eigou-1 0x291038, eigou-2 0x285328; cluster C05661
// SDK symbol database match: snprintf. The variadic registers a3..t3 and f12..f19 are spilled (va_list +0x98, floats +0x78);
// the FILE at sp has flags 0x208, cursor and buffer = dest, room = size - 1 (0 for size 0, tested as a whole register) and
// the current reent at +0x54. The terminating zero is stored at the final cursor unless size is 0.
int32_t Libc_snprintf(::ga2::gptr<void> dest, uint64_t size, ::ga2::gptr<const char> format, uint64_t a3, uint64_t a4,
                      uint64_t a5, uint64_t a6, uint64_t a7, float f12, float f13, float f14, float f15, float f16, float f17,
                      float f18, float f19)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0xC0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x60u, w114::kS0);
    const uint32_t reent = ::ga2::load<uint32_t>(kData_Ptr_Reent_t159);
    const uint32_t room = size == 0u ? 0u : static_cast<uint32_t>(size) - 1u;
    w114::save(frame, 0x68u, w114::kRa);
    const uint64_t words[]{a3, a4, a5, a6, a7};
    for (uint32_t i = 0; i < 5u; ++i)
        ::ga2::store<uint64_t>(sp + 0x98u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x78u + 4u * i, floats[i]);
    ::ga2::store<uint16_t>(sp + 0xCu, 0x208u);
    ::ga2::store<uint32_t>(sp + 0x10u, dest.addr);
    ::ga2::store<uint32_t>(sp + 0x14u, room);
    ::ga2::store<uint32_t>(sp + 0x54u, reent);
    ::ga2::store<uint32_t>(sp, dest.addr);
    ::ga2::store<uint32_t>(sp + 8u, room);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, gptr<void>(sp + 0x98u));
    const uint32_t cursor = ::ga2::load<uint32_t>(sp);
    if (size != 0u)
        ::ga2::store<uint8_t>(cursor, 0u);
    return result;
}
GA2_END_DISC_NS
