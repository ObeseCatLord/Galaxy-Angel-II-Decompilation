// Consistency checks of the common heap (N6, group F, ordinary natives): the block chain and the free block tree.
// Heap object words: +0x20 first block, +0x24 size of the heap area, +0x28 root of the free block tree. A block has a
// 0x10 byte header: +0 the size of the previous block, +4 and +8 the tree links (left, right; low nibble 0 when valid),
// +8 also holds the block type in its low nibble (1 end, 3 free, <4 valid), +0xc the size.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00101e28, mugen-1 0x00101e88, mugen-2 0x00101eb0, eigou-1 0x00101e88, eigou-2 0x00101e88; cluster 20
// Walks the block chain from +0x20: 1 when a block lies before the first block or beyond the heap area, has a type of 4
// or more (word +8 low nibble), or its previous-size word (+0) is not the size of the block before; 0 when the chain
// ends with an end block (type 1) consistently; 0 for a null object. Descriptive name.
uint32_t Common_CheckHeapBlocks(gptr<void> heap)
{
    constexpr uint32_t entry = kAddr_Common_CheckHeapBlocks;
    auto *ctx = ::ga2::g_env.ctx;
    const bool timed = ctx && ctx->pc == entry;
    const auto word = [](uint32_t value) {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (timed)
        {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        }
    };
    const auto branch = [&](uint32_t offset) {
        if (timed)
            ctx->branch_pc = entry + offset;
    };
    const auto finish = [&](uint32_t result) {
        put(2u, result);
        if (timed)
        {
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[31]));
            ctx->in_delay_slot = false;
        }
        return result;
    };
    const auto checkpoint = [&](uint32_t offset) {
        if (timed)
        {
            ctx->pc = entry + offset;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }
    };
    if (timed ? _mm_cvtsi128_si64(ctx->r[4]) == 0 : heap.addr == 0u)
    {
        branch(8u);
        return finish(0u);
    }
    branch(0u);
    const uint32_t first = ::ga2::load<uint32_t>(heap.addr + 0x20u);
    uint32_t prevSize = 0;
    uint32_t block = first;
    put(3u, word(first));
    put(6u, 0u);
    put(9u, 1u);
    put(8u, word(first));
    put(7u, word(first));
    for (;;)
    {
        branch(0x2cu);
        put(5u, 1u);
        const bool inRange = word(block) >= word(first) &&
                             word(block) < word(first + ::ga2::load<uint32_t>(heap.addr + 0x24u));
        bool invalid = true;
        if (inRange)
        {
            branch(0x40u);
            invalid = (::ga2::load<uint32_t>(block + 8u) & 0xfu) >= 4u;
            put(5u, invalid);
        }
        branch(0x5cu);
        if (invalid)
            return finish(1u);
        const uint32_t previous = ::ga2::load<uint32_t>(block);
        if (previous != prevSize)
        {
            put(2u, word(previous));
            checkpoint(0x10u);
            branch(0x10u);
            return finish(1u);
        }
        const uint32_t type = ::ga2::load<uint32_t>(block + 8u) & 0xfu;
        prevSize = ::ga2::load<uint32_t>(block + 0xcu);
        block = block + prevSize + 0x10u;
        put(2u, type);
        put(3u, word(block));
        put(6u, word(prevSize));
        branch(0x80u);
        if (type == 1u)
            return finish(0u);
        checkpoint(0x28u);
    }
}

