// Small accessors and setters of the game proper (wave t16): a vtable store, a tail call, word and halfword setters, a
// flag setter, a scaled-word reader and a keyed pair clear. Per-disc numbers (offsets, table sizes) are taken from the
// instruction listings of each disc.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t16.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x00153e70, mugen-1 0x00157df8, mugen-2 0x00154768, eigou-1 0x00159da8, eigou-2 0x00158c68; cluster C01383
// Stores the address of the CScene_SaveLoad vtable (symbol vtbl_CScene_SaveLoad, db/vtables.tsv) in the word at +4.
void Game_SetVtblCScene_SaveLoadAt4(gptr<void> self)
{
    field<uint32_t>(self, 4) = kData_VtblCScene_SaveLoad_2d4a50;
}

// orig mugen-1 0x0015b398, mugen-2 0x00157c28, eigou-1 0x0015d390, eigou-2 0x0015bdc8; cluster C01448
// Tail call of Game_TestVisibleOfSelectedRecord with the word at +8 as its object; returns its result.
uint32_t Game_TestVisibleOfWord8(gptr<void> self)
{
    return Game_TestVisibleOfSelectedRecord(gptr<void>(field<uint32_t>(self, 8)));
}

// orig zettai 0x00158790, mugen-1 0x0015ebe0, mugen-2 0x0015a228, eigou-1 0x00160c40, eigou-2 0x0015f610; cluster C01523
// Stores b at +0x7c, then a at +0x78.
void Game_SetWords78And7C(gptr<void> self, uint32_t a, uint32_t b)
{
    field<uint32_t>(self, 0x7C) = b;
    field<uint32_t>(self, 0x78) = a;
}

// orig zettai 0x00159db0, mugen-1 0x00160768, mugen-2 0x0015b850, eigou-1 0x00162860, eigou-2 0x001611e0; cluster C01580
// Stores the low halfword of b at +0x5c42 (+0x5c82 on eigou-1), then that of a at +0x5c40 (+0x5c80).
void Game_SetHalves5C40And5C42(gptr<void> self, uint16_t a, uint16_t b)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x5C80;
#else
    constexpr uint32_t kOff = 0x5C40;
#endif
    field<uint16_t>(self, kOff + 2) = b;
    field<uint16_t>(self, kOff) = a;
}

// orig zettai 0x001a4898, mugen-1 0x001b2158, mugen-2 0x001a6338, eigou-1 0x001b7cd0, eigou-2 0x001b2cf0; cluster C02619
// Stores the word at +0x78.
void Game_SetWord78(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x78) = value;
}

// orig zettai 0x001a48a0, mugen-1 0x001b2160, mugen-2 0x001a6340, eigou-1 0x001b7cd8, eigou-2 0x001b2cf8; cluster C02620
// Stores the word at +0x7c.
void Game_SetWord7C(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x7C) = value;
}

// orig zettai 0x001e7fc8, mugen-1 0x002006a8, mugen-2 0x001e9a70, eigou-1 0x0020b050, eigou-2 0x002012a8; cluster C03723
// Clears the word at +0xf0 (+0x114 on eigou-1).
void Game_ClearWordF0(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    field<uint32_t>(self, 0x114) = 0u;
#else
    field<uint32_t>(self, 0xF0) = 0u;
#endif
}

// orig zettai 0x001fee48, mugen-1 0x002184e8, mugen-2 0x002008f0, eigou-1 0x002250e8, eigou-2 0x00219558; cluster C04063
// Stores the word at +0x50.
void Game_SetWord50(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x50) = value;
}

// orig zettai 0x001e14e8, mugen-1 0x001f9ac8, mugen-2 0x001e2f90, eigou-1 0x00204258, eigou-2 0x001fa6a8; cluster C03626
// Sets (flag != 0, the whole 64-bit register as the listing tests it) or clears bit 0 of the word at +0x48.
void Game_SetBit0OfWord48_C03626(gptr<void> self, int64_t flag)
{
    const uint32_t w = field<uint32_t>(self, 0x48);
    if (flag != 0)
        field<uint32_t>(self, 0x48) = w | 1u;
    else
        field<uint32_t>(self, 0x48) = w & 0xFFFFFFFEu;
}

// orig eigou-1 0x00214ad0; cluster C03837
// Only for mode == 1 (the whole 64-bit register): stores the signed word *src converted to float and divided by 1000.0 at
// +0x128 and returns 0; otherwise returns 4 and stores nothing. a1 and a2 are not used.
uint32_t Game_ReadMillisToSeconds128(gptr<void> self, uint32_t unk_a1, uint32_t unk_a2, int64_t mode, gptr<int32_t> src)
{
    (void)unk_a1;
    (void)unk_a2;
    if (mode != 1)
        return 4u;
    const float v = static_cast<float>(*src);
    field<float>(self, 0x128) = ::ga2::fdivS(v, 1000.0f);
    return 0u;
}

// orig zettai 0x001d8310, mugen-1 0x001f08a8, mugen-2 0x001d9db8, eigou-1 0x001faaa0, eigou-2 0x001f1488; cluster C03456
// A table of (id, value) word pairs at +0x80 (+0x90 mugen-1 / eigou-2, +0xb0 eigou-1; 3 / 4 / 6 pairs): the first pair whose
// id word (sign-extended, compared with the whole 64-bit register) equals id gets id -1 and value 0.
void Game_ClearPairById(gptr<void> self, int64_t id)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kBase = 0x90, kCount = 4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0xB0, kCount = 6;
#else
    constexpr uint32_t kBase = 0x80, kCount = 3;
#endif
    for (uint32_t i = 0; i < kCount; ++i)
    {
        const uint32_t off = kBase + (i << 3);
        if (static_cast<int64_t>(field<int32_t>(self, off)) == id)
        {
            field<int32_t>(self, off) = -1;
            field<uint32_t>(self, off + 4) = 0u;
            return;
        }
    }
}
GA2_END_DISC_NS
