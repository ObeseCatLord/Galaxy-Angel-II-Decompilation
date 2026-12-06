// Slot-table functions of the game proper (wave t15): the object holder keeps its effect objects in a table of 8 byte slots
// at +0x50 (the object pointer is the first word of each slot). Two functions find the object whose word +8 equals a key and
// rewrite its state words (+0x5c .. +0x6c), one summarises every slot into an 8 byte record. The number of slots and the state
// word offsets differ between the discs; every number is taken from that disc's instruction listing. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // number of slots walked (the loop bounds of the listings: 3 on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on eigou-1)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSlots = 4;
#else
    constexpr uint32_t kSlots = 3;
#endif
}

// orig zettai 0x001d8968, mugen-1 0x001f0f88, mugen-2 0x001da410, eigou-1 0x001fb2c0, eigou-2 0x001f1b68; cluster C03474
// Finds the first slot whose object has the word +8 equal to key (compared as 64 bits with the sign-extended word) and resets
// it: -1 to +0x5c (+0x60 on eigou-1), 0 to the next words (+0x60, +0x64; eigou-1 +0x64, +0x68), then
// Game_SetBit0ClearWordA0(word +0x10, 0) - on mugen-1, eigou-1 and eigou-2 only when that word is not 0.
void Game_ResetSlotObjectByKey(gptr<void> self, int64_t key)
{
    for (uint32_t i = 0; i < kSlots; ++i)
    {
        const uint32_t obj = field<uint32_t>(self, 0x50u + i * 8u);
        if (obj == 0u)
            continue;
        const gptr<void> o(obj);
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key)
            continue;
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t target = field<uint32_t>(o, 0x10);
        field<uint32_t>(o, 0x60) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x64) = 0u;
        field<uint32_t>(o, 0x68) = 0u;
        if (target != 0u)
            Game_SetBit0ClearWordA0(gptr<void>(target), 0);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t target = field<uint32_t>(o, 0x10);
        field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x60) = 0u;
        field<uint32_t>(o, 0x64) = 0u;
        if (target != 0u)
            Game_SetBit0ClearWordA0(gptr<void>(target), 0);
#else
        field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x60) = 0u;
        field<uint32_t>(o, 0x64) = 0u;
        Game_SetBit0ClearWordA0(gptr<void>(field<uint32_t>(o, 0x10)), 0);
#endif
        return;
    }
}

// orig zettai 0x001d88c8, mugen-1 0x001f0ee8, mugen-2 0x001da370, eigou-1 0x001fb1d8, eigou-2 0x001f1ac8; cluster C03473
// Finds a slot whose object has the word +8 equal to key (64-bit compare with the sign-extended word; eigou-1 also takes every
// slot whose object has the word +0x70 set, and visits all six slots) and sets its state: with index < 0 (sign of all 64 bits) the
// reset of Game_ResetSlotObjectByKey (-1, 0, 0 and the Game_SetBit0ClearWordA0 call), otherwise the index (low word) at +0x5c,
// a3 at +0x60, 0 at +0x68 and Common_GetRecordTarget(kData_RecordMgr_2b68ec, index) at +0x64. eigou-1 uses +0x60 for the index,
// +0x64 for a3, +0x6c = 0 and +0x68 for the record target. The other discs stop at the first match.
void Game_SetSlotObjectState(gptr<void> self, int64_t key, int64_t index, uint32_t value)
{
    for (uint32_t i = 0; i < kSlots; ++i)
    {
        const uint32_t obj = field<uint32_t>(self, 0x50u + i * 8u);
        if (obj == 0u)
            continue;
        const gptr<void> o(obj);
#if GA2_DISC_IS(EIGOU_1)
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key && field<int32_t>(o, 0x70) == 0)
            continue;
        if (index >= 0)
        {
            field<uint32_t>(o, 0x60) = static_cast<uint32_t>(index);
            field<uint32_t>(o, 0x64) = value;
            field<uint32_t>(o, 0x6C) = 0u;
            const gptr<void> target = Common_GetRecordTarget(gptr<void>(at<uint32_t>(kData_RecordMgr_2b68ec)), static_cast<int32_t>(index));
            field<uint32_t>(o, 0x68) = target.addr;
        }
        else
        {
            const uint32_t target = field<uint32_t>(o, 0x10);
            field<uint32_t>(o, 0x60) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x64) = 0u;
            field<uint32_t>(o, 0x68) = 0u;
            if (target != 0u)
                Game_SetBit0ClearWordA0(gptr<void>(target), 0);
        }
