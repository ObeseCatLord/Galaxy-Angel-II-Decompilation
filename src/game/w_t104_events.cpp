// Wave t104, game: four routines of the event mode (AdvMode::CEventMode singleton, 0xf8 bytes or more) that resolve an object
// through the RA handle table: C03791 (eigou-1 only), C03828, C03839 and the CG offset setter C03498. Names are descriptive (no
// symbols); the handlers take their selector and argument block in a3 / t0 / t1 (a call convention the generated callers use); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/field.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x002129d8; cluster C03791
// descriptive name: a handler with the selector in t0 (the whole register; any value but 1 returns 4 and does nothing). With 1 the
// word *t1 (read first) gives the key: a non-negative word is masked to 16 bits, a negative one is kept sign extended. The object of
// the handle of CEventMode table entry 1 (Game_GetTableWord14) is looked up in the handle table and Game_MarkSlotByKey_C03467 marks
// the slot of that key. Returns 0. a0 .. a3 are not read.
int32_t Game_EventModeMarkSlotByKey_C03791(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, int64_t selector,
                                           gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
    if (selector != 1)
        return 4;
    const int32_t word = field<int32_t>(gptr<void>(args.addr), 0);
    const int64_t key = word >= 0 ? static_cast<int64_t>(static_cast<uint32_t>(word) & 0xFFFFu) : static_cast<int64_t>(word);
    const gptr<void> table = t104::handleTable();
    const gptr<void> mode = t104::eventMode();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord14(mode, 1u));
    Game_MarkSlotByKey_C03467(gptr<void>(object), key);
    return 0;
}
#endif

// orig zettai 0x001eede0, mugen-1 0x00207eb0, mugen-2 0x001f0898, eigou-1 0x00214410, eigou-2 0x00208c10; cluster C03828
// descriptive name: a handler with the selector in a3 (the whole register; any value but 2 returns 4 and does nothing). With 2 the
// two signed words *t0 and t0[1] (read first) are turned into floats; the object of the handle of CEventMode table entry 0 is
// looked up in the handle table and Game_StoreFloatPair68_C03389 stores the pair on it. Returns 0. a0 .. a2 are not read.
int32_t Game_EventModeSetFloatPairFromInts_C03828(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, int64_t selector, gptr<int32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    if (selector != 2)
        return 4;
    const int32_t second = field<int32_t>(gptr<void>(args.addr), 4);
    const int32_t first = field<int32_t>(gptr<void>(args.addr), 0);
    const gptr<void> table = t104::handleTable();
    const gptr<void> mode = t104::eventMode();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord14(mode, 0u));
    Game_StoreFloatPair68_C03389(gptr<void>(object), static_cast<float>(first), static_cast<float>(second));
    return 0;
}

// orig zettai 0x001ef468, mugen-1 0x00208538, mugen-2 0x001f0f20, eigou-1 0x00214b60, eigou-2 0x00209298; cluster C03839
// descriptive name: a handler with the flag in a3 (the whole register; non-zero returns 4 and does nothing). With 0 the object of the
// handle word +0x2c of self is looked up in the handle table (created on first use) and Game_ReleaseMembers_C04221 runs on it.
// Returns 0. a1 and a2 are not read.
int32_t Game_ReleaseMembersOfHandle2C_C03839(gptr<void> self, uint64_t unk_a1, uint64_t unk_a2, int64_t flag)
{
    (void)unk_a1;
    (void)unk_a2;
    if (flag != 0)
        return 4;
    const gptr<void> table = t104::handleTable();
    const uint32_t object = HandleTable_GetValue(table, field<uint32_t>(self, 0x2C));
    Game_ReleaseMembers_C04221(gptr<void>(object));
    return 0;
}

// orig zettai 0x001da050, mugen-1 0x001f26f0, mugen-2 0x001dbaf8, eigou-1 0x001fca28, eigou-2 0x001f32d0; cluster C03498
// descriptive name: the Cg manager is the word +0x48 of the object at +0 of self (read first). A negative signed word +8 (the slot
// key) sets the float pair (self[+0xc] - 320.0, self[+0x10] - 240.0) on the Cg object +0x24 (Cg_SetFloatPair) and returns 1. Otherwise
// the object of the handle of CEventMode table entry 1 is looked up in the handle table and its slot pair for the key (+8, read again)
// is fetched into two floats in the frame (Game_FindSlotFloatPair_C07207; Game_GetSlotPairByKey_C03478 on eigou-1): without a hit 0 is
// returned, with one the pair added to (+0xc, +0x10) and offset by (-320.0, -240.0) is set on the Cg object +0x24 and 1 returned.
uint32_t Game_SetCgPositionFromSlotKey_C03498(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40); // the original's frame (the pair lives at sp + 0 and sp + 4)
    const gptr<void> manager(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0)), 0x48));
    if (field<int32_t>(self, 8) < 0)
    {
        (void)Cg_SetFloatPair(field<float>(self, 0xC) - ::ga2::floatFromBits(0x43A00000u),
                              field<float>(self, 0x10) - ::ga2::floatFromBits(0x43700000u), manager,
                              gptr<void>(field<uint32_t>(self, 0x24)));
        return 1u;
    }
    const gptr<void> table = t104::handleTable();
    const gptr<void> mode = t104::eventMode();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord14(mode, 1u));
    const gptr<void> outA(frame.addr());
    const gptr<void> outB(frame.addr() + 4u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t found = static_cast<uint32_t>(Game_GetSlotPairByKey_C03478(
        gptr<void>(object), static_cast<int64_t>(field<int32_t>(self, 8)), gptr<float>(outA.addr), gptr<float>(outB.addr)));
#else
    const uint32_t found = Game_FindSlotFloatPair_C07207(gptr<void>(object), static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(self, 8))),
                                                         outA, outB);
#endif
    if (found == 0u)
        return 0u;
    const float x = field<float>(outA, 0) + field<float>(self, 0xC);
    const float y = field<float>(outB, 0) + field<float>(self, 0x10);
    (void)Cg_SetFloatPair(x - ::ga2::floatFromBits(0x43A00000u), y - ::ga2::floatFromBits(0x43700000u), manager,
                          gptr<void>(field<uint32_t>(self, 0x24)));
    return 1u;
}
GA2_END_DISC_NS
