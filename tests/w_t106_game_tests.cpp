// Art-free tests of the wave t106 game natives (compiled once per disc): the list walk C02538, the object state setter C02570, the
// CG display update C03936, the flag setter C03941 and the keyed entry forwarder C03475 (src/game/w_t106_game.cpp). Expected values come
// from the dossier listings: the plain field effects are patched into an image by hand; the effects of the Cg / state callees (native,
// tested elsewhere) come from running them in the listing's order on the same memory, the decisions (which callee, which object, which
// argument) are written out in the test. The per-disc data addresses are checked against the listings' lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t106.h"
#include "w_t104_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    namespace
    {
        constexpr uint32_t L106(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2b6640_t106 == L106(0x2B, 0x6640));
        constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u, kFlagOffset = 0xA8u, kEntryCount = 3u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2b6640_t106 == L106(0x2D, 0x2B40));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u, kFlagOffset = 0x198u, kEntryCount = 4u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2b6640_t106 == L106(0x2C, -0x7EC0));
        constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u, kFlagOffset = 0xA8u, kEntryCount = 3u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2b6640_t106 == L106(0x2E, 0xBC0));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u, kFlagOffset = 0x198u, kEntryCount = 6u;
#else
        static_assert(kData_Ptr_2b6640_t106 == L106(0x2D, 0x3BC0));
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u, kFlagOffset = 0x198u, kEntryCount = 4u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kChildCheck = false; // a null child still gets the call
#else
        constexpr bool kChildCheck = true; // a null child skips the call
