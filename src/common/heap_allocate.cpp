#include "ga2gen.h"
#include "ga2/fpu.h"
#include "heap_words.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint64_t rd(uint64_t addr)
    {
        return word(::ga2::load<uint32_t>(static_cast<uint32_t>(addr)));
    }

    void wr(uint64_t addr, uint64_t value)
    {
        ::ga2::store<uint32_t>(static_cast<uint32_t>(addr), static_cast<uint32_t>(value));
    }
}

// orig zettai 0x101140, mugen-1 0x1011a0, mugen-2 0x1011c8, eigou-1 0x1011a0, eigou-2 0x1011a0; cluster C00013
// Allocates an aligned block at the requested end of a heap and updates its free tree.
gptr<void> C00013(gptr<void> heap, uint32_t bytes, uint64_t alignment, gptr<const char> label,
                  gptr<const char>, uint32_t, uint64_t fromEnd, uint64_t flags)
{
    constexpr uint32_t entry = kAddr_C00013;
    constexpr uint32_t debugWords[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
    constexpr uint32_t debugNames[]{0x2d7420u, 0x2f3c30u, 0x2d8fa8u, 0x301eb0u, 0x2f4d30u};
    constexpr uint32_t debug = debugWords[GA2_DISC];
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;

    std::array<uint64_t, 32> local{};
    local[4] = word(heap.addr);
    local[5] = word(bytes);
    local[6] = alignment;
    local[7] = word(label.addr);
    local[10] = fromEnd;
    local[11] = flags;
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (!ctx)
        {
            local[reg] = value;
            return;
        }
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto branch = [&](uint32_t site) {
        if (ctx)
            ctx->branch_pc = entry + site;
    };
    const auto spinAt = [&](uint32_t site, uint32_t cycles) {
        if (ctx)
        {
            ctx->pc = site;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto dispatch = [&](uint32_t site, uint32_t callee) {
        put(31u, entry + site + 8u);
        branch(site);
        spinAt(callee, 8u);
    };
    const auto reloadContext = [&] {
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    const auto checkDivisor = [&](uint32_t site) {
        if (ctx && get(18u) == 0u)
        {
            branch(site);
            ctx->pc = entry + site + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = entry + site + 8u;
        }
    };
    const auto divide = [&](uint32_t numerator) {
        const uint32_t divisor = static_cast<uint32_t>(get(18u));
        const uint32_t quotient = divisor ? numerator / divisor : UINT32_MAX;
        if (ctx)
        {
            ctx->lo = word(quotient);
            ctx->hi = word(divisor ? numerator % divisor : numerator);
        }
        return quotient;
    };
    const auto multiply = [&](uint32_t quotient) {
        const int64_t result = static_cast<int64_t>(static_cast<int32_t>(quotient)) *
                               static_cast<int32_t>(get(18u));
        if (ctx)
        {
            ctx->lo = word(static_cast<uint32_t>(result));
            ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(result) >> 32u));
        }
        return word(static_cast<uint32_t>(result));
    };

    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x40u;
        put(29u, word(frame));
        ::ga2::store<uint64_t>(frame + 0x30u, get(31u));
        for (unsigned i = 0; i < 6u; ++i)
            ::ga2::store<uint64_t>(frame + i * 8u, get(16u + i));
    }
    put(16u, get(4u));
    put(17u, get(7u));
    put(18u, get(6u));
    put(19u, get(10u));
    put(20u, get(5u));
    put(21u, get(11u));

    const auto finish = [&](uint64_t result) {
        put(2u, result);
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(29u));
            for (unsigned i = 0; i < 6u; ++i)
                put(16u + i, ::ga2::load<uint64_t>(frame + i * 8u));
            put(31u, ::ga2::load<uint64_t>(frame + 0x30u));
            put(29u, word(frame + 0x40u));
            ctx->pc = static_cast<uint32_t>(get(31u));
            ctx->in_delay_slot = false;
            branch(0x490u);
        }
        return gptr<void>(static_cast<uint32_t>(result));
    };

    while (!(rd(get(16u) + 0x2cu) & 1u))
    {
        put(2u, 0u);
        put(4u, get(16u));
        dispatch(0x48u, kAddr_Common_GetWord0C);
        put(2u, word(Common_GetWord0C(gptr<void>(static_cast<uint32_t>(get(16u))))));
        branch(0x50u);
        put(3u, 0x01000000u);
        if (get(2u) == 0u)
            break;
        put(16u, get(2u));
        put(21u, get(21u) | get(3u));
        branch(0x5cu);
        spinAt(entry + 0x38u, 32u);
    }
    put(2u, debug & 0xffff0000u);
    put(3u, rd(debug));
    if (static_cast<int64_t>(get(3u)) >= 0)
    {
        branch(0x78u);
        put(5u, get(17u));
        if (get(17u) != 0u)
        {
            const uint32_t text = debugNames[GA2_DISC];
            const auto name = gptr<const char>(static_cast<uint32_t>(get(17u)));
            put(4u, text);
            dispatch(0x84u, kAddr_Libc_strcmp);
            const int32_t compared = Libc_strcmp(gptr<const char>(text), name);
            reloadContext();
            put(2u, word(static_cast<uint32_t>(compared)));
        }
    }

    branch(0x8cu);
    put(2u, get(18u) & 15u);
    if (get(18u) == 0u)
    {
        branch(0x94u);
        put(18u, 16u);
    }
    else
    {
        branch(0xa0u);
        const uint32_t rounded = static_cast<uint32_t>(get(18u) + 15u);
        if (get(2u) != 0u)
        {
            branch(0xacu);
            put(2u, rounded >> 4u);
            put(18u, word(rounded & ~15u));
        }
        else
        {
            put(2u, 0x00fffff0u);
            const bool exceeds = get(18u) > get(2u);
            put(3u, exceeds);
            if (exceeds)
                put(18u, get(2u));
        }
    }

    const auto heapObject = [&] { return gptr<void>(static_cast<uint32_t>(get(16u))); };
    const bool backwards = get(19u) != 0u;
    branch(0xc8u);
    put(4u, get(16u));
    put(5u, get(20u));
    put(6u, get(18u));
    dispatch(backwards ? 0xd4u : 0xecu, backwards ? kAddr_Common_HeapFindBlockB : kAddr_Common_HeapFindBlockA);
    const auto search = backwards ? Common_HeapFindBlockB : Common_HeapFindBlockA;
    const uint32_t found = search(heapObject(), static_cast<uint32_t>(get(20u)), static_cast<uint32_t>(get(18u)));
    reloadContext();
    if (backwards)
        branch(0xdcu);
    put(17u, word(found));
    if (found == 0u)
    {
        put(4u, get(16u));
        put(5u, -1);
        dispatch(0x104u, kAddr_Common_CheckHeapBlocks);
        Common_CheckHeapBlocks(heapObject());
        reloadContext();
        put(4u, get(16u));
        put(5u, 1u);
        dispatch(0x110u, kAddr_Common_CheckHeapTree);
        Common_CheckHeapTree(heapObject(), 1u);
        reloadContext();
        put(4u, get(16u));
        dispatch(0x118u, kAddr_Common_C00044);
        if (ctx)
            Common_C00044(get(16u));
        else
            put(4u, rd(get(16u) + 0x50u));
        return finish(0u);
    }

    branch(0xf8u);
    put(4u, get(16u));
    put(5u, get(17u));
    dispatch(0x128u, kAddr_Common_SizeTreeRemove);
    Common_SizeTreeRemove(heapObject(), gptr<void>(found));
    reloadContext();

    branch(0x130u);
    const auto allocation = [&] { return get(17u); };
    const auto insert = [&](uint32_t site, uint64_t block) {
        put(4u, get(16u));
        put(5u, block);
        dispatch(site, kAddr_Common_SizeTreeInsert);
        Common_SizeTreeInsert(heapObject(), gptr<void>(static_cast<uint32_t>(block)));
        reloadContext();
    };
    const uint32_t requested = static_cast<uint32_t>(get(20u));
    put(2u, word(requested + 15u));
    if (backwards)
    {
        const uint32_t rounded = (requested + 15u) & ~15u;
        put(3u, rd(allocation() + 12u));
        put(2u, rounded >> 4u);
        checkDivisor(0x140u);
        put(3u, word(static_cast<uint32_t>(allocation() + get(3u))));
        put(2u, word(rounded));
        const uint64_t nextHeader = word(static_cast<uint32_t>(get(3u) + 16u));
        put(7u, nextHeader);
        put(3u, word(static_cast<uint32_t>(nextHeader - rounded)));
        const uint64_t following = multiply(divide(static_cast<uint32_t>(get(3u))));
        const uint64_t split = word(static_cast<uint32_t>(following - 16u));
        put(5u, split);
        put(3u, following);
        put(2u, allocation() < split);
        put(6u, 0u);
        branch(0x16cu);
        if (allocation() < split)
        {
            const uint32_t distance = static_cast<uint32_t>(split - allocation());
            put(3u, word(distance));
            put(2u, distance < 0x20u);
            branch(0x17cu);
            const uint32_t tailLength = static_cast<uint32_t>(nextHeader - split);
            put(2u, word(tailLength));
            if (distance >= 0x20u)
            {
                const uint32_t prefix = distance - 16u;
                const uint32_t tail = tailLength - 16u;
                put(3u, word(prefix));
                put(2u, word(tail));
                put(4u, 3u);
                wr(allocation() + 12u, prefix);
                put(6u, split);
                wr(split, prefix);
                wr(split + 8u, 3u);
                wr(split + 12u, tail);
                wr(nextHeader, tail);
            }
        }
        branch(0x1a8u);
        put(5u, allocation());
        if (get(6u) != 0u)
        {
            const uint64_t remainder = allocation();
            put(17u, get(6u));
            put(19u, word(static_cast<uint32_t>(allocation() + 16u)));
            insert(0x1b8u, remainder);
            branch(0x1c0u);
        }
        else
            put(19u, word(static_cast<uint32_t>(allocation() + 16u)));
    }
    else
    {
        put(19u, word(static_cast<uint32_t>(allocation() + 16u)));
        checkDivisor(0x1ccu);
        const uint32_t end = static_cast<uint32_t>(get(19u) + get(18u));
        const uint64_t capacity = rd(allocation() + 12u);
        put(7u, capacity);
        const uint64_t aligned = multiply(divide(end - 1u));
        const uint32_t used = static_cast<uint32_t>(aligned - allocation() + requested - 1u) & ~15u;
        put(2u, used >> 4u);
        put(6u, word(used));
        const bool smallRemainder = capacity < word(used + 0x20u);
        put(3u, smallRemainder);
        if (!smallRemainder)
        {
            const uint64_t free = word(static_cast<uint32_t>(allocation() + used + 16u));
            const uint64_t nextHeader = word(static_cast<uint32_t>(allocation() + capacity + 16u));
            put(4u, 3u);
            put(5u, free);
            put(3u, nextHeader);
            wr(free + 8u, 3u);
            wr(free, used);
            const uint64_t rest = word(static_cast<uint32_t>(rd(allocation() + 12u) - used - 16u));
            put(2u, rest);
            wr(free + 12u, rest);
            branch(0x23cu);
            wr(allocation() + 12u, used);
            if (nextHeader != 0u)
                wr(nextHeader, rd(free + 12u));
            put(6u, free);
        }
        else
        {
            branch(0x208u);
            put(6u, 0u);
        }
        branch(0x250u);
        put(5u, get(6u));
        if (get(6u) != 0u)
        {
            insert(0x258u, get(6u));
            branch(0x260u);
        }
    }

    const uint32_t nextNumerator = static_cast<uint32_t>(get(19u) + get(18u) - 1u);
    put(5u, word(nextNumerator));
    const uint32_t quotient = divide(nextNumerator);
    const uint64_t allocatedFlags = (rd(allocation() + 8u) & ~uint64_t{15}) | 2u | (get(21u) & 0xff000000u);
    put(2u, allocatedFlags);
    put(3u, word(0xff000000u));
    put(4u, debug & 0xffff0000u);
    wr(allocation() + 8u, allocatedFlags);
    checkDivisor(0x2a0u);
    put(5u, word(quotient));
    put(18u, multiply(quotient));
    const uint64_t padding = word(static_cast<uint32_t>(get(18u) - allocation() - 16u));
    put(2u, padding);
    put(3u, (allocatedFlags & word(0xff00000fu)) | padding);
    wr(allocation() + 8u, get(3u));

    put(2u, rd(debug + 4u));
    put(4u, get(18u));
    branch(0x2ccu);
    if (get(2u) != 0u)
    {
        put(5u, word(0xcdcdcdcdu));
        put(6u, get(20u));
        dispatch(0x2dcu, kAddr_Game_FillMemoryWithCacheSweep);
        Game_FillMemoryWithCacheSweep(get(18u), word(0xcdcdcdcdu), get(20u));
        reloadContext();
    }

    constexpr uint32_t paddingMask = 0x00fffff0u;
    put(3u, paddingMask);
    put(2u, rd(allocation() + 8u) & paddingMask);
    branch(0x2f4u);
    wr(allocation() + 4u, get(20u));
    if (get(2u) != 0u)
    {
        const uint64_t headerStart = ::ga2::loadHeapWord(static_cast<uint32_t>(allocation()));
        const uint64_t headerEnd = ::ga2::loadHeapWord(static_cast<uint32_t>(allocation() + 8u));
        put(4u, headerEnd);
        ::ga2::storeHeapWord(static_cast<uint32_t>(get(18u) - 16u), headerStart);
        ::ga2::storeHeapWord(static_cast<uint32_t>(get(18u) - 8u), headerEnd);
        put(2u, rd(allocation() + 8u) & paddingMask);
        const uint64_t gap = word(static_cast<uint32_t>(get(2u) - 16u));
        put(6u, gap);
        put(5u, 0x44440000u);
        branch(0x328u);
        if (gap != 0u)
        {
            put(4u, get(19u));
            put(5u, 0x44444444u);
            dispatch(0x334u, kAddr_Game_FillMemoryWithCacheSweep);
            Game_FillMemoryWithCacheSweep(get(19u), 0x44444444u, gap);
            reloadContext();
        }
    }

    const uint64_t h = get(16u);
    const uint64_t requestedBytes = word(static_cast<uint32_t>(rd(h + 0x30u) + get(20u)));
    const uint64_t occupiedBytes = word(static_cast<uint32_t>(rd(h + 0x34u) + rd(allocation() + 12u) + 16u));
    const uint64_t allocations = word(static_cast<uint32_t>(rd(h + 0x38u) + 1u));
    wr(h + 0x30u, requestedBytes);
    const uint64_t peak = rd(h + 0x50u);
    wr(h + 0x38u, allocations);
    wr(h + 0x34u, occupiedBytes);
    if (peak < requestedBytes)
        wr(h + 0x50u, requestedBytes);
    if (rd(h + 0x58u) < allocations)
        wr(h + 0x58u, allocations);
    const uint64_t free = rd(h + 0x3cu);
    if (free < rd(h + 0x5cu))
        wr(h + 0x5cu, free);
    const uint64_t largest = rd(h + 0x44u);
    if (largest < rd(h + 0x60u))
        wr(h + 0x60u, largest);
    const uint64_t water = word(static_cast<uint32_t>(allocation() + rd(allocation() + 12u) - rd(h + 0x20u) + 16u));
    const bool rises = rd(h + 0x6cu) < water;
    if (rises)
        wr(h + 0x6cu, water);
    put(3u, rises);
    put(5u, occupiedBytes);
    put(6u, free);
    put(4u, requestedBytes);
    if (requestedBytes == 0u)
        wr(h + 0x4cu, 0u);
    else
    {
        const uint32_t inUse = static_cast<uint32_t>(rd(h + 0x24u) - free);
        const uint32_t demand = static_cast<uint32_t>(requestedBytes);
        const auto unsignedFloat = [](uint32_t value) {
            if (static_cast<int32_t>(value) >= 0)
                return static_cast<float>(static_cast<int32_t>(value));
            const float half = static_cast<float>((value >> 1u) | (value & 1u));
            return half + half;
        };
        const float ratio = ::ga2::fdivS(unsignedFloat(inUse), unsignedFloat(demand));
        const float previous = ::ga2::load<float>(static_cast<uint32_t>(h + 0x68u));
        ::ga2::store<float>(static_cast<uint32_t>(h + 0x4cu), ratio);
        if (ctx)
        {
            ctx->f[0] = previous;
            ctx->f[1] = ratio;
            ctx->fcr31 = (ctx->fcr31 & ~0x800000u) | (previous < ratio ? 0x800000u : 0u);
        }
        if (previous < ratio)
            ::ga2::store<float>(static_cast<uint32_t>(h + 0x68u), ratio);
        put(3u, demand >> 1u);
    }
    return finish(get(18u));
}

GA2_END_DISC_NS
