// t121: art-free test of C04523 (Axl_MakeRoomInRing_C04523, src/axl/w_t121_axl.cpp). The owner is a node ring built in guest memory
// (list head +0x10, nodes of 0x100 bytes at their own ring addresses); the hook at +0x3c is a stub that records every released node.
// The expected result and the expected calls of Axl_ReleaseNodesInRange_C04522 (lo, hi) of every case are worked out by hand from the
// listing; the expected memory is made by running C04522 itself with those arguments on the same starting image, so a wrong lo or hi
// shows as a different set of released nodes. Each case runs as a guest entry (call-in thunk) and as a C++ call.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kB = 0x00920000u, kBufSize = 0x1000u;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        struct Call
        {
            uint64_t lo, hi;
        };
        struct Case
        {
            const char *name;
            std::vector<uint32_t> nodes; // node addresses in list order
            uint32_t first, end, span;   // words +0x30, +0x34, +0x38
            uint32_t guard;              // word +0x24
            uint64_t size;
            int32_t result;
            std::vector<Call> calls;
        };

        void build(const Case &c)
        {
            for (uint32_t o = 0; o < 0x80u; o += 4u)
                put32(kSelf + o, 0u);
            const uint32_t head = kSelf + 0x10u;
            put32(kSelf + 0x24u, c.guard);
            put32(kSelf + 0x28u, kB);
            put32(kSelf + 0x2cu, kBufSize);
            put32(kSelf + 0x30u, c.first);
            put32(kSelf + 0x34u, c.end);
            put32(kSelf + 0x38u, c.span);
            put32(kSelf + 0x3cu, stubAddress(1)); // the hook
            put32(kSelf + 0x40u, 0x1234u);
            put32(head, c.nodes.empty() ? head : c.nodes.front());
            put32(head + 4u, c.nodes.empty() ? head : c.nodes.back());
            put32(kSelf + 0x18u, static_cast<uint32_t>(c.nodes.size()));
            for (size_t i = 0; i < c.nodes.size(); ++i)
            {
                const uint32_t n = c.nodes[i];
                put32(n, i + 1 < c.nodes.size() ? c.nodes[i + 1] : head);
                put32(n + 4u, i == 0 ? head : c.nodes[i - 1]);
                put32(n + 8u, 0u);
                put32(n + 0xcu, 0x100u);
            }
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x80u);
            all.insert(all.end(), mem(kB), mem(kB) + kBufSize + 0x10u);
            return all;
        }
    }

    int runW121MakeRoomInRing()
    {
        const int before = counters().failures;
        const uint32_t B = kB;
        const std::vector<uint32_t> normal = {B + 0x100u, B + 0x300u, B + 0x500u, B + 0x700u, B + 0x900u, B + 0xb00u};
        const std::vector<uint32_t> wrapped = {B + 0xe00u, B + 0xf00u, B + 0x100u, B + 0x300u};
        const uint32_t nFirst = B + 0x100u, nEnd = B + 0xc00u, nSpan = 0xb00u;
        const uint32_t wFirst = B + 0xe00u, wEnd = B + 0x400u, wSpan = 0x600u;
        const uint32_t bufEnd = B + kBufSize;
        const std::vector<Case> cases = {
            // first < end (the used part does not wrap): the room after the end up to the buffer end is free; a longer request wraps to
            // the start and the nodes from first up to the wrapped end are released
            {"no span", normal, nFirst, nEnd, 0u, 0u, 0x300u, 1, {}},
            {"size zero", normal, nFirst, nEnd, nSpan, 0u, 0u, 1, {}},
            {"low word of size zero, first == end", normal, nEnd, nEnd, nSpan, 0u, 0x100000000ull, 1, {}},
            {"low word of size zero", normal, nFirst, nEnd, nSpan, 0u, 0x100000000ull, 1, {}},
            {"fits", normal, nFirst, nEnd, nSpan, 0u, 0x300u, 1, {}},
            {"fits, upper bits of size", normal, nFirst, nEnd, nSpan, 0u, 0xdead000000000300ull, 1, {}},
            {"fits exactly", normal, nFirst, nEnd, nSpan, 0u, 0x400u, 1, {}},
            {"wrapped end before first", normal, nFirst, nEnd, nSpan, B + 0x180u, 0x480u, 1, {}},
            {"wraps, releases", normal, nFirst, nEnd, nSpan, 0u, 0x600u, 1, {{nFirst, B + 0x200u}}},
            {"wraps, releases (upper bits of size)", normal, nFirst, nEnd, nSpan, 0u, 0x5555000100000600ull, 1, {{nFirst, B + 0x200u}}},
            {"wraps further", normal, nFirst, nEnd, nSpan, 0u, 0x800u, 1, {{nFirst, B + 0x400u}}},
            {"guard below first", normal, nFirst, nEnd, nSpan, B + 0x50u, 0x600u, 1, {{nFirst, B + 0x200u}}},
            {"guard inside", normal, nFirst, nEnd, nSpan, B + 0x180u, 0x600u, 0, {}},
            {"guard at first", normal, nFirst, nEnd, nSpan, nFirst, 0x600u, 0, {}},
            {"guard at the wrapped end", normal, nFirst, nEnd, nSpan, B + 0x200u, 0x600u, 1, {{nFirst, B + 0x200u}}},
            {"guard beyond", normal, nFirst, nEnd, nSpan, B + 0x700u, 0x600u, 1, {{nFirst, B + 0x200u}}},
            // first > end (the used part wraps): the gap between end and first is free
            {"wrapped part, room", wrapped, wFirst, wEnd, wSpan, 0u, 0x200u, 1, {}},
            {"wrapped part, exactly up to first", wrapped, wFirst, wEnd, wSpan, 0u, 0xa00u, 1, {}},
            {"wrapped part, releases", wrapped, wFirst, wEnd, wSpan, 0u, 0xb00u, 1, {{wFirst, B + 0xf00u}}},
            {"wrapped part, upper bits of size", wrapped, wFirst, wEnd, wSpan, 0u, 0x7777000000000b00ull, 1, {{wFirst, B + 0xf00u}}},
            {"wrapped part, guard inside", wrapped, wFirst, wEnd, wSpan, B + 0xe80u, 0xb00u, 0, {}},
            {"wrapped part, guard at first", wrapped, wFirst, wEnd, wSpan, wFirst, 0xb00u, 0, {}},
            {"wrapped part, guard below first", wrapped, wFirst, wEnd, wSpan, B + 0xd00u, 0xb00u, 1, {{wFirst, B + 0xf00u}}},
            {"wrapped part, guard at the end", wrapped, wFirst, wEnd, wSpan, B + 0xf00u, 0xb00u, 1, {{wFirst, B + 0xf00u}}},
            {"wrapped part, past the buffer end", wrapped, wFirst, wEnd, wSpan, 0u, 0xe00u, 1, {{wFirst, bufEnd}, {B, B + 0x200u}}},
            {"past the buffer end, guard above first", wrapped, wFirst, wEnd, wSpan, B + 0xe80u, 0xe00u, 0, {}},
            {"past the buffer end, guard below the new end", wrapped, wFirst, wEnd, wSpan, B + 0x100u, 0xe00u, 0, {}},
            {"past the buffer end, guard between", wrapped, wFirst, wEnd, wSpan, B + 0x300u, 0xe00u, 1, {{wFirst, bufEnd}, {B, B + 0x200u}}},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                std::vector<uint8_t> expected;
                std::vector<uint32_t> expectedHooks;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    build(c);
                    if (pass == 0)
                    {
                        for (const Call &call : c.calls)
                            Axl_ReleaseNodesInRange_C04522(gptr<void>(kSelf), call.lo, call.hi);
                        expected = image();
                        for (const auto &s : stubs().seen)
                            expectedHooks.push_back(static_cast<uint32_t>(s.a1));
                    }
                    else
                    {
                        const uint64_t got = invoke<&Axl_MakeRoomInRing_C04523>(env, guest, kAddr_Axl_MakeRoomInRing_C04523,
                                                                                 gptr<void>(kSelf), c.size);
                        if (got != static_cast<uint64_t>(static_cast<int64_t>(c.result)) || image() != expected)
                            std::printf("t121 C04523 case '%s' (%s) failed\n", c.name, guest ? "guest" : "c++");
                        GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
                        GA2T_CHECK(image() == expected);
                        std::vector<uint32_t> hooks;
                        for (const auto &s : stubs().seen)
                            hooks.push_back(static_cast<uint32_t>(s.a1));
                        GA2T_CHECK(hooks == expectedHooks);
                        GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121MakeRoomInRing);
}
GA2_END_DISC_NS
