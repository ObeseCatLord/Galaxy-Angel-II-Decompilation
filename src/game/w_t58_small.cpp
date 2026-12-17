// Small routines of the game proper (wave t58): a word set by mode (C01171), the axis / angle set-up of a large object (C01928),
// the cubic Bezier point through the VU0 (C03053), the packing of four string slots into records (C03558), four reference
// replacements (C06754) and the Cg list reset (C07021, C07022). Names are descriptive (no symbols); every number that differs
// between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t58.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW and used as a whole 64-bit argument register.
    [[maybe_unused]] uint64_t sx(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
    [[maybe_unused]] inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001496d0, eigou-1 0x0014a7c8, eigou-2 0x0014a298; cluster C01171
// By the mode (a whole 64-bit register): 0 stores Game_GetWord1F0(other) in the word +0x94 of self (+0x7c on eigou-1, +0x44 on
// eigou-2) and returns it, 1 stores -1 and returns -1, anything else does nothing and returns 1 (the value the listing leaves in v0).
uint32_t Game_SetWordByMode_C01171(gptr<void> self, gptr<void> other, int64_t mode)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kWord = 0x94;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWord = 0x7C;
#else
    constexpr uint32_t kWord = 0x44;
#endif
    if (mode == 1)
    {
        field<uint32_t>(self, kWord) = 0xFFFFFFFFu;
        return 0xFFFFFFFFu;
    }
    if (mode < 2 && mode == 0)
    {
        const uint32_t value = Game_GetWord1F0(other);
        field<uint32_t>(self, kWord) = value;
        return value;
    }
    return 1u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0017f948; cluster C01928
// Sets up the axis (4 floats at +0x190) and the angle of a large object: when the first float of `axis` equals the program's float
// kData_Float_C01928 the angle becomes random, (float)(int)Axl_NextRandomFromGlobalState() / 2147483520.0f * pi * 2 - pi (pi =
// 0x40490fda), else the 16 bytes of `axis` are copied to +0x190. Then Game_ResetLargeObject_C01917(self), +0x1a0 = sin(angle),
// +0x1a4 = 0, +0x1a8 = cos(angle), the matrix at +0x870 is rotated about Y by the angle (sceVu0RotMatrixY, in place) and the words
// +0x3ec and +0x350 are set to 1. Returns 1 (the value the listing leaves in v0).
uint32_t Game_InitLargeObjectAxisAngle_C01928(gptr<void> self, gptr<void> axis, float angle)
{
    if (field<float>(axis, 0) == at<float>(kData_Float_C01928))
    {
        const uint32_t raw = Axl_NextRandomFromGlobalState();
        float f1 = static_cast<float>(static_cast<int32_t>(raw)); // mtc1, cvt.s.w
        const float f0 = fbits(0x4EFFFFFFu);
        const float f2 = fbits(0x40490FDAu);
        f1 = ::ga2::fdivS(f1, f0);
        f1 = f1 * f2;
        f1 = f1 + f1;
        angle = f1 - f2;
    }
    else
        ::ga2::store128(self.addr + 0x190u, ::ga2::load128(axis.addr));
    Game_ResetLargeObject_C01917(self);
    const float sine = Libc_sinf(angle);
    field<uint32_t>(self, 0x1A4) = 0u;
    field<float>(self, 0x1A0) = sine;
    const float cosine = Libc_cosf(angle);
    field<float>(self, 0x1A8) = cosine;
    const gptr<float> matrix(self.addr + 0x870u);
    sceVu0RotMatrixY(matrix, matrix, angle);
    field<uint32_t>(self, 0x3EC) = 1u;
    field<uint32_t>(self, 0x350) = 1u;
    return 1u;
}
#endif

// orig zettai 0x001c8258, mugen-1 0x001cc900, mugen-2 0x001c9cf8, eigou-1 0x001d3f80, eigou-2 0x001cd498; cluster C03053
// The point of a cubic Bezier curve at t (f12) through the four control vectors p0..p3 (a1, a2, a3, t0; the first argument a0 is
// not used): the Bernstein weights (1-t)^3, 3(1-t)^2 t, 3(1-t)t^2 and t^3 (computed in the listing's order as single precision
// products) scale the vectors (vmulx, all four lanes) and the three adds go to `out` (t1). The original goes through its own
// stack frame; the vectors are taken directly. Leaves vf4 = the sum and vf5 = the last scaled vector.
void Game_CubicBezierPoint_C03053(gptr<void> unusedA0, gptr<void> p0, gptr<void> p1, gptr<void> p2, gptr<void> p3,
                                  gptr<void> out, float t)
{
    (void)unusedA0;
    const float u = fbits(0x3F800000u) - t; // 1 - t
    const float w0 = (u * u) * u;
    float f1 = fbits(0x40400000u);         // 3.0f
    f1 = u * f1;
    const float w1 = (f1 * u) * t;
    f1 = f1 * t;
    f1 = f1 * t;
    const float w2 = f1;
    const float w3 = (t * t) * t;
    auto scaled = [](gptr<void> p, float w) {
        const vu0::Vec vf4 = vu0::lqc2(p.addr);
        const vu0::Vec vf5 = vu0::qmtc2AfterMfc1(w, 25); // mfc1 $t9, $f; qmtc2.ni $t9, $vf5
        return vu0::mul<vu0::XYZW>(vf4, vf4, vu0::bc<vu0::x>(vf5));
    };
    const vu0::Vec r0 = scaled(p0, w0);
    const vu0::Vec r1 = scaled(p1, w1);
    const vu0::Vec r2 = scaled(p2, w2);
    const vu0::Vec r3 = scaled(p3, w3);
    vu0::Vec sum = vu0::add<vu0::XYZW>(r0, r0, r1);
    sum = vu0::add<vu0::XYZW>(sum, sum, r2);
    sum = vu0::add<vu0::XYZW>(sum, sum, r3);
    vu0::sqc2(out.addr, sum);
    vu0::set(4, sum);
    vu0::set(5, r3);
}

// orig zettai 0x001dd110, mugen-1 0x001f5798, mugen-2 0x001debb8, eigou-1 0x001ffbe8, eigou-2 0x001f6378; cluster C03558
// Packs the string slots of self (four slots of 0xa0 bytes from +0x70, the slot object pointer at slot - 0x20 and the string at
// the slot) into records of `out` from out + 4: for each slot whose object has Game_IsWord1C08Zero == 0 a record of the slot
// number (byte), the byte at slot - 8 (+1), the length + 1 (halfword +2), the words at slot - 4 (+4), slot - 0x1c (+8) and
// slot - 0x18 (+0xc) and the string with its terminator (+0x10); the next record starts at the record's length + 0x13 rounded
// down to a multiple of 4. The number of records is stored at out when it is not zero. Returns 0 (the slti the listing ends on).
uint32_t Game_PackStringSlotRecords_C03558(gptr<void> self, gptr<void> out)
{
    uint32_t record = out.addr + 4u;
    uint32_t slot = self.addr + 0x70u;
    uint32_t count = 0u;
    for (uint32_t i = 0; i < 4u; ++i, slot += 0xA0u)
    {
        if (Game_IsWord1C08Zero(gptr<void>(at<uint32_t>(slot - 0x20u))) != 0u)
            continue;
        ++count;
        const uint32_t length = Libc_strlen(gptr<const char>(slot));
        at<uint8_t>(record) = static_cast<uint8_t>(i);
        const uint32_t size = length + 1u;
        const uint8_t flag = at<uint8_t>(slot - 8u);
        at<uint16_t>(record + 2u) = static_cast<uint16_t>(size);
        at<uint8_t>(record + 1u) = flag;
        const uint32_t w1c = at<uint32_t>(slot - 0x1Cu);
        const uint32_t w4 = at<uint32_t>(slot - 4u);
        at<uint32_t>(record + 8u) = w1c;
        at<uint32_t>(record + 4u) = w4;
        const uint32_t w18 = at<uint32_t>(slot - 0x18u);
        at<uint32_t>(record + 0xCu) = w18;
        Libc_memcpy(gptr<void>(record + 0x10u), gptr<const void>(slot), size & 0xFFFFu);
        record += (static_cast<uint32_t>(at<uint16_t>(record + 2u)) + 0x13u) & ~3u;
    }
    if (count != 0u)
        at<uint32_t>(out.addr) = count;
    return 0u;
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00147348, mugen-1 0x0014a180, mugen-2 0x00147bf0, eigou-2 0x0014ad48; cluster C06754
// Four reference replacements on the object at +4 (first argument): for i = 0..3 the target is the word at +0x20 + 4i and the
// value is the word at +0x40 + 0x10 i when the word +8 is non-zero and the word +0x8c equals i, else the table word at
// +0x3c + 4 * (4i + the word at +0x7c + 4i). (mugen-2 has these at +0x3c, +0x38 and +0x78 / +0x88 instead of +0x40, +0x3c, +0x7c
// / +0x8c.) Returns 0 (the slti the listing ends on).
uint32_t Game_ReplaceFourReferences_C06754(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kValues = 0x3C, kTable = 0x38, kIndex = 0x78, kPick = 0x88;
#else
    constexpr uint32_t kValues = 0x40, kTable = 0x3C, kIndex = 0x7C, kPick = 0x8C;
#endif
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t a0 = field<uint32_t>(self, 4);
        const uint32_t a1 = field<uint32_t>(self, 0x20u + 4u * i);
        uint32_t a2;
        if (field<uint32_t>(self, 8) != 0u && field<int32_t>(self, kPick) == static_cast<int32_t>(i))
            a2 = field<uint32_t>(self, kValues + 0x10u * i);
        else
        {
            const uint32_t index = field<uint32_t>(self, kIndex + 4u * i);
            a2 = field<uint32_t>(self, kTable + (((4u * i + index) << 2)));
        }
        Common_ReplaceReference_C00617(sx(a0), sx(a1), sx(a2));
    }
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    // The body of C07021 and C07022 (identical listings).
    uint32_t resetCgListsAndTime(gptr<void> self)
    {
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0x60u), 0);
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0x84u), 0);
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0xACu), 0);
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0xD0u), 0);
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0xF4u), 0);
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0x118u), 0);
        const gptr<void> holder(at<uint32_t>(kData_GameHolder_t58));
        const uint32_t enabled = field<uint32_t>(holder, 0x5F8);
        if (enabled == 0u)
            return 0u;
        field<uint32_t>(self, 0x140) = 0x43900000u;
        field<uint32_t>(self, 0x144) = 0x43500000u;
        field<uint32_t>(self, 0xA8) = 0u;
        const uint32_t manager = Game_GetWord458(holder);
        const uint32_t row = field<uint32_t>(self, 0x88) + (field<uint32_t>(self, 0x94) << 2);
        const uint32_t object = at<uint32_t>(row);
        return Cg_SetTime(field<float>(self, 0xA8), gptr<void>(manager), gptr<void>(object));
    }
}

// orig zettai 0x001a8fa0, mugen-2 0x001aaa40; cluster C07021
// Hides the six Cg lists of self (+0x60, +0x84, +0xac, +0xd0, +0xf4, +0x118; Game_SetCgListVisibleW458 with 0) and, when the
// holder word +0x5f8 is non-zero, stores 288.0f / 208.0f (0x43900000, 0x43500000) in +0x140 / +0x144, clears +0xa8 and sets the
// time of the Cg object chosen by the list +0x88 and the index +0x94 on the manager Game_GetWord458(holder) to the float +0xa8
// (Cg_SetTime). Returns the Cg_SetTime value, else 0.
uint32_t Game_ResetCgListsAndTime_C07021(gptr<void> self)
{
    return resetCgListsAndTime(self);
}

// orig zettai 0x001a9078, mugen-2 0x001aab18; cluster C07022
// The same body as Game_ResetCgListsAndTime_C07021 (its twin in the link order).
uint32_t Game_ResetCgListsAndTime_C07022(gptr<void> self)
{
    return resetCgListsAndTime(self);
}
#endif
GA2_END_DISC_NS
