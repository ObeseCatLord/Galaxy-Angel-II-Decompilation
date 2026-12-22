// Wave t151, lib: printf (C05648), vfprintf (C05685) and __sbprintf (C05684) over _vfprintf_r (w_t151_vfprintf.cpp).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x267648, mugen-1 0x283250, mugen-2 0x2690f8, eigou-1 0x28ffd0, eigou-2 0x2842c0; cluster C05648
// SDK symbol database match: printf. The argument registers a1..t3 and f12..f19 are spilled into the 0x70 byte frame (ra +0,
// floats +0x18, the va_list +0x38 = a1); stdout (reent +8) gets the current reent at +0x54 and vfprintf formats.
int32_t Libc_printf(::ga2::gptr<const char> format, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5,
                    uint64_t a6, uint64_t a7, float f12, float f13, float f14, float f15, float f16, float f17, float f18,
                    float f19)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x00, w114::kRa);
    const uint64_t words[]{a1, a2, a3, a4, a5, a6, a7};
    for (uint32_t i = 0; i < 7u; ++i)
        ::ga2::store<uint64_t>(sp + 0x38u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x18u + 4u * i, floats[i]);
    const uint32_t reent = ::ga2::load<uint32_t>(kData_Ptr_Reent_t151);
    const uint32_t out = ::ga2::load<uint32_t>(reent + 8u);
    ::ga2::store<uint32_t>(out + 0x54u, reent);
    return Libc_vfprintf(gptr<void>(::ga2::load<uint32_t>(reent + 8u)), format, gptr<void>(sp + 0x38u));
}

// orig zettai 0x26a8c8, mugen-1 0x2864d0, mugen-2 0x26c378, eigou-1 0x293250, eigou-2 0x287540; cluster C05685
// vfprintf (descriptive, newlib): a stream without a reent gets the current one, __sinit runs when the reent is not set up, then
// the tail jump to _vfprintf_r. Frame 0x20 (s0 +0, s1 +8, s2 +0x10, ra +0x18), popped before the jump.
int32_t Libc_vfprintf(::ga2::gptr<void> fp, ::ga2::gptr<const char> format, ::ga2::gptr<void> args)
{
    using ::ga2::field;
    using ::ga2::gptr;
    uint32_t reent;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        reent = field<uint32_t>(fp, 0x54u);
        if (reent == 0u)
        {
            reent = ::ga2::load<uint32_t>(kData_Ptr_Reent_t151);
            field<uint32_t>(fp, 0x54u) = reent;
        }
        if (field<uint32_t>(gptr<void>(reent), 0x38u) == 0u)
        {
            Libc___sinit_C05624(gptr<void>(reent));
            reent = field<uint32_t>(fp, 0x54u);
        }
    }
    return Libc__vfprintf_r(gptr<void>(reent), fp, format, args);
}

// orig zettai 0x26a810, mugen-1 0x286418, mugen-2 0x26c2c0, eigou-1 0x293198, eigou-2 0x287488; cluster C05684
// SDK symbol database match: __sbprintf. A copy of the unbuffered stream with its own 0x400 byte buffer is built in the frame
// (FILE +0, buffer +0x60, s0 +0x460, s1 +0x468, ra +0x470), printed to with vfprintf and flushed; a failed flush gives -1 and the
// copy's error bit (0x40) is passed back to the stream.
int32_t Libc___sbprintf(::ga2::gptr<void> fp, ::ga2::gptr<const char> format, ::ga2::gptr<void> args)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x480u);
    w114::save(frame, 0x460, w114::kS0);
    w114::save(frame, 0x468, w114::kS1);
    w114::save(frame, 0x470, w114::kRa);
    const gptr<void> copy(frame.addr());
    const uint32_t buffer = frame.addr() + 0x60u;
    field<uint32_t>(copy, 0x10u) = buffer;
    const uint16_t flags = field<uint16_t>(fp, 0xcu);
    const uint16_t file = field<uint16_t>(fp, 0xeu);
    const uint32_t reent = field<uint32_t>(fp, 0x54u);
    const uint32_t cookie = field<uint32_t>(fp, 0x1cu);
    const uint32_t write = field<uint32_t>(fp, 0x24u);
    field<uint32_t>(copy, 0x54u) = reent;
    field<uint16_t>(copy, 0xcu) = static_cast<uint16_t>(flags & 0xfffdu);
    field<uint16_t>(copy, 0xeu) = file;
    field<uint32_t>(copy, 0x1cu) = cookie;
    field<uint32_t>(copy, 0x24u) = write;
    field<uint32_t>(copy, 0x14u) = 0x400u;
    field<uint32_t>(copy, 0x00u) = buffer;
    field<uint32_t>(copy, 0x08u) = 0x400u;
    field<uint32_t>(copy, 0x18u) = 0u;
    int32_t result = Libc_vfprintf(copy, format, args);
    if (result >= 0 && Libc_fflush(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(copy.addr)))) != 0u)
        result = -1;
    if ((field<uint16_t>(copy, 0xcu) & 0x40u) != 0u)
        field<uint16_t>(fp, 0xcu) = static_cast<uint16_t>(field<uint16_t>(fp, 0xcu) | 0x40u);
    return result;
}

GA2_END_DISC_NS
