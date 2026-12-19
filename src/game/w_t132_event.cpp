// Wave t132, game: an event mode handler that re-keys a CG slot (C03792). Same call convention as C03828 / C03839
// (src/game/w_t104_events.cpp): the selector arrives in a3 and the argument block in t0.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x001ed820, mugen-1 0x002068f0, mugen-2 0x001ef2d8, eigou-1 0x00212aa8, eigou-2 0x00207558; cluster C03792
// descriptive name: a handler with the selector in a3 (the whole register; any value but 2 returns 4 and does nothing). With 2 the two
// signed words *t0 (the key) and t0[1] (the level) are read first; a non-negative key is masked to 16 bits, a negative one is kept
// sign extended. The RA handle table and the CEventMode singleton are created on first use (t104::handleTable / eventMode, the
// listing's inline sequences), the object of the handle of CEventMode table entry 1 (Game_GetTableWord14) is looked up in the handle
// table and Game_RekeyCgSlotOfWord8ByLevel_C03466(object, key, level, a3) re-keys the matching slot (it does not read its a3). Returns
// 0. a0 .. a2 are not read. Frame 0x30: s0 .. s4 at +0 .. +0x20, ra +0x28.
int32_t Game_EventModeRekeyCgSlot_C03792(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t a3, ::ga2::gptr<void> t0)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    if (a3 != 2u)
        return 4;
    const int32_t word = field<int32_t>(t0, 0u);
    const int32_t level = field<int32_t>(t0, 4u);
    const int64_t key = word >= 0 ? static_cast<int64_t>(static_cast<uint32_t>(word) & 0xFFFFu) : static_cast<int64_t>(word);
    const ::ga2::gptr<void> table = t104::handleTable();
    const ::ga2::gptr<void> mode = t104::eventMode();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord14(mode, 1u));
    (void)Game_RekeyCgSlotOfWord8ByLevel_C03466(::ga2::gptr<void>(object), key, static_cast<int64_t>(level), a3);
    return 0;
}

GA2_END_DISC_NS
