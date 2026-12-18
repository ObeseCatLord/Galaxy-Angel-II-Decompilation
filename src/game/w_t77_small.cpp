// Small routines of the game proper (wave t77, part 1): the clearing of six entries (C06748), the largest extent over a vector of
// 0x2a byte elements (C04194), three delete-style wrappers that tail-call the default heap release (C01294, C01186, CUnitData
// vfn 1 = C02254), the Cg mode switch by time (C01410) and the float spread over the entries of a list (C01219). Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t77.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the 64-bit compares of the listing see that value.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001468f0, mugen-2 0x001471b8; cluster C06748
// Clears the words +0 and +0xc of the six 16 byte entries that start at self + 8 (a counter from 5 down to -1). Returns what the
// listing leaves in v0: -1.
uint32_t Game_ClearSixEntryWords_C06748(gptr<void> self)
{
    uint32_t entry = self.addr + 8u;
    int32_t counter = 5;
    do
    {
        counter = counter - 1;
        field<uint32_t>(gptr<void>(entry), 0) = 0u;
        field<uint32_t>(gptr<void>(entry), 0xC) = 0u;
        entry += 0x10u;
    } while (counter != -1);
    return static_cast<uint32_t>(counter);
}
#endif

// orig zettai 0x00205a88, mugen-1 0x0021f1b8, mugen-2 0x00207530, eigou-1 0x0022be70, eigou-2 0x00220228; cluster C04194
// The vector of the entry index (16 byte entries at the word +4 of self, the entry's words +4 / +8 are the begin / end of the
// vector) holds 0x2a byte elements (the count is (end - begin) >> 1 times 0x3cf3cf3d in 32 bits, the inverse of 21). Returns the
// largest, but at least 0, of byte(+0x24) + signed halfword(+0x28) over the elements, as a float. The loop runs at least once
// when the count is not zero, tests its counter as an unsigned 64-bit register against the sign-extended count, and does not read
// the begin / end words again.
float Game_MaxElementExtent_C04194(gptr<void> self, uint32_t index)
{
    const uint32_t entry = field<uint32_t>(self, 4) + (index << 4);
    const uint32_t begin = field<uint32_t>(gptr<void>(entry), 4);
    const uint32_t end = field<uint32_t>(gptr<void>(entry), 8);
    const auto count = [&]() {
        const int32_t half = static_cast<int32_t>(end - begin) >> 1;
        return static_cast<uint32_t>(half) * 0x3CF3CF3Du;
    };
    int32_t best = 0;
    uint32_t counter = 0;
    uint32_t offset = 0;
    if (count() != 0u)
    {
        do
        {
            const gptr<void> element(begin + offset);
            ++counter;
            offset += 0x2Au;
            const int32_t extent = static_cast<int32_t>(static_cast<int16_t>(field<uint16_t>(element, 0x28))) +
                                   static_cast<int32_t>(field<uint8_t>(element, 0x24));
            if (!(extent < best))
                best = extent;
        } while (widen(counter) < widen(count()));
    }
    return static_cast<float>(best);
}

