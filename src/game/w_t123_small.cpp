// Wave t123, game: two one-flag wrappers of the flag-clear routine C01665 (C01710, C01714) and the scene teardown C01940.
// No symbols: the names are descriptive.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The whole 64-bit register of the call being served (the value the original saves with sd).
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x001656a0, mugen-1 0x0016f968, mugen-2 0x00167140, eigou-1 0x00173638, eigou-2 0x00170488; cluster C01710
// Descriptive name: Game_ClearFlagAndRunHandlers_C01665(self, 8) with v0 passed through. Frame 0x10: ra at +0.
uint32_t Game_ClearFlag8AndRunHandlers_C01710(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    return Game_ClearFlagAndRunHandlers_C01665(self, 8u);
}

// orig zettai 0x00165720, mugen-1 0x0016f9e8, mugen-2 0x001671c0, eigou-1 0x001736b8, eigou-2 0x00170508; cluster C01714
// Descriptive name: Game_ClearFlagAndRunHandlers_C01665(self, 2) with v0 passed through. Frame 0x10: ra at +0.
uint32_t Game_ClearFlag2AndRunHandlers_C01714(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    return Game_ClearFlagAndRunHandlers_C01665(self, 2u);
}

// orig zettai 0x00171718, mugen-1 0x0017c080, mugen-2 0x001731b8, eigou-1 0x0017fee0, eigou-2 0x0017cba0; cluster C01940
// Descriptive name: three resets of the object in order. zettai and mugen-2: C06898 (slot state), C06910 (hide ten CG lists);
// mugen-1, eigou-1, eigou-2: C02167 (scene object reset, its result unused), C02200 (hide CG lists); all: C02217 (clear the
// sub-object word). v0 is whatever the last call leaves: void. Frame 0x10: s0 at +0, ra at +8.
void Game_ResetObjectThenClearSubObjectWord_C01940(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_InitSlotState_C06898(self);
    Game_HideTenCgLists_C06910(self);
#else
    (void)Game_ResetSceneObject_C02167(self);
    Game_HideCgListsOfObject_C02200(self);
#endif
    Game_ClearSubObjectWord_C02217(self);
}

GA2_END_DISC_NS
