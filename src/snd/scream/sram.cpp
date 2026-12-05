// sram.c of SCREAM: the sound-RAM allocator. Translated from SCREAM_D (-O0); release counterparts noted per function.
//
// 129 nodes (24 bytes, sSRAMNode_tag) of free ranges, kept in a binary tree ordered by size (`smaller` / `bigger`, parent in `root`);
// the nodes live in the arena at the module's layout so the translation keeps the original's pointer manipulations. Sizes are
// rounded up to 64 bytes. Every function below is a statement-for-statement translation; quirks of the original (a merge pass that
// scans the nodes in index order once, error paths that fall through) are kept.
#include "ga2/snd/scream_driver.h"

#include <algorithm>
#include <cstddef>

namespace ga2::snd::scream
{
    namespace
    {
        constexpr uint32_t kNodes = 129;
        // field offsets of sSRAMNode_tag
        constexpr uint32_t kLoc = 0, kSize = 4, kInUse = 8, kRoot = 12, kSmaller = 16, kBigger = 20;
        static_assert(offsetof(sSRAMNode_tag, loc) == kLoc && offsetof(sSRAMNode_tag, size) == kSize &&
                      offsetof(sSRAMNode_tag, in_use) == kInUse && offsetof(sSRAMNode_tag, root) == kRoot &&
                      offsetof(sSRAMNode_tag, smaller) == kSmaller && offsetof(sSRAMNode_tag, bigger) == kBigger);
        static_assert(sizeof(sSRAMNode_tag) == 24);
    }

    // snd_SRAMInitMalloc [SCREAM_D 0x15504, release 0xb5fc]
    void Driver::sramInitMalloc()
    {
        if (m_sramStorage == 0)
        {
            m_sramStorage = m_arena.allocate(kNodes * uint32_t(sizeof(sSRAMNode_tag)));
            if (m_sramStorage == 0) throw std::runtime_error("SCREAM: no memory for the sound-RAM node table");
        }
        m_sramFreeListHead = {0};
        for (uint32_t i = 0; i < kNodes; ++i) m_arena.write32(sramNodeAddress(i) + kInUse, 0);
        sramFree(0x5010u, 0x1fafefu);
    }

    // snd_SRAMSearch [0x16a04, release 0xbcf0]: the smallest-size candidate on the `bigger` chain of `root` that fits.
    uint32_t Driver::sramSearch(uint32_t root, uint32_t size)
    {
        if (root == 0) return 0;
        if (m_arena.read32(root + kSize) >= size) return root;
        return sramSearch(m_arena.read32(root + kBigger), size);
    }

    // snd_SRAMMalloc [0x155a8, release 0xb64c]
    uint32_t Driver::sramMalloc(uint32_t size)
    {
        if (size == 0) return 0;
        if ((size & 0x3fu) != 0) size = size + 64u - (size & 0x3fu);
        uint32_t candidate = sramSearch(m_sramFreeListHead.addr, size);
        if (candidate == 0)
        {
            showError(32, size);
            return 0;
        }
        for (;;)
        {
            const uint32_t p = sramSearch(m_arena.read32(candidate + kSmaller), size);
            if (p == 0) break;
            candidate = p;
        }
        const uint32_t retLoc = m_arena.read32(candidate + kLoc);
        sramRemoveNode(candidate);
        m_arena.write32(candidate + kSize, m_arena.read32(candidate + kSize) - size);
        if (m_arena.read32(candidate + kSize) != 0)
        {
            m_arena.write32(candidate + kLoc, m_arena.read32(candidate + kLoc) + size);
            sramAddNode(candidate);
        }
        return retLoc;
    }

    // snd_SRAMRemoveNode [0x16710, release 0xbba4]
    void Driver::sramRemoveNode(uint32_t node)
    {
        if (node == 0) return;
        if (node == m_sramFreeListHead.addr)
            m_sramFreeListHead = {m_arena.read32(node + kBigger)};
        else
        {
            const uint32_t parent = m_arena.read32(node + kRoot);
            if (m_arena.read32(parent + kSmaller) == node)
                m_arena.write32(parent + kSmaller, m_arena.read32(node + kBigger));
            else
                m_arena.write32(parent + kBigger, m_arena.read32(node + kBigger));
        }
        if (m_arena.read32(node + kBigger) != 0)
            m_arena.write32(m_arena.read32(node + kBigger) + kRoot, m_arena.read32(node + kRoot));
        sramAddNode(m_arena.read32(node + kSmaller));
        m_arena.write32(node + kInUse, 0);
        m_arena.write32(node + kSmaller, 0);
        m_arena.write32(node + kBigger, 0);
        --m_sramFreeNodesInUse;
    }

    // snd_SRAMAddNode [0x1687c, release 0xbc5c]
    void Driver::sramAddNode(uint32_t node)
    {
        if (node == 0) return;
        m_arena.write32(node + kInUse, 1);
        ++m_sramFreeNodesInUse;
        uint32_t work = m_sramFreeListHead.addr;
        if (work == 0)
        {
            m_sramFreeListHead = {node};
            m_arena.write32(node + kRoot, 0);
            return;
        }
        for (;;)
        {
            if (m_arena.read32(node + kSize) < m_arena.read32(work + kSize))
            {
                const uint32_t next = m_arena.read32(work + kSmaller);
                if (next == 0)
                {
                    m_arena.write32(work + kSmaller, node);
                    m_arena.write32(node + kRoot, work);
                    return;
                }
                work = next;
            }
            else
            {
                const uint32_t next = m_arena.read32(work + kBigger);
                if (next == 0)
                {
                    m_arena.write32(work + kBigger, node);
                    m_arena.write32(node + kRoot, work);
                    return;
                }
                work = next;
            }
        }
    }

