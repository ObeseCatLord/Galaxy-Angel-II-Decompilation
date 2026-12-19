// t119: art-free tests of use_iob_cnt (C05885) and new_iob (C05886), src/sdk/w_t119_sce.cpp, of the keyed slot table routines
// C00921 and C00923 and of C00113, src/common/w_t119_common.cpp. Indirect calls go to stubs registered in the test function
// table (tests/w_t115_support.h); every case runs as a guest entry through the call-in thunk and as a C++ call. Expected values come
// from the instruction listings; the per-disc data addresses are checked against their lui / lw / addiu pairs.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t119.h"
#include "runtime/ee_scheduler.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    inline void note119(const char *name, int checks0)
    {
        std::fprintf(stderr, "[t119] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checks0);
    }

    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t L119(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Table_833980_t119 == L119(0x83, 0x3980) && kData_Word_2d25c8_t119 == L119(0x2D, 0x25C8));
        static_assert(kData_Ptr_2badf0_t119 == L119(0x2C, -0x5210));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Table_833980_t119 == L119(0x55, 0x14C0) && kData_Word_2d25c8_t119 == L119(0x2F, -0x1438));
        static_assert(kData_Ptr_2badf0_t119 == L119(0x2D, 0x72F0));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Table_833980_t119 == L119(0x83, 0x5600) && kData_Word_2d25c8_t119 == L119(0x2D, 0x40C8));
        static_assert(kData_Ptr_2badf0_t119 == L119(0x2C, -0x3710));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Table_833980_t119 == L119(0x56, -0x2C0) && kData_Word_2d25c8_t119 == L119(0x30, -0x3338));
        static_assert(kData_Ptr_2badf0_t119 == L119(0x2E, 0x5370));
#else
        static_assert(kData_Table_833980_t119 == L119(0x55, 0x2940) && kData_Word_2d25c8_t119 == L119(0x2F, -0x378));
        static_assert(kData_Ptr_2badf0_t119 == L119(0x2E, -0x7C90));
