// Wave t35, game: camera angle setup (cluster C02709).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig zettai 0x001abb08, mugen-1 0x001b9da0, mugen-2 0x001ad5a8, eigou-1 0x001bf808, eigou-2 0x001ba938; cluster C02709
// descriptive name: wraps the angles at self + 0x178 and + 0x17c into (-pi, pi] (fractional part of angle / 2pi by
// Libc_modff, times 2pi) into the globals kData_Float_2cd5c0 / kData_Float_2cd5c4, clears +0x160, +0x168 and +0x16c, stores the
// negated wrapped +0x17c angle at +0x164 and the float at +0x180 clamped to the range [lo, hi] of the object chain game
// -> +0x514 (+0x524 mugen-1/eigou-2, +0x5c4 eigou-1) -> +0x28 (floats at +0x7e0 / +0x7e4, +0x850 / +0x854 on mugen-1 and
// eigou-2, +0x940 / +0x944 on eigou-1) at +0x170, then sets kData_Word_7eb7b4 to 1 and clears the words kData_Word_2cd5d0,
// kData_Word_7eb7ac, kData_Word_7eb7b0 and kData_Word_2cd5c8.
void Game_SetupCameraAngles_C02709(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffChain = 0x524u, kOffLo = 0x850u, kOffHi = 0x854u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffChain = 0x5c4u, kOffLo = 0x940u, kOffHi = 0x944u;
#else
    constexpr uint32_t kOffChain = 0x514u, kOffLo = 0x7e0u, kOffHi = 0x7e4u;
#endif
    const float twoPi = floatFromBits(0x40C90FDAu);
    const float pi = floatFromBits(0x40490FDAu);
    ::ga2::GuestFrame frame(0x40);
    auto wrap = [&](float angle) {
        float f = Libc_modff(::ga2::fdivS(angle, twoPi), frame.ptr<float>(0)) * twoPi;
        if (pi < f)
            f = f - twoPi;
        else if (f <= -pi)
            f = f + twoPi;
        return f;
    };
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    const uint32_t chain = field<uint32_t>(game, kOffChain);
    const gptr<void> limits(field<uint32_t>(gptr<void>(chain), 0x28));
    at<float>(kData_Float_2cd5c0) = wrap(field<float>(self, 0x178));
    at<float>(kData_Float_2cd5c4) = wrap(field<float>(self, 0x17c));
    field<uint32_t>(self, 0x160) = 0u;
    const float third = wrap(field<float>(self, 0x17c));
    field<uint32_t>(self, 0x168) = 0u;
    field<uint32_t>(self, 0x16c) = 0u;
    const float f1 = field<float>(self, 0x180);
    field<float>(self, 0x164) = -third;
    const float lo = field<float>(limits, kOffLo);
    const float hi = field<float>(limits, kOffHi);
    field<float>(self, 0x170) = f1;
    if (f1 <= lo)
        field<float>(self, 0x170) = lo;
    else if (hi < f1)
        field<float>(self, 0x170) = hi;
    at<uint32_t>(kData_Word_7eb7b4) = 1u;
    at<uint32_t>(kData_Word_2cd5d0) = 0u;
    at<uint32_t>(kData_Word_7eb7ac) = 0u;
    at<uint32_t>(kData_Word_7eb7b0) = 0u;
    at<uint32_t>(kData_Word_2cd5c8) = 0u;
}