    // snd_SRAMFree [0x15af0, release 0xb844]: merges with free neighbours found by one pass over the node table, then takes the
    // first unused node for the result (error 33 when the table is full).
    void Driver::sramFree(uint32_t loc, uint32_t size)
    {
        uint32_t freeNode = kNodes;
        if (size == 0)
        {
            showError(93, loc);
            return;
        }
        if ((size & 0x3fu) != 0) size = size + 64u - (size & 0x3fu);
        for (uint32_t i = 0; i < kNodes; ++i)
        {
            const uint32_t n = sramNodeAddress(i);
            if (m_arena.read32(n + kInUse) != 0)
            {
                if (m_arena.read32(n + kLoc) + m_arena.read32(n + kSize) == loc)
                {
                    sramRemoveNode(n);
                    size += m_arena.read32(n + kSize);
                    loc = m_arena.read32(n + kLoc);
                    if (i < freeNode) freeNode = i;
                }
                else if (m_arena.read32(n + kLoc) == loc + size)
                {
                    sramRemoveNode(n);
                    size += m_arena.read32(n + kSize);
                    if (i < freeNode) freeNode = i;
                }
            }
            else if (i < freeNode)
                freeNode = i;
        }
        if (freeNode < kNodes)
        {
            const uint32_t n = sramNodeAddress(freeNode);
            m_arena.write32(n + kSize, size);
            m_arena.write32(n + kLoc, loc);
            m_arena.write32(n + kRoot, 0);
            m_arena.write32(n + kSmaller, 0);
            m_arena.write32(n + kBigger, 0);
            sramAddNode(n);
        }
        else
            showError(33);
    }

    // snd_SRAMMarkUsed [0x15f70, release 0xb9b4]
    uint32_t Driver::sramMarkUsed(uint32_t loc, uint32_t size)
    {
        int32_t nnSize = 0;
        uint32_t nnLoc = 0;
        uint32_t freeNode = kNodes;
        if ((size & 0x3fu) != 0) size = size + 64u - (size & 0x3fu);
        for (uint32_t i = 0; i < kNodes; ++i)
        {
            const uint32_t n = sramNodeAddress(i);
            if (m_arena.read32(n + kInUse) == 0)
            {
                if (i < freeNode) freeNode = i;
                continue;
            }
            const uint32_t nLoc = m_arena.read32(n + kLoc);
            if (loc < nLoc) continue;
            if (!(loc < nLoc + m_arena.read32(n + kSize))) continue;
            // `loc` lies inside this free range
            sramRemoveNode(n);
            if (loc == m_arena.read32(n + kLoc))
            {
                // the range starts at loc: cut the front
                m_arena.write32(n + kLoc, loc + size);
                m_arena.write32(n + kSize, m_arena.read32(n + kSize) - size);
                if (m_arena.read32(n + kSize) != 0) sramAddNode(n);
                return loc;
            }
            if (loc + size == m_arena.read32(n + kLoc) + m_arena.read32(n + kSize))
            {
                // the range ends where the mark ends: cut the back
                m_arena.write32(n + kSize, m_arena.read32(n + kSize) - size);
                if (m_arena.read32(n + kSize) != 0) sramAddNode(n);
                return loc;
            }
            // the mark is in the middle: keep the front in this node, the rest becomes a new node after the loop
            nnSize = int32_t(m_arena.read32(n + kSize));
            m_arena.write32(n + kSize, loc - m_arena.read32(n + kLoc));
            sramAddNode(n);
            nnSize -= int32_t(m_arena.read32(n + kSize));
            nnSize -= int32_t(size);
            nnLoc = loc + size;
        }
        if (nnSize == 0 || freeNode >= kNodes)
        {
            showError(35);
            return 0;
        }
        if (nnSize < 0)
            showError(34);
        else
        {
            const uint32_t n = sramNodeAddress(freeNode);
            m_arena.write32(n + kSize, uint32_t(nnSize));
            m_arena.write32(n + kLoc, nnLoc);
            m_arena.write32(n + kRoot, 0);
            m_arena.write32(n + kSmaller, 0);
            m_arena.write32(n + kBigger, 0);
            sramAddNode(n);
        }
        return loc;
    }

    std::vector<std::pair<uint32_t, uint32_t>> Driver::sramFreeRanges() const
    {
        std::vector<std::pair<uint32_t, uint32_t>> out;
        if (m_sramStorage == 0) return out;
        for (uint32_t i = 0; i < kNodes; ++i)
        {
            const uint32_t n = sramNodeAddress(i);
            if (m_arena.read32(n + kInUse) != 0) out.emplace_back(m_arena.read32(n + kLoc), m_arena.read32(n + kSize));
        }
        std::sort(out.begin(), out.end());
        return out;
    }
}
