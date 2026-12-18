#pragma once
// Shared state of the wave t104 tests: a live context with a heap that has room for the RA handle table, a synthetic handle table with
// sixteen slots, and the images used to compare a native with its model. Per-disc data addresses are checked against the listings'
// lui / addiu pairs in the test files.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t104.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t104env
    {
        using namespace ::t36test;
        constexpr uint32_t kR = 0x00800000u, kRSize = 0x00020000u;
        constexpr uint32_t kHT = 0x00800000u, kSlots = 0x00802000u, kGen = 0x00803000u, kMgr = 0x00804000u, kEv = 0x00805000u;
        constexpr uint32_t kSelf = 0x00806000u, kOwner = 0x00807000u, kSlotMgr = 0x00808000u, kNodeBase = 0x00810000u;
        constexpr uint32_t kPool = 0x00A00000u, kPoolSize = 0x00040000u;
        constexpr uint32_t kSlotCount = 16u;

        constexpr uint32_t node(uint32_t k) { return kNodeBase + 0x400u * k; }
        constexpr uint32_t handleOf(uint32_t slot) { return ((0x20u + slot) << 16) | slot; }
        inline void w32(uint32_t a, uint32_t v) { put32(a, v); }
        inline uint32_t r32(uint32_t a) { return get32(a); }

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCtorSizeIface = 0x4Cu, kCtorSizeEvent = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCtorSizeIface = 0x48u, kCtorSizeEvent = 0x100u;
#else
        constexpr uint32_t kCtorSizeIface = 0x48u, kCtorSizeEvent = 0xF8u;
#endif

        struct Env104
        {
            t57env::Env57 env;
            void reset()
            {
                env.reseed();
                seedHeap(kData_Heap_Default, kPool, kPoolSize);
                put32(kData_Words_RaNames_C00077, 0x00D74A8u);
                put32(kData_Words_RaNames_C00077 + 4u, 0x00D74B8u);
                put32(kData_Words_RaNames_C00077 + 8u, 0x00D74C8u);
            }
        };

        // sixteen slots: slot i holds node(i) and has the generation 0x20 + i
        inline void buildTable()
        {
            w32(kHT + 4u, kSlots);
            w32(kHT + 8u, kSlots + 4u * kSlotCount);
            w32(kHT + 0x14u, kGen);
            for (uint32_t i = 0; i < kSlotCount; ++i)
            {
                w32(kSlots + 4u * i, node(i));
                w32(kGen + 4u * i, 0x20u + i);
            }
        }
        inline void presetHandleTable() { w32(kData_Ptr_HandleTable_t104, kHT); }
        inline void presetInterfaceMgr() { w32(kData_Ptr_InterfaceMgr_t104, kMgr); }
        inline void presetEventMode() { w32(kData_Ptr_EventMode_t104, kEv); }

        // the listing's lazy construction on the model side, with the callees in the listing's order
        inline uint32_t modelHandleTable()
        {
            const ::ga2::gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            w32(kData_Ptr_HandleTable_t104, block.addr);
            return block.addr;
        }
        inline uint32_t modelInterfaceMgr()
        {
            const ::ga2::gptr<void> block = C00059(kCtorSizeIface);
            AdvMode_CIntefaceMgr_CIntefaceMgr(block);
            w32(kData_Ptr_InterfaceMgr_t104, block.addr);
            return block.addr;
        }
        inline uint32_t modelEventMode()
        {
            const ::ga2::gptr<void> block = C00059(kCtorSizeEvent);
            AdvMode_CEventMode_CEventMode(block);
            w32(kData_Ptr_EventMode_t104, block.addr);
            return block.addr;
        }

        // everything a function of the wave can touch: the low page (null objects), the world, the heap and its pool, the pointer words
        inline std::vector<uint8_t> image()
        {
            std::vector<uint8_t> out(mem(0), mem(0) + 0x1000u);
            auto add = [&](uint32_t from, uint32_t bytes) { out.insert(out.end(), mem(from), mem(from) + bytes); };
            add(kR, kRSize);
            add(kData_Heap_Default - 0x100u, 0x300u);
            add(kPool, kPoolSize + 0x40u);
            add(kData_Ptr_HandleTable_t104, 4u);
            add(kData_Ptr_InterfaceMgr_t104, 4u);
            add(kData_Ptr_EventMode_t104, 4u);
            add(kData_Ptr_StateOwner_t104, 4u);
            add(kData_Ptr_ActivateSlotMgr_t104, 4u);
            return out;
        }
        // a word of an image() vector (the low page or the world region only)
        inline void patch32(std::vector<uint8_t> &img, uint32_t addr, uint32_t value)
        {
            size_t off;
            if (addr < 0x1000u)
                off = addr;
            else
                off = 0x1000u + (addr - kR);
            std::memcpy(img.data() + off, &value, 4);
        }
        inline uint32_t word32(const std::vector<uint8_t> &img, uint32_t addr)
        {
            const size_t off = addr < 0x1000u ? addr : 0x1000u + (addr - kR);
            uint32_t v;
            std::memcpy(&v, img.data() + off, 4);
            return v;
        }
        inline void restore(const std::vector<uint8_t> &saved)
        {
            size_t at = 0;
            auto put = [&](uint32_t to, uint32_t bytes) { std::memcpy(mem(to), saved.data() + at, bytes); at += bytes; };
            put(0, 0x1000u);
            put(kR, kRSize);
            put(kData_Heap_Default - 0x100u, 0x300u);
            put(kPool, kPoolSize + 0x40u);
            put(kData_Ptr_HandleTable_t104, 4u);
            put(kData_Ptr_InterfaceMgr_t104, 4u);
            put(kData_Ptr_EventMode_t104, 4u);
            put(kData_Ptr_StateOwner_t104, 4u);
            put(kData_Ptr_ActivateSlotMgr_t104, 4u);
        }
    } // namespace t104env
} // namespace tests
GA2_END_DISC_NS
