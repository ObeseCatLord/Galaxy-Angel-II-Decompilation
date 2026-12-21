// t148, game: routines of the gap areas scene_saveload_to_posteffect (C01465) and slg_sys_modelcol_to_rescache (C02342, C02379,
// C02969). Names are descriptive except C01465 (RTTI vtable slot, db/vtables.tsv). Every number that differs between the discs is
// taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t148.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x156410, mugen-1 0x15c0a0, mugen-2 0x157ea8, eigou-1 0x15e108, eigou-2 0x15cad0; cluster C01465
// CObj3dBase vtable slot 2 (name from the vtable): the base slot CObjBase_vfn_2(self) runs, then, when the word +0x160 names a
// block, the words of self are copied into it in the listing's order: +0x170 -> +0x70, +0x164 -> +0x64, +0x174 -> +0x74,
// +0x168 -> +0x68, then +0x178.. +0x18c -> +0x78.. +0x8c (floats, copied bit for bit). Frame 0x10: s0 +0, ra +8.
void CObj3dBase_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    (void)CObjBase_vfn_2(self);
    const uint32_t block = field<uint32_t>(self, 0x160);
    if (block == 0u)
        return;
    const uint32_t a0 = block + 0x70u;
    const uint32_t a1 = block + 0x80u;
    const uint32_t s = self.addr;
    at<uint32_t>(a0 + 0x0u) = at<uint32_t>(s + 0x170u);
    at<uint32_t>(block + 0x64u) = at<uint32_t>(s + 0x164u);
    at<uint32_t>(a0 + 0x4u) = at<uint32_t>(s + 0x174u);
    at<uint32_t>(block + 0x68u) = at<uint32_t>(s + 0x168u);
    at<uint32_t>(a0 + 0x8u) = at<uint32_t>(s + 0x178u);
    at<uint32_t>(a0 + 0xCu) = at<uint32_t>(s + 0x17Cu);
    at<uint32_t>(a1 + 0x0u) = at<uint32_t>(s + 0x180u);
    at<uint32_t>(a1 + 0x4u) = at<uint32_t>(s + 0x184u);
    at<uint32_t>(a1 + 0x8u) = at<uint32_t>(s + 0x188u);
    at<uint32_t>(a1 + 0xCu) = at<uint32_t>(s + 0x18Cu);
}

// orig mugen-1 0x0019d888, eigou-1 0x001a2d28, eigou-2 0x0019e410; cluster C02342 (only these three discs have it)
// Descriptive name: same shape as Game_DestroyLodModelHolder_C06947 (zettai / mugen-2) with the member at +0xA0: CLODModel::vfn_3(self + 4),
// C01795(self + 0xA0, 2), CLODModel::vfn_1(self + 4, 2); when bit 0 of the flags (a1) is set the heap release C00060(self) is a
// tail call (sp is restored first) and its result is returned, otherwise v0 is CLODModel::vfn_1's. Frame 0x20: s0 +0, s1 +8,
// s2 +0x10, ra +0x18.
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
uint64_t Game_DestroyLodModelHolder_C02342(gptr<void> self, uint32_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        const gptr<void> model(self.addr + 4u);
        CLODModel_vfn_3(model);
        const uint32_t releaseFlag = flags & 1u;
        C01795(gptr<void>(self.addr + 0xA0u), 2u);
        result = CLODModel_vfn_1(model, 2u);
        if (releaseFlag == 0u)
            return result;
    }
    return C00060(self);
}
#endif

// orig zettai 0x194c98, mugen-1 0x1a2b30, mugen-2 0x196738, eigou-1 0x1a8088, eigou-2 0x1a36b8; cluster C02379
// Descriptive name: asks Game_GetSlotResult for the slot object at self + 0x60 + 0x50 (+0x90 on mugen-1 / eigou-1 / eigou-2) and calls a
// handler through a table of the program (a handler word per index, entries of 16 bytes on zettai / mugen-2 and 8 elsewhere; the
// index is the word 0xC bytes into the descriptor at the word self+0x64 + 8 (+0x28 when the result is not 0); mugen-1 / eigou-2
// +0xC / +0x30, eigou-1 +0xC / +0x34) with (self, the result, f12 = the float argument). v0 is the handler's.
// Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18; f20 holds the argument during the call (mov.s f20, f12) and is restored.
uint64_t Game_CallSlotHandler_C02379(uint64_t self, float argument)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSlotObject = 0x50u, kDescNone = 0x8u, kDescSome = 0x28u, kShift = 4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlotObject = 0x90u, kDescNone = 0xCu, kDescSome = 0x34u, kShift = 3u;
#else
    constexpr uint32_t kSlotObject = 0x90u, kDescNone = 0xCu, kDescSome = 0x30u, kShift = 3u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const float savedF20 = ::ga2::g_env.ctx->f[20];
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, ::ga2::bitsOfFloat(savedF20));
    ::ga2::g_env.ctx->f[20] = argument;
    const uint32_t s1 = static_cast<uint32_t>(self) + 0x60u;
    const uint32_t result32 = Game_GetSlotResult(gptr<void>(at<uint32_t>(s1 + kSlotObject)));
    const uint64_t result = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result32))); // lw: sign-extended v0
    const uint32_t descriptor = at<uint32_t>(s1 + 4u) + (result32 != 0u ? kDescSome : kDescNone);
    const uint32_t index = at<uint32_t>(descriptor + 0xCu);
    const uint32_t handler = at<uint32_t>(kData_Table_2cd378_t148 + (index << kShift));
    const uint64_t v0 = ::ga2::call<uint64_t(uint64_t, uint64_t, float)>(handler, self, result, argument);
    ::ga2::g_env.ctx->f[20] = savedF20;
    return v0;
}

// orig zettai 0x1bf730, mugen-1 0x1c31b8, mugen-2 0x1c11d0, eigou-1 0x1ca758, eigou-2 0x1c3d50; cluster C02969
// Descriptive name: the record at self + 0x60 (+0 an object with a destructor-style vtable, +8 and +0xC nodes): the key word +0 leaves the
// list of the manager word (kData_Ptr_2b6640 + 4) through Common_RemoveWordFromList28_C00429; a non-zero object is deleted through
// the vtable slot at +8 of its table (the word +0x1c of the object; signed halfword adjustment, function at +4) with
// (object + adjustment, 3) (jalr); then the nodes +0xC and +8 (sign-extended words) go back to the holder's free chain with
// Game_PushFreeNodeChain_C01736. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ReleaseSlotRecord_C02969(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t record = self.addr + 0x60u;
    const uint32_t key = at<uint32_t>(record);
    const uint32_t manager = at<uint32_t>(kData_Ptr_2b6640_t148);
    Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(manager + 4u)), key);
    const uint32_t object = at<uint32_t>(record);
    if (object != 0u)
    {
        const uint32_t table = at<uint32_t>(object + 0x1Cu) + 8u;
        const int32_t adjustment = at<int16_t>(table);
        const uint32_t function = at<uint32_t>(table + 4u);
        ::ga2::call<void(gptr<void>, uint32_t)>(function, gptr<void>(object + static_cast<uint32_t>(adjustment)), 3u);
    }
    const uint64_t nodeC = static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(record + 0xCu)));
    Game_PushFreeNodeChain_C01736(gptr<void>(at<uint32_t>(kData_Holder_t148)), nodeC);
    const uint64_t node8 = static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(record + 8u)));
    Game_PushFreeNodeChain_C01736(gptr<void>(at<uint32_t>(kData_Holder_t148)), node8);
}
GA2_END_DISC_NS
