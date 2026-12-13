// Size tree (pool object `self`, block `item`): the block's size word is at +0xc and its flag word at +8 (low nibble 2 =
// removed, 3 = in the tree); the tree links live in a 0x10 byte header at item + 0x10: +0 parent, +4 left (smaller),
// +8 right, +0xc the size copy. self: +0x28 root, +0x3c sum of sizes, +0x40 sum of (size + 0x10), +0x44 largest size,
// +0x48 block count.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00100ab0, mugen-1 0x00100b10, mugen-2 0x00100b38, eigou-1 0x00100b10, eigou-2 0x00100b10; cluster 8
// Removes a block from the size tree: counters updated, the node unlinked (a node with two children is replaced by its
// right subtree and the left subtree hung under the right subtree's leftmost node), then the largest size (+0x44) is
// recomputed from the rightmost node (0 when the tree is empty). The original's value in v0 at return is not defined.
void Common_SizeTreeRemove(gptr<void> self, gptr<void> item)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Common_SizeTreeRemove;
    if (ctx && ctx->pc == entry)
    {
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto word = [](uint32_t value) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        const auto rd = [&](uint64_t address) { return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address))); };
        const auto wr = [](uint64_t address, uint64_t value) {
            ::ga2::store<uint32_t>(static_cast<uint32_t>(address), static_cast<uint32_t>(value));
        };
        const auto checkpoint = [&](uint32_t site, uint32_t target) {
            ctx->branch_pc = entry + site;
            ctx->in_delay_slot = false;
            ctx->pc = entry + target;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        };
        const uint64_t heap = low(4u);
        const uint64_t block = low(5u);
        const uint64_t node = word(static_cast<uint32_t>(block + 0x10u));
        put(9u, heap);
        put(8u, node);
        const uint64_t size = rd(block + 12u);
        const uint64_t freeBytes = rd(heap + 0x3cu);
        const uint64_t freeWithHeaders = rd(heap + 0x40u);
        const uint64_t parent = rd(node);
        put(6u, parent);
        put(7u, -16);
        wr(heap + 0x3cu, freeBytes - size);
        const uint64_t count = rd(heap + 0x48u);
        const uint64_t sizeWithHeader = word(static_cast<uint32_t>(rd(block + 12u) + 0x10u));
        const uint64_t left = rd(node + 4u);
        put(10u, left);
        put(3u, word(static_cast<uint32_t>(count - 1u)));
        wr(heap + 0x48u, low(3u));
        put(4u, word(static_cast<uint32_t>(freeWithHeaders - sizeWithHeader)));
        wr(heap + 0x40u, low(4u));
        wr(block + 8u, (rd(block + 8u) & ~uint64_t{15}) | 2u);

        const uint64_t right = rd(node + 8u);
        const auto replaceLink = [&](uint64_t replacement) {
            if (parent == 0u)
                wr(heap + 0x28u, replacement);
            else
                wr(parent + (rd(parent + 4u) == node ? 4u : 8u), replacement);
        };
        if (left == 0u)
        {
            if (right != 0u)
                wr(right, parent);
            replaceLink(right ? rd(node + 8u) : 0u);
        }
        else if (right == 0u)
        {
            wr(left, parent);
            replaceLink(rd(node + 4u));
        }
        else
        {
            put(3u, right);
            put(4u, rd(right + 4u));
            if (low(4u) != 0u)
            {
                do
                {
                    put(3u, low(4u));
                    const uint64_t child = rd(low(3u) + 4u);
                    put(2u, child);
                    put(4u, child);
                    if (child != 0u)
                        checkpoint(0xc4u, 0xb0u);
                } while (low(2u) != 0u);
            }
            wr(low(3u) + 4u, left);
            wr(rd(node + 4u), low(3u));
            put(3u, rd(node + 8u));
            wr(low(3u), parent);
            replaceLink(rd(node + 8u));
        }

        const uint64_t root = rd(heap + 0x28u);
        put(2u, root);
        put(3u, root);
        if (root != 0u)
        {
            put(4u, rd(root + 8u));
            if (low(4u) != 0u)
            {
                do
                {
                    put(3u, low(4u));
                    const uint64_t child = rd(low(3u) + 8u);
                    put(2u, child);
                    put(4u, child);
                    if (child != 0u)
                        checkpoint(0x164u, 0x150u);
                } while (low(2u) != 0u);
            }
            put(2u, rd(low(3u) + 12u));
        }
        wr(heap + 0x44u, low(2u));
        ctx->branch_pc = entry + (root != 0u ? 0x170u : 0x178u);
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(low(31u));
        return;
    }

    const uint32_t it = item.addr;
    const uint32_t node = it + 0x10u;
    uint32_t a2 = at<uint32_t>(it + 0xcu);
    uint32_t v0 = field<uint32_t>(self, 0x3c);
    uint32_t a0 = field<uint32_t>(self, 0x40);
    v0 = v0 - a2;
    a2 = at<uint32_t>(node);
    field<uint32_t>(self, 0x3c) = v0;
    uint32_t v1 = field<uint32_t>(self, 0x48);
    v0 = at<uint32_t>(it + 0xcu);
    v1 = v1 - 1u;
    const uint32_t left = at<uint32_t>(node + 4u);
    v0 = v0 + 0x10u;
    field<uint32_t>(self, 0x48) = v1;
    a0 = a0 - v0;
    field<uint32_t>(self, 0x40) = a0;
    v0 = at<uint32_t>(it + 8u);
    v0 = (v0 & 0xfffffff0u) | 2u;
    at<uint32_t>(it + 8u) = v0; // the delay slot of the branch on `left`
    const uint32_t parent = a2;
    if (left == 0u)
    {
        const uint32_t right = at<uint32_t>(node + 8u);
        if (right == 0u)
        {
            // a leaf
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = 0u;
            }
            else if (at<uint32_t>(parent + 4u) != node)
            {
                at<uint32_t>(parent + 8u) = 0u;
            }
            else
            {
                at<uint32_t>(parent + 4u) = 0u;
            }
        }
        else
        {
            // only a right child
            at<uint32_t>(right) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 8u);
            }
            else
            {
                const uint32_t pl = at<uint32_t>(parent + 4u);
                v0 = at<uint32_t>(node + 8u);
                if (pl != node)
                    at<uint32_t>(parent + 8u) = v0;
                else
                    at<uint32_t>(parent + 4u) = v0;
            }
        }
    }
    else
    {
        const uint32_t right = at<uint32_t>(node + 8u);
        if (right == 0u)
        {
            // only a left child
            at<uint32_t>(left) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 4u);
            }
            else
            {
                const uint32_t pl = at<uint32_t>(parent + 4u);
                v0 = at<uint32_t>(node + 4u);
                if (pl != node)
                    at<uint32_t>(parent + 8u) = v0;
                else
                    at<uint32_t>(parent + 4u) = v0;
            }
        }
        else
        {
            // two children: the left subtree goes under the leftmost node of the right subtree
            a0 = at<uint32_t>(right + 4u);
            v1 = right;
            if (a0 == 0u)
            {
                at<uint32_t>(right + 4u) = left;
            }
            else
            {
                do
                {
                    v1 = a0;
                    v0 = at<uint32_t>(v1 + 4u);
                    a0 = v0;
                } while (v0 != 0u);
                at<uint32_t>(v1 + 4u) = left;
            }
            v0 = at<uint32_t>(node + 4u);
            at<uint32_t>(v0) = v1;
            v1 = at<uint32_t>(node + 8u);
            at<uint32_t>(v1) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 8u);
            }
            else
            {
                v0 = at<uint32_t>(parent + 4u);
                const uint32_t r = at<uint32_t>(node + 8u);
                if (v0 != node)
                    at<uint32_t>(parent + 8u) = r;
                else
                    at<uint32_t>(parent + 4u) = r;
            }
        }
    }
    // the largest size: the rightmost node of the tree
    const uint32_t root = field<uint32_t>(self, 0x28);
    if (root == 0u)
    {
        field<uint32_t>(self, 0x44) = 0u;
        return;
    }
    v1 = root;
    a0 = at<uint32_t>(v1 + 8u);
    if (a0 != 0u)
    {
        do
        {
            v1 = a0;
            v0 = at<uint32_t>(v1 + 8u);
            a0 = v0;
        } while (v0 != 0u);
    }
    field<uint32_t>(self, 0x44) = at<uint32_t>(v1 + 0xcu);
}

