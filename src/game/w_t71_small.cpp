// Small functions of the game proper (wave t71): the empty element loops C03220, the projected item gate C06923, the stream seek
// C07144, the Cg list and slot steppers C07186 / C07206 / C01369, the reference replacer C01066, the config window handler C01063,
// the record initialiser C01208, the row copy C02033, the state slot update C02731 and the mode result C03608. Names are
// descriptive (no symbols; the vtable hint CConfigWin1::vfn_8 is the dossier's); every number that differs between the discs is
// taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t71.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the callees below take the whole register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x001cb4d8, mugen-1 0x001e2fe0, mugen-2 0x001ccf78, eigou-1 0x001ecf20, eigou-2 0x001e3bc0; cluster C03220
// Two element loops of a vector destructor whose body is gone: the vectors at +0x140 and +0x150 hold words +4 (begin) and +8
// (end); the element count is ((end - begin) >> 2) * 0xba2e8ba3 (the exact division by 11, low 32 bits). Each loop only counts a
// positive count down to zero (register-only, no memory access), so nothing is written. What the original leaves in v0 is the
// second count when it is not positive, else 0 (the first loop's value is overwritten by the second count).
int32_t Game_SkipVectorElementLoops_C03220(gptr<void> self)
{
    // First loop (vector +0x140): the count is computed and counted down, the result is not used afterwards.
    const gptr<void> second(self.addr + 0x150u);
    const int32_t span = static_cast<int32_t>(field<uint32_t>(second, 8) - field<uint32_t>(second, 4)) >> 2;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(span) * 0xBA2E8BA3u);
    return count > 0 ? 0 : count;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00185b60, mugen-2 0x00187600; cluster C06923
// When Game_RangeBaseOfWord168(self) is 10 the call is forwarded to Game_CollectProjectedItems_C02337 with the scene self + 0x650
// and the remaining arguments unchanged (result returned); otherwise 0.
int32_t Game_CollectProjectedItemsIfRange10_C06923(float radius, gptr<void> self, gptr<float> screenOut, gptr<float> vectorOut,
                                                   int32_t cap, gptr<float> clip, gptr<float> point)
{
    if (Game_RangeBaseOfWord168(self) != 10)
        return 0;
    return Game_CollectProjectedItems_C02337(radius, gptr<void>(self.addr + 0x650u), screenOut, vectorOut, cap, clip, point);
}

// orig zettai 0x001bc600, mugen-2 0x001be0a0; cluster C07144
// With the holder state (Game_GetWord448) equal to 2: the slot Game_GetTableWord174(holder, holder word +0x544) must exist, have a
// non-zero word +0x364 and its word +0x5ec must equal the script byte 0 (Common_GetIndexedByte2(self, 0)); then self is sought to
// its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0. The holder global is read again before
// the table lookup, as the listing does.
uint32_t Game_SeekStreamIfSlotWord5ECIsByte0_C07144(gptr<void> self)
{
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_Holder_t71))) != 2u)
        return 0u;
    const gptr<void> holder(at<uint32_t>(kData_Holder_t71));
    const gptr<void> slot(Game_GetTableWord174(holder, static_cast<int32_t>(field<uint32_t>(holder, 0x544))));
    if (slot.addr == 0u)
        return 0u;
    if (field<uint32_t>(slot, 0x364) == 0u)
        return 0u;
    const int32_t wanted = field<int32_t>(slot, 0x5EC);
    if (wanted != Common_GetIndexedByte2(self, 0u))
        return 0u;
    const gptr<uint32_t> stream(self.addr);
    const uint32_t word = Common_GetTableWord(stream, 0);
    Common_SeekStream(stream, static_cast<int32_t>(word));
    return 0u;
}

// orig zettai 0x001ca628, mugen-2 0x001cc0c8; cluster C07186
// Cg_SetFloats60(a, b, manager, entry) for every entry of the pointer list begin +4 / end +8 (manager = Game_GetWord458 of the
// holder global, read before every call); b equal to -1.0 means "same as a". The end word is read again after every pass.
void Game_SetCgListFloats60W458_C07186(float a, float b, gptr<void> self)
{
    float second = b;
    if (b == -1.0f)
        second = a;
    uint32_t cursor = field<uint32_t>(self, 4);
    if (cursor == field<uint32_t>(self, 8))
        return;
    do
    {
        const gptr<void> manager(Game_GetWord458(gptr<void>(at<uint32_t>(kData_Holder_t71))));
        const gptr<void> entry(field<uint32_t>(gptr<void>(cursor), 0));
        cursor += 4u;
        (void)Cg_SetFloats60(a, second, manager, entry);
    } while (cursor != field<uint32_t>(self, 8));
}

