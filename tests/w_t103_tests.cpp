// Art-free tests of the wave t103 natives (compiled once per disc): the RA handle table lookups C03966, C03793 and C03867
// (src/game/w_t103_handle.cpp). Expected values come from models written from the dossier listings (the lazy table creation, the
// slot arrays of the handle table, the float window of C03867); callees that are native and tested elsewhere run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kObjs = 0x00814000u;
        constexpr uint32_t kSlotCount = 4u;

        // The address word against the listing's lui / addiu pair of the disc.
        void checkWordAddress()
        {
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Word_2b64c0_t103 == 0x2B0000u + 0x64C0u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Word_2b64c0_t103 == 0x2D0000u + 0x29C0u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Word_2b64c0_t103 == 0x2B0000u + 0x7FC0u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Word_2b64c0_t103 == 0x2E0000u + 0xA40u);
#else
            GA2T_CHECK(kData_Word_2b64c0_t103 == 0x2D0000u + 0x3A40u);
#endif
        }

        // A table object as the lookups read it: slot array pointers at +4 / +8 (four slots), generation array pointer at +0x14.
        // Slot k holds node(k) (k = 0 .. 3, k == 3: no node), generation of slot k is 0x10 + k.
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        void buildTable()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 4u * kSlotCount);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < kSlotCount; ++k)
            {
                W32(kSlots + 4u * k, k == 3 ? 0u : node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
        }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        // handles that resolve to slots 0 .. 3, then the failing kinds: zero, bad generation, index at the count, upper bits of the index
        struct Probe { uint32_t handle; int slot; };
        std::vector<Probe> probes()
        {
            return {{handleOf(0), 0}, {handleOf(1), 1}, {handleOf(2), 2}, {handleOf(3), 3}, {0u, -1}, {handleOf(1) ^ 0x10000u, -1},
                    {(0x14u << 16) | 4u, -1}, {0x00100000u | 5u, -1}, {handleOf(2) | 0x80000000u, -1}};
        }
        uint32_t nodeOfProbe(const Probe &p) { return p.slot < 0 ? 0u : (p.slot == 3 ? 0u : node(static_cast<uint32_t>(p.slot))); }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C03966
    int runW103HandleValue()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        checkWordAddress();
        // empty word: a 0x144c byte block of the default heap is set up by C00077 and stored; the result is the node of the handle
        for (const uint32_t handle : {0u, 0x00010001u, 0xFFFFFFFFu})
        {
            env.reseed();
            W32(kSelf + 0x24, handle);
            const uint32_t result = Game_GetRaHandleValue_C03966(gptr<void>(kSelf));
            const uint32_t block = R32(kData_Word_2b64c0_t103);
            const auto heap = t57env::heapImage57();
            const auto image = snap(block, 0x144C);
            GA2T_CHECK(block != 0u);
            env.reseed();
            const gptr<void> modelBlock = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(modelBlock);
            W32(kData_Word_2b64c0_t103, modelBlock.addr); // the word sits inside the heap image window
            GA2T_CHECK(modelBlock.addr == block);
            GA2T_CHECK(t57env::heapImage57() == heap);
            GA2T_CHECK(snap(block, 0x144C) == image);
            GA2T_CHECK(result == HandleTable_GetValue(modelBlock, handle));
        }
        // a set word (any non-zero value that is a table) is used as it is, nothing is allocated
        for (const auto &p : probes())
        {
            env.reseed();
            buildTable();
            W32(kSelf + 0x24, p.handle);
            const auto heap = t57env::heapImage57();
            const auto tableImage = snap(kTable, 0x1000);
            const uint32_t result = Game_GetRaHandleValue_C03966(gptr<void>(kSelf));
            GA2T_CHECK(result == nodeOfProbe(p));
            GA2T_CHECK(R32(kData_Word_2b64c0_t103) == kTable);
            GA2T_CHECK(t57env::heapImage57() == heap);
            GA2T_CHECK(snap(kTable, 0x1000) == tableImage);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103HandleValue);

    // ------------------------------------------------------------------------------------------------ C03793
    int runW103HandleNodeNotBusy()
    {
        const int before = counters().failures;
        t57env::Env57 env;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kPairs = 4u, kWord = 0x3Cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPairs = 6u, kWord = 0x40u;
#else
        constexpr uint32_t kPairs = 3u, kWord = 0x3Cu;
#endif
        // node(0): busy through the last pair, node(1): pointer present but the word is 0, node(2): no pointers
        for (uint32_t pair = 0; pair < kPairs; ++pair)
        {
            env.reseed();
            buildTable();
            W32(node(0) + 0x50u + 8u * pair, kObjs);
            W32(kObjs + kWord, 7u);
            W32(node(1) + 0x50u, kObjs + 0x100u);
            for (const auto &p : probes())
            {
                W32(kSelf + 0x18, p.handle);
                const uint32_t expected = p.slot == 0 ? 1u : 0u; // busy only through node(0); no node: the callee sees address 0 (all zero)
                GA2T_CHECK(Game_RaHandleNodeNotBusy_C03793(gptr<void>(kSelf)) == expected);
            }
        }
        // unresolved handle: the callee runs on address 0, whose pair words are real memory (here: busy)
        env.reseed();
        buildTable();
        W32(0x50u, kObjs);
        W32(kObjs + kWord, 1u);
        W32(kSelf + 0x18, 0u);
        GA2T_CHECK(Game_RaHandleNodeNotBusy_C03793(gptr<void>(kSelf)) == 1u);
        // empty word: the new table has no handle, so the callee again sees address 0
        env.reseed();
        W32(kSelf + 0x18, handleOf(0));
        GA2T_CHECK(Game_RaHandleNodeNotBusy_C03793(gptr<void>(kSelf)) == 0u);
        GA2T_CHECK(R32(kData_Word_2b64c0_t103) != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103HandleNodeNotBusy);

    // ------------------------------------------------------------------------------------------------ C03867
    int runW103HandleNodeNearFloat()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        struct Case { uint32_t a, b, expected; };
        // self float +0x114 = a, node float +0x54 = b: result 0 only when 1.5f < |a - b|
        const Case cases[] = {
            {0x40400000u, 0x3FC00000u, 1u}, // 3.0 - 1.5 = 1.5: not less
            {0x3FC00000u, 0x40400000u, 1u}, // -1.5
            {0x40500000u, 0x3FC00000u, 0u}, // 3.25 - 1.5 = 1.75
            {0x3FC00000u, 0x40500000u, 0u}, // -1.75
            {0x3FC00001u, 0x00000000u, 0u}, // 1.5000001 - 0
            {0xBFC00001u, 0x00000000u, 0u}, // -1.5000001
            {0xBFC00000u, 0x00000000u, 1u}, // -1.5
            {0x3F800000u, 0x3F800000u, 1u}, // equal
            {0x00000000u, 0x80000000u, 1u}, // 0 - (-0)
            {0x42C80000u, 0xC2C80000u, 0u}, // 100 - (-100)
            {0x3FBFFFFFu, 0x00000000u, 1u}, // just below 1.5
        };
        for (const Case &c : cases)
        {
            env.reseed();
            buildTable();
            std::memcpy(mem(kSelf + 0x114), &c.a, 4);
            std::memcpy(mem(node(1) + 0x54), &c.b, 4);
            W32(kSelf + 0x120, handleOf(1));
            const auto tableImage = snap(kTable, 0x1000);
            GA2T_CHECK(Game_RaHandleNodeNearFloat_C03867(gptr<void>(kSelf)) == c.expected);
            GA2T_CHECK(snap(kTable, 0x1000) == tableImage);
        }
        // no node (empty slot, unresolved handle): 1 whatever the floats are
        for (const auto &p : probes())
        {
            if (p.slot >= 0 && p.slot != 3)
                continue;
            env.reseed();
            buildTable();
            const uint32_t big = 0x42C80000u;
            std::memcpy(mem(kSelf + 0x114), &big, 4);
            W32(kSelf + 0x120, p.handle);
            GA2T_CHECK(Game_RaHandleNodeNearFloat_C03867(gptr<void>(kSelf)) == 1u);
        }
        // empty word: the new table resolves nothing: 1
        env.reseed();
        W32(kSelf + 0x120, handleOf(0));
        GA2T_CHECK(Game_RaHandleNodeNearFloat_C03867(gptr<void>(kSelf)) == 1u);
        GA2T_CHECK(R32(kData_Word_2b64c0_t103) != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103HandleNodeNearFloat);
} // namespace tests
GA2_END_DISC_NS
