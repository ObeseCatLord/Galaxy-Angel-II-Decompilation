// Small game-proper functions of wave t75: a slot initialiser, a range-gated projection filter, a keyed halfword lookup that
// places three floats, two float readers (a random float of a record, a clamped ratio of a slot), the AdvMode::CRmbPhase
// update and the allocation of two file caches. Names are descriptive (no symbols); every number that differs between the
// discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t75.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00181638, mugen-2 0x001830d8; cluster C06898
// Initialises the selection words of a slot: +0x2f4 = 9, +0x1a8, +0x364, +0x1d0 and +0x2f8 cleared, +0x2fc = self. A range base
// (Game_RangeBaseOfWord168) of 1 or 0x33 clears +0x994; a range base of 10 with the word +0x6b8 zero stops there, otherwise bit 0
// of +0x3c is set. The range base is asked three times, as the original does (the second only when the first is not 1).
void Game_InitSlotState_C06898(gptr<void> self)
{
    field<int32_t>(self, 0x2F4) = 9;
    field<int32_t>(self, 0x1A8) = 0;
    field<int32_t>(self, 0x364) = 0;
    field<int32_t>(self, 0x1D0) = 0;
    field<int32_t>(self, 0x2F8) = 0;
    field<uint32_t>(self, 0x2FC) = self.addr;
    if (Game_RangeBaseOfWord168(self) == 1 || Game_RangeBaseOfWord168(self) == 0x33)
        field<int32_t>(self, 0x994) = 0;
    if (Game_RangeBaseOfWord168(self) == 10 && field<int32_t>(self, 0x6B8) == 0)
        return;
    field<uint32_t>(self, 0x3C) = field<uint32_t>(self, 0x3C) | 1u;
}

// orig zettai 0x00185c58, mugen-2 0x001876f8; cluster C06925
// Only with the range base (Game_RangeBaseOfWord168) 10: Game_FilterProjectedItems_C02338 on the object at self + 0x650 with the
// radius and the other arguments passed through.
void Game_FilterProjectedItemsInRange10_C06925(float radius, gptr<void> self, gptr<uint32_t> items, int32_t count,
                                               gptr<float> bounds, gptr<float> point)
{
    if (Game_RangeBaseOfWord168(self) != 10)
        return;
    Game_FilterProjectedItems_C02338(radius, gptr<void>(self.addr + 0x650u), items, count, bounds, point);
}
#endif

// orig zettai 0x001e13b0, mugen-1 0x001f9990, mugen-2 0x001e2e58, eigou-1 0x00204120, eigou-2 0x001fa570; cluster C03620
// key is a 64 bit register. A key in [0, count) (count: the word kCount) is searched among the count halfwords from kArr; at the
// first equal one, index i, the word kIdx is set to i and the floats follow: the word 0x3e2aaaaa to kF0 and the float
// ((2 * i - count) * 16 + 0x99) to kF1, kF2 and kF3. No match, or no key in range: nothing is written.
void Game_SelectIndexByKey_C03620(gptr<void> self, int64_t key)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x9C, kIdx = 0x98, kArr = 0x65A, kF0 = 0x674, kF1 = 0x668, kF2 = 0x66C, kF3 = 0x670;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCount = 0xA0, kIdx = 0x9C, kArr = 0x65E, kF0 = 0x678, kF1 = 0x66C, kF2 = 0x670, kF3 = 0x674;
#else // EIGOU_1
    constexpr uint32_t kCount = 0xC8, kIdx = 0xC4, kArr = 0x686, kF0 = 0x6A0, kF1 = 0x694, kF2 = 0x698, kF3 = 0x69C;
#endif
    if (key < 0)
        return;
    const int32_t count = field<int32_t>(self, kCount);
    if (!(key < static_cast<int64_t>(count)))
        return;
    if (count <= 0)
        return;
    for (int32_t i = 0; i < count; ++i)
    {
        const int16_t entry = field<int16_t>(self, kArr + 2u * static_cast<uint32_t>(i));
        if (static_cast<int64_t>(entry) != key)
            continue;
        field<int32_t>(self, kIdx) = i;
        if (i < 0) // UNVERIFIED: the listing's bltz on the counter, which only counts up from 0 below count
            return;
        field<uint32_t>(self, kF0) = 0x3E2AAAAAu;
        const uint32_t twice = static_cast<uint32_t>(i) << 1;
        const uint32_t scaled = (twice - static_cast<uint32_t>(count)) << 4;
        const float f = static_cast<float>(static_cast<int32_t>(scaled + 0x99u));
        field<float>(self, kF1) = f;
        field<float>(self, kF2) = f;
        field<float>(self, kF3) = f;
        return;
    }
}