// orig zettai 0x001d8018, mugen-2 0x001d9ac0; cluster C07206
// Slot gap timer: nothing unless the words +0x64 (gap object) and +0x60 (slot id) are set. When the slot manager (global) says the
// id's slot has flag bit 0 (Common_IsSlotFlagSet) the time +0x68 grows by delta and Common_IsTimeInGap(gap object, new time)
// goes to Game_SetBit0ClearWordA0 of the child at +0x10 (tail call); else +0x60 = 0, +0x5c = -1, +0x64 = 0 and the child gets 0.
void Game_StepSlotGapTimer_C07206(float delta, gptr<void> self)
{
    if (field<uint32_t>(self, 0x64) == 0u)
        return;
    const uint32_t id = field<uint32_t>(self, 0x60);
    if (id == 0u)
        return;
    if (Common_IsSlotFlagSet(gptr<void>(at<uint32_t>(kData_SlotMgr_t71)), static_cast<int64_t>(widen(id))) != 0u)
    {
        const float time = field<float>(self, 0x68) + delta;
        const gptr<void> gap(field<uint32_t>(self, 0x64));
        field<float>(self, 0x68) = time;
        const uint32_t inGap = Common_IsTimeInGap(gap, time);
        Game_SetBit0ClearWordA0(gptr<void>(field<uint32_t>(self, 0x10)), static_cast<int64_t>(widen(inGap)));
        return;
    }
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x5C) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x64) = 0u;
    Game_SetBit0ClearWordA0(gptr<void>(field<uint32_t>(self, 0x10)), 0);
}
#endif

// orig zettai 0x0013ea98, mugen-1 0x001409d0, mugen-2 0x0013f648, eigou-1 0x001405e0, eigou-2 0x00141800; cluster C01063
// (vtable slot 8 of CConfigWin1 per the dossier's name hint.) Does nothing while the word +8 is zero. Otherwise Game_GetWord1F0(arg)
// and Game_GetWord_C01540(arg) are read (C01539 first on zettai / mugen-2, C01540 first on the other discs; the first result is
// kept). Mode (a whole register) 0 with the second getter non-zero, or with it zero and the first one not 0x1e, clears +8; with
// the second getter zero and the first one 0x1e it stores 2 at +0xc and clears +8. Mode 1 clears +8; other modes change nothing.
void CConfigWin1_vfn_8(gptr<void> self, gptr<void> arg, int64_t mode)
{
    if (field<uint32_t>(self, 8) == 0u)
        return;
#if GA2_FAMILY_IS(A)
    const int32_t first = static_cast<int32_t>(Game_GetWord1F0(arg));
#else
    const int32_t first = Game_GetWord_C01540(arg);
#endif
    if (mode == 0)
    {
#if GA2_FAMILY_IS(A)
        const int32_t second = Game_GetWord_C01540(arg);
#else
        const int32_t second = static_cast<int32_t>(Game_GetWord1F0(arg));
#endif
        if (second == 0)
        {
            if (first != 0x1E)
            {
                field<uint32_t>(self, 8) = 0u;
                return;
            }
            field<uint32_t>(self, 0xC) = 2u;
        }
        field<uint32_t>(self, 8) = 0u;
        return;
    }
    if (mode == 1)
        field<uint32_t>(self, 8) = 0u;
}

// orig zettai 0x0013eb40, mugen-1 0x00140a78, mugen-2 0x0013f6f0, eigou-1 0x00140688, eigou-2 0x001418a8; cluster C01066
// Replaces the three references at +0x28 + 4 i (i = 0 .. 2) with Common_ReplaceReference_C00617(word +0x20, reference, value); the
// value is the word +0x38 for the entry the word +0x3c names and the word +0x34 for the others.
void Game_ReplaceThreeReferences_C01066(gptr<void> self)
{
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const uint32_t current = field<uint32_t>(self, 0x3C);
        const uint32_t reference = field<uint32_t>(self, 0x28u + 4u * i);
        const uint32_t offset = (current ^ i) != 0u ? 0x30u : 0x34u;
        const uint64_t a0 = widen(field<uint32_t>(self, 0x20));
        const uint64_t value = widen(field<uint32_t>(self, 4u + offset));
        (void)Common_ReplaceReference_C00617(a0, widen(reference), value);
    }
}

