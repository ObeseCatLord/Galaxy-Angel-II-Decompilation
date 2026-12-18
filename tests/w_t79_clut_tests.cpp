// Art-free tests of C04667 (Axl_FindFreeSlotRun_C04667): hand-traced scenarios (free table, taken objects spanning several
// entries, wrap-around, full table, objects without the taken bit, a first index with upper register bits) and random
// tables against a model transliterated from the Ghidra reading of the function (a different control structure than the
// listing transcription in the native).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "test_support.h"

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
        constexpr uint32_t kObjects = 0x00c80000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }

        constexpr uint32_t tableAddr(uint32_t index) { return kData_Obj_7f96e8 + 0xcu + index * 16u; }

        // The table: entries[i] is an object number (0 = empty); taken objects have bit 16 of their first word set.
        struct Table
        {
            int begin, end;
            std::vector<uint32_t> entry; // index -> object number (0 empty, else 1..)
            std::vector<bool> taken;     // object number -> taken bit
        };

        uint32_t objAddr(uint32_t number) { return kObjects + number * 0x10u; }

        void install(const Table &t)
        {
            installArena();
            W16(kData_Obj_7f96e8 + 0x2008u, static_cast<uint16_t>(t.begin));
            W16(kData_Obj_7f96e8 + 0x200au, static_cast<uint16_t>(t.end));
            for (uint32_t n = 1; n < t.taken.size(); ++n)
                W32(objAddr(n), t.taken[n] ? 0x10000u | n : n);
            for (uint32_t i = 0; i < t.entry.size(); ++i)
                W32(tableAddr(i), t.entry[i] == 0 ? 0u : objAddr(t.entry[i]));
        }

        // The Ghidra reading (ints and longs as it types them); `at(i)` is the entry word of index i.
        int64_t modelFind(int64_t param1, int32_t param2, const Table &t)
        {
            auto at = [&](int64_t i) -> uint32_t { return R32(tableAddr(static_cast<uint32_t>(i))); };
            auto taken = [&](uint32_t ptr) { return (R32(ptr) & 0x10000u) != 0u; };
            const int32_t end = t.end, begin = t.begin;
            int32_t iVar8 = 0;
            int32_t iVar7 = static_cast<int32_t>(param1) << 4;
            for (;;)
            {
                int64_t lVar5;
                int32_t iVar2;
                for (;;)
                {
                    uint32_t puVar6 = at(iVar7 >> 4);
                    lVar5 = param1;
                    bool jumped = false;
                    while (puVar6 != 0u && taken(puVar6))
                    {
                        do
                        {
                            iVar2 = static_cast<int32_t>(lVar5) + 1;
                            lVar5 = iVar2;
                            iVar8 = iVar8 + 1;
                            iVar7 = iVar2 * 0x10;
                            if (end - param2 < lVar5)
                            {
                                iVar2 = end - iVar2;
                                jumped = true;
                                break;
                            }
                            if (end - begin <= iVar8)
                                return -1;
                        } while (puVar6 == at(iVar2));
                        if (jumped)
                            break;
                        puVar6 = at(iVar2);
                    }
                    if (!jumped)
                    {
                        iVar2 = static_cast<int32_t>(lVar5);
                        if (lVar5 <= end - param2)
                            break;
                        iVar2 = end - iVar2;
                    }
                    param1 = begin;
                    iVar8 = iVar8 + iVar2;
                    iVar7 = begin << 4;
                    if (end - begin <= iVar8)
                        return -1;
                }
                const int64_t lVar4 = iVar2 + param2;
                uint32_t puVar6 = 0u;
                param1 = lVar5;
                if (lVar5 < lVar4)
                {
                    const uint32_t puVar1 = at(iVar7 >> 4);
                    bool enter = false;
                    uint32_t uVar3 = 0;
                    if (puVar1 != 0u)
                    {
                        uVar3 = R32(puVar1);
                        puVar6 = puVar1;
                        enter = true;
                    }
                    else
                        param1 = iVar2 + 1;
                    for (;;)
                    {
                        if (!enter)
                        {
                            iVar8 = iVar8 + 1;
                            iVar7 = static_cast<int32_t>(param1);
                            if (lVar4 <= param1)
                                break;
                            const uint32_t p = at(iVar7);
                            if (p == 0u)
                            {
                                param1 = iVar7 + 1;
                                continue;
                            }
                            if (p == puVar6)
                            {
                                param1 = iVar7 + 1;
                                continue;
                            }
                            uVar3 = R32(p);
                            puVar6 = p;
                        }
                        enter = false;
                        if ((uVar3 & 0x10000u) != 0u)
                            break;
                        param1 = static_cast<int32_t>(param1) + 1;
                    }
                }
                iVar7 = static_cast<int32_t>(param1) << 4;
                if (param1 == lVar4)
                    return lVar5;
            }
        }

        int64_t run(int64_t first, int32_t n) { return Axl_FindFreeSlotRun_C04667(first, n); }

        void testScenarios()
        {
            {
                Table t{0, 8, std::vector<uint32_t>(16, 0), std::vector<bool>(4, false)};
                install(t);
                GA2T_CHECK(run(2, 3) == 2);
                GA2T_CHECK(run(0, 8) == 0);
                GA2T_CHECK(run(0, 9) == -1); // longer than the range: never fits, the wrap steps use the table up
                GA2T_CHECK(run(5, 3) == 5);
                GA2T_CHECK(run(7, 3) == 0); // 7 > end - n: wraps to the beginning
                GA2T_CHECK(run(8, 1) == 0);
            }
            {
                // objects 1 (entries 2 and 3) and 2 (entry 4 only... entries 3 and 4 differ): taken
                Table t{0, 8, {0, 0, 1, 2, 0, 0, 0, 0, 0, 0}, {false, true, true, false}};
                install(t);
                GA2T_CHECK(run(2, 2) == 4); // 2 and 3 are taken: first free run of two starts at 4
                GA2T_CHECK(run(0, 2) == 0);
                GA2T_CHECK(run(0, 3) == 4);
                GA2T_CHECK(run(1, 2) == 4);
                GA2T_CHECK(run(3, 4) == 4);
            }
            {
                // everything taken by one object: no run at all
                Table t{0, 6, {1, 1, 1, 1, 1, 1, 1, 1}, {false, true}};
                install(t);
                GA2T_CHECK(run(0, 1) == -1);
                GA2T_CHECK(run(3, 2) == -1);
                // two objects alternating: every entry taken, the step counter runs out
                Table t2{0, 6, {1, 2, 1, 2, 1, 2, 1, 2}, {false, true, true}};
                install(t2);
                GA2T_CHECK(run(0, 1) == -1);
            }
            {
                // a non-null object without the taken bit is usable: entries 1..2 hold object 1, entry 0 object 2 (taken)
                Table t{0, 6, {2, 1, 1, 0, 0, 0, 0, 0}, {false, false, true}};
                install(t);
                GA2T_CHECK(run(0, 2) == 1);
                GA2T_CHECK(run(0, 3) == 1);
                GA2T_CHECK(run(1, 4) == 1);
            }
            {
                // a nonzero begin: the wrap goes back to 2
                Table t{2, 8, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, std::vector<bool>(2, false)};
                install(t);
                GA2T_CHECK(run(7, 3) == 2);
                GA2T_CHECK(run(2, 3) == 2);
            }
            {
                // upper register bits of the first index: the signed 64 bit compare with end - n sees a huge index and takes
                // the wrap path (to the beginning); a negative index passes the compare and is returned as is when the run
                // before the table is free (those words are zero)
                Table t{0, 8, std::vector<uint32_t>(10, 0), std::vector<bool>(2, false)};
                install(t);
                GA2T_CHECK(run(static_cast<int64_t>(0x1200000003ll), 2) == 0);
                GA2T_CHECK(run(-1, 2) == -1);
                GA2T_CHECK(run(-1, 2) == modelFind(-1, 2, t));
                GA2T_CHECK(run(static_cast<int64_t>(0x1200000003ll), 2) == modelFind(static_cast<int64_t>(0x1200000003ll), 2, t));
            }
        }

        void testRandom()
        {
            Rng rng(667);
            for (uint32_t iter = 0; iter < 3000; ++iter)
            {
                const int begin = static_cast<int>(rng.below(4));
                const int span = 2 + static_cast<int>(rng.below(14));
                Table t;
                t.begin = begin;
                t.end = begin + span;
                const uint32_t objects = 1 + rng.below(5);
                t.taken.assign(objects + 1, false);
                for (uint32_t n = 1; n <= objects; ++n)
                    t.taken[n] = rng.below(3) != 0;
                t.entry.assign(t.end + 6, 0);
                for (uint32_t i = 0; i < t.entry.size();)
                {
                    const uint32_t len = 1 + rng.below(3);
                    const uint32_t obj = rng.below(3) == 0 ? 0u : 1 + rng.below(objects);
                    for (uint32_t k = 0; k < len && i < t.entry.size(); ++k, ++i)
                        t.entry[i] = obj;
                }
                const int n = 1 + static_cast<int>(rng.below(5));
                const int64_t first = begin + static_cast<int64_t>(rng.below(span + 1));
                install(t);
                const int64_t expect = modelFind(first, n, t);
                const int64_t got = run(first, n);
                if (got != expect)
                    std::fprintf(stderr, "C04667 iter %u begin %d end %d n %d first %lld: got %lld expect %lld\n", iter, t.begin, t.end, n,
                                 static_cast<long long>(first), static_cast<long long>(got), static_cast<long long>(expect));
                GA2T_CHECK(got == expect);
            }
        }
    } // namespace

    int runW79Clut()
    {
        const int before = counters().failures;
        testScenarios();
        testRandom();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW79Clut);
} // namespace tests
GA2_END_DISC_NS
