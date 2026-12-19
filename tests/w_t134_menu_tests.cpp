// t134: art-free tests of C00374 (selection list step). The model below follows the listing's control flow on the same guest
// memory (run first on one copy of the layout, the native on a second copy) and lists the calls the native must make: the
// questions to the input object's child (stub 0: answers "non-zero" for the arguments in the scenario's set), the entry callbacks
// (stub 1) and the sub entry callbacks (stub 2). The stepping natives C00372/C00373 run for real on integer entries.
#include "ga2gen.h"

#include <cstdio>

#include "w_t115_support.h"

#include <cstring>
#include <set>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kInput = 0x00901000u, kChild = 0x00902000u, kVtable = 0x00903000u,
                           kTable = 0x00904000u, kEntries = 0x00905000u, kSubObject = 0x00906000u, kSubTable = 0x00906100u,
                           kSubEntries = 0x00907000u, kParent = 0x00908000u, kChildSelf = 0x00909000u, kSize = 0x10000u;

        struct Rec
        {
            unsigned stub;
            uint64_t a0, a1, a2, a3, t0, t1;
            bool operator==(const Rec &o) const
            {
                return stub == o.stub && a0 == o.a0 && a1 == o.a1 && a2 == o.a2 && a3 == o.a3 && t0 == o.t0 && t1 == o.t1;
            }
        };
        std::set<uint64_t> g_true;
        std::vector<Rec> g_calls;

        void effect(unsigned stub, R5900Context *ctx)
        {
            g_calls.push_back({stub, get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u), get(*ctx, 8u), get(*ctx, 9u)});
            const bool yes = stub == 0u && g_true.count(get(*ctx, 5u)) != 0u;
            stubs().results[stub].assign(1, yes ? 0x1234500000000001ull : 0ull);
            stubs().served[stub] = 0;
        }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Scenario
        {
            uint32_t active = 1, closeRequest = 0, flag18 = 0, index = 0;
            bool hasParent = false, hasChildLink = false, hasInput = true;
            std::set<uint64_t> yes;
            unsigned entries = 3;
            uint32_t kind = 1, current = 5, minimum = 0, maximum = 9, step = 2;
            bool callbacks = true, withSub = false;
            uint64_t self = kSelf;
        };

        void build(const Scenario &s)
        {
            std::memset(mem(kSelf), 0, kSize);
            put32(kSelf + 0x14u, s.active);
            put32(kSelf + 0x1Cu, s.closeRequest);
            put32(kSelf + 0x18u, s.flag18);
            put32(kSelf + 0x10u, s.index);
            if (s.hasParent)
            {
                put32(kSelf + 0x34u, kParent);
                put32(kParent + 0x38u, kSelf);
            }
            put32(kSelf + 0x38u, s.hasChildLink ? kChildSelf : 0u);
            if (s.hasChildLink)
            {
                put32(kChildSelf + 0x14u, 1u);
                put32(kChildSelf + 0x1Cu, s.closeRequest ? 1u : 0u);
                put32(kChildSelf + 0x34u, kSelf);
                put32(kChildSelf + 0x3Cu, kInput);
                put32(kChildSelf + 4u, kTable);
                put32(kChildSelf + 8u, kTable + 4u * s.entries);
                put32(kChildSelf + 0x10u, s.index);
            }
            put32(kSelf + 0x3Cu, s.hasInput ? kInput : 0u);
            put32(kSelf + 4u, kTable);
            put32(kSelf + 8u, kTable + 4u * s.entries);
            put32(kInput + 0x4Cu, 1u);
            put32(kInput, kChild);
            put32(kChild, kVtable);
            for (uint32_t slot : {0x08u, 0x10u, 0x20u})
            {
                put16(kVtable + slot, 0x0010u);
                put32(kVtable + slot + 4u, stubAddress(0u));
            }
            for (unsigned i = 0; i < s.entries; ++i)
            {
                const uint32_t e = kEntries + 0x40u * i;
                put32(kTable + 4u * i, e);
                put32(e, s.kind);
                put32(e + 4u, 0x100u + i);
                put32(e + 8u, s.current + i);
                put32(e + 0xCu, s.minimum);
                put32(e + 0x10u, s.maximum);
                put32(e + 0x14u, s.step);
                put32(e + 0x18u, s.callbacks ? stubAddress(1u) : 0u);
                put32(e + 0x1Cu, 0x200u + i);
                put32(e + 0x20u, 0x300u + i);
                if (s.withSub)
                {
                    put32(e + 0x24u, kSubObject);
                }
            }
            if (s.withSub)
            {
                put32(kSubObject + 4u, kSubTable);
                put32(kSubObject + 8u, kSubTable + 12u);
                for (unsigned i = 0; i < 3; ++i)
                {
                    const uint32_t se = kSubEntries + 0x40u * i;
                    put32(kSubTable + 4u * i, se);
                    put32(se + 4u, 0x500u + i);
                    put32(se + 8u, 0x600u + i);
                    put32(se + 0x18u, i == 1 ? 0u : stubAddress(2u));
                    put32(se + 0x1Cu, 0x700u + i);
                    put32(se + 0x20u, 0x800u + i);
                }
            }
        }

        // The listing's flow; returns the calls the stubs must see (questions: stub 0 with a1 = the argument).
        void model(const Scenario &s, std::vector<Rec> &calls)
        {
            const auto ask = [&](uint64_t arg) {
                calls.push_back({0u, sxw(kChild + 0x10u), arg, 0, 0, 0, 0});
                return s.yes.count(arg) != 0u;
            };
            const auto rd = [](uint32_t a) { return get32(a); };
            uint32_t self = static_cast<uint32_t>(s.self);
            uint64_t reg = s.self;
            for (;;)
            {
                self = static_cast<uint32_t>(reg);
                if (rd(self + 0x14u) == 0u)
                    return;
                if (rd(self + 0x1Cu) != 0u)
                {
                    const uint32_t parent = rd(self + 0x34u);
                    put32(self + 0x1Cu, 0u);
                    put32(self + 0x34u, 0u);
                    put32(self + 0x14u, 0u);
                    if (parent != 0u)
                        put32(parent + 0x38u, 0u);
                    return;
                }
                if (rd(self + 0x38u) == 0u)
                    break;
                reg = sxw(rd(self + 0x38u));
            }
            if (rd(self + 0x3Cu) == 0u)
                return;
            int32_t step = (ask(2) || ask(1)) ? 10 : 1;
            const int32_t count = static_cast<int32_t>((rd(self + 8u) - rd(self + 4u)) >> 2);
            if (ask(0x1000))
            {
                if (count != 0)
                {
                    int32_t i = static_cast<int32_t>(rd(self + 0x10u)) - 1;
                    put32(self + 0x10u, static_cast<uint32_t>(i));
                    if (i < 0)
                        put32(self + 0x10u, static_cast<uint32_t>(count - 1));
                }
            }
            else if (ask(0x4000))
            {
                if (count != 0)
                {
                    const uint32_t i = rd(self + 0x10u) + 1u;
                    put32(self + 0x10u, i);
                    if (sxw(i) >= sxw(static_cast<uint32_t>(count)))
                        put32(self + 0x10u, 0u);
                }
            }
            for (int dir : {1, -1})
            {
                if (!ask(dir == 1 ? 0x2000 : 0x8000))
                    continue;
                // C00372 / C00373 on an integer entry (kind 1), the callback (+0x18) called with a2 = 0 and the new value
                const int32_t idx = static_cast<int32_t>(rd(self + 0x10u));
                if (idx >= 0)
                {
                    const uint32_t e = rd(rd(self + 4u) + (static_cast<uint32_t>(idx) << 2));
                    if (rd(e) == 1u)
                    {
                        const int32_t product = static_cast<int32_t>(rd(e + 0x14u) * static_cast<uint32_t>(step));
                        const int32_t next = dir == 1 ? static_cast<int32_t>(rd(e + 8u)) + product : static_cast<int32_t>(rd(e + 8u)) - product;
                        const int32_t mn = static_cast<int32_t>(rd(e + 0xCu)), mx = static_cast<int32_t>(rd(e + 0x10u));
                        put32(e + 8u, static_cast<uint32_t>(next));
                        if (mx < next)
                            put32(e + 8u, static_cast<uint32_t>(mn));
                        else if (next < mn)
                            put32(e + 8u, static_cast<uint32_t>(mx));
                        if (rd(e + 0x18u) != 0u)
                            calls.push_back({1u, static_cast<uint64_t>(self), sxw(rd(e + 4u)), 0, sxw(rd(e + 8u)), sxw(rd(e + 0x1Cu)), sxw(rd(e + 0x20u))});
                    }
                }
                break;
            }
            if (ask(0x20))
            {
                const int32_t idx = static_cast<int32_t>(rd(self + 0x10u));
                if (idx < 0)
                    return;
                const uint32_t e = rd(rd(self + 4u) + (static_cast<uint32_t>(idx) << 2));
                if (rd(e + 0x18u) != 0u)
                    calls.push_back({1u, reg, sxw(rd(e + 4u)), 1, sxw(rd(e + 8u)), sxw(rd(e + 0x1Cu)), sxw(rd(e + 0x20u))});
                if (rd(e) != 4u)
                    return;
                const uint32_t sub = rd(e + 0x24u);
                if (sub == 0u)
                    return;
                put32(self + 0x38u, sub);
                put32(sub + 0x14u, 1u);
                put32(sub + 0x34u, static_cast<uint32_t>(reg));
                for (uint32_t p = rd(sub + 4u); p != rd(sub + 8u); p += 4u)
                {
                    const uint32_t se = rd(p);
                    if (rd(se + 0x18u) != 0u)
                        calls.push_back({2u, sxw(sub), sxw(rd(se + 4u)), 2, sxw(rd(se + 8u)), sxw(rd(se + 0x1Cu)), sxw(rd(se + 0x20u))});
                }
                return;
            }
            if (ask(0x40) && rd(self + 0x18u) == 0u)
                put32(self + 0x1Cu, 1u);
        }

        std::vector<uint8_t> image() { return std::vector<uint8_t>(mem(kSelf), mem(kSelf) + kSize); }

        void run(const Scenario &s, bool guest)
        {
            std::vector<Rec> expectCalls;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            build(s);
            model(s, expectCalls);
            const std::vector<uint8_t> expectImage = image();
            build(s);
            g_true = s.yes;
            g_calls.clear();
            stubs().effect = &effect;
            invoke<&Common_UpdateMenuSelection_C00374>(env, guest, kAddr_Common_UpdateMenuSelection_C00374, s.self);
            stubs().effect = nullptr;
            GA2T_CHECK(image() == expectImage);
            GA2T_CHECK(g_calls.size() == expectCalls.size());
            for (size_t i = 0; i < g_calls.size() && i < expectCalls.size(); ++i)
            {
                const Rec &g = g_calls[i], &e = expectCalls[i];
                GA2T_CHECK(g.stub == e.stub && g.a0 == e.a0 && g.a1 == e.a1);
                if (g.stub != 0u) // the questions' remaining registers are not part of the call
                    GA2T_CHECK(g.a2 == e.a2 && g.a3 == e.a3 && g.t0 == e.t0 && g.t1 == e.t1);
            }
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
            for (unsigned i = 0; i < 3; ++i)
                GA2T_CHECK(get64(kStack - 0x20u + 8u * i) == pattern(16u + i));
            GA2T_CHECK(get64(kStack - 0x20u + 0x18u) == kReturn);
        }
    }

    int runW134MenuSelection()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134MenuSelection\n", GA2_DISC_NAME);
        for (bool guest : {true, false})
        {
            Scenario s;
            run(s, guest); // nothing asked is true: no step, no callback
            s.active = 0;
            run(s, guest);
            s.active = 1;
            s.closeRequest = 1;
            run(s, guest);
            s.hasParent = true;
            run(s, guest);
            s.closeRequest = 0;
            s.hasParent = false;
            s.hasInput = false;
            run(s, guest);
            s.hasInput = true;
            s.self = 0x7000000000000000ull | kSelf;
            run(s, guest);
            s.self = kSelf;
            // the index steps back / forward, wrapping; the entries' integer values step by 1 or 10 and wrap
            for (uint32_t index : {0u, 1u, 2u, 0xFFFFFFFFu})
                for (uint64_t pick : {0x1000ull, 0x4000ull})
                    for (uint64_t stepKey : {0x2000ull, 0x8000ull})
                        for (bool fast : {false, true})
                        {
                            Scenario t;
                            t.index = index;
                            t.yes = {pick, stepKey};
                            if (fast)
                                t.yes.insert(1);
                            run(t, guest);
                            t.yes.insert(2);
                            t.current = 8;
                            t.step = 3;
                            run(t, guest);
                            t.entries = 0;
                            run(t, guest);
                        }
            // activation: the selected entry's callback, a sub list of kind 4, the close request
            for (uint32_t kind : {1u, 2u, 4u})
                for (uint32_t index : {0u, 2u, 0xFFFFFFFFu})
                    for (bool callbacks : {true, false})
                    {
                        Scenario t;
                        t.kind = kind;
                        t.index = index;
                        t.callbacks = callbacks;
                        t.withSub = kind == 4u;
                        t.yes = {0x20};
                        run(t, guest);
                        t.self = 0x1234000000000000ull | kSelf;
                        run(t, guest);
                    }
            for (uint32_t flag : {0u, 5u})
                for (bool hasChild : {false, true})
                {
                    Scenario t;
                    t.flag18 = flag;
                    t.hasChildLink = hasChild;
                    t.yes = {0x40};
                    run(t, guest);
                    t.yes = {0x40, 0x20};
                    run(t, guest);
                    t.yes = {};
                    run(t, guest);
                }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134MenuSelection);
}
GA2_END_DISC_NS
