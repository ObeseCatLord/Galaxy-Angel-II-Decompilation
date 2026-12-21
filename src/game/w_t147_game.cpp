// t147, game: the two-slot object list walks (C01095, C01097), the unit reset / follow-up vfunc (C02010, C02120), the timed clear of
// two queued trees (C02091) and the teardown of a holder object (C03065). Names are descriptive except the vtable hints
// (CUnitOldCrest::vfn_10, CUnitFriend::vfn_11 of the dossiers). Every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/data_addr_wave_t147.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    float loadFloat(uint32_t address) { return std::bit_cast<float>(::ga2::at<uint32_t>(address)); }
    void storeFloat(uint32_t address, float value) { ::ga2::at<uint32_t>(address) = std::bit_cast<uint32_t>(value); }
}

// orig zettai 0x0013f0d0, mugen-1 0x00141310, mugen-2 0x0013fc80, eigou-1 0x00140f20, eigou-2 0x00142140; cluster C01095
// Descriptive name. For the two object words at +8 and +0xc of the list the global kData_Ptr_C01095_List_t147 points to (the pointer
// is re-read every time), every set one is called through its vtable (the pointer at +0x18, slot 0x38: adjusted this at +0x38,
// function at +0x3c) with a0 = object + adjust, a1 = the object and f12 = dt; then Cg_UpdateAll(dt, the word at +0 of the list).
// The original keeps dt in f20 and saves the caller's f20 in the frame. Void. Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void Game_UpdateListedObjects_C01095(float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    auto *ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
    t115::spillFloat(frame, 0x18u, 20u);
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt;
    for (uint32_t index = 0u; index < 2u; ++index)
    {
        const uint32_t list = ::ga2::at<uint32_t>(kData_Ptr_C01095_List_t147);
        const uint32_t object = ::ga2::at<uint32_t>(list + 8u + index * 4u);
        if (object == 0u)
            continue;
        const t115::Slot slot = t115::slotIn(object, ::ga2::at<uint32_t>(object + 0x18u) + 0x38u);
        ::ga2::call<void(gptr<void>, gptr<void>, float)>(slot.function, gptr<void>(slot.self), gptr<void>(object), dt);
    }
    const uint32_t list = ::ga2::at<uint32_t>(kData_Ptr_C01095_List_t147);
    Cg_UpdateAll(dt, gptr<void>(::ga2::at<uint32_t>(list)));
    ctx = t115::context();
    ctx->f[20] = savedF20;
}

// orig zettai 0x0013f1f8, mugen-1 0x00141438, mugen-2 0x0013fda8, eigou-1 0x00141048, eigou-2 0x00142268; cluster C01097
// Descriptive name. The same two objects of the list as Game_UpdateListedObjects_C01095, called through slot 0x40 (adjusted this at
// +0x40, function at +0x44) of the vtable at +0x18 with a0 = object + adjust, a1 and a2 = the two arguments passed on whole and
// a3 = the object. Void. Frame 0x30: s0..s3 +0..+0x18, ra +0x20.
void Game_CallListedObjects_C01097(uint64_t arg1, uint64_t arg2)
{
    ::ga2::GuestFrame frame(0x30u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 31u);
    for (uint32_t index = 0u; index < 2u; ++index)
    {
        const uint32_t list = ::ga2::at<uint32_t>(kData_Ptr_C01095_List_t147);
        const uint32_t object = ::ga2::at<uint32_t>(list + 8u + index * 4u);
        if (object == 0u)
            continue;
        const t115::Slot slot = t115::slotIn(object, ::ga2::at<uint32_t>(object + 0x18u) + 0x40u);
        ::ga2::call<void(gptr<void>, uint64_t, uint64_t, gptr<void>)>(slot.function, gptr<void>(slot.self), arg1, arg2, gptr<void>(object));
    }
}

namespace
{
    // C02010 and C02120 are one body with other offsets and one more check on eigou-1 (the disc families A, B and C of
    // include/ga2/disc.h); every number is from that disc's listing.
    struct UnitLayout
    {
        uint32_t link, linkAlias, linkTail;  // the link word, the word before it, the word cleared last
        uint32_t clearA, clearB, clearC;     // cleared first, in this order
        uint32_t flag, clearD;               // the flag word (read before the stores) and the word cleared before the tail
        uint32_t check1, check2, count;      // in the linked unit: nonzero, nonzero (0 = none), and > 0 (signed)
        uint32_t slot;                       // vtable slot of the call on self
    };

