// Small functions of the game proper (wave t76): the random floats of the range table records C01848 / C01849 / C01850, the
// percentage store C01555, the four reference replacements C01515, the counted pool release C01718, the keyed range count
// C01816, the slot search with a pair copy C03477, the camera view manager slot C02696, the saved Cg start C06835 and the two
// Eigou-1 only functions C02172 (scene object reset) and C03823 (material selector). Names are descriptive (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t76.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the callees below take the whole register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // The game object: the word of the global, read where the listing reads it.
    gptr<void> holder()
    {
        return gptr<void>(at<uint32_t>(kData_Holder_t76));
    }

    // C01848 / C01849 / C01850 share this body: Common_RandomNext31 (a 31 bit non-negative word, converted with CVT.S.W) divided
    // by 0x4EFFFFFF (2147483520.0f), then the float at +minOffset of the 0x38 byte record plus the float at +minOffset + 4
    // times that. The record is entry of the array at the word +4 of the 16 byte record index of the table the global points
    // at; the offsets are the sums of the listing's SLL / SUBU / ADDU in 32 bit arithmetic.
    float randomInRecord(int32_t index, int32_t entry, uint32_t minOffset)
    {
        const int32_t random = static_cast<int32_t>(Common_RandomNext31());
        float scaled = static_cast<float>(random);
        scaled = ::ga2::fdivS(scaled, ::ga2::floatFromBits(0x4EFFFFFFu));
        const uint32_t recordOffset = ((static_cast<uint32_t>(entry) << 3) - static_cast<uint32_t>(entry)) << 3;
        const uint32_t row = at<uint32_t>(kData_RangeTable_t76) + (static_cast<uint32_t>(index) << 4);
        const uint32_t record = field<uint32_t>(gptr<void>(row), 4) + recordOffset;
        const float span = field<float>(gptr<void>(record), minOffset + 4u);
        const float minimum = field<float>(gptr<void>(record), minOffset);
        return minimum + span * scaled;
    }
}

// orig zettai 0x0016b6c0, mugen-1 0x001760b0, mugen-2 0x0016d160, eigou-1 0x00179d70, eigou-2 0x00176bd0; cluster C01848
// A random float in the record (index, entry) of the range table: the float +0x18 plus the float +0x1c times the random
// fraction (Common_RandomNext31 / 2147483520.0f). Both arguments are used in 32 bit arithmetic only.
float Game_RandomInRangeRecord_C01848(int32_t index, int32_t entry)
{
    return randomInRecord(index, entry, 0x18u);
}

// orig zettai 0x0016b748, mugen-1 0x00176138, mugen-2 0x0016d1e8, eigou-1 0x00179df8, eigou-2 0x00176c58; cluster C01849
// The same as Game_RandomInRangeRecord_C01848 with the floats +0x24 and +0x28 of the record.
float Game_RandomInRangeRecord_C01849(int32_t index, int32_t entry)
{
    return randomInRecord(index, entry, 0x24u);
}

// orig zettai 0x0016b7d0, mugen-1 0x001761c0, mugen-2 0x0016d270, eigou-1 0x00179e80, eigou-2 0x00176ce0; cluster C01850
// The same as Game_RandomInRangeRecord_C01848 with the floats +0x2c and +0x30 of the record.
float Game_RandomInRangeRecord_C01850(int32_t index, int32_t entry)
{
    return randomInRecord(index, entry, 0x2Cu);
}

// orig zettai 0x00159510, mugen-1 0x0015f9d0, mugen-2 0x0015afb0, eigou-1 0x00161a50, eigou-2 0x00160408; cluster C01555
// Stores (total - part) / total * 100000.0f, truncated (CVT.W.S), in the word at +0x8b54 of self (+0x9db0 mugen-1, +0x8b5c
// mugen-2, +0xaec4 eigou-1, +0x9db4 eigou-2). total and part are whole registers: 0 is stored when total <= 0 or part < 0
// (signed 64 bit); the conversions and the subtraction use the low words. A negative result is stored as 0.
void Game_StorePercentageWord_C01555(gptr<void> self, int64_t total, int64_t part)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kOffset = 0x8B54u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kOffset = 0x9DB0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffset = 0x8B5Cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0xAEC4u;
#else // EIGOU_2
    constexpr uint32_t kOffset = 0x9DB4u;
