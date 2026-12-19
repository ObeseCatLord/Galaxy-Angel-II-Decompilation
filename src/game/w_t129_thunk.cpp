// t129, game: the natives of this slice that call through a function pointer: C06758 and C07366.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t129.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The register image of a 32 bit result (addu / addiu / lw sign-extend).
    inline uint64_t sx32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x147d30, mugen-1 0x14aad8, mugen-2 0x148598, eigou-2 0x14b660; cluster C06758 (no code on eigou-1)
// Descriptive name. The word at +0x10 is an index (negative: result 0); the word at +8 + index * 4 selects a slot of the table at
// +0x2c, whose entry object has a thunk record at word +0x10 + 0x18: a halfword adjust and a function pointer at +4. Calls it
// (jalr, ga2::call) with a0 = entry + adjust (32 bit sum) and returns its v0. Frame 0x10: ra at 0.
uint64_t Game_CallSelectedEntryThunk_C06758(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const int32_t index = field<int32_t>(self, 0x10u);
    if (index < 0)
        return 0u;
    const uint32_t slot = field<uint32_t>(gptr<void>(self.addr + (static_cast<uint32_t>(index) << 2)), 8u);
    const uint32_t entry = field<uint32_t>(gptr<void>(self.addr + (slot << 2)), 0x2cu);
    const uint32_t record = field<uint32_t>(gptr<void>(entry), 0x10u) + 0x18u;
    const int16_t adjust = field<int16_t>(gptr<void>(record), 0u);
    const uint32_t function = field<uint32_t>(gptr<void>(record), 4u);
    const uint64_t a0 = sx32(entry + static_cast<uint32_t>(static_cast<int32_t>(adjust)));
    return ::ga2::call<uint64_t(uint64_t)>(function, a0);
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x13e6e0; cluster C07366 (this cluster exists on eigou-2 only)
// Descriptive name. Sets the state word +0xA0 to 8, runs Common_InitFade on the object the global word kData_Ptr_FadeA_2d3e74_t129
// holds, clears +8, then calls a thunk of the object kData_Ptr_ObjectB_2d3bc0_t129 names (first word: the target object; its
// vtable word +0x34 + 0x20: halfword adjust, function pointer at +4) with (target + adjust, 9, 3) (jalr, ga2::call) and returns its
// v0. Frame 0x10: s0 at 0, ra at 8.
uint64_t Game_StartFadeState8_C07366(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    field<uint32_t>(self, 0xa0u) = 8u;
    Common_InitFade(gptr<void>(at<uint32_t>(kData_Ptr_FadeA_2d3e74_t129)));
    field<uint32_t>(self, 8u) = 0u;
    const uint32_t holder = at<uint32_t>(kData_Ptr_ObjectB_2d3bc0_t129);
    const uint32_t target = at<uint32_t>(holder);
    const uint32_t record = field<uint32_t>(gptr<void>(target), 0x34u) + 0x20u;
    const int16_t adjust = field<int16_t>(gptr<void>(record), 0u);
    const uint32_t function = field<uint32_t>(gptr<void>(record), 4u);
    const uint64_t a0 = sx32(target + static_cast<uint32_t>(static_cast<int32_t>(adjust)));
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, a0, 9u, 3u);
}
#endif
GA2_END_DISC_NS
