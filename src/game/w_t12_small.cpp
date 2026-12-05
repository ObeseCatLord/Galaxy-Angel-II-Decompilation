// Small leaf functions of the game proper (wave t12): bit and word accessors, field initialisers, the id range tables and the
// slot-object scans of eigou-1. Names are descriptive (the objects' classes are not decompiled).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t12.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig eigou-1 0x001f41d8; cluster C03323
// Bit 5 of the word at +0.
uint32_t Game_GetBit5OfWord0(gptr<void> self)
{
    return (field<int32_t>(self, 0) >> 5) & 1;
}

// orig zettai 0x00148950, mugen-1 0x0014b7e8, mugen-2 0x001491b8, eigou-1 0x0014cb30, eigou-2 0x0014c370; cluster C01245
// Common_NamedTableHasWord24OfWord0 of the global word at kData_NamedTableArg_2bcf00 (a tail call: its result is left in v0).
uint32_t Game_NamedTableHasWord24OfGlobalWord()
{
    return Common_NamedTableHasWord24OfWord0(gptr<int32_t>(kData_NamedTableArg_2bcf00));
}

// orig zettai 0x001489f8, mugen-1 0x0014b890, mugen-2 0x00149260, eigou-1 0x0014cbd8, eigou-2 0x0014c418; cluster C01248
// 1 when the global word kData_Word_2cca70 is not zero, else 0.
uint32_t Game_IsGlobalWord2CCA70NonZero()
{
    return at<uint32_t>(kData_Word_2cca70) != 0u ? 1u : 0u;
}

// orig eigou-1 0x00173120; cluster C01690
// Word idx of the table at +0x30c.
uint32_t Game_GetIndexedWord30C(gptr<void> self, int32_t idx)
{
    return field<uint32_t>(self, (static_cast<uint32_t>(idx) << 2) + 0x30cu);
}

// orig mugen-1 0x0016f7a0, eigou-1 0x00173468, eigou-2 0x001702c0; cluster C01704
// For 1 <= id <= 7 the word id of the table at kData_WordTable_2fd15c, else the id itself.
int32_t Game_LookupWordTable1To7(int32_t id)
{
    if (static_cast<uint32_t>(id) - 1u < 7u)
        return at<int32_t>(kData_WordTable_2fd15c + (static_cast<uint32_t>(id) << 2));
    return id;
}

// orig zettai 0x001cbee0, mugen-1 0x001e39e8, mugen-2 0x001cd980, eigou-1 0x001ed928, eigou-2 0x001e45c8; cluster C03229
// Returns its argument (daddu v0, a0, zero: the whole 64-bit register).
uint64_t Game_ReturnArg0(uint64_t value)
{
    return value;
}

// orig zettai 0x001d0db8, mugen-1 0x001e88c8, mugen-2 0x001d2858, eigou-1 0x001f2880, eigou-2 0x001e94a8; cluster C03294
// The word at +0x1a8 (+0x1c0 on eigou-1).
uint32_t Game_GetWord1A8(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    return field<uint32_t>(self, 0x1c0);
#else
    return field<uint32_t>(self, 0x1a8);
#endif
}

// orig mugen-1 0x001e9d10, eigou-1 0x001f3cc8, eigou-2 0x001ea8f0; cluster C03310
// Clears the halfword at +0x42, the words at +0, +4, +8 and +0x1c and the halfword at +0x40 (in that order).
void Game_ClearWords0To1C_Halves40And42(gptr<void> self)
{
    field<uint16_t>(self, 0x42) = 0;
    field<uint32_t>(self, 0x0) = 0u;
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0x8) = 0u;
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint16_t>(self, 0x40) = 0;
}

// orig zettai 0x001d5fd0, mugen-1 0x001ee210, mugen-2 0x001d7a78, eigou-1 0x001f82c0, eigou-2 0x001eedf0; cluster C03404
// Sets bit 0 of the word at +0x48 when the flag (the whole 64-bit register) is not zero, else clears it.
void Game_SetBit0OfWord48(gptr<void> self, int64_t flag)
{
    if (flag != 0)
        field<uint32_t>(self, 0x48) = field<uint32_t>(self, 0x48) | 1u;
    else
        field<uint32_t>(self, 0x48) = field<uint32_t>(self, 0x48) & 0xfffffffeu;
}

// orig eigou-1 0x001faf88; cluster C03468
// 1 when one of the six object pointers at +0x50 (8 bytes apart) is non-null and its object has a non-zero word at +0x70.
uint32_t Game_AnySlotObjectWord70Set(gptr<void> self)
{
    uint32_t p = self.addr + 0x50u;
    for (int32_t i = 0; i < 6; ++i)
    {
        const uint32_t obj = *gptr<uint32_t>(p);
        p += 8u;
        if (obj != 0u && field<uint32_t>(gptr<void>(obj), 0x70) != 0u)
            return 1u;
    }
    return 0u;
}

// orig eigou-1 0x001fafd0; cluster C03469
// Clears the word at +0x70 of each of the six objects the pointers at +0x50 (8 bytes apart) name when it is not zero.
void Game_ClearSlotObjectWord70(gptr<void> self)
{
    uint32_t p = self.addr + 0x50u;
    for (int32_t i = 5; i >= 0; --i)
    {
        const uint32_t obj = *gptr<uint32_t>(p);
        p += 8u;
        if (obj != 0u && field<uint32_t>(gptr<void>(obj), 0x70) != 0u)
            field<uint32_t>(gptr<void>(obj), 0x70) = 0u;
    }
}

// orig eigou-1 0x00203fc0; cluster C03615
// Stores the value at +0xac.
void Game_SetWordAC(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0xac) = value;
}

// orig zettai 0x001718a0, mugen-2 0x00173340; cluster C06851
// Clears the words at +0x80, +0, +4, +8, +0xc, +0x14, +0x18, +0x1c, +0x20, +0x24, +0x28 and +0x2c (in that order).
void Game_ClearFieldBlock80(gptr<void> self)
{
    field<uint32_t>(self, 0x80) = 0u;
    field<uint32_t>(self, 0x0) = 0u;
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0x8) = 0u;
    field<uint32_t>(self, 0xc) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x2c) = 0u;
}

// orig zettai 0x001d8378, mugen-1 0x001f0910, mugen-2 0x001d9e20, eigou-1 0x001fab08, eigou-2 0x001f14f0; cluster C03457
// Sets the pairs of words starting at +0x80 (+0x90 on mugen-1 and eigou-2, +0xb0 on eigou-1), 8 bytes apart, to (-1, 0):
// the first word of each pair at +off, the second at +4+off. 3 pairs (zettai, mugen-2), 4 (mugen-1, eigou-2) or 6 (eigou-1).
void Game_ResetEntryPairs(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    uint32_t off = 0xb0u;
    int32_t count = 5;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    uint32_t off = 0x90u;
    int32_t count = 3;
#else
    uint32_t off = 0x80u;
    int32_t count = 2;
#endif
    do
    {
        count = count - 1;
        field<int32_t>(self, off) = -1;
        field<uint32_t>(self, off + 4u) = 0u;
        off = off + 8u;
    } while (count >= 0);
}
GA2_END_DISC_NS
