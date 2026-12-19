// t118 part C: C03817, the lazy creation of the RA handle table and the event mode object followed by the slot release.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "w_t115_support.h"
#include "w_t57_env.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kTab = 0x00830000u, kSlots = 0x00831000u, kGens = 0x00832000u, kNodes = 0x00833000u, kEm = 0x00836000u,
                           kQ = 0x00837000u, kQT = 0x00838000u;
        constexpr uint32_t kSlotCount = 4u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#else
        constexpr uint32_t kEventSize = 0xf8u;
#endif
        uint32_t nodeOf(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t k) { return ((0x10u + k) << 16) | k; }
        uint32_t objectOf(uint32_t k) { return kQ + 0x400u * k; }
        int16_t adjustOf(uint32_t k) { return static_cast<int16_t>(k == 1u ? -0x30 : 0x20 + 8 * static_cast<int>(k)); }

        void checkAddresses()
        {
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Word_2b64c0_t118 == 0x2B0000u + 0x64C0u && kData_Word_2d4814_t118 == 0x2D0000u + 0x4814u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Word_2b64c0_t118 == 0x2D0000u + 0x29C0u && kData_Word_2d4814_t118 == 0x2F0000u + 0xE68u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Word_2b64c0_t118 == 0x2B0000u + 0x7FC0u && kData_Word_2d4814_t118 == 0x2D0000u + 0x6314u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Word_2b64c0_t118 == 0x2E0000u + 0xA40u && kData_Word_2d4814_t118 == 0x300000u - 0x1008u);
#else
            GA2T_CHECK(kData_Word_2b64c0_t118 == 0x2D0000u + 0x3A40u && kData_Word_2d4814_t118 == 0x2F0000u + 0x1F28u);
