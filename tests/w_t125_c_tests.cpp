// t125 part C: C07224 (zettai and mugen-2), the form of C03769 with only the Bit1 forwarding call. The lazily created RA handle
// table and event mode objects, the key / flag / kind selection and the node lookup are checked against the listing; the callees
// are the same natives as in the model the expected image is built with (as the C03769 test does).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_support.h"
#include "w_t57_env.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    namespace
    {
        constexpr uint32_t kTab = 0x00830000u, kSlots = 0x00831000u, kGens = 0x00832000u, kNodes = 0x00833000u, kEm = 0x00836000u;
        constexpr uint32_t kSlotCount = 4u;
        constexpr uint32_t kEventSize = 0xf8u; // zettai and mugen-2 (lui / addiu 0xf8 in the listing)
        uint32_t nodeOf(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t k) { return ((0x10u + k) << 16) | k; }

        void buildTable()
        {
            put32(kTab + 4u, kSlots);
            put32(kTab + 8u, kSlots + 4u * kSlotCount);
            put32(kTab + 0x14u, kGens);
            for (uint32_t k = 0; k < kSlotCount; ++k)
            {
                put32(kSlots + 4u * k, k == 3u ? 0u : nodeOf(k));
                put32(kGens + 4u * k, 0x10u + k);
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
            i.g1 = get32(kData_Word_2b64c0_t125);
            i.g2 = get32(kData_Word_2d4814_t125);
            if (i.g1 != 0u && i.g1 != kTab)
                i.blockA = snapOf(i.g1, 0x144cu);
            if (i.g2 != 0u && i.g2 != kEm)
                i.blockB = snapOf(i.g2, kEventSize);
            return i;
        }
        void seed(Env &env, bool presetTable, bool presetEvent, uint32_t handle)
        {
            env.prepare();
            seedHeap(kData_Heap_Default, t57env::kBlock57, t57env::kBlockSize57);
            if (presetTable)
            {
                buildTable();
                put32(kData_Word_2b64c0_t125, kTab);
            }
            if (presetEvent)
            {
                put32(kEm + 0x1cu, handle);
                put32(kData_Word_2d4814_t125, kEm);
            }
        }
    }
#endif

    // C07224: mode 2 or 3 (low word) else 4; the key (masked to 16 bits when not negative), kind != 0 and the flag (only for a
    // whole-register mode of 3 or more) select the arguments of Game_ForwardBit1ToEntryByKey_C03475 on the node of event mode word 1.
    int runW125ForwardEventModeBit1()
    {
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        return 0; // the function has no code on these discs
#else
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Word_2b64c0_t125 == 0x2B0000u + 0x64C0u && kData_Word_2d4814_t125 == 0x2D0000u + 0x4814u);
#else
        GA2T_CHECK(kData_Word_2b64c0_t125 == 0x2B0000u + 0x7FC0u && kData_Word_2d4814_t125 == 0x2D0000u + 0x6314u);
#endif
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
                    for (uint32_t kind : {0u, 1u, 2u, 0x100u, 0x80000000u})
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
                                    seed(env, true, true, handleOf(0));
                                    put32(kEm + 0x18u, handleOf(0)); // word idx 1
                                    put32(kData, k.word);
                                    put32(kData + 4u, kind);
                                    put32(kData + 8u, flag);
                                    put32(nodeOf(0) + 0x50u, kEntry1); // a non matching entry first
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
                                        const uint64_t got = invoke<&Game_ForwardEventModeBit1_C07224>(env, guest, kAddr_Game_ForwardEventModeBit1_C07224,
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
                                        // the model: the listing's selection of key, fast and on values, the same callee native
                                        const int64_t key = k.word < 0x80000000u ? static_cast<int64_t>(k.word & 0xffffu) : static_cast<int64_t>(static_cast<int32_t>(k.word));
                                        const int64_t fast = m.fast0 ? 0 : (flag != 0u ? 1 : 0);
                                        ::ga2::GuestFrame frame(0x40u);
                                        Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(nodeOf(0)), key, kind != 0u ? 1 : 0, fast);
                                        expected = capture();
                                        expected.event = snapOf(kChild0, 0x100);
                                        expected.table = snapOf(kChild1, 0x100);
                                    }
                                }
                                if (m.runs)
                                {
                                    GA2T_CHECK(native.event == expected.event && native.table == expected.table);
                                    // independent: bit 2 of the child word 0 is set when kind != 0 and cleared otherwise; the other
                                    // bits and the other entry's child are untouched
                                    uint32_t word0;
                                    std::memcpy(&word0, native.event.data(), 4);
                                    GA2T_CHECK(((word0 & 2u) != 0u) == (kind != 0u) && (word0 & ~2u) == (childWord & ~2u));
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
        // the lazy creation in every combination against the listing's order of calls (a mode that returns early creates nothing)
        for (bool guest : {true, false})
            for (int mask = 0; mask < 4; ++mask)
            {
                Image native, expected;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    seed(env, (mask & 1) != 0, (mask & 2) != 0, handleOf(0));
                    put32(kData, 5u);
                    put32(kData + 4u, 1u);
                    put32(kData + 8u, 0u);
                    (void)invoke<&Game_ForwardEventModeBit1_C07224>(env, guest, kAddr_Game_ForwardEventModeBit1_C07224, uint64_t{0}, uint64_t{0}, uint64_t{0},
                                                                    uint64_t{2}, gptr<void>(kData));
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(get32(kData_Word_2b64c0_t125) != 0u && get32(kData_Word_2d4814_t125) != 0u);
                    if ((mask & 1) == 0)
                        GA2T_CHECK(get32(kData_Word_2b64c0_t125) != kTab);
                    if ((mask & 2) == 0)
                        GA2T_CHECK(get32(kData_Word_2d4814_t125) != kEm);
                    native = capture();
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    seed(env, (mask & 1) != 0, (mask & 2) != 0, handleOf(0));
                    ::ga2::GuestFrame frame(0x40u);
                    uint32_t table = get32(kData_Word_2b64c0_t125);
                    if (table == 0u)
                    {
                        const gptr<void> block = C00059(0x144cu);
                        Common_InitRaHandleTables_C00077(block);
                        table = block.addr;
                        put32(kData_Word_2b64c0_t125, table);
                    }
                    uint32_t event = get32(kData_Word_2d4814_t125);
                    if (event == 0u)
                    {
                        const gptr<void> block = C00059(kEventSize);
                        AdvMode_CEventMode_CEventMode(block);
                        event = block.addr;
                        put32(kData_Word_2d4814_t125, event);
                    }
                    const uint32_t node = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 1u));
                    Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(node), 5, 1, 0); // mode 2: fast stays 0
                    expected = capture();
                }
                GA2T_CHECK(native == expected);
            }
        return counters().failures - before;
#endif
    }
    GA2T_REGISTER(runW125ForwardEventModeBit1);
}
GA2_END_DISC_NS
