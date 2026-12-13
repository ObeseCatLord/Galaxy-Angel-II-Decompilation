// Recovered Wave 7 setup callers from corrected historical candidates.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"
#include <algorithm>

GA2_BEGIN_DISC_NS
namespace { using ::ga2::field; using ::ga2::gptr; }

// orig mugen-1 0x15b3b0, mugen-2 0x157c40, eigou-1 0x15d3a8, eigou-2 0x15bde0; cluster C01449
// Calls the keyed update with a marker of one.
void C01449(gptr<void> self, int64_t keyA, int64_t keyB)
{
#if !GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = kAddr_C01449;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t t0 = 0x002fb848u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t t0 = 0x002e0830u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t t0 = 0x00309bf8u;
#else
        constexpr uint32_t t0 = 0x002fcc60u;
#endif
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
        const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
        put(29u, word(stack));
        put(7u, 1u);
        ::ga2::store<uint64_t>(stack, low(31u));
        put(31u, entry + 0x18u);
        ctx->branch_pc = entry + 0x10u;
        ctx->pc = entry + 0x14u;
        ctx->in_delay_slot = true;
        put(8u, t0);
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Game_UpdateKeyedValues_C01450;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Game_UpdateKeyedValues_C01450(self, keyA, keyB, 1u);
        const uint64_t ret = ::ga2::load<uint64_t>(stack);
        put(31u, ret);
        put(29u, word(stack + 0x10u));
        ctx->branch_pc = entry + 0x1cu;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ret);
        return;
    }
#endif
    Game_UpdateKeyedValues_C01450(self, keyA, keyB, 1u);
}

// orig zettai 0x1593f8, mugen-1 0x15f848, mugen-2 0x15ae98, eigou-1 0x1618c8, eigou-2 0x160280; cluster C01545
// Initializes the two embedded save-state objects in order.
uint32_t C01545(gptr<void> self)
{
    constexpr bool zettai = GA2_DISC_IS(ZETTAI);
    constexpr uint32_t firstOffsets[]{0u, 8u, 8u, 8u, 0xcu};
    constexpr uint32_t secondOffsets[]{0x134u, 0x1804u, 0x13cu, 0x1b3cu, 0x1808u};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr auto initializeFirst = Game_InitPostEffectSaveRecord_C06787;
    constexpr uint32_t firstEntry = kAddr_Game_InitPostEffectSaveRecord_C06787;
#else
    constexpr auto initializeFirst = Game_InitializePostEffectState_C01560;
    constexpr uint32_t firstEntry = kAddr_Game_InitializePostEffectState_C01560;
#endif
    const auto first = gptr<void>(self.addr + firstOffsets[GA2_DISC]);
    const auto second = gptr<void>(self.addr + secondOffsets[GA2_DISC]);
    constexpr uint32_t entry = kAddr_C01545;
    constexpr uint32_t firstSite = zettai ? 0xcu : 0x10u;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
    {
        initializeFirst(first);
        return C01579(second);
    }

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
    put(29u, word(stack));
    ::ga2::store<uint64_t>(stack, low(16u));
    if constexpr (!zettai)
        put(16u, low(4u));
    ::ga2::store<uint64_t>(stack + 8u, low(31u));

    const auto dispatch = [&](uint32_t offset, uint32_t destination, unsigned delayReg, uint64_t delayValue) {
        put(31u, entry + offset + 8u);
        ctx->branch_pc = entry + offset;
        put(delayReg, delayValue);
        ctx->in_delay_slot = false;
        ctx->pc = destination;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };
    if constexpr (zettai)
        dispatch(firstSite, firstEntry, 16u, low(4u));
    else
        dispatch(firstSite, firstEntry, 4u, word(first.addr));
    initializeFirst(first);
    ctx = ::ga2::g_env.ctx;

    dispatch(firstSite + 8u, kAddr_C01579, 4u, word(second.addr));
    const uint32_t result = C01579(second);
    ctx = ::ga2::g_env.ctx;
    put(16u, ::ga2::load<uint64_t>(stack));
    const uint64_t ret = ::ga2::load<uint64_t>(stack + 8u);
    put(31u, ret);
    put(29u, word(stack + 0x10u));
    ctx->branch_pc = entry + firstSite + 0x18u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return result;
}

