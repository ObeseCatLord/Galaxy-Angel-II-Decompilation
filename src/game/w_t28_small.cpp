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

// orig zettai 0x169b98, mugen-1 0x1745c8, mugen-2 0x16b638, eigou-1 0x178288, eigou-2 0x1750e8; cluster C01825
// Writes sixteen -2 words at +0x78, +0x70, ... +0x00, then clears +0x84 and +0x80.
void Game_ResetWordPairs_C01825(gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_ResetWordPairs_C01825;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
    {
        for (uint32_t i = 0; i < 16; ++i)
            field<int32_t>(self, 0x78 - i * 8) = -2;
        field<uint32_t>(self, 0x84) = 0;
        field<uint32_t>(self, 0x80) = 0;
        return;
    }
    auto word = [&](unsigned r) { return static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[r])); };
    auto put = [&](unsigned r, uint32_t n) { ::ga2::abi::setScalarReg(ctx->r[r], static_cast<int32_t>(n)); };
    put(5, 0xfffffffeu);
    put(3, 15);
    put(2, self.addr + 0x78);
    for (;;)
    {
        put(3, word(3) - 1);
        ::ga2::store<uint32_t>(word(2), word(5));
        put(2, word(2) - 8);
        ctx->in_delay_slot = false;
        if (static_cast<int32_t>(word(3)) < 0)
            break;
        ctx->branch_pc = entry + 0x24;
        ctx->pc = entry + 0x10;
        ::ga2::abi::spin(32);
        ctx = ::ga2::g_env.ctx;
    }
    ::ga2::store<uint32_t>(word(4) + 0x84, 0);
    ctx->branch_pc = entry + 0x30;
    ::ga2::store<uint32_t>(word(4) + 0x80, 0);
}

// orig mugen-1 0x1e1e00, eigou-1 0x1ebd40, eigou-2 0x1e29e0; cluster C03197
// The branch tests all 64 bits of a1; the delay-slot store always occurs.
void Game_StoreWordAndMaybeClear_C03197(gptr<void> self, int64_t value)
{
    field<uint32_t>(self, 0x16B0) = static_cast<uint32_t>(value);
    if (value == 0)
        field<uint32_t>(self, 0x16A8) = 0;
}

// orig zettai 0x290070, mugen-1 0x2ac5a0, mugen-2 0x291b80, eigou-1 0x2ba5e8, eigou-2 0x2ad620; cluster C06491
// Clears the word at +4; v0 is not defined by the original leaf.
void CSLGMapViewManager_vfn_7_C06491(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0;
    recordReturnBranch(kAddr_CSLGMapViewManager_vfn_7_C06491, 0u);
}

// orig zettai 0x1e3fc0, mugen-1 0x1fc5e0, mugen-2 0x1e5a68, eigou-1 0x206e18, eigou-2 0x1fd1c0; cluster C03657
// Tests the full 64-bit flag register and sets or clears bit zero at +0x48.
void Game_SetBit0OfWord48_C03657(gptr<void> self, int64_t flag)
{
    const uint32_t word = field<uint32_t>(self, 0x48);
    const uint32_t result = flag ? word | 1u : word & 0xFFFFFFFEu;
    field<uint32_t>(self, 0x48) = result;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_SetBit0OfWord48_C03657)
    {
        const uint64_t v0 = static_cast<int64_t>(static_cast<int32_t>(result));
        ctx->r[2] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx->r[2], ctx->r[2])), v0);
        if (flag == 0)
            ctx->r[3] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx->r[3], ctx->r[3])), -2);
        ctx->branch_pc = kAddr_Game_SetBit0OfWord48_C03657 + (flag ? 0x0cu : 0x20u);
    }
}

// orig zettai 0x159c58, mugen-1 0x160450, mugen-2 0x15b6f8, eigou-1 0x162548, eigou-2 0x160ec8; cluster C01573
// Sets or clears the selected bit in the per-object word array when the whole-register index is in range.
void Game_SetOrClearFlagBit_C01573(gptr<void> self, uint64_t index, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t limit = 0x80;
    constexpr uint32_t base = 0x88;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t limit = 0x60;
    constexpr uint32_t base = 0x48;
#else
    constexpr uint64_t limit = 0x60;
    constexpr uint32_t base = 0x28;
#endif

    constexpr bool returnsStatus = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2);
    constexpr uint32_t entry = kAddr_Game_SetOrClearFlagBit_C01573;
    auto *ctx = ::ga2::g_env.ctx;
    const bool entered = ctx && ctx->pc == entry;
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };

    if (entered)
    {
        put(7u, index);
        put(8u, _mm_cvtsi128_si64(ctx->r[4]));
    }
    if (index >= limit)
    {
        if (entered)
        {
            put(2u, 0);
            if (returnsStatus)
                put(3u, 0);
            ctx->branch_pc = entry + (returnsStatus ? 0x0cu : 0x08u);
        }
        return;
    }

    const uint32_t off = base + static_cast<uint32_t>(index >> 5) * 4;
    const uint32_t bit = 1u << (static_cast<uint32_t>(index) & 31u);
    const uint32_t before = field<uint32_t>(self, off);
    const uint32_t after = enabled ? before | bit : before & ~bit;
    field<uint32_t>(self, off) = after;
    if (entered)
    {
        put(2u, returnsStatus ? 1 : word(after));
        put(3u, word(self.addr + off));
        put(4u, word(enabled ? bit : ~bit));
        put(5u, word(static_cast<uint32_t>(index) + 31u));
        ctx->branch_pc = entry + (enabled ? 0x44u : returnsStatus ? 0x14u : 0x10u);
    }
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

