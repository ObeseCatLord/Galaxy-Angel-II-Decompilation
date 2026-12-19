// t134: art-free tests of C05584 (__class_type_info vfn_3). The bases are served by stub 0 (vtable slot +0x18 of the base: eight
// arguments), the source type's slot +0x20 by stub 1 (five arguments); both write scripted records / answers. The model below is
// written as structured code from the listing's branches (the native keeps the listing's jumps). Cases run as a guest entry and as a
// C++ call; the final record words, the result, the calls' arguments, the frame and the registers are checked.
#include "ga2gen.h"

#include <cstdio>

#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00910000u, kTable = 0x00911000u, kBases = 0x00912000u, kVtables = 0x00913000u,
                           kResult = 0x00914000u, kSlots = 0x00915000u, kStrings = 0x00916000u, kSource = 0x00917000u,
                           kSourceVtable = 0x00917100u, kFp = 0x00918000u;
        constexpr uint32_t kFrame = kStack - 0x80u;
        constexpr uint32_t kTypeA = kSlots, kTypeB = kSlots + 8u;

        struct Reply
        {
            uint64_t answer = 0;
            uint32_t p0 = 0, p4 = 0, p8 = 0, p12 = 0;
        };
        struct Call
        {
            unsigned stub;
            uint64_t a[8];
        };
        std::vector<Reply> g_base;   // the replies of the base calls, in order
        std::vector<uint64_t> g_source; // the answers of the source calls, in order
        std::vector<Call> g_calls;

        void effect(unsigned stub, R5900Context *ctx)
        {
            Call c{stub, {}};
            for (unsigned i = 0; i < 8; ++i)
                c.a[i] = get(*ctx, 4u + i);
            g_calls.push_back(c);
            unsigned index = 0;
            for (const Call &k : g_calls)
                index += (k.stub == stub) ? 1u : 0u;
            --index;
            if (stub == 0u)
            {
                const Reply r = index < g_base.size() ? g_base[index] : Reply{};
                const uint32_t t3 = static_cast<uint32_t>(get(*ctx, 11u));
                put32(t3, r.p0);
                put32(t3 + 4u, r.p4);
                put32(t3 + 8u, r.p8);
                put32(t3 + 12u, r.p12);
                stubs().results[0].assign(1, r.answer);
            }
            else
                stubs().results[1].assign(1, index < g_source.size() ? g_source[index] : 0ull);
            stubs().served[stub] = 0;
        }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t rd(uint32_t a) { return get32(a); }

        struct Scenario
        {
            std::vector<uint32_t> flagsWords; // entry i of the table
            std::vector<Reply> base;
            std::vector<uint64_t> source;
            uint64_t a1 = 0;           // src2dst
            uint32_t a2 = 4;           // access path
            uint64_t type = kSource;   // a3 (its +4 vtable has the slot +0x20)
            uint64_t fp = 0, t1 = kTypeB, t2 = 0;
            uint32_t record[4] = {0, 0, 0, 0};
            bool selfIsType = false;   // a0 slot equals t1 / a3 through the name
        };

        void build(const Scenario &s)
        {
            std::memset(mem(kSelf), 0, 0x8000u);
            std::memcpy(mem(kStrings), "alpha", 6);
            std::memcpy(mem(kStrings + 0x10u), "beta", 5);
            put32(kTypeA, kStrings);
            put32(kTypeB, kStrings + 0x10u);
            put32(kSelf, kStrings); // the name of self: "alpha"
            put32(kSelf + 0xCu, static_cast<uint32_t>(s.flagsWords.size()));
            put32(kSelf + 8u, kTable);
            for (uint32_t i = 0; i < s.flagsWords.size(); ++i)
            {
                const uint32_t base = kBases + 0x100u * i, vtable = kVtables + 0x40u * i;
                put32(kTable + 8u * i, base);
                put32(kTable + 8u * i + 4u, s.flagsWords[i]);
                put32(base + 4u, vtable);
                put16(vtable + 0x18u, static_cast<uint16_t>(0x20 + 8 * i));
                put32(vtable + 0x1Cu, stubAddress(0u));
            }
            put32(kSource, kStrings + 0x10u); // the source type's name: "beta"
            put32(kSource + 4u, kSourceVtable);
            put16(kSourceVtable + 0x20u, 0x0030u);
            put32(kSourceVtable + 0x24u, stubAddress(1u));
            put32(kFp, 0x00920000u);
            for (unsigned i = 0; i < 4; ++i)
                put32(kResult + 4u * i, s.record[i]);
        }

        struct Out
        {
            uint64_t ret;
            uint32_t record[4];
            std::vector<Call> calls;
        };
        bool slotsEqual(uint64_t a, uint64_t b)
        {
            if (a == b)
                return true;
            return std::strcmp(reinterpret_cast<const char *>(mem(rd(static_cast<uint32_t>(a)))),
                               reinterpret_cast<const char *>(mem(rd(static_cast<uint32_t>(b))))) == 0;
        }

        // The listing as structured code. Stubs' answers come from the scenario; `kinds` (6, 2 = finished, 1 / 4 / ...) as the listing.
        Out model(const Scenario &s)
        {
            Out o{0, {s.record[0], s.record[1], s.record[2], s.record[3]}, {}};
            uint32_t *r = o.record;
            const uint64_t self = kSelf;
            const auto sx32 = [](uint32_t v) { return sxw(v); };
            if (s.fp == s.t2 && slotsEqual(self, s.t1))
            {
                r[2] = s.a2;
                return o;
            }
            if (slotsEqual(self, s.type))
            {
                r[0] = static_cast<uint32_t>(s.fp);
                r[1] = s.a2;
                if (static_cast<int64_t>(s.a1) >= 0)
                    r[3] = (sx32(static_cast<uint32_t>(s.t2) - static_cast<uint32_t>(s.fp)) ^ s.a1) != 0 ? 1u : 6u;
                else if (s.a1 == static_cast<uint64_t>(-2))
                    r[3] = 1u;
                return o;
            }
            int32_t s5 = static_cast<int32_t>(s.flagsWords.size()) - 1;
            uint64_t t5 = 0;
            if (s5 == -1)
                return o;
            size_t baseIndex = 0, sourceIndex = 0;
            const auto source = [&](uint64_t a3) -> uint64_t {
                o.calls.push_back({1u, {sx32(kSource + 0x30u), s.a1, sx32(static_cast<uint32_t>(s.t1)), a3, s.t2, 0, 0, 0}});
                return sourceIndex < s.source.size() ? s.source[sourceIndex++] : (++sourceIndex, 0ull);
            };
            for (; s5 != -1; --s5)
            {
                const uint32_t word = s.flagsWords[static_cast<size_t>(s5)];
                const bool virt = ((word >> 29) & 1u) != 0u;
                const int32_t off = static_cast<int32_t>(word << 3) >> 3;
                uint64_t pointer = 0;
                if (s.fp != 0)
                {
                    pointer = sx32(static_cast<uint32_t>(s.fp) + static_cast<uint32_t>(off));
                    if (virt)
                        pointer = sx32(rd(static_cast<uint32_t>(s.fp) + static_cast<uint32_t>(off)));
                }
                uint64_t access = virt ? sx32(s.a2 | 1u) : sx32(s.a2);
                if ((word >> 30) != 1u)
                    access &= ~uint64_t(2);
                const uint32_t base = kBases + 0x100u * static_cast<uint32_t>(s5);
                o.calls.push_back({0u, {sx32(base + 0x20u + 8u * static_cast<uint32_t>(s5)), s.a1, access, s.type, pointer,
                                         sx32(static_cast<uint32_t>(s.t1)), s.t2, kFrame}});
                const Reply rep = baseIndex < s.base.size() ? s.base[baseIndex] : Reply{};
                ++baseIndex;
                r[2] |= rep.p8;
                const uint64_t k = sx32(rep.p12);
                if (k == 6u || k == 2u)
                {
                    r[3] = rep.p12;
                    r[0] = rep.p0;
                    r[1] = rep.p4;
                    o.ret = rep.answer;
                    return o;
                }
                uint64_t a3 = sx32(r[0]);
                const uint64_t p0 = sx32(rep.p0);
                bool tail = false, check = false;
                if (t5 == 0 && a3 == 0)
                {
                    r[0] = rep.p0;
                    r[1] = rep.p4;
                    t5 = rep.answer;
                    tail = true;
                }
                else if (a3 != 0 && a3 == p0)
                {
                    r[1] |= rep.p4;
                    tail = true;
                }
                else
                    check = (p0 != 0) || !(rep.answer == 0 || a3 == 0);
                if (!tail && !check)
                    tail = true; // 0x948: answer 0 or a3 0
                if (!tail)
                {
                    uint64_t s1 = k, s0 = sx32(r[3]);
                    if (((sx32(r[2]) & 5u) ^ 4u) == 0u)
                    {
                        if (s0 == 0)
                            s0 = 1;
                        if (s1 == 0)
                            s1 = 1;
                    }
                    else
                    {
                        if (static_cast<int64_t>(s0) <= 0)
                        {
                            s0 = 1;
                            if (((s1 & 5u) ^ 4u) != 0u)
                            {
                                if (static_cast<int64_t>(s.a1) >= 0)
                                    s0 = (sx32(static_cast<uint32_t>(s.t2) - static_cast<uint32_t>(a3)) ^ s.a1) != 0 ? 1 : 6;
                                else if (s.a1 == static_cast<uint64_t>(-2))
                                    s0 = 1;
                                else
                                    s0 = source(a3);
                            }
                        }
                        if (static_cast<int64_t>(k) <= 0)
                        {
                            s1 = 1;
                            if (((s0 & 5u) ^ 4u) != 0u)
                            {
                                a3 = sx32(rep.p0);
                                if (static_cast<int64_t>(s.a1) >= 0)
                                    s1 = (sx32(static_cast<uint32_t>(s.t2) - static_cast<uint32_t>(a3)) ^ s.a1) != 0 ? 1 : 6;
                                else if (s.a1 == static_cast<uint64_t>(-2))
                                    s1 = 1;
                                else
                                    s1 = source(a3);
                            }
                        }
                    }
                    if (static_cast<int64_t>(s1 ^ s0) >= 4)
                    {
                        if (static_cast<int64_t>(s1) >= 4)
                        {
                            s0 = s1;
                            r[0] = rep.p0;
                            r[1] = rep.p4;
                            t5 = 0;
                        }
                        r[3] = static_cast<uint32_t>(s0);
                        if (s0 == 6u)
                            return o;
                    }
                    else if (static_cast<int64_t>(s1 & s0) >= 4)
                    {
                        r[0] = 0;
                        r[3] = 2;
                        o.ret = 1;
                        return o;
                    }
                    else
                    {
                        t5 = 1;
                        r[0] = 0;
                        r[3] = 1;
                    }
                }
                if (r[2] == 4u)
                    break;
            }
            o.ret = t5;
            return o;
        }

        void runScenario(const Scenario &s, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            build(s);
            const Out expect = model(s);
            g_base = s.base;
            g_source = s.source;
            g_calls.clear();
            build(s);
            stubs().effect = &effect;
            const uint64_t got = invoke<&ClassTypeInfo_vfn_3_C05584>(env, guest, kAddr_ClassTypeInfo_vfn_3_C05584, static_cast<uint64_t>(kSelf),
                                                                  s.a1, static_cast<uint64_t>(s.a2), s.type, s.fp, s.t1, s.t2,
                                                                  static_cast<uint64_t>(kResult));
            stubs().effect = nullptr;
            GA2T_CHECK(got == expect.ret);
            for (unsigned i = 0; i < 4; ++i)
                GA2T_CHECK(get32(kResult + 4u * i) == expect.record[i]);
            GA2T_CHECK(g_calls.size() == expect.calls.size());
            for (size_t i = 0; i < g_calls.size() && i < expect.calls.size(); ++i)
            {
                GA2T_CHECK(g_calls[i].stub == expect.calls[i].stub);
                const unsigned used = expect.calls[i].stub == 0u ? 8u : 5u;
                for (unsigned k = 0; k < used; ++k)
                    GA2T_CHECK(g_calls[i].a[k] == expect.calls[i].a[k]);
            }
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
            GA2T_CHECK(get32(kFrame + 0x10u) == static_cast<uint32_t>(kSelf));
            GA2T_CHECK(get64(kFrame + 0x30u) == pattern(16) && get64(kFrame + 0x38u) == pattern(17));
            GA2T_CHECK(get64(kFrame + 0x78u) == kReturn);
        }
    }

    int runW134ClassTypeInfoVfn3()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134ClassTypeInfoVfn3\n", GA2_DISC_NAME);
        const uint32_t words[] = {0x40000010u, 0x60000008u, 0x00000004u, 0xC0000010u, 0x5FFFFFF8u};
        const Reply replies[] = {
            Reply{0, 0, 0, 0, 0},         Reply{1, 8, 5, 1, 1},     Reply{1, 8, 1, 2, 1},    Reply{1, 0, 4, 1, 2},
            Reply{1, 0, 4, 0, 6},         Reply{0, 0x10, 5, 1, 4},  Reply{1, 0x10, 0, 4, 0},  Reply{1, 0, 0, 1, 5},
            Reply{5, 0, 3, 4, 1},         Reply{0, 8, 2, 1, 1},     Reply{1, 0x10, 5, 5, 4},  Reply{1, 0, 1, 1, 3},
        };
        for (bool guest : {true, false})
        {
            // the early equality returns
            for (uint64_t fp : {0ull, 0x00918000ull})
            {
                Scenario s;
                s.fp = fp;
                s.t2 = fp;
                s.t1 = kSelf;
                runScenario(s, guest);
                s.t1 = kTypeA; // equal name
                runScenario(s, guest);
                s.t1 = kTypeB;
                s.type = kSelf;
                s.a2 = 0x44;
                for (uint64_t a1 : std::vector<uint64_t>{0ull, 5ull, ~1ull, ~0ull, 0x100000000ull})
                {
                    s.a1 = a1;
                    s.t2 = fp + 8u;
                    runScenario(s, guest);
                    s.t2 = fp;
                    runScenario(s, guest);
                }
            }
            // a type that is neither: no bases, then the bases with scripted replies
            {
                Scenario s;
                runScenario(s, guest);
            }
            for (uint32_t w0 : words)
                for (uint32_t w1 : words)
                    for (const Reply &r0 : replies)
                        for (const Reply &r1 : replies)
                        {
                            Scenario s;
                            s.flagsWords = {w0, w1};
                            s.base = {r0, r1};
                            s.a1 = (r0.p0 & 1u) ? static_cast<uint64_t>(-2) : (r1.p0 & 8u ? 0x10ull : static_cast<uint64_t>(-4));
                            s.source = {0, 1, 4, 6, 2};
                            s.fp = (w1 & 1u) ? 0x00918000ull : 0ull;
                            s.t2 = 0x00918010ull;
                            s.a2 = (w0 & 2u) ? 6u : 5u;
                            runScenario(s, guest);
                            s.source = {6, 5, 1, 2, 0x100000007ull};
                            s.a1 = 0x10;
                            s.record[0] = r0.p0 ? 8u : 0u;
                            s.record[2] = r1.p8;
                            runScenario(s, guest);
                        }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134ClassTypeInfoVfn3);
}
GA2_END_DISC_NS
