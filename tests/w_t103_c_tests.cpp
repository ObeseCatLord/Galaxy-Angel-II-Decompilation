// Art-free tests of the wave t103 natives (compiled once per disc), third group: the event mode commands C03819 and C03822
// (src/game/w_t103_event.cpp, src/game/w_t103_event2.cpp). Expected values come from the dossier listings (return codes, the slot
// record bits of Game_StartCgOrSetBitsOfSlot, the flag bits the visibility tests read); callees that are native run for real.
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

        constexpr uint32_t kArgs = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kObjs = 0x00814000u, kEvent = 0x00830000u;
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        // the table (slots 0 .. 3 hold node(k), generation 0x10 + k), the event mode object whose table word 3 (+0x20) is node 1's handle
        void buildWorld()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 16u);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < 4; ++k)
            {
                W32(kSlots + 4u * k, node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
            W32(kData_Ptr_2d4814_t103, kEvent);
            W32(kEvent + 0x20, handleOf(1));
        }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#else
        constexpr uint32_t kEventSize = 0xF8u;
#endif
        void checkAddresses()
        {
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Ptr_2d4814_t103 == 0x2D0000u + 0x4814u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Ptr_2d4814_t103 == 0x2F0000u + 0xE68u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Ptr_2d4814_t103 == 0x2D0000u + 0x6314u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Ptr_2d4814_t103 == 0x300000u - 0x1008u);
#else
            GA2T_CHECK(kData_Ptr_2d4814_t103 == 0x2F0000u + 0x1F28u);
#endif
        }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C03819
    int runW103StartCgCommand()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        checkAddresses();
        struct Case { uint64_t flags; int64_t count; uint32_t w0, w1; };
        const int64_t counts[] = {0, 1, 2, 3, -1, 0x100000001ll, 0x100000002ll, 0x100000000ll, 0x80000001ll, static_cast<int64_t>(0xFFFFFFFF00000001ull),
                                  static_cast<int64_t>(0xFFFFFFFF00000002ull)};
        for (const uint64_t flags : {0ull, 1ull, 0x100000000ull})
            for (const int64_t count : counts)
                for (const uint32_t w0 : {0u, 3u, 7u, 8u, 0xFFFFFFFFu})
                    for (const uint32_t w1 : {0u, 5u})
                    {
                        env.reseed();
                        buildWorld();
                        W32(kArgs, w0);
                        W32(kArgs + 4, w1);
                        // node 1: slot records of 16 bytes from +0x40, word +0x10 non-negative, flag word +0xc = 5 (bit 0 set, bit 1 clear)
                        for (uint32_t i = 0; i < 8; ++i)
                        {
                            W32(node(1) + 0x40u + 16u * i + 0xC, 5u);
                            W32(node(1) + 0x40u + 16u * i + 0x10, 0u);
                            W32(node(1) + 0x40u + 16u * i + 0x18, 0u); // no object
                        }
                        const auto world = snap(0x00800000u, 0x40000u);
                        const int32_t result = Game_EventModeStartCgCommand_C03819(0x1111111111111111ull, 0x2222222222222222ull, flags, count, gptr<uint32_t>(kArgs));
                        const uint32_t low = static_cast<uint32_t>(count);
                        const bool countOk = (low == 1u || low == 2u);
                        const int32_t expected = countOk ? 0 : 4;
                        GA2T_CHECK(result == expected);
                        auto after = snap(0x00800000u, 0x40000u);
                        auto want = world;
                        if (countOk && flags == 0)
                        {
                            // flag: 1 when the whole count register is below 2 (signed), else word 1 != 0
                            const bool flag = count < 2 ? true : (w1 != 0);
                            const uint32_t idx = w0;
                            if (idx < 8u) // sign extended idx: 0xFFFFFFFF is huge
                            {
                                const uint32_t rec = node(1) + 0x40u + 16u * idx + 0xC;
                                const uint32_t v = flag ? 4u : 6u; // bit 0 cleared; bit 1 set only for the flag == 0 call
                                std::memcpy(want.data() + (rec - 0x00800000u), &v, 4);
                            }
                        }
                        GA2T_CHECK(after == want);
                        GA2T_CHECK(R32(kData_Word_2b64c0_t103) == kTable && R32(kData_Ptr_2d4814_t103) == kEvent);
                    }
        // both singletons missing: created in the listing's order (table block, then event mode object), the handle of a fresh
        // event mode object (table word 3 = 0) resolves to no node, so the slot record is the one at address 0x40 + 16 * idx
        for (const uint32_t w0 : {0u, 2u})
            for (const int64_t count : {1ll, 2ll})
            {
                env.reseed();
                W32(kArgs, w0);
                W32(kArgs + 4, 0u);
                const int32_t result = Game_EventModeStartCgCommand_C03819(0, 0, 0, count, gptr<uint32_t>(kArgs));
                GA2T_CHECK(result == 0);
                const uint32_t table = R32(kData_Word_2b64c0_t103), event = R32(kData_Ptr_2d4814_t103);
                const auto heap = t57env::heapImage57();
                const auto tableImage = snap(table, 0x144C);
                const auto eventImage = snap(event, kEventSize);
                const uint32_t recWord = R32(0x40u + 16u * w0 + 0xC);
                env.reseed();
                const gptr<void> modelTable = C00059(0x144Cu);
                Common_InitRaHandleTables_C00077(modelTable);
                W32(kData_Word_2b64c0_t103, modelTable.addr); // the word sits inside the heap image window
                const gptr<void> modelEvent = C00059(kEventSize);
                AdvMode_CEventMode_CEventMode(modelEvent);
                GA2T_CHECK(modelTable.addr == table && modelEvent.addr == event);
                GA2T_CHECK(t57env::heapImage57() == heap);
                GA2T_CHECK(snap(table, 0x144C) == tableImage);
                GA2T_CHECK(snap(event, kEventSize) == eventImage);
                // the slot record at 0x40 + 16 * idx (address 0 as the node): bit 0 of +0xc cleared, bit 1 set (flag 1 for a count of 1,
                // word 1 == 0 gives flag 0 for a count of 2)
                GA2T_CHECK(recWord == (count == 1 ? 0u : 2u));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103StartCgCommand);

    // ------------------------------------------------------------------------------------------------ C03822
    int runW103SlotCheckCommand()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        // slot objects: kind at +8, flag word at +0x10 (bit 29 visible, bit 8 the kind 4 test)
        struct Obj { uint32_t kind, flagsWord; };
        const Obj objs[] = {{0, 0}, {0, 0x20000000u}, {0, 0x20000100u}, {4, 0x20000100u}, {4, 0x20000000u}, {4, 0x100u}, {4, 0x00000000u}, {3, 0x20000100u}};
        const int64_t checkCounts[] = {1, 0, 2, -1, 0x100000001ll, static_cast<int64_t>(0xFFFFFFFF00000001ull)};
        for (const int64_t count : checkCounts)
            for (const uint32_t idx : {0u, 5u, 7u, 8u, 0xFFFFFFFFu})
                for (uint32_t o = 0; o <= 8; ++o)
                    for (const bool negative : {false, true})
                    {
                        env.reseed();
                        buildWorld();
                        W32(kArgs, idx);
                        const uint32_t obj = kObjs;
                        if (o < 8)
                        {
                            W32(obj + 8, objs[o].kind);
                            W32(obj + 0x10, objs[o].flagsWord);
                        }
                        for (uint32_t i = 0; i < 8; ++i)
                        {
                            W32(node(1) + 0x40u + 16u * i + 0x10, negative ? 0x80000000u : 0u);
                            W32(node(1) + 0x40u + 16u * i + 0x18, o < 8 ? obj : 0u);
                        }
                        const auto world = snap(0x00800000u, 0x40000u);
                        const int32_t result = Game_EventModeSlotCheckCommand_C03822(0x1111ull, 0x2222ull, 0x3333ull, count, gptr<uint32_t>(kArgs));
                        int32_t expected = 4;
                        if (count == 1)
                        {
                            expected = 0;
                            const bool slotOk = idx < 8u && !negative && o < 8;
                            // visible (bit 29) and the object has kind 4 with bit 8
                            if (slotOk && (objs[o].flagsWord & 0x20000000u) != 0 && objs[o].kind == 4 && (objs[o].flagsWord & 0x100u) != 0)
                                expected = 1;
                        }
                        GA2T_CHECK(result == expected);
                        GA2T_CHECK(snap(0x00800000u, 0x40000u) == world); // nothing is written
                    }
        // both singletons missing: created, the fresh event mode object's handle word resolves to no node: the answer is 0
        env.reseed();
        W32(kArgs, 0u);
        const int32_t result = Game_EventModeSlotCheckCommand_C03822(0, 0, 0, 1, gptr<uint32_t>(kArgs));
        GA2T_CHECK(result == 0);
        const uint32_t table = R32(kData_Word_2b64c0_t103), event = R32(kData_Ptr_2d4814_t103);
        const auto heap = t57env::heapImage57();
        const auto tableImage = snap(table, 0x144C);
        const auto eventImage = snap(event, kEventSize);
        env.reseed();
        const gptr<void> modelTable = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(modelTable);
        W32(kData_Word_2b64c0_t103, modelTable.addr); // the word sits inside the heap image window
        const gptr<void> modelEvent = C00059(kEventSize);
        AdvMode_CEventMode_CEventMode(modelEvent);
        GA2T_CHECK(modelTable.addr == table && modelEvent.addr == event);
        GA2T_CHECK(t57env::heapImage57() == heap);
        GA2T_CHECK(snap(table, 0x144C) == tableImage);
        GA2T_CHECK(snap(event, kEventSize) == eventImage);
        // a count other than 1 touches nothing (no singleton is created)
        env.reseed();
        GA2T_CHECK(Game_EventModeSlotCheckCommand_C03822(0, 0, 0, 2, gptr<uint32_t>(kArgs)) == 4);
        GA2T_CHECK(R32(kData_Word_2b64c0_t103) == 0u && R32(kData_Ptr_2d4814_t103) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103SlotCheckCommand);
} // namespace tests
GA2_END_DISC_NS
