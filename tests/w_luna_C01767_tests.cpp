// Synthetic guest-memory tests for C01767's miss, matching-ID, and mapped-result paths.
#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00c00000u;
        constexpr uint32_t kCols = 0x00c01000u;
        constexpr uint32_t kCells = 0x00c02000u;
        constexpr uint32_t kHeads = 0x00c10000u;
        constexpr uint32_t kNodes = 0x00c20000u;
        constexpr uint32_t kPayloadA = 0x00c40000u;
        constexpr uint32_t kPayloadB = 0x00c40100u;
        constexpr uint32_t kPayloadMiss = 0x00c40200u;
        constexpr uint32_t kPayloadSecond = 0x00c40300u;
        constexpr uint32_t kPointA = 0x00c50000u;
        constexpr uint32_t kPointB = 0x00c50020u;
        constexpr uint32_t kOut = 0x00c50040u;

        void w32(uint32_t addr, uint32_t v) { std::memcpy(mem(addr), &v, 4); }
        void wf(uint32_t addr, float v) { std::memcpy(mem(addr), &v, 4); }
        uint32_t r32(uint32_t addr) { uint32_t v; std::memcpy(&v, mem(addr), 4); return v; }
        void setTri(uint32_t p, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t id)
        {
            wf(p, x0); wf(p + 8, y0); wf(p + 0x10, x1); wf(p + 0x18, y1); wf(p + 0x20, x2); wf(p + 0x28, y2);
            w32(p + 0x3c, id);
        }
        void setList(uint32_t x, uint32_t y, uint32_t payload)
        {
            const uint32_t head = kHeads + (x * 32u + y) * 0x10u;
            const uint32_t cell = kCells + x * 0x200u + y * 8u;
            const uint32_t node = kNodes + (x * 32u + y) * 0x100u;
            w32(cell + 4, head);
            if (payload == 0u) { w32(head, head); return; }
            w32(head, node); w32(node, head); w32(node + 8, payload);
        }
        void setListTwo(uint32_t x, uint32_t y, uint32_t first, uint32_t second)
        {
            const uint32_t head = kHeads + (x * 32u + y) * 0x10u;
            const uint32_t cell = kCells + x * 0x200u + y * 8u;
            const uint32_t node0 = kNodes + (x * 32u + y) * 0x100u;
            const uint32_t node1 = node0 + 0x20u;
            w32(cell + 4, head);
            w32(head, node0);
            w32(node0, node1); w32(node0 + 8, first);
            w32(node1, head); w32(node1 + 8, second);
        }
        void setup()
        {
            installArena();
            installContext().r[29] = _mm_cvtsi32_si128(0x01fc0000);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t colOff = 0x14;
#else
            constexpr uint32_t colOff = 0x1c;
#endif
            w32(kSelf + 4, 16); w32(kSelf + 8, 24);
            w32(kSelf + 0x0c, 16); w32(kSelf + 0x10, 24);
            w32(kSelf + colOff, kCols);
            for (uint32_t x = 0; x < 32; ++x)
            {
                w32(kCols + x * 4, kCells + x * 0x200u);
                for (uint32_t y = 0; y < 32; ++y) setList(x, y, 0);
            }
            wf(kPointA, 10000); wf(kPointA + 4, 11); wf(kPointA + 8, 10000); wf(kPointA + 12, 12);
            wf(kPointB, 18000); wf(kPointB + 4, 21); wf(kPointB + 8, 18000); wf(kPointB + 12, 22);
            wf(kOut, -1); wf(kOut + 4, -2); wf(kOut + 8, -3); wf(kOut + 12, -4);
            setTri(kPayloadA, 0, 0, 100, 0, 0, 100, 7);
            setTri(kPayloadB, 15, 15, 25, 15, 15, 25, 7);
            setList(2, 2, kPayloadA);
            setList(3, 3, 0);
        }
        void testPaths()
        {
            setup();
            // A resolves, but B does not: zero and the second point are copied.
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 0u);
            GA2T_CHECK(r32(kOut) == 0x468ca000u);
#if !GA2_FAMILY_IS(A)
            GA2T_CHECK(r32(kOut + 12) == 0x41b00000u);
#else
            GA2T_CHECK(r32(kOut + 12) == 0xc0800000u);
