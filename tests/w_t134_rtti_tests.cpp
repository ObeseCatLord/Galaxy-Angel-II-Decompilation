// t134: art-free tests of the __class_type_info virtual functions C05583 (and C05584, below). Each case builds a type with a base
// table whose bases are served by a stub registered in the test function table (the vtable slot at +0x10 of the base's vtable);
// the stub records its arguments and writes a scripted result structure at t0. Cases run as a guest entry through the call-in
// thunk and as a C++ call. The expected values are computed by the model in this file from the instruction listing.
#include "ga2gen.h"

#include <cstdio>

#include "w_t115_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00910000u, kTable = 0x00911000u, kBases = 0x00912000u, kVtables = 0x00913000u,
                           kResult = 0x00914000u, kSlots = 0x00915000u, kStrings = 0x00916000u;
        constexpr uint32_t kFrame = kStack - 0x60u;

        struct Reply
        {
            uint64_t answer = 0;
            uint32_t off = 0, bits = 0, type = 0;
        };
        struct Call
        {
            uint64_t a0, a1, a2, a3, t0;
        };
        std::vector<Reply> g_script;
        std::vector<Call> g_calls;

        void effect(unsigned, R5900Context *ctx)
        {
            const unsigned n = static_cast<unsigned>(g_calls.size());
            g_calls.push_back({get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u), get(*ctx, 8u)});
            const Reply r = n < g_script.size() ? g_script[n] : Reply{};
            const uint32_t t0 = static_cast<uint32_t>(get(*ctx, 8u));
            put32(t0, r.off);
            put32(t0 + 4u, r.bits);
            put32(t0 + 8u, r.type);
            stubs().results[0].assign(1, r.answer);
            stubs().served[0] = 0;
        }
        uint32_t rd32(uint32_t a) { return get32(a); }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // The type slots: a slot holds the address of a string; two slots with equal strings compare equal.
        constexpr uint32_t kTypeA = kSlots, kTypeA2 = kSlots + 8u, kTypeB = kSlots + 16u, kTypeC = kSlots + 24u;
        bool slotsEqual(uint64_t a, uint64_t b)
        {
            if (a == b)
                return true;
            const uint32_t pa = rd32(static_cast<uint32_t>(a)), pb = rd32(static_cast<uint32_t>(b));
            return std::strcmp(reinterpret_cast<const char *>(mem(pa)), reinterpret_cast<const char *>(mem(pb))) == 0;
        }

        struct Base
        {
            uint32_t flagsWord;
            int16_t adjust;
        };
        struct Scenario
        {
            std::vector<Base> bases; // entry i of the table (the walk goes from the last to the first)
            std::vector<Reply> replies; // in call order
            uint64_t self = kSelf, flags = 0, type = kTypeB, object = 0;
            uint32_t s0Words[3] = {0, 0, 0};
            uint32_t count = 0xFFFFFFFFu; // the word at +0xC; default: bases.size()
        };

        void build(const Scenario &s)
        {
            std::memset(mem(kSelf), 0, 0x8000u);
            for (uint32_t slot : {kTypeA, kTypeA2, kTypeB, kTypeC})
                put32(slot, kStrings + (slot - kSlots) * 4u);
            std::memcpy(mem(kStrings), "alpha", 6);
            std::memcpy(mem(kStrings + (kTypeA2 - kSlots) * 4u), "alpha", 6);
            std::memcpy(mem(kStrings + (kTypeB - kSlots) * 4u), "beta", 5);
            std::memcpy(mem(kStrings + (kTypeC - kSlots) * 4u), "gamma", 6);
            const uint32_t self = static_cast<uint32_t>(s.self);
            put32(self, kStrings + 0x100u); // the type's own name slot word: "alpha"
            std::memcpy(mem(kStrings + 0x100u), "alpha", 6);
            put32(self + 0xCu, s.count == 0xFFFFFFFFu ? static_cast<uint32_t>(s.bases.size()) : s.count);
            put32(self + 8u, kTable);
            for (uint32_t i = 0; i < s.bases.size(); ++i)
            {
                const uint32_t base = kBases + 0x100u * i, vtable = kVtables + 0x40u * i;
                put32(kTable + 8u * i, base);
                put32(kTable + 8u * i + 4u, s.bases[i].flagsWord);
                put32(base + 4u, vtable);
                put16(vtable + 0x10u, static_cast<uint16_t>(s.bases[i].adjust));
                put32(vtable + 0x14u, stubAddress(0u));
            }
            put32(kResult, s.s0Words[0]);
            put32(kResult + 4u, s.s0Words[1]);
            put32(kResult + 8u, s.s0Words[2]);
        }

        struct Outcome
        {
            uint64_t ret;
            uint32_t words[3];
            std::vector<Call> calls;
        };

        // The listing's walk, written against the same memory: returns the expected outcome.
        Outcome model(const Scenario &s)
        {
            Outcome o{0, {s.s0Words[0], s.s0Words[1], s.s0Words[2]}, {}};
            if (slotsEqual(s.self, s.type))
            {
                o.words[0] = static_cast<uint32_t>(s.object);
                o.words[2] = 8u;
                o.words[1] = static_cast<uint32_t>(s.flags);
                o.ret = (s.flags & 6u) == 4u ? 1u : 0u;
                return o;
            }
            size_t replyIndex = 0;
            for (int32_t i = static_cast<int32_t>(s.count == 0xFFFFFFFFu ? s.bases.size() : s.count) - 1; i != -1; --i)
            {
                const uint32_t word = s.bases[static_cast<size_t>(i)].flagsWord;
                const bool virt = ((word >> 29) & 1u) != 0u;
                const int32_t offset = static_cast<int32_t>(word << 3) >> 3;
                uint64_t a3 = 0;
                if (s.object != 0u)
                    a3 = virt ? sxw(rd32(static_cast<uint32_t>(s.object) + static_cast<uint32_t>(offset)))
                              : sxw(static_cast<uint32_t>(s.object) + static_cast<uint32_t>(offset));
                uint64_t a1 = virt ? (s.flags | 1u) : s.flags;
                if ((word >> 30) != 1u)
                    a1 &= ~uint64_t(2);
                const uint32_t base = kBases + 0x100u * static_cast<uint32_t>(i);
                o.calls.push_back({sxw(base + static_cast<uint32_t>(s.bases[static_cast<size_t>(i)].adjust)), a1, s.type, a3, kFrame});
                Reply r = replyIndex < s.replies.size() ? s.replies[replyIndex] : Reply{};
                ++replyIndex;
                if (r.answer != 0u && (r.bits & 5u) != 5u)
                {
                    o.ret = 1u;
                    return o;
                }
                if (r.type == 0u)
                    continue;
                if (r.type == 8u && virt)
                    r.type = base;
                if (o.words[2] == 0u)
                {
                    o.words[0] = r.off;
                    o.words[1] = r.bits;
                    o.words[2] = r.type;
                }
                else if (o.words[0] != r.off)
                {
                    o.words[0] = 0;
                    o.words[1] = 2;
                    o.ret = 1;
                    return o;
                }
                else if (o.words[0] != 0u)
                    o.words[1] |= r.bits;
                else
                {
                    if (r.type == 8u || o.words[2] == 8u || !slotsEqual(sxw(r.type), sxw(o.words[2])))
                    {
                        o.words[1] = 2;
                        o.ret = 1;
                        return o;
                    }
                    o.words[1] |= r.bits;
                }
            }
            return o;
        }

        void runScenario(const Scenario &s, bool guest, int &failures)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            build(s);
            const Outcome expect = model(s); // before the stub runs: only the arrays of memory matter
            g_script = s.replies;
            g_calls.clear();
            stubs().effect = &effect;
            const uint64_t got = invoke<&ClassTypeInfo_vfn_2_C05583>(env, guest, kAddr_ClassTypeInfo_vfn_2_C05583, s.self, s.flags,
                                                                  s.type, s.object, static_cast<uint64_t>(kResult));
            stubs().effect = nullptr;
            const int before = counters().failures;
            GA2T_CHECK(got == expect.ret);
            GA2T_CHECK(get32(kResult) == expect.words[0] && get32(kResult + 4u) == expect.words[1] &&
                       get32(kResult + 8u) == expect.words[2]);
            GA2T_CHECK(g_calls.size() == expect.calls.size());
            for (size_t i = 0; i < g_calls.size() && i < expect.calls.size(); ++i)
            {
                GA2T_CHECK(g_calls[i].a0 == expect.calls[i].a0 && g_calls[i].a1 == expect.calls[i].a1);
                GA2T_CHECK(g_calls[i].a2 == expect.calls[i].a2 && g_calls[i].a3 == expect.calls[i].a3);
                GA2T_CHECK(g_calls[i].t0 == expect.calls[i].t0);
            }
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(get64(kFrame + 0x10u + 8u * i) == pattern(16u + i));
            GA2T_CHECK(get64(kFrame + 0x50u) == kReturn);
            failures += counters().failures - before;
        }
    }

    int runW134ClassTypeInfoVfn2()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134ClassTypeInfoVfn2\n", GA2_DISC_NAME);
        int failures = 0;
        for (bool guest : {true, false})
        {
            // the type is the searched one: the same slot, an equal string in another slot (not equal strings below)
            for (uint64_t flags : {0ull, 4ull, 6ull, 2ull, 0x1234000000000004ull, 0xffffffff00000005ull})
            {
                Scenario s;
                s.flags = flags;
                s.object = 0x00920040u;
                s.type = kSelf;
                runScenario(s, guest, failures);
                s.type = kTypeA2;
                runScenario(s, guest, failures);
                s.object = 0x0000000100000000ull;
                runScenario(s, guest, failures);
            }
            // no base, count zero and one with a different type
            {
                Scenario s;
                s.type = kTypeB;
                runScenario(s, guest, failures);
                s.bases = {{0x00000010u, 0}};
                s.replies = {Reply{}};
                runScenario(s, guest, failures);
            }
            // single base: non-virtual with offset (kind 1 keeps bit 1), virtual (reads the offset through the object), kind 0
            for (uint32_t word : {0x40000010u, 0x20000008u, 0x00000004u, 0xC0000010u, 0x60000018u, 0x5FFFFFF8u, 0xBFFFFFF0u})
                for (uint64_t flags : {0ull, 2ull, 6ull, 0x700000003ull})
                    for (uint64_t object : {0ull, 0x00920000ull, 0x0000000100921000ull, 0x00920100ull})
                    {
                        Scenario s;
                        s.type = kTypeB;
                        s.flags = flags;
                        s.object = object;
                        s.bases = {{word, static_cast<int16_t>(0x20)}};
                        put32(0x00920000u, 0x00921000u); // the words the virtual offsets are read from
                        s.replies = {Reply{0, 0, 0, 0}};
                        runScenario(s, guest, failures);
                        s.replies = {Reply{1, 0x0, 0x44, 8}};   // answer without both bits: returns 1
                        runScenario(s, guest, failures);
                        s.replies = {Reply{1, 0x5, 0x44, kTypeA}}; // found type
                        runScenario(s, guest, failures);
                        s.replies = {Reply{0, 0x1, 0x40, 8}};
                        runScenario(s, guest, failures);
                    }
            // three bases: the merge of the answers
            struct Triple { Reply r[3]; uint32_t s0[3]; };
            const Reply none{};
            const Triple triples[] = {
                {{Reply{1, 4, 5, kTypeA}, Reply{1, 4, 5, kTypeA}, Reply{1, 4, 5, kTypeA}}, {0, 0, 0}},        // same offset 4: bits OR
                {{Reply{1, 0, 5, kTypeA}, Reply{1, 0, 0xA, kTypeA2}, Reply{1, 0, 0x10, kTypeA}}, {0, 0, 0}},  // offset 0, equal types
                {{Reply{1, 0, 5, kTypeA}, Reply{1, 0, 0xA, kTypeB}, none}, {0, 0, 0}},                         // offset 0, different types
                {{Reply{1, 8, 5, kTypeA}, Reply{1, 12, 0xA, kTypeA}, none}, {0, 0, 0}},                        // offsets differ
                {{Reply{1, 0, 5, 8}, Reply{1, 0, 5, kTypeA}, none}, {0, 0, 0}},                                // type 8 (virtual replaces it)
                {{Reply{1, 0, 5, 8}, Reply{1, 0, 5, 8}, none}, {0, 0, 0}},
                {{none, none, none}, {0, 0, 0}},
                {{Reply{0, 0, 3, kTypeA}, none, none}, {0, 0, 0}},                                             // an answer 0 with a found type
                {{Reply{1, 0, 5, kTypeA}, none, none}, {0x30, 0x1, kTypeA}},                                   // the structure already holds one
                {{Reply{1, 0x30, 5, kTypeB}, none, none}, {0x30, 0x1, kTypeA}},
                {{Reply{1, 0x30, 5, kTypeB}, none, none}, {0x30, 0x1, 8}},
                {{Reply{1, 0x38, 5, kTypeA}, none, none}, {0x30, 0x1, kTypeA}},
            };
            for (const Triple &t : triples)
                for (uint32_t word0 : {0x40000010u, 0x60000010u})
                {
                    Scenario s;
                    s.type = kTypeB;
                    s.flags = 6;
                    s.object = 0x00920000u;
                    put32(0x00920010u, 0x00922000u);
                    s.bases = {{word0, 0x10}, {0x40000020u, -0x10}, {0x20000030u, 0x30}};
                    s.replies.assign(t.r, t.r + 3);
                    std::memcpy(s.s0Words, t.s0, 12);
                    runScenario(s, guest, failures);
                }
        }
        (void)failures;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134ClassTypeInfoVfn2);
}
GA2_END_DISC_NS
