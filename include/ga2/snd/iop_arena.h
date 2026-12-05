#pragma once
// The driver's memory: IOP RAM as SCREAM sees it (task A2).
//
// SCREAM keeps its structures in IOP memory and links them with 32-bit addresses (scream_types.h: IopPtr<T>, layouts are the
// module's). The host keeps all of it in one arena addressed by the same 32-bit values, so that bank images are loaded into it as the
// original loads them into IOP RAM and the translated fix-up code (adding a base to FirstSound, FirstGrain, tone references) runs
// unchanged. The arena has an address base that is not 0, so that 0 stays "null" and a bank pointer handed to the EE is non-zero.
//
// Access is by value (load/store go through memcpy): the structures are plain 32-bit-pointer layouts at 4-byte alignment, and
// strict aliasing on the arena's byte storage would otherwise be an issue for every user of this header.
//
// Allocation stands in for sysmem's AllocSysMemory/FreeSysMemory (snd_IOPMemAlloc, snd_IOPMemFree): first fit at the lowest
// address, 64-byte granularity (sysmem's block unit), memory zero-filled when handed out (the IOP does not clear it; zero makes
// stale-memory reads deterministic: DIVERGENCES DV-101). The arena is not the 2 MiB of the IOP: banks load whether or not the real
// machine had room (scream-design.md section 5).
#include "ga2/snd/scream_types.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <stdexcept>
#include <vector>

namespace ga2::snd::scream
{
    class IopArena
    {
    public:
        static constexpr uint32_t kDefaultBase = 0x00100000u;
        static constexpr uint32_t kDefaultSize = 16u << 20u;
        static constexpr uint32_t kUnit = 64;

        explicit IopArena(uint32_t base = kDefaultBase, uint32_t size = kDefaultSize);

        uint32_t base() const { return m_base; }
        uint32_t size() const { return uint32_t(m_bytes.size()); }
        bool contains(uint32_t address, uint32_t bytes) const
        {
            return address >= m_base && uint64_t(address) - m_base + bytes <= m_bytes.size();
        }
        // Host pointer to [address, address + bytes); throws std::out_of_range outside the arena.
        uint8_t *bytes(uint32_t address, uint32_t count)
        {
            check(address, count);
            return m_bytes.data() + (address - m_base);
        }
        const uint8_t *bytes(uint32_t address, uint32_t count) const
        {
            check(address, count);
            return m_bytes.data() + (address - m_base);
        }

        template <class T>
        T load(uint32_t address) const
        {
            T value;
            std::memcpy(&value, bytes(address, sizeof(T)), sizeof(T));
            return value;
        }
        template <class T>
        T load(IopPtr<T> pointer) const
        {
            return load<T>(pointer.addr);
        }
        template <class T>
        void store(uint32_t address, const T &value)
        {
            std::memcpy(bytes(address, sizeof(T)), &value, sizeof(T));
        }
        template <class T>
        void store(IopPtr<T> pointer, const T &value)
        {
            store<T>(pointer.addr, value);
        }
        uint32_t read32(uint32_t address) const { return load<uint32_t>(address); }
        void write32(uint32_t address, uint32_t value) { store<uint32_t>(address, value); }

        // 0 on failure. `size` is rounded up to the unit; a zero size fails (sysmem refuses it too).
        uint32_t allocate(uint32_t size);
        // false when `address` is not the start of a live allocation (sysmem's FreeSysMemory fails the same way).
        bool free(uint32_t address);
        // Largest block allocate() could hand out now (QueryMaxFreeMemSize).
        uint32_t largestFree() const;
        uint32_t bytesInUse() const { return m_inUse; }
        // Size of the live allocation starting at `address`, 0 if none.
        uint32_t allocationSize(uint32_t address) const;

    private:
        void check(uint32_t address, uint32_t count) const
        {
            if (!contains(address, count)) throw std::out_of_range("IOP arena access outside the arena");
        }
        uint32_t m_base;
        std::vector<uint8_t> m_bytes;
        std::map<uint32_t, uint32_t> m_free;   // address -> size, coalesced
        std::map<uint32_t, uint32_t> m_used;
        uint32_t m_inUse = 0;
    };
}