#endif

            // A miss also returns zero and copies B, even though B now has a hit.
            setList(2, 2, 0);
            setList(3, 3, kPayloadB);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 0u);

            // An ID of -1 on A terminates before the second search; -1 on B also fails.
            setList(2, 2, kPayloadA);
            w32(kPayloadA + 0x3c, 0xffffffffu);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 0u);
            w32(kPayloadA + 0x3c, 7u);
            w32(kPayloadB + 0x3c, 0xffffffffu);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 0u);
            w32(kPayloadB + 0x3c, 7u);

            // Equal IDs copy B and return one.
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 1u);
            GA2T_CHECK(r32(kOut) == 0x468ca000u);

            // Asymmetric IDs verify the lookup index is idA * stride + idB.
            setTri(kPayloadB, 15, 15, 25, 15, 15, 25, 9);
            setList(2, 2, kPayloadA);
            setList(3, 3, kPayloadB);
#if GA2_FAMILY_IS(A)
            constexpr uint32_t strideOff = 0x0c, pairOff = 0x20, recordOff = 0x10;
#else
            constexpr uint32_t strideOff = 0x14, pairOff = 0x28, recordOff = 0x18;
#endif
            w32(kSelf + strideOff, 16);
            w32(kSelf + pairOff, 0x00c60000u);
            w32(kSelf + recordOff, 0x00c61000u);
            // idA * stride + idB -> byte 3. The transposed entry points at record 4.
            std::memcpy(mem(0x00c60000u + 7u * 16u + 9u), "\x03", 1);
            std::memcpy(mem(0x00c60000u + 9u * 16u + 7u), "\x04", 1);
            wf(0x00c61000u + 3u * 0x40u + 0x30u, 1.25f);
            wf(0x00c61000u + 3u * 0x40u + 0x34u, -2.5f);
            wf(0x00c61000u + 3u * 0x40u + 0x38u, 0.5f);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 1u);
            GA2T_CHECK(r32(kOut) == 0x449c4000u);
            GA2T_CHECK(r32(kOut + 4) == 0xc51c4000u);
            GA2T_CHECK(r32(kOut + 8) == 0x43fa0000u);

            // A first candidate miss must advance to the later matching payload.
            setTri(kPayloadMiss, 200, 200, 300, 200, 200, 300, 4);
            setListTwo(2, 2, kPayloadMiss, kPayloadA);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 1u);
            GA2T_CHECK(r32(kOut) == 0x449c4000u);

            // If both candidates contain A, the first node's ID chooses the mapping.
            setTri(kPayloadSecond, 0, 0, 100, 0, 0, 100, 8);
            setListTwo(2, 2, kPayloadA, kPayloadSecond);
            std::memcpy(mem(0x00c60000u + 8u * 16u + 9u), "\x04", 1);
            wf(0x00c61000u + 4u * 0x40u + 0x30u, 2.0f);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 1u);
            GA2T_CHECK(r32(kOut) == 0x449c4000u); // first ID 7 selects record 3, not record 4

#if !GA2_FAMILY_IS(A)
            // LQ/SQ ignore the low four address bits on both input and output pointers.
            w32(kPayloadA + 0x3c, 0xffffffffu);
            setList(2, 2, kPayloadA);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut + 8u), gptr<float>(kPointA), gptr<float>(kPointB + 4u)) == 0u);
            GA2T_CHECK(r32(kOut + 0u) == 0x468ca000u);
            GA2T_CHECK(r32(kOut + 4u) == 0x41a80000u);
            GA2T_CHECK(r32(kOut + 8u) == 0x468ca000u);
            GA2T_CHECK(r32(kOut + 12u) == 0x41b00000u);
            w32(kPayloadA + 0x3c, 7u);

            // The family C (Eigou 1) and family B layouts clamp upper bounds before lower bounds.
            setup();
            wf(kPointA, 1000000); wf(kPointA + 8, -500000);
            setTri(kPayloadA, -2000, -2000, 2000, -2000, 0, 2000, 7);
            setList(15, 0, kPayloadA);
            setList(3, 3, kPayloadB);
            GA2T_CHECK(Game_ResolveGridTransition_C01767(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB)) == 1u);
#endif
        }
    }

    int runWLunaC01767()
    {
        const int before = counters().failures;
        testPaths();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWLunaC01767);
}
GA2_END_DISC_NS
