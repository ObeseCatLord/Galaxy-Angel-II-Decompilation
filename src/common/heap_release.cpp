#include "ga2gen.h"
#include "ga2/fpu.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint64_t loadWord(uint64_t address)
    {
        return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address)));
    }

    void storeWord(uint64_t address, uint64_t value)
    {
        ::ga2::store<uint32_t>(static_cast<uint32_t>(address), static_cast<uint32_t>(value));
    }
}

// orig zettai 0x100e30, mugen-1 0x100e90, mugen-2 0x100eb8, eigou-1 0x100e90, eigou-2 0x100e90; cluster C00011
// Marks an allocation free, coalesces its physical neighbors, and returns the surviving header.
gptr<void> C00011(gptr<void> heap, gptr<void> header)
{
    constexpr uint32_t entry = kAddr_C00011;
    constexpr uint32_t debugFlags[]{0x2b6410u, 0x2d2910u, 0x2b7f10u, 0x2e0990u, 0x2d3990u};
    constexpr uint32_t debug = debugFlags[GA2_DISC];
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned next = 16u, current = 17u, owner = 18u, previous = 19u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        else
            local[reg] = value;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        if (ctx)
        {
            put(ra, entry + site + 8u);
            ctx->branch_pc = entry + site;
            ctx->in_delay_slot = false;
            ctx->pc = target;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto remove = [&](uint32_t site, unsigned node) {
        put(a0, get(owner));
        put(a1, get(node));
        dispatch(site, kAddr_Common_SizeTreeRemove);
        Common_SizeTreeRemove(gptr<void>(static_cast<uint32_t>(get(a0))),
                              gptr<void>(static_cast<uint32_t>(get(a1))));
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    const auto fill = [&](uint32_t site) {
        put(a1, word(0xddddddddu));
        put(a2, 0x20u);
        dispatch(site, kAddr_Game_FillMemoryWithCacheSweep);
        Game_FillMemoryWithCacheSweep(get(a0), get(a1), get(a2));
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    const auto debugFill = [&](unsigned first) {
        put(v0, debug & 0xffff0000u);
        put(v1, loadWord(debug));
        put(a0, get(first));
        return get(v1) != 0u;
    };
    const auto finish = [&](unsigned result) {
        put(v0, get(result));
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(sp));
            for (unsigned i = 0; i < 4u; ++i)
                put(next + i, ::ga2::load<uint64_t>(frame + 8u * i));
            put(ra, ::ga2::load<uint64_t>(frame + 0x20u));
            put(sp, word(frame + 0x30u));
            ctx->branch_pc = entry + 0x1e0u;
            ctx->pc = static_cast<uint32_t>(get(ra));
            ctx->in_delay_slot = false;
        }
        return gptr<void>(static_cast<uint32_t>(get(v0)));
    };
    const auto isFree = [&](unsigned node) {
        put(v0, (loadWord(get(node) + 8u) & 0x0fu) ^ 3u);
        return get(v0) == 0u;
    };

    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(sp)) - 0x30u;
        put(sp, word(frame));
        ::ga2::store<uint64_t>(frame + 0x08u, get(current));
        ::ga2::store<uint64_t>(frame + 0x10u, get(owner));
        ::ga2::store<uint64_t>(frame + 0x18u, get(previous));
        ::ga2::store<uint64_t>(frame, get(next));
        ::ga2::store<uint64_t>(frame + 0x20u, get(ra));
    }
    put(current, ctx ? get(a1) : word(header.addr));
    put(owner, ctx ? get(a0) : word(heap.addr));
    put(previous, 0u);
    put(a1, 0x00ffffffu);
    put(a2, loadWord(get(current)));
    put(v1, (loadWord(get(current) + 8u) & 0x00fffff0u) | 3u);
    storeWord(get(current) + 8u, get(v1));
    if (get(a2))
        put(previous, word(get(current) - get(a2) - 0x10u));
    put(next, word(get(current) + loadWord(get(current) + 0x0cu) + 0x10u));

    if (get(previous) && isFree(previous))
    {
        remove(0x78u, previous);
        if (get(next) && isFree(next))
        {
            remove(0xa0u, next);
            put(a0, loadWord(get(next) + 0x0cu));
            put(v1, word(loadWord(get(previous) + 0x0cu) + loadWord(get(current) + 0x0cu) + get(a0) + 0x20u));
            storeWord(get(previous) + 0x0cu, get(v1));
            put(v0, word(get(next) + loadWord(get(next) + 0x0cu) + 0x10u));
            if (get(v0))
                storeWord(get(v0), get(v1));
            if (debugFill(next))
            {
                fill(0xf0u);
                put(a0, get(current));
                fill(0x144u);
            }
        }
        else
        {
            put(v1, loadWord(get(current) + 0x0cu));
            put(v0, word(loadWord(get(previous) + 0x0cu) + get(v1) + 0x10u));
            storeWord(get(previous) + 0x0cu, get(v0));
            if (get(next))
                storeWord(get(next), get(v0));
            if (debugFill(current))
                fill(0x144u);
        }
        return finish(previous);
    }

    if (get(previous))
        put(a0, get(owner));
    if (get(next) && isFree(next))
    {
        remove(0x178u, next);
        put(v1, word(loadWord(get(current) + 0x0cu) + loadWord(get(next) + 0x0cu) + 0x10u));
        storeWord(get(current) + 0x0cu, get(v1));
        put(v0, word(get(next) + loadWord(get(next) + 0x0cu) + 0x10u));
        if (get(v0))
            storeWord(get(v0), get(v1));
        if (debugFill(next))
            fill(0x1c0u);
    }
    return finish(current);
}

