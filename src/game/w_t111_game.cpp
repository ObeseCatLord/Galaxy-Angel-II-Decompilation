// t111, game: the release of an object slot through two virtual calls (C03493).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // Stores the 64-bit register `reg` of the calling context at frame + offset, as the original's SD does (the callee
    // runs below the frame and sees these words).
    void saveReg(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg])));
    }
}

// orig zettai 0x001d9c90, mugen-1 0x001f2330, mugen-2 0x001db738, eigou-1 0x001fc668, eigou-2 0x001f2f10; cluster C03493
// descriptive name: releases the object held in the pointer slot `index` of the table at self + 0x4c. If the slot holds an
// object, a virtual-base style call is made through its vtable: vtable = word +0x18 of the object, the slot at vtable + 0x18
// holds a 16-bit this-adjustment (LH at +0) and a function (word +4) that is called with this = object + adjustment (jalr 1,
// only a0 claimed; a1 is the object left over in the register). When its 64-bit v0 is zero, the slot is read again; if it
// still holds an object, the slot at vtable + 8 is called the same way with a1 = 3 (jalr 2, result ignored); the slot word is
// cleared in that case even when it was found empty by the re-read. A nonzero v0 from the first call leaves the slot alone.
// The original saves s0 at +0 and ra at +8 of a 0x10-byte frame around both calls.
// Indirect calls: jalr 1 `uint64_t(gptr<void> this)` (the whole v0 is tested), jalr 2 `void(gptr<void> this, int32_t)`.
void Game_ReleaseSlotObject_C03493(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t slot = static_cast<uint32_t>(index) * 4u + self.addr + 0x4cu;
    saveReg(frame, 0u, 16u);
    saveReg(frame, 8u, 31u);
    const uint32_t object = field<uint32_t>(gptr<void>(slot), 0u);
    if (object == 0u)
        return;
    const uint32_t table = field<uint32_t>(gptr<void>(object), 0x18u) + 0x18u;
    const int16_t adjust = field<int16_t>(gptr<void>(table), 0u);
    const uint32_t function = field<uint32_t>(gptr<void>(table), 4u);
    const uint64_t result =
        ::ga2::call<uint64_t(gptr<void>)>(function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    if (result != 0u)
        return;
    const uint32_t again = field<uint32_t>(gptr<void>(slot), 0u);
    if (again != 0u)
    {
        const uint32_t table2 = field<uint32_t>(gptr<void>(again), 0x18u) + 8u;
        const int16_t adjust2 = field<int16_t>(gptr<void>(table2), 0u);
        const uint32_t function2 = field<uint32_t>(gptr<void>(table2), 4u);
        ::ga2::call<void(gptr<void>, int32_t)>(function2, gptr<void>(again + static_cast<uint32_t>(static_cast<int32_t>(adjust2))), 3);
    }
    field<uint32_t>(gptr<void>(slot), 0u) = 0u;
}

GA2_END_DISC_NS
