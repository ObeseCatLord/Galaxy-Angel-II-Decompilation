// Small literal setters and flag/float updates from Wave 7.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t28.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::field;
using ::ga2::gptr;

void recordReturnBranch(uint32_t entry, uint32_t returnOffset)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
        ctx->branch_pc = entry + returnOffset;
}
}

// orig zettai 0x157e28, mugen-1 0x15e1e8, mugen-2 0x1598c0, eigou-1 0x160248, eigou-2 0x15ec18; cluster C01501
// Stores a2 then a1 at the two words selected by the disc's layout.
void Game_SetWordPair_C01501(gptr<void> self, uint32_t a, uint32_t b)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    field<uint32_t>(self, 0xB4) = b;
    field<uint32_t>(self, 0xB0) = a;
#else
    field<uint32_t>(self, 0x1A4) = b;
    field<uint32_t>(self, 0x1A0) = a;
#endif
    recordReturnBranch(kAddr_Game_SetWordPair_C01501, 4u);
}

// orig mugen-1 0x1e1e00, eigou-1 0x1ebd40, eigou-2 0x1e29e0; cluster C03197
// The branch tests all 64 bits of a1; the delay-slot store always occurs.
void Game_StoreWordAndMaybeClear_C03197(gptr<void> self, int64_t value)
{
    field<uint32_t>(self, 0x16B0) = static_cast<uint32_t>(value);
    if (value == 0)
        field<uint32_t>(self, 0x16A8) = 0;
}

// orig mugen-1 0x15b128, mugen-2 0x1579b8, eigou-1 0x15d120, eigou-2 0x15bb58; cluster C01439
// On a1 == 0xffff returns the LUI base and clears the global only when a0 == 1; otherwise returns one.
uint32_t Game_ClearEventWord_C01439(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF) return 1;
    if (event == 1) field<uint32_t>(gptr<void>(kData_GlobalEventClear_C01439), 0) = 0;
#if GA2_DISC_IS(MUGEN_2)
    return 0x007F0000u;
#else
    return 0x00510000u;
#endif
}

// orig zettai 0x185938, mugen-1 0x192780, mugen-2 0x1873d8, eigou-2 0x1932e0; cluster C06918
// Same event dispatch pattern with this cluster's own global word.
uint32_t Game_ClearEventWord_C06918(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF) return 1;
    if (event == 1) field<uint32_t>(gptr<void>(kData_GlobalEventClear_C06918), 0) = 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return 0x007F0000u;
#else
    return 0x00510000u;
#endif
}

// orig mugen-1 0x1bda00, eigou-1 0x1c3528, eigou-2 0x1be598; cluster C02777
// Same event dispatch pattern with a distinct global word.
uint32_t Game_ClearEventWord_C02777(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF) return 1;
    if (event == 1) field<uint32_t>(gptr<void>(kData_GlobalEventClear_C02777), 0) = 0;
#if GA2_DISC_IS(EIGOU_1)
    return 0x00510000u;
#else
    return 0x00510000u;
#endif
}

// orig mugen-1 0x1d0630, eigou-1 0x1d7d78, eigou-2 0x1d11c8; cluster C03074
// When kind matches, always clears the first word and clears the second only for event == 1.
uint32_t Game_ClearEventWords_C03074(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF) return 0xFFFFu;
    field<uint32_t>(gptr<void>(kData_GlobalEventClear_C03074_First), 0) = 0;
    if (event == 1) field<uint32_t>(gptr<void>(kData_GlobalEventClear_C03074_Second), 0) = 0;
    return 0x00510000u;
}

// orig mugen-1 0x1bb2c8, eigou-1 0x1c0d30, eigou-2 0x1bbe60; cluster C02729
// Under the two full-width predicates, stores the raw floating-point table words from the stack-built constants.
uint32_t Game_InitializeStaticBlendData_C02729(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF) return 0xFFFFu;
    if (event != 1) return 0x00510000u;

    field<uint32_t>(gptr<void>(kData_GlobalData_C02729), 0) = 0;
    constexpr uint32_t first[] = {
        0x00000000, 0x3E4104F8, 0x3EB2B8C1, 0xBDC104F8,
        0x3FC90FD9, 0x3E4104F8, 0xBEB2B8C1, 0x3DC104F8,
        0xBFC90FD9, 0xBE4104F8, 0x3EB2B8C1, 0xBDC104F8,
        0x40490FD9, 0xBE4104F8, 0xBEB2B8C1, 0x3DC104F8,
    };
    for (uint32_t i = 0; i < 16; ++i)
        field<uint32_t>(gptr<void>(kData_GlobalData_C02729), 8 + i * 4) = first[i];
    constexpr uint32_t second[] = {0x3D0EFA34, 0xBC8EFA34, 0xBD0EFA34, 0x3C8EFA34};
    for (uint32_t i = 0; i < 4; ++i)
        field<uint32_t>(gptr<void>(kData_GlobalData_C02729), 0x48 + i * 4) = second[i];
    return kData_GlobalData_C02729 + 0x48;
}