#else
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key)
            continue;
        if (index >= 0)
        {
            field<uint32_t>(o, 0x60) = value;
            field<uint32_t>(o, 0x5C) = static_cast<uint32_t>(index);
            field<uint32_t>(o, 0x68) = 0u;
            const gptr<void> target = Common_GetRecordTarget(gptr<void>(at<uint32_t>(kData_RecordMgr_2b68ec)), static_cast<int32_t>(index));
            field<uint32_t>(o, 0x64) = target.addr;
        }
        else
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t target = field<uint32_t>(o, 0x10);
            field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x60) = 0u;
            field<uint32_t>(o, 0x64) = 0u;
            if (target != 0u)
                Game_SetBit0ClearWordA0(gptr<void>(target), 0);
#else
            field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x60) = 0u;
            field<uint32_t>(o, 0x64) = 0u;
            Game_SetBit0ClearWordA0(gptr<void>(field<uint32_t>(o, 0x10)), 0);
#endif
        }
        return;
#endif
    }
}

// orig mugen-1 0x001efdc0, eigou-1 0x001f9ee0, eigou-2 0x001f09a0; cluster C03424
// Summarises the slots (4; 6 on eigou-1) into 8 byte records at out: an empty slot gives (word 0, halfword -1, bytes 0, 0);
// otherwise word +0 = the object's word +0xc, halfword +4 = the low half of its word +8, byte +6 = Cg_GetWord0C(object +4,
// object +0x18) - 0x4b0 (low byte) and byte +7 = flags: 1 when Game_GetBit1OfWord0, 2 when Game_GetBit4OfWord0, 4 when
// Game_GetBit2 of the object at +0x10 (each only when that pointer is not 0); eigou-1 adds 8 for Game_GetBit5OfWord0 and 0x10
// when the object's word +0x70 is not 0.
void Game_SummariseSlots(gptr<void> self, gptr<void> out)
{
    uint32_t dst = out.addr;
    for (uint32_t i = 0; i < kSlots; ++i, dst += 8u)
    {
        const uint32_t obj = field<uint32_t>(self, 0x50u + i * 8u);
        const gptr<void> d(dst);
        if (obj == 0u)
        {
            field<uint16_t>(d, 4) = 0xFFFFu;
            field<uint32_t>(d, 0) = 0u;
            field<uint8_t>(d, 6) = 0;
            field<uint8_t>(d, 7) = 0;
            continue;
        }
        const gptr<void> o(obj);
        const uint32_t w0c = field<uint32_t>(o, 0xC);
        const uint32_t w8 = field<uint32_t>(o, 8);
        field<uint32_t>(d, 0) = w0c;
        field<uint16_t>(d, 4) = static_cast<uint16_t>(w8);
        const uint32_t id = Cg_GetWord0C(gptr<void>(field<uint32_t>(o, 4)), gptr<void>(field<uint32_t>(o, 0x18)));
        field<uint8_t>(d, 7) = 0;
        field<uint8_t>(d, 6) = static_cast<uint8_t>(id - 0x4B0u);
        uint32_t flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit1OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 1u);
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit4OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 2u);
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit2(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 4u);
#if GA2_DISC_IS(EIGOU_1)
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit5OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 8u);
        if (field<uint32_t>(o, 0x70) != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 0x10u);
#endif
    }
}
GA2_END_DISC_NS