// orig zettai 0x1015d8, mugen-1 0x101638, mugen-2 0x101660, eigou-1 0x101638, eigou-2 0x101638; cluster C00014
// Releases a payload through its owning heap and reinserts the coalesced block.
uint32_t C00014(gptr<void> heap, gptr<void> payload, uint64_t arg2, uint64_t arg3)
{
    constexpr uint32_t entry = kAddr_C00014;
    constexpr uint32_t debugFlags[]{0x2b6410u, 0x2d2910u, 0x2b7f10u, 0x2e0990u, 0x2d3990u};
    constexpr uint32_t debug = debugFlags[GA2_DISC];
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned node = 16u, owner = 17u, pointer = 18u, savedA3 = 19u, savedA2 = 20u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    local[a0] = word(heap.addr);
    local[a1] = word(payload.addr);
    local[a2] = arg2;
    local[a3] = arg3;
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        else
            local[reg] = value;
    };
    const auto spin = [&](uint32_t target, uint32_t cycles) {
        if (ctx)
        {
            ctx->pc = target;
            ctx->in_delay_slot = false;
            if (cycles)
                ::ga2::abi::spin(cycles);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto dispatch = [&](uint32_t site, uint32_t target, uint32_t cycles = 8u) {
        if (ctx)
        {
            put(ra, entry + site + 8u);
            ctx->branch_pc = entry + site;
            spin(target, cycles);
        }
    };
    const auto finish = [&](uint32_t result) {
        put(v0, result);
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(sp));
            for (unsigned i = 0; i < 5u; ++i)
                put(node + i, ::ga2::load<uint64_t>(frame + 8u * i));
            put(ra, ::ga2::load<uint64_t>(frame + 0x28u));
            put(sp, word(frame + 0x30u));
            ctx->branch_pc = entry + 0x224u;
            ctx->pc = static_cast<uint32_t>(get(ra));
            ctx->in_delay_slot = false;
        }
        return result;
    };
    const auto guestPointer = [&](unsigned reg) { return gptr<void>(static_cast<uint32_t>(get(reg))); };
    const auto resolveHeader = [&](uint64_t padding) {
        put(v0, word(get(pointer) - padding));
        put(node, padding ? word(get(v0) - 0x10u) : get(a1));
    };
    const auto reload = [&] {
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };

    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(sp)) - 0x30u;
        put(sp, word(frame));
        for (unsigned i = 0; i < 5u; ++i)
            ::ga2::store<uint64_t>(frame + 8u * i, get(node + i));
        ::ga2::store<uint64_t>(frame + 0x28u, get(ra));
    }
    put(owner, get(a0));
    put(pointer, get(a1));
    put(savedA3, get(a3));
    put(a0, loadWord(get(owner) + 0x14u));
    put(savedA2, get(a2));
    if (get(a0))
    {
        put(a1, word(get(pointer) - 0x10u));
        put(v1, loadWord(get(a1) + 8u) & 0x00fffff0u);
        resolveHeader(get(v1));
        put(v1, 0x01000000u);
        put(v0, loadWord(get(node) + 8u) & get(v1));
        if (get(v0))
        {
            put(node, get(a0));
            do
            {
                put(a1, get(pointer));
                put(a2, get(savedA2));
                put(a3, get(savedA3));
                dispatch(0x88u, entry, 0u);
                const uint32_t released = C00014(guestPointer(a0), guestPointer(a1), get(a2), get(a3));
                reload();
                // Stock enters the self-call inline and dispatches the return continuation.
                spin(entry + 0x90u, 8u);
                if (released)
                    return finish(1u);
                put(node, loadWord(get(node) + 0x18u));
                put(a0, get(node));
                if (ctx && get(node))
                {
                    ctx->branch_pc = entry + 0x9cu;
                    spin(entry + 0x80u, 32u);
                }
            } while (get(node));
        }
    }

    put(v1, loadWord(get(owner) + 0x20u));
    if (get(pointer) <= get(v1))
        return finish(0u);
    const uint64_t end = word(get(v1) + loadWord(get(owner) + 0x24u));
    put(a1, word(get(pointer) - 0x10u));
    if (get(pointer) >= end)
        return finish(0u);

    put(v1, loadWord(get(a1) + 8u));
    resolveHeader(get(v1) & 0x00fffff0u);
    put(a1, loadWord(get(node) + 4u));
    put(a2, debug & 0xffff0000u);
    put(v0, loadWord(get(owner) + 0x30u));
    put(a0, loadWord(get(owner) + 0x34u));
    put(v0, word(get(v0) - get(a1)));
    put(v1, loadWord(get(owner) + 0x38u));
    storeWord(get(owner) + 0x30u, get(v0));
    put(v1, word(get(v1) - 1u));
    put(v0, loadWord(get(node) + 0x0cu));
    storeWord(get(owner) + 0x38u, get(v1));
    put(v0, word(get(v0) + 0x10u));
    put(a0, word(get(a0) - get(v0)));
    storeWord(get(owner) + 0x34u, get(a0));
    put(v0, loadWord(debug));
    put(a0, word(get(node) + 0x10u));
    if (get(v0))
    {
        put(a1, word(0xddddddddu));
        put(a2, loadWord(get(node) + 0x0cu));
        dispatch(0x13cu, kAddr_Game_FillMemoryWithCacheSweep);
        Game_FillMemoryWithCacheSweep(get(a0), get(a1), get(a2));
        reload();
    }
    put(a1, get(node));
    put(a0, get(owner));
    dispatch(0x148u, kAddr_C00011);
    const auto merged = C00011(guestPointer(a0), guestPointer(a1));
    reload();
    put(a0, get(owner));
    put(a1, word(merged.addr));
    dispatch(0x154u, kAddr_Common_SizeTreeInsert);
    Common_SizeTreeInsert(guestPointer(a0), guestPointer(a1));
    reload();

    const uint64_t previousCount = loadWord(get(owner) + 0x64u);
    put(v1, loadWord(get(owner) + 0x48u));
    if (previousCount < get(v1))
        storeWord(get(owner) + 0x64u, get(v1));
    put(a0, loadWord(get(owner) + 0x30u));
    float ratio = 0.f;
    if (get(a0) != 0u)
    {
        const uint32_t inUse = static_cast<uint32_t>(loadWord(get(owner) + 0x24u) - loadWord(get(owner) + 0x3cu));
        const uint32_t requested = static_cast<uint32_t>(get(a0));
        const auto unsignedFloat = [](uint32_t value) {
            if (static_cast<int32_t>(value) >= 0)
                return static_cast<float>(static_cast<int32_t>(value));
            const float half = static_cast<float>((value >> 1u) | (value & 1u));
            return half + half;
        };
        put(v1, requested >> 1u);
        ratio = ::ga2::fdivS(unsignedFloat(inUse), unsignedFloat(requested));
    }
    const auto ratioAddress = static_cast<uint32_t>(get(owner) + 0x4cu);
    const auto peakAddress = static_cast<uint32_t>(get(owner) + 0x68u);
    ::ga2::store<float>(ratioAddress, ratio);
    const float peak = ::ga2::load<float>(peakAddress);
    if (ctx)
    {
        ctx->f[0] = peak;
        ctx->f[1] = ratio;
        ctx->fcr31 = (ctx->fcr31 & ~0x800000u) | (peak < ratio ? 0x800000u : 0u);
    }
    if (peak < ratio)
        ::ga2::store<float>(peakAddress, ratio);
    return finish(1u);
}