// orig zettai 0x159d38, mugen-1 0x1606f0, mugen-2 0x15b7d8, eigou-1 0x1627e8, eigou-2 0x161168; cluster C01579
// Clears the save-state object, initializes its byte defaults and returns the record size total.
uint32_t C01579(gptr<void> self)
{
    constexpr bool compactDefaults = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
    constexpr uint32_t clearBytes = compactDefaults ? 0x8a14u : GA2_DISC_IS(EIGOU_1) ? 0x9368u : 0x858cu;
    constexpr uint32_t defaults = compactDefaults ? 0x8a08u : GA2_DISC_IS(EIGOU_1) ? 0x935cu : 0x8581u;
    const auto writeDefaults = [&] {
        if constexpr (compactDefaults)
        {
            field<uint8_t>(self, defaults + 3u) = 1u;
            field<uint8_t>(self, defaults + 5u) = 4u;
            field<uint8_t>(self, defaults + 7u) = 3u;
            field<uint8_t>(self, defaults + 8u) = 0u;
            field<uint8_t>(self, defaults) = 0u;
            field<uint8_t>(self, defaults + 1u) = 1u;
            field<uint8_t>(self, defaults + 2u) = 1u;
            field<uint8_t>(self, defaults + 4u) = 3u;
        }
        else
        {
            field<uint8_t>(self, defaults + 7u) = 3u;
            field<uint8_t>(self, defaults + 3u) = 1u;
            field<uint8_t>(self, defaults) = 0u;
            field<uint8_t>(self, defaults + 1u) = 1u;
            field<uint8_t>(self, defaults + 8u) = 0u;
            field<uint8_t>(self, defaults + 9u) = 1u;
            field<uint8_t>(self, defaults + 10u) = 0u;
            field<uint8_t>(self, defaults + 2u) = 1u;
            field<uint8_t>(self, defaults + 4u) = 3u;
            field<uint8_t>(self, defaults + 5u) = 3u;
        }
    };
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_C01579;
    if (!ctx || ctx->pc != entry)
    {
        Libc_memset(self, 0, clearBytes);
        writeDefaults();
        field<uint8_t>(self, defaults + 6u) = 3u;
        Game_ResetSaveLoadState(self);
        return C03994();
    }

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
    put(29u, word(stack));
    if constexpr (compactDefaults)
        put(5u, 0u);
    else
        put(6u, clearBytes);
    ::ga2::store<uint64_t>(stack, low(16u));
    put(16u, low(4u));
    ::ga2::store<uint64_t>(stack + 8u, low(31u));

    const auto dispatch = [&](uint32_t destination) {
        ctx->in_delay_slot = false;
        ctx->pc = destination;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };
    const auto delaySlot = [&](uint32_t offset) {
        put(31u, entry + offset + 8u);
        ctx->pc = entry + offset + 4u;
        ctx->branch_pc = entry + offset;
        ctx->in_delay_slot = true;
    };
    delaySlot(0x14u);
    if constexpr (compactDefaults)
        put(6u, clearBytes);
    else
        put(5u, 0u);
    dispatch(kAddr_Libc_memset);
    Libc_memset(self, 0, clearBytes);
    ctx = ::ga2::g_env.ctx;

    put(3u, word(self.addr + defaults));
    put(5u, compactDefaults ? 1u : 3u);
    if constexpr (compactDefaults)
        put(6u, 3u);
    put(2u, compactDefaults ? 4u : 1u);
    put(4u, low(16u));
    writeDefaults();
    constexpr uint32_t resetSite = compactDefaults ? 0x54u : 0x58u;
    delaySlot(resetSite);
    field<uint8_t>(self, defaults + 6u) = 3u;
    dispatch(kAddr_Game_ResetSaveLoadState);
    Game_ResetSaveLoadState(self);
    ctx = ::ga2::g_env.ctx;

    put(31u, entry + resetSite + 0x10u);
    dispatch(kAddr_C03994);
    const uint32_t result = C03994();
    ctx = ::ga2::g_env.ctx;
    const uint64_t ret = ::ga2::load<uint64_t>(stack + 8u);
    put(16u, ::ga2::load<uint64_t>(stack));
    put(31u, ret);
    put(29u, word(stack + 0x10u));
    ctx->branch_pc = entry + resetSite + 0x18u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return result;
}

// orig zettai 0x1fa628, mugen-1 0x213bd8, mugen-2 0x1fc0d0, eigou-1 0x220550, eigou-2 0x214938; cluster C03984
// Returns the size of a record kind, rounded up to 16 bytes.
uint32_t C03984(int32_t kind)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t firstSize = 0x490u, secondSize = 0x1e0u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t firstSize = 0x450u, secondSize = 0x1c4u;
#else
    constexpr uint32_t firstSize = 0x450u, secondSize = 0x1d0u;
