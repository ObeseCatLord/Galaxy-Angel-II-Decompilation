// t140: art-free tests of the C00090 forwarding wrappers C02371, C06953, C06960, C02955 (src/game/w_t140_modelcol.cpp). Each runs as a
// guest entry (call-in thunk) and as a C++ call, over a handle table world as in tests/w_t131_common_tests.cpp: the observed effects
// are the notification stub calls of the queued nodes, the frames (wrapper 0x10 with ra at +0, C00090's 0x30 below it) and the
// preserved registers. The stub table is restored by Env, g_env by EnvGuard on every path.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "w_t128_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kNodes = 0x00930000u, kSelfObj = 0x00950000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }

        // handle table: slots 4 .. 7 hold node 0 (a tree: root -> n1, n2; n1 -> n3), node 2, nothing, node 3; generations 0x51 .. 0x54
        void world()
        {
            put32(kData_Word_C00090_HandleTable_t131, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 0x3cu, 0u);
                put32(objectOf(i) + 8u, kVt);
                put32(nodeOf(i) + 0x3cu, 0u);
                put32(nodeOf(i) + 0x30u, ((0x40u + i) << 16) | i);
                put32(nodeOf(i), 0u);
                put32(nodeOf(i) + 0x10u, 0u);
                put32(nodeOf(i) + 0x1cu, 0u);
            }
            const uint32_t slotNode[4] = {nodeOf(0), nodeOf(2), 0u, nodeOf(3)};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * (4u + i), slotNode[i]);
                put32(kGen + 4u * (4u + i), 0x51u + i);
            }
            put32(nodeOf(0) + 0x10u, nodeOf(1));
            put32(nodeOf(1), nodeOf(2));
            put32(nodeOf(1) + 0x10u, nodeOf(3));
            stubs().results[0] = {0x55u};
        }

        struct Case
        {
            uint32_t handle;
            std::vector<uint32_t> expect; // node indices, in visiting order
        };

        template <auto Fn>
        int runForward(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            const auto h = [](uint32_t gen, uint32_t index) { return (gen << 16) | index; };
            const std::vector<Case> cases = {
                {h(0x51u, 4u), {3u, 1u, 2u, 0u}}, {h(0x52u, 5u), {2u}}, {h(0x54u, 7u), {3u}},
                {h(0x53u, 6u), {}},               {h(0x5au, 4u), {}},   {0u, {}},
            };
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    world();
                    for (uint32_t o = 0; o < 0x60u; o += 4u)
                        put32(kSelfObj + o, 0x31310000u + o);
                    put32(kSelfObj + 0x30u, c.handle);
                    // a0 with garbage in the upper half: the callee takes the low word
                    invoke<Fn>(env, guest, entry, gptr<void>(kSelfObj));
                    std::vector<uint32_t> got;
                    for (const auto &s : stubs().seen)
                        got.push_back(static_cast<uint32_t>(s.a0));
                    std::vector<uint32_t> want;
                    for (uint32_t n : c.expect)
                        want.push_back(objectOf(n) + 0x20u);
                    GA2T_CHECK(got == want);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        bool seen = false;
                        for (uint32_t n : c.expect)
                            seen = seen || n == i;
                        GA2T_CHECK(get32(objectOf(i) + 0x3cu) == (seen ? 2u : 0u));
                    }
                    // wrapper frame 0x10: ra at +0; C00090's frame 0x30 below it: handle words +0/+4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(get32(kStack - 0x40u) == c.handle && get32(kStack - 0x3cu) == c.handle);
                    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) &&
                               get64(kStack - 0x20u) == pattern(18) && get64(kStack - 0x18u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
    }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW140ForwardC02371() { return runForward<&Game_ForwardQueueTreeOfWord30_C02371>(kAddr_Game_ForwardQueueTreeOfWord30_C02371); }
    GA2T_REGISTER(runW140ForwardC02371);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW140ForwardC06953() { return runForward<&Game_ForwardQueueTreeOfWord30_C06953>(kAddr_Game_ForwardQueueTreeOfWord30_C06953); }
    GA2T_REGISTER(runW140ForwardC06953);
    int runW140ForwardC06960() { return runForward<&Game_ForwardQueueTreeOfWord30_C06960>(kAddr_Game_ForwardQueueTreeOfWord30_C06960); }
    GA2T_REGISTER(runW140ForwardC06960);
#endif
    int runW140ForwardC02955() { return runForward<&Game_ForwardQueueTreeOfWord30_C02955>(kAddr_Game_ForwardQueueTreeOfWord30_C02955); }
    GA2T_REGISTER(runW140ForwardC02955);
}
GA2_END_DISC_NS
