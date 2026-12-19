// t124 art-free tests (compiled once per disc): C04525 (release of the tail of a node list). The hook of the owner (jalr) is
// served by the stubs of w_t111_stub.h; each case runs as a guest entry through the call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "w_t111_stub.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kOwner = 0x00900000u;
        uint32_t nodeAt(unsigned k) { return 0x00910000u + 0x100u * k; }
        uint32_t childAt(unsigned k, unsigned j) { return 0x00920000u + 0x400u * k + 0x40u * j; }

        void emptyListHook(unsigned, size_t index)
        {
            if (index == 0u)
            {
                put32(kOwner + 0x10u, kOwner + 0x10u);
                put32(kOwner + 0x14u, kOwner + 0x10u);
            }
        }
    }

    int runW124ReleaseFromIndex()
    {
        const int before = counters().failures;
        struct Case
        {
            unsigned count;
            uint32_t index;
            int children[6];     // per node: -1 not flagged, else the number of children of a flagged node
            bool hook;
            uint32_t size;       // the word +0xc of every node
            bool emptyHook;      // the first hook call empties the list
            bool lastViaC04539;  // expectations of the end word use Common_C04539 (the last node is flagged)
        };
        const Case cases[] = {
            {4, 1, {-1, -1, -1, -1, -1, -1}, false, 0x40u, false, false},
            {4, 0, {-1, 2, 0, -1, -1, -1}, true, 0x40u, false, false},
            {5, 3, {-1, -1, -1, -1, 1, -1}, true, 0xfffff000u, false, false},
            {3, 2, {-1, -1, 1, -1, -1, -1}, true, 0x40u, false, true},
            {3, 5, {-1, 1, 1, -1, -1, -1}, true, 0x40u, false, false},
            {3, 3, {-1, 1, 1, -1, -1, -1}, true, 0x40u, false, false},
            {4, 1, {-1, -1, -1, -1, -1, -1}, true, 0x40u, true, false},
            {4, 2, {-1, 1, 3, 2, -1, -1}, true, 0x40u, false, true},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                const uint32_t head = kOwner + 0x10u;
                const uint32_t arg = 0xfffffff8u;
                std::memset(mem(kOwner), 0, 0x80);
                put32(kOwner + 0x18u, c.count);
                put32(kOwner + 0x28u, 0x1234u);
                put32(kOwner + 0x2cu, 0x10000u);
                put32(kOwner + 0x30u, 0xaaaau);
                put32(kOwner + 0x34u, 0xbbbbu);
                put32(kOwner + 0x38u, 0xccccu);
                put32(kOwner + 0x3cu, c.hook ? kStubAddr[0] : 0u);
                put32(kOwner + 0x40u, arg);
                put32(head, nodeAt(0u));
                put32(head + 4u, nodeAt(c.count - 1u));
                for (unsigned k = 0; k < c.count; ++k)
                {
                    const uint32_t n = nodeAt(k);
                    put32(n, k + 1u < c.count ? nodeAt(k + 1u) : head);
                    put32(n + 4u, k == 0u ? head : nodeAt(k - 1u));
                    put16(n + 8u, c.children[k] >= 0 ? 2u : 0u);
                    put32(n + 0xcu, c.size);
                    const uint32_t sentinel = n + 0x10u;
                    const int kids = c.children[k] < 0 ? 0 : c.children[k];
                    put32(sentinel, kids ? childAt(k, 0u) : sentinel);
                    put32(sentinel + 4u, kids ? childAt(k, static_cast<unsigned>(kids) - 1u) : sentinel);
                    for (int j = 0; j < kids; ++j)
                    {
                        const uint32_t ch = childAt(k, static_cast<unsigned>(j));
                        put32(ch, j + 1 < kids ? childAt(k, static_cast<unsigned>(j) + 1u) : sentinel);
                        put32(ch + 4u, j == 0 ? sentinel : childAt(k, static_cast<unsigned>(j) - 1u));
                        put16(ch + 8u, 0u);
                        put32(ch + 0xcu, 0x20u);
                    }
                }
                if (c.emptyHook)
                    hook() = &emptyListHook;
                const bool found = c.index < c.count;
                const uint32_t released = found ? c.count - 1u - c.index : 0u;
                // what the walk visits: nodes index+1 .. count-1, each after its children
                std::vector<uint32_t> expectCalls;
                for (uint32_t k = c.index + 1u; found && k < c.count; ++k)
                {
                    const int kids = c.children[k] < 0 ? 0 : c.children[k];
                    for (int j = 0; j < kids; ++j)
                        expectCalls.push_back(childAt(k, static_cast<unsigned>(j)));
                    expectCalls.push_back(nodeAt(k));
                }
                // the end of the last node that stays, computed before the run (Common_C04539 follows the child list of a flagged node)
                uint32_t expectEnd = 0u;
                if (found)
                {
                    const uint32_t last = nodeAt(c.index);
                    expectEnd = c.lastViaC04539
                                    ? static_cast<uint32_t>(Common_C04539(kOwner, gptr<void>(get32(last + 0x14u))))
                                    : last + c.size;
                }
                if (guest)
                {
                    set(ctx, 4u, 0x0000123400000000ull | kOwner);
                    set(ctx, 5u, 0xabcd000000000000ull | c.index);
                    ctx.pc = kAddr_Axl_ReleaseNodesFromIndex_C04525;
                    ::ga2::abi::callin<&Axl_ReleaseNodesFromIndex_C04525, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Axl_ReleaseNodesFromIndex_C04525(0x0000123400000000ull | kOwner, c.index);
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                const auto &r = recs();
                const size_t expectedCalls = c.hook ? expectCalls.size() : 0u;
                GA2T_CHECK(r.size() == expectedCalls);
                for (size_t i = 0; i < r.size() && i < expectCalls.size(); ++i)
                {
                    GA2T_CHECK(r[i].a0 == 0u && r[i].a1 == sx(expectCalls[i]) && r[i].a2 == sx(arg));
                    GA2T_CHECK(r[i].sp < kStack57 - 0x40u);
                }
                // the frame: s0 .. s5 at +0 .. +0x28, ra at +0x30 of 0x40 bytes
                for (unsigned i = 0; i < 6u; ++i)
                    GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                GA2T_CHECK(get64(kStack57 - 0x40u + 0x30u) == kReturn);
                if (!found)
                {
                    // nothing changes
                    GA2T_CHECK(get32(kOwner + 0x18u) == c.count && get32(kOwner + 0x30u) == 0xaaaau && get32(head) == nodeAt(0u));
                    GA2T_CHECK(get32(nodeAt(c.count - 1u)) == head);
                    continue;
                }
                GA2T_CHECK(get32(kOwner + 0x18u) == c.count - released);
                if (c.emptyHook)
                {
                    GA2T_CHECK(get32(kOwner + 0x30u) == 0x1234u && get32(kOwner + 0x34u) == 0x1234u && get32(kOwner + 0x38u) == 0u);
                    continue;
                }
                // the list now ends at the kept node
                GA2T_CHECK(get32(nodeAt(c.index)) == head && get32(head + 4u) == nodeAt(c.index));
                GA2T_CHECK(get32(head) == nodeAt(0u));
                GA2T_CHECK(get32(kOwner + 0x30u) == nodeAt(0u) && get32(kOwner + 0x34u) == expectEnd);
                const uint32_t first = nodeAt(0u);
                const uint32_t span = first < expectEnd ? expectEnd - first : 0x10000u - (first - expectEnd);
                GA2T_CHECK(get32(kOwner + 0x38u) == span);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124ReleaseFromIndex);
} // namespace tests
GA2_END_DISC_NS
