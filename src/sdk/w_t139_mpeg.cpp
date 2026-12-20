// Wave t139, sdk: libmpeg _getAllRefs (C05291, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t139.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    // sra by one on the sign-extended word (the listing's 32-bit arithmetic shift of a loaded word)
    uint64_t half(uint64_t loaded) { return widen(static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(loaded)) >> 1)); }
}

// orig zettai 0x002538e8, mugen-1 0x0026d4e8, mugen-2 0x00255398, eigou-1 0x0027a268, eigou-2 0x0026e558; cluster C05291
// libmpeg _getAllRefs (SDK symbol database match): for one macroblock's motion vectors (a1 / a2 / t3 are the callbacks' state passed to every
// call, t1 and t2 two word vectors of the vectors and the field selects, t0 the prediction mode 1 .. 3, a3 the flag word: bit 3 = luma,
// bit 2 = chroma) it asks Mpeg_getRef0 (C05293) for the prediction descriptors of the context a0, choosing the reference pictures
// (+0x1c8 luma, +0x1cc chroma, the four words +0x1d8 / +0x1e8 / +0x1dc / +0x1ec) from the picture structure word +0x184 (3 = frame, 2 =
// bottom field) and the reference state (+0x160, +0x130); mode 3 first runs _dualPrimeVector (C05290) on the frame at +0x20. A mode that
// the structure does not support goes to _sceMpegError1 (C05289) with one of three format strings. The slot counter of the current row
// (+0x6cc of row +0x820 * 0x140) is cleared first. Void. Frame 0xf0: outgoing words +0 / +8 / +0x10 / +0x18, the dual prime result +0x20,
// the four reference words +0x30, a3 +0x40, s0 +0x50 .. ra +0xe0.
// UNVERIFIED: the error calls (C05289) get a3 .. t3 as the listing's register state would be if the callees preserved the argument
// registers (the recompiled originals run in between); only the first two are reached by well-formed streams.
void Mpeg_getAllRefs_C05291(uint64_t ctx64, uint64_t a1, uint64_t a2, uint64_t a3, int64_t mode, uint64_t t1, uint64_t t2, uint64_t t3)
{
    ::ga2::GuestFrame frame(0xF0u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0xD0u, gpr(30u));
    ::ga2::store<uint64_t>(sp + 0xB0u, gpr(22u));
    ::ga2::store<uint64_t>(sp + 0xA0u, gpr(21u));
    ::ga2::store<uint64_t>(sp + 0x90u, gpr(20u));
    ::ga2::store<uint64_t>(sp + 0x80u, gpr(19u));
    ::ga2::store<uint64_t>(sp + 0x70u, gpr(18u));
    ::ga2::store<uint64_t>(sp + 0x60u, gpr(17u));
    ::ga2::store<uint64_t>(sp + 0xE0u, gpr(31u));
    ::ga2::store<uint64_t>(sp + 0x50u, gpr(16u));
    ::ga2::store<uint64_t>(sp + 0xC0u, gpr(23u));
    const gptr<void> ctx(static_cast<uint32_t>(ctx64));
    const uint32_t c = ctx.addr; // s1
    const uint32_t s2 = static_cast<uint32_t>(t1);
    const uint32_t fp = static_cast<uint32_t>(t2);
    const uint64_t s5 = a1, s6 = a2;
    const int64_t s4 = mode;
    uint64_t s0 = 0u;
    // the argument registers a3 and t0 .. t3 as the listing last set them (see the UNVERIFIED note)
    uint64_t rA3 = a3, rT0 = static_cast<uint64_t>(mode), rT1 = t1, rT2 = t2, rT3 = t3;
    const auto lw = [](uint32_t address) { return widen(at<uint32_t>(address)); };
    const auto stackWord = [&](uint32_t offset, uint64_t value) { ::ga2::store<uint32_t>(sp + offset, static_cast<uint32_t>(value)); };
    // jal func_254240 (Mpeg_getRef0): a0 = context, a1 .. a3, t0 .. t3, the stack words +0, +8, +0x10, +0x18
    const auto ref = [&](uint64_t pa1, uint64_t pa2, uint64_t pa3, uint64_t pt0, uint64_t pt1, uint64_t pt2, uint64_t pt3, uint64_t w0, uint64_t w8,
                         uint64_t w10, uint64_t w18) {
        stackWord(0u, w0);
        stackWord(8u, w8);
        stackWord(0x10u, w10);
        stackWord(0x18u, w18);
        rA3 = pa3;
        rT0 = pt0;
        rT1 = pt1;
        rT2 = pt2;
        rT3 = pt3;
        Mpeg_getRef0(ctx, gptr<void>(static_cast<uint32_t>(pa1)), static_cast<int32_t>(pa2), static_cast<int32_t>(pa3), static_cast<int32_t>(pt0),
                     static_cast<int32_t>(pt1), static_cast<int32_t>(pt2), static_cast<int32_t>(pt3), static_cast<int32_t>(w0),
                     static_cast<int32_t>(w8), static_cast<int32_t>(w10), static_cast<int32_t>(w18));
    };
    // jal func_253720 (_sceMpegError1): a0 = context, a1 = the format string, a2 = the mode, a3 .. t3 as left
    const auto error = [&](uint32_t format) {
        (void)_sceMpegError1(ctx64, widen(format), static_cast<uint64_t>(s4), rA3, rT0, rT1, rT2, rT3);
    };

    stackWord(0x40u, a3); // sw $a3, 0x40($sp)
    const int32_t row = at<int32_t>(c + 0x820u);
    const uint64_t t4 = a3 & 8u;
    at<uint32_t>(c + static_cast<uint32_t>(row) * 0x140u + 0x6CCu) = 0u;
    const bool runFirst = t4 != 0u || lw(c + 0x160u) == 2u;
    if (runFirst)
    {
        const uint64_t v184 = lw(c + 0x184u);
        if (v184 == 3u)
        {
            if (s4 == 2 || t4 == 0u)
            {
                // luma only: reference +0x1c8, vector (+0 / +4 of t1)
                const uint64_t v0 = lw(s2), v1 = lw(s2 + 4u);
                ref(lw(c + 0x1C8u), 0u, 0u, 0u, 0x10u, s5, s6, v0, v1, 0u, 0u);
            }
            else if (s4 == 1)
            {
                ref(lw(c + 0x1C8u), lw(fp), 0u, 0u, 8u, s5, s6, lw(s2), half(lw(s2 + 4u)), static_cast<uint64_t>(s4), 0u);
                ref(lw(c + 0x1C8u), lw(fp + 8u), 1u, 0u, 8u, s5, s6, lw(s2 + 0x10u), half(lw(s2 + 0x14u)), static_cast<uint64_t>(s4), 0u);
            }
            else if (s4 == 3)
            {
                rA3 = lw(s2);
                rT0 = half(lw(s2 + 4u));
                _dualPrimeVector(ctx, gptr<void>(sp + 0x20u), gptr<void>(static_cast<uint32_t>(t3)), static_cast<int64_t>(lw(s2)),
                                 static_cast<int64_t>(half(lw(s2 + 4u))));
                ref(lw(c + 0x1C8u), 0u, 0u, 0u, 8u, s5, s6, lw(s2), half(lw(s2 + 4u)), 1u, 0u);
                ref(lw(c + 0x1C8u), 1u, 0u, 0u, 8u, s5, s6, lw(sp + 0x20u), lw(sp + 0x24u), 1u, 1u);
                ref(lw(c + 0x1C8u), 1u, 1u, 0u, 8u, s5, s6, lw(s2), half(lw(s2 + 4u)), 1u, 0u);
                ref(lw(c + 0x1C8u), 0u, 1u, 0u, 8u, s5, s6, lw(sp + 0x28u), lw(sp + 0x2Cu), 1u, 1u);
            }
            else
            {
                rA3 = a3;
                error(kData_Str_C05291_Error1_t139);
            }
        }
        else
        {
            // the picture is a field (+0x184 == 2: s7 = 1) or not 3: the four reference words go to the frame
            const uint64_t s7 = v184 == 2u ? 1u : 0u;
            rA3 = lw(c + 0x1D8u);
            stackWord(0x30u, lw(c + 0x1D8u));
            stackWord(0x34u, lw(c + 0x1E8u));
            stackWord(0x38u, lw(c + 0x1DCu));
            stackWord(0x3Cu, lw(c + 0x1ECu));
            uint64_t s3 = 0u;
            if (lw(c + 0x160u) == 2u && lw(c + 0x130u) != 0u)
                s3 = (s7 ^ lw(fp)) != 0u ? 1u : 0u;
            const auto refWord = [&](uint64_t index) { return lw(sp + 0x30u + static_cast<uint32_t>(index)); };
            if (s4 == 1 || t4 == 0u)
            {
                const uint64_t index = (lw(fp) << 2) + (s3 << 3);
                ref(refWord(index), 0u, 0u, 0u, 0x10u, s5, s6, lw(s2), lw(s2 + 4u), 0u, 0u);
            }
            else if (s4 == 2)
            {
                ref(refWord((lw(fp) << 2) + (s3 << 3)), 0u, 0u, 0u, 8u, s5, s6, lw(s2), lw(s2 + 4u), 0u, 0u);
                s3 = 0u;
                uint64_t v1;
                if (lw(c + 0x160u) == static_cast<uint64_t>(s4))
                {
                    v1 = lw(fp + 8u);
                    if (lw(c + 0x130u) != 0u)
                        s3 = (s7 ^ v1) != 0u ? 1u : 0u;
                }
                else
                    v1 = lw(fp + 8u);
                const uint64_t index = (v1 << 2) + (s3 << 3);
                ref(refWord(index), 0u, 0u, 8u, 8u, s5, s6, lw(s2 + 0x10u), lw(s2 + 0x14u), 0u, 0u);
            }
            else if (s4 == 3)
            {
                s3 = lw(c + 0x130u) == 0u ? 0u : 1u;
                rA3 = lw(s2);
                rT0 = lw(s2 + 4u);
                _dualPrimeVector(ctx, gptr<void>(sp + 0x20u), gptr<void>(static_cast<uint32_t>(t3)), static_cast<int64_t>(lw(s2)),
                                 static_cast<int64_t>(lw(s2 + 4u)));
                ref(refWord(s7 << 2), 0u, 0u, 0u, 0x10u, s5, s6, lw(s2), lw(s2 + 4u), 0u, 0u);
                const uint64_t v1 = s3 << 3;
                const uint64_t v0 = s7 != 0u ? v1 : v1 + 4u;
                ref(refWord(v0), 0u, 0u, 0u, 0x10u, s5, s6, lw(sp + 0x20u), lw(sp + 0x24u), 0u, 1u);
            }
            else
            {
                error(kData_Str_C05291_Error2_t139);
            }
        }
        s0 = 1u;
    }
    // the chroma part
    if ((static_cast<uint32_t>(lw(sp + 0x40u)) & 4u) == 0u)
        return;
    if (lw(c + 0x184u) == 3u)
    {
        if (s4 == 2)
        {
            ref(lw(c + 0x1CCu), 0u, 0u, 0u, 0x10u, s5, s6, lw(s2 + 8u), lw(s2 + 0xCu), 0u, s0);
        }
        else
        {
            ref(lw(c + 0x1CCu), lw(fp + 4u), 0u, 0u, 8u, s5, s6, lw(s2 + 8u), half(lw(s2 + 0xCu)), 1u, s0);
            ref(lw(c + 0x1CCu), lw(fp + 0xCu), 1u, 0u, 8u, s5, s6, lw(s2 + 0x18u), half(lw(s2 + 0x1Cu)), 1u, s0);
        }
        return;
    }
    if (s4 == 1)
    {
        const uint64_t a1w = lw(fp + 4u) == 0u ? lw(c + 0x1DCu) : lw(c + 0x1ECu);
        ref(a1w, 0u, 0u, 0u, 0x10u, s5, s6, lw(s2 + 8u), lw(s2 + 0xCu), 0u, s0);
        return;
    }
    if (s4 == 2)
    {
        const uint64_t first = lw(fp + 4u) == 0u ? lw(c + 0x1DCu) : lw(c + 0x1ECu);
        ref(first, 0u, 0u, 0u, 8u, s5, s6, lw(s2 + 8u), lw(s2 + 0xCu), 0u, s0);
        const uint64_t second = lw(fp + 0xCu) == 0u ? lw(c + 0x1DCu) : lw(c + 0x1ECu);
        ref(second, 0u, 0u, 8u, 8u, s5, s6, lw(s2 + 0x18u), lw(s2 + 0x1Cu), 0u, s0);
        return;
    }
    error(kData_Str_C05291_Error3_t139);
}

GA2_END_DISC_NS
