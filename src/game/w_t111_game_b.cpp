// t111, game (b): the end-of-change step of a Cg slot object with a stored completion callback (C01531) and the nested on/off
// switch of a group of six objects (C01667).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    void saveReg(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg])));
    }
}

// orig zettai 0x00159018, mugen-1 0x0015f4a0, mugen-2 0x0015aab0, eigou-1 0x00161500, eigou-2 0x0015fed0; cluster C01531
// descriptive name. When bit 0 of the flag word is set (Game_GetBit0OfWord1E8_C01537): the slot object is the pointer at
// (self + kBase + 4 * index + kSlotOffset) with `index` the word at kIndexOffset; when Cg_TestVisible(manager at +0x48, slot
// object) answers nonzero the change is ended with Cg_Start(0.0f, manager, slot object, 2) (index, manager and slot are read
// again for each call). Then bit 0 of the flag word is cleared and, when the callback word is nonzero, it is called with
// this = self, a1 = 4 and a2 = the argument word (jalr, signed 32 bits; result ignored). The flag test failing returns at
// once. The original saves s0 at +0, s1 at +8 and ra at +0x10 of a 0x20-byte frame; v0 is not meaningful.
// Per-disc: s1 base +4 (zettai, mugen-2) or +8; index at +0x1f0 / +0x1f4 / +0x254; slot offset +0x120 (+0x150 on eigou-1); flag word at
// +0x1e8 / +0x1ec / +0x24c; callback word at +0x1fc / +0x200 / +0x260 and its argument right after it.
void Game_EndCgSlotChange_C01531(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 4u, kIndex = 0x1f0u, kSlot = 0x120u, kFlags = 0x1e8u, kCallback = 0x1fcu, kArgument = 0x200u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 8u, kIndex = 0x254u, kSlot = 0x150u, kFlags = 0x24cu, kCallback = 0x260u, kArgument = 0x264u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kBase = 8u, kIndex = 0x1f4u, kSlot = 0x120u, kFlags = 0x1ecu, kCallback = 0x200u, kArgument = 0x204u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    saveReg(frame, 0u, 16u);
    saveReg(frame, 8u, 17u);
    saveReg(frame, 0x10u, 31u);
    if (Game_GetBit0OfWord1E8(self) == 0u)
        return;
    const uint32_t base = self.addr + kBase;
    auto slotObject = [&]() {
        const uint32_t index = field<uint32_t>(self, kIndex);
        return field<uint32_t>(gptr<void>(index * 4u + base), kSlot);
    };
    if (Cg_TestVisible(gptr<void>(field<uint32_t>(self, 0x48u)), gptr<void>(slotObject())) != 0u)
        (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48u)), gptr<void>(slotObject()), 2);
    field<uint32_t>(self, kFlags) = field<uint32_t>(self, kFlags) & 0xfffffffeu;
    const uint32_t callback = field<uint32_t>(self, kCallback);
    if (callback != 0u)
        ::ga2::call<void(gptr<void>, int32_t, int32_t)>(callback, self, 4, field<int32_t>(self, kArgument));
}

// orig zettai 0x00163dd8, mugen-1 0x0016e218, mugen-2 0x00165878, eigou-1 0x00171038, eigou-2 0x0016ed38; cluster C01667
// descriptive name: a nesting counter (word kCounter) that is decremented when `on` (the whole 64-bit register) is zero and
// incremented at the end when it is nonzero; the switch itself runs when the counter is zero after the decrement (before the
// increment for on): word kFlag = (on == 0); the word at +0x174 of **(*kData_Ptr_C01667Owner_t111 + 0xc) = (on != 0); a
// virtual call on each of the six objects of the pointer array at kObjects (slot at vtable + 0x30 for on, + 0x38 for off,
// ascending order, null entries skipped, this = object + the slot's LH adjustment; jalr typed void(gptr<void>), only a0 is
// claimed); bit 0 of the word +0x3c of the object at kObject1 set / cleared; then for on the object at kObject2 gives
// Game_GetBit1OfWordA8 (C01499) into the word kSaved and Game_SetFlagBit1 (C01498) clears its bit, for off the saved word
// (sign-extended 32 bits) is passed to Game_SetFlagBit1 again. The original saves s0 .. s3 at +0 .. +0x18 and ra at +0x20 of a
// 0x30-byte frame; v0 is not meaningful.
void Game_ApplyNestedState_C01667(gptr<void> self, uint64_t on)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCounter = 0x70cu, kFlag = 0x60cu, kObjects = 0x514u, kObject1 = 0x52cu, kObject2 = 0x530u, kSaved = 0x534u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounter = 0xd9cu, kFlag = 0xba8u, kObjects = 0x5c4u, kObject1 = 0x5dcu, kObject2 = 0x5e0u, kSaved = 0x5e4u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kCounter = 0xbb0u, kFlag = 0xa9cu, kObjects = 0x524u, kObject1 = 0x53cu, kObject2 = 0x540u, kSaved = 0x544u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    saveReg(frame, 0u, 16u);
    saveReg(frame, 8u, 17u);
    saveReg(frame, 0x10u, 18u);
    saveReg(frame, 0x18u, 19u);
    saveReg(frame, 0x20u, 31u);
    if (on == 0u)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) - 1;
    if (field<int32_t>(self, kCounter) == 0)
    {
        field<uint32_t>(self, kFlag) = on < 1u ? 1u : 0u;
        const uint32_t owner = field<uint32_t>(gptr<void>(kData_Ptr_C01667Owner_t111), 0u);
        const uint32_t inner = field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(owner), 0xcu)), 0u);
        field<uint32_t>(gptr<void>(inner), 0x174u) = on != 0u ? 1u : 0u;
        const uint32_t slotOffset = on != 0u ? 0x30u : 0x38u;
        for (uint32_t i = 0; i < 6u; ++i)
        {
            const uint32_t object = field<uint32_t>(self, kObjects + 4u * i);
            if (object == 0u)
                continue;
            const uint32_t table = field<uint32_t>(gptr<void>(object), 0u) + slotOffset;
            const int16_t adjust = field<int16_t>(gptr<void>(table), 0u);
            const uint32_t function = field<uint32_t>(gptr<void>(table), 4u);
            ::ga2::call<void(gptr<void>)>(function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
        }
        const uint32_t object1 = field<uint32_t>(self, kObject1);
        const uint32_t word = field<uint32_t>(gptr<void>(object1), 0x3cu);
        field<uint32_t>(gptr<void>(object1), 0x3cu) = on != 0u ? (word | 1u) : (word & 0xfffffffeu);
        if (on != 0u)
        {
            const uint32_t bit = Game_GetBit1OfWordA8(gptr<void>(field<uint32_t>(self, kObject2)));
            field<uint32_t>(self, kSaved) = bit;
            Game_SetFlagBit1(gptr<void>(field<uint32_t>(self, kObject2)), 0);
        }
        else
        {
            Game_SetFlagBit1(gptr<void>(field<uint32_t>(self, kObject2)), static_cast<int64_t>(field<int32_t>(self, kSaved)));
        }
    }
    if (on != 0u)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) + 1;
}

GA2_END_DISC_NS