// orig zettai 0x00147510, mugen-1 0x0014a340, mugen-2 0x00147db8, eigou-1 0x0014b670, eigou-2 0x0014af08; cluster C01208
// Initialises a record: the word +0 = 0, a float tuple (bit patterns 0x3d4ccccc twice, 0xbdeeeeee, 0x3deeeeee) through
// Game_StoreFloatTuple_C01209, small flag words (+4, +8, +0xc; +0x10 and +0x18 on B / C), the floats (0, 0, 1.0) at +0x58 (+0x68 on
// B / C), zero words at +0x54 (+0x5c .. +0x64 on B / C), and a 0x40 byte block (+0x14, +0x1c on B / C) cleared by a tail call of
// Libc_memset, whose result is returned. The stores keep the listing's order around the tuple call.
gptr<void> Game_InitFloatRecord_C01208(gptr<void> self)
{
    const float f12 = floatFromBits(0x3D4CCCCCu);
    const float f13 = f12;
    const float f14 = floatFromBits(0xBDEEEEEEu);
    const float f15 = floatFromBits(0x3DEEEEEEu);
    const float one = floatFromBits(0x3F800000u);
    const float zero = floatFromBits(0u);
    field<uint32_t>(self, 0) = 0u;
#if GA2_FAMILY_IS(A)
    field<uint32_t>(self, 0x54) = 0u;
    Game_StoreFloatTuple_C01209(self, f12, f13, f14, f15);
    field<float>(self, 0x60) = one;
    field<float>(self, 0x58) = zero;
    field<uint32_t>(self, 0xC) = 1u;
    field<float>(self, 0x5C) = zero;
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 8) = 1u;
    return Libc_memset(gptr<void>(self.addr + 0x14u), 0, 0x40u);
#else
    field<uint32_t>(self, 0x5C) = 0u;
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x64) = 0u;
    Game_StoreFloatTuple_C01209(self, f12, f13, f14, f15);
    field<float>(self, 0x70) = one;
    field<float>(self, 0x68) = zero;
    field<uint32_t>(self, 0x18) = 1u;
    field<float>(self, 0x6C) = zero;
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 1u;
    field<uint32_t>(self, 0x10) = 1u;
    return Libc_memset(gptr<void>(self.addr + 0x1Cu), 0, 0x40u);
#endif
}

// orig zettai 0x001539d8, mugen-1 0x00157958, mugen-2 0x001542d0, eigou-1 0x00159908, eigou-2 0x001587c8; cluster C01369
// With the Cg object at +4 set: Cg_SetTime((float) word * (1/60 as 0x3c888888), manager +0, object +4), then Cg_SetBit30(manager,
// object, flag word == 0) for the two objects at +0x110 / +0x114 (+0x180 / +0x184 mugen-1 and eigou-2, +0x148 / +0x14c eigou-1) and
// Cg_SetBit30(manager, object at the next word, the flag word itself). The flag word is read again before every call.
void Game_StepCgTimeAndBit30_C01369(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTime = 0xE38u, kObjects = 0x180u, kLast = 0x188u, kFlag = 0xE44u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTime = 0x10A4u, kObjects = 0x148u, kLast = 0x150u, kFlag = 0x10B4u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kTime = 0xE3Cu, kObjects = 0x180u, kLast = 0x188u, kFlag = 0xE48u;
#else
    constexpr uint32_t kTime = 0xCFCu, kObjects = 0x110u, kLast = 0x118u, kFlag = 0xD08u;
#endif
    const uint32_t object = field<uint32_t>(self, 4);
    if (object == 0u)
        return;
    const float t = static_cast<float>(field<int32_t>(self, kTime)) * floatFromBits(0x3C888888u); // cvt.s.w, mul.s
    (void)Cg_SetTime(t, gptr<void>(field<uint32_t>(self, 0)), gptr<void>(object));
    uint32_t cursor = self.addr + kObjects;
    uint32_t flag = field<uint32_t>(self, kFlag);
    for (uint32_t pass = 0; pass < 2u; ++pass)
    {
        const gptr<void> entry(field<uint32_t>(gptr<void>(cursor), 0));
        cursor += 4u;
        (void)Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0)), entry, flag == 0u ? 1 : 0); // sltiu a2, a2, 1
        flag = field<uint32_t>(self, kFlag);
    }
    (void)Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0)), gptr<void>(field<uint32_t>(self, kLast)),
                      static_cast<int32_t>(flag));
}