// orig zettai 0x00102170, mugen-1 0x001021d0, mugen-2 0x001021f8, eigou-1 0x001021d0, eigou-2 0x001021d0; cluster 21
// Walks the free block tree from the root (+0x28; links +4 left, +8 right, +0 the parent) depth first, left before right:
// returns 0 when every link is valid, else the number of invalid child links of the first node that has one (1 or 2): a
// link is invalid when it is not 16-byte aligned, lies outside the heap area (+0x20, +0x24), or the child's word +0
// is not this node. The root's parent word must be 0 (else 1); an empty tree is 0. A nonzero flag enables the
// depth countdown before each node check. Descriptive name.
uint32_t Common_CheckHeapTree(gptr<void> heap, uint32_t flag)
{
    constexpr uint32_t entry = kAddr_Common_CheckHeapTree;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        const auto word = [](uint32_t value) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        const auto rd = [&](uint64_t address) { return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address))); };
        const auto adjustDepth = [&](uint32_t increment) { put(10u, word(static_cast<uint32_t>(low(10u)) + increment)); };
        const auto checkpoint = [&](uint32_t site, uint32_t target) {
            ctx->branch_pc = entry + site;
            ctx->pc = entry + target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        };
        const auto finish = [&](uint32_t result) {
            put(2u, result);
            ctx->pc = static_cast<uint32_t>(low(31u));
            ctx->in_delay_slot = false;
            return result;
        };

        const uint64_t root = rd(heap.addr + 0x28u);
        put(3u, root);
        ctx->branch_pc = entry + 4u;
        if (root == 0u)
            return finish(0u);
        put(8u, root);
        put(10u, 0u);
        const uint64_t rootParent = rd(root);
        put(3u, rootParent);
        ctx->branch_pc = entry + 0x18u;
        if (rootParent != 0u)
            return finish(1u);

        for (;;)
        {
            if (low(5u) != 0u)
            {
                put(3u, -1);
                put(2u, word(static_cast<uint32_t>(low(10u)) - 1u));
                while (low(2u) != low(3u))
                {
                    put(2u, word(static_cast<uint32_t>(low(2u)) - 1u));
                    checkpoint(0x4cu, 0x38u);
                }
            }
            const uint64_t node = low(8u);
            const uint64_t left = rd(node + 4u);
            put(7u, left);
            uint32_t bad = 0u;
            if (left != 0u)
            {
                bad = 1u;
                if (!(left & 15u))
                {
                    const uint64_t first = rd(heap.addr + 0x20u);
                    put(3u, first);
                    if (left >= first && left < word(static_cast<uint32_t>(first + rd(heap.addr + 0x24u))))
                        bad = rd(left) != node;
                }
            }

            const uint64_t right = rd(node + 8u);
            put(6u, right);
            if (right != 0u)
            {
                if (right & 15u)
                    ++bad;
                else
                {
                    const uint64_t first = rd(heap.addr + 0x20u);
                    put(3u, first);
                    if (right < first || right >= word(static_cast<uint32_t>(first + rd(heap.addr + 0x24u))))
                        ++bad;
                    else
                    {
                        put(3u, bad + 1u);
                        bad += rd(right) != node;
                    }
                }
            }
            put(9u, bad);
            put(2u, bad);
            ctx->branch_pc = entry + 0xecu;
            if (bad != 0u)
                return finish(bad);
            if (left != 0u || right != 0u)
            {
                put(8u, left != 0u ? left : right);
                adjustDepth(1u);
                checkpoint(left != 0u ? 0x100u : 0x114u, 0x20u);
                continue;
            }

            put(3u, rd(node));
            // The leaf branch enters after the depth decrement. The two
            // parent backedges land before it.
            for (;;)
            {
                put(2u, low(9u));
                ctx->branch_pc = entry + 0x128u;
                const uint64_t parent = low(3u);
                if (parent == 0u)
                    return finish(static_cast<uint32_t>(low(9u)));
                const uint64_t parentLeft = rd(parent + 4u);
                const bool cameFromLeft = parentLeft == low(8u);
                put(2u, parentLeft);
                put(8u, parent);
                if (!cameFromLeft)
                {
                    checkpoint(0x13cu, 0x120u);
                    put(3u, rd(low(3u)));
                    adjustDepth(-1u);
                    continue;
                }
                const uint64_t sibling = rd(parent + 8u);
                put(2u, sibling);
                if (sibling == 0u)
                {
                    put(3u, rd(parent));
                    checkpoint(0x150u, 0x124u);
                    adjustDepth(-1u);
                    continue;
                }
                put(8u, rd(parent + 8u));
                checkpoint(0x160u, 0x20u);
                break;
            }
        }
    }

    (void)flag;
    uint32_t t0 = at<uint32_t>(heap.addr + 0x28u);
    if (t0 == 0u)
        return 0u;
    if (at<uint32_t>(t0) != 0u)
        return 1u;
    for (;;)
    {
        const uint32_t a3 = at<uint32_t>(t0 + 4u); // left child
        uint32_t bad = 0;
        auto invalid = [&](uint32_t child) -> uint32_t {
            if ((child & 0xfu) != 0u)
                return 1u;
            const uint32_t start = at<uint32_t>(heap.addr + 0x20u);
            if (child < start)
                return 1u;
            if (!(child < start + at<uint32_t>(heap.addr + 0x24u)))
                return 1u;
            return at<uint32_t>(child) != t0 ? 1u : 0u;
        };
        if (a3 != 0u)
            bad = invalid(a3);
        const uint32_t a2 = at<uint32_t>(t0 + 8u); // right child
        if (a2 != 0u)
            bad += invalid(a2);
        if (bad != 0u)
            return bad;
        if (a3 != 0u)
        {
            t0 = a3;
            continue;
        }
        if (a2 != 0u)
        {
            t0 = a2;
            continue;
        }
        uint32_t parent = at<uint32_t>(t0);
        for (;;)
        {
            if (parent == 0u)
                return 0u;
            const uint32_t left = at<uint32_t>(parent + 4u);
            const uint32_t came = t0;
            t0 = parent;
            if (left != came)
            {
                parent = at<uint32_t>(parent);
                continue;
            }
            const uint32_t right = at<uint32_t>(t0 + 8u);
            if (right == 0u)
            {
                parent = at<uint32_t>(t0);
                continue;
            }
            t0 = right;
            break;
        }
    }
}

GA2_END_DISC_NS