#endif
    if (total <= 0 || part < 0)
    {
        field<uint32_t>(self, kOffset) = 0u;
        return;
    }
    const int32_t difference = static_cast<int32_t>(static_cast<uint32_t>(total) - static_cast<uint32_t>(part));
    const float whole = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(total)));
    float fraction = static_cast<float>(difference);
    fraction = ::ga2::fdivS(fraction, whole);
    fraction = fraction * ::ga2::floatFromBits(0x47C35000u);
    const int32_t value = ::ga2::cvtWS(fraction);
    field<int32_t>(self, kOffset) = value;
    if (value >= 0)
        return;
    field<uint32_t>(self, kOffset) = 0u;
}

// orig zettai 0x001584f8, mugen-1 0x0015e948, mugen-2 0x00159f90, eigou-1 0x001609a8, eigou-2 0x0015f378; cluster C01515
// The four words +0x54 .. +0x60 of self are references: every non-zero one i replaces the reference (Common_ReplaceReference_C00617
// with the word +0x48 of self as the owner object) with the word +0x68 when the word +0x74 equals i, else +0x64.
void Game_ReplaceFourReferences_C01515(gptr<void> self)
{
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t reference = field<uint32_t>(self, 0x54u + 4u * static_cast<uint32_t>(i));
        if (reference == 0u)
            continue;
        const uint32_t selector = field<uint32_t>(self, 0x74);
        const uint32_t owner = field<uint32_t>(self, 0x48);
        if (static_cast<int32_t>(selector) == i)
            Common_ReplaceReference_C00617(widen(owner), widen(reference), widen(field<uint32_t>(self, 0x68)));
        else
            Common_ReplaceReference_C00617(widen(owner), widen(reference), widen(field<uint32_t>(self, 0x64)));
    }
}

// orig zettai 0x00165808, mugen-1 0x0016fad0, mugen-2 0x001672a8, eigou-1 0x001737a0, eigou-2 0x001705f0; cluster C01718
// A counter (the word +0x710 of self; +0xbb4 mugen-1 and eigou-2, +0xda0 eigou-1) guards the child pointer +0x7c4 (+0xc7c, +0xe68):
// with flag == 0 (whole register) the counter is decremented first, and when it is then zero the child goes to Game_C02967
// (flag == 0) or Game_C02966; with a non-zero flag the counter is incremented at the end (re-read after the call).
void Game_AdjustCounterAndNotifyChild_C01718(gptr<void> self, int64_t flag)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCounter = 0xBB4u, kChild = 0xC7Cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounter = 0xDA0u, kChild = 0xE68u;
#else // ZETTAI, MUGEN_2
    constexpr uint32_t kCounter = 0x710u, kChild = 0x7C4u;
#endif
    if (flag == 0)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) - 1;
    if (field<int32_t>(self, kCounter) == 0)
    {
        if (flag == 0)
            Game_C02967(gptr<void>(field<uint32_t>(self, kChild)));
        else
            Game_C02966(gptr<void>(field<uint32_t>(self, kChild)));
    }
    if (flag == 0)
        return;
    field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) + 1;
}

// orig zettai 0x00169978, mugen-1 0x001743a8, mugen-2 0x0016b418, eigou-1 0x00177fd0, eigou-2 0x00174ec8; cluster C01816
// The vector at +4 of self holds 0x18 byte entries between its words +4 and +8 (their count is (end - begin) >> 3 times
// 0xaaaaaaab, low 32 bits, the exact division by 3). With 0 <= index < count (index is a whole signed register) the result is the
// count of Game_CountSelectedRangeEntries_C06827 (Game_CountUnskippedPostEffectEntries_C01801 on eigou-1) on the entry
// begin + 0x18 index with selection and ring passed through (a tail call); else 0.
int32_t Game_CountEntriesOfIndexedRange_C01816(gptr<void> self, int64_t index, uint64_t selection, uint64_t ring)
{
    const gptr<void> vector(self.addr + 4u);
    const uint32_t begin = field<uint32_t>(vector, 4);
    const uint32_t end = field<uint32_t>(vector, 8);
    const int32_t span = static_cast<int32_t>(end - begin) >> 3;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(span) * 0xAAAAAAABu);
    if (index < 0)
        return 0;
    if (!(index < static_cast<int64_t>(count)))
        return 0;
    const uint32_t entryOffset = (static_cast<uint32_t>(index) + (static_cast<uint32_t>(index) << 1)) << 3;
    const gptr<void> entry(begin + entryOffset);
