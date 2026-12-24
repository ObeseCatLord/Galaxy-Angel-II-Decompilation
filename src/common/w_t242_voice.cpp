// t242: helpers of the voice entry slots and the deletion of the voice manager.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t227.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx242v(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    // C00839 / C00840: writes the word at `offset` of the slot's entry when it differs from `value` (the whole register),
    // marks `mark` in +0x24 and, when `start` is set, starts the sound. Frame 0x10: ra +0.
    void changeEntryWord242(gptr<void> slot, uint32_t offset, uint32_t mark, int64_t value, uint64_t start)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        const uint32_t entry = load<uint32_t>(slot.addr);
        if (entry == 0u || sx242v(load<uint32_t>(entry + offset)) == value)
            return;
        const uint32_t changed = load<uint32_t>(entry + 0x24u);
        store<uint32_t>(entry + offset, static_cast<uint32_t>(value));
        store<uint32_t>(entry + 0x24u, changed | mark);
        if (start != 0u)
            (void)Game_StartVoiceEntry_C00805(load<uint32_t>(kData_Word_VoiceManager_t227), gptr<void>(entry));
    }
}

// orig zettai 0x0012f930, mugen-1 0x001301a8, mugen-2 0x0012fff0, eigou-1 0x00130308, eigou-2 0x001301a8; cluster C00839
// Changes the word +0x1c of the entry of a slot (flag bit 3 of +0x24).
void Game_SetVoiceWord1c_C00839(gptr<void> slot, int64_t value, uint64_t start)
{
    changeEntryWord242(slot, 0x1cu, 8u, value, start);
}

// orig zettai 0x0012f980, mugen-1 0x001301f8, mugen-2 0x00130040, eigou-1 0x00130358, eigou-2 0x001301f8; cluster C00840
// Changes the word +0x20 of the entry of a slot (flag bit 4 of +0x24).
void Game_SetVoiceWord20_C00840(gptr<void> slot, int64_t value, uint64_t start)
{
    changeEntryWord242(slot, 0x20u, 0x10u, value, start);
}

// orig zettai 0x0012f9d0, mugen-1 0x00130248, mugen-2 0x00130090, eigou-1 0x001303a8, eigou-2 0x00130248; cluster C00841
// Starts the sound of a slot whose entry has a change mark (+0x24 not zero). Frame 0x10: ra +0. The leaves behind it in
// the cluster's range are not referenced.
void Game_StartChangedVoice_C00841(gptr<void> slot)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u || load<uint32_t>(entry + 0x24u) == 0u)
        return;
    (void)Game_StartVoiceEntry_C00805(load<uint32_t>(kData_Word_VoiceManager_t227), gptr<void>(entry));
}

// orig zettai 0x0012fa68, mugen-1 0x001302e0, mugen-2 0x00130128, eigou-1 0x00130440, eigou-2 0x001302e0; cluster C00843
// Starts a sound on the first of the manager's 24 slots (+8) that is not busy (empty, state +8 zero, or state 5 without
// bit 8 of the flags), passing all five arguments on to C00814 and returning its result; with every slot busy returns the
// manager's address. The manager global is read again for each slot. Frame 0x10: ra +0. The leaf behind it in the
// cluster's range is not referenced.
int32_t Game_StartFreeVoiceSlot_C00843(int64_t clip, uint64_t volume, int64_t angle, uint64_t pitch, uint64_t word20)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    uint32_t manager = load<uint32_t>(kData_Word_VoiceManager_t227);
    for (uint32_t i = 0u;;)
    {
        const uint32_t slot = manager + (i << 2) + 8u;
        ++i;
        bool busy = false;
        const uint32_t entry = load<uint32_t>(slot);
        if (entry != 0u && load<uint32_t>(entry + 8u) != 0u)
            busy = load<uint32_t>(entry + 8u) != 5u || (load<uint32_t>(entry) & 0x100u) != 0u;
        if (!busy)
            return Game_StartVoiceSlot_C00814(gptr<void>(slot), clip, volume, angle, pitch, word20);
        manager = load<uint32_t>(kData_Word_VoiceManager_t227); // the branch's delay slot: also after the last slot
        if (!(i < 0x18u))
            return static_cast<int32_t>(manager);
    }
}

// orig zettai 0x0012f2f0, mugen-1 0x0012fb68, mugen-2 0x0012f9b0, eigou-1 0x0012fcc8, eigou-2 0x0012fb68; cluster C00824
// Deletes the voice manager, when there is one, through its virtual destructor (vtable slot at +8: this adjustment, then
// the function; flags 3) and clears the global. Frame 0x10: s0 +0, ra +8.
void Game_DeleteVoiceManager_C00824()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t manager = load<uint32_t>(kData_Word_VoiceManager_t227);
    if (manager == 0u)
        return;
    const uint32_t slot = load<uint32_t>(manager) + 8u;
    const int16_t adjust = load<int16_t>(slot);
    const uint32_t function = load<uint32_t>(slot + 4u);
    ::ga2::call<void(gptr<void>, int32_t)>(
        function, gptr<void>(manager + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3);
    store<uint32_t>(kData_Word_VoiceManager_t227, 0u);
}
GA2_END_DISC_NS