#endif
        uint64_t sxw(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

        // The file table: entry i has the junk words +0, +8, +0xC and the word +4 of used[i] (0 = free).
        void fillTable(const uint32_t (&used)[32])
        {
            for (uint32_t i = 0; i < 32u; ++i)
            {
                const uint32_t entry = kData_Table_833980_t119 + 0x10u * i;
                put32(entry, 0xA0000000u + i);
                put32(entry + 4u, used[i]);
                put32(entry + 8u, 0xB0000000u + i);
                put32(entry + 0xCu, 0xC0000000u + i);
            }
            put32(kData_Table_833980_t119 + 0x200u + 4u, 0x5A5A5A5Au); // the word after the table is never touched
        }
        constexpr uint32_t kUsedValues[4] = {1u, 0x80000000u, 0x10000000u, 0xFFFFFFFFu};

        struct IobWorld
        {
            Env env;
            int32_t sema = -1;
            bool ok = false;
            explicit IobWorld(bool createFirst)
            {
                if (!env.ok)
                    return;
                auto &scheduler = env.scope.runtime.eeScheduler();
                scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
                if (createFirst)
                {
                    sema = scheduler.createSemaphore(1, 1, 0, 0);
                    put32(kData_Word_2d25c8_t119, static_cast<uint32_t>(sema));
                    ok = sema > 0;
                }
                else
                {
                    put32(kData_Word_2d25c8_t119, 0xFFFFFFFFu); // _sceFsIobSemaMK creates the semaphores
                    ok = true;
                }
                env.prepare();
            }
            // the semaphore was taken and given back; the registers and the frame (s0 at 0, s1 at 0x10, ra at 0x20 of 0x30 bytes)
            void checkAfter(bool createFirst)
            {
                const int32_t id = static_cast<int32_t>(get32(kData_Word_2d25c8_t119));
                GA2T_CHECK(id > 0 && (!createFirst || id == sema));
                const auto *s = env.scope.runtime.eeScheduler().semaphore(id);
                GA2T_CHECK(s != nullptr);
                if (s)
                    GA2T_CHECK(s->count == 1 && s->maxCount == 1);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u) && get64(kStack - 0x20u) == pattern(17u) &&
                           get64(kStack - 0x10u) == kReturn);
            }
        };

        void usedMask(uint32_t (&used)[32], uint32_t mask, unsigned salt)
        {
            for (unsigned i = 0; i < 32u; ++i)
                used[i] = ((mask >> i) & 1u) != 0u ? kUsedValues[(i + salt) % 4u] : 0u;
        }
        constexpr uint32_t kMasks[] = {0u,          0x1fu,       0x7fffffffu, 0xffffffffu, 0xaaaaaaaau, 0x55555555u,
                                       0x00000001u, 0xfffffffeu, 0x80000000u, 0x0000ff00u, 0x0ffffffbu};
    }

    // ------------------------------------------------------------------------------------------------ C05885 and C05886
    int runW119Iob()
    {
        const int checks0 = ::ga2test::counters().checks;
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const bool createFirst : {true, false})
                for (const uint32_t mask : kMasks)
                    for (const bool allocate : {false, true})
                    {
                        IobWorld world(createFirst);
                        GA2T_CHECK(world.ok);
                        if (!world.ok)
                            return counters().failures - before;
                        uint32_t used[32];
                        usedMask(used, mask, mask & 3u);
                        fillTable(used);
                        const uint32_t table = kData_Table_833980_t119;
                        if (!allocate)
                        {
                            const uint64_t raw = invoke<&use_iob_cnt>(world.env, guest, kAddr_use_iob_cnt);
                            unsigned expected = 0;
                            for (unsigned i = 0; i < 32u; ++i)
                                expected += ((mask >> i) & 1u) != 0u ? 1u : 0u;
                            GA2T_CHECK(static_cast<uint32_t>(raw) == expected);
                            if (guest)
                                GA2T_CHECK(raw == expected);
                            for (unsigned i = 0; i < 32u; ++i)
                                GA2T_CHECK(get32(table + 0x10u * i + 4u) == used[i]); // nothing written
                        }
                        else
                        {
                            const uint64_t raw = invoke<&new_iob>(world.env, guest, kAddr_new_iob);
                            int first = -1;
                            for (int i = 0; i < 32 && first < 0; ++i)
                                if (used[i] == 0u)
                                    first = i;
                            const uint32_t want = first < 0 ? 0u : table + 0x10u * static_cast<uint32_t>(first);
                            GA2T_CHECK(static_cast<uint32_t>(raw) == want);
                            if (guest)
                                GA2T_CHECK(raw == sxw(want));
                            for (int i = 0; i < 32; ++i)
                            {
                                const uint32_t entry = table + 0x10u * static_cast<uint32_t>(i);
                                GA2T_CHECK(get32(entry + 4u) == (i == first ? 0x10000000u : used[i]));
                                GA2T_CHECK(get32(entry) == 0xA0000000u + static_cast<uint32_t>(i));
                                GA2T_CHECK(get32(entry + 8u) == 0xB0000000u + static_cast<uint32_t>(i));
                                GA2T_CHECK(get32(entry + 0xCu) == 0xC0000000u + static_cast<uint32_t>(i));
                            }
                            GA2T_CHECK(get32(table + 0x204u) == 0x5A5A5A5Au);
                        }
                        world.checkAfter(createFirst);
                        if (guest)
                            GA2T_CHECK(world.env.ctx.pc == kReturn);
                    }
        note119("runW119Iob", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119Iob);

    namespace
    {
        constexpr uint32_t kTable = 0x00900000u, kObjects = 0x00910000u, kVtables = 0x00920000u;
        uint32_t objectAt(unsigned k) { return kObjects + 0x100u * k; }
        uint32_t vtableAt(unsigned k) { return kVtables + 0x100u * k; }
        int16_t adjustOf(unsigned k)
        {
            const int16_t values[4] = {0x20, -8, 0, 0x7ff0};
            return values[k % 4u];
        }
        uint32_t wordOf(unsigned k) { return (k & 1u) != 0u ? 0x80000001u + k : 0x11223340u + k; }
        void listEffect(unsigned, R5900Context *)
        {
            // the first call of the second scenario changes the link of the first node: the next link was read before the call
            if (stubs().seen.size() == 1u)
                put32(objectAt(0) + 4u, kTable + 0x20u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C00921
    int runW119KeyedList()
    {
        const int checks0 = ::ga2test::counters().checks;
        const int before = counters().failures;
        struct Case
        {
            unsigned count;
            std::vector<uint64_t> answers;
            unsigned calls;
            int winner; // -1: result 0
            bool relink;
        };
        const Case cases[] = {{0, {}, 0, -1, false},
                              {3, {0, 0, 0}, 3, -1, false},
                              {3, {0, 0x100000000ull, 0}, 2, 1, false},
                              {3, {0x8000000000000000ull}, 1, 0, false},
                              {4, {0, 0, 0, 7}, 4, 3, false},
                              {3, {0, 0, 5}, 3, 2, true},
                              {1, {0xffffffffffffffffull}, 1, 0, false}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_2badf0_t119, kTable);
                const uint32_t sentinel = kTable + 0x20u;
                put32(sentinel, c.count == 0u ? sentinel : objectAt(0) + 4u);
                for (unsigned k = 0; k < c.count; ++k)
                {
                    put32(objectAt(k), vtableAt(k));
                    put32(objectAt(k) + 4u, k + 1u < c.count ? objectAt(k + 1u) + 4u : sentinel);
                    put32(objectAt(k) + 0xCu, wordOf(k));
                    put16(vtableAt(k) + 0x30u, static_cast<uint16_t>(adjustOf(k)));
                    put32(vtableAt(k) + 0x34u, stubAddress(0));
                }
                stubs().results[0] = c.answers;
                if (c.relink)
                    stubs().effect = &listEffect;
                const uint64_t raw = invoke<&Common_FindKeyedListObject_C00921>(env, guest, kAddr_Common_FindKeyedListObject_C00921);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == c.calls);
                for (size_t k = 0; k < seen.size() && k < c.count; ++k)
                {
                    GA2T_CHECK(seen[k].a0 == sxw(objectAt(static_cast<unsigned>(k)) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(static_cast<unsigned>(k))))));
                    GA2T_CHECK(seen[k].sp == kStack - 0x20u - kCalloutGap);
                    GA2T_CHECK(seen[k].frame[0] == pattern(16u) && seen[k].frame[1] == pattern(17u) && seen[k].frame[2] == pattern(18u) &&
                               seen[k].frame[3] == kReturn);
                }
                const uint32_t want = c.winner < 0 ? 0u : wordOf(static_cast<unsigned>(c.winner));
                GA2T_CHECK(static_cast<uint32_t>(raw) == want);
                if (guest)
                    GA2T_CHECK(raw == sxw(want) && env.ctx.pc == kReturn);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) &&
                           get64(kStack - 0x10u) == pattern(18u) && get64(kStack - 8u) == kReturn);
            }
        note119("runW119KeyedList", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119KeyedList);

    // ------------------------------------------------------------------------------------------------ C00923
    int runW119KeyedSlot()
    {
        const int checks0 = ::ga2test::counters().checks;
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00930000u, kVtable = 0x00931000u;
        struct Case
        {
            uint64_t key;
            uint32_t keyWord;   // the word at table + 0x82C + 4 * (key & 0x1FF)
            bool hasObject;     // the slot word names the object (else 0)
            int16_t adjust;
            bool match;         // the key matches (the slot is looked at)
        };
        const Case cases[] = {{5u, 5u, true, 0x20, true},
                              {0x1ffu, 0x1ffu, true, -0x10, true},
                              {0x205u, 0x205u, true, 0, true},
                              {5u, 6u, true, 0x20, false},
                              {0x100000005ull, 5u, true, 0x20, false},
                              {0xffffffff80000005ull, 0x80000005u, true, -8, true},
                              {0x0000000080000005ull, 0x80000005u, true, 0x20, false},
                              {7u, 7u, false, 0, true},
                              {0x1234567800000207ull, 0u, true, 0x20, false},
                              {0u, 0u, true, 0x40, true}};
        const uint64_t kArg = 0xaabbccdd11223344ull, kAnswer = 0x1234567890abcdefull;
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_2badf0_t119, kTable);
                const uint32_t index = static_cast<uint32_t>(c.key) & 0x1ffu;
                put32(kTable + 0x82cu + 4u * index, c.keyWord);
                put32(kTable + 0x2cu + 4u * index, c.hasObject ? kObject : 0u);
                put32(kObject, kVtable);
                put16(kVtable + 0x38u, static_cast<uint16_t>(c.adjust));
                put32(kVtable + 0x3cu, stubAddress(1));
                stubs().results[1] = {kAnswer};
                const uint64_t raw = invoke<&Common_CallKeyedSlotObject_C00923>(env, guest, kAddr_Common_CallKeyedSlotObject_C00923,
                                                                                  uint64_t{0x7777000000001234ull}, c.key, kArg);
                const auto &seen = stubs().seen;
                const bool called = c.match && c.hasObject;
                GA2T_CHECK(seen.size() == (called ? 1u : 0u));
                uint64_t want = 0u;
                if (called)
                {
                    want = kAnswer;
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].stub == 1u);
                        GA2T_CHECK(seen[0].a0 == sxw(kObject + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(seen[0].a1 == kArg);
                        GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap && seen[0].frame[0] == kReturn);
                    }
                }
                else if (c.match)
                    want = sxw(kTable + 0x2cu + 4u * index); // the slot word is 0: v0 stays the slot's address
                GA2T_CHECK(raw == want);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        note119("runW119KeyedSlot", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119KeyedSlot);

    // ------------------------------------------------------------------------------------------------ C00113
    int runW119UpdateAll()
    {
        const int checks0 = ::ga2test::counters().checks;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00940000u, kNodes = 0x00950000u, kVt = 0x00951000u;
        struct Slot
        {
            unsigned slot;
            unsigned stub;
            uint32_t flag; // the skip word at base + 0xC30 + 4 * slot
            float factor;
            bool called;
        };
        const Slot slots[] = {{0, 0, 0, 1.5f, true}, {5, 3, 1, 2.0f, false}, {0x80, 1, 0, 0.375f, true}, {0xff, 2, 0, -3.25f, true}};
        const float kScale = 2.5f;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            for (const Slot &s : slots)
            {
                const uint32_t node = kNodes + 0x100u * s.slot;
                put32(kBase + 0x30u + 12u * s.slot, node + 0x1cu);
                put32(kBase + 0xc30u + 4u * s.slot, s.flag);
                put32(kBase + 0x1030u + 4u * s.slot, floatBitsOf(s.factor));
                const uint32_t vtable = kVt + 0x100u * s.stub; // the node's vtable: entry +0x10 (adjustment, function)
                put32(node + 8u, vtable);
                put32(node + 0x1cu, 0u);
                put32(node + 0x3cu, 0u);
                put16(vtable + 0x10u, static_cast<uint16_t>(0x10 * (s.stub + 1)));
                put32(vtable + 0x14u, stubAddress(s.stub));
            }
            (void)invoke<&Common_UpdateAllSlotLists_C00113>(env, guest, kAddr_Common_UpdateAllSlotLists_C00113, kScale, gptr<void>(kBase));
            const auto &seen = stubs().seen;
            unsigned expected = 0;
            for (const Slot &s : slots)
                expected += s.called ? 1u : 0u;
            GA2T_CHECK(seen.size() == expected);
            size_t at = 0;
            for (const Slot &s : slots)
            {
                if (!s.called)
                    continue;
                if (at >= seen.size())
                    break;
                const uint32_t node = kNodes + 0x100u * s.slot;
                GA2T_CHECK(seen[at].stub == s.stub);
                GA2T_CHECK(seen[at].a0 == sxw(node + 0x10u * (s.stub + 1)));
                GA2T_CHECK(seen[at].f12 == floatBitsOf(kScale * s.factor));
                GA2T_CHECK(seen[at].sp == kStack - 0x10u - 0x40u - kCalloutGap);
                ++at;
            }
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }
        note119("runW119UpdateAll", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119UpdateAll);
}
GA2_END_DISC_NS
