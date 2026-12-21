// Wave t145, game: C01160 (which of four keys the dispatcher answers), C01758 (clears six slot objects of the owner), C02076 (the
// timed state machine step with two virtual calls) and C00988 (CGalaxyAngel2::vfn_1, the deleting destructor). Names are
// descriptive except C00988 (vtable name, db/vtables.tsv); every number that differs between the discs is a data address or taken
// from the disc's listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t145.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x146600, mugen-1 0x149378, mugen-2 0x146e68, eigou-1 0x14a410, eigou-2 0x149ee8; cluster C01160
// descriptive name: asks Common_DispatchKeyToObjects_C00361(self, key) for the keys 1, 2, 4 and 3 in that order and returns the
// first one that answers non-zero as 0, 2, 1 and 3 (the key order and the answers differ); -1 when none does. Frame 0x20: s0 +0,
// s1 +8, ra +0x10.
int32_t Game_WhichDispatchKey_C01160(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    if (Common_DispatchKeyToObjects_C00361(self, 1) != 0)
        return 0;
    if (Common_DispatchKeyToObjects_C00361(self, 2) != 0)
        return 2;
    if (Common_DispatchKeyToObjects_C00361(self, 4) != 0)
        return 1;
    if (Common_DispatchKeyToObjects_C00361(self, 3) != 0)
        return 3;
    return -1;
}

// orig zettai 0x166028, mugen-1 0x170638, mugen-2 0x167ac8, eigou-1 0x174308, eigou-2 0x171158; cluster C01758
// descriptive name: Common_ReplaceSlotObject_C00464([[kData_Ptr_C01758_Owner_t145] + 0xc], index, 0) for the indices 0 .. 5; the
// owner pointer and its word +0xc are read again before every call. Frame 0x10: s0 +0, ra +8.
void Game_ClearSixSlotObjects_C01758()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    for (int32_t index = 0; index < 6; ++index)
    {
        const uint32_t owner = at<uint32_t>(kData_Ptr_C01758_Owner_t145);
        Common_ReplaceSlotObject_C00464(gptr<void>(at<uint32_t>(owner + 0xCu)), index, gptr<void>(0u));
    }
}

namespace
{
    // The object word offsets of C02076 (state, sub object, time, and the two words cleared when the time is up).
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kState = 0x970u, kSub = 0x624u, kTime = 0x9C4u, kClearA = 0x338u, kClearB = 0x9C0u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kState = 0xA50u, kSub = 0x684u, kTime = 0xAB4u, kClearA = 0x378u, kClearB = 0xAB0u;
#else
    constexpr uint32_t kState = 0xB50u, kSub = 0x764u, kTime = 0xBB4u, kClearA = 0x398u, kClearB = 0xBB0u;
#endif
}

// orig zettai 0x17af68, mugen-1 0x185c78, mugen-2 0x17ca08, eigou-1 0x189b98, eigou-2 0x186798; cluster C02076
// descriptive name: when the state word is 3 the sub object's vtable entry +0x38 (halfword adjustment, function at +4; called with
// the adjusted object and the sub object) is asked, and when its whole v0 is zero the state word is cleared and the entry +0x28
// is called (adjusted object, a1 = 0, a2 = the sub object, read again). Then dt is added to the float time word; when the limit
// kData_Float_C02076_Limit_t145 is not above the new time, the two words kClearA / kClearB are cleared. The original keeps dt in f20
// and saves the caller's f20 at +0x10 of its 0x20 byte frame (s0 +0, ra +8).
void Game_StepTimedState_C02076(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    auto *ctx = ::ga2::g_env.ctx;
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, std::bit_cast<uint32_t>(ctx->f[20]));
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt; // mov.s f20, f12
    if (field<uint32_t>(self, kState) == 3u)
    {
        const uint32_t sub = field<uint32_t>(self, kSub); // a1
        const uint32_t first = at<uint32_t>(sub) + 0x38u;
        const int16_t firstAdjust = at<int16_t>(first);
        const uint64_t answer = ::ga2::call<uint64_t(gptr<void>, gptr<void>)>(
            at<uint32_t>(first + 4u), gptr<void>(sub + static_cast<uint32_t>(static_cast<int32_t>(firstAdjust))), gptr<void>(sub));
        if (answer == 0u)
        {
            const uint32_t again = field<uint32_t>(self, kSub); // a2
            field<uint32_t>(self, kState) = 0u;
            const uint32_t second = at<uint32_t>(again) + 0x28u;
            const int16_t secondAdjust = at<int16_t>(second);
            ::ga2::call<uint64_t(gptr<void>, uint64_t, gptr<void>)>(
                at<uint32_t>(second + 4u), gptr<void>(again + static_cast<uint32_t>(static_cast<int32_t>(secondAdjust))), 0u, gptr<void>(again));
        }
    }
    const float time = field<float>(self, kTime) + ctx->f[20];
    field<float>(self, kTime) = time;
    const float limit = at<float>(kData_Float_C02076_Limit_t145);
    if (limit <= time) // c.le.s f1, f0
    {
        field<uint32_t>(self, kClearA) = 0u;
        field<uint32_t>(self, kClearB) = 0u;
    }
    ctx->f[20] = savedF20; // lwc1 f20, 0x10(sp)
}

// orig zettai 0x13a128, mugen-1 0x13acc8, mugen-2 0x13a950, eigou-1 0x13ae28, eigou-2 0x13b9e0; cluster C00988
// CGalaxyAngel2::vfn_1 (vtable slot 1, RTTI name from db/vtables.tsv): the deleting destructor. Stores the vtable words
// kData_Vtbl_CGalaxyAngel2_t145 / kData_Vtbl_CGalaxyAngel2_Second_t145 at +0x14 / +0x18, releases the block of the word +0x1c with
// C00060 (then clears it), runs CGameFrame::vfn_1(self, 0) and with bit 0 of flags tail-calls C00060(self). The result is that
// C00060's v0, else 0 (the andi result). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t CGalaxyAngel2_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        const uint32_t block = field<uint32_t>(self, 0x1Cu); // a2
        field<uint32_t>(self, 0x14u) = kData_Vtbl_CGalaxyAngel2_t145;
        field<uint32_t>(self, 0x18u) = kData_Vtbl_CGalaxyAngel2_Second_t145;
        if (block != 0u)
        {
            C00060(gptr<void>(block));
            field<uint32_t>(self, 0x1Cu) = 0u;
        }
        CGameFrame_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
GA2_END_DISC_NS
