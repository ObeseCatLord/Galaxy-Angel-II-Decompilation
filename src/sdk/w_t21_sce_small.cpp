// SDK (libkernel / libmpeg / libsif / libvu0) small functions of wave t21: memclr, MPEG context accessors and callback
// registration, the ring-word helpers of C05240's group, the sif/fs reset functions and the free-list initialiser.
// Names: SDK symbol database matches where there are some (memclr, sceMpegAddCallback, sceMpegClearRefBuff, sceFsReset,
// sceSifLoadFileReset, _sceVu0ecossin), otherwise descriptive Sce_ names.
#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::bc;
    using vu0::W;
    using vu0::X;
    using vu0::XY;
    using vu0::XYZ;
    using vu0::XYZW;
    using vu0::YZW;

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }
} // namespace

// orig zettai 0x00248be0, mugen-1 0x002627e0, mugen-2 0x0024a690, eigou-1 0x0026f558, eigou-2 0x00263850; cluster C05131
// memclr(dst, n) (SDK symbol match): stores n zero bytes. The whole 64-bit n is tested for zero; the count is then the low
// 32 bits (the loop runs a do-while on a 32-bit counter n-1 down to -1, so a non-zero n with zero low word runs 2^32 times).
void memclr(gptr<void> dstBase, int64_t n)
{
    if (n != 0)
    {
        gptr<uint8_t> dst(dstBase.addr);
        uint32_t counter = static_cast<uint32_t>(n) - 1u;
        do
        {
            *dst = 0;
            counter -= 1u;
            dst = gptr<uint8_t>(dst.addr + 1u);
        } while (counter != 0xffffffffu);
    }
}

// orig zettai 0x0024eeb0, mugen-1 0x00268ab0, mugen-2 0x00250960, eigou-1 0x00275828, eigou-2 0x00269b20; cluster C05254
// 1 when the word at +4 of the context the MPEG object points to (word +0x40) is zero, else 0. (Descriptive name.)
int32_t Sce_Mpeg_IsWord4Clear(gptr<void> mpeg)
{
    const gptr<void> ctx = field<gptr<void>>(mpeg, 0x40);
    return field<int32_t>(ctx, 4) == 0 ? 1 : 0;
}

// orig zettai 0x0024eef8, mugen-1 0x00268af8, mugen-2 0x002509a8, eigou-1 0x00275870, eigou-2 0x00269b68; cluster C05255
// sceMpegAddCallback(mpeg, type, func, data) (SDK symbol match): in the context at +0x40 the callback record of `type`
// (12-byte stride: function at +0xc, argument at +0x10, gp at +0x14) is replaced; returns the old function. The record
// address is computed in 32 bits (mult keeps the low word) and the caller's gp is stored with the function.
int32_t sceMpegAddCallback(gptr<void> mpeg, int32_t type, uint32_t func, uint32_t data)
{
    const uint32_t ctx = field<uint32_t>(mpeg, 0x40);
    const uint32_t offset = static_cast<uint32_t>(type) * 12u;
    const uint32_t funcSlot = (ctx + 0xcu) + offset;
    const uint32_t record = ctx + offset;
    const int32_t old = at<int32_t>(funcSlot);
    at<uint32_t>(funcSlot) = func;
    at<uint32_t>(record + 0x10u) = data;
    at<uint32_t>(record + 0x14u) = currentGp();
    return old;
}

// orig zettai 0x0024f0b0, mugen-1 0x00268cb0, mugen-2 0x00250b60, eigou-1 0x00275a28, eigou-2 0x00269d20; cluster C05260
// sceMpegClearRefBuff(mpeg) (SDK symbol match): for each of the six buffer pointers of the context at +0x40 (+0x1c8, +0x1d8,
// +0x1e8, +0x1cc, +0x1dc, +0x1ec, in that order) that is not null, the word at +0x28 of what it points to is cleared.
// Returns 1.
int32_t sceMpegClearRefBuff(gptr<void> mpeg)
{
    const gptr<void> ctx = field<gptr<void>>(mpeg, 0x40);
    static const uint32_t kOffsets[6] = {0x1c8u, 0x1d8u, 0x1e8u, 0x1ccu, 0x1dcu, 0x1ecu};
    for (uint32_t off : kOffsets)
    {
        const gptr<void> buffer = field<gptr<void>>(ctx, off);
        if (buffer.addr != 0u)
            field<uint32_t>(buffer, 0x28) = 0;
    }
    return 1;
}

