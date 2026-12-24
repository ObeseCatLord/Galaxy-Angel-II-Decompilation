// t250: release and scene operations.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t196.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace {
void release250(gptr<void> self) {
    const uint32_t owner = load<uint32_t>(kData_Ptr_2b6640_t106);
    Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(owner + 4u)), load<uint32_t>(self.addr + 0x60u));
    const uint32_t object = load<uint32_t>(self.addr + 0x60u);
    if (object != 0u) {
        const uint32_t table = load<uint32_t>(object + 0x1cu);
        const int16_t adjust = load<int16_t>(table + 8u);
        const uint32_t fn = load<uint32_t>(table + 0xcu);
        ::ga2::call<void(gptr<void>, int32_t)>(fn, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3);
    }
}
}
// orig zettai 0x187070, mugen-2 0x188b10; cluster C06932
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C06932(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
// orig zettai 0x191138, mugen-2 0x192bd8; cluster C06952
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C06952(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
// orig zettai 0x192d28, mugen-2 0x1947c8; cluster C06959
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C06959(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
// orig zettai 0x194d90, mugen-2 0x196830; cluster C06966
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C06966(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
// orig zettai 0x197e80, mugen-2 0x199920; cluster C06985
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C06985(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
// orig zettai 0x1ca108, mugen-2 0x1cbba8; cluster C07181
// Remove the word at +0x60, then release the object through its adjusted virtual slot.
void Game_ReleaseListed_C07181(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    release250(self);
}
#endif

// orig zettai 0x14d2d8, mugen-1 0x150868, mugen-2 0x14db40, eigou-1 0x1520d8, eigou-2 0x151480; cluster C01291
// Release the node pair; bit zero of flags also releases self.
void Game_DeleteNodePair_C01291(gptr<void> self, uint64_t flags) {
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        Game_ReleaseNodePair_C01293(self);
    }
    if ((flags & 1u) != 0u) (void)C00060(self);
}

// orig zettai 0x1d23a0, mugen-1 0x1ea5d0, mugen-2 0x1d3e40, eigou-1 0x1f45c0, eigou-2 0x1eb1b0; cluster C03330
// Release and clear both CG nodes.
void Game_ReleaseCgPair_C03330(gptr<void> self) {
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    for (uint32_t i = 0; i < 2u; ++i) {
        const uint32_t slot = self.addr + 0x4cu + 4u * i;
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr + 0x48u)), gptr<void>(load<uint32_t>(slot)));
        store<uint32_t>(slot, 0u);
    }
}

// orig zettai 0x1d7c48, mugen-1 0x1f0280, mugen-2 0x1d96f0, eigou-1 0x1fa410, eigou-2 0x1f0e60; cluster C03431
// Tail call to the fixed pool allocator for the panel records.
gptr<void> Game_AllocPanel_C03431() {
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_SlotPanel_t196));
}

// orig zettai 0x1da3f8, mugen-1 0x1f2a98, mugen-2 0x1dbea0, eigou-1 0x1fcdd0, eigou-2 0x1f3678; cluster C03507
// Release the material effect node, then clear its fields.
uint64_t AdvMode_CMatEffect_vfn_3(gptr<void> self) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t node = load<uint32_t>(self.addr + 0x24u);
    if (node != 0u) {
        const uint32_t owner = load<uint32_t>(self.addr);
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(owner + 0x48u)), gptr<void>(node));
    }
    store<uint32_t>(self.addr + 0x24u, 0u);
    store<uint32_t>(self.addr + 0x1cu, 0u);
    store<uint32_t>(self.addr + 4u, 0u);
    store<uint32_t>(self.addr + 0x20u, 0xffffffffu);
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1e1e28, eigou-1 0x1ebd68, eigou-2 0x1e2a08; cluster C03199
// Set the scissor according to the word at +0x1698.
void Game_SetModelScissor_C03199(gptr<void> self) {
    uint32_t x;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        x = load<uint32_t>(self.addr + 0x1698u) != 0u ? 0x1cu : 0xcu;
        if (x == 0xcu) {
            (void)Gs_SetScissor(0u, x, 0x7eu, 0x44u, 0x176u);
            return;
        }
    }
    (void)Gs_SetScissor(0u, x, 0x7eu, 0x44u, 0x176u);
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x14b5f8; cluster C01206
// Update the sound test flag and call the adjusted virtual slot when it changes for mode 5.
void COmakeSoundTest_vfn_4(gptr<void> self, uint64_t mode, uint64_t value) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (mode != 5u) return;
    const uint32_t flag = value != 0u ? 1u : 0u;
    if (load<uint32_t>(self.addr + 0xcu) == flag) return;
    const uint32_t table = load<uint32_t>(self.addr + 0x10u);
    store<uint32_t>(self.addr + 0xcu, flag);
    const int16_t adjust = load<int16_t>(table + 0x38u);
    const uint32_t fn = load<uint32_t>(table + 0x3cu);
    ::ga2::call<void(gptr<void>, uint64_t, uint64_t, gptr<void>)>(fn,
        gptr<void>(self.addr + static_cast<uint32_t>(static_cast<int32_t>(adjust))), mode, flag, self);
}
#endif
GA2_END_DISC_NS
