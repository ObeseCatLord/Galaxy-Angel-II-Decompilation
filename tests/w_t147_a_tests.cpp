// t147, part A: art-free tests of the common natives of src/common/w_t147_common.cpp: the child broadcasts C00354 / C00355, the entry
// string copy C00187, the record lookup C00385 and the selected entry start C00389. Each case runs as a guest entry (registers set,
// ctx->pc == entry, through the call-in thunk) and as a C++ call. Indirect calls go to stubs of tests/w_t115_support.h. Expected values
// come from the instruction listings (the frames the originals build, the registers the callees see, the words written).
#include "ga2gen.h"

#include "w_t128_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;
        constexpr uint32_t kChild[16] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u, 0x00914000u, 0x00915000u, 0x00916000u, 0x00917000u,
                                         0x00918000u, 0x00919000u, 0x0091a000u, 0x0091b000u, 0x0091c000u, 0x0091d000u, 0x0091e000u, 0x0091f000u};
        constexpr uint32_t kChildTable = 0x00920000u;

        struct StubGuard147
        {
            ~StubGuard147() { stubs().reset(); }
        };

        // Child `index` of the object at kSelf with a vtable of its own and the slot at `slot`.
        void setChild(unsigned index, uint32_t slot, int16_t adjust, unsigned stub)
        {
            put32(kSelf + 4u * index, kChild[index]);
            vtableSlot(kChild[index], kChildTable + 0x100u * index, slot, adjust, stubAddress(stub));
        }

        bool framePattern(const Seen &seen, unsigned regs, uint32_t raSlot)
        {
            for (unsigned i = 0; i < regs; ++i)
                if (seen.frame[i] != pattern(16u + i))
                    return false;
            return seen.frame[raSlot] == kReturn;
        }

        std::vector<uint8_t> bytesAt(uint32_t address, uint32_t count) { return std::vector<uint8_t>(mem(address), mem(address) + count); }
    }

    // ------------------------------------------------------------------------------------------------------ C00354, C00355
    namespace
    {
        template <auto Fn>
        int broadcastCases(uint32_t entry, uint32_t slot)
        {
            EnvGuard guard;
            StubGuard147 stubGuard;
            const int before = counters().failures;
            struct Case
            {
                uint32_t w40, w4c;
                uint64_t arg;
                bool called;
            };
            const Case cases[] = {
                {0, 0, 0x123456789abcdef0ull, true},  {0, 1, 0x123456789abcdef0ull, true}, {0, 0, 0xffffffffffffffffull, true},
                {0, 0x80000000u, 0x00ff0000ull, true}, {0, 0, 0x00ff0000ull, true},        {0, 0, 0x0000000000fe0000ull, true},
                {1, 0, 0x123456789abcdef0ull, false},  {0x80000000u, 0, 0x1ull, false},    {0xffffffffu, 1, 0x1ull, false},
            };
            for (bool guest : {true, false})
            {
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    setChild(1, slot, 0x30, 0);
                    setChild(7, slot, -0x30, 1);
                    setChild(14, slot, 0x7fff, 2);
                    put32(kSelf + 0x40u, c.w40);
                    put32(kSelf + 0x4cu, c.w4c);
                    invoke<Fn>(env, guest, entry, gptr<void>(kSelf), c.arg);
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == (c.called ? 3u : 0u));
                    if (c.called && seen.size() == 3u)
                    {
                        const uint64_t arg = c.w4c == 0u ? (c.arg & 0xffffffffff00ffffull) : c.arg;
                        GA2T_CHECK(seen[0].stub == 0u && seen[1].stub == 1u && seen[2].stub == 2u);
                        GA2T_CHECK(seen[0].a0 == sx(kChild[1] + 0x30u) && seen[1].a0 == sx(kChild[7] - 0x30u) &&
                                   seen[2].a0 == sx(kChild[14] + 0x7fffu));
                        for (const Seen &s : seen)
                        {
                            GA2T_CHECK(s.a1 == arg);
                            GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                            GA2T_CHECK(framePattern(s, 4u, 4u)); // sd s0..s3 at 0..0x18, sd ra at 0x20
                        }
                    }
                    // the frame is written whether or not anything is called
                    for (unsigned i = 0; i < 4u; ++i)
                        GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                // no child set: nothing is called
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                invoke<Fn>(env, guest, entry, gptr<void>(kSelf), 5ull);
                GA2T_CHECK(stubs().seen.empty());
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
            return counters().failures - before;
        }
    }

    int runW147BroadcastSlot48()
    {
        return broadcastCases<&Common_BroadcastSlot48_C00354>(kAddr_Common_BroadcastSlot48_C00354, 0x48u);
    }
    GA2T_REGISTER(runW147BroadcastSlot48);

    int runW147BroadcastSlot50()
    {
        return broadcastCases<&Common_BroadcastSlot50_C00355>(kAddr_Common_BroadcastSlot50_C00355, 0x50u);
    }
    GA2T_REGISTER(runW147BroadcastSlot50);

    // ------------------------------------------------------------------------------------------------------ C00187
    int runW147CopyEntryString()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00930000u, kStr = 0x00931000u, kDst = 0x00932000u;
        const char *const strings[3] = {"Hello", "AB", ""};
        struct Case
        {
            int64_t index;
            int64_t size;
            uint32_t count;
            bool copies;
        };
        const Case cases[] = {
            {0, 8, 3, true},
            {0, 5, 3, true},
            {0, 2, 3, true},
            {1, 4, 3, true},
            {2, 4, 3, true},                       // the empty string: all zero bytes
            {0, 1, 3, false},                      // size < 2
            {0, 0, 3, false},
            {0, -1, 3, false},
            {0, static_cast<int64_t>(0x8000000000000000ull), 3, false},
            {0, 0x100000004ll, 3, true},           // the low word is the byte count and the sum wraps: n = 4
            {0, 0x100000001ll, 3, true},           // n = 1: the whole register is >= 2, the low word 1 copies one byte, then it is zeroed
            {-1, 8, 3, false},
            {3, 8, 3, false},                      // index == count
            {2, 8, 3, true},                       // count - 1
            {0x100000000ll, 8, 3, false},          // positive in 64 bits: not below the count
            {0xffffffffll, 8, 3, false},
            {static_cast<int64_t>(0xffffffff00000000ull), 8, 3, false}, // negative in 64 bits
            {0, 8, 0x80000000u, false},            // the count word is negative as a signed word
            {0, 8, 0, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf, kTable);
                put32(kSelf + 4u, c.count);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    std::memset(mem(kTable + 0x18u * i), 0x77, 0x18u);
                    put32(kTable + 0x18u * i + 4u, kStr + 0x10u * i);
                    std::memcpy(mem(kStr + 0x10u * i), strings[i], std::strlen(strings[i]) + 1u);
                }
                std::memset(mem(kDst - 0x20u), 0xaa, 0x80u);
                // the expected buffer from the listing: strncpy (copy up to the terminator, pad with zeros) of the low word of size, then
                // a zero at dst + size - 1 (32-bit sum)
                std::vector<uint8_t> want = bytesAt(kDst - 0x20u, 0x80u);
                if (c.copies)
                {
                    const uint32_t n = static_cast<uint32_t>(c.size);
                    const char *text = strings[static_cast<uint32_t>(c.index)];
                    const uint32_t length = static_cast<uint32_t>(std::strlen(text));
                    for (uint32_t i = 0; i < n; ++i)
                        want[0x20u + i] = i < length ? static_cast<uint8_t>(text[i]) : 0u;
                    want[0x20u + n - 1u] = 0u;
                }
                const int32_t result = static_cast<int32_t>(
                    invoke<&Common_CopyEntryString_C00187>(env, guest, kAddr_Common_CopyEntryString_C00187, gptr<void>(kSelf), c.index,
                                                           gptr<char>(kDst), c.size));
                GA2T_CHECK(result == (c.copies ? 1 : 0));
                GA2T_CHECK(bytesAt(kDst - 0x20u, 0x80u) == want);
                // frame (0x20): s0 +0, s1 +8, ra +0x10
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147CopyEntryString);

    // ------------------------------------------------------------------------------------------------------ C00385
    int runW147FindEntryValue()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kArray = 0x00940000u, kRecords = 0x00941000u, kNames = 0x00942000u, kKey = 0x00943000u, kOut = 0x00944000u;
        const char *const names[4] = {"alpha", "beta", "gamma", "beta"};
        const uint32_t values[4] = {0x11111111u, 0x80000002u, 0x33333333u, 0x44444444u};
        struct Case
        {
            const char *key;
            uint32_t records; // how many array elements
            bool found;
            uint32_t value;
        };
        const Case cases[] = {
            {"alpha", 4, true, values[0]}, {"beta", 4, true, values[1]}, {"gamma", 4, true, values[2]}, // the first of the two "beta"
            {"delta", 4, false, 0},        {"alph", 4, false, 0},        {"alphaa", 4, false, 0},       {"", 4, false, 0},
            {"gamma", 2, false, 0},        {"beta", 1, false, 0},        {"alpha", 0, false, 0},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 4u, kArray);
                put32(kSelf + 8u, kArray + 4u * c.records);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kArray + 4u * i, kRecords + 0x20u * i);
                    put32(kRecords + 0x20u * i + 4u, kNames + 0x10u * i);
                    put32(kRecords + 0x20u * i + 8u, values[i]);
                    std::memcpy(mem(kNames + 0x10u * i), names[i], std::strlen(names[i]) + 1u);
                }
                std::memcpy(mem(kKey), c.key, std::strlen(c.key) + 1u);
                put32(kOut, 0xdeadbeefu);
                put32(kOut + 4u, 0xcafef00du);
                const int32_t result = static_cast<int32_t>(invoke<&Common_FindEntryValue_C00385>(
                    env, guest, kAddr_Common_FindEntryValue_C00385, gptr<void>(kSelf), gptr<const char>(kKey), gptr<uint32_t>(kOut)));
                GA2T_CHECK(result == (c.found ? 1 : 0));
                GA2T_CHECK(get32(kOut) == (c.found ? c.value : 0xdeadbeefu) && get32(kOut + 4u) == 0xcafef00du);
                // frame (0x30): s0..s4 +0..+0x20, ra +0x28
                for (unsigned i = 0; i < 5u; ++i)
                    GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16u + i));
                GA2T_CHECK(get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147FindEntryValue);

    // ------------------------------------------------------------------------------------------------------ C00389
    namespace
    {
        struct Probe
        {
            uint64_t t0[kStubs]{}, t1[kStubs]{};
            bool setKind = false;
            uint32_t kindAddress = 0;
        };
        Probe g_probe;
        void probeEffect(unsigned stub, R5900Context *ctx)
        {
            g_probe.t0[stub] = get(*ctx, 8u);
            g_probe.t1[stub] = get(*ctx, 9u);
            if (g_probe.setKind && stub == 0u)
                put32(g_probe.kindAddress, 4u); // the callback makes the entry's kind 4
        }
        struct ProbeGuard
        {
            ProbeGuard() { g_probe = Probe{}; }
            ~ProbeGuard()
            {
                g_probe = Probe{};
                stubs().reset();
            }
        };
    }

    int runW147StartSelectedEntry()
    {
        EnvGuard guard;
        ProbeGuard probeGuard;
        const int before = counters().failures;
        constexpr uint32_t kArray = 0x00950000u, kEntries = 0x00951000u, kFollow = 0x00952000u, kFollowArray = 0x00953000u,
                           kRecord = 0x00954000u;
        struct Case
        {
            const char *name;
            uint32_t index;
            uint32_t kind;
            bool callback;
            uint32_t follow;
            bool makeKind4; // the callback changes the kind to 4 (read after the call)
            bool followRecord;
            uint64_t selfUpper; // bits above the address in the register
        };
        const Case cases[] = {
            {"negative index", 0xffffffffu, 4, true, kFollow, false, false, 0},
            {"most negative index", 0x80000000u, 4, true, kFollow, false, false, 0},
            {"callback, other kind", 1, 3, true, kFollow, false, false, 0},
            {"kind 4 without a callback", 1, 4, false, kFollow, false, false, 0},
            {"callback, kind 4", 2, 4, true, kFollow, false, false, 0},
            {"callback makes kind 4", 0, 0, true, kFollow, true, false, 0},
            {"kind 4 without follow word", 1, 4, true, 0u, false, false, 0},
            {"follow object with a callback record", 1, 4, true, kFollow, false, true, 0},
            {"upper bits in self", 1, 4, true, kFollow, false, false, 0x7766554400000000ull},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                stubs().effect = &probeEffect;
                put32(kSelf + 4u, kArray);
                put32(kSelf + 0x10u, c.index);
                put32(kSelf + 0x38u, 0x5a5a5a5au);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t entry = kEntries + 0x40u * i;
                    put32(kArray + 4u * i, entry);
                    put32(entry + 0x00u, c.kind);
                    put32(entry + 0x04u, 0x80000001u + i);
                    put32(entry + 0x08u, 0xfffffff0u - i);
                    put32(entry + 0x18u, c.callback ? stubAddress(0) : 0u);
                    put32(entry + 0x1cu, 0x80001000u + i);
                    put32(entry + 0x20u, 0x00001000u + i);
                    put32(entry + 0x24u, c.follow);
                }
                if (c.makeKind4)
                {
                    g_probe.setKind = true;
                    g_probe.kindAddress = kEntries + 0x40u * c.index;
                }
                put32(kFollow + 0x14u, 0u);
                put32(kFollow + 0x34u, 0u);
                put32(kFollow + 4u, c.followRecord ? kFollowArray : 0u);
                put32(kFollow + 8u, c.followRecord ? kFollowArray + 4u : 0u);
                put32(kFollowArray, kRecord);
                put32(kRecord + 4u, 0x11u);
                put32(kRecord + 8u, 0x22u);
                put32(kRecord + 0x18u, stubAddress(1));
                put32(kRecord + 0x1cu, 0x33u);
                put32(kRecord + 0x20u, 0x44u);
                const uint64_t self = c.selfUpper | kSelf;
                invoke<&Common_StartSelectedEntry_C00389>(env, guest, kAddr_Common_StartSelectedEntry_C00389, self);
                const bool selected = static_cast<int32_t>(c.index) >= 0;
                const bool kind4 = c.kind == 4u || c.makeKind4;
                const uint32_t entry = kEntries + 0x40u * c.index;
                const auto &seen = stubs().seen;
                const bool followRuns = selected && kind4 && c.follow != 0u;
                const bool called = selected && c.callback;
                const unsigned expectCalls = (called ? 1u : 0u) + (followRuns && c.followRecord ? 1u : 0u);
                GA2T_CHECK(seen.size() == expectCalls);
                if (called && !seen.empty())
                {
                    const Seen &s = seen[0];
                    GA2T_CHECK(s.stub == 0u && s.a0 == self && s.a1 == sx(0x80000001u + c.index) && s.a2 == 1u && s.a3 == sx(0xfffffff0u - c.index));
                    GA2T_CHECK(g_probe.t0[0] == sx(0x80001000u + c.index) && g_probe.t1[0] == sx(0x00001000u + c.index));
                    GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                    GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == kReturn);
                }
                GA2T_CHECK(get32(kSelf + 0x38u) == (followRuns ? c.follow : 0x5a5a5a5au));
                GA2T_CHECK(get32(kFollow + 0x14u) == (followRuns ? 1u : 0u));
                GA2T_CHECK(get32(kFollow + 0x34u) == (followRuns ? kSelf : 0u));
                if (followRuns && c.followRecord && seen.size() == expectCalls)
                {
                    const Seen &s = seen.back();
                    // C00390's frame (0x20) lies below this function's (0x20); its callback gets (follow, +4, 2, +8, +0x1c, +0x20)
                    GA2T_CHECK(s.stub == 1u && s.a0 == kFollow && s.a1 == 0x11u && s.a2 == 2u && s.a3 == 0x22u);
                    GA2T_CHECK(g_probe.t0[1] == 0x33u && g_probe.t1[1] == 0x44u);
                    GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                }
                (void)entry;
                // frame (0x20): s0 +0, s1 +8, ra +0x10
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
                if (!(selected && kind4))
                    GA2T_CHECK(get32(kFollow + 0x14u) == 0u);
                g_probe = Probe{};
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147StartSelectedEntry);
}
GA2_END_DISC_NS
