// Wave t134, lib: virtual functions of __class_type_info (vtable slots 2 and 3; the "vfn_N" names are the hint of the vtable
// listing). Both walk the base class table of a type (word +0xC = count, word +8 = table of 8-byte entries: word 0 the base's
// type_info, word 4 the flags: bit 29 virtual, the top bits 30-31 and the low 29 bits a signed offset) and call the base's own
// vtable slot at +0x10 (halfword adjustment, function word at +4) through ga2::call. The result structure is three words:
// +0 the subobject offset, +4 the access bits, +8 the found type.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t rd(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void wr(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }
    uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveS(uint32_t sp, unsigned count)
    {
        for (unsigned i = 0; i < count; ++i)
            ::ga2::store<uint64_t>(sp + 0x10u + 8u * i, gpr(16u + i));
        ::ga2::store<uint64_t>(sp + 0x10u + 8u * count, gpr(31u));
    }
}

// orig zettai 0x002634a8, mugen-1 0x0027f0b0, mugen-2 0x00264f58, eigou-1 0x0028be30, eigou-2 0x00280120; cluster C05583
// name hint __class_type_info::vfn_2 (vtable). a0 self, a1 flags, a2 the searched type slot, a3 the object pointer (0 = none), t0 the
// result structure (+0 offset, +4 bits, +8 type). Frame 0x60 (s0-s7 at +0x10, ra +0x50; the callee's result structure at +0).
// When self equals the type (Common_StringSlotsEqual_C05571): offset = a3, bits = a1, type = 8 and the result is ((a1 & 6) == 4).
// Otherwise the bases are visited from the last to the first: each is asked through its vtable slot (+0x10) with the flags (a1, or a1
// | 1 when the entry's bit 29 is set; bit 1 cleared unless the entry's top bits are 1) and the object pointer of the base (a3
// + the sign-extended low 29 bits, read through the pointer when bit 29 is set; 0 stays 0); a non-zero answer with both bits 0 and 2
// of its bits set goes on to the merge, any other non-zero answer returns 1 (the result structure is left as it is); the merge
// combines the answer's offset/type with the result so far (a type 8 answer is replaced by the base's type when bit 29 is set).
// Result 1 on ambiguity, 0 when no base answered.
uint64_t ClassTypeInfo_vfn_2_C05583(uint64_t self, uint64_t flags, uint64_t type, uint64_t object, uint64_t result)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    saveS(sp, 8u);
    const uint32_t s0 = static_cast<uint32_t>(result);
    if (Common_StringSlotsEqual_C05571(self, type) != 0u)
    {
        wr(s0, 0, static_cast<uint32_t>(object));
        wr(s0, 8, 8u);
        wr(s0, 4, static_cast<uint32_t>(flags));
        return (flags & 6u) == 4u ? 1u : 0u;
    }
    const uint32_t s3 = static_cast<uint32_t>(self);
    int32_t s2 = static_cast<int32_t>(rd(s3, 0xC) - 1u);
    const uint64_t s7 = flags | 1u;
    while (s2 != -1)
    {
        const uint32_t table = rd(s3, 8);
        const uint32_t s1 = static_cast<uint32_t>(s2) << 3;
        wr(sp, 0, 0u);
        wr(sp, 4, 0u);
        wr(sp, 8, 0u);
        uint64_t a3 = 0;
        {
            const uint32_t word = rd(s1 + table, 4);
            const int32_t offset = static_cast<int32_t>(word << 3) >> 3;
            const uint32_t virt = (word >> 29) & 1u;
            if (object != 0u)
            {
                a3 = sx(static_cast<uint32_t>(object) + static_cast<uint32_t>(offset));
                if (virt != 0u)
                    a3 = sx(rd(static_cast<uint32_t>(object) + static_cast<uint32_t>(offset), 0));
            }
        }
        const uint32_t entry = s1 + table;
        const uint32_t word = rd(entry, 4);
        const uint32_t kind = word >> 30;
        const uint32_t virt = (word >> 29) & 1u;
        uint64_t a1 = virt != 0u ? s7 : flags;
        if (kind != 1u)
            a1 &= ~uint64_t(2);
        const uint32_t base = rd(entry, 0);
        const uint32_t slot = rd(base, 4) + 0x10u;
        const int32_t adjust = field<int16_t>(gptr<void>(slot), 0);
        const uint32_t function = rd(slot, 4);
        const uint64_t answer = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            function, sx(base + static_cast<uint32_t>(adjust)), a1, type, a3, sx(sp));
        if (answer != 0u && ((rd(sp, 4) & 5u) ^ 5u) != 0u)
            return 1u;
        if (rd(sp, 8) != 0u)
        {
            if (rd(sp, 8) == 8u && ((rd(s1 + rd(s3, 8), 4) >> 29) & 1u) != 0u)
                wr(sp, 8, rd(s1 + rd(s3, 8), 0));
            const uint64_t known = sx(rd(s0, 8));
            if (known == 0u)
            {
                ::ga2::store<uint64_t>(s0, ::ga2::load<uint64_t>(sp)); // ldl/ldr + sdl/sdr: the first eight bytes
                wr(s0, 8, rd(sp, 8));
            }
            else if (rd(s0, 0) != rd(sp, 0))
            {
                wr(s0, 0, 0u);
                wr(s0, 4, 2u);
                return 1u;
            }
            else if (rd(s0, 0) != 0u)
                wr(s0, 4, rd(s0, 4) | rd(sp, 4));
            else
            {
                const uint64_t found = sx(rd(sp, 8));
                if (found == 8u || known == 8u)
                {
                    wr(s0, 4, 2u);
                    return 1u;
                }
                if (Common_StringSlotsEqual_C05571(found, known) == 0u)
                {
                    wr(s0, 4, 2u);
                    return 1u;
                }
                wr(s0, 4, rd(s0, 4) | rd(sp, 4));
            }
        }
        s2 = static_cast<int32_t>(static_cast<uint32_t>(s2) - 1u);
    }
    return 0u;
}

