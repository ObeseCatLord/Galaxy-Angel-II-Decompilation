// Wave t117, game: four small routines. C02832 forwards to the opcode stream runner (C00497) and reports whether it returned
// non-zero; C01451 and C01380 end a CG slot change (C01531 on the object's slot pointer) and reset the slot state words; C01021
// resets a fade object and calls the method at table +0x24 of the object a global points to. No symbols: the names are
// descriptive. Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t117.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::store;

    // The whole 64-bit register of the call being served (the value the original saves with sd).
    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
}

// orig zettai 0x001bcd38, mugen-1 0x001c00e8, mugen-2 0x001be7d8, eigou-1 0x001c7340, eigou-2 0x001c0c80; cluster C02832
// Descriptive name: runs the opcode stream of `self` (Common_RunOpcodeStream_C00497 with a0 and a1 both the whole register a0, f12
// passed on untouched: the only float argument of this function) and returns 1 when its result is not 0
// (sltu v0, zero, v0 on the whole result register), else 0. Frame 0x10 with ra at its base.
uint32_t Game_RunOpcodeStreamNonZero_C02832(uint64_t self, float value)
{
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(31u));
    const int32_t result = Common_RunOpcodeStream_C00497(gptr<void>(static_cast<uint32_t>(self)), self, value);
    return (result != 0) ? 1u : 0u;
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x0015b428, mugen-2 0x00157cb8, eigou-1 0x0015d420, eigou-2 0x0015be58; cluster C01451 (not on zettai)
// Descriptive name: ends the CG slot change of the slot object at +8 (Game_EndCgSlotChange_C01531) and sets the slot state words:
// +0x10 and +0xc = 4, +0x14, +0x18 and +0x20 = -1. v0 is the last constant loaded (-1: the listing leaves it in v0 and no one
// overwrites it). Frame 0x10: s0 at +0, ra at +8.
int32_t Game_ResetCgSlotState_C01451(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    Game_EndCgSlotChange_C01531(gptr<void>(field<uint32_t>(self, 8u)));
    field<uint32_t>(self, 0x10u) = 4u;
    field<int32_t>(self, 0x20u) = -1;
    field<uint32_t>(self, 0xCu) = 4u;
    field<int32_t>(self, 0x14u) = -1;
    field<int32_t>(self, 0x18u) = -1;
    return -1;
}
#endif

// orig zettai 0x00153db0, mugen-1 0x00157d30, mugen-2 0x001546a8, eigou-1 0x00159ce0, eigou-2 0x00158ba0; cluster C01380
// Descriptive name: like C01451 on a bigger object: ends the CG slot change of the object at the slot pointer
// (Game_EndCgSlotChange_C01531), sets two state words to 4 and three to -1 and clears two bytes. v0 = -1 on return. Frame 0x10:
// s0 at +0, ra at +8.
int32_t Game_ResetCgSlotStateBig_C01380(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSlot = 0x1E4u, kA = 0xE50u, kB = 0xE68u, kC = 0xE4Cu, kD = 0xE54u, kE = 0xE58u, kF = 0xF70u, kG = 0xE70u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlot = 0x1B0u, kA = 0x10C0u, kB = 0x10D8u, kC = 0x10BCu, kD = 0x10C4u, kE = 0x10C8u, kF = 0x11E0u, kG = 0x10E0u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSlot = 0x1E8u, kA = 0xE54u, kB = 0xE6Cu, kC = 0xE50u, kD = 0xE58u, kE = 0xE5Cu, kF = 0xF74u, kG = 0xE74u;
#else // zettai, mugen-2
    constexpr uint32_t kSlot = 0x148u, kA = 0xD14u, kB = 0xD2Cu, kC = 0xD10u, kD = 0xD18u, kE = 0xD1Cu, kF = 0xE34u, kG = 0xD34u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    Game_EndCgSlotChange_C01531(gptr<void>(field<uint32_t>(self, kSlot)));
    field<uint32_t>(self, kA) = 4u;
    field<int32_t>(self, kB) = -1;
    field<uint32_t>(self, kC) = 4u;
    field<int32_t>(self, kD) = -1;
    field<int32_t>(self, kE) = -1;
    field<uint8_t>(self, kF) = 0u;
    field<uint8_t>(self, kG) = 0u;
    return -1;
}

// orig zettai 0x0013c6a8, mugen-1 0x0013d8b8, mugen-2 0x0013d258, eigou-1 0x0013d508, eigou-2 0x0013e680; cluster C01021
// Descriptive name: clears a word of the object (zettai, mugen-2: +0x68; mugen-1, eigou-2: +0xa0; eigou-1: +0x88), initialises
// the fade object the global word kData_Fade_C01021 holds (Common_InitFade), clears +8, then calls the method at +4 of the
// descriptor at (table word +0x34 of the object *kData_Object_C01021) + 0x20 with (object + the descriptor's signed halfword
// adjustment, 9, 2). v0 is that callee's whole result register. Frame 0x10: s0 at +0, ra at +8.
uint64_t Game_ResetFadeAndNotify_C01021(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCleared = 0xA0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCleared = 0x88u;
#else
    constexpr uint32_t kCleared = 0x68u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    field<uint32_t>(self, kCleared) = 0u;
    Common_InitFade(gptr<void>(at<uint32_t>(kData_Fade_C01021)));
    field<uint32_t>(self, 8u) = 0u;
    const uint32_t object = at<uint32_t>(at<uint32_t>(kData_Object_C01021));
    const uint32_t descriptor = at<uint32_t>(object + 0x34u) + 0x20u;
    const uint32_t adjusted = object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(descriptor)));
    return ::ga2::call<uint64_t(gptr<void>, int32_t, int32_t)>(at<uint32_t>(descriptor + 4u), gptr<void>(adjusted), 9, 2);
}

GA2_END_DISC_NS
