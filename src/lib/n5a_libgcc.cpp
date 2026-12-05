// The 64-bit integer <-> double conversions of the compiler runtime (N5, group a), built on the soft double library of
// src/lib/softfloat.cpp: __floatdidf, __fixunsdfdi, __fixdfdi and the 32-bit helper dptoul they use. A double travels in
// one integer register (u64).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0027d230, mugen-1 0x00298e30, mugen-2 0x0027ecf0, eigou-1 0x002a5bb0, eigou-2 0x00299eb0; cluster 6057
// __floatdidf (SDK symbol database match): signed 64-bit integer to double: the signed high half times 2^32 (two
// multiplications by 2^16) plus the low half, which is corrected by 2^32 when its 32-bit value is negative.
uint64_t Libgcc_floatdidf(uint64_t x)
{
    const uint64_t k65536 = 0x40f0000000000000ull; // 2^16
    uint64_t hi = Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(x) >> 32));
    hi = Libgcc_muldf3(hi, k65536);
    hi = Libgcc_muldf3(hi, k65536);
    const int64_t lo32 = static_cast<int64_t>(static_cast<int32_t>(x & 0xffffffffull));
    uint64_t lo = Libgcc_floatsidf(static_cast<uint64_t>(lo32));
    if (lo32 < 0)
        lo = Libgcc_adddf3(lo, 0x41f0000000000000ull); // 2^32
    return Libgcc_adddf3(hi, lo);
}

// orig zettai 0x0027d630, mugen-1 0x00299190, mugen-2 0x0027f0f0, eigou-1 0x002a5f10, eigou-2 0x0029a210; cluster 6061
// dptoul (SDK symbol database match): double to unsigned 32-bit integer through the unpacked form (class at +0, sign at
// +4, exponent at +8, fraction at +0x10 of a 0x20 byte block on the stack): zero, NaN and negative numbers give 0, infinity
// and exponents of 32 and more give 0xffffffff, else the fraction shifted down (exponent 0..31 only; the original's
// left-shift branch for exponents above 60 cannot be reached).
uint32_t Libgcc_dptoul(uint64_t x)
{
    ::ga2::GuestFrame frame(0x40);
    const gptr<void> u = frame.ptr<void>(0);
    field<uint64_t>(u, 0x20) = x;
    Libgcc_unpack_d(frame.ptr<const uint64_t>(0x20), u);
    const uint32_t cls = field<uint32_t>(u, 0);
    if (cls == 2)
        return 0;
    if (cls < 2)
        return 0;
    if (field<uint32_t>(u, 4) != 0)
        return 0;
    if (cls == 4)
        return 0xffffffffu;
    const int32_t e = field<int32_t>(u, 8);
    if (e < 0)
        return 0;
    if (e >= 0x20)
        return 0xffffffffu;
    return static_cast<uint32_t>(field<uint64_t>(u, 0x10) >> (0x3c - e));
}

// orig zettai 0x0027d2d8, mugen-1 0x00298ed8, mugen-2 0x0027ed98, eigou-1 0x002a5c58, eigou-2 0x00299f58; cluster 6058
// __fixunsdfdi (SDK symbol database match): double to unsigned 64-bit integer: negative gives 0; the high word is
// dptoul(x * 2^-32) (shifted up), converted back to double (an unsigned value with the top bit set is halved with the lowest
// bit kept and the double doubled), and the low word is dptoul of the remainder (subtracted when the remainder is negative).
uint64_t Libgcc_fixunsdfdi(uint64_t x)
{
    if (Libgcc_cmpdf2(x, 0) < 0)
        return 0;
    const uint64_t scaled = Libgcc_muldf3(x, 0x3df0000000000000ull); // 2^-32
    uint64_t result = static_cast<uint64_t>(Libgcc_dptoul(scaled)) << 32;
    uint64_t hiDouble;
    if (static_cast<int64_t>(result) < 0)
    {
        const uint64_t h = Libgcc_floatdidf((result & 1u) | (result >> 1));
        hiDouble = Libgcc_adddf3(h, h);
    }
    else
        hiDouble = Libgcc_floatdidf(result);
    const uint64_t rem = Libgcc_subdf3(x, hiDouble);
    if (Libgcc_cmpdf2(rem, 0) < 0)
    {
        const uint64_t neg = Libgcc_subdf3(0, rem);
        result = result - static_cast<uint64_t>(Libgcc_dptoul(neg));
    }
    else
        result = result + static_cast<uint64_t>(Libgcc_dptoul(rem));
    return result;
}

// orig zettai 0x0027d3f0, mugen-1 0x00298ff0, mugen-2 0x0027eeb0, eigou-1 0x002a5d70, eigou-2 0x0029a070; cluster 6059
// __fixdfdi (SDK symbol database match): double to signed 64-bit integer: __fixunsdfdi of x, or minus __fixunsdfdi of 0 - x
// for a negative x.
int64_t Libgcc_fixdfdi(uint64_t x)
{
    if (Libgcc_cmpdf2(x, 0) >= 0)
        return static_cast<int64_t>(Libgcc_fixunsdfdi(x));
    const uint64_t neg = Libgcc_subdf3(0, x);
    return -static_cast<int64_t>(Libgcc_fixunsdfdi(neg));
}
GA2_END_DISC_NS
