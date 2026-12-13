#include "ga2gen.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint64_t low(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void put(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    }

    gptr<void> allocateDefault(uint64_t size, uint32_t entry, bool vector)
    {
        constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t files[]{0x2d74d8u, 0x2f3ce8u, 0x2d9060u, 0x301f68u, 0x2f4de8u};
        constexpr uint32_t heap = heaps[GA2_DISC];
        constexpr uint32_t file = files[GA2_DISC];
        const uint32_t name = file + (vector ? 0x28u : 0x18u);
        const uint32_t line = vector ? 0xbcu : 0x97u;
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return C00022(gptr<void>(heap), size, 16u, gptr<const char>(name), gptr<const char>(file), line);

        const uint32_t stack = static_cast<uint32_t>(low(ctx, 29u)) - 16u;
        put(ctx, 29u, word(stack));
        put(ctx, 5u, size);
        put(ctx, 4u, word(heap));
        put(ctx, 7u, word(name));
        put(ctx, 8u, word(file));
        put(ctx, 6u, 16u);
        ::ga2::store<uint64_t>(stack, low(ctx, 31u));
        put(ctx, 31u, entry + 0x30u);
        put(ctx, 9u, line);
        ctx->branch_pc = entry + 0x28u;
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_C00022;
        ::ga2::abi::spin(8u);
        const auto result = C00022(gptr<void>(heap), size, 16u, gptr<const char>(name), gptr<const char>(file), line);
        ctx = ::ga2::g_env.ctx;
        const uint32_t frame = static_cast<uint32_t>(low(ctx, 29u));
        const uint64_t ret = ::ga2::load<uint64_t>(frame);
        put(ctx, 31u, ret);
        put(ctx, 29u, word(frame + 16u));
        ctx->branch_pc = entry + 0x34u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ret);
        return result;
    }
}

static gptr<void> allocateTail(uint32_t entry, uint64_t fromEnd, gptr<void> heap, uint64_t size,
                              uint64_t alignment, gptr<const char> name, gptr<const char> file, uint32_t line)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        const uint32_t stack = static_cast<uint32_t>(low(ctx, 29u)) - 16u;
        put(ctx, 29u, word(stack));
        put(ctx, 2u, 0u);
        ctx->branch_pc = entry + 8u;
        ::ga2::store<uint64_t>(stack, low(ctx, 31u));
        const uint64_t ret = ::ga2::load<uint64_t>(stack);
        put(ctx, 31u, ret);
        if (size != 0u)
        {
            put(ctx, 10u, fromEnd);
            put(ctx, 11u, 0u);
        }
        put(ctx, 29u, word(stack + 16u));
        ctx->branch_pc = entry + (size == 0u ? 0x2cu : 0x1cu);
        ctx->in_delay_slot = false;
        ctx->pc = size == 0u ? static_cast<uint32_t>(ret) : kAddr_C00013;
    }
    return size == 0u ? gptr<void>(0u)
                      : C00013(heap, static_cast<uint32_t>(size), alignment, name, file, line, fromEnd, 0u);
}

// orig zettai 0x1022f0, mugen-1 0x102350, mugen-2 0x102378, eigou-1 0x102350, eigou-2 0x102350; cluster C00022
// Returns zero for a zero request and tail-dispatches other allocations.
gptr<void> C00022(gptr<void> heap, uint64_t size, uint64_t alignment, gptr<const char> name,
                  gptr<const char> file, uint32_t line)
{
    return allocateTail(kAddr_C00022, 0u, heap, size, alignment, name, file, line);
}

// orig zettai 0x102328, mugen-1 0x102388, mugen-2 0x1023b0, eigou-1 0x102388, eigou-2 0x102388; cluster C00023
// Tail-dispatches nonzero allocations from the end of the free block.
gptr<void> C00023(gptr<void> heap, uint64_t size, uint64_t alignment, gptr<const char> name,
                  gptr<const char> file, uint32_t line)
{
    return allocateTail(kAddr_C00023, 1u, heap, size, alignment, name, file, line);
}