#endif
        constexpr uint32_t kCgMgr = 0x00809000u;

        // a handle for kind 0 .. 3: valid slot `slot`, the zero handle, a wrong generation, an index past the slot count
        uint32_t handleKind(uint32_t kind, uint32_t slot)
        {
            switch (kind)
            {
            case 0: return handleOf(slot);
            case 1: return 0u;
            case 2: return handleOf(slot) ^ 0x00010000u;
            default: return (0x20u << 16) | kSlotCount;
            }
        }
        // the object a handle resolves to (0 when it does not)
        uint32_t objectOf(uint32_t kind, uint32_t slot) { return kind == 0 ? node(slot) : 0u; }

        void makeCg(uint32_t addr, Rng &rng)
        {
            std::memset(mem(addr), 0x31, 0x100);
            w32(addr + 8u, rng.below(2) * 2u); // kind 0 or 2
            w32(addr + 0x10u, rng.next() & ~0x20000000u);
        }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C02538
    int runW106ListSelector()
    {
        const int before = counters().failures;
        Env104 e;
        const uint32_t selectors[] = {0u, 1u, 0x80000000u, 0xFFFFFFFFu, 0x100u, 0x7FFFFFFFu};
        for (unsigned round = 0; round < 60; ++round)
        {
            const unsigned count = round % 6;
            const uint32_t selector = selectors[(round / 6) % 6];
            e.reset();
            for (uint32_t k = 0; k < 6u; ++k)
            {
                std::memset(mem(node(k)), 0x5A, 0x200);
                w32(node(k), k + 1 < count ? node(k + 1) : 0u);
            }
            w32(kSelf + 0x10u, count != 0 ? node(0) : 0u);
            w32(kSelf + 0x188u, selector);
            auto expected = image();
            // the nodes of the list: C02549 (selector 0) sets +0x6c = 6 and +0x7c = 1; C02555 sets +0x6c = 5 and +0x7c = 1
            for (uint32_t k = 0; k < count; ++k)
            {
                patch32(expected, node(k) + 0x6Cu, selector == 0u ? 6u : 5u);
                patch32(expected, node(k) + 0x7Cu, 1u);
            }
            Game_InitListNodesBySelector188_C02538(gptr<void>(kSelf));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106ListSelector);

    // ------------------------------------------------------------------------------------------------ C02570
    int runW106SetStateAndStore()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x2570u);
        const uint32_t values[] = {0u, 0x12345678u, 0xFFFFFFFFu, 0x80000000u, 7u};
        const uint32_t states[] = {0u, 1u, 2u, 3u, 0xFFFFFFFFu};
        const uint32_t object = node(3);
        for (const uint32_t state : states)
            for (const uint32_t value : values)
            {
                e.reset();
                w32(kData_Ptr_2b6640_t106, kMgr);
                w32(kMgr + 0xCu, kEv);
                w32(kEv, object);
                std::memset(mem(object), 0x44, 0x200);
                for (uint32_t i = 0; i < 16u; ++i)
                    *mem(object + i) = static_cast<uint8_t>(rng.next());
                w32(object + 0x150u, state);
                w32(kSelf + 0x20u, 0xAAAAAAAAu);
                w32(kSelf + 0x24u, 0xBBBBBBBBu);
                w32(kSelf + 0x28u, 0xCCCCCCCCu);
                auto expected = image();
                // the stores to self
                patch32(expected, kSelf + 0x28u, value);
                patch32(expected, kSelf + 0x20u, value);
                patch32(expected, kSelf + 0x24u, 1u);
                // C02584 starts state 2 unless the state is 1 or 2 (p3 is 0); C02585 then stores 3 at +0x150
                if (state != 1u && state != 2u)
                {
                    patch32(expected, object + 0x170u, value);
                    patch32(expected, object + 0x154u, 0u);
                    patch32(expected, object + 0x17Cu, 0x3E4CCCCCu);
                    patch32(expected, object + 0x178u, 0x3E4CCCCCu);
                    for (uint32_t i = 0; i < 16u; ++i)
                        expected[object - kR + 0x1000u + 0x180u + i] = *mem(object + i);
                }
                patch32(expected, object + 0x150u, 3u);
                Game_SetStateAndStoreReturn_C02570(gptr<void>(kSelf), value);
                GA2T_CHECK(image() == expected);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106SetStateAndStore);

    // ------------------------------------------------------------------------------------------------ C03941
    int runW106RaNodeFlags()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3941u);
        const uint32_t words[] = {0u, 1u, 2u, 4u, 8u, 0x10u, 0x20u, 0x40u, 0x80u, 0x100u, 0x2u | 0x10u, 0xBAu, 0xFFFFFF45u, 0x45u, 0xFFFFFFFFu, 0x80000000u};
        for (unsigned round = 0; round < 80; ++round)
        {
            const uint32_t word4 = words[round % 16];
            const uint32_t kindRa = (round / 16) % 4, kindIf = (round / 4) % 4;
            const uint32_t slotRa = 2 + rng.below(4), slotIf = 6 + rng.below(4);
            e.reset();
            buildTable();
            presetHandleTable();
            presetInterfaceMgr();
            w32(kSelf + 4u, word4);
            w32(kSelf + 0x24u, handleKind(kindRa, slotRa));
            w32(kMgr + 0x1Cu, handleKind(kindIf, slotIf)); // CIntefaceMgr entry 6 is the word at +0x1c
            const uint32_t nodeRa = objectOf(kindRa, slotRa), nodeIf = objectOf(kindIf, slotIf);
            std::memset(mem(node(slotRa)), 0x2E, 0x200);
            std::memset(mem(node(slotIf)), 0x6D, 0x200);
            w32(nodeIf + kFlagOffset, rng.next());
            w32(node(slotRa) + 0x78u, 0x13572468u);
            auto expected = image();
            const uint32_t flag = (word4 & 0xBAu) != 0u ? 0u : 1u;
            patch32(expected, nodeRa + 0x78u, flag);
            const uint32_t w = word32(expected, nodeIf + kFlagOffset);
            patch32(expected, nodeIf + kFlagOffset, flag != 0u ? (w | 2u) : (w & 0xFFFFFFFDu));
            Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void>(kSelf));
            GA2T_CHECK(image() == expected);
            GA2T_CHECK(r32(nodeRa + 0x78u) == flag);
        }
        // nothing is created yet: the table first (by the RA lookup), then the CIntefaceMgr; both handles resolve to no object
        for (const uint32_t word4 : {0u, 0xBAu})
        {
            e.reset();
            w32(kSelf + 4u, word4);
            w32(kSelf + 0x24u, handleOf(3));
            const auto start = image();
            modelHandleTable();
            modelInterfaceMgr();
            auto expected = image();
            const uint32_t flag = word4 != 0u ? 0u : 1u;
            patch32(expected, 0x78u, flag);
            const uint32_t w = word32(expected, kFlagOffset);
            patch32(expected, kFlagOffset, flag != 0u ? (w | 2u) : (w & 0xFFFFFFFDu));
            restore(start);
            Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void>(kSelf));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106RaNodeFlags);

    // ------------------------------------------------------------------------------------------------ C03936
    int runW106CgDisplay()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3936u);
        const uint32_t word4s[] = {0u, 1u, 2u, 3u, 0x80u, 0x100u, 0xFFFFFF7Du, 0xFFFFFF7Cu, 0x7Cu, 0x7Eu, 0x84u, 0x40u};
        const uint32_t counts74[] = {0u, 5u, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu};
        const uint32_t refWords[] = {0u, 1u, 0x80000000u};
        for (unsigned round = 0; round < 240; ++round)
        {
            const uint32_t word4 = word4s[round % 12];
            const uint32_t word74 = counts74[(round / 12) % 5];
            const uint32_t wordA = refWords[(round / 3) % 3], wordB = refWords[(round / 9) % 3];
            const uint32_t previousEnable = (round % 5 == 1) ? 1u : 0u;
            e.reset();
            buildTable();
            presetHandleTable();
            presetInterfaceMgr();
            const uint32_t slotRa = 2, slot7 = 3, slot8 = 4;
            w32(kMgr + 0x20u, handleOf(slot7)); // CIntefaceMgr entry 7
            w32(kMgr + 0x24u, handleOf(slot8)); // entry 8
            w32(kSelf + 4u, word4);
            w32(kSelf + 0x74u, word74);
            w32(kSelf + 0x24u, handleOf(slotRa));
            const uint32_t ref = node(9);
            w32(kSelf + kRefOffset, ref);
            std::memset(mem(ref), 0x77, 0x100);
            w32(ref + kWordA, wordA);
            w32(ref + kWordB, wordB);
            const uint32_t cgs[5] = {node(20), node(21), node(22), node(23), node(24)};
            for (const uint32_t cg : cgs)
                makeCg(cg, rng);
            for (const uint32_t slot : {slotRa, slot7, slot8})
                std::memset(mem(node(slot)), 0x2A, 0x200);
            w32(node(slot7) + 0x48u, kCgMgr);
            w32(node(slot7) + 0x4Cu, cgs[0]);
            w32(node(slotRa) + 0x80u, kCgMgr);
            w32(node(slotRa) + 0x84u, cgs[1]);
            w32(node(slot8) + 0x48u, kCgMgr);
            w32(node(slot8) + 0x4Cu, cgs[2]);
            w32(node(slot8) + 0x50u, cgs[3]);
            w32(node(slot8) + 0xBCu, round % 2);
            w32(node(slot8) + 0xC0u, previousEnable);
            w32(node(slot8) + 0xC8u, 0x3F000000u);
            // the decisions of the listing
            const bool shown = static_cast<int32_t>(word74) >= 0 && (word4 & 1u) == 0u && (word4 & 2u) == 0u && (word4 & 0x80u) == 0u;
            const bool request = shown && wordA == 0u && wordB == 0u;
            const auto start = image();
            // the model: the listing's calls in its order on the same memory
            Game_ShowOrHideCg3670(gptr<void>(node(slot7)), shown ? 1 : 0, shown ? 0 : 1);
            Game_SetCgDisplayEnabled_C04162(gptr<void>(node(slot8)), request ? 1 : 0);
            Game_SetCgVisibleAndResetTime_C03864(gptr<void>(node(slotRa)), shown ? 1 : 0);
            const auto expected = image();
            restore(start);
            Game_UpdateCgDisplayFromFlags_C03936(gptr<void>(kSelf));
            GA2T_CHECK(image() == expected);
            // facts independent of the model: the enable word of entry 8's object follows the request, the CG object of the RA node
            // is visible exactly when shown
            GA2T_CHECK(r32(node(slot8) + 0xC0u) == (request ? 1u : 0u)); // C04162: the enable word becomes the request (0 or 1)
            GA2T_CHECK(((r32(cgs[1] + 0x10u) >> 29) & 1u) == (shown ? 1u : 0u));
            GA2T_CHECK(r32(kSelf + 4u) == word4 && r32(kSelf + 0x74u) == word74);
        }
        // nothing is created yet: the table and the manager come from the first lookup; entries 7 and 8 of the new manager resolve to
        // no object (the null object), shown is 1 (self words 0)
        for (const uint32_t word74 : {0u, 0x80000000u})
        {
            e.reset();
            w32(kSelf + 0x74u, word74);
            w32(kSelf + kRefOffset, node(9));
            const auto start = image();
            const bool shown = word74 == 0u;
            const gptr<void> table(modelHandleTable());
            const gptr<void> mgr(modelInterfaceMgr());
            const uint32_t o7 = HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, 7u));
            const uint32_t o8 = HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, 8u));
            Game_ShowOrHideCg3670(gptr<void>(o7), shown ? 1 : 0, shown ? 0 : 1);
            Game_SetCgDisplayEnabled_C04162(gptr<void>(o8), shown ? 1 : 0);
            Game_SetCgVisibleAndResetTime_C03864(gptr<void>(HandleTable_GetValue(table, 0u)), shown ? 1 : 0);
            const auto expected = image();
            restore(start);
            Game_UpdateCgDisplayFromFlags_C03936(gptr<void>(kSelf));
            GA2T_CHECK(image() == expected);
            GA2T_CHECK(r32(kData_Ptr_HandleTable_t104) != 0u && r32(kData_Ptr_InterfaceMgr_t104) != 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106CgDisplay);

    // ------------------------------------------------------------------------------------------------ C03475
    int runW106EntryByKey()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x3475u);
        constexpr uint32_t kEntries = 0x00815000u, kTableSlots = 8u;
        const uint64_t onValues[] = {0ull, 1ull, 0x100000000ull, 0xFFFFFFFFFFFFFFFFull};
        const uint64_t fastValues[] = {0ull, 1ull, 0x100000000ull};
        for (unsigned round = 0; round < 160; ++round)
        {
            e.reset();
            // slots 0 .. 7 of the table at +0x50 (8 bytes each; only the first kEntryCount are searched); the key words are small
            // distinct numbers, a few slots are empty and some keys repeat
            uint32_t keys[kTableSlots];
            bool empty[kTableSlots];
            bool childNull[kTableSlots];
            for (uint32_t s = 0; s < kTableSlots; ++s)
            {
                keys[s] = (round % 4 == 0) ? 0x80000000u + rng.below(3) : rng.below(4);
                empty[s] = rng.below(4) == 0;
                childNull[s] = (round % 5 == 2) && rng.below(2) == 0;
                w32(kSelf + 0x50u + 8u * s, empty[s] ? 0u : kEntries + 0x40u * s);
                w32(kSelf + 0x54u + 8u * s, 0xCAFE0000u + s); // the odd words of the table are not used
                if (!empty[s])
                {
                    w32(kEntries + 0x40u * s + 8u, keys[s]);
                    w32(kEntries + 0x40u * s + 0x10u, childNull[s] ? 0u : node(8 + s));
                }
                std::memset(mem(node(8 + s)), 0x10 + static_cast<int>(s), 0x100);
                w32(node(8 + s), rng.next());
            }
            // the key register: the sign extension of one of the key words, with variations in the upper half
            uint64_t key = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(keys[rng.below(kTableSlots)])));
            if (round % 7 == 3)
                key ^= 0x100000000ull;
            if (round % 7 == 5)
                key = 0x77ull;
            const int64_t on = static_cast<int64_t>(onValues[round % 4]);
            const int64_t fast = static_cast<int64_t>(fastValues[round % 3]);
            const auto start = image();
            // the first non-empty slot among the first kEntryCount whose key word, sign extended, equals the whole register
            int found = -1;
            for (uint32_t s = 0; s < kEntryCount && found < 0; ++s)
                if (!empty[s] && static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(keys[s]))) == key)
                    found = static_cast<int>(s);
            if (found >= 0 && !(kChildCheck && childNull[found]))
                Game_SetBit1OfWord0AndTimer(gptr<void>(childNull[found] ? 0u : node(8 + static_cast<uint32_t>(found))), on, fast);
            const auto expected = image();
            restore(start);
            Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(kSelf), static_cast<int64_t>(key), on, fast);
            GA2T_CHECK(image() == expected);
            // independent: the bit 1 of the child's word 0 follows `on` for the child that was found (when it exists)
            if (found >= 0 && !childNull[found])
                GA2T_CHECK(((r32(node(8 + static_cast<uint32_t>(found))) >> 1) & 1u) == (on != 0 ? 1u : 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106EntryByKey);
} // namespace tests
GA2_END_DISC_NS