static uint64_t releaseWithTimer(uint32_t entry, gptr<void> heap, gptr<void> payload, uint64_t arg2, uint64_t arg3)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t secondarySlots[]{0x2b6380u, 0x2d2880u, 0x2b7e80u, 0x2e0900u, 0x2d3900u};
    constexpr uint32_t defaultHeap = heaps[GA2_DISC];
    constexpr uint32_t secondarySlot = secondarySlots[GA2_DISC];
    constexpr uint32_t timer = 0x10000000u;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
    {
        if (!payload.addr)
            return 0u;
        (void)loadWord(timer);
        if (heap.addr == defaultHeap)
        {
            const auto secondary = static_cast<uint32_t>(loadWord(secondarySlot));
            if (secondary && (loadWord(payload.addr - 8u) & 0x02000000u))
                return C00014(gptr<void>(secondary), payload, arg2, arg3);
        }
        C00014(heap, payload, arg2, arg3);
        return loadWord(timer);
    }
    const auto get = [&](unsigned reg) {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto restoreFrame = [&] {
        const uint32_t frame = static_cast<uint32_t>(get(29u));
        put(31u, ::ga2::load<uint64_t>(frame));
        put(29u, word(frame + 0x10u));
    };

    const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
    put(29u, word(frame));
    put(9u, get(5u));
    ::ga2::store<uint64_t>(frame, get(31u));
    put(10u, get(4u));
    put(11u, get(6u));
    put(12u, get(7u));
    if (get(9u))
    {
        put(2u, defaultHeap);
        put(3u, timer);
        put(8u, loadWord(timer));
        if (get(10u) == get(2u))
        {
            put(2u, secondarySlot & 0xffff0000u);
            put(8u, loadWord(secondarySlot));
            put(3u, 0x02000000u);
            if (get(8u))
            {
                put(2u, loadWord(get(9u) - 8u) & get(3u));
                if (get(2u))
                {
                    put(4u, get(8u));
                    restoreFrame();
                    ctx->branch_pc = entry + 0x58u;
                    ctx->in_delay_slot = false;
                    ctx->pc = kAddr_C00014;
                    return C00014(gptr<void>(static_cast<uint32_t>(get(4u))), payload, arg2, arg3);
                }
            }
        }
        put(5u, get(9u));
        put(6u, get(11u));
        put(31u, entry + 0x70u);
        put(7u, get(12u));
        ctx->branch_pc = entry + 0x68u;
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_C00014;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        C00014(heap, payload, arg2, arg3);
        ctx = ::ga2::g_env.ctx;
        put(3u, timer);
        put(2u, loadWord(timer));
    }
    restoreFrame();
    ctx->branch_pc = entry + 0x7cu;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(get(31u));
    return get(2u);
}