// orig zettai 0x001a6078, mugen-1 0x001b3a40, mugen-2 0x001a7b18, eigou-1 0x001b94f8, eigou-2 0x001b45d8; cluster C02644
// descriptive name: advances the blink phase (float at +0x11c, 0 .. 1) of the selection indicator by dt and shows or hides its
// Cg lists. The entry is the table word of the game object (index word +0x544; +0x554 mugen-1/eigou-2, +0x5fc eigou-1) via
// Game_GetTableWord174 / 178, kept at +0x120; its link word (+0x2fc; +0x340, +0x360) is the target. With no target, a target
// without the word at +0x364 (+0x3bc, +0x3ec) or without a positive word at +0x1d0 (+0x204, +0x208) or the target being the
// entry itself the phase is cleared. Otherwise a phase below 0.5 grows by dt (capped at 0.5) while the VU0 distance (vsqrt)
// of the positions at +0x180 (+0x190) is at most 5500.0, a phase from 0.5 on grows by dt (wrapping to 0 at 1.0) while the
// distance is at least 6500.0. Phase 0.5 shows the list at +0x84 and hides the one at +0xa8, any other phase the reverse
// (both hidden when cleared); the list at +0x60 is shown when the entry has the same two words, the lists at +0xcc and
// +0xf0 always. vf4, vf5 and Q are left as the original leaves them.
void Game_UpdateBlinkPhase_C02644(float dt, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffSel = 0x544u, kOffLink = 0x2fcu, kOffA = 0x364u, kOffB = 0x1d0u, kOffPos = 0x180u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffSel = 0x5fcu, kOffLink = 0x360u, kOffA = 0x3ecu, kOffB = 0x208u, kOffPos = 0x190u;
#else
    constexpr uint32_t kOffSel = 0x554u, kOffLink = 0x340u, kOffA = 0x3bcu, kOffB = 0x204u, kOffPos = 0x190u;
#endif
    namespace vu = ::ga2::vu0;
    auto setVis = [](gptr<void> list, int32_t flag) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListVisibleW458(list, flag);
#else
        Game_SetCgListVisible(list, flag);
#endif
    };
    // the distance between the positions of two objects as the original computes it on VU0
    auto distance = [&](uint32_t first, uint32_t second) {
        vu::Vec vf4 = vu::lqc2(first + kOffPos);
        vu::Vec vf5 = vu::lqc2(second + kOffPos);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        const float q = vu::sqrt(vu::lane<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(q);
        return q;
    };
    const gptr<void> s0(self.addr + 0x60u);
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t entry = Game_GetTableWord178(game, field<int32_t>(game, kOffSel));
#else
    const uint32_t entry = Game_GetTableWord174(game, field<int32_t>(game, kOffSel));
#endif
    const uint32_t target = field<uint32_t>(gptr<void>(entry), kOffLink);
    field<uint32_t>(s0, 0xc0) = entry;
    if (target == 0u || field<uint32_t>(gptr<void>(target), kOffA) == 0u || !(field<int32_t>(gptr<void>(target), kOffB) > 0) ||
        target == entry)
    {
        field<uint32_t>(s0, 0xbc) = 0u;
        setVis(gptr<void>(s0.addr + 0x24u), 0);
        setVis(gptr<void>(s0.addr + 0x48u), 0);
    }
    else
    {
        const float half = floatFromBits(0x3F000000u);
        float phase = field<float>(s0, 0xbc);
        const float f3 = phase;
        bool second = !(phase < half);
        if (!second)
        {
            // the target is at most 5500.0 away: the phase moves up towards 0.5
            const float q = distance(target, entry);
            if (!(q <= floatFromBits(0x45ABE000u)))
                second = true;
            else
            {
                phase = phase + dt;
                field<float>(s0, 0xbc) = phase;
                if (half <= phase)
                {
                    field<float>(s0, 0xbc) = half;
                    phase = half;
                }
            }
        }
        if (second && half <= f3)
        {
            const uint32_t entry2 = field<uint32_t>(s0, 0xc0);
            const uint32_t target2 = field<uint32_t>(gptr<void>(entry2), kOffLink);
            const float q = distance(target2, entry2);
            if (floatFromBits(0x45CB2000u) <= q)
            {
                phase = f3 + dt;
                field<float>(s0, 0xbc) = phase;
                if (floatFromBits(0x3F800000u) <= phase)
                {
                    field<uint32_t>(s0, 0xbc) = 0u;
                    phase = field<float>(s0, 0xbc);
                }
            }
        }
        if (phase == half)
        {
            setVis(gptr<void>(s0.addr + 0x24u), 0);
            setVis(gptr<void>(s0.addr + 0x48u), 1);
        }
        else
        {
            setVis(gptr<void>(s0.addr + 0x24u), 1);
            setVis(gptr<void>(s0.addr + 0x48u), 0);
        }
    }
    const uint32_t e = field<uint32_t>(s0, 0xc0);
    if (e == 0u || field<uint32_t>(gptr<void>(e), kOffA) == 0u || !(field<int32_t>(gptr<void>(e), kOffB) > 0))
        setVis(s0, 0);
    else
        setVis(s0, 1);
    setVis(gptr<void>(s0.addr + 0x6cu), 1);
    setVis(gptr<void>(s0.addr + 0x90u), 1);
}
GA2_END_DISC_NS