#if GA2_DISC_IS(EIGOU_1)
    return Game_CountUnskippedPostEffectEntries_C01801(entry, selection, ring);
#else
    return Game_CountSelectedRangeEntries_C06827(entry, selection, ring);
#endif
}

// orig zettai 0x001d8a48, mugen-1 0x001f10e8, mugen-2 0x001da4f0, eigou-1 0x001fb420, eigou-2 0x001f1cc8; cluster C03477
// The words +0x50 + 8 i of self (i below 3 on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on eigou-1) point at objects; the
// first non-zero one whose word +8 equals key (a whole 64 bit register; the word is read sign-extended) is the match i. Then
// the object word +0x10 of the slot (read again) and the index go to C07193 (zettai, mugen-2) or ShortB3_C03324 (the others)
// with the two output pointers, and 1 is returned; with no match 0 is returned and nothing is written.
uint32_t Game_CopyPairOfMatchingSlot_C03477(gptr<void> self, uint64_t key, uint64_t index, gptr<void> outA, gptr<void> outB)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kSlots = 3;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kSlots = 6;
#else // MUGEN_1, EIGOU_2
    constexpr int32_t kSlots = 4;
#endif
    int32_t found = -1;
    for (int32_t i = 0; i < kSlots; ++i)
    {
        const uint32_t object = field<uint32_t>(self, 0x50u + 8u * static_cast<uint32_t>(i));
        if (object == 0u)
            continue;
        if (widen(field<uint32_t>(gptr<void>(object), 8)) == key)
        {
            found = i;
            break;
        }
    }
    if (!(found >= 0))
        return 0u;
    const uint32_t slot = field<uint32_t>(self, 0x50u + (static_cast<uint32_t>(found) << 3));
    const gptr<void> table(field<uint32_t>(gptr<void>(slot), 0x10));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C07193(table, index, gptr<uint32_t>(outA.addr), gptr<uint32_t>(outB.addr));
#else
    ShortB3_C03324(table, index, outA, outB);
#endif
    return 1u;
}

// orig zettai 0x001aa660, mugen-1 0x001b8800, mugen-2 0x001ac100, eigou-1 0x001be268, eigou-2 0x001b9398; cluster C02696
// CSLGCameraViewManager::vfn_3 (RTTI, db/vtables.tsv). Game_SetFlagBit1 of the holder object (word +0x530; +0x540 mugen-1 and
// eigou-2, +0x5e0 eigou-1) with 1, then (mugen-1, eigou-1, eigou-2 only) Game_StoreWordAndMaybeClear_C03197 of its word +0x160
// with 1; Game_SetupCameraAngles_C02709 on the entry of the table at the word +0xc of the camera table global that the index
// picks (Game_GetWord448 of the holder on zettai and mugen-2, the holder word +0x450, +0x4f0 on eigou-1, on the others); finally
// the word +4 of self takes the word +0x28 of the object at the holder word +0x514 (+0x524 mugen-1 and eigou-2, +0x5c4 eigou-1).
void CSLGCameraViewManager_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_SetFlagBit1(gptr<void>(field<uint32_t>(holder(), 0x530)), 1);
    const gptr<void> cameraTable(at<uint32_t>(kData_CameraTable_t76));
    const uint32_t list = field<uint32_t>(cameraTable, 0xC);
    const uint32_t index = Game_GetWord448(holder());
    Game_SetupCameraAngles_C02709(gptr<void>(at<uint32_t>(list + (index << 2))));
    const gptr<void> object(field<uint32_t>(holder(), 0x514));
    field<uint32_t>(self, 4) = field<uint32_t>(object, 0x28);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlagOwner = 0x5E0u, kIndex = 0x4F0u, kObject = 0x5C4u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kFlagOwner = 0x540u, kIndex = 0x450u, kObject = 0x524u;
