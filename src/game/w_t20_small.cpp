// Small functions of the game proper (wave t20): flag-bit setters, byte-table setters, record initialisers, two
// constructors (AdvMode::CIntefaceMgr, AdvMode::CRamblingCamera) and two Cg users. Names are descriptive (the objects'
// classes are not decompiled except where RTTI names them); members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t20.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    gptr<void> word(gptr<void> self, uint32_t off) { return gptr<void>(field<uint32_t>(self, off)); }
}

// orig zettai 0x00159dc0, mugen-1 0x00160778, mugen-2 0x0015b860, eigou-1 0x00162870, eigou-2 0x001611f0; cluster C01581
// Sets (on != 0, the whole 64-bit register as the listing tests it) or clears bit 1 of the word at +0.
void Game_SetBit1OfWord0_C01581(gptr<void> self, int64_t on)
{
    const uint32_t w = field<uint32_t>(self, 0);
    if (on != 0)
        field<uint32_t>(self, 0) = w | 2u;
    else
        field<uint32_t>(self, 0) = w & 0xFFFFFFFDu;
}

// orig zettai 0x001e1618, mugen-1 0x001f9bf8, mugen-2 0x001e30c0, eigou-1 0x00204388, eigou-2 0x001fa7d8; cluster C03630
// Sets (on != 0, the whole 64-bit register) or clears bit 9 (0x200) of the word at +0x48.
void Game_SetBit9OfWord48(gptr<void> self, int64_t on)
{
    const uint32_t w = field<uint32_t>(self, 0x48);
    if (on != 0)
        field<uint32_t>(self, 0x48) = w | 0x200u;
    else
        field<uint32_t>(self, 0x48) = w & 0xFFFFFDFFu;
}

// orig eigou-1 0x00162d48 (eigou-1 only); cluster C01592
// Stores the byte value at base + 3 * index + 0x9346 (0x10000 - 0x6CBA) for an index below 8 (signed, whole 64-bit
// register); an index of 8 or more selects -1 and a selected index of -1 (64-bit compare) stores nothing. The address
// arithmetic is 32-bit.
void Game_StoreByteInTripleTable_C01592(gptr<void> base, int64_t index, uint8_t value)
{
    int64_t idx = -1;
    if (index < 8)
        idx = index;
    if (idx != -1)
    {
        const uint32_t i = static_cast<uint32_t>(idx);
        const uint32_t a = (i << 1) + i + base.addr + 0x10000u - 0x6CBAu;
        at<uint8_t>(a) = value;
    }
}
// orig zettai 0x0015a2f8, mugen-1 0x00160cb0, mugen-2 0x0015bd98, eigou-2 0x00161728 (not on eigou-1); cluster C06795
// Selects an index from the signed 64-bit argument: an index below kLow (6; 8 on mugen-1 and eigou-2) is used as it is,
// otherwise an index whose 32-bit difference to 0x33 is below 6 (unsigned compare of the sign-extended difference) maps
// to index - kBias (0x2d; 0x2b on mugen-1 and eigou-2), anything else selects -1. A selected index other than -1 (64-bit
// compare) stores the byte value at base + 3 * index + 0x10000 - kDisp (0x761a; 0x7aaa on mugen-1 and eigou-2), 32-bit
// address arithmetic.
void Game_StoreByteInTripleTable_C06795(gptr<void> base, int64_t index, uint8_t value)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int64_t kLow = 8;
    constexpr uint32_t kBias = 0x2B;
    constexpr uint32_t kDisp = 0x7AAA;
#else
    constexpr int64_t kLow = 6;
    constexpr uint32_t kBias = 0x2D;
    constexpr uint32_t kDisp = 0x761A;
#endif
    const uint32_t lo = static_cast<uint32_t>(index);
    const int64_t d33 = static_cast<int64_t>(static_cast<int32_t>(lo - 0x33u));
    const int64_t dBias = static_cast<int64_t>(static_cast<int32_t>(lo - kBias));
    int64_t idx = index;
    if (!(index < kLow))
        idx = (static_cast<uint64_t>(d33) < 6u) ? dBias : -1;
    if (idx != -1)
    {
        const uint32_t i = static_cast<uint32_t>(idx);
        const uint32_t a = (i << 1) + i + base.addr + 0x10000u - kDisp;
        at<uint8_t>(a) = value;
    }
}