    void resetOrCall(gptr<void> self, const UnitLayout &k)
    {
        ::ga2::GuestFrame frame(0x10u);
        t115::spill(frame, 0x00u, 31u);
        const uint32_t unit = ::ga2::field<uint32_t>(self, k.link);
        if (unit != 0u && ::ga2::at<uint32_t>(unit + k.check1) != 0u && (k.check2 == 0u || ::ga2::at<uint32_t>(unit + k.check2) != 0u) &&
            ::ga2::at<int32_t>(unit + k.count) > 0)
        {
            const t115::Slot target = t115::slotIn(self.addr, ::ga2::field<uint32_t>(self, 8u) + k.slot);
            ::ga2::call<void(gptr<void>, gptr<void>)>(target.function, gptr<void>(target.self), self);
            return;
        }
        const uint32_t flag = ::ga2::field<uint32_t>(self, k.flag); // the delay slot of the taken branch
        ::ga2::field<uint32_t>(self, k.clearA) = 0u;
        ::ga2::field<uint32_t>(self, k.clearB) = 0u;
        ::ga2::field<uint32_t>(self, k.clearC) = 0u;
        ::ga2::field<uint32_t>(self, k.link) = self.addr;
        ::ga2::field<uint32_t>(self, k.linkAlias) = self.addr;
        ::ga2::field<uint32_t>(self, k.clearD) = 0u;
        ::ga2::field<uint32_t>(self, k.linkTail) = 0u;
        if (flag != 0u)
            Game_RandomizeFloatPair(self);
    }

#if GA2_FAMILY_IS(A)
    constexpr UnitLayout kUnit{0x300u, 0x2fcu, 0x304u, 0x2f4u, 0x2f8u, 0x5ecu, 0x1f4u, 0x1fcu, 0x364u, 0u, 0x1d0u, 0x40u};
#elif GA2_FAMILY_IS(B)
    constexpr UnitLayout kUnit{0x344u, 0x340u, 0x348u, 0x334u, 0x33cu, 0x648u, 0x22cu, 0x234u, 0x3bcu, 0u, 0x204u, 0x40u};
#else
    constexpr UnitLayout kUnit{0x364u, 0x360u, 0x36cu, 0x354u, 0x35cu, 0x720u, 0x238u, 0x240u, 0x184u, 0x3ecu, 0x208u, 0x48u};
#endif
}

// orig zettai 0x00176ea0, mugen-1 0x00181b48, mugen-2 0x00178940, eigou-1 0x00185a58, eigou-2 0x00182668; cluster C02010
// vtable hint CUnitOldCrest::vfn_10 (dossier). When the link word of this object is set, the linked unit has its check words set and
// a positive (signed) count, slot 0x40 (0x48 on eigou-1) of this object's own vtable (the pointer at +8) is called with
// a0 = this + adjust, a1 = this. Otherwise the link is reset: three words cleared, the link word and the word before it set to this,
// two more words cleared, and Game_RandomizeFloatPair(this) runs when the flag word (read before the stores) is set.
// Void. Frame 0x10: ra +0.
void CUnitOldCrest_vfn_10(gptr<void> self) { resetOrCall(self, kUnit); }

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0018bdd0; cluster C02120
// vtable hint CUnitFriend::vfn_11 (dossier): the same body as CUnitOldCrest_vfn_10 on this disc (eigou-1 only).
void CUnitFriend_vfn_11(gptr<void> self) { resetOrCall(self, kUnit); }
#endif