// orig zettai 0x0016b638, mugen-1 0x00176028, mugen-2 0x0016d0d8, eigou-1 0x00179ce8, eigou-2 0x00176b48; cluster C01847
// A random float in a record: the record is the 0x38 byte entry `index` of the table the word +4 of the 0x10 byte group `group` of
// kData_RecordPtr_C01847 points at; the result is its float +0x10 plus its float +0x14 times the shared random word
// (Common_RandomNext31, converted and divided by 2147483520.0f).
float Game_RandomFloatInRecord_C01847(int32_t group, int32_t index)
{
    const uint32_t random = Common_RandomNext31();
    float f2 = static_cast<float>(static_cast<int32_t>(random));
    const float f0 = ::ga2::floatFromBits(0x4EFFFFFFu);
    const uint32_t groups = at<uint32_t>(kData_RecordPtr_C01847);
    const uint32_t offset = static_cast<uint32_t>(index) * 7u << 3;
    f2 = ::ga2::fdivS(f2, f0);
    const uint32_t group0 = groups + (static_cast<uint32_t>(group) << 4);
    const uint32_t record = at<uint32_t>(group0 + 4u) + offset;
    const float scaled = field<float>(gptr<void>(record), 0x14) * f2;
    return field<float>(gptr<void>(record), 0x10) + scaled;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0017c3c0, eigou-1 0x001801d0, eigou-2 0x0017cee0; cluster C01951
// With the state word +0x170 equal to 7 the float Game_GetFloatByState16C of the object the word +0x340 (+0x360 on eigou-1)
// holds, divided by 224.0f, is returned when it is above 1.0f (the float is asked a second time for it); 1.0f otherwise.
float Game_ClampedRatioOfSlot_C01951(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlot = 0x360;
#else
    constexpr uint32_t kSlot = 0x340;
#endif
    const float one = ::ga2::floatFromBits(0x3F800000u);
    if (field<int32_t>(self, 0x170) != 7)
        return one;
    const float divisor = ::ga2::floatFromBits(0x43600000u); // 224.0f
    const float ratio = ::ga2::fdivS(Game_GetFloatByState16C(gptr<void>(field<uint32_t>(self, kSlot))), divisor);
    if (!(one < ratio))
        return one;
    return ::ga2::fdivS(Game_GetFloatByState16C(gptr<void>(field<uint32_t>(self, kSlot))), divisor);
}
#endif

// orig zettai 0x002037b8, mugen-1 0x0021cee8, mugen-2 0x00205260, eigou-1 0x00229ba0, eigou-2 0x0021df58; cluster C04158
// AdvMode::CRmbPhase vtable slot 2 (db/vtables.tsv). With the word +0xc0 set, the float +0xc8 advances by dt, capped at the float
// +0xd0; when it was below the float +0xcc and has reached it Game_UpdateSlotReferences_C04153 runs. Then Cg_SetTime(+0xc8,
// the manager +0x48, the object +0x4c + 4 * the word +0xbc), all read again.
void AdvMode_CRmbPhase_vfn_2(gptr<void> self, float dt)
{
    if (field<int32_t>(self, 0xC0) == 0)
        return;
    const float oldTime = field<float>(self, 0xC8);
    const float limit = field<float>(self, 0xD0);
    const float sum = oldTime + dt;
    field<float>(self, 0xC8) = sum;
    const float newTime = (limit < sum) ? limit : sum;
    const float trigger = field<float>(self, 0xCC);
    field<float>(self, 0xC8) = newTime;
    if (oldTime < trigger && trigger <= newTime)
        Game_UpdateSlotReferences_C04153(self);
    const uint32_t objectAddr = (field<uint32_t>(self, 0xBC) << 2) + self.addr;
    const float t = field<float>(self, 0xC8);
    const gptr<void> manager(field<uint32_t>(self, 0x48));
    (void)Cg_SetTime(t, manager, gptr<void>(field<uint32_t>(gptr<void>(objectAddr), 0x4C)));
}

// orig zettai 0x001cc3b8, mugen-1 0x001e3ec0, mugen-2 0x001cde58, eigou-1 0x001ede00, eigou-2 0x001e4aa0; cluster C03243
// Two times: allocates 0x84 bytes (C00059), initialises it as a file cache of the size word kData_SizeTable_C03243[i] (a 64 bit
// register: the word sign-extended) on the default heap (Common_InitFileCache_C00733(obj, size, 0)) and stores it in the word
// self[i] (after the initialisation).
void Game_AllocFileCachePair_C03243(gptr<void> self)
{
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + (i << 2);
        const gptr<void> cache = C00059(0x84u);
        const uint64_t size = static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(kData_SizeTable_C03243 + (i << 2))));
        Common_InitFileCache_C00733(cache, size, 0u);
        at<uint32_t>(slot) = cache.addr;
    }
}
GA2_END_DISC_NS
