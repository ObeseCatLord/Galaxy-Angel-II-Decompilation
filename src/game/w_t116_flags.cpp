// Wave t116, game: the flag-word set (C01664) and clear (C01665) routines of the object whose nested-state handlers
// C01666 .. C01668, C01717 .. C01719 they run for each single flag value.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u;
#else
    constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
#endif

    void saveRegisters(const ::ga2::GuestFrame &frame)
    {
        ::ga2::store<uint64_t>(frame.addr(), gpr(16));
        ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17));
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31));
    }

    // The listing's compare tree on the whole register `flag`: the handlers for each single flag value, each called with
    // (self, value). Other values (and 1, 0x10) call nothing.
    void runHandlers(gptr<void> self, uint64_t flag, int64_t value)
    {
        switch (flag)
        {
        case 2u:
            Game_SweepFlagsByNestingCount_C01666(self, value);
            Game_StepCounterAndSetFlag(self, value);
            Game_ApplyNestedState_C01667(self, static_cast<uint64_t>(value));
            Game_AdjustCounterAndNotifyChild_C01718(self, value);
            Game_AdjustCounterAndStoreFlags_C01668(self, static_cast<uint64_t>(value));
            break;
        case 8u:
            Game_SweepFlagsByNestingCount_C01666(self, value);
            Game_StepCounterAndSetFlag(self, value);
            break;
        case 0x20u:
        case 0x40u:
            Game_SweepFlagsByNestingCount_C01666(self, value);
            Game_StepCounterAndSetFlag(self, value);
            Game_ApplyNestedState_C01667(self, static_cast<uint64_t>(value));
            break;
        case 4u:
        case 0x80u:
            Game_SweepFlagsByNestingCount_C01666(self, value);
            Game_StepCounterAndSetFlag(self, value);
            Game_AdjustCounterAndNotifyChild_C01718(self, value);
            break;
        case 0x100u:
            Game_StepCounterAndSetFlag(self, value);
            break;
        default:
            break;
        }
    }
}

// orig zettai 0x00163938, mugen-1 0x0016dd00, mugen-2 0x001653d8, eigou-1 0x00170b20, eigou-2 0x0016e820; cluster C01664
// Descriptive name: `flag` (a whole register) selects bits of two words of the object: the guard word (+0x704; +0xba8 on mugen-1
// and eigou-2, +0xd94 on eigou-1) must have one of them set (its sign-extended value is ANDed with the whole register) and the
// current word before it (+0x700, +0xba4, +0xd90) must have none: otherwise the result is 0. Then the flag is ORed into the
// current word, Game_BuildMaskFromFlags_C01717(self) runs and the handlers of the flag run with the value 1 (the compare tree of
// the listing: 2: C01666, C01719, C01667, C01718, C01668; 4 and 0x80: C01666, C01719, C01718; 8: C01666, C01719; 0x20 and 0x40:
// C01666, C01719, C01667; 0x100: C01719; any other value, 1 and 0x10 included: none). The result is 1. Frame 0x20: s0 +0, s1 +8,
// ra +0x10.
uint32_t Game_SetFlagAndRunHandlers_C01664(gptr<void> self, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x20u);
    saveRegisters(frame);
    if ((widen(field<uint32_t>(self, kGuard)) & flag) == 0u)
        return 0u;
    const uint64_t current = widen(field<uint32_t>(self, kCurrent));
    if ((current & flag) != 0u)
        return 0u;
    field<uint32_t>(self, kCurrent) = static_cast<uint32_t>(current | flag);
    Game_BuildMaskFromFlags(self);
    runHandlers(self, flag, 1);
    return 1u;
}

// orig zettai 0x00163af0, mugen-1 0x0016deb8, mugen-2 0x00165590, eigou-1 0x00170cd8, eigou-2 0x0016e9d8; cluster C01665
// Descriptive name: the clearing twin of C01664 (guard word +0x704, current word +0x700; +0xba8 / +0xba4 on mugen-1 and eigou-2,
// +0xd94 / +0xd90 on eigou-1): the guard word must have a flag bit set and so must the current word; the
// current word then becomes (current & ~flag) (low 32 bits of the 64-bit result), C01717(self) runs and the same handlers run
// with the value 0. Result 0 when either test fails, else 1. Frame 0x20 as C01664.
uint32_t Game_ClearFlagAndRunHandlers_C01665(gptr<void> self, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x20u);
    saveRegisters(frame);
    if ((widen(field<uint32_t>(self, kGuard)) & flag) == 0u)
        return 0u;
    const uint64_t current = widen(field<uint32_t>(self, kCurrent));
    if ((current & flag) == 0u)
        return 0u;
    field<uint32_t>(self, kCurrent) = static_cast<uint32_t>(current & ~flag);
    Game_BuildMaskFromFlags(self);
    runHandlers(self, flag, 0);
    return 1u;
}

GA2_END_DISC_NS