#endif
        }

        // The handle table object (slot arrays at +4/+8, generations at +0x14), nodes k = 0..2 (k == 3: empty slot).
        void buildTable(bool withObjects)
        {
            put32(kTab + 4u, kSlots);
            put32(kTab + 8u, kSlots + 4u * kSlotCount);
            put32(kTab + 0x14u, kGens);
            for (uint32_t k = 0; k < kSlotCount; ++k)
            {
                put32(kSlots + 4u * k, k == 3u ? 0u : nodeOf(k));
                put32(kGens + 4u * k, 0x10u + k);
                if (withObjects && k < 3u)
                {
                    put32(nodeOf(k) + 0x4cu, objectOf(k));
                    put32(objectOf(k) + 0x18u, kQT + 0x100u * k);
                    put16(kQT + 0x100u * k + 0x18u, static_cast<uint16_t>(adjustOf(k)));
                    put32(kQT + 0x100u * k + 0x1cu, stubAddress(0));
                }
            }
        }

        struct Image
        {
            std::vector<uint8_t> heap, table, event, blockA, blockB;
            uint32_t g1 = 0, g2 = 0;
            bool operator==(const Image &o) const
            {
                return heap == o.heap && table == o.table && event == o.event && blockA == o.blockA && blockB == o.blockB && g1 == o.g1 && g2 == o.g2;
            }
        };
        std::vector<uint8_t> snapOf(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        Image capture()
        {
            Image i;
            i.heap = t57env::heapImage57();
            i.table = snapOf(kTab, 0x40);
            i.event = snapOf(kEm, 0x200);
            i.g1 = get32(kData_Word_2b64c0_t118);
            i.g2 = get32(kData_Word_2d4814_t118);
            if (i.g1 != 0u && i.g1 != kTab)
                i.blockA = snapOf(i.g1, 0x144cu);
            if (i.g2 != 0u && i.g2 != kEm)
                i.blockB = snapOf(i.g2, kEventSize);
            return i;
        }
        // The listing as a model: the same natives in the order of the listing, sizes from the listing.
        void model()
        {
            ::ga2::GuestFrame frame(0x20u);
            uint32_t table = get32(kData_Word_2b64c0_t118);
            if (table == 0u)
            {
                const gptr<void> block = C00059(0x144cu);
                Common_InitRaHandleTables_C00077(block);
                table = block.addr;
                put32(kData_Word_2b64c0_t118, table);
            }
            uint32_t event = get32(kData_Word_2d4814_t118);
            if (event == 0u)
            {
                const gptr<void> block = C00059(kEventSize);
                AdvMode_CEventMode_CEventMode(block);
                event = block.addr;
                put32(kData_Word_2d4814_t118, event);
            }
            const uint32_t node = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 2u));
            Game_ReleaseFinishedSlots16_C03489(gptr<void>(node));
        }
        void seed(Env &env, bool presetTable, bool presetEvent, bool withObjects, uint32_t handle)
        {
            env.prepare();
            seedHeap(kData_Heap_Default, t57env::kBlock57, t57env::kBlockSize57);
            if (presetTable)
            {
                buildTable(withObjects);
                put32(kData_Word_2b64c0_t118, kTab);
            }
            if (presetEvent)
            {
                put32(kEm + 0x1cu, handle);
                put32(kData_Word_2d4814_t118, kEm);
            }
        }
    }

    int runW118ReleaseEventModeSlots()
    {
        const int before = counters().failures;
        // lazy creation in every combination, against the listing's order of calls
        for (bool guest : {true, false})
            for (int mask = 0; mask < 4; ++mask)
                for (uint32_t handle : {0u, handleOf(0), handleOf(3), 0xffffffffu})
                {
                    Image native, expected;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        checkAddresses();
                        seed(env, (mask & 1) != 0, (mask & 2) != 0, false, handle);
                        const uint64_t got = invoke<&Game_ReleaseEventModeSlots_C03817>(env, guest, kAddr_Game_ReleaseEventModeSlots_C03817);
                        GA2T_CHECK(got == 0u);
                        GA2T_CHECK(env.preserved());
                        if (guest)
                            GA2T_CHECK(env.ctx.pc == kReturn);
                        native = capture();
                        // the words are set, and the blocks are the heap's first two allocations
                        GA2T_CHECK(native.g1 != 0u && native.g2 != 0u);
                        if ((mask & 1) == 0)
                            GA2T_CHECK(native.g1 != kTab);
                        if ((mask & 2) == 0)
                            GA2T_CHECK(native.g2 != kEm);
                        GA2T_CHECK(stubs().seen.empty());
                    }
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        seed(env, (mask & 1) != 0, (mask & 2) != 0, false, handle);
                        model();
                        expected = capture();
                    }
                    GA2T_CHECK(native == expected);
                }
        // both objects present: the node the handle word names is the one whose slots are swept (stub 0 is the slot's query)
        for (bool guest : {true, false})
            for (uint32_t k = 0; k < 5u; ++k)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                const uint32_t handle = k < 4u ? handleOf(k) : handleOf(1) ^ 0x10000u; // 3: slot without a node; 4: wrong generation
                seed(env, true, true, true, handle);
                stubs().results[0] = {0x100000000ull}; // nonzero as a whole register: the object stays
                const Image before0 = capture();
                (void)invoke<&Game_ReleaseEventModeSlots_C03817>(env, guest, kAddr_Game_ReleaseEventModeSlots_C03817);
                const auto &seen = stubs().seen;
                const bool hit = k < 3u;
                GA2T_CHECK(seen.size() == (hit ? 1u : 0u));
                if (hit && seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(objectOf(k) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(k)))));
                    GA2T_CHECK(seen[0].sp == kStack - 0x20u - 0x20u - kCalloutGap);
                }
                GA2T_CHECK(capture() == before0);
                GA2T_CHECK(get32(kData_Word_2b64c0_t118) == kTab && get32(kData_Word_2d4814_t118) == kEm);
                // frame 0x20: s0, s1, s2, ra
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) && get64(kStack - 0x10u) == pattern(18u) &&
                           get64(kStack - 0x08u) == kReturn);
                GA2T_CHECK(env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118ReleaseEventModeSlots);

    // C03816: mode (a3), the index and the integer at t0, then the release of the slot of the node with f12 = f20.
    int runW118ReleaseEventModeSlot()
    {
        const int before = counters().failures;
        constexpr uint32_t kData = 0x00839000u, kSlotObject = 0x0083a000u, kSlotTable = 0x0083b000u;
        struct Mode
        {
            uint64_t value;
            int kind; // 0: result 4, 1: f20 = 0.0, 2: f20 = int / 1000.0
        };
        const Mode modes[] = {{0, 0}, {1, 1}, {2, 2}, {3, 0}, {4, 0}, {0xffffffffull, 0}, {0x100000000ull, 0}, {0x100000001ull, 2},
                              {0x100000002ull, 2}, {0xffffffff00000001ull, 1}, {0xffffffff00000002ull, 1}, {0x8000000000000001ull, 1},
                              {0x7fffffff00000001ull, 2}, {0xfffffffe, 0}};
        struct Value
        {
            int32_t word;
            uint32_t bits;
        };
        const Value values[] = {{2500, 0x40200000u}, {-1500, 0xbfc00000u}, {0x7fffffff, 0x4a03126fu}, {1, 0x3a83126fu}, {0, 0u},
                                {static_cast<int32_t>(0x80000000u), 0xca03126fu}, {123456789, 0x47f12065u}};
        for (bool guest : {true, false})
            for (const Mode &m : modes)
                for (const Value &v : values)
                    for (uint32_t index : {0u, 3u, 15u})
                        for (int released = 0; released < 2; ++released)
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            seed(env, true, true, false, handleOf(0));
                            put32(kData, index);
                            put32(kData + 4u, static_cast<uint32_t>(v.word));
                            put32(nodeOf(0) + 0x4cu + 4u * index, kSlotObject);
                            put32(kSlotObject + 0x18u, kSlotTable);
                            put16(kSlotTable + 0x18u, 0x24u);
                            put32(kSlotTable + 0x1cu, stubAddress(0));
                            put16(kSlotTable + 0x08u, static_cast<uint16_t>(-0x14));
                            put32(kSlotTable + 0x0cu, stubAddress(1));
                            stubs().results[0] = {released ? 0ull : 0x100000000ull}; // 0 releases the object
                            const uint64_t got = invoke<&Game_ReleaseEventModeSlot_C03816>(env, guest, kAddr_Game_ReleaseEventModeSlot_C03816,
                                                                                         uint64_t{0x1111111100000000ull}, uint64_t{0x2222222200000000ull},
                                                                                         uint64_t{0x3333333300000000ull}, m.value, gptr<void>(kData));
                            const auto &seen = stubs().seen;
                            // frame 0x30: s0..s3 at 0..0x18, ra at 0x20, f20 at 0x28 (stored before the mode test)
                            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u) && get64(kStack - 0x28u) == pattern(17u) && get64(kStack - 0x20u) == pattern(18u) &&
                                       get64(kStack - 0x18u) == pattern(19u) && get64(kStack - 0x10u) == kReturn);
                            GA2T_CHECK(get32(kStack - 0x08u) == 0x3f000000u + 20u);
                            GA2T_CHECK(env.preserved());
                            if (guest)
                                GA2T_CHECK(env.ctx.pc == kReturn);
                            if (m.kind == 0)
                            {
                                GA2T_CHECK(got == 4u);
                                GA2T_CHECK(seen.empty());
                                continue;
                            }
                            GA2T_CHECK(got == 0u);
                            const uint32_t expectBits = m.kind == 1 ? 0u : v.bits;
                            GA2T_CHECK(seen.size() == (released ? 2u : 1u));
                            if (!seen.empty())
                            {
                                GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kSlotObject + 0x24u));
                                GA2T_CHECK(seen[0].f12 == expectBits && seen[0].f20 == expectBits);
                                GA2T_CHECK(seen[0].sp == kStack - 0x30u - 0x10u - kCalloutGap);
                            }
                            if (released && seen.size() == 2u)
                                GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == sx(kSlotObject - 0x14u) && seen[1].a1 == 3u);
                            GA2T_CHECK(get32(nodeOf(0) + 0x4cu + 4u * index) == (released ? 0u : kSlotObject));
                            GA2T_CHECK(get32(kData_Word_2b64c0_t118) == kTab && get32(kData_Word_2d4814_t118) == kEm);
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118ReleaseEventModeSlot);

    // C03769 (mugen-1, eigou-1, eigou-2): kind selects the (on, on) pair of the two forwarding calls on the node of event mode word 1.
    int runW118ForwardEventModeBits()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0; // the function has no code on these discs
