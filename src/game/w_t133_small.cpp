// Wave t133, small indirect-call wrappers and a table release: C06074 (CSceneControl::vfn_2), C01446, C02902, C04994, C00563.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t133.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / addu results are sign-extended into the 64-bit register
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x0027db38, mugen-1 0x00299698, mugen-2 0x0027f5f8, eigou-1 0x002a6418, eigou-2 0x0029a718; cluster C06074
// CSceneControl vtable slot 2 (RTTI 13CSceneControl, db/vtables.tsv): a thunk to a slot of the sub-object at +0x34. With
// d = the object word at +0x34 plus 0x18: the halfword at d (signed) adjusts the object, the word at d + 4 is the target; the
// target gets a0 = self + adjust (addu: sign-extended), a1 and a2 as passed, a3 = 1 and t0 = the whole register of self
// (daddu t0, a0). The original keeps ra at the base of a 0x10 byte frame around the jalr; v0 is the target's, whole.
uint64_t CSceneControl_vfn_2(uint64_t self, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t base = field<uint32_t>(gptr<void>(static_cast<uint32_t>(self)), 0x34u) + 0x18u;
    const int16_t adjust = field<int16_t>(gptr<void>(base), 0u);
    const uint32_t target = field<uint32_t>(gptr<void>(base), 4u);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        target, widen(static_cast<uint32_t>(self) + static_cast<uint32_t>(static_cast<int32_t>(adjust))), a1, a2, 1u, self);
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x0015b318, mugen-2 0x00157ba8, eigou-1 0x0015d310, eigou-2 0x0015bd48; cluster C01446
// Reorders the three argument registers for Game_ApplySceneWord_C01447: original a2, a0, then the full-width a1 mode.
// v0 is whatever the (void) callee leaves.
void Game_ReorderApplySceneWord_C01446(gptr<void> a0, int64_t a1, gptr<void> a2)
{
    Game_ApplySceneWord_C01447(a2, a0, a1);
}
#endif

// orig zettai 0x001be428, mugen-1 0x001c15f8, mugen-2 0x001bfec8, eigou-1 0x001c8870, eigou-2 0x001c2190; cluster C02902
// Descriptive name: releases the first three entries of the table object whose pointer is the global word
// kData_Ptr_C02902_Table_t133 (lw: sign-extended into a0) with Game_ReleaseFirstThreeEntries_C01823; then v0 = 0 (daddu v0, zero)
// whatever the callee left. A 0x10 byte frame holds ra at +0.
uint64_t Game_ReleaseFirstThreeEntriesOfTable_C02902()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    (void)Game_ReleaseFirstThreeEntries_C01823(widen(at<uint32_t>(kData_Ptr_C02902_Table_t133)));
    return 0u;
}

// orig zettai 0x002425e0, mugen-1 0x0025c1e0, mugen-2 0x00244090, eigou-1 0x00268ee0, eigou-2 0x0025d250; cluster C04994
// Source file plg_skin/plg_skin_clump.c (string anchor). The word at (a0 + the global word kData_Word_C04994_Offset_t133,
// addu: 32 bit) is a pointer; when non-zero, the function in slot +8 of the record a1 is called with (the word at a1 + 0,
// that pointer, the file name string, 0xfc) - the release call of a heap record (a1 +0 = heap, +8 = the call). v0 = 1 always.
// A 0x10 byte frame holds ra at +0.
uint64_t Axl_ReleaseClumpWord_C04994(uint32_t a0, gptr<void> a1)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t slot = a0 + at<uint32_t>(kData_Word_C04994_Offset_t133);
    const uint32_t word = at<uint32_t>(slot);
    if (word != 0u)
    {
        const uint32_t heap = field<uint32_t>(a1, 0u);
        const uint32_t target = field<uint32_t>(a1, 8u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(target, widen(heap), widen(word), kData_Str_C04994_t133, 0xfcu);
    }
    return 1u;
}

// orig zettai 0x00120870, mugen-1 0x00120a88, mugen-2 0x001208f0, eigou-1 0x00120a88, eigou-2 0x00120a88; cluster C00563
// Source file common/cgman_pd.cpp (string anchor). Only the first routine of the 112 byte chunk (the entry): calls the
// function in slot +8 of the record a1 with (the word at a1 + 0, the whole register a0, the file name string, 0xb9) - a heap
// free-style call, the callback the pool node push at the second routine of the chunk registers. The second routine (starting
// 0x28 / 0x38 bytes behind; lui v0 ..., jal Common_PoolPushNode_C00038 with t0 = 2) is not reachable from the entry and is not
// part of this native. A 0x10 byte frame holds ra at +0.
void Common_FreeViaRecord_C00563(uint64_t a0, gptr<void> a1)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t heap = field<uint32_t>(a1, 0u);
    const uint32_t target = field<uint32_t>(a1, 8u);
    (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(target, widen(heap), a0, kData_Str_C00563_t133, 0xb9u);
}

GA2_END_DISC_NS