// orig zettai 0x00100c30, mugen-1 0x00100c90, mugen-2 0x00100cb8, eigou-1 0x00100c90, eigou-2 0x00100c90; cluster 9
// Inserts a block into the size tree: low nibble of its flag word 3 and the top byte cleared, counters updated (largest
// size raised when exceeded), its header initialised (no children, size copy at +0xc), then it is hung under the node
// found by descending by size (a smaller size goes left, a larger right, an equal size by comparing the addresses).
// The original's value in v0 at return is not defined.
void Common_SizeTreeInsert(gptr<void> self, gptr<void> item)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Common_SizeTreeInsert;
    if (ctx && ctx->pc == entry)
    {
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto word = [](uint32_t value) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        const auto rd = [&](uint64_t address) { return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address))); };
        const auto wr = [](uint64_t address, uint64_t value) {
            ::ga2::store<uint32_t>(static_cast<uint32_t>(address), static_cast<uint32_t>(value));
        };
        const auto checkpoint = [&](uint32_t site, uint32_t target) {
            ctx->branch_pc = entry + site;
            ctx->in_delay_slot = false;
            ctx->pc = entry + target;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        };
        const auto finish = [&](uint32_t offset) {
            ctx->branch_pc = entry + offset;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(low(31u));
        };

        put(8u, low(5u));
        put(7u, low(4u));
        const uint64_t block = low(8u);
        const uint64_t heap = low(7u);
        wr(block + 8u, (rd(block + 8u) & 0x00fffff0u) | 3u);
        const uint64_t count = word(static_cast<uint32_t>(rd(heap + 0x48u) + 1u));
        uint64_t freeBytes = rd(heap + 0x3cu);
        uint64_t freeWithHeaders = rd(heap + 0x40u);
        wr(heap + 0x48u, count);
        const uint64_t largest = rd(heap + 0x44u);
        freeBytes = word(static_cast<uint32_t>(freeBytes + rd(block + 0xcu)));
        wr(heap + 0x3cu, freeBytes);
        freeWithHeaders = word(static_cast<uint32_t>(freeWithHeaders + rd(block + 0xcu) + 0x10u));
        wr(heap + 0x40u, freeWithHeaders);
        uint64_t size = rd(block + 0xcu);
        const uint64_t node = word(static_cast<uint32_t>(block + 0x10u));
        if (largest < size)
        {
            wr(heap + 0x44u, size);
            size = rd(block + 0xcu);
        }
        wr(node + 4u, 0u);
        wr(node + 8u, 0u);
        wr(node + 12u, size);
        put(3u, count);
        put(4u, freeBytes);
        put(5u, freeWithHeaders);
        put(6u, node);
        const uint64_t root = rd(heap + 0x28u);
        put(2u, root);
        if (root == 0u)
        {
            wr(node, 0u);
            wr(heap + 0x28u, node);
            finish(0x90u);
            return;
        }

        put(5u, rd(block + 0xcu));
        put(4u, root);
        for (;;)
        {
            const uint64_t currentSize = rd(low(4u) + 0xcu);
            put(3u, currentSize);
            const bool equal = low(5u) == currentSize;
            bool left = low(5u) < currentSize;
            if (equal)
            {
                put(2u, low(6u) < low(4u));
                checkpoint(0x100u, 0xa0u);
                left = low(2u) != 0u;
            }
            const uint32_t link = left ? 4u : 8u;
            const uint64_t cursor = low(4u);
            const uint64_t child = rd(cursor + link);
            put(2u, child);
            if (child == 0u)
            {
                wr(cursor + link, low(6u));
                wr(low(6u), cursor);
                finish(left ? 0xf4u : 0x118u);
                return;
            }
            put(4u, child);
            if (!equal)
                checkpoint(left ? 0xe8u : 0x10cu, 0xccu);
        }
    }

    const uint32_t it = item.addr;
    uint32_t v0 = at<uint32_t>(it + 8u);
    v0 = (v0 & 0xfffffff0u) | 3u;
    v0 = v0 & 0x00ffffffu;
    at<uint32_t>(it + 8u) = v0;
    uint32_t v1 = field<uint32_t>(self, 0x48);
    uint32_t a0 = field<uint32_t>(self, 0x3c);
    v1 = v1 + 1u;
    uint32_t a1 = field<uint32_t>(self, 0x40);
    field<uint32_t>(self, 0x48) = v1;
    const uint32_t a2 = field<uint32_t>(self, 0x44);
    v0 = at<uint32_t>(it + 0xcu);
    a0 = a0 + v0;
    field<uint32_t>(self, 0x3c) = a0;
    v0 = at<uint32_t>(it + 0xcu);
    v0 = v0 + 0x10u;
    a1 = a1 + v0;
    field<uint32_t>(self, 0x40) = a1;
    v0 = at<uint32_t>(it + 0xcu);
    const uint32_t node = it + 0x10u;
    if (a2 < v0)
    {
        field<uint32_t>(self, 0x44) = v0;
        v0 = at<uint32_t>(it + 0xcu);
    }
    at<uint32_t>(node + 4u) = 0u;
    at<uint32_t>(node + 8u) = 0u;
    at<uint32_t>(node + 0xcu) = v0;
    v0 = field<uint32_t>(self, 0x28);
    if (v0 == 0u)
    {
        at<uint32_t>(node) = 0u;
        field<uint32_t>(self, 0x28) = node;
        return;
    }
    const uint32_t size = at<uint32_t>(it + 0xcu);
    uint32_t cur = v0;
    for (;;)
    {
        v1 = at<uint32_t>(cur + 0xcu);
        bool goLeft;
        if (size < v1)
            goLeft = true;
        else if (v1 < size)
            goLeft = false;
        else
            goLeft = node < cur; // equal sizes: by address
        if (goLeft)
        {
            v0 = at<uint32_t>(cur + 4u);
            if (v0 == 0u)
            {
                at<uint32_t>(cur + 4u) = node;
                at<uint32_t>(node) = cur;
                return;
            }
        }
        else
        {
            v0 = at<uint32_t>(cur + 8u);
            if (v0 == 0u)
            {
                at<uint32_t>(cur + 8u) = node;
                at<uint32_t>(node) = cur;
                return;
            }
        }
        cur = v0;
    }
}

GA2_END_DISC_NS
