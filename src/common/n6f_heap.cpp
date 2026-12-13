// The two common heap searches differ only in which child they follow at two tree descents.
#include "ga2gen.h"

#include "ga2/guest.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint32_t heapFind(gptr<void> heap, uint32_t size, uint32_t align, uint32_t entry, uint32_t childOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        std::array<uint64_t, 32> local{};
        local[4] = word(heap.addr);
        local[5] = word(size);
        local[6] = word(align);

        const auto get = [&](unsigned reg) {
            return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
        };
        const auto put = [&](unsigned reg, uint64_t value) {
            if (ctx)
            {
                const __m128i old = ctx->r[reg];
                ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
            }
            else
                local[reg] = value;
        };
        const auto rd = [](uint64_t address) {
            return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address)));
        };
        const auto branch = [&](uint32_t offset) {
            if (ctx)
                ctx->branch_pc = entry + offset;
        };
        const auto checkpoint = [&](uint32_t offset, uint32_t cycles) {
            if (ctx)
            {
                ctx->pc = entry + offset;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(cycles);
                ctx = ::ga2::g_env.ctx;
            }
        };
        const auto dispatchCheck = [&](uint32_t offset, uint32_t target) {
            if (ctx)
            {
                put(31u, entry + offset + 8u);
                branch(offset);
                ctx->pc = target;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(8u);
                ctx = ::ga2::g_env.ctx;
            }
        };
        const auto checkDivisor = [&](uint32_t offset) {
            if (ctx && get(6u) == 0u)
            {
                branch(offset);
                ctx->pc = entry + offset + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = entry + offset + 8u;
            }
        };
        const auto requiredSize = [&](uint32_t numerator, uint64_t cursor, uint32_t header) {
            const uint32_t divisor = static_cast<uint32_t>(get(6u));
            const uint32_t quotient = divisor ? numerator / divisor : UINT32_MAX;
            // The subsequent signed word multiply replaces both halves of DIVU's result.
            const int64_t product = static_cast<int64_t>(static_cast<int32_t>(quotient)) *
                                    static_cast<int32_t>(divisor);
            if (ctx)
            {
                ctx->lo = word(static_cast<uint32_t>(product));
                ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
            }
            return word(static_cast<uint32_t>(product - static_cast<uint32_t>(cursor) -
                                              header + static_cast<uint32_t>(get(5u))));
        };

        if (ctx)
        {
            put(29u, word(static_cast<uint32_t>(get(29u)) - 0x20u));
            put(8u, 0u);
            const uint32_t stack = static_cast<uint32_t>(get(29u));
            ::ga2::store<uint64_t>(stack + 8u, get(17u));
            put(17u, get(4u));
            ::ga2::store<uint64_t>(stack, get(16u));
            put(9u, 0u);
            ::ga2::store<uint64_t>(stack + 0x10u, get(31u));
        }
        else
            put(17u, word(heap.addr));
        const auto finish = [&](uint64_t result) {
            put(2u, result);
            if (ctx)
            {
                const uint32_t stack = static_cast<uint32_t>(get(29u));
                put(16u, ::ga2::load<uint64_t>(stack));
                put(17u, ::ga2::load<uint64_t>(stack + 8u));
                put(31u, ::ga2::load<uint64_t>(stack + 0x10u));
                put(29u, word(stack + 0x20u));
                ctx->branch_pc = entry + 0x254u;
                ctx->in_delay_slot = false;
                ctx->pc = static_cast<uint32_t>(get(31u));
            }
            return static_cast<uint32_t>(result);
        };

        const uint64_t root = rd(get(17u) + 0x28u);
        put(3u, root);
        branch(0x20u);
        put(2u, 0u);
        if (root == 0u)
            return finish(0u);

        put(4u, root);
        checkDivisor(0x2cu);
        put(7u, rd(root + 0xcu));
        const uint32_t firstNumerator = static_cast<uint32_t>(root + get(6u) - 1u);
        put(3u, word(firstNumerator));
        bool fits = get(7u) >= requiredSize(firstNumerator, root, 0u);
        put(2u, !fits);
        if (fits)
        {
            put(8u, root);
            branch(0x64u);
            put(2u, rd(root + childOffset));
        }

        // Follow the tree until a fitting node has no smaller candidate, or the scan is needed.
        bool cursorAdvanced = false;
        for (;;)
        {
            if (!fits)
            {
                branch(0x70u);
                put(2u, word(static_cast<uint32_t>(get(8u)) - 0x10u));
                if (get(8u) != 0u)
                    return finish(get(2u));

                put(2u, rd(get(4u) + 8u));
                if (get(2u) != 0u)
                    branch(0x7cu);
                else
                {
                    const bool tooSmall = get(7u) < get(5u);
                    put(2u, tooSmall);
                    if (tooSmall)
                        break;
                    put(2u, rd(get(4u) + 4u));
                    put(9u, 1u);
                }
            }
            const uint64_t node = cursorAdvanced && fits ? get(4u) : get(2u);
            if (node == 0u)
                break;
            put(4u, node);
            const uint32_t end = static_cast<uint32_t>(node + get(6u));
            put(2u, word(end));
            checkDivisor(0xa8u);
            const uint64_t capacity = rd(node + 0xcu);
            put(3u, capacity);
            put(7u, capacity);
            fits = capacity >= requiredSize(end - 1u, node, 0u);
            put(2u, !fits);
            if (fits)
            {
                put(8u, node);
                put(2u, rd(node + childOffset));
                branch(0xe4u);
                put(4u, get(2u));
                if (get(2u) != 0u)
                {
                    checkpoint(0xa4u, 32u);
                    cursorAdvanced = true;
                }
                else
                    break;
            }
            else
                checkpoint(0x70u, 32u);
        }

        branch(0xecu);
        put(2u, word(static_cast<uint32_t>(get(8u)) - 0x10u));
        if (get(8u) != 0u)
            return finish(get(2u));
        branch(0xf4u);
        const uint64_t head = rd(get(17u) + 0x20u);
        put(2u, head);
        const bool fastScan = get(9u) != 0u;
        if (fastScan)
        {
            branch(0xfcu);
            put(4u, 0u);
        }
        else
        {
            branch(0x198u);
            put(16u, 0u);
        }

        const unsigned cursorReg = fastScan ? 4u : 7u;
        const unsigned typeReg = fastScan ? 7u : 4u;
        if (head != 0u)
        {
            put(cursorReg, head);
            put(3u, 1u);
            put(typeReg, rd(head + 8u));
            put(2u, get(typeReg) & 15u);
            if (get(2u) != 1u)
            {
                put(9u, 3u);
                put(8u, 1u);
                while (get(2u) != 1u)
                {
                    const uint64_t cursor = get(cursorReg);
                    uint64_t capacity;
                    if (get(2u) != 3u)
                    {
                        branch(fastScan ? 0x128u : 0x1c0u);
                        capacity = rd(cursor + 12u);
                        put(3u, capacity);
                    }
                    else
                    {
                        const uint32_t end = static_cast<uint32_t>(cursor + get(6u));
                        put(2u, word(end));
                        checkDivisor(fastScan ? 0x134u : 0x1ccu);
                        capacity = rd(cursor + 12u);
                        put(3u, capacity);
                        const bool fitsBlock = capacity >= requiredSize(end + 15u, cursor, 0x10u);
                        put(2u, !fitsBlock);
                        if (!fastScan || !fitsBlock)
                        {
                            branch(fastScan ? 0x160u : 0x1f8u);
                            put(2u, word(static_cast<uint32_t>(cursor + capacity)));
                        }
                        if (fitsBlock)
                        {
                            branch(fastScan ? 0x168u : 0x200u);
                            if (fastScan)
                                return finish(cursor);
                            put(16u, cursor);
                            break;
                        }
                    }
                    put(2u, word(static_cast<uint32_t>(cursor + capacity)));
                    put(cursorReg, word(static_cast<uint32_t>(cursor + capacity + 0x10u)));
                    put(typeReg, rd(get(cursorReg) + 8u));
                    put(2u, get(typeReg) & 15u);
                    if (get(2u) != 1u)
                        checkpoint(fastScan ? 0x128u : 0x1c0u, 32u);
                }
            }
        }

        if (fastScan)
        {
            put(4u, 0u);
            branch(0x18cu);
            return finish(0u);
        }
        branch(0x224u);
        put(2u, get(16u));
        if (get(16u) == 0u)
            return finish(0u);

        const auto selectedHeap = gptr<void>(static_cast<uint32_t>(get(17u)));
        put(5u, -1);
        put(4u, get(17u));
        dispatchCheck(0x230u, kAddr_Common_CheckHeapBlocks);
        Common_CheckHeapBlocks(selectedHeap);
        if (ctx)
            ctx = ::ga2::g_env.ctx;
        put(4u, get(17u));
        put(5u, 1u);
        dispatchCheck(0x23cu, kAddr_Common_CheckHeapTree);
        Common_CheckHeapTree(selectedHeap, 1u);
        if (ctx)
            ctx = ::ga2::g_env.ctx;
        return finish(get(16u));
    }
} // namespace

// orig zettai 0x1005f0, mugen-1 0x100650, mugen-2 0x100678, eigou-1 0x100650, eigou-2 0x100650; cluster C00006
// Finds a fitting free block, preferring the +4 child during descent.
uint32_t Common_HeapFindBlockA(gptr<void> heap, uint32_t size, uint32_t align)
{
    return heapFind(heap, size, align, kAddr_Common_HeapFindBlockA, 4u);
}

// orig zettai 0x100850, mugen-1 0x1008b0, mugen-2 0x1008d8, eigou-1 0x1008b0, eigou-2 0x1008b0; cluster C00007
// Finds a fitting free block, preferring the +8 child during descent.
uint32_t Common_HeapFindBlockB(gptr<void> heap, uint32_t size, uint32_t align)
{
    return heapFind(heap, size, align, kAddr_Common_HeapFindBlockB, 8u);
}

GA2_END_DISC_NS
