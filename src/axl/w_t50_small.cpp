// Small Axl routines of wave t50: the four colour quadruple store, the host path builder (axl_pathutil) and the block descriptor builder (axl_pkt / axl_fbuf).
// Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t50.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // The 14 bit field of a descriptor word: ((x << 4) + 8) & 0x3fff (sll, addiu, dsll32/dsrl32 to clear the upper half, and)
    inline uint64_t field14(uint32_t x) { return static_cast<uint64_t>(((x << 4) + 8u) & 0x3fffu); }
}

// orig zettai 0x00232f88, mugen-1 0x0024c9e8, mugen-2 0x00234a38, eigou-1 0x002596e8, eigou-2 0x0024da58; cluster C04791
// Descriptive name: stores sixteen byte arguments as four four-byte groups (probably RGBA colours) into the block
// kData_Block_2cf6f0: arguments 1..4 at +0x20, 5..8 at +0x38, 9..12 at +0x50 and 13..16 at +0x68. The first eight arrive in
// a0-a3 and t0-t3, the rest in the caller's stack slots 0, 8, ... 0x38 (the signature below is the ABI order). The region of
// the cluster also holds two more entry points (+0x90 and +0x158) that are separate routines; this is the first one.
void Axl_StoreFourRgba_C04791(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3, uint8_t c4, uint8_t c5, uint8_t c6, uint8_t c7,
                              uint8_t c8, uint8_t c9, uint8_t c10, uint8_t c11, uint8_t c12, uint8_t c13, uint8_t c14,
                              uint8_t c15)
{
    const uint32_t base = kData_Block_2cf6f0;
    at<uint8_t>(base + 0x50u) = c8;
    at<uint8_t>(base + 0x69u) = c13;
    at<uint8_t>(base + 0x6au) = c14;
    at<uint8_t>(base + 0x6bu) = c15;
    at<uint8_t>(base + 0x20u) = c0;
    at<uint8_t>(base + 0x21u) = c1;
    at<uint8_t>(base + 0x22u) = c2;
    at<uint8_t>(base + 0x23u) = c3;
    at<uint8_t>(base + 0x38u) = c4;
    at<uint8_t>(base + 0x39u) = c5;
    at<uint8_t>(base + 0x3au) = c6;
    at<uint8_t>(base + 0x3bu) = c7;
    at<uint8_t>(base + 0x51u) = c9;
    at<uint8_t>(base + 0x52u) = c10;
    at<uint8_t>(base + 0x53u) = c11;
    at<uint8_t>(base + 0x68u) = c12;
}

