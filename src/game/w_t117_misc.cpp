// Wave t117, game: C04060 (sets a flag bit and notifies the lazily created manager), C02167 (a scene object reset; not on zettai and mugen-2), C01518 (starts the CG object of a slot and calls its
// callback) and C01939 (the angle between two object floats, wrapped into (-pi, pi]). No symbols: the names are descriptive.
// Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t117.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using ::ga2::store;

    // The whole 64-bit register of the call being served (the value the original saves with sd).
    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
    // The bits of floating register f<number> of the call being served (swc1).
    uint32_t freg(unsigned number)
    {
        const float value = ::ga2::g_env.ctx->f[number];
        uint32_t bits;
        __builtin_memcpy(&bits, &value, 4);
        return bits;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0018c8a0, eigou-1 0x00191f50, eigou-2 0x0018d3c0; cluster C02167 (not on zettai, mugen-2)
// Descriptive name: resets a scene object: the word at the state offset = 9, four words = 0, the self pointer stored in the object,
// and when Game_IsWord16COneOrConst answers non-zero the word at the last offset = 0. The flag word at +0x3c gets bit 0 unless the
// word at +0x16c equals the disc's constant (mugen-1, eigou-2: 10; eigou-1: 20) and the word at the check offset is 0 (mugen-1,
// eigou-2: +0x71c, eigou-1: +0x7fc). v0 is what the listing leaves in it: the new flag word (sign-extended) when it is set,
// else the zero read from the check word. Frame 0x10: s0 at +0, ra at +8.
int32_t Game_ResetSceneObject_C02167(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x354u, kA = 0x3ECu, kB = 0x208u, kC = 0x35Cu, kSelf = 0x360u, kClear = 0xB74u, kMode = 20u, kCheck = 0x7FCu;
#else // mugen-1, eigou-2
    constexpr uint32_t kState = 0x334u, kA = 0x3BCu, kB = 0x204u, kC = 0x33Cu, kSelf = 0x340u, kClear = 0xA74u, kMode = 10u, kCheck = 0x71Cu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    field<uint32_t>(self, kState) = 9u;
    field<uint32_t>(self, 0x1B8u) = 0u;
    field<uint32_t>(self, kA) = 0u;
    field<uint32_t>(self, kB) = 0u;
    field<uint32_t>(self, kC) = 0u;
    field<uint32_t>(self, kSelf) = self.addr;
    if (Game_IsWord16COneOrConst(self) != 0u)
        field<uint32_t>(self, kClear) = 0u;
    if (field<uint32_t>(self, 0x16Cu) == kMode)
    {
        const int32_t check = field<int32_t>(self, kCheck);
        if (check == 0)
            return 0;
    }
    const uint32_t flags = field<uint32_t>(self, 0x3Cu) | 1u;
    field<uint32_t>(self, 0x3Cu) = flags;
    return static_cast<int32_t>(flags);
}
#endif

// orig zettai 0x00158658, mugen-1 0x0015eaa8, mugen-2 0x0015a0f0, eigou-1 0x00160b08, eigou-2 0x0015f4d8; cluster C01518
// Descriptive name: when Game_GetBit0OfWord6C is set: Cg_Start(0.0f, the manager at +0x48, the object at +0x50, 2) (the listing also
// loads a3 = t0 = 0, which the callee does not use), sets the flag word at +0x6c to (flags & ~9) | 0x10 and, when the callback
// word at +0x78 is not 0, calls it through jalr with (self, 4, the word at +0x7c). The whole a0 register is passed on to the
// callback. v0: 0 when the bit test fails, else the callback's result, or the new flag word (sign-extended) without a callback.
// Frame 0x10: s0 at +0, ra at +8.
uint64_t Game_StartCgSlotObject_C01518(uint64_t self)
{
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    const gptr<void> object(static_cast<uint32_t>(self));
    if (Game_GetBit0OfWord6C(object) == 0u)
        return 0u;
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(object, 0x48u)), gptr<void>(field<uint32_t>(object, 0x50u)), 2);
    const int32_t flags = static_cast<int32_t>((field<uint32_t>(object, 0x6Cu) & 0xfffffff6u) | 0x10u);
    field<int32_t>(object, 0x6Cu) = flags;
    const uint32_t callback = field<uint32_t>(object, 0x78u);
    if (callback == 0u)
        return static_cast<uint64_t>(static_cast<int64_t>(flags));
    return ::ga2::call<uint64_t(uint64_t, int32_t, int32_t)>(callback, self, 4, field<int32_t>(object, 0x7Cu));
}