#else
        const int before = counters().failures;
        constexpr uint32_t kData = 0x00839000u, kEntry0 = 0x0083c000u, kEntry1 = 0x0083c100u, kChild0 = 0x0083d000u, kChild1 = 0x0083d400u;
        struct Mode
        {
            uint64_t value;
            bool runs, fast0; // fast0: the whole register is below 3 (fast stays 0)
        };
        const Mode modes[] = {{2, true, true}, {3, true, false}, {0x100000002ull, true, false}, {0xffffffff00000002ull, true, true},
                              {0x100000003ull, true, false}, {0, false, false}, {1, false, false}, {4, false, false}, {0xffffffffull, false, false},
                              {0x100000000ull, false, false}};
        struct Key
        {
            uint32_t word;     // the key word at data
            uint32_t entryKey; // the word +8 of the entry that must match (masked key, or the negative word)
        };
        const Key keys[] = {{0x12345u, 0x2345u}, {0xfffffff0u, 0xfffffff0u}, {0x7fffffffu, 0xffffu}, {0u, 0u}, {0x80000000u, 0x80000000u}};
        for (bool guest : {true, false})
            for (const Mode &m : modes)
                for (const Key &k : keys)
                    for (uint32_t kind : {0u, 1u, 2u, 3u})
                        for (uint32_t flag : {0u, 7u})
                            for (uint32_t childWord : {0x00u, 0x12u})
                            {
                                Image native, expected;
                                for (int pass = 0; pass < 2; ++pass)
                                {
                                    Env env;
                                    GA2T_CHECK(env.ok);
                                    if (!env.ok)
                                        return counters().failures - before;
                                    seed(env, true, true, false, handleOf(0));
                                    put32(kEm + 0x18u, handleOf(0)); // word idx 1
                                    put32(kData, k.word);
                                    put32(kData + 4u, kind);
                                    put32(kData + 8u, flag);
                                    put32(nodeOf(0) + 0x50u, kEntry1);       // a non matching entry first
                                    put32(kEntry1 + 8u, k.entryKey ^ 0x100u);
                                    put32(kEntry1 + 0x10u, kChild1);
                                    put32(nodeOf(0) + 0x58u, kEntry0);
                                    put32(kEntry0 + 8u, k.entryKey);
                                    put32(kEntry0 + 0x10u, kChild0);
                                    for (uint32_t i = 0; i < 0x100u; i += 4u)
                                    {
                                        put32(kChild0 + i, i == 0u ? childWord : 0x3f800000u);
                                        put32(kChild1 + i, i == 0u ? childWord : 0x3f800000u);
                                    }
                                    if (pass == 0)
                                    {
                                        const uint64_t got = invoke<&Game_ForwardEventModeBits_C03769>(env, guest, kAddr_Game_ForwardEventModeBits_C03769,
                                                                                                    uint64_t{0x1111111100000000ull}, uint64_t{0x2222222200000000ull},
                                                                                                    uint64_t{0x3333333300000000ull}, m.value, gptr<void>(kData));
                                        GA2T_CHECK(got == (m.runs ? 0u : 4u));
                                        GA2T_CHECK(env.preserved());
                                        GA2T_CHECK(get64(kStack - 0x40u) == pattern(16u) && get64(kStack - 0x38u) == pattern(17u) && get64(kStack - 0x30u) == pattern(18u) &&
                                                   get64(kStack - 0x28u) == pattern(19u) && get64(kStack - 0x20u) == pattern(20u) && get64(kStack - 0x18u) == pattern(21u) &&
                                                   get64(kStack - 0x10u) == kReturn);
                                        if (guest)
                                            GA2T_CHECK(env.ctx.pc == kReturn);
                                        native = capture();
                                        native.event = snapOf(kChild0, 0x100);
                                        native.table = snapOf(kChild1, 0x100);
                                    }
                                    else if (m.runs)
                                    {
                                        // the model: the listing's selection of key, fast and on values, the same callee natives
                                        const int64_t key = k.word < 0x80000000u ? static_cast<int64_t>(k.word & 0xffffu) : static_cast<int64_t>(static_cast<int32_t>(k.word));
                                        const int64_t fast = m.fast0 ? 0 : (flag != 0u ? 1 : 0);
                                        ::ga2::GuestFrame frame(0x40u);
                                        Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(nodeOf(0)), key, kind == 1u ? 1 : 0, fast);
                                        Game_ForwardBit4ToSlotChild_C03476(gptr<void>(nodeOf(0)), key, kind == 2u ? 1 : 0, fast);
                                        expected = capture();
                                        expected.event = snapOf(kChild0, 0x100);
                                        expected.table = snapOf(kChild1, 0x100);
                                    }
                                }
                                if (m.runs)
                                {
                                    GA2T_CHECK(native.event == expected.event && native.table == expected.table);
                                    // independent: the bits of the child word 0 (set when on, cleared otherwise), the other entry's child untouched
                                    uint32_t word0;
                                    std::memcpy(&word0, native.event.data(), 4);
                                    GA2T_CHECK(((word0 & 2u) != 0u) == (kind == 1u) && ((word0 & 0x10u) != 0u) == (kind == 2u));
                                    uint32_t other;
                                    std::memcpy(&other, native.table.data(), 4);
                                    GA2T_CHECK(other == childWord);
                                }
                                else
                                {
                                    uint32_t word0;
                                    std::memcpy(&word0, native.event.data(), 4);
                                    GA2T_CHECK(word0 == childWord);
                                }
                            }
        return counters().failures - before;
#endif
    }
    GA2T_REGISTER(runW118ForwardEventModeBits);
}
GA2_END_DISC_NS