// orig zettai 0x0024f2d0, mugen-1 0x00268ed0, mugen-2 0x00250d80, eigou-1 0x00275c48, eigou-2 0x00269f40; cluster C05263
// Sets the words +0xc, +0, +8 to `a` and +4 to `b` (in the order +0xc, +4, +0, +8). Descriptive name; v0 not set.
void Sce_SetWords0_8_C_And4(gptr<void> self, uint32_t a, uint32_t b)
{
    field<uint32_t>(self, 0xc) = a;
    field<uint32_t>(self, 4) = b;
    field<uint32_t>(self, 0) = a;
    field<uint32_t>(self, 8) = a;
}

// orig zettai 0x0024f2e8, mugen-1 0x00268ee8, mugen-2 0x00250d98, eigou-1 0x00275c60, eigou-2 0x00269f58; cluster C05264
// The word at +0xc = the word at +8. Descriptive name; v0 is left holding the word (not meaningful).
void Sce_CopyWord8ToC(gptr<void> self)
{
    const uint32_t value = field<uint32_t>(self, 8);
    field<uint32_t>(self, 0xc) = value;
}

// orig zettai 0x0024f2f8, mugen-1 0x00268ef8, mugen-2 0x00250da8, eigou-1 0x00275c70, eigou-2 0x00269f68; cluster C05265
// The word at +8 = the word at +0xc. Descriptive name; v0 is left holding the word (not meaningful).
void Sce_CopyWordCTo8(gptr<void> self)
{
    const uint32_t value = field<uint32_t>(self, 0xc);
    field<uint32_t>(self, 8) = value;
}

// orig zettai 0x0026fba0, mugen-1 0x0028b7a0, mugen-2 0x00271660, eigou-1 0x00298520, eigou-2 0x0028c820; cluster C05793
// Clears the word at zettai 0x2d251c (the word after Word_2d2518). Descriptive name; v0 is left as the lui value.
void Sce_ClearWord_2d251c()
{
    at<uint32_t>(kData_Word_2d251c) = 0;
}

// orig zettai 0x0026fed0, mugen-1 0x0028bad0, mugen-2 0x00271990, eigou-1 0x00298850, eigou-2 0x0028cb50; cluster C05802
// Returns 1 (the argument is not used). Descriptive name.
int32_t Sce_ReturnsOne(gptr<void> unused)
{
    (void)unused;
    return 1;
}

// orig zettai 0x0026fed8, mugen-1 0x0028bad8, mugen-2 0x00271998, eigou-1 0x00298858, eigou-2 0x0028cb58; cluster C05803
// Clears the doubleword at +0x48 of the second argument, sets its word +4 to 0x2000 and returns 0 (the first argument is
// not used). Descriptive name.
int32_t Sce_StoreWord4_2000_Clear48(gptr<void> unused, gptr<void> record)
{
    (void)unused;
    field<uint64_t>(record, 0x48) = 0;
    field<uint32_t>(record, 4) = 0x2000u;
    return 0;
}

// orig zettai 0x00274608, mugen-1 0x00290208, mugen-2 0x002760c8, eigou-1 0x0029cf88, eigou-2 0x00291288; cluster C05896
// sceFsReset (SDK symbol match): clears the word Word_2d25bc, then Libc_memset(Word_833ba8, 0, 4). Returns 0.
int32_t sceFsReset()
{
    at<uint32_t>(kData_Word_2d25bc) = 0;
    (void)Libc_memset(gptr<void>(kData_Word_833ba8), 0, 4u);
    return 0;
}

// orig zettai 0x00277e78, mugen-1 0x00293a78, mugen-2 0x00279938, eigou-1 0x002a07f8, eigou-2 0x00294af8; cluster C05940
// sceSifLoadFileReset (SDK symbol match): the word Word_2d25d8 = -1, then Libc_memset(Word_834068, 0, 4). Returns 0.
int32_t sceSifLoadFileReset()
{
    at<int32_t>(kData_Word_2d25d8) = -1;
    (void)Libc_memset(gptr<void>(kData_Word_834068), 0, 4u);
    return 0;
}

// orig zettai 0x00277de8, mugen-1 0x002939e8, mugen-2 0x002798a8, eigou-1 0x002a0768, eigou-2 0x00294a68; cluster C05939
// Compares three 4-byte areas pairwise in order: (Word_834068, Word_2d2518), (Word_834068, *Word_2d25dc),
// (Word_2d2518, *Word_2d25dc), where *Word_2d25dc is the pointer stored in that word (re-read before each use). The first
// two equal results end the function with 0; the result is whether the third comparison differs (1) or not (0).
// Descriptive name.
int32_t Sce_ThreeWordsAllDiffer()
{
    const gptr<const void> a(kData_Word_834068);
    const gptr<const void> b(kData_Word_2d2518);
    if (Libc_memcmp(a, b, 4u) == 0)
        return 0;
    if (Libc_memcmp(a, gptr<const void>(at<uint32_t>(kData_Word_2d25dc)), 4u) == 0)
        return 0;
    return Libc_memcmp(b, gptr<const void>(at<uint32_t>(kData_Word_2d25dc)), 4u) != 0 ? 1 : 0;
}

