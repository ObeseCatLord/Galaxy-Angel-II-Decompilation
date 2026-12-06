// Small functions of the game proper (wave t15): word accessors and setters whose offsets moved between the discs, an empty
// function, a quadword copy, the CLODModel address accessors of vtable slots 16-18, tail-call and wrapper forms of finished
// natives and a code classifier. Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00148a80, mugen-1 0x0014b918, mugen-2 0x001492e8, eigou-1 0x0014cc60, eigou-2 0x0014c4a0; cluster C01251
// 1 when Game_IsWord2CCA74Set returns non-zero, else 0 (sltu v0, zero, v0).
uint32_t Game_IsWord2CCA74SetFlag()
{
    return Game_IsWord2CCA74Set() != 0u ? 1u : 0u;
}

// orig zettai 0x00159370, mugen-1 0x0015f780, mugen-2 0x0015ae08, eigou-1 0x00161800, eigou-2 0x001601b0; cluster C01541
// Stores p1 at +0x1fc and p2 at +0x200 (+0x200/+0x204 on mugen-1 and eigou-2, +0x260/+0x264 on eigou-1).
void Game_SetWordPair1FC(gptr<void> self, uint32_t p1, uint32_t p2)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x200;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x260;
#else
    constexpr uint32_t kOff = 0x1FC;
#endif
    field<uint32_t>(self, kOff + 4) = p2;
    field<uint32_t>(self, kOff) = p1;
}

// orig mugen-1 0x0018d018, eigou-1 0x00192628, eigou-2 0x0018db38; cluster C02185
// The word at +0x17c (+0x180 on eigou-1) when the word at +0x174 is zero, else 0.
uint32_t Game_GetWord17CUnlessWord174(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x180;
#else
    constexpr uint32_t kOff = 0x17C;
#endif
    if (field<uint32_t>(self, 0x174) != 0u)
        return 0u;
    return field<uint32_t>(self, kOff);
}

// orig zettai 0x001ce6b8, mugen-1 0x001e61c0, mugen-2 0x001d0158, eigou-1 0x001f0100, eigou-2 0x001e6da0; cluster C03271
// Does nothing (jr ra).
void Game_EmptyFn3271()
{
}

// orig zettai 0x001e5f28, mugen-1 0x001fe608, mugen-2 0x001e79d0, eigou-1 0x00208e40, eigou-2 0x001ff1e8; cluster C03695
// Stores the value at +0x324.
void Game_SetWord324(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x324) = value;
}

// orig zettai 0x001e5f30, mugen-1 0x001fe610, mugen-2 0x001e79d8, eigou-1 0x00208e48, eigou-2 0x001ff1f0; cluster C03696
// Copies the quadword at src to dst (lq / sq: both addresses are aligned down to 16 bytes).
void Game_CopyQuadword(gptr<void> dst, gptr<void> src)
{
    ::ga2::store128(dst.addr, ::ga2::load128(src.addr));
}

// orig zettai 0x0028b588, mugen-1 0x002a7818, mugen-2 0x0028d098, eigou-1 0x002b56c8, eigou-2 0x002a8898; cluster C06398
// CLODModel vtable slot 16 (name hint of db/clusters.tsv): the pointer word at +4 plus 0xdc.
gptr<void> CLODModel_GetAddrDC(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0xDCu);
}

// orig zettai 0x0028b598, mugen-1 0x002a7828, mugen-2 0x0028d0a8, eigou-1 0x002b56d8, eigou-2 0x002a88a8; cluster C06399
// CLODModel vtable slot 17: the pointer word at +4 plus 0xf8.
gptr<void> CLODModel_GetAddrF8(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0xF8u);
}

// orig zettai 0x0028b5a8, mugen-1 0x002a7838, mugen-2 0x0028d0b8, eigou-1 0x002b56e8, eigou-2 0x002a88b8; cluster C06400
// CLODModel vtable slot 18 (follows slots 16 and 17 in the same table): the pointer word at +4 plus 0xfc.
gptr<void> CLODModel_GetAddrFC(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0xFCu);
}

// orig zettai 0x00165410, mugen-1 0x0016f6b8, mugen-2 0x00166eb0, eigou-1 0x00173380, eigou-2 0x001701d8; cluster C01698
// Tail call of Game_HitTestGridCell with the object at the word +0x510 (+0x520 on mugen-1 and eigou-2, +0x5c0 on eigou-1);
// the point (f12, f13) passes through unchanged and the result is the callee's.
uint32_t Game_HitTestGridCellOfWord510(gptr<void> self, float px, float py)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x520;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x5C0;
#else
    constexpr uint32_t kOff = 0x510;
#endif
    return Game_HitTestGridCell(gptr<void>(field<uint32_t>(self, kOff)), px, py);
}

// orig zettai 0x0016cc78, mugen-1 0x00177618, mugen-2 0x0016e718, eigou-1 0x0017b2e0, eigou-2 0x00178138; cluster C01894
// Game_SetupTextEntries on the object at the word +0x164 with the source pointer unchanged, attribute 0x12, colour 0x80000000
// (lui a3, 0x8000) and both times 0.
void Game_SetupTextEntriesOfWord164(gptr<void> self, gptr<const uint8_t> src)
{
    Game_SetupTextEntries(gptr<void>(field<uint32_t>(self, 0x164)), src, 0x12u, 0x80000000u, 0u, 0u);
}

// orig mugen-1 0x0018cfa8, eigou-2 0x0018dac8; cluster C07301
// Classifies a code (the whole 64-bit register is compared): 0x46 gives 2; while the word +0x55c of the game object
// (kData_GamePtr_2cca6c) is non-zero the code gives 1 when it is at least 2 (unsigned), else 0; otherwise 0 for the codes
// 0, 1, 0x32, 0x33 and 0x3c and 1 for every other code.
uint32_t Game_ClassifyCode(uint64_t code)
{
    if (code == 0x46u)
        return 2u;
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    if (field<uint32_t>(game, 0x55C) != 0u)
        return code >= 2u ? 1u : 0u;
    if (code == 1u || code == 0x3Cu || code == 0u || code == 0x32u || code == 0x33u)
        return 0u;
    return 1u;
}
GA2_END_DISC_NS