// orig zettai 0x001e8080, mugen-1 0x00200760, mugen-2 0x001e9b28, eigou-1 0x0020b150, eigou-2 0x00201360; cluster C03729
// Clears the nine words +0 .. +0x20 (in the listing's order: +0x18, 0, 0xc, 0x10, 8, 4, 0x1c, 0x20, 0x14).
void Game_ClearNineWordRecord(gptr<void> self)
{
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x00) = 0;
    field<uint32_t>(self, 0x0c) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x08) = 0;
    field<uint32_t>(self, 0x04) = 0;
    field<uint32_t>(self, 0x1c) = 0;
    field<uint32_t>(self, 0x20) = 0;
    field<uint32_t>(self, 0x14) = 0;
}

// orig zettai 0x001d8190, mugen-1 0x001f0718, mugen-2 0x001d9c38, eigou-1 0x001fa910, eigou-2 0x001f12f8; cluster C03452
// Clears a block at +0x50 (0x30 bytes; 0x40 on mugen-1 and eigou-2, 0x60 on eigou-1) and resets the entry pairs.
void Game_ClearBlock50AndResetEntryPairs(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSize = 0x60;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSize = 0x40;
#else
    constexpr uint32_t kSize = 0x30;
#endif
    Libc_memset(gptr<void>(self.addr + 0x50u), 0, kSize);
    Game_ResetEntryPairs(self);
}

// orig zettai 0x001e8390, mugen-1 0x00200a70, mugen-2 0x001e9e38, eigou-1 0x0020b4b0, eigou-2 0x00201670; cluster C03740
// Hides the object at +4 of the manager at +0 (Cg_SetVisible with 0), clears the word at +8 and stores 100.0f at +0xc.
// Returns the result of Cg_SetVisible, as the original leaves it in v0.
uint32_t Game_HideCgAndSetFloatC100(gptr<void> self)
{
    const uint32_t r = Cg_SetVisible(word(self, 0), word(self, 4), 0);
    field<uint32_t>(self, 8) = 0;
    field<uint32_t>(self, 0xc) = 0x42C80000u; // 100.0f
    return r;
}

// orig zettai 0x001e6630, mugen-1 0x001fed10, mugen-2 0x001e80d8, eigou-1 0x002095d8, eigou-2 0x001ff910; cluster C03701
// Constructor of AdvMode::CIntefaceMgr (RTTI, db/vtables.tsv): stores its vtable at +0 and clears the following 16 words
// (17 on eigou-1), +4 .. +0x40 (+0x44). v0 is not meaningful.
void AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWords = 17;
#else
    constexpr uint32_t kWords = 16;
#endif
    field<uint32_t>(self, 0) = kData_Vtbl_CIntefaceMgr_2d6150;
    for (uint32_t i = 1; i <= kWords; ++i)
        field<uint32_t>(self, 4u * i) = 0;
}

// orig zettai 0x001f06c0, mugen-1 0x00209ae8, mugen-2 0x001f2178, eigou-1 0x00216110, eigou-2 0x0020a848; cluster C03869
// Constructor of AdvMode::CRamblingCamera (RTTI, db/vtables.tsv): runs the base initialiser Common_InitViewParams, stores
// the class vtable at +0xc8, 1.0f at +0x11c, the program word kData_Word_7eb978 at +0x120 and clears +0x124, +0x110,
// +0x114, +0x118. v0 is not meaningful.
void AdvMode_CRamblingCamera_CRamblingCamera(gptr<void> self)
{
    Common_InitViewParams(self);
    field<uint32_t>(self, 0xc8) = kData_Vtbl_CRamblingCamera_2d6288;
    const uint32_t g = at<uint32_t>(kData_Word_7eb978);
    field<uint32_t>(self, 0x11c) = 0x3F800000u; // 1.0f
    field<uint32_t>(self, 0x120) = g;
    field<uint32_t>(self, 0x124) = 0;
    field<uint32_t>(self, 0x110) = 0;
    field<uint32_t>(self, 0x114) = 0;
    field<uint32_t>(self, 0x118) = 0;
}
GA2_END_DISC_NS
