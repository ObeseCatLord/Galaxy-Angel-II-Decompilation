// t146: art-free tests of C01669 (Game_UpdateSlotObjectsAndQueueTrees_C01669, src/game/w_t146_slot_scan.cpp). Each case runs as a guest entry
// (call-in thunk, registers set) and as a C++ call on synthetic guest memory; the callees run for real (Game_RangeBaseOfWord168, Game_SetModelColumnWord_C02137,
// Common_ObjectOfLink, the tree queueing wrappers on an empty handle table, Game_InitializeHalfScaleNext_C02386). The expected memory is
// produced by running those callees in the listing's order on a copy of the case's start state; the objects of the third chain (C02386 writes
// three words in each) and the objects given the value by C02137 are also checked directly. The table object is never null here (the
// allocation path is UNVERIFIED). g_env.ctx is restored on every path (EnvGuard / CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t146.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        constexpr uint32_t kGame = 0x00b40000u, kItems = 0x00c00000u, kTable = 0x00b50000u, kChain = 0x00b51000u, kHandleTab = 0x00b60000u,
                           kFirst = 0x00b61000u, kGen = 0x00b62000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kFamilyA = true;
        constexpr uint32_t kFlag = 0x364u, kCount = 0u, kKindOffset = 0x168u, kLast = 80u, kObjectOffset = 0x650u;
        constexpr uint32_t kHalfScale[3] = {0xa8u, 0xacu, 0xbcu};
        constexpr uint32_t kKind = 0xAu; // (family A maps a range of the word +0x168 to 10)
#else
        constexpr bool kFamilyA = false;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u, kKindOffset = 0x16Cu, kLast = 100u, kObjectOffset = 0x790u, kKind = 0x14u;
#else
        constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u, kKindOffset = 0x16Cu, kLast = 80u, kObjectOffset = 0x6b0u, kKind = 0xAu;
#endif
        constexpr uint32_t kHalfScale[3] = {0xe8u, 0xecu, 0xfcu};