// orig zettai 0x1e8330, mugen-1 0x200a10, mugen-2 0x1e9dd8, eigou-1 0x20b400, eigou-2 0x201610; cluster C03738
// Returns one when the count or either selected Cg flag is positive, otherwise zero.
uint32_t Game_TestTwoCgFlags_C03738(gptr<void> self)
{
    const int32_t count = field<int32_t>(self, 8);
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_TestTwoCgFlags_C03738;
    if (ctx && ctx->pc == entry)
    {
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i previous = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(previous, previous)), value);
        };
        const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
        const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
        put(29u, word(stack));
        ::ga2::store<uint64_t>(stack, low(16u));
        put(16u, low(4u));
        ::ga2::store<uint64_t>(stack + 8u, low(31u));

        const auto select = [&](uint32_t offset, int32_t selector) {
            const uint32_t site = entry + offset;
            const uint32_t manager = field<uint32_t>(self, 0u);
            const uint32_t object = field<uint32_t>(self, 4u);
            put(6u, selector);
            put(31u, site + 8u);
            ctx->branch_pc = site;
            ctx->pc = site + 4u;
            ctx->in_delay_slot = true;
            if (selector == 1)
                put(5u, word(object));
            else
                put(4u, word(manager));
            ctx->in_delay_slot = false;
            ctx->pc = kAddr_Cg_TestFlagBySelector;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            const uint32_t result = Cg_TestFlagBySelector(gptr<void>(manager), gptr<void>(object), selector);
            if (selector == 2 && object)
                put(3u, result << 1u);
            put(2u, result);
            ctx->pc = site + 8u;
            return result;
        };

        uint32_t result = 1u;
        if (count <= 0)
        {
            put(4u, word(field<uint32_t>(self, 0u)));
            result = select(0x24u, 1);
            put(6u, 2u);
            if (!result)
            {
                put(5u, word(field<uint32_t>(self, 4u)));
                result = select(0x38u, 2);
            }
        }
        const uint64_t ret = ::ga2::load<uint64_t>(stack + 8u);
        put(2u, result);
        put(16u, ::ga2::load<uint64_t>(stack));
        put(31u, ret);
        put(29u, word(stack + 0x10u));
        ctx->branch_pc = entry + 0x54u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ret);
        return result;
    }
    if (count > 0) return 1;
    const gptr<void> mgr(field<uint32_t>(self, 0));
    const gptr<void> obj(field<uint32_t>(self, 4));
    if (Cg_TestFlagBySelector(mgr, obj, 1) != 0) return 1;
    return Cg_TestFlagBySelector(mgr, obj, 2) != 0 ? 1u : 0u;
}

// orig zettai 0x1feba0, mugen-1 0x2181e8, mugen-2 0x200648, eigou-1 0x224ec8, eigou-2 0x2191c0; cluster C04057
// Stores the words and conditionally copies a source string; the source branch tests all 64 bits of a3.
uint32_t Game_SetMaterialName_C04057(gptr<void> self, uint32_t a1, uint32_t a2, uint64_t source)
{
    field<uint32_t>(self, 0x54) = a1;
    field<uint32_t>(self, 0x58) = a2;
    if (source == 0)
    {
        field<uint8_t>(self, 0x5C) = 0;
    }
    else
    {
        Libc_strncpy(gptr<char>(self.addr + 0x5C), gptr<const char>(static_cast<uint32_t>(source)), 0x3Fu);
        field<uint8_t>(self, 0x9B) = 0;
    }
    return 1;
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
// With kind 0xFFFF and event 1 clears both words and returns 0x510000 (left in v0); otherwise returns 0xFFFF.
uint32_t Game_ClearEventWords_C03074(int64_t event, int64_t kind)
{
    if (kind != 0xFFFF || event != 1) return 0xFFFFu;
    field<uint32_t>(gptr<void>(kData_GlobalEventClear_C03074_First), 0) = 0;
    field<uint32_t>(gptr<void>(kData_GlobalEventClear_C03074_Second), 0) = 0;
    return 0x00510000u;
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

// orig mugen-1 0x16fed0, eigou-1 0x173ba0, eigou-2 0x1709f0; cluster C01728
// Advances the shared random state, converts its non-negative 31-bit result, and evaluates the listed FPU sequence.
float Game_AddRandomScaledFloat_C01728(gptr<void> self)
{
    const uint32_t random = Common_RandomNext31();
    const float scale = field<float>(self,
#if GA2_DISC_IS(EIGOU_1)
                                     0xD7C
#else
                                     0xB90
#endif
    );
    const float bias = field<float>(self,
#if GA2_DISC_IS(EIGOU_1)
                                    0xD78
#else
                                    0xB8C
#endif
    );
    const float product = scale * static_cast<float>(static_cast<int32_t>(random));
    const float normalized = ::ga2::fdivS(product, ::ga2::floatFromBits(0x4EFFFFFFu));
    return bias + normalized;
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

GA2_END_DISC_NS
