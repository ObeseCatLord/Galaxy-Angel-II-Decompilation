// Wave t122, game: small frame wrappers around native callees (the flag set/clear routines C01664/C01665 with a fixed flag, and
// the mode-object tree-entry removal C00431).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include "ga2/data_addr_wave_t122.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x00165680, mugen-1 0x0016f948, mugen-2 0x00167120, eigou-1 0x00173618, eigou-2 0x00170468; cluster C01709
// Descriptive name: frame of 0x10 bytes (ra at +0) around Game_SetFlagAndRunHandlers_C01664(self, 8); returns its result.
uint32_t Game_SetFlag8AndRunHandlers_C01709(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    return Game_SetFlagAndRunHandlers_C01664(self, 8u);
}

// orig zettai 0x001656c0, mugen-1 0x0016f988, mugen-2 0x00167160, eigou-1 0x00173658, eigou-2 0x001704a8; cluster C01711
// Descriptive name: the same wrapper with the flag 4.
uint32_t Game_SetFlag4AndRunHandlers_C01711(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    return Game_SetFlagAndRunHandlers_C01664(self, 4u);
}

// orig zettai 0x001656e0, mugen-1 0x0016f9a8, mugen-2 0x00167180, eigou-1 0x00173678, eigou-2 0x001704c8; cluster C01712
// Descriptive name: frame of 0x10 bytes around Game_ClearFlagAndRunHandlers_C01665(self, 4); returns its result.
uint32_t Game_ClearFlag4AndRunHandlers_C01712(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    return Game_ClearFlagAndRunHandlers_C01665(self, 4u);
}

// orig zettai 0x001e5cf8, mugen-1 0x001fe3d8, mugen-2 0x001e77a0, eigou-1 0x00208c10, eigou-2 0x001fefb8; cluster C03690
// Descriptive name: the pointer word kData_Ptr_2b6640_t122 (lui 0x2b / lw 0x6640 on zettai) names an object; its word at +4 is the
// tree owner (a0) and the word at self + 0x10 (read before a0 is replaced, sign-extended by lw) is the object (a1) of
// Common_RemoveTreeEntryByObjectWrapper_C00431. Frame 0x10 (ra at +0). The callee is void.
void Game_RemoveTreeEntryOfModeObject_C03690(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    const uint32_t holder = field<uint32_t>(gptr<void>(kData_Ptr_2b6640_t122), 0);
    const uint32_t owner = field<uint32_t>(gptr<void>(holder), 4);
    const int32_t object = field<int32_t>(self, 0x10);
    Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(owner), static_cast<uint64_t>(static_cast<int64_t>(object)));
}
GA2_END_DISC_NS