// orig zettai 0x0027a908, mugen-1 0x00296508, mugen-2 0x0027c3c8, eigou-1 0x002a3288, eigou-2 0x00297588; cluster C06023
// Builds a singly linked free list of 64 16-byte nodes at Node_836100: the head word Word_836500 (the word after the last
// node) = the first node, node i's first word = node i+1 (the loop runs from the last node down), the last node's word = 0.
// Returns 0. Descriptive name.
int32_t Sce_InitNodeList64()
{
    const uint32_t base = kData_Node_836100;
    at<uint32_t>(kData_Word_836500) = base;
    uint32_t next = base + 0x400u;
    uint32_t node = base + 0x3f0u;
    for (int32_t counter = 0x3f; counter >= 0; --counter)
    {
        at<uint32_t>(node) = next;
        node -= 0x10u;
        next -= 0x10u;
    }
    at<uint32_t>(base + 0x3f0u) = 0;
    return 0;
}

// orig zettai 0x00249658, mugen-1 0x00263258, mugen-2 0x0024b108, eigou-1 0x0026ffd0, eigou-2 0x002642c8; cluster C05158
// _sceVu0ecossin (SDK symbol match): a VU0-register subroutine of the sceVu0RotMatrix* functions. Input: vf6.x = t and a3
// (whole register; non-zero gives the cosine the negative sign). Output: vf4.x = +-sqrt(1 - s*s) and vf4.y = s, the odd
// polynomial of t with the four coefficients at kData_Vu0SinCoefs; vf5 = 0, vf6..vf8 and Q as the original leaves them. a0-a2
// are not read; t0 is left holding the coefficient table address (low 64 bits; upper 64 bits kept), as the original's
// lui/addiu leaves it. The static helper of n5v_vu0.cpp computes the same vector state.
void _sceVu0ecossin(uint64_t a0, uint64_t a1, uint64_t a2, int64_t a3)
{
    recordLeafBranch(kAddr__sceVu0ecossin, a3 ? 0x58u : 0x60u);
    (void)a0;
    (void)a1;
    (void)a2;
    const Vec vf0 = vu0::reg(0);
    Vec vf5 = vu0::lqc2(kData_Vu0SinCoefs);
    Vec vf6 = vu0::reg(6);
    vf6 = vu0::mr32<W>(vf6, vf6);
    Vec vf4 = vu0::add<X>(vu0::reg(4), vf0, bc<vu0::x>(vf6));
    vf6 = vu0::mul<X>(vf6, vf6, vf6);
    vf4 = vu0::mul<YZW>(vf4, vf4, bc<vu0::x>(vf0));
    Vec vf8 = vu0::mul<XYZW>(vu0::reg(8), vf5, bc<vu0::w>(vf6));
    vf5 = vu0::sub<XYZW>(vf5, vf0, vf0);
    vf8 = vu0::mul<XYZW>(vf8, vf8, bc<vu0::x>(vf6));
    vf8 = vu0::mul<XYZ>(vf8, vf8, bc<vu0::x>(vf6));
    vf4 = vu0::add<X>(vf4, vf4, bc<vu0::w>(vf8));
    vf8 = vu0::mul<XY>(vf8, vf8, bc<vu0::x>(vf6));
    vf4 = vu0::add<X>(vf4, vf4, bc<vu0::z>(vf8));
    vf8 = vu0::mul<X>(vf8, vf8, bc<vu0::x>(vf6));
    vf4 = vu0::add<X>(vf4, vf4, bc<vu0::y>(vf8));
    vf4 = vu0::add<X>(vf4, vf4, bc<vu0::x>(vf8));
    vf4 = vu0::add<XY>(vf4, vf5, bc<vu0::x>(vf4));
    Vec vf7 = vu0::mul<X>(vu0::reg(7), vf4, vf4);
    vf7 = vu0::sub<W>(vf7, vf0, bc<vu0::x>(vf7));
    const float q = vu0::sqrt(vu0::lane<vu0::w>(vf7));
    vu0::setQ(q);
    vf7 = vu0::addq<X>(vf7, vf0, q);
    if (a3 != 0u)
        vf4 = vu0::sub<X>(vf4, vf5, bc<vu0::x>(vf7));
    else
        vf4 = vu0::add<X>(vf4, vf5, bc<vu0::x>(vf7));
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    // t0 = the coefficient table address (lui/addiu: a 64-bit write, the upper 64 bits of the register stay as they were)
    const __m128i oldT0 = ::ga2::gpr128(8);
    ::ga2::setGpr128(8, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(kData_Vu0SinCoefs)),
                                           _mm_unpackhi_epi64(oldT0, oldT0)));
}
GA2_END_DISC_NS