// orig zettai 0x002636e8, mugen-1 0x0027f2f0, mugen-2 0x00265198, eigou-1 0x0028c070, eigou-2 0x00280360; cluster C05584
// name hint __class_type_info::vfn_3 (vtable). Arguments a0 self, a1 src2dst, a2 access path, a3 type, t0 pointer, t1 source type,
// t2 source pointer, t3 the result record (+0 pointer, +4 and +8 bits, +0xC kind). Frame 0x80 (s0-s7 +0x30.., fp +0x70, ra +0x78; the
// words +0x10 self, +0x14 a2, +0x18 t1, +0x1C a2 | 1; the callee's record at +0; t5 is kept as a quadword at +0x20 around
// every call and stays the running result). Like C05583 but each base is asked through its vtable slot +0x18 with eight
// arguments (and the answers are merged as the listing's chain of comparisons shows: values 1, 2, 4, 6 are the
// sub-object kinds), and a second kind of question goes to the source type's slot +0x20.
// The result is the running value t5 (1 once an unambiguous match was recorded), 0 when a base list ends without a match, 1 for an
// ambiguous pair, 0 on the early exits.
uint64_t ClassTypeInfo_vfn_3_C05584(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1, uint64_t t2,
                                    uint64_t t3)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    const __m128i t5Original = ::ga2::gpr128(13u);
    ::ga2::store<uint64_t>(sp + 0x60u, gpr(22u));
    ::ga2::store<uint64_t>(sp + 0x70u, gpr(30u));
    ::ga2::store<uint64_t>(sp + 0x40u, gpr(18u));
    ::ga2::store<uint64_t>(sp + 0x50u, gpr(20u));
    ::ga2::store<uint64_t>(sp + 0x68u, gpr(23u));
    ::ga2::store<uint64_t>(sp + 0x30u, gpr(16u));
    ::ga2::store<uint64_t>(sp + 0x38u, gpr(17u));
    ::ga2::store<uint64_t>(sp + 0x48u, gpr(19u));
    ::ga2::store<uint64_t>(sp + 0x58u, gpr(21u));
    ::ga2::store<uint64_t>(sp + 0x78u, gpr(31u));
    wr(sp, 0x14, static_cast<uint32_t>(a2));
    wr(sp, 0x18, static_cast<uint32_t>(t1));
    const uint64_t s4 = a1, s7 = a3, fp = t0, s6 = t2;
    const uint32_t s2 = static_cast<uint32_t>(t3);
    wr(sp, 0x10, static_cast<uint32_t>(a0));
    uint64_t t5 = gpr(13u);
    uint64_t a3reg = a3;
    uint64_t s0 = 0, s1 = 0, s3 = 0, answer = 0;
    int32_t s5 = 0;
    const auto saveT5 = [&]() {
        ::ga2::store128(sp + 0x20u, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(t5)), _mm_unpackhi_epi64(t5Original, t5Original)));
    };
    using Call8 = uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
    using Call5 = uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
    const auto askSource = [&](uint64_t a3value) {
        saveT5();
        const uint32_t slot = rd(static_cast<uint32_t>(s7), 4) + 0x20u;
        const int32_t adjust = field<int16_t>(gptr<void>(slot), 0);
        return ::ga2::call<Call5>(rd(slot, 4), sx(static_cast<uint32_t>(s7) + static_cast<uint32_t>(adjust)), s4, sx(rd(sp, 0x18)),
                                  a3value, s6);
    };
    if (fp == s6 && Common_StringSlotsEqual_C05571(a0, t1) != 0u)
    {
        wr(s2, 8, rd(sp, 0x14));
        return 0u;
    }
    if (Common_StringSlotsEqual_C05571(sx(rd(sp, 0x10)), s7) != 0u)
    {
        wr(s2, 0, static_cast<uint32_t>(fp));
        wr(s2, 4, rd(sp, 0x14));
        if (static_cast<int64_t>(s4) >= 0)
        {
            const uint64_t difference = sx(static_cast<uint32_t>(s6) - static_cast<uint32_t>(fp));
            wr(s2, 0xC, (difference ^ s4) != 0u ? 1u : 6u);
            return 0u;
        }
        if (s4 != static_cast<uint64_t>(-2))
            return 0u;
        wr(s2, 0xC, 1u);
        return 0u;
    }
    s5 = static_cast<int32_t>(rd(rd(sp, 0x10), 0xC) - 1u);
    t5 = 0u;
    if (s5 == -1)
        return t5;
    wr(sp, 0x1C, rd(sp, 0x14) | 1u);