// orig zettai 0x0014d570, mugen-1 0x00150a98, mugen-2 0x0014ddd8, eigou-1 0x00152308, eigou-2 0x001516b0; cluster C01294
// Bit 0 of flags set: tail call of the default heap release C00060 with self; otherwise nothing (v0 is not touched).
void Game_ReleaseSelfIfFlag_C01294(gptr<void> self, uint32_t flags)
{
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014abd8; cluster C01186
// Returns the block held by the word +0x58 to the default heap (C00024 with the program's file string, source game/scene_omake.cpp
// per the anchor of the cluster, and line 0x7d3), releases the object held by the word +0x34 when it is not zero (C00062), then
// with bit 0 of flags tail-calls C00060(self) and returns its result, else 0 (the listing's andi).
uint64_t Game_ReleaseOmakeObjectMembers_C01186(gptr<void> self, uint32_t flags)
{
    (void)C00024(gptr<void>(kData_Heap_C01186), gptr<void>(field<uint32_t>(self, 0x58)), kData_File_C01186, 0x7D3u);
    const uint32_t member = field<uint32_t>(self, 0x34);
    if (member != 0u)
        (void)C00062(gptr<void>(member));
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
#endif

// orig zettai 0x001881a8, mugen-1 0x00195698, mugen-2 0x00189c48, eigou-1 0x0019ad48, eigou-2 0x001961f8; cluster C02254
// CUnitData vtable slot 1 (db/vtables.tsv): the destructor. Stores the vtable of CUnitData (RTTI) at +0, releases the block held by
// the word +4 with C00060, then with bit 0 of flags tail-calls C00060(self). Returns the result of the last C00060 call.
uint64_t CUnitData_vfn_1(gptr<void> self, uint32_t flags)
{
    field<uint32_t>(self, 0) = kData_VtblCUnitData_C02254;
    uint64_t result = C00060(gptr<void>(field<uint32_t>(self, 4)));
    if ((flags & 1u) != 0u)
        result = C00060(self);
    return result;
}

// orig zettai 0x001552d0, mugen-1 0x001591e8, mugen-2 0x00155bc8, eigou-1 0x0015b1b0, eigou-2 0x0015a058; cluster C01410
// The Cg object (manager = word +0, object = word +4) is set to the bits 3 when its time (Cg_GetTime) is below its duration
// (Cg_GetDuration; c.lt.s), else 2 (Cg_SetBits, a tail call whose result is returned).
uint32_t Game_SetCgBitsByTime_C01410(gptr<void> self)
{
    const gptr<void> manager(field<uint32_t>(self, 0));
    const gptr<void> object(field<uint32_t>(self, 4));
    const float time = Cg_GetTime(manager, object);
    const float duration = Cg_GetDuration(manager, object);
    if (time < duration)
        return Cg_SetBits(manager, object, 3u);
    return Cg_SetBits(manager, object, 2u);
}

// orig zettai 0x00147998, mugen-1 0x0014a740, mugen-2 0x00148240, eigou-1 0x0014ba70, eigou-2 0x0014b308; cluster C01219
// For each of the n entries (n = signed word at the count offset, re-read after every entry; the loop runs while the counter is
// below it) of the array at the word at the base offset (also re-read; entry stride 0x7c, 0x8c on mugen-1 / eigou), stores value as
// the float of the entry (+0x60, +0x70 there) and calls C01138 with the entry. The count, base, stride and float offsets are
// 0x40 / 0x58 / 0x7c / 0x60 on zettai and mugen-2, 0xc0 / 0xd8 / 0x8c / 0x70 on mugen-1 and eigou-2, 0xe0 / 0xf8 / 0x8c / 0x70 on
// eigou-1. Returns what the listing leaves in v0: the count when it is not positive, else 0 (the last slt).
uint32_t Game_SetEntryFloatAndUpdate_C01219(gptr<void> self, float value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x40u, kBase = 0x58u, kStride = 0x7Cu, kFloat = 0x60u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0xE0u, kBase = 0xF8u, kStride = 0x8Cu, kFloat = 0x70u;
#else
    constexpr uint32_t kCount = 0xC0u, kBase = 0xD8u, kStride = 0x8Cu, kFloat = 0x70u;
#endif
    const int32_t first = field<int32_t>(self, kCount);
    if (first <= 0)
        return static_cast<uint32_t>(first);
    int32_t counter = 0;
    uint32_t offset = 0;
    do
    {
        const gptr<void> entry(field<uint32_t>(self, kBase) + offset);
        ++counter;
        offset += kStride;
        field<float>(entry, kFloat) = value;
        C01138(entry);
    } while (counter < field<int32_t>(self, kCount));
    return 0u;
}

GA2_END_DISC_NS
