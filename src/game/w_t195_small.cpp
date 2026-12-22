// t195: four small functions of the game. All names are descriptive (no symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t195.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195g(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // One panel record of a slot: the cg node at +0x18 and the two panels at +0x10 / +0x14 are released, the three words
    // cleared and the record returned to the pool.
    void releasePanelRecord195(uint32_t record)
    {
        const uint32_t node = load<uint32_t>(record + 0x18u);
        if (node != 0u)
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(record + 4u)), gptr<void>(node));
        const uint32_t first = load<uint32_t>(record + 0x10u);
        if (first != 0u)
            Game_DestroyPanel_C03311(gptr<void>(first), 3u);
        const uint32_t second = load<uint32_t>(record + 0x14u);
        if (second != 0u)
            Game_DestroyPanel_C03311(gptr<void>(second), 3u);
        store<uint32_t>(record + 0x18u, 0u);
        store<uint32_t>(record + 0x10u, 0u);
        store<uint32_t>(record + 0x14u, 0u);
        AxlFixedMemPool_Free(gptr<void>(kData_Pool_Panels_t195), gptr<void>(record));
    }
}

// orig zettai 0x0018b9d8, mugen-1 0x00198f30, mugen-2 0x0018d478, eigou-1 0x0019e690, eigou-2 0x00199ab8; cluster C02314
// descriptive name: the static initializer / destructor entry of a translation unit: clears one word when called to
// initialize (initialize == 1) with priority 0xffff (whole registers). v0 is scratch in the original. The other code of the cluster's
// listing is separate bodies that stay with the recompiled code.
void Game_StaticInit_C02314(uint64_t initialize, uint64_t priority)
{
    if (priority == 0xffffu && initialize == 1u)
        store<uint32_t>(kData_Word_StaticInit_t195, 0u);
}

// orig zettai 0x001217e0, mugen-1 0x001219f8, mugen-2 0x00121860, eigou-1 0x001219f8, eigou-2 0x001219f8; cluster C00584
// descriptive name: when `object` is of type 2 with flag 0x10000 set, clears the flag, limits the value of its draw record
// to `count`, flips the record's buffer index and draws the points of the other buffer. Frame 0x10.
void Common_FlipAndDrawPoints_C00584(uint64_t, uint64_t object, int64_t count)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (object == 0u)
        return;
    const uint32_t self = static_cast<uint32_t>(object);
    if (load<uint32_t>(self + 8u) != 2u)
        return;
    const uint32_t flags = load<uint32_t>(self + 0x10u);
    if ((flags & 0x10000u) == 0u)
        return;
    const uint32_t record = load<uint32_t>(self + 0x28u);
    store<uint32_t>(self + 0x10u, flags & 0xfffeffffu);
    int64_t limit = load<int32_t>(record + 0xcu);
    if (!(limit < count))
        limit = count;
    store<uint32_t>(record + 8u, static_cast<uint32_t>(limit));
    const uint32_t current = load<uint32_t>(self + 0x28u);
    const int32_t index = load<int8_t>(current + 0x19u);
    const uint32_t points = current + 0x1cu;
    const int32_t kind = load<int32_t>(current + 4u);
    const int64_t total = load<int32_t>(current + 8u);
    const uint32_t next = static_cast<uint32_t>(index + 1) & 1u;
    store<uint8_t>(current + 0x18u, static_cast<uint8_t>(next));
    (void)Common_DrawColorPoints_C00523(gptr<void>(load<uint32_t>(current + next * 4u + 0x10u)), kind, gptr<void>(points), total);
}

// orig zettai 0x001bf418, mugen-1 0x001c2ea0, mugen-2 0x001c0eb8, eigou-1 0x001ca440, eigou-2 0x001c3a38; cluster C02959
// descriptive name: when the object has a queue tree at +4, forwards and drops it, clears flag 0x20 of the object manager
// and makes the matrix of the manager's current scene entry the SCREAM bank source. The entry index is read with
// Game_GetWord448 on zettai and mugen-2 and inline (its own offset on eigou-1) on the other discs. Frame 0x20.
void Game_DropQueueAndSetBankSource_C02959(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t tree = load<uint32_t>(self.addr + 4u);
    if (tree == 0u)
        return;
    Game_ForwardQueueTreeOfWord30_C02955(gptr<void>(tree));
    store<uint32_t>(self.addr + 4u, 0u);
    (void)Game_ClearFlagAndRunHandlers_C01665(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t195)), 0x20u);
    const uint32_t holder = load<uint32_t>(kData_Ptr_SceneHolder_t195);
    const uint32_t manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t base = load<uint32_t>(holder + 0xcu);
    const uint32_t index = Game_GetWord448(gptr<void>(manager));
#else
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t index = load<uint32_t>(manager + 0x4f0u);
#else
    const uint32_t index = load<uint32_t>(manager + 0x450u);
#endif
    const uint32_t base = load<uint32_t>(holder + 0xcu);
#endif
    const uint32_t entry = load<uint32_t>(base + index * 4u);
    if (entry != 0u)
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(entry + 0x20u));
}

// orig zettai 0x001d74c0, mugen-1 0x001efa50, mugen-2 0x001d8f68, eigou-1 0x001f9b70, eigou-2 0x001f0630; cluster C03421
// descriptive name: replaces the panel of slot `index` (8 byte entries at +0x50: the incoming record pointer, then the
// outgoing one). Nothing when the incoming word is 0. The outgoing record is released; the incoming object gets the slide
// state `bits`, and then either moves to the outgoing word (bits != 0, whole register) or is released too. Frame 0x30.
void Game_RetirePanelSlot_C03421(gptr<void> self, uint32_t index, uint64_t bits)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t slot = self.addr + (index << 3u) + 0x50u;
    if (load<uint32_t>(slot) == 0u)
        return;
    const uint32_t outgoing = load<uint32_t>(slot + 4u);
    if (outgoing != 0u)
    {
        releasePanelRecord195(outgoing);
        store<uint32_t>(slot + 4u, 0u);
    }
    const uint32_t object = load<uint32_t>(slot);
    if (object == 0u)
        return;
    Game_SetSlideStateFromBits(gptr<void>(object), static_cast<uint32_t>(bits));
    if (bits != 0u)
    {
        store<uint32_t>(slot + 4u, load<uint32_t>(slot));
        store<uint32_t>(slot, 0u);
        return;
    }
    const uint32_t current = load<uint32_t>(slot);
    if (current != 0u)
        releasePanelRecord195(current);
    store<uint32_t>(slot, 0u);
}
GA2_END_DISC_NS
