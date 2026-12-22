// Wave t183, game: two-angle rotation update, CG pair replacement, CG node and scene object releases.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

// orig zettai 0x0013a5e8, mugen-1 0x0013b1c8, mugen-2 0x0013ae30, eigou-1 0x0013b328, eigou-2 0x0013bee0; cluster C01001
// Descriptive name: advances the two angles at +0x34 by the two speeds at +0x2c times dt (wrapped), then turns the clump
// of each of the two selected entries (+0x24, two per selector value at +0x3c) about Y by its angle.
void Game_UpdateTwoSpinningClumps_C01001(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x80u);
    t115::spill(frame, 0x60u, 20);
    t115::spill(frame, 0x68u, 31);
    t115::spill(frame, 0x40u, 16);
    t115::spill(frame, 0x48u, 17);
    t115::spill(frame, 0x50u, 18);
    t115::spill(frame, 0x58u, 19);
    t115::spillFloat(frame, 0x70u, 20);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const float speed = at<float>(self.addr + 0x2cu + 4u * i);
        float angle = at<float>(self.addr + 0x34u + 4u * i);
        const float step = speed * dt;
        angle = angle + step;
        at<float>(self.addr + 0x34u + 4u * i) = angle; // delay slot of the call
        at<float>(self.addr + 0x34u + 4u * i) = Axl_WrapAngle(angle);
    }
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t selector = at<uint32_t>(self.addr + 0x3cu);
        const uint32_t entry = at<uint32_t>(self.addr + 0x24u + 4u * (selector * 2u + i));
        const uint32_t clump = at<uint32_t>(entry + 4u);
        t35vu::makeIdentity(frame.addr());
        const float angle = at<float>(self.addr + 0x34u + 4u * i);
        sceVu0RotMatrixY(gptr<float>(frame.addr()), gptr<float>(frame.addr()), angle);
        (void)AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(frame.addr()));
    }
}

// orig zettai 0x001a06f0, mugen-1 0x001ae3b8, mugen-2 0x001a2190, eigou-1 0x001b3e38, eigou-2 0x001aef40; cluster C02548
// Descriptive name: releases the CG node at +0x60 through the game object's CG manager, then, unless the word at +0x9c is
// set, releases the entry whose id is at +0x90.
void Game_ReleaseCgNodeAndEntry_C02548(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 16);
    t115::spill(frame, 8u, 31);
    const uint32_t node = self.addr + 0x60u;
    if (at<uint32_t>(node) != 0u)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t owner = Game_GetWord458(gptr<void>(at<uint32_t>(kData_GamePtr_t183)));
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(at<uint32_t>(node)));
#else
        constexpr uint32_t ownerAt = GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u;
        const uint32_t value = at<uint32_t>(node);
        const uint32_t owner = at<uint32_t>(at<uint32_t>(kData_GamePtr_t183) + ownerAt);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(value));
#endif
    }
    if (at<uint32_t>(node + 0x3cu) != 0u)
        return;
    (void)Game_ReleaseEntryIfIdMatches_C01821(sx(at<uint32_t>(kData_Word_EntryOwner_t183)), sx(at<uint32_t>(node + 0x30u)));
}

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x001f0a08, eigou-1 0x001fac00, eigou-2 0x001f15e8; cluster C03460
// Descriptive name: finds the entry (+0x50, 4 slots 8 bytes apart, 6 on eigou-1) whose word +8 equals `match` (the whole
// register), queues it on the CG manager at +0x4c for `obj`, and releases its CG node (+0x18) if it has one.
void Game_ApplyMatchingCgEntry_C03460(gptr<void> self, gptr<void> obj, uint64_t match)
{
    constexpr uint32_t slots = GA2_DISC_IS(EIGOU_1) ? 6u : 4u;
    constexpr uint32_t callbacks[]{0u, 0x001f02f8u, 0u, 0x001fa488u, 0x001f0ed8u};
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 16);
    t115::spill(frame, 8u, 31);
    for (uint32_t i = 0; i < slots; ++i)
    {
        const uint32_t entry = at<uint32_t>(self.addr + 0x50u + 8u * i);
        if (entry == 0u || sx(at<uint32_t>(entry + 8u)) != match)
            continue;
        Cg_SetPair(gptr<void>(at<uint32_t>(self.addr + 0x4cu)), obj, callbacks[GA2_DISC], entry);
        const uint32_t node = at<uint32_t>(entry + 0x18u);
        if (node != 0u)
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(entry + 4u)), gptr<void>(node));
        at<uint32_t>(entry + 0x18u) = 0u;
        break;
    }
}

// orig mugen-1 0x001e0468, eigou-1 0x001ea358, eigou-2 0x001e1000; cluster C03188
// Descriptive name: releases every CG node the object holds through its CG manager (+0x48): 4 x 39 records of 0x20 bytes at
// +0x7c (seven words each), then seven single words; clears +0x4c and +0x48 and calls the deleting destructor of the
// global object (vtable at +0x10, slot +8).
void Game_ReleaseAllCgNodes_C03188(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned r = 16u; r <= 23u; ++r)
        t115::spill(frame, 0x10u + 8u * (r - 16u), r);
    t115::spill(frame, 0x50u, 30);
    t115::spill(frame, 0x58u, 31);

    const auto release = [&](uint32_t address) {
        const uint32_t node = at<uint32_t>(address);
        if (node == 0u)
            return;
        Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(self.addr + 0x48u)), gptr<void>(node));
        at<uint32_t>(address) = 0u;
    };
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    for (uint32_t k = 0; k < 4u; ++k)
    {
        for (uint32_t j = 0; j < 0x27u; ++j)
        {
            const uint32_t record = self.addr + (39u * k + j) * 0x20u;
            release(record + 0x7cu);
            for (uint32_t m = 0; m < 3u; ++m)
            {
                release(record + 0x80u + 4u * m);
                release(record + 0x8cu + 4u * m);
            }
        }
        ::ga2::store<uint32_t>(frame.addr(), k + 1u);
    }
    for (const uint32_t offset : {0x50u, 0x5cu, 0x60u, 0x68u, 0x64u, 0x6cu, 0x70u})
        release(self.addr + offset);
    at<uint32_t>(self.addr + 0x4cu) = 0u;
    at<uint32_t>(self.addr + 0x48u) = 0u;
    const uint32_t global = at<uint32_t>(kData_Ptr_C03188Global_t183);
    if (global != 0u)
    {
        const t115::Slot slot = t115::slotIn(global, at<uint32_t>(global + 0x10u) + 8u);
        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(slot.function, sx(slot.self), 3u, sx(global));
    }
}
#endif
GA2_END_DISC_NS