// orig zettai 0x102360, mugen-1 0x1023c0, mugen-2 0x1023e8, eigou-1 0x1023c0, eigou-2 0x1023c0; cluster C00024
// Releases a nonnull payload through its designated heap and preserves the timer-based return value.
uint64_t C00024(gptr<void> heap, gptr<void> payload, uint64_t arg2, uint64_t arg3)
{
    return releaseWithTimer(kAddr_C00024, heap, payload, arg2, arg3);
}

// orig zettai 0x102410, mugen-1 0x102470, mugen-2 0x102498, eigou-1 0x102470, eigou-2 0x102470; cluster C00026
// Uses the same release body as C00024 with its own guest entry address.
uint64_t C00026(gptr<void> heap, gptr<void> payload, uint64_t arg2, uint64_t arg3)
{
    return releaseWithTimer(kAddr_C00026, heap, payload, arg2, arg3);
}

static uint64_t releaseDefault(uint32_t entry, gptr<void> payload)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t files[]{0x2d74d8u, 0x2f3ce8u, 0x2d9060u, 0x301f68u, 0x2f4de8u};
    constexpr uint32_t heap = heaps[GA2_DISC];
    constexpr uint32_t file = files[GA2_DISC];
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
        return C00024(gptr<void>(heap), payload, file, 0x74u);

    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
    put(5u, get(4u));
    put(29u, word(frame));
    put(4u, heap);
    put(6u, file);
    ::ga2::store<uint64_t>(frame, get(31u));
    put(31u, entry + 0x24u);
    put(7u, 0x74u);
    ctx->branch_pc = entry + 0x1cu;
    ctx->pc = kAddr_C00024;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const auto result = C00024(gptr<void>(heap), payload, file, 0x74u);
    ctx = ::ga2::g_env.ctx;
    const uint32_t stack = static_cast<uint32_t>(get(29u));
    put(31u, ::ga2::load<uint64_t>(stack));
    put(29u, word(stack + 0x10u));
    ctx->branch_pc = entry + 0x28u;
    ctx->pc = static_cast<uint32_t>(get(31u));
    ctx->in_delay_slot = false;
    return result;
}

// orig zettai 0x103968, mugen-1 0x1039c8, mugen-2 0x1039f0, eigou-1 0x1039c8, eigou-2 0x1039c8; cluster C00060
// Releases a payload through the default heap with the caller's file metadata.
uint64_t C00060(gptr<void> payload)
{
    return releaseDefault(kAddr_C00060, payload);
}

// orig zettai 0x1039d8, mugen-1 0x103a38, mugen-2 0x103a60, eigou-1 0x103a38, eigou-2 0x103a38; cluster C00062
// Uses the same default-heap release body as C00060 at its own entry address.
uint64_t C00062(gptr<void> payload)
{
    return releaseDefault(kAddr_C00062, payload);
}

GA2_END_DISC_NS