// orig zettai 0x1023e8, mugen-1 0x102448, mugen-2 0x102470, eigou-1 0x102448, eigou-2 0x102448; cluster C00025
// Allocates from the front and keeps a guest frame through the call.
gptr<void> C00025(gptr<void> heap, uint64_t size, uint64_t alignment, gptr<const char> name,
                  gptr<const char> file, uint32_t line)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_C00025;
    if (!ctx || ctx->pc != entry)
        return size ? C00013(heap, static_cast<uint32_t>(size), alignment, name, file, line, 0u, 0u) : gptr<void>{};

    const uint32_t frame = static_cast<uint32_t>(low(ctx, 29u)) - 16u;
    put(ctx, 29u, word(frame));
    put(ctx, 2u, 0u);
    ::ga2::store<uint64_t>(frame, low(ctx, 31u));
    gptr<void> result{};
    if (size)
    {
        put(ctx, 10u, 0u);
        put(ctx, 31u, entry + 0x1cu);
        put(ctx, 11u, 0u);
        ctx->pc = kAddr_C00013;
        ctx->branch_pc = entry + 0x14u;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        result = C00013(heap, static_cast<uint32_t>(size), alignment, name, file, line, 0u, 0u);
        ctx = ::ga2::g_env.ctx;
    }
    const uint32_t stack = static_cast<uint32_t>(low(ctx, 29u));
    const uint64_t ret = ::ga2::load<uint64_t>(stack);
    put(ctx, 31u, ret);
    put(ctx, 29u, word(stack + 16u));
    ctx->branch_pc = entry + 0x20u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return result;
}

// orig zettai 0x103928, mugen-1 0x103988, mugen-2 0x1039b0, eigou-1 0x103988, eigou-2 0x103988; cluster C00059
// Allocates through the default heap with the DEFAULT_NEW metadata.
gptr<void> C00059(uint64_t size)
{
    return allocateDefault(size, kAddr_C00059, false);
}

// orig zettai 0x103998, mugen-1 0x1039f8, mugen-2 0x103a20, eigou-1 0x1039f8, eigou-2 0x1039f8; cluster C00061
// Allocates through the default heap with the DEFAULT_VEC_NEW metadata.
gptr<void> C00061(uint64_t size)
{
    return allocateDefault(size, kAddr_C00061, true);
}

// orig zettai 0x21c2d8, mugen-1 0x235cc8, mugen-2 0x21dd88, eigou-1 0x2429c8, eigou-2 0x236d38; cluster C04484
// Allocates through the default heap and increments the allocation call counter.
gptr<void> C04484(uint64_t size)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2e9328u, 0x306ac8u, 0x2eafc8u, 0x315338u, 0x307f58u};
    constexpr uint32_t counters[]{0x2cedb0u, 0x2eb3b0u, 0x2d08b0u, 0x2f94b0u, 0x2ec470u};
    constexpr uint32_t heap = heaps[GA2_DISC], label = labels[GA2_DISC], count = counters[GA2_DISC];
    constexpr uint32_t entry = kAddr_C04484;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    if (ctx)
    {
        const uint32_t stack = static_cast<uint32_t>(low(ctx, 29u)) - 16u;
        put(ctx, 5u, low(ctx, 4u));
        put(ctx, 29u, word(stack));
        put(ctx, 4u, heap);
        put(ctx, 7u, label);
        put(ctx, 8u, label + 0x10u);
        put(ctx, 6u, 0x10u);
        ::ga2::store<uint64_t>(stack, low(ctx, 31u));
        put(ctx, 31u, entry + 0x30u);
        put(ctx, 9u, 0x22u);
        ctx->branch_pc = entry + 0x28u;
        ctx->pc = kAddr_C00022;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }
    const auto result = C00022(gptr<void>(heap), size, 0x10u, gptr<const char>(label),
                               gptr<const char>(label + 0x10u), 0x22u);
    if (ctx)
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t stack = static_cast<uint32_t>(low(ctx, 29u));
        const uint64_t ret = ::ga2::load<uint64_t>(stack);
        put(ctx, 31u, ret);
        put(ctx, 4u, count);
        put(ctx, 29u, word(stack + 16u));
        ctx->branch_pc = entry + 0x48u;
        ctx->pc = static_cast<uint32_t>(ret);
        ctx->in_delay_slot = false;
    }
    const uint32_t incremented = ::ga2::load<uint32_t>(count) + 1u;
    if (ctx)
        put(ctx, 3u, word(incremented));
    ::ga2::store<uint32_t>(count, incremented);
    return result;
}

GA2_END_DISC_NS