// orig zettai 0x0017c188, mugen-1 0x00186ea8, mugen-2 0x0017dc28, eigou-1 0x0018add0, eigou-2 0x001879c8; cluster C02091
// Descriptive name. The two tree words are queued (Common_QueueTreeOfWord30_C00090, then the word is cleared) when set; the timer
// float is advanced by dt and stored, and when it is above 0.5 five words (the timer included) are cleared. The original keeps dt
// in f20 and saves the caller's f20 in the frame. Void. Frame 0x20: s0 +0, ra +8, f20 +0x10.
void Game_AdvanceUnitTimer_C02091(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kTreeA = 0x9f0u, kTreeB = 0x9f4u, kTimer = 0x9b4u, kClear1 = 0x338u, kClear2 = 0x9e8u, kClear3 = 0x9b0u, kClear4 = 0x5ecu;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kTreeA = 0xae0u, kTreeB = 0xae4u, kTimer = 0xaa4u, kClear1 = 0x378u, kClear2 = 0xad8u, kClear3 = 0xaa0u, kClear4 = 0x648u;
#else
    constexpr uint32_t kTreeA = 0xbe0u, kTreeB = 0xbe4u, kTimer = 0xba4u, kClear1 = 0x398u, kClear2 = 0xbd8u, kClear3 = 0xba0u, kClear4 = 0x720u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    auto *ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 31u);
    t115::spillFloat(frame, 0x10u, 20u);
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt;
    if (const uint32_t tree = ::ga2::field<uint32_t>(self, kTreeA); tree != 0u)
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(tree));
        ::ga2::field<uint32_t>(self, kTreeA) = 0u;
    }
    if (const uint32_t tree = ::ga2::field<uint32_t>(self, kTreeB); tree != 0u)
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(tree));
        ::ga2::field<uint32_t>(self, kTreeB) = 0u;
    }
    const float timer = loadFloat(self.addr + kTimer) + dt;
    storeFloat(self.addr + kTimer, timer);
    if (0.5f < timer)
    {
        ::ga2::field<uint32_t>(self, kClear1) = 0u;
        ::ga2::field<uint32_t>(self, kClear2) = 0u;
        ::ga2::field<uint32_t>(self, kClear3) = 0u;
        ::ga2::field<uint32_t>(self, kClear4) = 0u;
        ::ga2::field<uint32_t>(self, kTimer) = 0u;
    }
    t115::context()->f[20] = savedF20;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the cluster does not exist on these discs
// orig mugen-1 0x001ce8a8, eigou-1 0x001d5f58, eigou-2 0x001cf440; cluster C03065
// Descriptive name. self + 0x60 holds an object word: it is removed from the list of the holder object (the global word's +4 word;
// Common_RemoveWordFromList28_C00429), then, when set, released through slot 8 of its vtable at +0x1c (adjusted this at +8, function
// at +0xc) with a1 = 3; the words +0x8c and +0x90 (when set) go to C00062 (heap release); the word +0x80 of self then gets its
// word +0x338 (0x358 on eigou-1) set to 1. The original's v0 stays 1 and is returned. Frame 0x10: s0 +0, ra +8.
int32_t Game_ReleaseHolderObjects_C03065(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlagWord = 0x358u;
#else
    constexpr uint32_t kFlagWord = 0x338u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 31u);
    const uint32_t cursor = self.addr + 0x60u; // s0
    const uint32_t holder = ::ga2::at<uint32_t>(kData_Ptr_C03065_Holder_t147);
    Common_RemoveWordFromList28_C00429(gptr<void>(::ga2::at<uint32_t>(holder + 4u)), ::ga2::at<uint32_t>(cursor));
    if (const uint32_t object = ::ga2::at<uint32_t>(cursor); object != 0u)
    {
        const t115::Slot slot = t115::slotIn(object, ::ga2::at<uint32_t>(object + 0x1cu) + 8u);
        ::ga2::call<void(gptr<void>, int32_t)>(slot.function, gptr<void>(slot.self), 3);
    }
    if (const uint32_t block = ::ga2::at<uint32_t>(cursor + 0x2cu); block != 0u)
        C00062(gptr<void>(block));
    if (const uint32_t block = ::ga2::at<uint32_t>(cursor + 0x30u); block != 0u)
        C00062(gptr<void>(block));
    ::ga2::at<uint32_t>(::ga2::at<uint32_t>(cursor + 0x20u) + kFlagWord) = 1u;
    return 1;
}
#endif
GA2_END_DISC_NS