loop:
{
    const uint32_t self = rd(sp, 0x10);
    const uint32_t offsetS5 = static_cast<uint32_t>(s5) << 3;
    const uint32_t table = rd(self, 8);
    wr(sp, 0, 0u);
    wr(sp, 4, 0u);
    wr(sp, 8, 0u);
    wr(sp, 0xC, 0u);
    uint64_t pointer = 0u;
    {
        const uint32_t word = rd(offsetS5 + table, 4);
        const int32_t offset = static_cast<int32_t>(word << 3) >> 3;
        if (fp != 0u)
        {
            pointer = sx(static_cast<uint32_t>(fp) + static_cast<uint32_t>(offset));
            if (((word >> 29) & 1u) != 0u)
                pointer = sx(rd(static_cast<uint32_t>(fp) + static_cast<uint32_t>(offset), 0));
        }
    }
    const uint32_t entry = offsetS5 + table;
    const uint32_t word = rd(entry, 4);
    uint64_t access = sx(rd(sp, 0x14));
    if (((word >> 29) & 1u) != 0u)
        access = sx(rd(sp, 0x1C));
    if ((word >> 30) != 1u)
        access &= ~uint64_t(2);
    const uint32_t base = rd(entry, 0);
    saveT5();
    const uint32_t slot = rd(base, 4) + 0x18u;
    const int32_t adjust = field<int16_t>(gptr<void>(slot), 0);
    answer = ::ga2::call<Call8>(rd(slot, 4), sx(base + static_cast<uint32_t>(adjust)), s4, access, s7, pointer, sx(rd(sp, 0x18)), s6,
                                static_cast<uint64_t>(sx(sp)));
}
    wr(s2, 8, rd(s2, 8) | rd(sp, 8));
    s3 = sx(rd(sp, 0xC));
    if (s3 == 6u || s3 == 2u)
    {
        wr(s2, 0xC, static_cast<uint32_t>(s3));
        wr(s2, 0, rd(sp, 0));
        wr(s2, 4, rd(sp, 4));
        return answer;
    }
    a3reg = sx(rd(s2, 0));
    if (t5 == 0u)
    {
        if (a3reg == 0u)
        {
            wr(s2, 0, rd(sp, 0));
            wr(s2, 4, rd(sp, 4));
            t5 = answer;
            goto tail;
        }
    }
    else if (a3reg == 0u)
        goto at938;
    if (a3reg == sx(rd(sp, 0)))
    {
        wr(s2, 4, rd(s2, 4) | rd(sp, 4));
        goto tail;
    }
    if (a3reg == 0u)
    {
    at938:
        if (t5 == 0u)
            goto at948;
    }
    if (sx(rd(sp, 0)) != 0u)
        goto at95c;
