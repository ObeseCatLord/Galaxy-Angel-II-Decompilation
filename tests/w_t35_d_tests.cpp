// Tests of the wave t35 natives, part d: list position search (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kOffSize = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffSize = 0x9eu;
#else
        constexpr uint32_t kOffSize = 0x5eu;
#endif
        constexpr uint32_t kSelf = 0x00170000u, kList = 0x00171000u, kNode0 = 0x00172000u, kOut = 0x00173000u;
        uint32_t nodeAddr(int i) { return kNode0 + static_cast<uint32_t>(i) * 0x100u; }

        struct NodeDef { uint16_t type; int16_t size; };

        void buildList(const NodeDef *defs, int count, uint32_t base)
        {
            installArena();
            at<uint32_t>(kSelf + 4) = kList;
            at<uint32_t>(kSelf + 0x10) = base;
            const uint32_t sentinel = kList + 0x10;
            at<uint32_t>(kList + 0x18) = static_cast<uint32_t>(count);
            at<uint32_t>(sentinel) = nodeAddr(0);
            at<uint32_t>(sentinel + 4) = nodeAddr(count - 1);
            for (int i = 0; i < count; ++i)
            {
                const uint32_t n = nodeAddr(i);
                at<uint32_t>(n) = i + 1 < count ? nodeAddr(i + 1) : sentinel;
                at<uint32_t>(n + 4) = i > 0 ? nodeAddr(i - 1) : sentinel;
                at<uint16_t>(n + 0xa) = defs[i].type;
                at<int16_t>(n + kOffSize) = defs[i].size;
            }
            at<uint32_t>(kOut) = 0x11111111u;
            at<uint32_t>(kOut + 4) = 0x22222222u;
        }

        // expected: node index (-1: no node), index word, position word (0xffffffff: words untouched)
        using FindFn = gptr<void> (*)(gptr<void>, int64_t, uint64_t, uint64_t);
        FindFn g_fn = &Game_FindListNodeByPosition_C04001;
        void expectCase(int64_t n, int node, uint32_t index, uint32_t pos, int line)
        {
            at<uint32_t>(kOut) = 0x11111111u;
            at<uint32_t>(kOut + 4) = 0x22222222u;
            const gptr<void> r = g_fn(gptr<void>(kSelf), n, kOut, kOut + 4);
            check(r.addr == (node < 0 ? 0u : nodeAddr(node)), "node", GA2_DISC_NAME, line);
            check(at<uint32_t>(kOut) == (pos == 0xffffffffu ? 0x11111111u : index), "index word", GA2_DISC_NAME, line);
            check(at<uint32_t>(kOut + 4) == (pos == 0xffffffffu ? 0x22222222u : pos), "position word", GA2_DISC_NAME, line);
        }
    } // namespace

    int runW35ListPosition()
    {
        const int before = counters().failures;
        const NodeDef defs[6] = {{1, 2}, {0, 77}, {2, 55}, {1, -1}, {5, 99}, {3, 12}};
        // weights 2 0 1 -1 0 1; the front positions are 0 3 4 6 6 7; base 10 + 6 - 1 = total 15, half 7
        buildList(defs, 6, 10);
        gptr<void> self(kSelf);
        (void)self;
        expectCase(0, 0, 0, 0, __LINE__);
        expectCase(-5, 0, 0, 0, __LINE__);
        expectCase(-0x100000000ll, 0, 0, 0, __LINE__);   // not positive as a 64-bit value although its low word is 0
        expectCase(1, 1, 1, 3, __LINE__);
        expectCase(2, 1, 1, 3, __LINE__);
        expectCase(3, 1, 1, 3, __LINE__);
        expectCase(4, 2, 2, 4, __LINE__);
        expectCase(5, 3, 3, 6, __LINE__);
        expectCase(6, 3, 3, 6, __LINE__);
        // from the back (n >= 7): the node after the covering one, index + 1, position + 1
        expectCase(7, -1, 0, 0xffffffffu, __LINE__);      // walks off the front
        expectCase(8, 1, 1, 10, __LINE__);
        expectCase(9, 1, 1, 10, __LINE__);
        expectCase(10, 1, 1, 10, __LINE__);
        expectCase(11, 2, 2, 11, __LINE__);
        expectCase(12, 3, 3, 13, __LINE__);
        expectCase(13, 3, 3, 13, __LINE__);
        expectCase(14, 5, 5, 14, __LINE__);
        expectCase(15, -1, 0, 0xffffffffu, __LINE__);     // n == total
        expectCase(1000, -1, 0, 0xffffffffu, __LINE__);
        expectCase(0x100000001ll, -1, 0, 0xffffffffu, __LINE__);  // low word 1, but the whole value is large
        // optional outputs
        {
            buildList(defs, 6, 10);
            const gptr<void> r = Game_FindListNodeByPosition_C04001(gptr<void>(kSelf), 11, 0, kOut + 4);
            GA2T_CHECK(r.addr == nodeAddr(2) && at<uint32_t>(kOut) == 0x11111111u && at<uint32_t>(kOut + 4) == 11u);
            buildList(defs, 6, 10);
            const gptr<void> r2 = Game_FindListNodeByPosition_C04001(gptr<void>(kSelf), 11, kOut, 0);
            GA2T_CHECK(r2.addr == nodeAddr(2) && at<uint32_t>(kOut) == 2u && at<uint32_t>(kOut + 4) == 0x22222222u);
            buildList(defs, 6, 10);
            const gptr<void> r3 = Game_FindListNodeByPosition_C04001(gptr<void>(kSelf), 2, 0, 0);
            GA2T_CHECK(r3.addr == nodeAddr(1));
            buildList(defs, 6, 10);
            const gptr<void> r4 = Game_FindListNodeByPosition_C04001(gptr<void>(kSelf), 0, kOut, 0);
            GA2T_CHECK(r4.addr == nodeAddr(0) && at<uint32_t>(kOut) == 0u && at<uint32_t>(kOut + 4) == 0x22222222u);
        }
        // total 35 (base 30), half 17: n = 16 searches from the front and runs off the end of the list
        buildList(defs, 6, 30);
        expectCase(16, -1, 0, 0xffffffffu, __LINE__);
        // a count of zero: nothing, outputs untouched
        {
            buildList(defs, 6, 10);
            at<uint32_t>(kList + 0x18) = 0u;
            expectCase(0, -1, 0, 0xffffffffu, __LINE__);
            expectCase(3, -1, 0, 0xffffffffu, __LINE__);
        }
        // searching from the back and covering the last node gives nothing (index not below the last)
        {
            const NodeDef big[6] = {{1, 2}, {0, 77}, {2, 55}, {1, -1}, {5, 99}, {1, 10}};
            buildList(big, 6, 30);
            expectCase(34, -1, 0, 0xffffffffu, __LINE__);
            expectCase(26, -1, 0, 0xffffffffu, __LINE__);
            // 25 is not above start 25 of the last node: the walk goes on to node 4 (start 24 < 25)
            expectCase(25, 5, 5, 25, __LINE__);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ListPosition);

    int runW35PrevListPosition()
    {
        const int before = counters().failures;
        g_fn = &Game_FindPrevListNodeByPosition_C04000;
        const NodeDef defs[6] = {{1, 2}, {0, 77}, {2, 55}, {1, -1}, {5, 99}, {3, 12}};
        // total 15, half 7, weights 2 0 1 -1 0 1 (see runW35ListPosition)
        buildList(defs, 6, 10);
        // n at or beyond the total: the last node, its index and the total less its weight
        expectCase(15, 5, 5, 14, __LINE__);
        expectCase(1000, 5, 5, 14, __LINE__);
        expectCase(0x100000001ll, 5, 5, 14, __LINE__);
        // not positive: nothing
        expectCase(0, -1, 0, 0xffffffffu, __LINE__);
        expectCase(-5, -1, 0, 0xffffffffu, __LINE__);
        expectCase(-0x100000000ll, -1, 0, 0xffffffffu, __LINE__);
        // from the front (n < 7): the node before the covering one, its index and start
        expectCase(1, -1, 0, 0xffffffffu, __LINE__);
        expectCase(2, 0, 0, 0, __LINE__);
        expectCase(3, 1, 1, 3, __LINE__);
        expectCase(4, 1, 1, 3, __LINE__);
        expectCase(5, 3, 3, 6, __LINE__);
        expectCase(6, 4, 4, 6, __LINE__);
        // from the back
        expectCase(7, -1, 0, 0xffffffffu, __LINE__);
        expectCase(8, -1, 0, 0xffffffffu, __LINE__);
        expectCase(9, 0, 0, 7, __LINE__);
        expectCase(10, 1, 1, 10, __LINE__);
        expectCase(11, 1, 1, 10, __LINE__);
        expectCase(12, 3, 3, 13, __LINE__);
        expectCase(13, 4, 4, 13, __LINE__);
        expectCase(14, 4, 4, 13, __LINE__);
        // optional outputs
        {
            buildList(defs, 6, 10);
            const gptr<void> r = Game_FindPrevListNodeByPosition_C04000(gptr<void>(kSelf), 14, 0, kOut + 4);
            GA2T_CHECK(r.addr == nodeAddr(4) && at<uint32_t>(kOut) == 0x11111111u && at<uint32_t>(kOut + 4) == 13u);
            buildList(defs, 6, 10);
            const gptr<void> r2 = Game_FindPrevListNodeByPosition_C04000(gptr<void>(kSelf), 14, kOut, 0);
            GA2T_CHECK(r2.addr == nodeAddr(4) && at<uint32_t>(kOut) == 4u && at<uint32_t>(kOut + 4) == 0x22222222u);
            buildList(defs, 6, 10);
            const gptr<void> r3 = Game_FindPrevListNodeByPosition_C04000(gptr<void>(kSelf), 3, 0, 0);
            GA2T_CHECK(r3.addr == nodeAddr(1) && at<uint32_t>(kOut) == 0x11111111u);
            buildList(defs, 6, 10);
            const gptr<void> r4 = Game_FindPrevListNodeByPosition_C04000(gptr<void>(kSelf), 99, kOut, 0);
            GA2T_CHECK(r4.addr == nodeAddr(5) && at<uint32_t>(kOut) == 5u && at<uint32_t>(kOut + 4) == 0x22222222u);
            buildList(defs, 6, 10);
            const gptr<void> r5 = Game_FindPrevListNodeByPosition_C04000(gptr<void>(kSelf), 99, 0, kOut + 4);
            GA2T_CHECK(r5.addr == nodeAddr(5) && at<uint32_t>(kOut) == 0x11111111u && at<uint32_t>(kOut + 4) == 14u);
        }
        // total 35, half 17: n = 16 runs off the end of the list from the front
        buildList(defs, 6, 30);
        expectCase(16, -1, 0, 0xffffffffu, __LINE__);
        // count zero
        buildList(defs, 6, 10);
        at<uint32_t>(kList + 0x18) = 0u;
        expectCase(3, -1, 0, 0xffffffffu, __LINE__);
        expectCase(100, -1, 0, 0xffffffffu, __LINE__);
        g_fn = &Game_FindListNodeByPosition_C04001;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35PrevListPosition);
} // namespace tests
GA2_END_DISC_NS