#endif
    Game_SetFlagBit1(gptr<void>(field<uint32_t>(holder(), kFlagOwner)), 1);
    Game_StoreWordAndMaybeClear_C03197(gptr<void>(field<uint32_t>(holder(), 0x160)), 1);
    const gptr<void> cameraTable(at<uint32_t>(kData_CameraTable_t76));
    const uint32_t index = field<uint32_t>(holder(), kIndex);
    const uint32_t list = field<uint32_t>(cameraTable, 0xC);
    Game_SetupCameraAngles_C02709(gptr<void>(at<uint32_t>(list + (index << 2))));
    const gptr<void> object(field<uint32_t>(holder(), kObject));
    field<uint32_t>(self, 4) = field<uint32_t>(object, 0x28);
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0016cb08, mugen-2 0x0016e5a8; cluster C06835
// When the word +0x168 of self is set: Cg_SetVisible(manager, the object at +0x160, 1) and Cg_Start(0.0f, manager, object, 1)
// with the manager from Game_GetWord458 of the holder object (read again for each call), then the low word of value is stored at
// +0x16c. Nothing is written when +0x168 is zero. Returns the result of Cg_Start (v0 stays as it leaves the callee), 0 (the
// word +0x168 left in v0) when nothing is done, as C01889 does.
int32_t Game_ApplySavedCg_C06835(gptr<void> self, uint32_t value)
{
    if (field<uint32_t>(self, 0x168) == 0u)
        return 0;
    Cg_SetVisible(gptr<void>(Game_GetWord458(holder())), gptr<void>(field<uint32_t>(self, 0x160)), 1);
    const int32_t result =
        Cg_Start(0.0f, gptr<void>(Game_GetWord458(holder())), gptr<void>(field<uint32_t>(self, 0x160)), 1);
    field<uint32_t>(self, 0x16C) = value;
    return result;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00192238; cluster C02172
// Resets the scene object self: the word +0x35c takes phase, the floats +0x370 / +0x374 / +0x378 take x / y / z, the words
// +0x720, +0x240, +0x36c and +0x360 are cleared and +0x368 takes self itself. With the word +0x170 equal to 3 the record
// Game_GetTableWord174(holder, holder word +0x5fc) (only asked for when that word is positive) has its word +0xba4 cleared when
// the record exists. Ends with Game_StepSceneState_C02146(self).
void Game_ResetSceneObject_C02172(float x, float y, float z, gptr<void> self, uint32_t phase)
{
    field<uint32_t>(self, 0x35C) = phase;
    const int32_t kind = field<int32_t>(self, 0x170);
    field<float>(self, 0x370) = x;
    field<float>(self, 0x374) = y;
    field<float>(self, 0x378) = z;
    field<uint32_t>(self, 0x720) = 0u;
    field<uint32_t>(self, 0x240) = 0u;
    field<uint32_t>(self, 0x36C) = 0u;
    field<uint32_t>(self, 0x360) = 0u;
    field<uint32_t>(self, 0x368) = self.addr;
    if (kind == 3)
    {
        const gptr<void> game = holder();
        const int32_t index = field<int32_t>(game, 0x5FC);
        uint32_t record = 0u;
        if (0 < index)
            record = Game_GetTableWord174(game, index);
        if (record != 0u)
            field<uint32_t>(gptr<void>(record), 0xBA4) = 0u;
    }
    Game_StepSceneState_C02146(self);
}

// orig eigou-1 0x00214008; cluster C03823
// With eventWord (a whole register) zero: Game_SetMaterialName_C04057(the global object, 7, 0, 0), then again with 9 when mode
// (a whole signed register) is positive, else with 7. Always returns 3.
uint32_t Game_SelectMaterialByMode_C03823(uint64_t unused0, uint64_t unused1, uint64_t eventWord, int64_t mode)
{
    (void)unused0;
    (void)unused1;
    if (eventWord == 0u)
    {
        Game_SetMaterialName_C04057(gptr<void>(at<uint32_t>(kData_MaterialGlobal_t76)), 7u, 0u, 0u);
        const uint32_t selector = mode > 0 ? 9u : 7u;
        Game_SetMaterialName_C04057(gptr<void>(at<uint32_t>(kData_MaterialGlobal_t76)), selector, 0u, 0u);
    }
    return 3u;
}
#endif
GA2_END_DISC_NS