#endif
        constexpr uint32_t kItemSize = 0x800u;
        constexpr uint32_t itemAt(uint32_t k) { return kItems + kItemSize * k; }

        struct ItemSpec
        {
            uint32_t slot;   // index in the pointer table
            bool present;    // pointer non-zero
            bool flag;       // flag word non-zero
            int32_t count;   // count word (B family)
            uint32_t kind;   // kind word: the range word +0x168 (A) or +0x16c (B)
        };
        struct Case
        {
            const char *name;
            uint64_t value;
            std::vector<ItemSpec> items;
            uint32_t chain1, chain2, chain3; // number of objects of each link chain
        };

        // chain objects live at kChain + 0x1000 * i (chain 1: 0 ..), their link word +0x1c points at the next object + 0x1c
        constexpr uint32_t chainObject(uint32_t chain, uint32_t i) { return kChain + 0x10000u * chain + 0x1000u * i; }

        void seed(const Case &c)
        {
            put32(kData_Ptr_C01669_Game_t146, kGame);
            for (uint32_t o = 0; o < 0x600u; o += 4u)
                put32(kGame + o, 0u);
            for (uint32_t k = 0; k < kLast; ++k) // pointer table: every word starts null
                put32(kGame + 0x170u + 4u * k + (kFamilyA ? 4u : 8u), 0u);
            for (const ItemSpec &s : c.items)
            {
                const uint32_t item = itemAt(s.slot);
                for (uint32_t o = 0; o < kItemSize; o += 4u)
                    put32(item + o, 0x5a5a0000u + o);
                put32(item + kFlag, s.flag ? 0x11u : 0u);
                if (!kFamilyA)
                    put32(item + kCount, static_cast<uint32_t>(s.count));
                put32(item + kKindOffset, s.kind);
                put32(kGame + 0x170u + 4u * s.slot + (kFamilyA ? 4u : 8u), s.present ? item : 0u);
            }
            // the handle table of the queueing callee: empty
            for (uint32_t o = 0; o < 0x1450u; o += 4u)
                put32(kHandleTab + o, 0u);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
            {
                put32(kFirst + o, 0u);
                put32(kGen + o, 0u);
            }
            put32(kHandleTab + 4u, kFirst);
            put32(kHandleTab + 8u, kFirst + 32u);
            put32(kHandleTab + 0x14u, kGen);
            put32(kData_Word_C00090_HandleTable_t131, kHandleTab);
            // the table object with its three link chains: entry idx at +0x30 + 0xc * idx holds the link (object + 0x1c) of the first
            put32(kData_Ptr_C01669_HandleTables_t146, kTable);
            for (uint32_t o = 0; o < 0x1000u; o += 4u)
                put32(kTable + o, 0u);
            const uint32_t counts[3] = {c.chain1, c.chain2, c.chain3};
            const uint32_t index[3] = {0x8Eu, 0x90u, 0x8Fu};
            for (uint32_t chain = 0; chain < 3u; ++chain)
            {
                put32(kTable + 0x30u + 0xCu * index[chain], counts[chain] ? chainObject(chain, 0u) + 0x1Cu : 0u);
                for (uint32_t i = 0; i < counts[chain]; ++i)
                {
                    const uint32_t o = chainObject(chain, i);
                    for (uint32_t w = 0; w < 0x100u; w += 4u)
                        put32(o + w, 0u);
                    put32(o + 0x1Cu, i + 1u < counts[chain] ? chainObject(chain, i + 1u) + 0x1Cu : 0u);
                }
            }
        }

        std::vector<Range> ranges(const Case &c)
        {
            std::vector<Range> r = {{kGame, 0x600u}, {kItems, kItemSize * kLast}, {kTable, 0x1000u}, {kData_Ptr_C01669_HandleTables_t146, 4u},
                                    {kHandleTab, 0x1450u}};
            for (uint32_t chain = 0; chain < 3u; ++chain)
                r.push_back({chainObject(chain, 0u), 0x1000u * 8u});
            (void)c;
            return r;
        }

        // The listing's control flow on the callees.
        void reference(const Case &c)
        {
            for (uint32_t k = 0; k < kLast; ++k)
            {
                const uint32_t item = get32(get32(kData_Ptr_C01669_Game_t146) + 0x170u + 4u * k + (kFamilyA ? 4u : 8u));
                if (item == 0u || get32(item + kFlag) == 0u)
                    continue;
                if (kFamilyA)
                {
                    if (Game_RangeBaseOfWord168(gptr<void>(item)) != 10)
                        continue;
                }
                else if (static_cast<int32_t>(get32(item + kCount)) <= 0 || get32(item + kKindOffset) != kKind)
                    continue;
                Game_SetModelColumnWord_C02137(gptr<void>(item), static_cast<uint32_t>(c.value));
            }
            if (c.value != 0u)
                return;
            const uint32_t index[3] = {0x8Eu, 0x90u, 0x8Fu};
            for (uint32_t chain = 0; chain < 3u; ++chain)
            {
                uint32_t object = Common_ObjectOfLink(gptr<void>(get32(kData_Ptr_C01669_HandleTables_t146)), static_cast<int32_t>(index[chain])).addr;
                while (object != 0u)
                {
                    if (chain == 2u)
                        Game_InitializeHalfScaleNext_C02386(gptr<void>(object));
                    else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        (chain == 0u ? Game_ForwardQueueTreeOfWord30_C06953 : Game_ForwardQueueTreeOfWord30_C06960)(gptr<void>(object));
#else
                        (chain == 0u ? Game_QueueTreeOfWord30Wrapper_C02364 : Game_ForwardQueueTreeOfWord30_C02371)(gptr<void>(object));
#endif
                    const uint32_t link = get32(object + 0x1Cu);
                    object = link ? link - 0x1Cu : 0u;
                }
            }
        }

        // How many of the case's items qualify for the scan (from the listing's conditions)
        bool qualifies(const ItemSpec &s)
        {
            if (!s.present || !s.flag)
                return false;
            if (kFamilyA)
            {
                const uint32_t v = s.kind; // the range word +0x168 maps to base 10 for 10 .. 49
                return v >= 10u && v <= 49u;
            }
            return s.count > 0 && s.kind == kKind;
        }

        void runCase(const Case &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seed(c);
            const std::vector<Range> rs = ranges(c);
            const std::vector<uint8_t> start = grab(rs);
            env.prepare();
            reference(c);
            const std::vector<uint8_t> want = grab(rs);
            restore(rs, start);
            env.prepare();
            invoke<&Game_UpdateSlotObjectsAndQueueTrees_C01669>(env, guest, kAddr_Game_UpdateSlotObjectsAndQueueTrees_C01669, uint64_t{0x0123456789abcdefull},
                                                                 c.value);
            const std::vector<uint8_t> got = grab(rs);
            const bool same = got == want;
            if (!same)
                std::printf("t146 C01669 case '%s' (%s): memory differs from the callee-order reference\n", c.name, guest ? "guest" : "C++");
            GA2T_CHECK(same);
            // direct expectations: C02137 stores the value (low word) at object + the disc's displacement + 0x60
            for (const ItemSpec &s : c.items)
            {
                const uint32_t word = get32(itemAt(s.slot) + kObjectOffset + 0x60u);
                GA2T_CHECK(qualifies(s) ? word == static_cast<uint32_t>(c.value) : word == 0x5a5a0000u + kObjectOffset + 0x60u);
            }
            // the third chain is initialised by C02386 (three words each) only with the value zero
            for (uint32_t i = 0; i < c.chain3; ++i)
            {
                const uint32_t o = chainObject(2u, i);
                if (c.value == 0u)
                    GA2T_CHECK(get32(o + kHalfScale[0]) == 0x3f000000u && get32(o + kHalfScale[1]) == 0x3f000000u && get32(o + kHalfScale[2]) == 1u);
                else
                    GA2T_CHECK(get32(o + kHalfScale[0]) == 0u && get32(o + kHalfScale[1]) == 0u && get32(o + kHalfScale[2]) == 0u);
            }
            if (kFamilyA) // frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, ra +0x30
                GA2T_CHECK(get64(kStack - 0x40u) == pattern(16) && get64(kStack - 0x38u) == pattern(17) && get64(kStack - 0x30u) == pattern(18) &&
                           get64(kStack - 0x28u) == pattern(19) && get64(kStack - 0x20u) == pattern(20) && get64(kStack - 0x18u) == pattern(21) &&
                           get64(kStack - 0x10u) == kReturn);
            else // frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == pattern(20) && get64(kStack - 8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW146SlotScan()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        // kinds: family A maps 10 .. 49 to 10; family B wants exactly kKind
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGood = 10u, kGood2 = 49u, kBad = 50u, kBad2 = 9u;
#else
        constexpr uint32_t kGood = kKind, kGood2 = kKind, kBad = kKind + 1u, kBad2 = 0u;
#endif
        const std::vector<ItemSpec> mixed = {{0u, false, true, 3, kGood},  {1u, true, true, 3, kGood},   {2u, true, false, 3, kGood},
                                            {3u, true, true, 0, kGood},   {4u, true, true, -2, kGood},  {5u, true, true, 3, kBad},
                                            {6u, true, true, 3, kBad2},   {7u, true, true, 7, kGood2},   {static_cast<uint32_t>(kLast) - 1u, true, true, 1, kGood},
                                            {static_cast<uint32_t>(kLast) - 2u, true, true, 1, kGood2}};
        const std::vector<Case> cases = {
            {"value zero: scan and the three chains", 0u, mixed, 2u, 3u, 3u},
            {"value zero, empty chains", 0u, mixed, 0u, 0u, 0u},
            {"value zero, single objects", 0u, {{1u, true, true, 3, kGood}}, 1u, 1u, 1u},
            {"value non-zero: scan only", 0x12345678u, mixed, 2u, 3u, 3u},
            {"value only in the upper word: scan with 0, no chains", 0x0000000100000000ull, mixed, 2u, 3u, 3u},
            {"value with the upper bits set", 0xfedcba9876543210ull, mixed, 1u, 1u, 2u},
            {"no items", 5u, {}, 1u, 1u, 1u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
                runCase(c, guest);
        // the per-disc table words, from the lui / lw of the listings
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Ptr_C01669_Game_t146 == 0x2d0000u - 0x3594u && kData_Ptr_C01669_HandleTables_t146 == 0x2b0000u + 0x64c0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Ptr_C01669_Game_t146 == 0x2f0000u - 0x7044u && kData_Ptr_C01669_HandleTables_t146 == 0x2d0000u + 0x29c0u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Ptr_C01669_Game_t146 == 0x2d0000u - 0x1a74u && kData_Ptr_C01669_HandleTables_t146 == 0x2b0000u + 0x7fc0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Ptr_C01669_Game_t146 == 0x2f0000u + 0x7070u && kData_Ptr_C01669_HandleTables_t146 == 0x2e0000u + 0xa40u);
#else
        GA2T_CHECK(kData_Ptr_C01669_Game_t146 == 0x2f0000u - 0x5f94u && kData_Ptr_C01669_HandleTables_t146 == 0x2d0000u + 0x3a40u);
#endif
        return t127test::report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW146SlotScan);
}
GA2_END_DISC_NS
