#include "ga2gen.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x103208, mugen-1 0x103268, mugen-2 0x103290, eigou-1 0x103268, eigou-2 0x103268; cluster C00048
// Initializes the repalloc descriptor and installs its first eight-entry range.
gptr<void> C00048(gptr<void> self, uint32_t arg)
{
    constexpr uint32_t entry = kAddr_C00048;
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t fields[]{0x2d3bf0u, 0x2f01f0u, 0x2d56f0u, 0x2fe2f0u, 0x2f12b0u};
    constexpr uint32_t files[]{0x2d7478u, 0x2f3c88u, 0x2d9000u, 0x301f08u, 0x2f4d88u};
    constexpr uint32_t heap = heaps[GA2_DISC];
    constexpr uint32_t file = files[GA2_DISC];
    const auto word = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    const auto load = [&](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) { ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value)); };

    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto spin = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        if (ctx)
        {
            ctx->branch_pc = entry + site;
            ctx->in_delay_slot = false;
            ctx->pc = target;
            ::ga2::abi::spin(cycles);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(31u, entry + site + 8u);
        spin(site, target, 8u);
    };
    uint32_t frame{};
    if (ctx)
    {
        frame = static_cast<uint32_t>(get(29u)) - 0x50u;
        put(29u, word(frame));
        for (unsigned i = 0; i < 5u; ++i)
            ::ga2::store<uint64_t>(frame + 0x20u + 8u * i, get(16u + i));
        ::ga2::store<uint64_t>(frame + 0x48u, get(31u));
    }
    const uint32_t object = self.addr;
    put(16u, ctx ? get(4u) : word(object));
    put(17u, word(object + 0x14u));
    put(19u, heap & 0xffff0000u);
    put(20u, (file + 0x8000u) & 0xffff0000u);
    store(object + 8u, UINT32_MAX);
    const uint64_t name = load(heap + 0x90u);
    store(object, arg);
    store(object + 0x10u, 1u);
    store(object + 0x34u, fields[GA2_DISC]);
    store(object + 4u, 0u);
    store(object + 0x0cu, 0u);
    store(object + 0x18u, 0u);
    store(object + 0x1cu, 0u);
    put(2u, fields[GA2_DISC]);
    put(3u, word(UINT32_MAX));
    put(4u, heap);
    put(5u, 0x40u);
    put(6u, 0x10u);
    put(7u, name);
    put(8u, file);
    put(9u, 0x7bu);
    store(object + 0x20u, 0u);
    dispatch(0x78u, kAddr_C00022);
    const auto buffer = C00022(gptr<void>(heap), 0x40u, 0x10u,
                               gptr<const char>(static_cast<uint32_t>(name)), gptr<const char>(file), 0x7bu);
    if (ctx)
        ctx = ::ga2::g_env.ctx;
    put(4u, 0u);
    put(18u, word(buffer.addr));
    put(5u, 0u);
    put(6u, word(buffer.addr));
    put(7u, 0u);
    if (ctx)
        store(frame + 0x10u, buffer.addr);
    dispatch(0x94u, kAddr_Common_Copy8Until_C06078);
    Common_Copy8Until_C06078(0u, 0u, word(buffer.addr));
    if (ctx)
        ctx = ::ga2::g_env.ctx;

    uint64_t cursor = load(object + 0x18u);
    const uint64_t end = load(object + 0x1cu);
    put(3u, cursor);
    put(4u, end);
    put(2u, cursor);
    if (ctx)
        store(frame + 0x10u, cursor);
    // UNVERIFIED: an earlier call must repopulate the range that was cleared at entry.
    if (cursor != end)
    {
        cursor = word(cursor + 8u);
        put(2u, cursor);
        while (cursor != end)
        {
            cursor = word(cursor + 8u);
            put(2u, cursor);
            spin(0xccu, entry + 0xb8u, 32u);
        }
    }
    const uint64_t old = load(object + 0x18u);
    put(5u, old);
    put(4u, heap);
    if (old)
    {
        put(6u, file);
        put(7u, 0x86u);
        dispatch(0xe4u, kAddr_C00024);
        C00024(gptr<void>(heap), gptr<void>(static_cast<uint32_t>(old)), file, 0x86u);
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    }
    const uint32_t newEnd = buffer.addr + 0x40u;
    store(object + 0x18u, buffer.addr);
    store(object + 0x20u, newEnd);
    store(object + 0x1cu, buffer.addr);
    store(object + 0x30u, 0u);
    store(object + 0x24u, 0u);
    store(object + 0x28u, 0u);
    store(object + 0x2cu, 0u);
    put(2u, word(newEnd));
    if (ctx)
    {
        for (unsigned i = 0; i < 5u; ++i)
            put(16u + i, ::ga2::load<uint64_t>(frame + 0x20u + 8u * i));
        put(31u, ::ga2::load<uint64_t>(frame + 0x48u));
        put(29u, word(frame + 0x50u));
        ctx->branch_pc = entry + 0x124u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(get(31u));
    }
    return gptr<void>(newEnd);
}

GA2_END_DISC_NS