// orig zettai 0x002357a8, mugen-1 0x0024f208, mugen-2 0x00237258, eigou-1 0x0025bf08, eigou-2 0x00250278; cluster C04820
// Descriptive name: builds a host path in `out` ("host0:" from kData_Str_2eb5b8, then the part of `path` after its device
// name, with every backslash turned into a slash); `size` is the capacity of `out`. The device name is the text up to the
// first ':' when no '/', '\\' or end of string comes before it (a path that starts with ':' loses just the colon). A trailing
// ";1" is not copied. Returns 1 when the path was built (and 0 terminated), 0 when `size` < 7 or the path does not fit.
uint32_t Axl_BuildHostPath_C04820(::ga2::gptr<void> out, ::ga2::gptr<const char> path, uint64_t size)
{
    ::ga2::GuestFrame frame(0x40u); // the 7 byte copy of the device string sits at sp + 0
    const uint32_t s1 = path.addr;
    const uint32_t local = frame.addr();
    // lwl/lwr of 4 bytes, then three single bytes
    at<uint32_t>(local) = at<uint32_t>(kData_Str_2eb5b8);
    at<uint8_t>(local + 4u) = at<uint8_t>(kData_Str_2eb5b8 + 4u);
    at<uint8_t>(local + 5u) = at<uint8_t>(kData_Str_2eb5b8 + 5u);
    at<uint8_t>(local + 6u) = at<uint8_t>(kData_Str_2eb5b8 + 6u);

    uint32_t s0 = s1;
    uint8_t c = at<uint8_t>(s0);
    if (c == '/' || c == '\\' || c == 0u)
    {
        // no device name
    }
    else if (c == ':')
    {
        s0 = s1 + 1u;
    }
    else
    {
        uint32_t a0 = s1 + 1u;
        for (;;)
        {
            c = at<uint8_t>(a0);
            if (c == '/' || c == '\\' || c == 0u)
                break;
            if (c == ':')
            {
                s0 = a0 + 1u;
                break;
            }
            a0 += 1u;
        }
    }
    if (size < 7u)
        return 0u;
    Libc_strcpy(::ga2::gptr<char>(out.addr), ::ga2::gptr<const char>(local));
    uint32_t a2 = Libc_strlen(::ga2::gptr<const char>(s1));
    if (at<int8_t>(s1 + a2 - 2u) == 0x3b)
    {
        if (at<int8_t>(s1 + a2 - 1u) == 0x31)
            a2 = a2 - 2u;
    }
    a2 = a2 - (s0 - s1);
    if (!(static_cast<int64_t>(static_cast<int32_t>(a2 + 6u)) < static_cast<int64_t>(size)))
        return 0u;
    if (static_cast<int32_t>(static_cast<uint32_t>(size) - 6u) < static_cast<int32_t>(a2))
        return 0u; // the original loads -1 here, and (~-1) >> 31 is 0
    const uint32_t t0 = out.addr + 6u;
    uint32_t a3 = 0u;
    int32_t v1;
    for (;;)
    {
        if (!(static_cast<int32_t>(a3) < static_cast<int32_t>(a2)))
        {
            at<uint8_t>(t0 + a3) = 0u;
            v1 = static_cast<int32_t>(a3);
            break;
        }
        const int32_t a0 = at<int8_t>(s0 + a3);
        v1 = a0 == 0x5c ? 0x2f : a0; // xor / movn
        at<uint8_t>(t0 + a3) = static_cast<uint8_t>(v1);
        if (v1 == 0)
        {
            v1 = static_cast<int32_t>(a3);
            break;
        }
        a3 += 1u;
    }
    return (~static_cast<uint32_t>(v1)) >> 31;
}