// orig zettai 0x1bdf60, mugen-1 0x1c1110, mugen-2 0x1bfa00, eigou-1 0x1c8388, eigou-2 0x1c1ca8; cluster C02885
// Reads three low bytes in listing order, composes the color, reads table float 1, then calls Common_SetBlend.
uint32_t Game_SetColorBlendFromTable_C02885(gptr<void> self)
{
    const uint32_t c0 = static_cast<uint16_t>(Common_GetHalfOfWord0Obj(self, 0)) & 0xFFu;
    const uint32_t c2 = static_cast<uint16_t>(Common_GetHalfOfWord0Obj(self, 2)) & 0xFFu;
    const uint32_t c1 = static_cast<uint16_t>(Common_GetHalfOfWord0Obj(self, 1)) & 0xFFu;
    const uint32_t color = 0x80000000u + (c0 << 16) + (c1 << 8) + c2;
    const float t = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    const gptr<void> blend(field<uint32_t>(gptr<void>(kData_GlobalColorObject_C02885), 0));
    Common_SetBlend(blend, 1, color, 1, t);
    return 0;
}

// orig zettai 0x1653e8, mugen-1 0x16f690, mugen-2 0x166e88, eigou-1 0x173358, eigou-2 0x1701b0; cluster C01697
// Stores a1 at the selected member; the leaf returns with the incoming v0 unchanged.
void Game_SetWordMember_C01697(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    field<uint32_t>(self, 0x454) = value;
#elif GA2_DISC_IS(EIGOU_1)
    field<uint32_t>(self, 0x4F4) = value;
#else
    field<uint32_t>(self, 0x44C) = value;
#endif
    recordReturnBranch(kAddr_Game_SetWordMember_C01697, 0u);
}

// orig zettai 0x189328, mugen-1 0x196958, mugen-2 0x18adc8, eigou-1 0x19c008, eigou-2 0x1974b8; cluster C02280
// Converts the signed words to single precision and stores them at +0x7c and +0x80.
void Game_StoreConvertedWords_C02280(gptr<void> self, int32_t first, int32_t second)
{
    const float convertedFirst = static_cast<float>(first);
    const float convertedSecond = static_cast<float>(second);
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_StoreConvertedWords_C02280;
    if (ctx && ctx->pc == entry)
    {
        const __m128i old = ctx->r[4];
        ctx->r[4] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)),
                                    static_cast<int32_t>(self.addr + 0x60u));
        ctx->f[0] = convertedFirst;
        ctx->f[1] = convertedSecond;
        ctx->branch_pc = entry + 0x18u;
    }
    field<float>(self, 0x7C) = convertedFirst;
    field<float>(self, 0x80) = convertedSecond;
}

// orig zettai 0x1abf20, mugen-1 0x1ba1f8, mugen-2 0x1ad9c0, eigou-1 0x1bfc60, eigou-2 0x1bad90; cluster C02717
// Stores the three single-precision constants in the listing order, with the last store in the return delay slot.
void Game_StoreFloatConstants_C02717(gptr<void> self)
{
    field<float>(self, 0) = ::ga2::floatFromBits(0x4016CBE3u);
    field<float>(self, 8) = ::ga2::floatFromBits(0x40200000u);
    field<float>(self, 4) = ::ga2::floatFromBits(0xBF490FDAu);
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_StoreFloatConstants_C02717)
    {
        ctx->f[0] = ::ga2::floatFromBits(0x40200000u);
        ctx->f[1] = ::ga2::floatFromBits(0x4016CBE3u);
        ctx->f[2] = ::ga2::floatFromBits(0xBF490FDAu);
        ctx->r[1] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx->r[1], ctx->r[1])), 0x40200000);
        ctx->branch_pc = kAddr_Game_StoreFloatConstants_C02717 + 0x28u;
    }
}

// orig zettai 0x290070, mugen-1 0x2ac5a0, mugen-2 0x291b80, eigou-1 0x2ba5e8, eigou-2 0x2ad620; cluster C06491
// Clears the word at +4; v0 is not defined by the original leaf.
void CSLGMapViewManager_vfn_7_C06491(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0;
    recordReturnBranch(kAddr_CSLGMapViewManager_vfn_7_C06491, 0u);
}

GA2_END_DISC_NS