at948:
    if (answer == 0u || a3reg == 0u)
        goto tail;
at95c:
    s1 = s3;
    s0 = sx(rd(s2, 0xC));
    if (((sx(rd(s2, 8)) & 5u) ^ 4u) == 0u)
    {
        if (s0 == 0u)
            s0 = 1u;
        if (s1 == 0u)
            s1 = 1u;
        goto at970;
    }
    if (static_cast<int64_t>(s0) <= 0)
    {
        s0 = 1u;
        if (((s1 & 5u) ^ 4u) != 0u)
        {
            uint64_t v1;
            if (static_cast<int64_t>(s4) >= 0)
                v1 = ((sx(static_cast<uint32_t>(s6) - static_cast<uint32_t>(a3reg)) ^ s4) != 0u) ? 1u : 6u;
            else if (s4 == static_cast<uint64_t>(-2))
                v1 = 1u;
            else
                v1 = askSource(a3reg);
            s0 = v1;
        }
    }
    // at9f8
    if (static_cast<int64_t>(s3) <= 0)
    {
        s1 = 1u;
        if (((s0 & 5u) ^ 4u) != 0u)
        {
            a3reg = sx(rd(sp, 0));
            uint64_t v1;
            if (static_cast<int64_t>(s4) >= 0)
                v1 = ((sx(static_cast<uint32_t>(s6) - static_cast<uint32_t>(a3reg)) ^ s4) != 0u) ? 1u : 6u;
            else if (s4 == static_cast<uint64_t>(-2))
                v1 = 1u;
            else
                v1 = askSource(a3reg);
            s1 = v1;
        }
    }
at970:
    if (!(static_cast<int64_t>(s1 ^ s0) >= 4))
    {
        if (static_cast<int64_t>(s1 & s0) >= 4)
        {
            wr(s2, 0, 0u);
            wr(s2, 0xC, 2u);
            return 1u;
        }
        t5 = 1u;
        wr(s2, 0, 0u);
        wr(s2, 0xC, 1u);
        goto tail;
    }
    if (static_cast<int64_t>(s1) >= 4)
    {
        s0 = s1;
        wr(s2, 0, rd(sp, 0));
        wr(s2, 4, rd(sp, 4));
        t5 = 0u;
    }
    wr(s2, 0xC, static_cast<uint32_t>(s0));
    if (s0 == 6u)
        return 0u;
tail:
    s5 = static_cast<int32_t>(static_cast<uint32_t>(s5) - 1u);
    if (rd(s2, 8) != 4u && s5 != -1)
        goto loop;
    return t5;
}
GA2_END_DISC_NS