#endif
    struct SizeCase
    {
        uint32_t offset, size;
        int32_t (*getSize)() = nullptr;
        uint32_t callee = 0u;
    };
    constexpr SizeCase cases[] = {
        {0x30u, firstSize}, {0x38u, secondSize}, {0xa8u, 6u}, {0x90u, 12u},
        {0x40u, 0u}, {0x48u, 20u},
        {0x50u, 0u, Game_Return32_C04148, kAddr_Game_Return32_C04148},
        {0x60u, 0u, Game_Return32_C03554, kAddr_Game_Return32_C03554},
        {0x70u, 0u, Game_Return32_C03494, kAddr_Game_Return32_C03494},
        {0x80u, 0u, Game_Return32_C03402, kAddr_Game_Return32_C03402},
        {0x90u, 12u},
        {0x98u, 0u, Game_Return32_C03570, kAddr_Game_Return32_C03570},
        {0xa8u, 6u},
    };
    const uint32_t index = static_cast<uint32_t>(kind) - 1u;
    const auto *selected = index < 13u ? &cases[index] : nullptr;
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_C03984;
    const auto roundSize = [](uint32_t size) { return (size + 15u) & ~15u; };
    if (!ctx || ctx->pc != entry)
        return selected ? roundSize(selected->getSize ? selected->getSize() : selected->size) : 0u;

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    put(4u, word(index));
    const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
    put(29u, word(stack));
    ::ga2::store<uint64_t>(stack, low(31u));
    uint32_t size = selected ? selected->size : 0u;
    if (selected && selected->getSize)
    {
        put(2u, index * 4u);
        put(3u, entry + selected->offset);
        put(31u, entry + selected->offset + 8u);
        ctx->branch_pc = entry + 0x10u;
        ctx->in_delay_slot = false;
        ctx->pc = selected->callee;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        size = selected->getSize();
    }
    put(3u, size);
    put(2u, roundSize(size));
    const uint64_t ret = ::ga2::load<uint64_t>(stack);
    put(31u, ret);
    put(29u, word(stack + 0x10u));
    ctx->branch_pc = entry + 0xbcu;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return roundSize(size);
}

// orig zettai 0x1faaa0, mugen-1 0x214050, mugen-2 0x1fc548, eigou-1 0x2209c8, eigou-2 0x214db0; cluster C03994
// Sums the table-driven sizes after reserving room for the largest of the first three kinds.
uint32_t C03994()
{
    constexpr uint32_t tables[]{0x2cdb58u, 0x2ea188u, 0x2cf678u, 0x2f8288u, 0x2eb238u};
    constexpr uint32_t table = tables[GA2_DISC];
    constexpr uint32_t entry = kAddr_C03994;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
    {
        const uint32_t first = C03984(1);
        const uint32_t second = C03984(2);
        uint32_t total = std::max({first, second, C03984(3)});
        for (uint32_t i = 0u; i < 9u; ++i)
            total += C03984(::ga2::load<int32_t>(table + 4u * i)) + 0x10u;
        return total + 0x10u;
    }

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x20u;
    put(29u, word(stack));
    ::ga2::store<uint64_t>(stack, low(16u));
    ::ga2::store<uint64_t>(stack + 8u, low(17u));
    ::ga2::store<uint64_t>(stack + 0x10u, low(18u));
    ::ga2::store<uint64_t>(stack + 0x18u, low(31u));

    const auto sizeOf = [&](uint32_t offset, int32_t kind, unsigned delayReg, uint32_t delayValue) {
        const uint32_t site = entry + offset;
        put(4u, word(kind));
        put(31u, site + 8u);
        ctx->branch_pc = site;
        put(delayReg, word(delayValue));
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_C03984;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        return C03984(kind);
    };
    const uint32_t first = sizeOf(0x18u, 1, 18u, 0u);
    const uint32_t second = sizeOf(0x24u, 2, 17u, first);
    const uint32_t third = sizeOf(0x30u, 3, 16u, second);
    uint32_t total = std::max({first, second, third});
    put(3u, std::max(first, second) < third);
    put(17u, word(total));
    for (uint32_t i = 0u; i < 9u; ++i)
    {
        const uint32_t cursor = table + 4u * i;
        const int32_t kind = ::ga2::load<int32_t>(cursor);
        put(16u, word(cursor + 4u));
        const uint32_t size = sizeOf(0x58u, kind, 18u, i + 1u);
        const bool repeat = i + 1u < 9u;
        put(3u, repeat);
        put(2u, word(total + size));
        total += size + 0x10u;
        put(17u, word(total));
        if (repeat)
        {
            ctx->branch_pc = entry + 0x68u;
            ctx->pc = entry + 0x50u;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }
    }

    const uint64_t ret = ::ga2::load<uint64_t>(stack + 0x18u);
    put(16u, ::ga2::load<uint64_t>(stack));
    put(2u, word(total + 0x10u));
    put(17u, ::ga2::load<uint64_t>(stack + 8u));
    put(18u, ::ga2::load<uint64_t>(stack + 0x10u));
    put(31u, ret);
    put(29u, word(stack + 0x20u));
    ctx->branch_pc = entry + 0x84u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return total + 0x10u;
}

namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    struct CgEventFrame
    {
        R5900Context *ctx;
        uint32_t entry;
        uint32_t stack;

        CgEventFrame(R5900Context *context, uint32_t address)
            : ctx(context), entry(address), stack(static_cast<uint32_t>(low(29u)) - 0x10u)
        {
            put(29u, word(stack));
            ::ga2::store<uint64_t>(stack, low(31u));
        }

        static uint64_t word(uint32_t value)
        {
            return static_cast<int64_t>(static_cast<int32_t>(value));
        }

        uint64_t low(unsigned reg) const
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
        }

        void put(unsigned reg, uint64_t value)
        {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        }

        template <class Delay>
        void call(uint32_t offset, uint32_t target, Delay delay)
        {
            const uint32_t site = entry + offset;
            put(31u, site + 8u);
            ctx->branch_pc = site;
            ctx->pc = site + 4u;
            ctx->in_delay_slot = true;
            delay();
            ctx->in_delay_slot = false;
            ctx->pc = target;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        }

        uint32_t finish(uint32_t offset, uint32_t result)
        {
            const uint64_t ret = ::ga2::load<uint64_t>(stack);
            put(2u, result);
            put(31u, ret);
            put(29u, word(stack + 0x10u));
            ctx->branch_pc = entry + offset;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(ret);
            return result;
        }
    };
}


uint32_t C07225(gptr<void> self, uint64_t, uint64_t mode, uint64_t, gptr<void> event)
{
    const gptr<void> cg(self.addr + 0x78u);
#if !GA2_DISC_IS(EIGOU_1)
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C07225)
    {
        CgEventFrame frame(ctx, kAddr_C07225);
        frame.put(2u, frame.low(4u));
        frame.put(4u, CgEventFrame::word(cg.addr));
        uint32_t result = 1u;
        if (mode)
        {
            frame.call(0x48u, kAddr_Game_TestTwoCgFlags_C03738,
                       [&] { frame.put(4u, CgEventFrame::word(cg.addr)); });
            result = Game_TestTwoCgFlags_C03738(cg) != 0u ? 1u : 0u;
        }
        else
        {
            frame.ctx->f[0] = static_cast<float>(field<int32_t>(event, 4u));
            frame.put(1u, 0x447a0000u);
            const int32_t count = field<int32_t>(event, 8u);
            frame.put(6u, count);
            const float duration = ps2_fpu_div_s(frame.ctx->fcr31, frame.ctx->f[0], 1000.0f);
            frame.ctx->f[12] = duration;
            uint32_t color = 0;
            frame.call(0x34u, kAddr_Game_SetCgColorAndScale, [&] {
                color = field<uint32_t>(event, 0u);
                frame.put(5u, CgEventFrame::word(color));
            });
            Game_SetCgColorAndScale(cg, color, static_cast<uint32_t>(count), duration);
        }
        frame.ctx = ::ga2::g_env.ctx;
        return frame.finish(0x5cu, result);
    }
#endif
    if (mode)
        return Game_TestTwoCgFlags_C03738(cg) != 0u ? 1u : 0u;
    const float duration = ::ga2::fdivS(static_cast<float>(field<int32_t>(event, 4u)), 1000.0f);
    Game_SetCgColorAndScale(cg, field<uint32_t>(event, 0u), static_cast<uint32_t>(field<int32_t>(event, 8u)), duration);
    return 1u;
}
GA2_END_DISC_NS
