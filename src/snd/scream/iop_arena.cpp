#include "ga2/snd/iop_arena.h"

#include <algorithm>

namespace ga2::snd::scream
{
    IopArena::IopArena(uint32_t base, uint32_t size) : m_base(base), m_bytes(size, 0)
    {
        if (base == 0 || (base % kUnit) != 0 || size == 0 || (size % kUnit) != 0 || uint64_t(base) + size > 0xffffffffull)
            throw std::invalid_argument("IopArena: base and size must be non-zero multiples of 64 inside 32 bits");
        m_free[base] = size;
    }

    uint32_t IopArena::allocate(uint32_t size)
    {
        if (size == 0 || size > 0xffffffffu - kUnit) return 0;
        const uint32_t need = (size + kUnit - 1u) & ~(kUnit - 1u);
        for (auto it = m_free.begin(); it != m_free.end(); ++it)
        {
            if (it->second < need) continue;
            const uint32_t address = it->first, left = it->second - need;
            m_free.erase(it);
            if (left) m_free[address + need] = left;
            m_used[address] = need;
            m_inUse += need;
            std::memset(m_bytes.data() + (address - m_base), 0, need);
            return address;
        }
        return 0;
    }

    bool IopArena::free(uint32_t address)
    {
        const auto it = m_used.find(address);
        if (it == m_used.end()) return false;
        uint32_t size = it->second;
        m_used.erase(it);
        m_inUse -= size;
        auto next = m_free.lower_bound(address);
        if (next != m_free.begin())
        {
            auto prev = std::prev(next);
            if (prev->first + prev->second == address)
            {
                address = prev->first;
                size += prev->second;
                m_free.erase(prev);
            }
        }
        if (next != m_free.end() && address + size == next->first)
        {
            size += next->second;
            m_free.erase(next);
        }
        m_free[address] = size;
        return true;
    }

    uint32_t IopArena::largestFree() const
    {
        uint32_t best = 0;
        for (const auto &[address, size] : m_free) best = std::max(best, size);
        return best;
    }

    uint32_t IopArena::allocationSize(uint32_t address) const
    {
        const auto it = m_used.find(address);
        return it == m_used.end() ? 0u : it->second;
    }
}
