// Wave t163, lib: _sprintf_r (C05662) over Libc_vfprintf and a string stream built in the frame.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00268750, mugen-1 0x00284358, mugen-2 0x0026a200, eigou-1 0x002910d8, eigou-2 0x002853c8; cluster C05662
// SDK symbol database match: _sprintf_r. The 0xc0 byte frame holds the FILE (cursor +0, room +8, flags 0x208 +0xc, buffer
// +0x10, its size +0x14, reent +0x54), ra at +0x60, the floats at +0x78 and a3..t3 (the va_list) at +0x98; after vfprintf a
// zero byte ends the text at the cursor.
int32_t Libc_sprintf_r_C05662(::ga2::gptr<void> reent, ::ga2::gptr<char> out, ::ga2::gptr<const char> format, uint64_t a3,
                              uint64_t t0, uint64_t t1, uint64_t t2, uint64_t t3, float f12, float f13, float f14, float f15,
                              float f16, float f17, float f18, float f19)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0xC0u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp + 0x54u, reent.addr);
    w114::save(frame, 0x60, w114::kRa);
    ::ga2::store<uint32_t>(sp + 0x10u, out.addr);
    ::ga2::store<uint32_t>(sp, out.addr);
    const uint64_t words[]{a3, t0, t1, t2, t3};
    for (uint32_t i = 0; i < 5u; ++i)
        ::ga2::store<uint64_t>(sp + 0x98u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x78u + 4u * i, floats[i]);
    ::ga2::store<uint16_t>(sp + 0xCu, 0x208u);
    ::ga2::store<uint32_t>(sp + 0x14u, 0x7FFFFFFFu);
    ::ga2::store<uint32_t>(sp + 8u, 0x7FFFFFFFu);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, gptr<void>(sp + 0x98u));
    ::ga2::store<uint8_t>(::ga2::load<uint32_t>(sp), 0u);
    return result;
}
GA2_END_DISC_NS