// orig zettai 0x00227630, mugen-1 0x00241088, mugen-2 0x002290e0, eigou-1 0x0024dd88, eigou-2 0x002420f8; cluster C04644
// Descriptive name: writes 0x40 byte descriptors at `out` for the record at `rec` (+8 and +0xc: two sizes, +0x18: a total, +0x1c:
// a height; the total is split into blocks of 64, every block gets one descriptor with the unsigned quotients of its start
// and end position by the total, and a last descriptor takes the remainder when the total is not a multiple of 64).
// Each descriptor is: word +0 ((i * rec8 * 64) / total) * 16 + 8 in the low 14 bits and 0x80000 (64 bit field masks),
// +8 = 3, +0x10 = i << 10 (halfword), +0x18 = 5, +0x20 the end position and rec12 fields, +0x28 = 3, +0x30 = i * 0x400 + 0x400
// (halfword), +0x32 = rec1c << 4, +0x38 = 5, the other bytes zero. Returns the number of descriptors times four. Quotients
// are unsigned (divu); the original's divide-by-zero trap (break 7) cannot be reached: the total is not 0 there.
int32_t Axl_BuildBlockDescriptors_C04644(::ga2::gptr<void> out, ::ga2::gptr<void> rec)
{
    const uint32_t s0 = out.addr;
    const uint32_t t5 = rec.addr;
    const uint64_t kKeepHigh = 0xffffffffffffc000ull; // s4 = -0x4000
    const uint64_t kKeepMask = 0xffffffffc000ffffull; // s2 = 0xC000 FFFF sign-extended (lui, ori)
    const uint32_t t6 = at<uint32_t>(t5 + 0x18u);
    uint32_t t8 = t6 >> 6;
    uint32_t t3 = 0u;
    if (t8 != 0u)
    {
        const uint32_t w8 = at<uint32_t>(t5 + 8u);
        const uint32_t wc = at<uint32_t>(t5 + 0xcu);
        const uint32_t h1c = at<uint16_t>(t5 + 0x1cu);
        const uint32_t t1start = w8 << 6;
        const uint16_t s6 = static_cast<uint16_t>(h1c << 4);
        const uint64_t s5 = field14(wc) << 16;
        uint32_t t1 = t1start;
        uint32_t t2 = 0u;
        const uint32_t t4 = t1start;
        uint32_t t7 = 0x400u;
        bool again;
        do
        {
            const uint32_t quotientA = t2 / t6; // divu t2, t0
            t2 += t4;
            const uint32_t a0 = (t3 << 6) + s0;
            const uint32_t a2 = t3 << 10;
            uint64_t v0 = at<uint64_t>(a0);
            t3 += 1u;
            at<uint64_t>(a0 + 8u) = 3u;
            again = static_cast<int32_t>(t3) < static_cast<int32_t>(t8);
            v0 &= kKeepHigh;
            const uint32_t quotientB = t1 / t6; // divu t1, t0
            t1 += t4;
            v0 |= field14(quotientA);
            v0 &= kKeepMask;
            v0 |= 0x80000u;
            at<uint64_t>(a0) = v0;
            v0 = at<uint64_t>(a0 + 0x20u);
            at<uint16_t>(a0 + 0x30u) = static_cast<uint16_t>(t7);
            t7 += 0x400u;
            v0 &= kKeepHigh;
            at<uint16_t>(a0 + 0x10u) = static_cast<uint16_t>(a2);
            at<uint64_t>(a0 + 0x38u) = 5u;
            at<uint64_t>(a0 + 0x28u) = 3u;
            at<uint16_t>(a0 + 0x12u) = 0u;
            at<uint32_t>(a0 + 0x14u) = 0u;
            at<uint64_t>(a0 + 0x18u) = 5u;
            at<uint16_t>(a0 + 0x32u) = s6;
            at<uint32_t>(a0 + 0x34u) = 0u;
            v0 |= field14(quotientB);
            v0 &= kKeepMask;
            v0 |= s5;
            at<uint64_t>(a0 + 0x20u) = v0; // delay slot of the loop branch
        } while (again);
    }
    if ((t6 & 0x3fu) != 0u)
    {
        const uint32_t a1 = (t3 << 6) + s0;
        const uint32_t w8 = at<uint32_t>(t5 + 8u);
        const uint32_t wc = at<uint32_t>(t5 + 0xcu);
        const uint32_t product = static_cast<uint32_t>(static_cast<int32_t>(t3 << 6)) * w8; // mult: the low word
        uint64_t t0 = at<uint64_t>(a1);
        uint64_t a2 = at<uint64_t>(a1 + 0x20u);
        const uint32_t quotient = product / t6; // divu a3, t6
        a2 &= kKeepHigh;
        t0 &= kKeepHigh;
        a2 |= field14(w8);
        const uint32_t v0 = at<uint16_t>(t5 + 0x18u);
        const uint32_t a0 = at<uint16_t>(t5 + 0x1cu);
        a2 &= kKeepMask;
        a2 |= field14(wc) << 16;
        const uint32_t t3shift = t3 << 10;
        at<uint64_t>(a1 + 0x38u) = 5u;
        t8 += 1u;
        at<uint64_t>(a1 + 0x20u) = a2;
        at<uint64_t>(a1 + 0x28u) = 3u;
        at<uint16_t>(a1 + 0x10u) = static_cast<uint16_t>(t3shift);
        at<uint16_t>(a1 + 0x30u) = static_cast<uint16_t>(v0 << 4);
        at<uint16_t>(a1 + 0x32u) = static_cast<uint16_t>(a0 << 4);
        at<uint64_t>(a1 + 8u) = 3u;
        at<uint16_t>(a1 + 0x12u) = 0u;
        at<uint32_t>(a1 + 0x14u) = 0u;
        at<uint64_t>(a1 + 0x18u) = 5u;
        at<uint32_t>(a1 + 0x34u) = 0u;
        t0 |= field14(quotient);
        t0 &= kKeepMask;
        t0 |= 0x80000u;
        at<uint64_t>(a1) = t0;
    }
    return static_cast<int32_t>(t8 << 2);
}

GA2_END_DISC_NS
