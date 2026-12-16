// t41: the id pair vector filled from a CIdxRead section and the slot display refresh. Names are descriptive (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::bitsOfFloat;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    uint64_t sx(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x001ca8e8, mugen-1 0x001e23b8, mugen-2 0x001cc388, eigou-1 0x001ec2f8, eigou-2 0x001e2f98; cluster C03210
// Sizes the vector of 8 byte (id, value) pairs (begin +4, end +8) to the key count of the reader: a longer vector is cut (the end
// word moves back), a shorter one grows through Game_Id2IdVecFillInsert_C06521 at the end with a zeroed 8 byte pair. Then every pair
// i < count is rewritten from CIdxRead_EnumEntryInt(reader, i, &id, 0, -1): id to the first word, the result to the second.
// Returns 1.
int32_t Game_LoadIdPairsFromIdx_C03210(gptr<void> self, gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x50);
    const int32_t keyCount = CIdxRead_GetKeyCount(reader);
    Libc_memset(gptr<void>(frame.addr()), 0, 8u);
    const uint32_t end = field<uint32_t>(self, 8);
    const uint32_t begin = field<uint32_t>(self, 4);
    const int32_t size = static_cast<int32_t>(end - begin) >> 3;
    if (static_cast<uint64_t>(static_cast<int64_t>(keyCount)) < static_cast<uint64_t>(static_cast<int64_t>(size)))
    {
        const uint32_t newEnd = begin + (static_cast<uint32_t>(keyCount) << 3);
        if (newEnd != end)
        {
            uint32_t walk = newEnd;
            do
            {
                walk += 8u; // the destructor of a pair is empty: only the pointer moves
            } while (walk != end);
        }
        field<uint32_t>(self, 8) = newEnd;
    }
    else
    {
        const int32_t missing = static_cast<int32_t>(static_cast<uint32_t>(keyCount) - static_cast<uint32_t>(size));
        Game_Id2IdVecFillInsert_C06521(self, gptr<void>(end), static_cast<uint64_t>(static_cast<int64_t>(missing)),
                                       gptr<const void>(frame.addr()));
    }
    if (keyCount > 0)
    {
        int32_t index = 0;
        do
        {
            const int32_t value = CIdxRead_EnumEntryInt(reader, index, gptr<int32_t>(frame.addr() + 0x14u),
                                                        gptr<gptr<const char>>(0u), -1);
            const uint32_t element = field<uint32_t>(self, 4) + (static_cast<uint32_t>(index) << 3);
            const uint32_t id = field<uint32_t>(gptr<void>(frame.addr()), 0x14);
            index = index + 1;
            field<int32_t>(gptr<void>(element), 4) = value;
            field<uint32_t>(gptr<void>(element), 0) = id;
        } while (index < keyCount);
    }
    return 1;
}

// orig zettai 0x0014b338, mugen-2 0x0014bba0; cluster C06762
// The entry n - 1 (n = the word +0xe0 + 4 * k, k = the word at +0x174) of the display: the reference replacement of the object at
// +0x58 (first argument +0x48) takes the word +0x2b0 + 4 * (2 (n - 1) + the word +0xf8 + 4 k). Two arrays of six words are
// read from the 0x90 byte rows (rows indexed by the word +0xf8 + 4 k, 24 bytes per word +0x110 + 4 k, 0x100 and 0x20 bytes per entry)
// and, with the object of the word +0xe34 (o): per j < 6 the words o[0xc + 8 j], o[0x10 + 8 j] go to +0x60 + 8 j and +0x64 + 8 j and
// the floats 8 * float(second array[j]), 8 * float(first array[j]) to +0x30 + 8 j and +0x34 + 8 j (relative to o + 0xc). Then the word
// +0x9c of o is cleared and, when the word +0x64 + 4 (n - 1) of self is not zero, it is stored at +4 of the object at +0xe38 and the 16
// bytes at +0x80 + 0x10 (n - 1) are copied to +0x20 of that object.
void Game_RefreshSlotDisplay_C06762(gptr<void> self)
{
    const uint32_t base = self.addr;
    const uint32_t base8 = base + 8u;
    const uint32_t kIndex = field<uint32_t>(self, 0x174);
    const uint32_t count = field<uint32_t>(gptr<void>((kIndex << 2) + base), 0xE0);
    const uint32_t row = field<uint32_t>(gptr<void>((kIndex << 2) + base8), 0xF0);
    const uint32_t entry = count - 1u;
    const uint32_t valueAddr = (((entry << 1) + row) << 2) + base;
    Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(field<uint32_t>(self, 0x58)),
                                   sx(field<uint32_t>(gptr<void>(valueAddr), 0x2B0)));

    const uint32_t kIndex2 = field<uint32_t>(self, 0x174);
    const uint32_t a3 = entry << 5;
    const uint32_t t0 = entry << 8;
    const uint32_t t1 = a3 + 0x490u;
    const uint32_t a2 = t0 + 0x460u;
    const uint32_t row2 = field<uint32_t>(gptr<void>((kIndex2 << 2) + base8), 0xF0);
    const uint32_t col = field<uint32_t>(gptr<void>((kIndex2 << 2) + base), 0x110);
    const uint32_t rowBase = ((row2 << 3) + row2) * 16u + base;
    const uint32_t colOffset = ((col << 1) + col) * 8u + a3;
    uint32_t firstSource = rowBase + a2 + colOffset;
    uint32_t secondSource = rowBase + t1 + t0;
    int32_t first[6];
    int32_t second[6];
    for (int32_t k = 0; k < 6; ++k)
    {
        first[k] = field<int32_t>(gptr<void>(firstSource), 0);
        firstSource += 4u;
        second[k] = field<int32_t>(gptr<void>(secondSource), 0);
        secondSource += 4u;
    }
    const uint32_t object = field<uint32_t>(self, 0xE34);
    const float scale = ::ga2::floatFromBits(0x41000000u); // 8.0
    uint32_t cell = object + 0xCu;
    for (int32_t k = 0; k < 6; ++k)
    {
        const float secondValue = static_cast<float>(second[k]);
        const float firstValue = static_cast<float>(first[k]);
        const uint32_t copy0 = field<uint32_t>(gptr<void>(cell), 0);
        const uint32_t copy1 = field<uint32_t>(gptr<void>(cell), 4);
        field<uint32_t>(gptr<void>(cell), 0x60) = copy0;
        const float scaledSecond = secondValue * scale;
        field<uint32_t>(gptr<void>(cell), 0x64) = copy1;
        const float scaledFirst = firstValue * scale;
        field<uint32_t>(gptr<void>(cell), 0x30) = bitsOfFloat(scaledSecond);
        field<uint32_t>(gptr<void>(cell), 0x34) = bitsOfFloat(scaledFirst);
        cell += 8u;
    }
    field<uint32_t>(gptr<void>(object), 0x9C) = 0u;
    const uint32_t record = field<uint32_t>(gptr<void>((entry << 2) + base), 0x64);
    if (record != 0u)
    {
        const uint32_t target = field<uint32_t>(self, 0xE38);
        field<uint32_t>(gptr<void>(target), 4) = record;
        ::ga2::store128(target + 0x20u, ::ga2::load128(base + (entry << 4) + 0x80u));
    }
}
GA2_END_DISC_NS