// orig zettai 0x00178e48, mugen-1 0x00183bc8, mugen-2 0x0017a8e8, eigou-1 0x00187ae8, eigou-2 0x001846e8; cluster C02033
// After Game_RandomizeFloatRow_C02035: copies the 0x40 bytes at (word +0x54) + 0x710 (0x780 mugen-1 / eigou-2, 0x870 eigou-1) to
// self + 0x70, then stores at +0xa0 the vector (word +0x54) + 0x180 (0x190) plus the vector at +0xd0 in x, y, z (w of the first;
// VU0 vadd.xyz through vf4 / vf5), copies the 16 bytes at (word +0x54) + 0x190 (0x1a0) to +0xc0, sets +0x48 = 2 and
// the word +0xd0 of the object at +0x58 to 1. Returns 1 (what the original leaves in v0).
uint32_t Game_CopyRowAndSumVector_C02033(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kRow = 0x710u, kBase = 0x180u, kCopy = 0x190u;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kRow = 0x870u, kBase = 0x190u, kCopy = 0x1A0u;
#else
    constexpr uint32_t kRow = 0x780u, kBase = 0x190u, kCopy = 0x1A0u;
#endif
    (void)Game_RandomizeFloatRow_C02035(self);
    const uint32_t source = field<uint32_t>(self, 0x54) + kRow;
    const __m128i t0 = ::ga2::load128(source);
    const __m128i t1 = ::ga2::load128(source + 0x10u);
    const __m128i t2 = ::ga2::load128(source + 0x20u);
    const __m128i t3 = ::ga2::load128(source + 0x30u);
    ::ga2::store128(self.addr + 0x70u, t0);
    ::ga2::store128(self.addr + 0x80u, t1);
    ::ga2::store128(self.addr + 0x90u, t2);
    ::ga2::store128(self.addr + 0xA0u, t3);
    const vu::Vec vf4 = vu::lqc2(field<uint32_t>(self, 0x54) + kBase);
    const vu::Vec vf5 = vu::lqc2(self.addr + 0xD0u);
    const vu::Vec sum = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::set(5, vf5);
    vu::set(4, sum);
    vu::sqc2(self.addr + 0xA0u, sum);
    const __m128i t9 = ::ga2::load128(field<uint32_t>(self, 0x54) + kCopy);
    ::ga2::store128(self.addr + 0xC0u, t9);
    const uint32_t other = field<uint32_t>(self, 0x58);
    field<uint32_t>(self, 0x48) = 2u;
    field<uint32_t>(gptr<void>(other), 0xD0) = 1u;
    return 1u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bb4b0, eigou-1 0x001c0f18, eigou-2 0x001bc048; cluster C02731
// With the object of the global (kData_Ptr_C02731) set and its state Game_GetWord2F4 equal to 2 or 3: when its word +0x340 (+0x360
// eigou-1) is non-zero +0x190 of self = 2 and 1 is returned; every other case sets +0x190 = -1 and returns 0. (The original
// also spills the state to its dead stack at sp + 0.)
uint32_t Game_UpdateSlot190ByState_C02731(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x360u;
#else
    constexpr uint32_t kFlag = 0x340u;
#endif
    const gptr<void> object(at<uint32_t>(kData_Ptr_C02731));
    if (object.addr != 0u)
    {
        const uint32_t state = Game_GetWord2F4(object);
        if (state == 2u || state == 3u)
        {
            if (field<uint32_t>(object, kFlag) != 0u)
            {
                field<uint32_t>(self, 0x190) = 2u;
                return 1u;
            }
        }
    }
    field<uint32_t>(self, 0x190) = 0xFFFFFFFFu;
    return 0u;
}
#endif

// orig zettai 0x001e0eb0, mugen-1 0x001f9518, mugen-2 0x001e2958, eigou-1 0x00203c80, eigou-2 0x001fa0f8; cluster C03608
// A result number from mode (low 2 bits; low 3 bits on eigou-1) and index (a whole signed register): mode 3 gives 10 (12 on
// eigou-1); mode 2 gives index + 12 for a non-negative index, else 11 (eigou-1: modes 2 and 4, index + 14 / 13); otherwise a negative
// index gives 4 (6 on eigou-1) or 0 when bit 2 of the word +0x48 is set, and a non-negative one gives 2 (3) when bit 9 of the
// word +0x48 is set (Game_GetBit9OfWord48), else index + 1. On eigou-1 a non-zero flag (a whole register) gives 6 first.
int32_t Game_SelectModeResult_C03608(gptr<void> self, uint32_t mode, int64_t index, uint64_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t m = mode & 7u;
    if (m == 3u)
        return 0xC;
    if (m == 2u || m == 4u)
        return index >= 0 ? static_cast<int32_t>(static_cast<uint32_t>(index) + 0xEu) : 0xD;
    if (flag != 0u)
        return 6;
    if (index < 0)
        return (field<uint32_t>(self, 0x48) & 4u) != 0u ? 0 : 6;
    if (Game_GetBit9OfWord48(self) != 0u)
        return 3;
    return static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
#else
    (void)flag;
    const uint32_t m = mode & 3u;
    if (m == 3u)
        return 10;
    if (m == 2u)
        return index >= 0 ? static_cast<int32_t>(static_cast<uint32_t>(index) + 0xCu) : 0xB;
    if (index < 0)
        return (field<uint32_t>(self, 0x48) & 4u) != 0u ? 0 : 4;
    if (Game_GetBit9OfWord48(self) != 0u)
        return 2;
    return static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
#endif
}
GA2_END_DISC_NS