// orig zettai 0x00171688, mugen-1 0x0017bff0, mugen-2 0x00173128, eigou-1 0x0017fe50, eigou-2 0x0017cb10; cluster C01939
// Descriptive name: the angle of the float pair at the object (zettai, mugen-2: +0x190 and +0x198; the others +0x1a0 and +0x1a8)
// as atan2(y, x) (Libc_Atan2fWrapper_C05484), turned into a fraction of a circle (/ 2pi), its fractional part (Libc_modff, the
// integer part is stored at the frame base) times 2pi, wrapped into (-pi, pi]: above pi subtract 2pi, else at or below -pi add 2pi.
// 2pi = 0x40c90fda and pi = 0x40490fda. The original keeps 2pi in f20 (saved at +0x18 of its 0x20 frame, ra at +0x10).
float Game_AngleOfFloatPair_C01939(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kY = 0x190u, kX = 0x198u;
#else
    constexpr uint32_t kY = 0x1A0u, kX = 0x1A8u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr() + 0x18u, freg(20u));
    store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    const float twoPi = floatFromBits(0x40C90FDAu);
    const float x = field<float>(self, kX);
    const float y = field<float>(self, kY);
    const float angle = Libc_Atan2fWrapper_C05484(y, x);
    float f = Libc_modff(::ga2::fdivS(angle, twoPi), gptr<float>(frame.addr())) * twoPi;
    if (floatFromBits(0x40490FDAu) < f)
        f = f - twoPi;
    else if (f <= floatFromBits(0xC0490FDAu))
        f = f + twoPi;
    return f;
}

// orig zettai 0x001fed68, mugen-1 0x00218408, mugen-2 0x00200810, eigou-1 0x00225008, eigou-2 0x00219478; cluster C04060
// Descriptive name: sets bit 0 of the word at +0x48 of the object (the whole register `on` non-zero: set, else clear) when it
// differs from Game_GetBit0OfWord48Dup's result (compared as whole registers, so an `on` with upper bits never matches), then
// creates the singleton of the pointer variable kData_Ptr_RmbInfoWinMgr_C04060 if it is 0 (the same lazily created object as
// C03665 and C03802: C00059 of 0x84 bytes, 0x88 on mugen-1 and both eigou discs, then Game_InitObject2D6308, then the
// variable) and runs Game_SetFlag8AndRefresh_C03964 on it with (singleton, on). Nothing is returned (v0 is scratch). Frame 0x20:
// s0 at +0, s1 at +8, s2 at +0x10, ra at +0x18.
void Game_SetBit0AndNotifyMgr_C04060(gptr<void> self, uint64_t on)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t kSize = 0x84u;
#else
    constexpr uint64_t kSize = 0x88u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(17u));
    store<uint64_t>(frame.addr() + 0x10u, reg(18u));
    store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    if (static_cast<uint64_t>(Game_GetBit0OfWord48Dup(self)) == on)
        return;
    const uint32_t word = field<uint32_t>(self, 0x48u);
    field<uint32_t>(self, 0x48u) = (on != 0u) ? (word | 1u) : (word & 0xfffffffeu);
    uint32_t object = at<uint32_t>(kData_Ptr_RmbInfoWinMgr_C04060);
    if (object == 0u)
    {
        object = C00059(kSize).addr;
        Game_InitObject2D6308(gptr<void>(object));
        at<uint32_t>(kData_Ptr_RmbInfoWinMgr_C04060) = object;
    }
    Game_SetFlag8AndRefresh_C03964(gptr<void>(object), on);
}

GA2_END_DISC_NS
